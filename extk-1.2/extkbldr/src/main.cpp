/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// extkbldr - UI document tool for extk.
//
//   extkbldr check   <ui.xml>                         validate and report
//   extkbldr render  <ui.xml> -o out.png [options]    headless render to PNG
//   extkbldr preview <ui.xml> [options]               live preview with hot reload (X11 build)
//   extkbldr gen     <ui.xml> [-o dir] [options]      generate C++
//   extkbldr build-run <project.xml> [-o dir]         validate, generate, build and run (Linux X11)
//   extkbldr classes [--md]                           widget/property reference
//   extkbldr [edit] [<file>] [options]              GUI builder (X11 build)
//

#include "builder.h"
#include "editwin.h"
#include "projectbuild.h"
#include <explat.h>

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <thread>
#include <vector>
#ifdef WIN32
#include <shellapi.h>
#ifdef _MSC_VER
#pragma comment(lib, "shell32.lib")
#endif
#endif

// overrides
//
bool parseOverride(const std::string& arg, PropOverride& out) {
    const size_t dot = arg.find('.');
    const size_t eq = arg.find('=');
    if (dot == std::string::npos || eq == std::string::npos || dot == 0U || eq < dot + 2U) {
        return false;
    }
    out.id = arg.substr(0, dot);
    out.prop = arg.substr(dot + 1, eq - dot - 1);
    out.value = arg.substr(eq + 1);
    return true;
}

bool applyOverrides(ExDoc& doc, const std::vector<PropOverride>& sets, std::string& err) {
    for (const PropOverride& s : sets) {
        ExBasic* w = doc.find(s.id);
        if (w == nullptr) {
            err = "--set: no widget with id '" + s.id + "'";
            return false;
        }
        std::string perr;
        if (!w->setProp(s.prop.c_str(), s.value, perr)) {
            err = "--set " + s.id + "." + s.prop + ": " + perr;
            return false;
        }
    }
    return true;
}

// commands
//
static void usage() {
    fprintf(stderr,
        "usage:\n"
        "  extkbldr [edit] [<file>]   GUI builder and UTF-8 text editor\n"
        "           edit options: --snapshot <out.png> [--select <id>] [--tab props|callbacks|resources] [--arm <Widget>]\n"
        "                         [--text] [--view files|search|widgets|settings|preview]\n"
        "  extkbldr check   <ui-or-project.xml>\n"
        "  extkbldr render  <ui-or-project.xml> -o <out.png> [--outline] [--set id.prop=value]...\n"
        "  extkbldr preview <ui-or-project.xml> [--outline] [--set id.prop=value]...\n"
        "  extkbldr gen     <ui-or-project.xml> [-o <dir>] [--class <Name>] [--name <base>] [--no-stub] [--main] [--force]\n"
        "  extkbldr build-run <project.xml> [-o <dir>] [--name <base>] [--class <Name>] [--build-only]  (Linux X11)\n"
        "  extkbldr classes [--md]\n");
}

namespace {

volatile std::sig_atomic_t buildInterrupted = 0;

void interruptBuild(int signal) {
    buildInterrupted = signal;
}

void printBuildLogTail(const std::string& path) {
    if (path.find('\0') != path.npos || !exValidUtf8(path)) return;
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
    if (!in) return;
    constexpr std::streamoff limit = 4096;
    const std::streamoff size = in.tellg();
    if (size <= 0) return;
    const std::streamoff start = size > limit ? size - limit : 0;
    in.seekg(start);
    if (start > 0) {
        std::string partial;
        std::getline(in, partial);
    }
    char buf[limit];
    in.read(buf, sizeof(buf));
    if (in.gcount() > 0) {
        (void)std::fwrite(buf, 1, static_cast<size_t>(in.gcount()), stderr);
        if (buf[in.gcount() - 1] != '\n') std::fputc('\n', stderr);
    }
}

bool hasOptionValue(const char* cmd, int i, int argc, char* argv[]) {
    if (i + 1 < argc && argv[i + 1][0] != '\0' && argv[i + 1][0] != '-') return true;
    std::fprintf(stderr, "%s: %s requires a value\n", cmd, argv[i]);
    return false;
}

int cmdBuildRun(int argc, char* argv[]) {
    if (argc < 3 || argv[2][0] == '\0') {
        usage();
        return EXIT_FAILURE;
    }
    const std::string file = argv[2];
    std::string out;
    std::string baseName;
    std::string className;
    bool buildOnly = false;
    for (int i = 3; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--build-only") {
            buildOnly = true;
        } else if (arg == "-o" || arg == "--name" || arg == "--class") {
            if (!hasOptionValue("build-run", i, argc, argv)) return EXIT_FAILURE;
            std::string& value = arg == "-o" ? out : (arg == "--name" ? baseName : className);
            value = argv[++i];
        } else {
            std::fprintf(stderr, "build-run: unknown option '%s'\n", arg.c_str());
            return EXIT_FAILURE;
        }
    }
    if (!ProjectBuildJob::supported()) {
        std::fprintf(stderr, "build-run: requires a Linux X11 (CONF_X11=y) builder\n");
        return EXIT_FAILURE;
    }

    buildInterrupted = 0;
    const auto previousInt = std::signal(SIGINT, interruptBuild);
    const auto previousTerm = std::signal(SIGTERM, interruptBuild);
    int rc = EXIT_FAILURE;
    {
        ProjectBuildJob job;
        const auto report = [&job] { std::fprintf(stderr, "build-run: %s\n", job.message().c_str()); };
        std::fprintf(stderr, "build-run: validate and generate %s\n", file.c_str());
        const bool started = job.start(file, out, buildOnly, baseName, className);
        report();
        if (!job.logPath().empty()) std::fprintf(stderr, "build-run: log %s\n", job.logPath().c_str());
        using Stage = ProjectBuildJob::Stage;
        while (started && !buildInterrupted && (job.stage() == Stage::Build || job.stage() == Stage::Run)) {
            if (job.poll()) report();
            else std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        if (buildInterrupted) {
            std::fprintf(stderr, "build-run: interrupted\n");
            rc = 128 + buildInterrupted;
        } else {
            if (job.stage() == Stage::Failed) printBuildLogTail(job.logPath());
            rc = job.exitCode();
        }
    } // Cancel any still-running job before restoring the signal handlers.
    if (previousInt != SIG_ERR) (void)std::signal(SIGINT, previousInt);
    if (previousTerm != SIG_ERR) (void)std::signal(SIGTERM, previousTerm);
    return rc;
}

} // namespace

static int cmdCheck(const std::string& file) {
    ExModel model;
    const bool ok = ExModel::parseFile(file, model);
    fputs(model.report().c_str(), stderr);
    printf("%s: %zu error(s), %zu warning(s)\n", file.c_str(),
           model.count(ExDiag::Error), model.count(ExDiag::Warning));
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

static int writeSnapshot(ExHost& host, const std::string& path) {
    if (!host.renderPng(path)) {
        fprintf(stderr, "cannot write %s\n", path.c_str());
        return EXIT_FAILURE;
    }
    const auto& bounds = host.window()->area;
    printf("wrote %s (%dx%d)\n", path.c_str(), bounds.w, bounds.h);
    return EXIT_SUCCESS;
}

static int cmdRender(const std::string& file, const std::string& out, bool outline,
                     const std::vector<PropOverride>& sets) {
    ExModel model;
    (void)ExModel::parseFile(file, model);
    fputs(model.report().c_str(), stderr);
    if (!model.ok()) {
        return EXIT_FAILURE;
    }
    const int32 w = model.root->intProp("w", 0);
    const int32 h = model.root->intProp("h", 0);

    ExHost host;
    host.setBackdrop(0xFF191919U); // preserve the original 10% Cairo gray
    if (!host.open("extkbldr-render", w, h, ExHost::Headless)) {
        fprintf(stderr, "cannot create render canvas (%dx%d)\n", w, h);
        return EXIT_FAILURE;
    }

    ExBasic::debugOutline = outline;
    ExDoc doc;
    const bool built = doc.buildIsolated(model, host.window());
    const std::string report = doc.report();
    if (!report.empty()) fputs(report.c_str(), stderr);
    if (!built) return EXIT_FAILURE;
    std::string err;
    if (!applyOverrides(doc, sets, err)) {
        fprintf(stderr, "%s\n", err.c_str());
        return EXIT_FAILURE;
    }
    return writeSnapshot(host, out);
}

static int reportGenerated(const ExCodegenResult& res) {
    for (const std::string& f : res.written) {
        printf("wrote %s\n", f.c_str());
    }
    for (const std::string& f : res.updated) {
        printf("updated %s (handler changes)\n", f.c_str());
    }
    for (const std::string& f : res.kept) {
        printf("kept  %s (user code; --force to overwrite)\n", f.c_str());
    }
    return EXIT_SUCCESS;
}

static int cmdGen(const std::string& file, const ExCodegenOptions& opt) {
    ExModel model;
    (void)ExModel::parseFile(file, model);
    fputs(model.report().c_str(), stderr);
    std::string err;
    ExCodegenResult res;
    if (!generateScreen(model, opt, res, err)) {
        fprintf(stderr, "gen: %s\n", err.c_str());
        return EXIT_FAILURE;
    }
    return reportGenerated(res);
}

static bool isProjectDocument(const std::string& file) {
    ExXmlError err;
    const auto root = ExXml::parseFile(file, err);
    return root != nullptr && root->name == "Project";
}

static int runProject(const std::string& cmd, const std::string& file, const std::string& out,
                      bool outline, const std::vector<PropOverride>& sets, const ExCodegenOptions& gopt) {
    ExProject project;
    std::string err;
    if (!ExProject::load(file, project, err)) {
        fprintf(stderr, "%s\n", err.c_str());
        return EXIT_FAILURE;
    }
    size_t warnings = 0;
    for (const ExProjectModule& module : project.modules) {
        warnings += module.model.count(ExDiag::Warning);
        fputs(module.model.report().c_str(), stderr);
    }
    if (cmd == "check") {
        printf("%s: %zu module(s), %zu link(s), 0 error(s), %zu warning(s)\n",
               file.c_str(), project.modules.size(), project.links.size(), warnings);
        return EXIT_SUCCESS;
    }
    if (cmd == "gen") {
        ExCodegenOptions opt = gopt;
        if (!out.empty()) opt.outDir = out;
        ExCodegenResult result;
        if (!generateProject(project, opt, result, err)) {
            fprintf(stderr, "gen: %s\n", err.c_str());
            return EXIT_FAILURE;
        }
        return reportGenerated(result);
    }

    const bool snapshot = cmd == "render";
    if (snapshot && out.empty()) {
        fprintf(stderr, "render needs -o <out.png>\n");
        return EXIT_FAILURE;
    }
    const auto& startup = *project.module(project.startup)->model.root;
    const int32 width = startup.intProp("w", 0), height = startup.intProp("h", 0);
    const std::string title = project.title.empty() ? project.startup : project.title;
    ExHost host;
    if (!host.open(title, width, height, snapshot ? ExHost::Headless : ExHost::Resizable)) return EXIT_FAILURE;
    ExBasic::debugOutline = outline;
    struct ProjectView final : ExProjectView {
        uint32 onResize(ExHost*, const ExHostSize* size) {
            resize(size->width, size->height);
            return Ex_Continue;
        }
        uint32 onKey(ExHost* sender, ExHostKey* offer) {
            if (offer->key.code == ExKeyCode::Escape) {
                if (!ExHost::dispatchKeyTo(*sender->window(), offer->key)) sender->quit();
                offer->consumed = true;
            }
            return Ex_Continue;
        }
    } view;
    view.onModule = [](const std::string&, ExDoc& doc) {
        // The parse diagnostics were reported above. The mounted document now holds
        // resource diagnostics, which remain useful even if the screen can render.
        const std::string report = doc.report();
        if (!report.empty()) std::fputs(report.c_str(), stderr);
    };
    view.onError = [](const std::string& error) { fprintf(stderr, "%s\n", error.c_str()); };
    if (!view.build(project, host.window(), err)) {
        fprintf(stderr, "%s\n", err.c_str());
        return EXIT_FAILURE;
    }
    for (const PropOverride& set : sets) {
        ExBasic* widget = view.find(project.startup, set.id);
        if (widget == nullptr || !widget->setProp(set.prop.c_str(), set.value, err)) {
            fprintf(stderr, "--set %s.%s: %s\n", set.id.c_str(), set.prop.c_str(),
                    widget == nullptr ? "no widget with that id in the startup module" : err.c_str());
            return EXIT_FAILURE;
        }
    }
    if (snapshot) return writeSnapshot(host, out);
    if (!host.onResize.link(&view, &ProjectView::onResize).linked() ||
        !host.onKey.link(&view, &ProjectView::onKey).linked()) return EXIT_FAILURE;
    return ExHost::mainLoop(); // view goes first, which unlinks its gate
}

static std::string eventList(const ExClass* k) {
    std::string out;
    for (int e = 0; e < static_cast<int>(ExEvent::Max); ++e) {
        if (k->hasEvent(static_cast<ExEvent>(e))) {
            out += (out.empty() ? "" : ", ") + std::string(exEventAttr(static_cast<ExEvent>(e)));
        }
    }
    return out.empty() ? "-" : out;
}

static std::string typeText(const ExProp* p) {
    std::string t = exTypeName(p->type);
    if (p->type == ExType::Enum || p->type == ExType::Flags) {
        t += " (";
        for (int i = 0; p->enumNames[i] != nullptr; ++i) {
            const char* separator = (i == 0) ? "" : (p->type == ExType::Flags ? "," : "|");
            t += std::string(separator) + p->enumNames[i];
        }
        t += ")";
    } else if (p->type == ExType::Int) {
        t += " [" + std::to_string(p->minv) + ".." + std::to_string(p->maxv) + "]";
    }
    return t;
}

// markdown table cell: '|' would end the cell
static std::string mdCell(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '|') {
            out += '\\';
        }
        out += c;
    }
    return out;
}

static void mdPropRow(const ExProp& p) {
    printf("| `%s` | %s | %s | %s |\n", p.name, mdCell(typeText(&p)).c_str(), p.defval ? p.defval : "",
           mdCell(p.desc).c_str());
}

static int cmdClasses(bool md) {
    if (md) {
        printf("# extk UI widget reference\n\n");
        printf("Common properties (all widgets):\n\n| property | type | default | description |\n|---|---|---|---|\n");
        for (size_t i = 0; i < ExBasic::klass.nprops; ++i) {
            mdPropRow(ExBasic::klass.props[i]);
        }
    }
    for (const ExClass* k : ExRegistry::all()) {
        std::vector<const ExProp*> props;
        k->collectProps(props);
        // Common ExBasic properties are listed once for the whole registry.
        props.erase(std::remove_if(props.begin(), props.end(), [](const ExProp* p) {
            return ExBasic::klass.findProp(p->name) == p;
        }), props.end());
        if (md) {
            printf("\n## %s (`%s`)\n\n%s. Container: %s. Events: %s.\n", k->tag, k->cppType, k->desc,
                   k->container ? "yes" : "no", eventList(k).c_str());
            if (!props.empty()) {
                printf("\n| property | type | default | description |\n|---|---|---|---|\n");
                for (const ExProp* p : props) mdPropRow(*p);
            }
        } else {
            printf("%-12s %-16s container=%s events=%s\n", k->tag, k->cppType, k->container ? "yes" : "no",
                   eventList(k).c_str());
            for (const ExProp* p : props) {
                printf("    %-12s %-36s %s\n", p->name, typeText(p).c_str(), p->desc);
            }
        }
    }
    if (!md) {
        printf("(all widgets also accept:");
        for (size_t i = 0; i < ExBasic::klass.nprops; ++i) {
            printf(" %s", ExBasic::klass.props[i].name);
        }
        printf(")\n");
    }
    return EXIT_SUCCESS;
}

static int runEdit(int argc, char* argv[], int first) {
    std::string file;
    EditOptions eo;
    for (int i = first; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--snapshot") {
            if (!hasOptionValue("edit", i, argc, argv)) return EXIT_FAILURE;
            eo.snapshot = argv[++i];
        } else if (a == "--select") {
            if (!hasOptionValue("edit", i, argc, argv)) return EXIT_FAILURE;
            eo.selectId = argv[++i];
        } else if (a == "--tab") {
            if (!hasOptionValue("edit", i, argc, argv)) return EXIT_FAILURE;
            const std::string t = argv[++i];
            if (t == "props" || t == "0") eo.tab = 0;
            else if (t == "callbacks" || t == "1") eo.tab = 1;
            else if (t == "resources" || t == "2") eo.tab = 2;
            else {
                fprintf(stderr, "edit: unknown tab '%s'\n", t.c_str());
                return EXIT_FAILURE;
            }
        } else if (a == "--text") {
            eo.text = true;
        } else if (a == "--view") {
            if (!hasOptionValue("edit", i, argc, argv)) return EXIT_FAILURE;
            const std::string page = argv[++i];
            eo.explicitSide = true;
            if (page == "files") eo.side = SideView::Files;
            else if (page == "search") eo.side = SideView::Search;
            else if (page == "widgets") eo.side = SideView::Widgets;
            else if (page == "settings") eo.side = SideView::Settings;
            else if (page == "preview") eo.side = SideView::Preview;
            else {
                fprintf(stderr, "edit: unknown view '%s'\n", page.c_str());
                return EXIT_FAILURE;
            }
        } else if (a == "--arm") {
            if (!hasOptionValue("edit", i, argc, argv)) return EXIT_FAILURE;
            eo.arm = argv[++i];
        } else if (!a.empty() && a[0] != '-' && file.empty()) {
            file = a;
        } else {
            fprintf(stderr, "edit: unknown option '%s'\n", a.c_str());
            usage();
            return EXIT_FAILURE;
        }
    }
    if (!eo.snapshot.empty()) return cmdEdit(file, eo);
    return ExHost::runGui([&] { return cmdEdit(file, eo); });
}

static int run(int argc, char* argv[]) {
    if (argc < 2) {
        return runEdit(argc, argv, 1); // no command: open the GUI builder
    }
    const std::string cmd = argv[1];
    if (cmd == "edit") {
        return runEdit(argc, argv, 2);
    }
    if (cmd == "-h" || cmd == "--help" || cmd == "help") {
        usage();
        return EXIT_SUCCESS;
    }
    if (cmd == "classes") {
        if (argc == 2) return cmdClasses(false);
        if (argc == 3 && strcmp(argv[2], "--md") == 0) return cmdClasses(true);
        usage();
        return EXIT_FAILURE;
    }
    if (cmd == "build-run") {
        return cmdBuildRun(argc, argv);
    }
    if (cmd != "check" && cmd != "render" && cmd != "preview" && cmd != "gen") {
        if ((cmd.size() > 4 && cmd.compare(cmd.size() - 4, 4, ".xml") == 0) ||
            cmd.compare(0, 2, "--") == 0 || exFileExists(cmd)) {
            return runEdit(argc, argv, 1);
        }
        usage();
        return EXIT_FAILURE;
    }
    if (argc < 3) {
        usage();
        return EXIT_FAILURE;
    }
    const std::string file = argv[2];
    std::string out;
    bool outline = false;
    std::vector<PropOverride> sets;
    ExCodegenOptions gopt;
    const bool display = cmd == "render" || cmd == "preview";
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "-o" && (cmd == "render" || cmd == "gen")) {
            if (!hasOptionValue(cmd.c_str(), i, argc, argv)) return EXIT_FAILURE;
            out = argv[++i];
        } else if (display && a == "--outline") {
            outline = true;
        } else if (display && a == "--set") {
            if (!hasOptionValue(cmd.c_str(), i, argc, argv)) return EXIT_FAILURE;
            PropOverride po;
            if (!parseOverride(argv[++i], po)) {
                fprintf(stderr, "--set expects id.prop=value, got '%s'\n", argv[i]);
                return EXIT_FAILURE;
            }
            sets.push_back(po);
        } else if (cmd == "gen" && (a == "--class" || a == "--name")) {
            if (!hasOptionValue(cmd.c_str(), i, argc, argv)) return EXIT_FAILURE;
            (a == "--class" ? gopt.className : gopt.baseName) = argv[++i];
        } else if (cmd == "gen" && a == "--no-stub") {
            gopt.stub = false;
        } else if (cmd == "gen" && a == "--force") {
            gopt.force = true;
        } else if (cmd == "gen" && a == "--main") {
            gopt.mainFile = true;
        } else {
            fprintf(stderr, "%s: unknown option '%s'\n", cmd.c_str(), a.c_str());
            usage();
            return EXIT_FAILURE;
        }
    }
    const bool project = isProjectDocument(file);
    if (cmd == "preview") {
        return ExHost::runGui([&] {
            if (project) return runProject(cmd, file, out, outline, sets, gopt);
            return cmdPreview(file, outline, sets);
        });
    }
    if (project) {
        return runProject(cmd, file, out, outline, sets, gopt);
    }
    if (cmd == "check") {
        return cmdCheck(file);
    }
    if (cmd == "render") {
        if (out.empty()) {
            fprintf(stderr, "render needs -o <out.png>\n");
            return EXIT_FAILURE;
        }
        return cmdRender(file, out, outline, sets);
    }
    if (cmd == "gen") {
        if (!out.empty()) {
            gopt.outDir = out;
        }
        return cmdGen(file, gopt);
    }
    usage();
    return EXIT_FAILURE;
}

int main(int argc, char* argv[]) {
#ifdef WIN32
    // The CRT's narrow argv may already have replaced non-ACP characters.
    std::unique_ptr<LPWSTR[], decltype(&LocalFree)> wide(
        CommandLineToArgvW(GetCommandLineW(), &argc), &LocalFree);
    if (!wide || argc <= 0) {
        std::fputs("extkbldr: cannot read command line\n", stderr);
        return EXIT_FAILURE;
    }
    std::vector<std::string> args(static_cast<size_t>(argc));
    std::vector<char*> pointers(args.size() + 1, nullptr);
    for (size_t i = 0; i < args.size(); ++i) {
        if (!exWideToUtf8(wide[i], args[i])) {
            std::fputs("extkbldr: invalid UTF-16 command line\n", stderr);
            return EXIT_FAILURE;
        }
        pointers[i] = args[i].data();
    }
    argv = pointers.data();
#else
    for (int i = 1; i < argc; ++i) {
        if (!exValidUtf8(argv[i])) {
            std::fputs("extkbldr: invalid UTF-8 argument\n", stderr);
            return EXIT_FAILURE;
        }
    }
#endif
    ExHost app(argc, argv);
    int rc = EXIT_FAILURE;
    try {
        rc = run(argc, argv);
    } catch (...) {
        fprintf(stderr, "extkbldr: unexpected exception\n");
    }
    return app.finish(rc);
}
