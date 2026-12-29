/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 * The ExTk templates emitted by this generator are also available under MIT.
 */

#include "excodegen.h"
#include "exdoc_p.h"
#include <extemplatenotice_p.h>
#include "explat.h"
#include "exproject_p.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdlib>
#include <cstring>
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
    return exAbsolutePath(dir.empty() ? std::string(".") : dir);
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
    const std::string appClass = opt.className.empty() ? pascalCase(base) : opt.className;
    if (!exIsIdentifier(appClass)) {
        err = "class name '" + appClass + "' is not a C++ identifier";
        return false;
    }
    const std::string docName = model.path.empty() ? std::string("<string>") : std::string(stem) + ".xml";

    Gen g(model);
    g.uiClass = appClass + "Ui";
    std::set<std::string> seen;
    g.scan(*model.root, seen);

    // names share one class scope: ids (members), handlers (methods) and reserved names
    std::set<std::string> names;
    for (const char* const* r = kReserved; *r != nullptr; ++r) {
        names.insert(*r);
    }
    for (const ExModelNode* m : g.members) {
        if (!names.insert(m->id).second) {
            err = "id '" + m->id + "' collides with a reserved or generated name";
            return false;
        }
    }
    for (const std::string& h : g.handlers) {
        if (!names.insert(h).second) {
            err = "handler '" + h + "' collides with an id or a reserved name";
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

    files.push_back({ exJoinPath(opt.outDir, uiBase + ".h"), h.str(), false });
    files.push_back({ exJoinPath(opt.outDir, uiBase + ".cpp"), s.str(), false });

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
        ExCodegenFile fh{ exJoinPath(opt.outDir, base + ".h"), sh_.str(), true, ExCodegenFile::StubHeader,
                            appClass, g.handlers };
        ExCodegenFile fs{ exJoinPath(opt.outDir, base + ".cpp"), ss.str(), true, ExCodegenFile::StubSource,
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
        files.push_back({ exJoinPath(opt.outDir, base + "_main.cpp"), m.str(), true, ExCodegenFile::Main, cls, {} });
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

static bool matchesOutput(const ExCodegenFile& file, const std::string& existing) {
    const auto marker = fileMarker(existing);
    const bool generated = marker.find("// Generated by extkbldr") == 0;
    if (!file.userCode) return generated && marker == fileMarker(file.content);
    if (generated) return false;
    if (marker.find("// Application logic for ") == 0 || marker.find("// Application entry for ") == 0 ||
        marker.find("// Created once by extkbldr.") == 0) {
        return marker == fileMarker(file.content);
    }
    return true; // Preserve hand-written stubs that predate the template.
}

// true if 'name' appears as a whole identifier followed by '(' (after optional spaces)
static bool mentionsCall(const std::string& text, const std::string& name, const std::string& prefix) {
    const std::string key = prefix + name;
    for (size_t pos = text.find(key); pos != std::string::npos; pos = text.find(key, pos + 1)) {
        const size_t start = pos + prefix.size();
        if (prefix.empty() && start > 0) {
            const char b = text[start - 1];
            if (isalnum(static_cast<unsigned char>(b)) || b == '_') {
                continue;
            }
        }
        size_t e = start + name.size();
        while (e < text.size() && (text[e] == ' ' || text[e] == '\t')) {
            ++e;
        }
        if (e < text.size() && text[e] == '(') {
            return true;
        }
    }
    return false;
}

// Keep user implementations when an event disappears or returns. Only change
// declarations in the exact form the generator wrote, leaving custom members alone.
static void updateOverrides(const ExCodegenFile& file, std::string& body) {
    constexpr std::string_view prefix = "\n    void ";
    constexpr std::string_view args = "(ExBasic& sender, int32 value)";
    constexpr std::string_view spec = " override";
    for (size_t pos = body.find(prefix); pos != body.npos; pos = body.find(prefix, pos)) {
        pos += prefix.size();
        const size_t paren = body.find_first_of("(\r\n", pos);
        if (paren == body.npos || body.compare(paren, args.size(), args) != 0) continue;
        const std::string name = body.substr(pos, paren - pos);
        if (!exIsIdentifier(name)) continue;
        const bool active = std::find(file.handlers.begin(), file.handlers.end(), name) != file.handlers.end();
        const size_t at = paren + args.size();
        if (!active && body.compare(at, spec.size() + 1, " override;") == 0) {
            body.erase(at, spec.size());
        } else if (active && body[at] == ';') {
            body.insert(at, spec);
        }
    }
}

std::vector<std::string> ExCodegen::mergeStub(const ExCodegenFile& f, std::string& existing) {
    std::vector<std::string> added;
    if (f.kind == ExCodegenFile::StubSource) {
        for (const std::string& h : f.handlers) {
            if (!mentionsCall(existing, h, "::")) {
                if (!existing.empty() && existing.back() != '\n') {
                    existing += "\n";
                }
                existing += "\nvoid " + f.className + "::" + h + "(ExBasic& sender, int32 value) {\n"
                            "    dprint(\"" + h + ": %s value=%d\\n\", sender.getId().c_str(), value);\n}\n";
                added.push_back(h);
            }
        }
    } else if (f.kind == ExCodegenFile::StubHeader) {
        const size_t cls = existing.find("class " + f.className);
        const size_t end = (cls == std::string::npos) ? std::string::npos : existing.find("\n};", cls);
        if (end == std::string::npos) {
            return added; // not the layout we wrote: leave the user's header alone
        }
        std::string body = existing.substr(cls, end + 1 - cls);
        if (fileMarker(existing).find("// Application logic for ") == 0) {
            updateOverrides(f, body);
        }
        std::string decl;
        for (const std::string& h : f.handlers) {
            if (!mentionsCall(body, h, "")) {
                decl += "    void " + h + "(ExBasic& sender, int32 value) override;\n";
                added.push_back(h);
            }
        }
        if (!decl.empty()) {
            if (body.find("protected:") == std::string::npos) {
                decl = "protected:\n" + decl;
            }
            body += decl;
        }
        existing.replace(cls, end + 1 - cls, body);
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
        if (!opt.force && exFileExists(f.path)) {
            std::string existing;
            if (!exReadTextFile(f.path, existing)) {
                err = "cannot read " + f.path;
                return false;
            }
            if (!matchesOutput(f, existing)) {
                err = "output conflict: " + f.path + " is not a matching output; choose a different name";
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
