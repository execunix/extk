/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exuicodegen.h"
#include "exuiplat.h"

#include <cctype>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>

std::string ExUiCodegen::pascalCase(const std::string& s) {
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

static std::string fileStem(const std::string& path) {
    std::string base = exuiBaseName(path);
    const size_t dot = base.find_last_of('.');
    return (dot == std::string::npos || dot == 0U) ? base : base.substr(0, dot);
}

static std::string absoluteDir(const std::string& dir) {
    return exuiAbsolutePath(dir.empty() ? std::string(".") : dir);
}

static std::string upper(const std::string& s) {
    std::string out;
    for (char c : s) {
        out += isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(toupper(static_cast<unsigned char>(c))) : '_';
    }
    return out;
}

namespace {

struct Gen {
    const ExUiModel& model;
    std::string uiClass;
    std::vector<const ExUiModelNode*> members;          // explicit ids, document order
    std::vector<std::string> handlers;                  // unique, document order
    std::ostringstream body;

    explicit Gen(const ExUiModel& m) : model(m) {}

    void scan(const ExUiModelNode& n, std::set<std::string>& seen) {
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

    static std::string ref(const ExUiModelNode& n) {
        return n.autoId ? n.id : ("this->" + n.id);
    }

    void emitNode(const ExUiModelNode& n, const ExUiModelNode* parent) {
        const std::string self = ref(n);
        const std::string parentRef = (parent == nullptr) ? "parent" : ref(*parent);
        body << "\n    // <" << n.klass->tag << "> line " << n.line << "\n";
        if (n.autoId) {
            body << "    " << n.klass->cppType << "* " << self << " = " << n.klass->cppType
                 << "::create(" << parentRef << ");\n";
        } else {
            body << "    " << self << " = " << n.klass->cppType << "::create(" << parentRef << ");\n";
        }
        body << "    " << self << "->setId(" << exuiCppString(n.id) << ");\n";
        const int32 x = n.intProp("x", 0), y = n.intProp("y", 0);
        const int32 w = n.intProp("w", 0), h = n.intProp("h", 0);
        body << "    " << self << "->setGeometry(" << x << ", " << y << ", " << w << ", " << h << ");\n";
        for (const auto& p : n.props) {
            const char* nm = p.first->name;
            if (!strcmp(nm, "x") || !strcmp(nm, "y") || !strcmp(nm, "w") || !strcmp(nm, "h")) {
                continue;
            }
            body << "    " << self << "->" << p.first->cppSetter << "(" << exuiCppValue(*p.first, p.second) << ");\n";
        }
        for (const auto& e : n.events) {
            body << "    " << self << "->on(" << exuiEventCpp(e.first) << ", [this](ExUiWidget& w, int32 v) { this->"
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

bool ExUiCodegen::generate(const ExUiModel& model, const ExUiCodegenOptions& opt,
                           std::vector<ExUiCodegenFile>& files, std::string& err) {
    files.clear();
    if (!model.ok()) {
        err = "the document has errors:\n" + model.report();
        return false;
    }
    const std::string base = opt.baseName.empty() ? fileStem(model.path.empty() ? "ui" : model.path) : opt.baseName;
    const std::string appClass = opt.className.empty() ? pascalCase(base) : opt.className;
    if (!exuiIsIdentifier(appClass)) {
        err = "class name '" + appClass + "' is not a C++ identifier";
        return false;
    }
    const std::string docName = model.path.empty() ? std::string("<string>") : fileStem(model.path) + ".xml";

    Gen g(model);
    g.uiClass = appClass + "Ui";
    std::set<std::string> seen;
    g.scan(*model.root, seen);

    // names share one class scope: ids (members), handlers (methods) and reserved names
    std::set<std::string> names;
    for (const char* const* r = kReserved; *r != nullptr; ++r) {
        names.insert(*r);
    }
    for (const ExUiModelNode* m : g.members) {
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
    const std::string guard = upper(uiBase) + "_H_";
    const int32 sw = model.root->intProp("w", 0);
    const int32 sh = model.root->intProp("h", 0);

    // <base>_ui.h
    std::ostringstream h;
    h << "// Generated by extkbldr from " << docName << ".\n"
      << "// Do not edit: this file is overwritten on every generation. Put code in "
      << base << ".h/.cpp.\n\n"
      << "#ifndef " << guard << "\n#define " << guard << "\n\n"
      << "#include <exui.h>\n\n#include <string>\n\n"
      << "class " << g.uiClass << " {\npublic:\n"
      << "    static constexpr int32 screenWidth = " << sw << ";\n"
      << "    static constexpr int32 screenHeight = " << sh << ";\n\n"
      << "    virtual ~" << g.uiClass << "() {}\n\n"
      << "    // Loads the resources (paths relative to resDir) and creates the widgets under parent.\n"
      << "    // Returns false if a resource failed to load; the widgets are created in any case.\n"
      << "    bool build(ExWidget* parent, const std::string& resDir);\n\n";
    if (!g.members.empty()) {
        h << "    // widgets with an id\n";
        for (const ExUiModelNode* m : g.members) {
            h << "    " << m->klass->cppType << "* " << m->id << " = nullptr;\n";
        }
    }
    if (!g.handlers.empty()) {
        h << "\nprotected:\n    // event handlers: override in " << appClass << "\n";
        for (const std::string& hn : g.handlers) {
            h << "    virtual void " << hn << "(ExUiWidget& sender, int32 value) { (void)sender; (void)value; }\n";
        }
    }
    h << "};\n\n#endif // " << guard << "\n";

    // <base>_ui.cpp
    std::ostringstream s;
    s << "// Generated by extkbldr from " << docName << ".\n"
      << "// Do not edit: this file is overwritten on every generation.\n\n"
      << "#include \"" << uiBase << ".h\"\n\n"
      << "bool " << g.uiClass << "::build(ExWidget* parent, const std::string& resDir) {\n"
      << "    bool ok = true;\n    std::string err;\n    ExUiRes& res = ExUiRes::get();\n    res.clear();\n";
    for (const ExUiResDecl& r : model.resources) {
        const char* loader = (r.kind == ExUiResDecl::Font) ? "loadFont" : "loadImage";
        s << "    if (!res." << loader << "(" << exuiCppString(r.id) << ", ExUiModel::resolve(resDir, "
          << exuiCppString(r.file) << "), err)) {\n"
          << "        dprint(\"%s\\n\", err.c_str());\n        ok = false;\n    }\n";
        if (r.kind == ExUiResDecl::Font && r.isDefault) {
            s << "    res.setDefaultFont(" << exuiCppString(r.id) << ");\n";
        }
    }
    g.emitNode(*model.root, nullptr);
    s << g.body.str() << "    return ok;\n}\n";

    files.push_back({ opt.outDir + "/" + uiBase + ".h", h.str(), false });
    files.push_back({ opt.outDir + "/" + uiBase + ".cpp", s.str(), false });

    if (opt.stub) {
        std::ostringstream sh_;
        const std::string sguard = upper(base) + "_H_";
        sh_ << "// Application logic for " << docName << ".\n"
            << "// Created once by extkbldr; this file is yours to edit.\n\n"
            << "#ifndef " << sguard << "\n#define " << sguard << "\n\n"
            << "#include \"" << uiBase << ".h\"\n\n"
            << "class " << appClass << " : public " << g.uiClass << " {\n";
        if (!g.handlers.empty()) {
            sh_ << "protected:\n";
            for (const std::string& hn : g.handlers) {
                sh_ << "    void " << hn << "(ExUiWidget& sender, int32 value) override;\n";
            }
        }
        sh_ << "};\n\n#endif // " << sguard << "\n";

        std::ostringstream ss;
        ss << "// Application logic for " << docName << ".\n"
           << "// Created once by extkbldr; this file is yours to edit.\n\n"
           << "#include \"" << base << ".h\"\n";
        for (const std::string& hn : g.handlers) {
            ss << "\nvoid " << appClass << "::" << hn << "(ExUiWidget& sender, int32 value) {\n"
               << "    dprint(\"" << hn << ": %s value=%d\\n\", sender.getId().c_str(), value);\n}\n";
        }
        ExUiCodegenFile fh{ opt.outDir + "/" + base + ".h", sh_.str(), true, ExUiCodegenFile::StubHeader,
                            appClass, g.handlers };
        ExUiCodegenFile fs{ opt.outDir + "/" + base + ".cpp", ss.str(), true, ExUiCodegenFile::StubSource,
                            appClass, g.handlers };
        files.push_back(fh);
        files.push_back(fs);
    }

    if (opt.mainFile) {
        const ExUiValue* tv = model.root->findProp("title");
        const std::string title = (tv != nullptr && !tv->s.empty()) ? tv->s : base;
        const std::string res = opt.resDir.empty() ? absoluteDir(model.baseDir) : opt.resDir;
        const std::string header = opt.stub ? base + ".h" : uiBase + ".h";
        const std::string cls = opt.stub ? appClass : g.uiClass;
        std::ostringstream m;
        m << "// Application entry for " << docName << ".\n"
          << "// Created once by extkbldr; this file is yours to edit.\n"
          << "//\n"
          << "// usage: " << base << " [resource dir]   (default: the directory of " << docName << ")\n\n"
          << "#include \"" << header << "\"\n\n#include <cstdio>\n\n"
          << "int main(int argc, char* argv[]) {\n"
          << "    ExUiHost host(argc, argv);\n"
          << "    if (!host.open(" << exuiCppString(title) << ", " << cls << "::screenWidth, " << cls
          << "::screenHeight)) {\n"
          << "        return host.finish(1);\n    }\n"
          << "    const char* resDir = (argc > 1) ? argv[1] : " << exuiCppString(res) << ";\n"
          << "    " << cls << " ui;\n"
          << "    if (!ui.build(host.window(), resDir)) {\n"
          << "        fprintf(stderr, \"" << base << ": some resources could not be loaded from %s\\n\", resDir);\n"
          << "    }\n"
          << "    return host.run(); // until the window is closed\n}\n";
        files.push_back({ opt.outDir + "/" + base + "_main.cpp", m.str(), true, ExUiCodegenFile::Main, cls, {} });
    }
    return true;
}

static bool readFile(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::in | std::ios::binary);
    if (!in) {
        return false;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

static bool writeFile(const std::string& path, const std::string& content, std::string& err) {
    std::ofstream out(path, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out) {
        err = "cannot write " + path;
        return false;
    }
    out << content;
    if (!out) {
        err = "write failed: " + path;
        return false;
    }
    return true;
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

std::vector<std::string> ExUiCodegen::mergeStub(const ExUiCodegenFile& f, std::string& existing) {
    std::vector<std::string> added;
    if (f.kind == ExUiCodegenFile::StubSource) {
        for (const std::string& h : f.handlers) {
            if (!mentionsCall(existing, h, "::")) {
                if (!existing.empty() && existing.back() != '\n') {
                    existing += "\n";
                }
                existing += "\nvoid " + f.className + "::" + h + "(ExUiWidget& sender, int32 value) {\n"
                            "    dprint(\"" + h + ": %s value=%d\\n\", sender.getId().c_str(), value);\n}\n";
                added.push_back(h);
            }
        }
    } else if (f.kind == ExUiCodegenFile::StubHeader) {
        const size_t cls = existing.find("class " + f.className);
        const size_t end = (cls == std::string::npos) ? std::string::npos : existing.find("\n};", cls);
        if (end == std::string::npos) {
            return added; // not the layout we wrote: leave the user's header alone
        }
        const std::string body = existing.substr(cls, end - cls);
        std::string decl;
        for (const std::string& h : f.handlers) {
            if (!mentionsCall(body, h, "")) {
                decl += "    void " + h + "(ExUiWidget& sender, int32 value) override;\n";
                added.push_back(h);
            }
        }
        if (!decl.empty()) {
            if (body.find("protected:") == std::string::npos) {
                decl = "protected:\n" + decl;
            }
            existing.insert(end + 1, decl);
        }
    }
    return added;
}

bool ExUiCodegen::write(const std::vector<ExUiCodegenFile>& files, const ExUiCodegenOptions& opt,
                        ExUiCodegenResult& result, std::string& err) {
    for (const ExUiCodegenFile& f : files) {
        if (f.userCode && !opt.force && exuiFileExists(f.path)) {
            std::string existing;
            std::vector<std::string> added;
            if ((f.kind == ExUiCodegenFile::StubHeader || f.kind == ExUiCodegenFile::StubSource) &&
                readFile(f.path, existing)) {
                added = mergeStub(f, existing);
            }
            if (added.empty()) {
                result.kept.push_back(f.path);
                continue;
            }
            if (!writeFile(f.path, existing, err)) {
                return false;
            }
            result.updated.push_back(f.path);
            if (f.kind == ExUiCodegenFile::StubSource) {
                result.added.insert(result.added.end(), added.begin(), added.end());
            }
            continue;
        }
        if (!writeFile(f.path, f.content, err)) {
            return false;
        }
        result.written.push_back(f.path);
    }
    return true;
}

bool ExUiCodegen::write(const std::vector<ExUiCodegenFile>& files, const ExUiCodegenOptions& opt,
                        std::vector<std::string>& written, std::vector<std::string>& kept, std::string& err) {
    ExUiCodegenResult r;
    const bool ok = write(files, opt, r, err);
    written = r.written;
    kept = r.kept;
    kept.insert(kept.end(), r.updated.begin(), r.updated.end());
    return ok;
}
