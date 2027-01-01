/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 * The ExTk templates emitted by this generator are also available under MIT.
 */

#include "builder.h"
#include <excodegen_p.h>
#include <exmodule.h>
#include <explat.h>
#include <exproject_p.h>
#include <extemplatenotice_p.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string_view>

std::string exBuilderSourceDir() {
    // Prefer the tree containing this binary when a whole checkout was moved or copied.
    const auto hasToolkit = [](const std::string& dir) {
        return exFileExists(ExPath::join(dir, "libex2/exux/exbuilder.h")) &&
               exFileExists(ExPath::join(dir, "libex2/extk/extk2.h"));
    };
    std::string dir(ExModule::getPath());
    if (dir.empty()) dir = ".";
    for (;;) {
        if (hasToolkit(dir)) return dir;
        const auto parent = ExPath::dirName(dir);
        if (parent == dir || parent == ".") break;
        dir.resize(parent.size());
    }
#ifdef EX_SOURCE_ROOT
    // External OUTDIR builds do not have a source tree above the executable.
    if (hasToolkit(EX_SOURCE_ROOT)) return EX_SOURCE_ROOT;
#endif
    return {};
}

namespace {

// Resolve paths such as new/../file against the same directories that writes will use.
bool prepareOutputDirectory(const std::string& dir, std::string& err) {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::u8path(dir), ec);
    if (!ec) return true;
    err = "cannot create output directory " + dir + ": " + ec.message();
    return false;
}

// An executable can have the name of a different document or a user's source.
// Only reuse a Linux build with its own makefile and build records. Older
// makefiles kept their link command next to the executable.
bool checkBuildPaths(const std::string& makefile, const std::string& base, std::string& err) {
    namespace fs = std::filesystem;
    const auto dir = fs::u8path(makefile).parent_path();
    const auto app = dir / fs::u8path(base);
    const auto state = dir / fs::u8path("." + base + ".build");
    const auto conflict = [&](const fs::path& path) {
        err = "output conflict: " + path.u8string() + " is not a known build output; choose another name or directory";
        return false;
    };
    std::error_code ec;
    const auto status = fs::symlink_status(state, ec);
    const bool managed = status.type() != fs::file_type::not_found;
    if (managed) {
        std::string owner;
        if (!fs::is_directory(status) || !exReadTextFile((state / "owner").u8string(), owner) ||
            owner != "extkbldr " + base + "\n") return conflict(state);
    }
    const auto target = fs::symlink_status(app, ec);
    if (target.type() == fs::file_type::not_found) return true;
    if (!fs::is_regular_file(target)) return conflict(app);
    std::string rules;
    if (!exReadTextFile(makefile, rules) || rules.find("\nAPP := " + base + "\n") == rules.npos ||
        rules.find("# Created once by extkbldr.") == rules.npos) return conflict(app);
    if (managed) {
        if (!fs::is_regular_file(state / "program.cksum", ec)) return conflict(app);
    } else {
        std::string link;
        if (!exReadTextFile((dir / fs::u8path("." + base + ".link")).u8string(), link) ||
            link.find("_main.cpp.o") == link.npos) return conflict(app);
    }
    char magic[4];
    std::ifstream binary(app, std::ios::binary);
    if (!binary.read(magic, sizeof(magic)) || std::string_view(magic, sizeof(magic)) != "\177ELF") {
        return conflict(app);
    }
    return true;
}

// --force can replace generated files, never the documents they came from.
// Include the paths that the generated Makefile writes or removes on clean.
bool checkInputPaths(const std::vector<ExCodegenFile>& files, const std::string& document,
                     const std::vector<ExProjectModule>& modules, std::string& err) {
    const auto check = [&](const std::string& path) {
        const auto sameModule = [&](const ExProjectModule& module) { return exSameFile(path, module.path); };
        if (!exSameFile(path, document) && std::none_of(modules.begin(), modules.end(), sameModule)) return true;
        err = "output conflict: " + path + " is an input document; choose another name or directory";
        return false;
    };
    for (const auto& file : files) {
        if (!check(file.path)) return false;
        if (ExPath::extension(file.path) != "mk") continue;
        const std::string base(ExPath::fileStem(file.path));
        const auto dir = ExPath::dirName(file.path);
        if (!check(ExPath::join(dir, base)) || !checkBuildPaths(file.path, base, err)) return false;
        const std::string state = ExPath::join(dir, "." + base + ".build");
        for (const char* name : {"owner", "program.cksum", "program.tmp", "compile", "compile.tmp", "link", "link.tmp"}) {
            if (!check(ExPath::join(state, name))) return false;
        }
        // Check legacy paths too, since an existing user makefile is preserved.
        for (const char* suffix : {".compile", ".link"}) {
            const std::string stamp = ExPath::join(dir, "." + base + suffix);
            if (!check(stamp) || !check(stamp + ".tmp")) return false;
        }
        for (const auto& source : files) {
            if (ExPath::extension(source.path) != "cpp") continue;
            const std::string object = ExPath::join(state, std::string(ExPath::baseName(source.path)) + ".o");
            if (!check(object) || !check(object + ".d") ||
                !check(source.path + ".o") || !check(source.path + ".o.d")) return false;
        }
    }
    return true;
}

#ifndef WIN32
std::string baseName(const std::string& path, const ExCodegenOptions& opt) {
    if (!opt.baseName.empty()) return opt.baseName;
    return std::string(ExPath::fileStem(path));
}
#endif

bool validBase(const std::string& base, bool filename = false) {
    if (base.empty() || base.front() == '-' || base == "." || base == "..") return false;
    return std::all_of(base.begin(), base.end(), [filename](unsigned char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
               c == '-' || c == '_' || (filename && (c >= 0x80 || c == ' ' || c == '.'));
    });
}

std::string encodedName(const std::string& stem) {
    static constexpr char hex[] = "0123456789abcdef";
    std::string base = "app_";
    for (const unsigned char c : stem) {
        base += hex[c >> 4];
        base += hex[c & 15];
    }
    return base;
}

std::string projectBase(const std::string& stem) {
    // Keep ordinary UTF-8 names readable. Make strips surrounding spaces.
    if (validBase(stem, true) && stem.front() != ' ' && stem.back() != ' ') return stem;
    return encodedName(stem);
}

std::string projectOrigin(const std::string& path, const std::string& outDir) {
    // Preserve the relationship when the project and output tree move together.
    namespace fs = std::filesystem;
    std::error_code ec;
    const auto source = fs::absolute(fs::u8path(path), ec);
    if (ec) return exCppString(ExPath::absolute(path));
    const auto base = fs::absolute(fs::u8path(outDir), ec);
    const auto relative = ec ? fs::path() : fs::relative(source, base, ec);
    return exCppString((ec || relative.empty() ? source : relative).generic_u8string());
}

// The same output name may be requested for different manifests, even with
// --name. Check the entire set before replacing data or reusing user code.
bool checkProjectOutputs(const std::vector<ExCodegenFile>& files, const std::string& owner,
                         const std::string& legacyDir, const std::string& legacyFile, std::string& err) {
    std::string unknownHeader, unknownLauncher;
    bool knownData = false, knownLauncher = false, legacyLauncher = false;
    for (const auto& file : files) {
        if (!exFileExists(file.path)) continue;
        std::string text;
        if (!exReadTextFile(file.path, text)) {
            err = "cannot read " + file.path;
            return false;
        }
        const bool makefile = ExPath::extension(file.path) == "mk";
        const std::string prefix = makefile ? "\n# extkbldr project: " : "\n// extkbldr project: ";
        const auto pos = text.find(prefix);
        if (pos != text.npos) {
            const auto begin = pos + prefix.size();
            if (text.substr(begin, text.find_first_of("\r\n", begin) - begin) != owner) {
                err = "output conflict: " + file.path + " belongs to another project; choose another name or directory";
                return false;
            }
            if (file.userCode) knownLauncher = true;
            else knownData = true;
        } else if (file.userCode) {
            // A user may replace main() completely. Require evidence from
            // the launcher pair, even if a prior gen wrote the data alone.
            unknownLauncher = file.path;
            const bool legacy = makefile
                ? text.find("# Created once by extkbldr.") != text.npos && text.find("_project.cpp") != text.npos
                : text.find("// Created once by extkbldr. Add your application logic here.") != text.npos;
            legacyLauncher = legacyLauncher || legacy;
        } else if (ExPath::extension(file.path) == "cpp") {
            // Before ownership markers, the generated source embedded both paths.
            if (text.find(legacyDir) == text.npos || text.find(legacyFile) == text.npos) {
                err = "output conflict: cannot identify the project for " + file.path;
                return false;
            }
            knownData = true;
        } else {
            unknownHeader = file.path;
        }
    }
    if (knownData) unknownHeader.clear();
    if (knownLauncher || (knownData && legacyLauncher)) unknownLauncher.clear();
    if (unknownHeader.empty() && unknownLauncher.empty()) return true;
    const auto& path = unknownHeader.empty() ? unknownLauncher : unknownHeader;
    err = "output conflict: cannot identify the project for " + path + "; choose another name or directory";
    return false;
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
std::string makeValue(std::string_view value, bool escapeSpaces = false) {
    std::string out;
    for (char c : value) {
        if (c == '$') out += '$';
        if (c == '#' || (escapeSpaces && c == ' ')) out += '\\';
        out += c;
    }
    return out;
}

// Derive the translation units from the actual outputs, including optional screen stubs.
void appendMakefile(const std::string& base, const ExCodegenOptions& opt, std::vector<ExCodegenFile>& files,
                    const std::string& owner = {}) {
    const std::string target = makeValue(base, true);
    std::string sources, headers;
    for (const auto& file : files) {
        const auto name = ExPath::baseName(file.path);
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
    if (!owner.empty()) out << "# extkbldr project: " << owner << '\n';
#if defined(EX_BUILD_OUT) && defined(EX_SOURCE_ROOT)
    // Preserve custom build paths only for the original toolkit. Standard paths
    // follow RELEASE_BUILD even when the generated makefile switches variants.
    if (root == EX_SOURCE_ROOT && ExPath::join(root, release ? "out/rel" : "out/dbg") != EX_BUILD_OUT) {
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
EXTK_LIB = $(OUTDIR)/libexux$(SUFFIX).a
EX2_LIB = $(OUTDIR)/libex2$(SUFFIX).a
EX_INCS += -I$(call quote,$(EXTK)/libex2/excu) -I$(call quote,$(EXTK)/libex2/exgl)
EX_INCS += -I$(call quote,$(EXTK)/libex2/extk) -I$(call quote,$(EXTK)/libex2/exux)
EX_INCS += $(if $(filter _x11,$(CONF)),-DCONF_X11)
EX_INCS += $(if $(filter _arm _a64,$(MACH)),-DSTDCPP_EABI)
EX_CXXFLAGS = -std=c++17 -Wall $(if $(filter y,$(RELEASE_BUILD)),-O2 -D_FORTIFY_SOURCE=2,-O0 -g)
LIBS = $(call quote,$(EXTK_LIB)) $(call quote,$(EX2_LIB)) \
       $(if $(filter _x11,$(CONF)),-lX11) -lpthread -lm -lz -lpng16 -ljpeg \
       -lfreetype -Wl,--push-state,--as-needed -licui18n -Wl,--pop-state -licuuc -licudata
)mk"
        << "APP := " << makeValue(base) << "\n"
        << "SRCS =" << sources << "\n"
        << ".DEFAULT_GOAL := " << target << "\n"
        << R"mk(
# Keep intermediate files in a directory owned by this build. A file may
# have appeared at the executable path since generation or the last build.
STATE := .$(APP).build
OWNER := $(STATE)/owner
CHECKSUM := $(STATE)/program.cksum
PROGRAM := $(STATE)/program.tmp
check_outputs = app=$(call quote,$(APP)); state=$(call quote,$(STATE)); \
    if test -L "$$state" || { test -e "$$state" && ! printf 'extkbldr %s\n' "$$app" | cmp -s - "$$state/owner"; }; \
    then echo "$$state"; \
    elif test -L "$$app" || { test -e "$$app" && { ! test -f "$$app" || ! cksum < "$$app" | cmp -s - "$$state/program.cksum"; }; }; \
    then echo "$$app"; fi
conflict := $(shell $(check_outputs))
ifneq ($(conflict),)
$(error output conflict: $(conflict) is not a known build output)
endif
$(call prereq,$(OWNER)):
	@mkdir $(call quote,$(STATE))
	@printf 'extkbldr %s\n' $(call quote,$(APP)) > $(call quote,$@)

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
              $(call check_abi,$(file <$(EXTK_LIB).abi),libexux) \
              $(if $(ABI),$(call check_abi,$(APP_ABI),Application))
endif

# Keep a single executable name. Recompile on compiler changes, relink on
# linker or source list changes, and leave both stamps untouched otherwise.
# Preserve spaces in each name during make's word-based substitutions.
source_words = $(subst \$(space),:,$(SRCS))
object_words = $(addprefix $(subst $(space),:,$(STATE))/,$(source_words:.cpp=.cpp.o))
OBJS = $(subst :,\$(space),$(object_words))
DEPS = $(subst :,\$(space),$(addsuffix .d,$(object_words)))
COMPILE = $(CXX) $(EX_INCS) $(CPPFLAGS) $(EX_CXXFLAGS) $(CXXFLAGS) $(EX_FLAGS)
LINK = $(CXX) $(EX_CXXFLAGS) $(CXXFLAGS) $(OBJS) $(LDFLAGS) $(LIBS)
COMPILE_KEY = $(SUFFIX) $(COMPILE)
COMPILE_FILE := $(STATE)/compile
LINK_FILE := $(STATE)/link
# Evaluate the same commands as the recipes, including options appended below.
.SECONDEXPANSION:
.PHONY: .extk-changed
changed = $(shell printf '%s\n' $(call quote,$(1)) | cmp -s - $(call quote,$(2)) || echo .extk-changed)
$(call prereq,$(COMPILE_FILE)): $$(check_flags) $$(call changed,$$(COMPILE_KEY),$$(COMPILE_FILE)) | $(call prereq,$(OWNER))
	@printf '%s\n' $(call quote,$(COMPILE_KEY)) > $(call quote,$@.tmp)
	@mv -f $(call quote,$@.tmp) $(call quote,$@)
$(call prereq,$(LINK_FILE)): $$(call changed,$$(LINK),$$(LINK_FILE)) | $(call prereq,$(OWNER))
	@printf '%s\n' $(call quote,$(LINK)) > $(call quote,$@.tmp)
	@mv -f $(call quote,$@.tmp) $(call quote,$@)
$(OBJS): $(call prereq,$(COMPILE_FILE))
$(call prereq,$(STATE))/%.cpp.o: %.cpp
	$(COMPILE) -MMD -MP -MF $(call quote,$@.d) -MQ $(call quote,$@) -c $(call quote,$<) -o $(call quote,$@)
)mk"
        << target << ": $(OBJS)" << headers << " $(call prereq,$(LINK_FILE))"
        << " $$(call prereq,$$(EXTK_LIB)) $$(call prereq,$$(EX2_LIB))\n"
        << "\t$(LINK) -o $(call quote,$(PROGRAM))\n"
        << "\t@test -z \"$$($(check_outputs))\" || { echo 'output conflict before linking' >&2; exit 1; }\n"
        << "\t@mv -f $(call quote,$(PROGRAM)) $(call quote,$@)\n"
        << "\t@cksum < $(call quote,$@) > $(call quote,$(CHECKSUM))\n"
        << "-include $(DEPS)\n";
    if (base != "clean") {
        out << "\n.PHONY: clean\nclean:\n\t$(RM) " << target << " $(OBJS) $(DEPS)"
            << " $(call quote,$(COMPILE_FILE)) $(call quote,$(LINK_FILE))"
            << " $(call quote,$(CHECKSUM)) $(call quote,$(PROGRAM))\n"
            << "\t@if test -d $(call quote,$(STATE)); then $(RM) $(call quote,$(OWNER)) && rmdir $(call quote,$(STATE)); fi\n";
    }
    files.push_back({ExPath::join(opt.outDir, base + ".mk"), out.str(), true, ExCodegenFile::Main, {}, {}});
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
    if (!prepareOutputDirectory(opt.outDir, err) || !checkInputPaths(files, model.path, {}, err)) return false;
    return ExCodegen::write(files, opt, result, err);
}

bool resolveProjectCodegenNames(const ExProject& project, const ExCodegenOptions& opt,
                                ProjectCodegenNames& names, std::string& err) {
    const std::string base = opt.baseName.empty() ? projectBase(std::string(ExPath::fileStem(project.path)))
                                                   : opt.baseName;
    if (!opt.baseName.empty() && !validBase(base)) {
        err = "invalid output name, use --name with letters, digits, underscores or hyphens";
        return false;
    }
    const bool utf8 = std::any_of(base.begin(), base.end(), [](unsigned char c) { return c >= 0x80; });
    const std::string cls = opt.className.empty() ? ExCodegen::pascalCase(utf8 ? encodedName(base) : base) + "Project"
                                                  : opt.className;
    if (!exIsIdentifier(cls) || exX11MacroName(cls) || cls == "load" || cls == "resourceDir") {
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
    const std::string assetBase = opt.resDir.empty() ? ExPath::absolute(std::string(ExPath::dirName(project.path))) : opt.resDir;
    const std::string owner = projectOrigin(project.path, opt.outDir);
    const std::string resourceDir = "const char* " + qualified + "::resourceDir() { return " + exCppString(assetBase) + "; }";
    const std::string manifestPath = "::ExPath::join(resourceDir, " + exCppString(std::string(ExPath::baseName(project.path))) + ")";
    std::ostringstream header, source;
    exWriteTemplateNotice(header);
    header << "// Generated by extkbldr. Do not edit.\n"
           << "// extkbldr project: " << owner << '\n'
           << "#ifndef " << guard << "\n#define " << guard << "\n\n#include <exbuilder.h>\n\n"
           << "namespace extkbldr_generated {\n\n"
           << "struct " << cls << " {\n"
           << "    static const char* resourceDir();\n"
           << "    static bool load(::ExProject& out, const ::std::string& resourceDir, ::std::string& err);\n"
           << "};\n\n} // namespace extkbldr_generated\n\n#endif//" << guard << "\n";
    exWriteTemplateNotice(source);
    source << "// Generated by extkbldr. Do not edit.\n// extkbldr project: " << owner << "\n#include \"" << generated << ".h\"\n"
           << "#include <explat.h>\n\n"
           << resourceDir << "\n\n"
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
           << "    return ::ExProject::parse(manifest, " << manifestPath << ", out, err, read);\n}\n";

    std::vector<ExCodegenFile> files{
        {ExPath::join(opt.outDir, generated + ".h"), header.str(), false},
        {ExPath::join(opt.outDir, generated + ".cpp"), source.str(), false},
    };
    if (opt.mainFile) {
        std::ostringstream main;
        exWriteTemplateNotice(main);
        main << "// Created once by extkbldr. Add your application logic here.\n"
             << "// extkbldr project: " << owner << '\n'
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
        files.push_back({ExPath::join(opt.outDir, base + "_main.cpp"), main.str(), true, ExCodegenFile::Main, {}, {}});
#ifndef WIN32
        appendMakefile(base, opt, files, owner);
#endif
    }
    if (!prepareOutputDirectory(opt.outDir, err)) return false;
    if (!checkInputPaths(files, project.path, project.modules, err)) return false;
    if (!opt.force && !checkProjectOutputs(files, owner, resourceDir, manifestPath, err)) return false;
    return ExCodegen::write(files, opt, result, err);
}
