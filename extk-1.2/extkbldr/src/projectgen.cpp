/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "builder.h"

#include <algorithm>
#include <filesystem>
#include <sstream>

std::string etBuilderSourceDir() {
    // Prefer the tree containing this binary when a whole checkout was moved or copied.
    const auto hasToolkit = [](const std::string& dir) {
        return etFileExists(etJoinPath(dir, "libextk/etbuilder.h")) &&
               etFileExists(etJoinPath(dir, "libex2/ex2.h"));
    };
    for (std::string dir = etExeDir(); !dir.empty();) {
        if (hasToolkit(dir)) return dir;
        const std::string parent = etDirName(dir);
        if (parent == dir || parent == ".") break;
        dir = parent;
    }
#ifdef ET_SOURCE_ROOT
    // External OUTDIR builds do not have a source tree above the executable.
    if (hasToolkit(ET_SOURCE_ROOT)) return ET_SOURCE_ROOT;
#endif
    return {};
}

namespace {

bool writeGenerated(const std::vector<EtCodegenFile>& files, const EtCodegenOptions& opt,
                    EtCodegenResult& result, std::string& err) {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::u8path(opt.outDir), ec);
    if (ec) {
        err = "cannot create output directory " + opt.outDir + ": " + ec.message();
        return false;
    }
    return EtCodegen::write(files, opt, result, err);
}

std::string baseName(const std::string& path, const EtCodegenOptions& opt) {
    if (!opt.baseName.empty()) return opt.baseName;
    return std::string(ExPath::fileStem(path));
}

bool validBase(const std::string& base, bool screen = false) {
    if (base.empty() || base.front() == '-' || base == "." || base == "..") return false;
    return std::all_of(base.begin(), base.end(), [screen](unsigned char c) {
        // Preserve UTF-8 screen filenames. Project launch names retain their stricter syntax.
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
               c == '-' || c == '_' || (screen && (c >= 0x80 || c == ' ' || c == '.'));
    });
}

// Emit short append statements so large documents do not hit compiler literal limits.
void emitXml(std::ostream& out, const std::string& xml, const char* variable, const char* indent) {
    for (size_t first = 0; first < xml.size();) {
        size_t end = std::min(first + 800, xml.size());
        while (end < xml.size() && (static_cast<unsigned char>(xml[end]) & 0xC0U) == 0x80U) ++end;
        out << indent << variable << " += " << etCppString(xml.substr(first, end - first)) << ";\n";
        first = end;
    }
}

#ifndef WIN32
std::string makeValue(const std::string& value, bool escapeSpaces = false) {
    std::string out;
    for (char c : value) {
        if (c == '$') out += '$';
        if (c == '#' || (escapeSpaces && c == ' ')) out += '\\';
        out += c;
    }
    return out;
}

// Derive the translation units from the actual outputs, including optional screen stubs.
void appendMakefile(const std::string& base, const EtCodegenOptions& opt, std::vector<EtCodegenFile>& files) {
    const std::string target = makeValue(base, true);
    std::string sources, headers;
    for (const auto& file : files) {
        const std::string name = etBaseName(file.path);
        (ExPath::extension(name) == "cpp" ? sources : headers) += " " + makeValue(name, true);
    }

    std::ostringstream out;
    const std::string root = etBuilderSourceDir();
#ifdef ET_BUILD_RELEASE
    const bool release = ET_BUILD_RELEASE != 0;
#else
    const bool release = false;
#endif
    out << "# Created once by extkbldr. Set EXTK to extk-1.2 and OUTDIR to the archive directory.\n";
#if defined(ET_BUILD_OUT) && defined(ET_SOURCE_ROOT)
    // Preserve custom build paths only for the original toolkit. Standard paths
    // follow RELEASE_BUILD even when the generated makefile switches variants.
    if (root == ET_SOURCE_ROOT && etJoinPath(root, release ? "out/rel" : "out/dbg") != ET_BUILD_OUT) {
        out << "ifndef EXTK\nOUTDIR ?= " << makeValue(ET_BUILD_OUT) << "\nendif\n";
    }
#endif
    out << "EXTK ?= " << makeValue(root.empty() ? "." : root) << '\n';
#ifdef ET_BUILD_CONF
    out << "CONF ?= " << ET_BUILD_CONF << '\n';
#elif defined(CONF_X11)
    out << "CONF ?= _x11\n";
#else
    out << "CONF ?= _fb0\n";
#endif
#ifdef ET_BUILD_MACH
    out << "MACH ?= " << ET_BUILD_MACH << '\n';
#else
    out << "MACH ?= _x64\n";
#endif
    out << "RELEASE_BUILD ?= " << (release ? 'y' : 'n') << '\n';
    out << R"mk(OUTDIR ?= $(EXTK)/out/$(if $(filter y,$(RELEASE_BUILD)),rel,dbg)
SUFFIX = $(CONF)$(MACH)
quote = '$(subst ','"'"',$(1))'
empty :=
space := $(empty) $(empty)
prereq = $(subst ;,\;,$(subst |,\|,$(subst :,\:,$(subst $(space),\$(space),$(1)))))
EXTK_LIB = $(OUTDIR)/libextk$(SUFFIX).a
EX2_LIB = $(OUTDIR)/libex2$(SUFFIX).a
CPPFLAGS += -I$(call quote,$(EXTK)/libextk) -I$(call quote,$(EXTK)/libex2)
CPPFLAGS += $(if $(filter _x11,$(CONF)),-DCONF_X11)
CPPFLAGS += $(if $(filter _arm _a64,$(MACH)),-DSTDCPP_EABI)
CXXFLAGS += -std=c++17 -Wall $(if $(filter y,$(RELEASE_BUILD)),-O2 -D_FORTIFY_SOURCE=2,-O0 -g)
LIBS = $(call quote,$(EXTK_LIB)) $(call quote,$(EX2_LIB)) \
       $(if $(filter _x11,$(CONF)),-lX11) -lcairo -lpthread -lm -lz -lpng16 -ljpeg \
       -lpixman-1 -lfreetype -lfontconfig -lharfbuzz -licui18n -licuuc -licudata
)mk"
        << "SRCS =" << sources << "\n\n"
        << ".DEFAULT_GOAL := " << target << "\n"
        << target << ": $(SRCS)" << headers << " $(call prereq,$(EXTK_LIB)) $(call prereq,$(EX2_LIB))\n"
        << "\t$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SRCS) $(LDFLAGS) $(LIBS) -o $(call quote,$@)\n";
    if (base != "clean") out << "\n.PHONY: clean\nclean:\n\t$(RM) " << target << "\n";
    files.push_back({etJoinPath(opt.outDir, base + ".mk"), out.str(), true, EtCodegenFile::Main, {}, {}});
}
#endif

} // namespace

bool generateScreen(const EtModel& model, const EtCodegenOptions& opt, EtCodegenResult& result,
                    std::string& err) {
    std::vector<EtCodegenFile> files;
    if (!EtCodegen::generate(model, opt, files, err)) return false;
#ifndef WIN32
    if (opt.mainFile) {
        const std::string base = baseName(model.path, opt);
        if (!validBase(base, true)) {
            err = "invalid screen makefile name, choose a simple filename using --name";
            return false;
        }
        appendMakefile(base, opt, files);
    }
#endif
    return writeGenerated(files, opt, result, err);
}

bool resolveProjectCodegenNames(const EtProject& project, const EtCodegenOptions& opt,
                                ProjectCodegenNames& names, std::string& err) {
    std::string base = baseName(project.path, opt);
    if (opt.baseName.empty() && !validBase(base)) base = project.startup + "_app";
    if (!validBase(base)) {
        err = "invalid output name, use --name with letters, digits, underscores or hyphens";
        return false;
    }
    const std::string cls = opt.className.empty() ? EtCodegen::pascalCase(base) + "Project" : opt.className;
    if (!etIsIdentifier(cls) || cls == "load" || cls == "resourceDir") {
        err = "invalid project class name '" + cls + "'";
        return false;
    }
    names = {base, cls};
    return true;
}

bool generateProject(const EtProject& project, const EtCodegenOptions& opt, EtCodegenResult& result,
                     std::string& err) {
    ProjectCodegenNames names;
    if (!resolveProjectCodegenNames(project, opt, names, err)) return false;
    const auto& base = names.base;
    const auto& cls = names.type;
    const std::string qualified = "extkbldr_generated::" + cls;
    const EtProjectModule* start = project.module(project.startup);
    if (start == nullptr || !start->model.ok()) {
        err = "project has no valid startup screen";
        return false;
    }
    const std::string generated = base + "_project";
    const std::string guard = EtCodegen::includeGuard(generated);
    const std::string assetBase = opt.resDir.empty() ? etAbsolutePath(etDirName(project.path)) : opt.resDir;
    std::ostringstream header, source;
    header << "// Generated by extkbldr. Do not edit.\n"
           << "#ifndef " << guard << "\n#define " << guard << "\n\n#include <etbuilder.h>\n\n"
           << "namespace extkbldr_generated {\n\n"
           << "struct " << cls << " {\n"
           << "    static const char* resourceDir();\n"
           << "    static bool load(::EtProject& out, const ::std::string& resourceDir, ::std::string& err);\n"
           << "};\n\n} // namespace extkbldr_generated\n\n#endif//" << guard << "\n";
    source << "// Generated by extkbldr. Do not edit.\n#include \"" << generated << ".h\"\n"
           << "\n"
           << "const char* " << qualified << "::resourceDir() { return " << etCppString(assetBase) << "; }\n\n"
           << "bool " << qualified << "::load(::EtProject& out, const ::std::string& resourceDir, ::std::string& err) {\n"
           << "    ::std::string manifest;\n";
    emitXml(source, project.toXml(), "manifest", "    ");
    source << "    const auto read = [](const ::std::string& file, ::std::string& xml) {\n";
    for (const EtProjectModule& module : project.modules) {
        source << "        if (file == " << etCppString(module.file) << ") {\n            xml.clear();\n";
        emitXml(source, module.xml, "xml", "            ");
        source << "            return true;\n        }\n";
    }
    source << "        return false;\n    };\n"
           << "    return ::EtProject::parse(manifest, ::etJoinPath(resourceDir, " << etCppString(etBaseName(project.path))
           << "), out, err, read);\n}\n";

    std::vector<EtCodegenFile> files{
        {etJoinPath(opt.outDir, generated + ".h"), header.str(), false},
        {etJoinPath(opt.outDir, generated + ".cpp"), source.str(), false},
    };
    if (opt.mainFile) {
        std::ostringstream main;
        main << "// Created once by extkbldr. Add your application logic here.\n"
             << "#include \"" << generated << ".h\"\n#include <cstdio>\n\n"
             << "static int runWindow(int argc, char* argv[]) {\n"
             << "    EtHost host;\n    EtProject project;\n    std::string err;\n"
             << "    const std::string dir = argc > 1 ? argv[1] : " << qualified << "::resourceDir();\n"
             << "    if (!" << qualified << "::load(project, dir, err)) {\n"
             << "        std::fprintf(stderr, \"%s\\n\", err.c_str());\n        return host.finish(1);\n    }\n"
             << "    const auto& start = *project.module(project.startup)->model.root;\n"
             << "    const std::string title = project.title.empty() ? project.startup : project.title;\n"
             << "    if (!host.open(title, start.intProp(\"w\", 0), start.intProp(\"h\", 0), EtHost::Resizable)) {\n"
             << "        return host.finish(1);\n    }\n"
             << "    struct ProjectView final : EtProjectView {\n"
             << "        uint32 onResize(EtHost*, const EtHostSize* size) {\n"
             << "            resize(size->width, size->height);\n"
             << "            return Ex_Continue;\n        }\n    } app;\n"
             << "    app.onModule = [](const std::string&, EtDoc& doc) {\n"
             << "        const std::string report = doc.report();\n"
             << "        if (!report.empty()) std::fputs(report.c_str(), stderr);\n"
             << "        // Use doc.bind(\"handlerName\", ...) here for application callbacks.\n    };\n"
             << "    app.onError = [](const std::string& error) { std::fprintf(stderr, \"%s\\n\", error.c_str()); };\n"
             << "    if (!app.build(project, host.window(), err)) {\n"
             << "        std::fprintf(stderr, \"%s\\n\", err.c_str());\n        app.reset();\n        return host.finish(1);\n    }\n"
             << "    if (!host.onResize.link(&app, &ProjectView::onResize).linked()) {\n"
             << "        app.reset();\n        return host.finish(1);\n    }\n"
             << "    const int rc = EtHost::mainLoop();\n    app.reset();\n    return host.finish(rc);\n}\n\n"
             << "int main(int argc, char* argv[]) {\n"
             << "    EtHost app(argc, argv);\n"
             << "    return app.finish(EtHost::runGui([&] { return runWindow(argc, argv); }));\n}\n";
        files.push_back({etJoinPath(opt.outDir, base + "_main.cpp"), main.str(), true, EtCodegenFile::Main, {}, {}});
#ifndef WIN32
        appendMakefile(base, opt, files);
#endif
    }
    return writeGenerated(files, opt, result, err);
}
