/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 * The ExTk templates emitted by this generator are also available under MIT.
 */

#include "excodegen.h"
#include "excodegen_p.h"
#include "exdoc_p.h"
#include <extemplatenotice_p.h>
#include "explat.h"
#include "exproject_p.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <set>
#include <sstream>
#include <string_view>

std::string ExCodegen::pascalCase(const std::string& s) {
    std::string out;
    bool up = true;
    for (char c : s) {
        if (isalnum(static_cast<unsigned char>(c))) {
            out += up ? static_cast<char>(toupper(static_cast<unsigned char>(c))) : c;
            up = false;
        } else {
            up = true;
        }
    }
    if (out.empty() || isdigit(static_cast<unsigned char>(out[0]))) {
        out = "Ui" + out;
    }
    return out;
}

static std::string absoluteDir(const std::string& dir) {
    return ExPath::absolute(dir.empty() ? std::string(".") : dir);
}

std::string ExCodegen::includeGuard(const std::string& stem) {
    static constexpr char hex[] = "0123456789abcdef";
    std::string out = "__";
    for (unsigned char c : stem) {
        if (c >= 0x80) {
            // Keep distinct UTF-8 filenames distinct in an ASCII macro name.
            out += '_';
            out += hex[c >> 4];
            out += hex[c & 15];
        } else {
            out += std::isalnum(c) ? static_cast<char>(std::tolower(c)) : '_';
        }
    }
    return out + "_h__";
}

namespace {

struct Gen {
    const ExModel& model;
    std::string uiClass;
    std::vector<const ExModelNode*> members;          // explicit ids, document order
    std::vector<std::string> handlers;                  // unique, document order
    std::ostringstream body;

    explicit Gen(const ExModel& m) : model(m) {}

    void scan(const ExModelNode& n, std::set<std::string>& seen) {
        if (!n.autoId) {
            members.push_back(&n);
        }
        for (const auto& e : n.events) {
            if (seen.insert(e.second).second) {
                handlers.push_back(e.second);
            }
        }
        for (const auto& c : n.children) {
            scan(*c, seen);
        }
    }

    static std::string ref(const ExModelNode& n) {
        return n.autoId ? n.id : ("this->" + n.id);
    }

    void emitNode(const ExModelNode& n, const ExModelNode* parent) {
        const std::string self = ref(n);
        body << "\n    // <" << n.klass->tag << "> line " << n.line << "\n";
        body << "    ";
        if (n.autoId) {
            body << n.klass->cppType << "* ";
        }
        body << self << " = " << n.klass->cppType;
        if (parent == nullptr) {
            body << "::createIsolated(parent, res);\n";
            body << "    const auto failBuild = [&] {\n"
                 << "        auto* const tree = " << self << ";\n";
            for (const auto* member : members) {
                body << "        " << ref(*member) << " = nullptr;\n";
            }
            body << "        if (tree) (void)tree->destroy();\n"
                 << "        return false;\n    };\n";
        } else {
            body << "::" << n.klass->cppFactory << "(" << ref(*parent) << ");\n";
        }
        body << "    if (!" << self << " || " << self << "->getFlags(Ex_Destroyed) || !"
             << self << "->setId(" << exCppString(n.id) << ")) return failBuild();\n";
        const auto coord = [&](const ExValue* value, const char* getter) {
            return value ? std::to_string(value->i) : self + "->" + getter + "()";
        };
        exApplyWidgetProps(n, [&](const ExProp& prop, const ExValue& value) {
            body << "    " << self << "->" << prop.cppSetter << "(" << exCppValue(prop, value) << ");\n";
            return true;
        }, [&](const ExValue* x, const ExValue* y, const ExValue* w, const ExValue* h) {
            body << "    " << self << "->setGeometry(" << coord(x, "getX") << ", " << coord(y, "getY")
                 << ", " << coord(w, "getW") << ", " << coord(h, "getH") << ");\n";
            return true;
        });
        for (const auto& e : n.events) {
            body << "    " << self << "->on(" << exEventCpp(e.first) << ", [this](ExBasic& w, int32 v) { this->"
                 << e.second << "(w, v); });\n";
        }
        for (const auto& c : n.children) {
            emitNode(*c, &n);
        }
    }
};

const char* const kReserved[] = {
    "build", "screenWidth", "screenHeight", nullptr
};

// The same output can be compiled for fb0 and X11. Avoid the global Xlib
// typedefs and macros exposed by exbuilder.h even on a non-X11 build host.
bool x11Name(std::string_view name) {
    static constexpr std::string_view names[] = {
        "Atom", "Colormap", "Cursor", "Display", "Drawable", "Font", "GC", "GContext",
        "KeyCode", "KeySym", "Mask", "Pixmap", "Region", "Screen", "Time", "Visual",
        "VisualID", "Window", "XID", "XColor", "XEvent", "XImage", "XPointer", "XPoint",
        "XRectangle", "XFontStruct", "XKeyEvent", "XButtonEvent", "XMotionEvent",
        "XFocusChangeEvent", "XExposeEvent", "XClientMessageEvent", "XWindowAttributes"
    };
    return exX11MacroName(name) || std::find(std::begin(names), std::end(names), name) != std::end(names);
}

} // namespace

bool ExCodegen::generate(const ExModel& model, const ExCodegenOptions& opt,
                           std::vector<ExCodegenFile>& files, std::string& err) {
    files.clear();
    if (!model.ok()) {
        err = "the document has errors:\n" + model.report();
        return false;
    }
    const auto stem = model.path.empty() ? std::string_view("ui") : ExPath::fileStem(model.path);
    const std::string base = opt.baseName.empty() ? std::string(stem) : opt.baseName;
    if (base != ExPath::baseName(base) || base.find('\0') != base.npos) {
        err = "expected a base name without a directory";
        return false;
    }
    std::string appClass = opt.className.empty() ? pascalCase(base) : opt.className;
    if (!exIsIdentifier(appClass)) {
        err = "class name '" + appClass + "' is not a C++ identifier";
        return false;
    }
    if (x11Name(appClass)) {
        // Regenerating only the UI must preserve the base of an existing stub.
        if (opt.className.empty()) {
            appClass += "Form";
        } else if (opt.stub) {
            err = "class name '" + appClass + "' conflicts with X11, choose another class name";
            return false;
        }
    }
    const std::string docName = model.path.empty() ? std::string("<string>") : std::string(stem) + ".xml";

    Gen g(model);
    g.uiClass = appClass + "Ui";
    std::set<std::string> seen;
    g.scan(*model.root, seen);

    // names share one class scope: ids (members), handlers (methods) and reserved names
    std::set<std::string> names{g.uiClass};
    for (const char* const* r = kReserved; *r != nullptr; ++r) {
        names.insert(*r);
    }
    for (const ExModelNode* m : g.members) {
        if (exX11MacroName(m->id) || !names.insert(m->id).second) {
            err = "id '" + m->id + "' collides with a reserved or generated name";
            return false;
        }
    }
    for (const std::string& h : g.handlers) {
        if (exX11MacroName(h) || (opt.stub && h == appClass) || !names.insert(h).second) {
            err = "handler '" + h + "' collides with an id, class or reserved name";
            return false;
        }
    }

    const std::string uiBase = base + "_ui";
    const std::string guard = includeGuard(uiBase);
    const int32 sw = model.root->intProp("w", 0);
    const int32 sh = model.root->intProp("h", 0);

    // <base>_ui.h
    std::ostringstream h;
    exWriteTemplateNotice(h);
    h << "// Generated by extkbldr from " << docName << ".\n"
      << "// Do not edit: this file is overwritten on every generation. Put code in "
      << base << ".h/.cpp.\n\n"
      << "#ifndef " << guard << "\n#define " << guard << "\n\n"
      << "#include <exbuilder.h>\n\n#include <string>\n\n"
      << "class " << g.uiClass << " {\npublic:\n"
      << "    static constexpr int32 screenWidth = " << sw << ";\n"
      << "    static constexpr int32 screenHeight = " << sh << ";\n\n"
      << "    virtual ~" << g.uiClass << "() {}\n\n"
      << "    // Loads the resources (paths relative to resDir) and creates the widgets under parent.\n"
      << "    // Missing resources return false with usable widgets. Widget failure discards the tree.\n"
      << "    bool build(ExWidget* parent, const std::string& resDir);\n\n";
    if (!g.members.empty()) {
        h << "    // widgets with an id\n";
        for (const ExModelNode* m : g.members) {
            h << "    " << m->klass->cppType << "* " << m->id << " = nullptr;\n";
        }
    }
    if (!g.handlers.empty()) {
        h << "\nprotected:\n    // event handlers: override in " << appClass << "\n";
        for (const std::string& hn : g.handlers) {
            h << "    virtual void " << hn << "(ExBasic& sender, int32 value) { (void)sender; (void)value; }\n";
        }
    }
    h << "};\n\n#endif//" << guard << "\n";

    // <base>_ui.cpp
    std::ostringstream s;
    exWriteTemplateNotice(s);
    s << "// Generated by extkbldr from " << docName << ".\n"
      << "// Do not edit: this file is overwritten on every generation.\n\n"
      << "#include \"" << uiBase << ".h\"\n\n"
      << "bool " << g.uiClass << "::build(ExWidget* parent, const std::string& resDir) {\n"
      << "    bool ok = true;\n    std::string err;\n    const auto res = ExRes::makeIsolated();\n";
    for (const ExResDecl& r : model.resources) {
        const char* loader = (r.kind == ExResDecl::Font) ? "loadFont" : "loadImage";
        s << "    if (!res->" << loader << "(" << exCppString(r.id) << ", ExModel::resolve(resDir, "
          << exCppString(r.file) << "), err)) {\n"
          << "        dprint(\"%s\\n\", err.c_str());\n        ok = false;\n";
        if (r.kind == ExResDecl::Font && r.isDefault) {
            s << "    } else {\n        res->setDefaultFont(" << exCppString(r.id) << ");\n";
        }
        s << "    }\n";
    }
    s << "    (void)res->ensureDefaultFont(resDir);\n";
    g.emitNode(*model.root, nullptr);
    s << g.body.str() << "    return ok;\n}\n";

    files.push_back({ ExPath::join(opt.outDir, uiBase + ".h"), h.str(), false });
    files.push_back({ ExPath::join(opt.outDir, uiBase + ".cpp"), s.str(), false });

    if (opt.stub) {
        std::ostringstream sh_;
        const std::string sguard = includeGuard(base);
        exWriteTemplateNotice(sh_);
        sh_ << "// Application logic for " << docName << ".\n"
            << "// Created once by extkbldr; this file is yours to edit.\n\n"
            << "#ifndef " << sguard << "\n#define " << sguard << "\n\n"
            << "#include \"" << uiBase << ".h\"\n\n"
            << "class " << appClass << " : public " << g.uiClass << " {\n";
        if (!g.handlers.empty()) {
            sh_ << "protected:\n";
            for (const std::string& hn : g.handlers) {
                sh_ << "    void " << hn << "(ExBasic& sender, int32 value) override;\n";
            }
        }
        sh_ << "};\n\n#endif//" << sguard << "\n";

        std::ostringstream ss;
        exWriteTemplateNotice(ss);
        ss << "// Application logic for " << docName << ".\n"
           << "// Created once by extkbldr; this file is yours to edit.\n\n"
           << "#include \"" << base << ".h\"\n";
        for (const std::string& hn : g.handlers) {
            ss << "\nvoid " << appClass << "::" << hn << "(ExBasic& sender, int32 value) {\n"
               << "    dprint(\"" << hn << ": %s value=%d\\n\", sender.getId().c_str(), value);\n}\n";
        }
        ExCodegenFile fh{ ExPath::join(opt.outDir, base + ".h"), sh_.str(), true, ExCodegenFile::StubHeader,
                            appClass, g.handlers };
        ExCodegenFile fs{ ExPath::join(opt.outDir, base + ".cpp"), ss.str(), true, ExCodegenFile::StubSource,
                            appClass, g.handlers };
        files.push_back(fh);
        files.push_back(fs);
    }

    if (opt.mainFile) {
        const ExValue* tv = model.root->findProp("title");
        const std::string title = (tv != nullptr && !tv->s.empty()) ? tv->s : base;
        const std::string res = opt.resDir.empty() ? absoluteDir(model.baseDir) : opt.resDir;
        const std::string header = opt.stub ? base + ".h" : uiBase + ".h";
        const std::string cls = opt.stub ? appClass : g.uiClass;
        std::ostringstream m;
        exWriteTemplateNotice(m);
        m << "// Application entry for " << docName << ".\n"
          << "// Created once by extkbldr; this file is yours to edit.\n"
          << "//\n"
          << "// usage: " << base << " [resource dir]   (default: the directory of " << docName << ")\n\n"
          << "#include \"" << header << "\"\n\n#include <cstdio>\n\n"
          << "static int runWindow(int argc, char* argv[]) {\n"
          << "    ExHost host;\n"
          << "    if (!host.open(" << exCppString(title) << ", " << cls << "::screenWidth, " << cls
          << "::screenHeight)) {\n"
          << "        return host.finish(1);\n    }\n"
          << "    const char* resDir = (argc > 1) ? argv[1] : " << exCppString(res) << ";\n"
          // A user-supplied class name can also be the entry function's name.
          << "    class " << cls << " ui;\n"
          << "    if (!ui.build(host.window(), resDir)) {\n"
          << "        if (!host.window()->getChildHead()) {\n"
          << "            fprintf(stderr, \"cannot build the widget tree\\n\");\n"
          << "            return host.finish(1);\n"
          << "        }\n"
          << "        fprintf(stderr, \"" << base << ": some resources could not be loaded from %s\\n\", resDir);\n"
          << "    }\n"
          << "    return host.run(); // until the window is closed\n}\n\n"
          << "int main(int argc, char* argv[]) {\n"
          << "    ExHost app(argc, argv);\n"
          << "    return app.finish(ExHost::runGui([&] { return runWindow(argc, argv); }));\n}\n";
        files.push_back({ ExPath::join(opt.outDir, base + "_main.cpp"), m.str(), true, ExCodegenFile::Main, cls, {} });
    }
    return true;
}

// Read the ownership line after the optional template notice (LF or CRLF).
static std::string_view fileMarker(std::string_view text) {
    if (text.substr(0, 3) == "\xef\xbb\xbf") text.remove_prefix(3);
    const auto nextLine = [&text] {
        const size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        text.remove_prefix(end == text.npos ? text.size() : end + 1U);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        return line;
    };
    const auto first = nextLine();
    if (first.find("// ExTk template portions only.") != 0) return first;
    while (!nextLine().empty()) {}
    return nextLine();
}

namespace {

// Only recognize the declarations and definitions used by the stub templates.
// Keep views into the original text so edits never reformat user code.
struct StubTokens {
    std::vector<std::string_view> tokens;

    explicit StubTokens(std::string_view text) {
        const auto word = [](unsigned char c) { return std::isalnum(c) || c == '_' || c >= 0x80; };
        size_t attributeDepth = 0;
        for (size_t i = 0; i < text.size();) {
            const size_t begin = i;
            const char c = text[i++];
            if (std::isspace(static_cast<unsigned char>(c))) continue;
            if (text.substr(begin, 2) == "//") {
                i = text.find('\n', i);
                continue;
            }
            if (text.substr(begin, 2) == "/*") {
                i = text.find("*/", i + 1);
                if (i != text.npos) i += 2;
                continue;
            }
            if (word(c)) {
                const bool number = std::isdigit(static_cast<unsigned char>(c));
                while (i < text.size() && (word(text[i]) || (number && text[i] == '\''))) ++i;
            } else if (c == '"' || c == '\'') {
                // Raw strings can contain unescaped quotes and entire stub examples.
                if (c == '"' && begin > 0 && text[begin - 1] == 'R') {
                    const size_t open = text.find('(', i);
                    if (open == text.npos || open - i > 16) break;
                    const std::string close = ")" + std::string(text.substr(i, open - i)) + "\"";
                    i = text.find(close, open + 1);
                    if (i == text.npos) break;
                    i += close.size();
                } else {
                    while (i < text.size()) {
                        const char next = text[i++];
                        if (next == c) break;
                        if (next == '\\' && i < text.size()) ++i;
                    }
                }
            } else if (text.substr(begin, 2) == "::") {
                ++i;
            }
            // Attributes can precede either parameter or follow its name.
            // Skip balanced brackets after tokenizing comments and literals.
            const auto token = text.substr(begin, i - begin);
            if (attributeDepth) {
                if (token == "[") ++attributeDepth;
                if (token == "]") --attributeDepth;
            } else if (token == "[" && !tokens.empty() && tokens.back() == "[") {
                tokens.pop_back();
                attributeDepth = 2;
            } else {
                tokens.push_back(token);
            }
        }
    }

    std::string_view operator[](size_t i) const noexcept {
        return i < tokens.size() ? tokens[i] : std::string_view{};
    }

    size_t close(size_t open, std::string_view end) const noexcept {
        int depth = 1;
        for (size_t i = open + 1; i < tokens.size(); ++i) {
            if (tokens[i] == tokens[open]) ++depth;
            if (tokens[i] == end && --depth == 0) return i;
        }
        return tokens.size();
    }

    size_t classBody(const std::string& name) const {
        const std::string base = name + "Ui";
        for (size_t i = 0; i < tokens.size(); ++i) {
            if ((tokens[i] != "class" && tokens[i] != "struct") || (*this)[i + 1] != name) continue;
            size_t j = i + 2;
            if ((*this)[j] == "final") ++j;
            if ((*this)[j] != ":") continue;
            bool derived = false;
            while (j < tokens.size() && tokens[j] != ";" && tokens[j] != "{") {
                if (tokens[j++] == base) derived = true;
            }
            if (derived && (*this)[j] == "{") return j;
        }
        return tokens.size();
    }

    bool includes(const std::string& name) const {
        const std::string quoted = "\"" + name + "\"";
        for (size_t i = 2; i < tokens.size(); ++i) {
            if (tokens[i] == quoted && tokens[i - 1] == "include" && tokens[i - 2] == "#") return true;
        }
        return false;
    }

    // A qualified call or declaration has no function body.
    bool defines(const std::string& cls, std::string_view handler = {}) const noexcept {
        for (size_t i = 0; i < tokens.size(); ++i) {
            if (tokens[i] != cls || (*this)[i + 1] != "::" || (*this)[i + 3] != "(") continue;
            if (i && tokens[i - 1] == "::" && (i < 2 || tokens[i - 2] != "void")) continue;
            if (!handler.empty() && ((*this)[i + 2] != handler || !handlerArgs(i + 3))) continue;
            size_t j = close(i + 3, ")") + 1;
            if ((*this)[j] == "noexcept") ++j;
            if ((*this)[j] == "{") return true;
        }
        return false;
    }

    bool handlerArgs(size_t open) const noexcept {
        // An unnamed reference or pointer overload still has a declarator.
        const auto parameterName = [](std::string_view token) {
            if (token.empty()) return false;
            const unsigned char c = token.front();
            return (std::isalpha(c) || c == '_' || c >= 0x80) &&
                   token != "unsigned" && token != "long" && token != "short";
        };
        size_t i = open + 1;
        if ((*this)[i] == "::") ++i;
        if ((*this)[i++] != "ExBasic" || (*this)[i++] != "&") return false;
        if (parameterName((*this)[i])) ++i;
        if ((*this)[i++] != ",") return false;
        // Top-level const on a value parameter does not affect its type.
        if ((*this)[i] == "const") ++i;
        if ((*this)[i] == "::") ++i;
        if ((*this)[i] == "std" && (*this)[i + 1] == "::") i += 2;
        if ((*this)[i] != "int32" && (*this)[i] != "int" && (*this)[i] != "int32_t") return false;
        ++i;
        if ((*this)[i] == "const") ++i;
        if (parameterName((*this)[i])) ++i;
        return (*this)[i] == ")";
    }
};

bool matchesOutput(const ExCodegenFile& file, const std::string& existing) {
    const auto marker = fileMarker(existing);
    const bool generated = marker.find("// Generated by extkbldr") == 0;
    if (!file.userCode) return generated && marker == fileMarker(file.content);
    if (generated) return false;
    if (marker.find("// Application logic for ") == 0 || marker.find("// Application entry for ") == 0 ||
        marker.find("// Created once by extkbldr.") == 0) {
        if (marker != fileMarker(file.content)) return false;
        // The same document may have been generated with a different class name.
        if (file.kind != ExCodegenFile::StubHeader) return true;
    }
    // A matching filename alone does not make a handwritten file a legacy stub.
    if (file.kind == ExCodegenFile::StubHeader) {
        const StubTokens code(existing);
        const size_t body = code.classBody(file.className);
        return code.close(body, "}") < code.tokens.size();
    }
    if (file.kind == ExCodegenFile::StubSource) {
        const StubTokens code(existing);
        if (code.defines(file.className)) return true;
        const std::string header = std::string(ExPath::fileStem(file.path)) + ".h";
        std::string text;
        if (!code.includes(header) || !exReadTextFile(ExPath::join(ExPath::dirName(file.path), header), text)) return false;
        const StubTokens declarations(text);
        return declarations.classBody(file.className) < declarations.tokens.size();
    }
    return true; // An existing user entry point or makefile is kept verbatim.
}

// Old UI-only entry points instantiate "class ScreenUi ui;", which requires
// a class declaration even when the new default UI name is ScreenFormUi.
void preserveLegacyUi(const std::string& existing, ExTextFile& output) {
    const auto stem = ExPath::fileStem(output.path);
    if (ExPath::extension(output.path) != "h" || stem.size() <= 3 || stem.substr(stem.size() - 3) != "_ui") return;
    const auto name = ExCodegen::pascalCase(std::string(stem.substr(0, stem.size() - 3)));
    if (!x11Name(name)) return;
    const std::string legacy = "\nclass " + name + "Ui ";
    const std::string current = name + "FormUi";
    if (existing.find(legacy) == existing.npos || output.text.find("\nclass " + current + " {") == output.text.npos) return;
    const auto at = output.text.rfind("\n#endif");
    if (at != output.text.npos) output.text.insert(at, legacy + ": public " + current + " {};\n");
}

} // namespace

std::vector<std::string> ExCodegen::mergeStub(const ExCodegenFile& f, std::string& existing) {
    std::vector<std::string> added;
    if (f.kind == ExCodegenFile::StubSource) {
        const StubTokens code(existing);
        std::string definitions;
        for (const std::string& h : f.handlers) {
            if (code.defines(f.className, h)) continue;
            definitions += "\nvoid " + f.className + "::" + h + "(ExBasic& sender, int32 value) {\n"
                           "    dprint(\"" + h + ": %s value=%d\\n\", sender.getId().c_str(), value);\n}\n";
            added.push_back(h);
        }
        if (!definitions.empty()) {
            if (!existing.empty() && existing.back() != '\n') existing += "\n";
            existing += definitions;
        }
    } else if (f.kind == ExCodegenFile::StubHeader) {
        const StubTokens code(existing);
        const size_t open = code.classBody(f.className);
        const size_t end = code.close(open, "}");
        if (end == code.tokens.size()) return added;
        const bool generated = fileMarker(existing).find("// Application logic for ") == 0;
        std::set<std::string_view> declared;
        std::vector<size_t> overrides;
        bool hasProtected = false;
        for (size_t i = open + 1; i < end; ++i) {
            if (code[i] == "{") {
                i = code.close(i, "}");
                continue;
            }
            if (code[i] == "protected" && code[i + 1] == ":") hasProtected = true;
            if (code[i] != "void" || code[i + 2] != "(" || !code.handlerArgs(i + 2)) continue;
            declared.insert(code[i + 1]);
            if (generated) overrides.push_back(i);
        }
        std::string decl;
        for (const std::string& h : f.handlers) {
            if (!declared.count(h)) {
                decl += "    void " + h + "(ExBasic& sender, int32 value) override;\n";
                added.push_back(h);
            }
        }
        std::string body = existing;
        if (!decl.empty()) {
            if (!hasProtected) decl = "protected:\n" + decl;
            const size_t at = code[end].data() - existing.data();
            if (at && existing[at - 1] != '\n') decl = "\n" + decl;
            body.insert(at, decl);
        }
        // Edit only the generator's exact declaration, from right to left so
        // changing one override never moves the remaining token positions.
        constexpr std::string_view indent = "\n    ";
        constexpr std::string_view spec = " override";
        for (auto it = overrides.rbegin(); it != overrides.rend(); ++it) {
            const std::string name(code[*it + 1]);
            const std::string signature = "void " + name + "(ExBasic& sender, int32 value)";
            const size_t pos = code[*it].data() - existing.data();
            if (pos < indent.size() || existing.compare(pos - indent.size(), indent.size(), indent) != 0 ||
                existing.compare(pos, signature.size(), signature) != 0) continue;
            const size_t at = pos + signature.size();
            const bool active = std::find(f.handlers.begin(), f.handlers.end(), name) != f.handlers.end();
            if (!active && existing.compare(at, spec.size() + 1, " override;") == 0) body.erase(at, spec.size());
            else if (active && existing[at] == ';') body.insert(at, spec);
        }
        existing = std::move(body);
    }
    return added;
}

bool ExCodegen::write(const std::vector<ExCodegenFile>& files, const ExCodegenOptions& opt,
                        ExCodegenResult& result, std::string& err) {
    err.clear();
    result = {};
    ExCodegenResult pending;
    std::vector<ExTextFile> writes;
    for (auto it = files.begin(); it != files.end(); ++it) {
        const auto& f = *it;
        if (std::any_of(files.begin(), it, [&](const auto& previous) { return exSameFile(previous.path, f.path); })) {
            err = "duplicate output path: " + f.path;
            return false;
        }
        std::string existing;
        if (!opt.force && exFileExists(f.path)) {
            if (!exReadTextFile(f.path, existing)) {
                err = "cannot read " + f.path;
                return false;
            }
            if (!matchesOutput(f, existing)) {
                err = "output conflict: " + f.path + " is not a matching output";
                if (f.kind == ExCodegenFile::StubHeader) {
                    err += " (expected " + f.className + " derived from " + f.className + "Ui)";
                }
                err += "; choose a different name";
                return false;
            }
            if (f.userCode) {
                std::string merged = existing;
                const auto added = mergeStub(f, merged);
                if (existing == merged) {
                    pending.kept.push_back(f.path);
                    continue;
                }
                writes.push_back({f.path, std::move(merged)});
                pending.updated.push_back(f.path);
                if (f.kind == ExCodegenFile::StubSource) {
                    pending.added.insert(pending.added.end(), added.begin(), added.end());
                }
                continue;
            }
        }
        writes.push_back({f.path, f.content});
        if (!existing.empty() && opt.className.empty()) preserveLegacyUi(existing, writes.back());
        pending.written.push_back(f.path);
    }
    if (!exWriteTextFiles(writes, err)) return false;
    result = std::move(pending);
    return true;
}

bool ExCodegen::write(const std::vector<ExCodegenFile>& files, const ExCodegenOptions& opt,
                        std::vector<std::string>& written, std::vector<std::string>& kept, std::string& err) {
    ExCodegenResult r;
    const bool ok = write(files, opt, r, err);
    written = r.written;
    kept = r.kept;
    kept.insert(kept.end(), r.updated.begin(), r.updated.end());
    return ok;
}
