/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 * The ExTk templates emitted by this generator are also available under MIT.
 */

#include "builder.h"
#include <extemplatenotice_p.h>

#include <algorithm>
#include <filesystem>
#include <sstream>

std::string exBuilderSourceDir() {
    // Prefer the tree containing this binary when a whole checkout was moved or copied.
    const auto hasToolkit = [](const std::string& dir) {
        return exFileExists(exJoinPath(dir, "libex2/exux/exbuilder.h")) &&
               exFileExists(exJoinPath(dir, "libex2/extk/extk2.h"));
    };
    for (std::string dir = exExeDir(); !dir.empty();) {
        if (hasToolkit(dir)) return dir;
        const std::string parent = exDirName(dir);
        if (parent == dir || parent == ".") break;
        dir = parent;
    }
#ifdef EX_SOURCE_ROOT
    // External OUTDIR builds do not have a source tree above the executable.
    if (hasToolkit(EX_SOURCE_ROOT)) return EX_SOURCE_ROOT;
#endif
    return {};
}

namespace {

bool writeGenerated(const std::vector<ExCodegenFile>& files, const ExCodegenOptions& opt,
                    ExCodegenResult& result, std::string& err) {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::u8path(opt.outDir), ec);
    if (ec) {
        err = "cannot create output directory " + opt.outDir + ": " + ec.message();
        return false;
    }
    return ExCodegen::write(files, opt, result, err);
}

std::string baseName(const std::string& path, const ExCodegenOptions& opt) {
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
        out << indent << variable << " += " << exCppString(xml.substr(first, end - first)) << ";\n";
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
void appendMakefile(const std::string& base, const ExCodegenOptions& opt, std::vector<ExCodegenFile>& files) {
    const std::string target = makeValue(base, true);
    std::string sources, headers;
    for (const auto& file : files) {
        const std::string name = exBaseName(file.path);
        (ExPath::extension(name) == "cpp" ? sources : headers) += " " + makeValue(name, true);
    }

    std::ostringstream out;
    const std::string root = exBuilderSourceDir();
#ifdef EX_BUILD_RELEASE
    const bool release = EX_BUILD_RELEASE != 0;
#else
    const bool release = false;
#endif
    exWriteTemplateNotice(out, "#");
    out << "# Created once by extkbldr. Set EXTK to extk-1.2 and OUTDIR to the archive directory.\n";
#if defined(EX_BUILD_OUT) && defined(EX_SOURCE_ROOT)
    // Preserve custom build paths only for the original toolkit. Standard paths
    // follow RELEASE_BUILD even when the generated makefile switches variants.
    if (root == EX_SOURCE_ROOT && exJoinPath(root, release ? "out/rel" : "out/dbg") != EX_BUILD_OUT) {
        out << "ifndef EXTK\nOUTDIR ?= " << makeValue(EX_BUILD_OUT) << "\nendif\n";
    }
#endif
    out << "EXTK ?= " << makeValue(root.empty() ? "." : root) << '\n';
#ifdef EX_BUILD_CONF
    out << "CONF ?= " << EX_BUILD_CONF << '\n';
#elif defined(CONF_X11)
    out << "CONF ?= _x11\n";
#else
    out << "CONF ?= _fb0\n";
#endif
#ifdef EX_BUILD_MACH
    out << "MACH ?= " << EX_BUILD_MACH << '\n';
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
EX_INCS += -I$(call quote,$(EXTK)/libex2/excu) -I$(call quote,$(EXTK)/libex2/exgl)
EX_INCS += -I$(call quote,$(EXTK)/libex2/extk) -I$(call quote,$(EXTK)/libex2/exux)
EX_INCS += $(if $(filter _x11,$(CONF)),-DCONF_X11)
EX_INCS += $(if $(filter _arm _a64,$(MACH)),-DSTDCPP_EABI)
EX_CXXFLAGS = -std=c++17 -Wall $(if $(filter y,$(RELEASE_BUILD)),-O2 -D_FORTIFY_SOURCE=2,-O0 -g)
LIBS = $(call quote,$(EXTK_LIB)) $(call quote,$(EX2_LIB)) \
       $(if $(filter _x11,$(CONF)),-lX11) -lpthread -lm -lz -lpng16 -ljpeg \
       -lfreetype -licuuc
)mk"
        << "APP := " << makeValue(base) << "\n"
        << "SRCS =" << sources << "\n"
        << ".DEFAULT_GOAL := " << target << "\n"
        << R"mk(
# Compare public settings when using archives with build metadata. Older
# installations have neither file and still accept explicit compiler flags.
ifneq ($(MAKECMDGOALS),clean)
ABI = $(file <$(EX2_LIB).abi)
USER_FLAGS = $(subst -U ,-U,$(subst -D ,-D,$(strip $(CPPFLAGS) $(CXXFLAGS))))
PPOLL = $(lastword $(filter -DIOMUX_PPOLL -DIOMUX_PPOLL=% -UIOMUX_PPOLL,$(USER_FLAGS)))
RTTI = $(lastword $(filter -frtti -fno-rtti,$(USER_FLAGS)))
EX_FLAGS = $(if $(PPOLL),,$(if $(filter ppoll,$(ABI)),-DIOMUX_PPOLL)) \
           $(if $(RTTI),,$(if $(filter no-rtti,$(ABI)),-fno-rtti))
APP_ABI = $(SUFFIX) $(if $(filter y,$(RELEASE_BUILD)),release,debug) \
          $(if $(filter -D%,$(PPOLL) $(EX_FLAGS)),ppoll,epoll) \
          $(if $(filter -fno-rtti,$(RTTI) $(EX_FLAGS)),no-rtti,rtti)
check_abi = $(if $(findstring |$(1)|,|$(ABI)|),,$(error $(2) settings '$(1)' disagree with libex2 '$(ABI)'))
check_flags = $(if $(filter -DEX_CORE_ONLY -DEX_CORE_ONLY=%,$(USER_FLAGS)),$(error EX_CORE_ONLY is for console builds)) \
              $(call check_abi,$(file <$(EXTK_LIB).abi),libextk) \
              $(if $(ABI),$(call check_abi,$(APP_ABI),Application))
endif

# Keep a single executable name. Recompile on compiler changes, relink on
# linker or source list changes, and leave both stamps untouched otherwise.
OBJS = $(SRCS:.cpp=.cpp.o)
DEPS = $(OBJS:.o=.o.d)
COMPILE = $(CXX) $(EX_INCS) $(CPPFLAGS) $(EX_CXXFLAGS) $(CXXFLAGS) $(EX_FLAGS)
LINK = $(CXX) $(EX_CXXFLAGS) $(CXXFLAGS) $(OBJS) $(LDFLAGS) $(LIBS)
COMPILE_KEY = $(SUFFIX) $(COMPILE)
COMPILE_FILE := .$(APP).compile
LINK_FILE := .$(APP).link
# Evaluate the same commands as the recipes, including options appended below.
.SECONDEXPANSION:
.PHONY: .extk-changed
changed = $(shell printf '%s\n' $(call quote,$(1)) | cmp -s - $(call quote,$(2)) || echo .extk-changed)
$(call prereq,$(COMPILE_FILE)): $$(check_flags) $$(call changed,$$(COMPILE_KEY),$$(COMPILE_FILE))
	@printf '%s\n' $(call quote,$(COMPILE_KEY)) > $(call quote,$@.tmp)
	@mv -f $(call quote,$@.tmp) $(call quote,$@)
$(call prereq,$(LINK_FILE)): $$(call changed,$$(LINK),$$(LINK_FILE))
	@printf '%s\n' $(call quote,$(LINK)) > $(call quote,$@.tmp)
	@mv -f $(call quote,$@.tmp) $(call quote,$@)
$(OBJS): $(call prereq,$(COMPILE_FILE))
%.cpp.o: %.cpp
	$(COMPILE) -MMD -MP -MF $(call quote,$@.d) -MQ $(call quote,$@) -c $(call quote,$<) -o $(call quote,$@)
)mk"
        << target << ": $(OBJS)" << headers << " $(call prereq,$(LINK_FILE))"
        << " $$(call prereq,$$(EXTK_LIB)) $$(call prereq,$$(EX2_LIB))\n"
        << "\t$(LINK) -o $(call quote,$@)\n"
        << "-include $(DEPS)\n";
    if (base != "clean") {
        out << "\n.PHONY: clean\nclean:\n\t$(RM) " << target << " $(OBJS) $(DEPS)"
            << " $(call quote,$(COMPILE_FILE)) $(call quote,$(LINK_FILE))\n";
    }
    files.push_back({exJoinPath(opt.outDir, base + ".mk"), out.str(), true, ExCodegenFile::Main, {}, {}});
}
#endif

} // namespace

bool generateScreen(const ExModel& model, const ExCodegenOptions& opt, ExCodegenResult& result,
                    std::string& err) {
    std::vector<ExCodegenFile> files;
    if (!ExCodegen::generate(model, opt, files, err)) return false;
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

bool resolveProjectCodegenNames(const ExProject& project, const ExCodegenOptions& opt,
                                ProjectCodegenNames& names, std::string& err) {
    std::string base = baseName(project.path, opt);
    if (opt.baseName.empty() && !validBase(base)) base = project.startup + "_app";
    if (!validBase(base)) {
        err = "invalid output name, use --name with letters, digits, underscores or hyphens";
        return false;
    }
    const std::string cls = opt.className.empty() ? ExCodegen::pascalCase(base) + "Project" : opt.className;
    if (!exIsIdentifier(cls) || cls == "load" || cls == "resourceDir") {
        err = "invalid project class name '" + cls + "'";
        return false;
    }
    names = {base, cls};
    return true;
}

bool generateProject(const ExProject& project, const ExCodegenOptions& opt, ExCodegenResult& result,
                     std::string& err) {
    ProjectCodegenNames names;
    if (!resolveProjectCodegenNames(project, opt, names, err)) return false;
    const auto& base = names.base;
    const auto& cls = names.type;
    const std::string qualified = "extkbldr_generated::" + cls;
    const ExProjectModule* start = project.module(project.startup);
    if (start == nullptr || !start->model.ok()) {
        err = "project has no valid startup screen";
        return false;
    }
    const std::string generated = base + "_project";
    const std::string guard = ExCodegen::includeGuard(generated);
    const std::string assetBase = opt.resDir.empty() ? exAbsolutePath(exDirName(project.path)) : opt.resDir;
    std::ostringstream header, source;
    exWriteTemplateNotice(header);
    header << "// Generated by extkbldr. Do not edit.\n"
           << "#ifndef " << guard << "\n#define " << guard << "\n\n#include <exbuilder.h>\n\n"
           << "namespace extkbldr_generated {\n\n"
           << "struct " << cls << " {\n"
           << "    static const char* resourceDir();\n"
           << "    static bool load(::ExProject& out, const ::std::string& resourceDir, ::std::string& err);\n"
           << "};\n\n} // namespace extkbldr_generated\n\n#endif//" << guard << "\n";
    exWriteTemplateNotice(source);
    source << "// Generated by extkbldr. Do not edit.\n#include \"" << generated << ".h\"\n"
           << "\n"
           << "const char* " << qualified << "::resourceDir() { return " << exCppString(assetBase) << "; }\n\n"
           << "bool " << qualified << "::load(::ExProject& out, const ::std::string& resourceDir, ::std::string& err) {\n"
           << "    ::std::string manifest;\n";
    emitXml(source, project.toXml(), "manifest", "    ");
    source << "    const auto read = [](const ::std::string& file, ::std::string& xml) {\n";
    for (const ExProjectModule& module : project.modules) {
        source << "        if (file == " << exCppString(module.file) << ") {\n            xml.clear();\n";
        emitXml(source, module.xml, "xml", "            ");
        source << "            return true;\n        }\n";
    }
    source << "        return false;\n    };\n"
           << "    return ::ExProject::parse(manifest, ::exJoinPath(resourceDir, " << exCppString(exBaseName(project.path))
           << "), out, err, read);\n}\n";

    std::vector<ExCodegenFile> files{
        {exJoinPath(opt.outDir, generated + ".h"), header.str(), false},
        {exJoinPath(opt.outDir, generated + ".cpp"), source.str(), false},
    };
    if (opt.mainFile) {
        std::ostringstream main;
        exWriteTemplateNotice(main);
        main << "// Created once by extkbldr. Add your application logic here.\n"
             << "#include \"" << generated << ".h\"\n#include <cstdio>\n\n"
             << "static int runWindow(int argc, char* argv[]) {\n"
             << "    ExHost host;\n    ExProject project;\n    std::string err;\n"
             << "    const std::string dir = argc > 1 ? argv[1] : " << qualified << "::resourceDir();\n"
             << "    if (!" << qualified << "::load(project, dir, err)) {\n"
             << "        std::fprintf(stderr, \"%s\\n\", err.c_str());\n        return host.finish(1);\n    }\n"
             << "    const auto& start = *project.module(project.startup)->model.root;\n"
             << "    const std::string title = project.title.empty() ? project.startup : project.title;\n"
             << "    if (!host.open(title, start.intProp(\"w\", 0), start.intProp(\"h\", 0), ExHost::Resizable)) {\n"
             << "        return host.finish(1);\n    }\n"
             << "    struct ProjectView final : ExProjectView {\n"
             << "        uint32 onResize(ExHost*, const ExHostSize* size) {\n"
             << "            resize(size->width, size->height);\n"
             << "            return Ex_Continue;\n        }\n    } app;\n"
             << "    app.onModule = [](const std::string&, ExDoc& doc) {\n"
             << "        const std::string report = doc.report();\n"
             << "        if (!report.empty()) std::fputs(report.c_str(), stderr);\n"
             << "        // Use doc.bind(\"handlerName\", ...) here for application callbacks.\n    };\n"
             << "    app.onError = [](const std::string& error) { std::fprintf(stderr, \"%s\\n\", error.c_str()); };\n"
             << "    if (!app.build(project, host.window(), err)) {\n"
             << "        std::fprintf(stderr, \"%s\\n\", err.c_str());\n        app.reset();\n        return host.finish(1);\n    }\n"
             << "    if (!host.onResize.link(&app, &ProjectView::onResize).linked()) {\n"
             << "        app.reset();\n        return host.finish(1);\n    }\n"
             << "    const int rc = ExHost::mainLoop();\n    app.reset();\n    return host.finish(rc);\n}\n\n"
             << "int main(int argc, char* argv[]) {\n"
             << "    ExHost app(argc, argv);\n"
             << "    return app.finish(ExHost::runGui([&] { return runWindow(argc, argv); }));\n}\n";
        files.push_back({exJoinPath(opt.outDir, base + "_main.cpp"), main.str(), true, ExCodegenFile::Main, {}, {}});
#ifndef WIN32
        appendMakefile(base, opt, files);
#endif
    }
    return writeGenerated(files, opt, result, err);
}
