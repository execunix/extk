//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// extkbldr - UI document tool for extk.
//
//   extkbldr check   <ui.xml>                         validate and report
//   extkbldr render  <ui.xml> -o out.png [options]    headless render to PNG
//   extkbldr preview <ui.xml> [options]               live preview with hot reload (X11 build)
//   extkbldr gen     <ui.xml> [-o dir] [options]      generate C++
//   extkbldr build-run <project.xml> [-o dir]         validate, generate, build and run (Linux X11)
//   extkbldr classes [--md]                           widget/property reference
//   extkbldr [edit] [<ui.xml>] [options]              GUI builder (X11 build)
//

#include "builder.h"
#include "editwin.h"
#include "etproject.h"
#include "etprojectview.h"
#include "projectbuild.h"

#include <chrono>
#include <clocale>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <thread>

BuilderWatch gBuilderWatch;

// HostWindow
//
void HostWindow::initHost(const char* name, int32 w, int32 h) {
    (void)init(name, w, h);
    canvas = new ExCanvas;
    (void)canvas->init(w, h);
    drawFunc = ExDrawFunc(this, &HostWindow::onDrawBackdrop);
    setOpaque(true);
}

void HostWindow::resizeHost(int32 w, int32 h) {
    (void)canvas->resize(w, h);
    setArea(ExRect(0, 0, w, h));
}

void HostWindow::onDrawBackdrop(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    cr.fill_rect_rgba(ExCairo::Rect(wgtres->calcRect()), ExCairo::Color(.1, .1, .1, 1.));
}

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

bool applyOverrides(EtDoc& doc, const std::vector<PropOverride>& sets, std::string& err) {
    for (const PropOverride& s : sets) {
        EtWidget* w = doc.find(s.id);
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
        "  extkbldr [edit] [<ui.xml>]   GUI builder (palette, canvas, properties, callbacks, code)\n"
        "           edit options: --snapshot <out.png> [--select <id>] [--tab props|callbacks|resources] [--arm <Widget>]\n"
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
    std::ifstream in(path, std::ios::binary | std::ios::ate);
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
            if (i + 1 >= argc || argv[i + 1][0] == '\0' || argv[i + 1][0] == '-') {
                std::fprintf(stderr, "build-run: %s requires a value\n", arg.c_str());
                return EXIT_FAILURE;
            }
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
    EtModel model;
    const bool ok = EtModel::parseFile(file, model);
    fputs(model.report().c_str(), stderr);
    printf("%s: %zu error(s), %zu warning(s)\n", file.c_str(),
           model.count(EtDiag::Error), model.count(EtDiag::Warning));
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

static int cmdRender(const std::string& file, const std::string& out, bool outline,
                     const std::vector<PropOverride>& sets) {
    EtModel model;
    (void)EtModel::parseFile(file, model);
    fputs(model.report().c_str(), stderr);
    if (!model.ok()) {
        return EXIT_FAILURE;
    }
    const int32 w = model.root->intProp("w", 0);
    const int32 h = model.root->intProp("h", 0);

    HostWindow* host = new HostWindow;
    host->initHost("extkbldr-render", w, h);
    ExApp::mainWnd = host;

    EtWidget::debugOutline = outline;
    EtDoc doc;
    const bool built = doc.build(model, host);
    // build() adds resource diagnostics (fonts/images) after the parse diagnostics
    for (const EtDiag& d : doc.diagnostics()) {
        if (d.line == 0 || d.level == EtDiag::Warning) {
            fprintf(stderr, "%s:%d: %s: %s\n", file.c_str(), d.line,
                    d.level == EtDiag::Error ? "error" : "warning", d.message.c_str());
        }
    }
    int rc = EXIT_FAILURE;
    std::string err;
    if (!built) {
        fprintf(stderr, "build failed\n");
    } else if (!applyOverrides(doc, sets, err)) {
        fprintf(stderr, "%s\n", err.c_str());
    } else {
        (void)host->render();
        if (cr_surface_write_to_png(cr_get_target(host->canvas->cr), out.c_str()) == CR_STATUS_SUCCESS) {
            printf("wrote %s (%dx%d)\n", out.c_str(), w, h);
            rc = EXIT_SUCCESS;
        } else {
            fprintf(stderr, "cannot write %s\n", out.c_str());
        }
    }
    doc.unload();
    (void)host->destroy();
    ExApp::collect();
    ExApp::mainWnd = nullptr;
    EtRes::get().clear();
    delete host->canvas;
    host->canvas = nullptr;
    delete host;
    return rc;
}

static int reportGenerated(const EtCodegenResult& res) {
    for (const std::string& f : res.written) {
        printf("wrote %s\n", f.c_str());
    }
    for (const std::string& f : res.updated) {
        printf("updated %s (new handlers appended)\n", f.c_str());
    }
    for (const std::string& f : res.kept) {
        printf("kept  %s (user code; --force to overwrite)\n", f.c_str());
    }
    return EXIT_SUCCESS;
}

static int cmdGen(const std::string& file, const EtCodegenOptions& opt) {
    EtModel model;
    (void)EtModel::parseFile(file, model);
    fputs(model.report().c_str(), stderr);
    std::vector<EtCodegenFile> files;
    std::string err;
    if (!EtCodegen::generate(model, opt, files, err)) {
        fprintf(stderr, "gen: %s\n", err.c_str());
        return EXIT_FAILURE;
    }
    EtCodegenResult res;
    if (!EtCodegen::write(files, opt, res, err)) {
        fprintf(stderr, "gen: %s\n", err.c_str());
        return EXIT_FAILURE;
    }
    return reportGenerated(res);
}

static bool isProjectDocument(const std::string& file) {
    EtXmlError err;
    const auto root = EtXml::parseFile(file, err);
    return root != nullptr && root->name == "Project";
}

static int runProject(const std::string& cmd, const std::string& file, const std::string& out,
                      bool outline, const std::vector<PropOverride>& sets, const EtCodegenOptions& gopt) {
    EtProject project;
    std::string err;
    if (!EtProject::load(file, project, err)) {
        fprintf(stderr, "%s\n", err.c_str());
        return EXIT_FAILURE;
    }
    size_t warnings = 0;
    for (const EtProjectModule& module : project.modules) {
        warnings += module.model.count(EtDiag::Warning);
        fputs(module.model.report().c_str(), stderr);
    }
    if (cmd == "check") {
        printf("%s: %zu module(s), %zu link(s), 0 error(s), %zu warning(s)\n",
               file.c_str(), project.modules.size(), project.links.size(), warnings);
        return EXIT_SUCCESS;
    }
    if (cmd == "gen") {
        EtCodegenOptions opt = gopt;
        if (!out.empty()) opt.outDir = out;
        EtCodegenResult result;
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
    EtHost host;
    if (!host.open(title, width, height, snapshot ? EtHost::Headless : EtHost::Resizable)) return EXIT_FAILURE;
    EtWidget::debugOutline = outline;
    EtProjectView view;
    view.onModule = [](const std::string&, EtDoc& doc) {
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
        EtWidget* widget = view.find(project.startup, set.id);
        if (widget == nullptr || !widget->setProp(set.prop.c_str(), set.value, err)) {
            fprintf(stderr, "--set %s.%s: %s\n", set.id.c_str(), set.prop.c_str(),
                    widget == nullptr ? "no widget with that id in the startup module" : err.c_str());
            return EXIT_FAILURE;
        }
    }
    if (snapshot) {
        ExWindow* window = host.window();
        (void)window->render();
        if (cr_surface_write_to_png(cr_get_target(window->canvas->cr), out.c_str()) != CR_STATUS_SUCCESS) {
            fprintf(stderr, "cannot write %s\n", out.c_str());
            return EXIT_FAILURE;
        }
        printf("wrote %s (%dx%d)\n", out.c_str(), width, height);
    } else {
        host.onResize = [&view](int32 w, int32 h) { view.resize(w, h); };
        host.onKey = [&host, &view](const EtKey& key) {
            if (key.code != EtKeyCode::Escape) return false;
            if (!view.dialogId().empty()) view.closeDialog();
            else host.quit();
            return true;
        };
        (void)ExMainLoop();
        host.onKey = nullptr;
        host.onResize = nullptr;
    }
    return EXIT_SUCCESS;
}

static std::string eventList(const EtClass* k) {
    std::string out;
    for (int e = 0; e < static_cast<int>(EtEvent::Max); ++e) {
        if (k->hasEvent(static_cast<EtEvent>(e))) {
            out += (out.empty() ? "" : ", ") + std::string(etEventAttr(static_cast<EtEvent>(e)));
        }
    }
    return out.empty() ? "-" : out;
}

static std::string typeText(const EtProp* p) {
    std::string t = etTypeName(p->type);
    if (p->type == EtType::Enum || p->type == EtType::Flags) {
        t += " (";
        for (int i = 0; p->enumNames[i] != nullptr; ++i) {
            const char* separator = (i == 0) ? "" : (p->type == EtType::Flags ? "," : "|");
            t += std::string(separator) + p->enumNames[i];
        }
        t += ")";
    } else if (p->type == EtType::Int) {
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

static void mdPropRow(const EtProp& p) {
    printf("| `%s` | %s | %s | %s |\n", p.name, mdCell(typeText(&p)).c_str(), p.defval ? p.defval : "",
           mdCell(p.desc).c_str());
}

static int cmdClasses(bool md) {
    if (md) {
        printf("# extk UI widget reference\n\n");
        printf("Common properties (all widgets):\n\n| property | type | default | description |\n|---|---|---|---|\n");
        for (size_t i = 0; i < EtWidget::klass.nprops; ++i) {
            mdPropRow(EtWidget::klass.props[i]);
        }
    }
    for (const EtClass* k : EtRegistry::all()) {
        if (md) {
            printf("\n## %s (`%s`)\n\n%s. Container: %s. Events: %s.\n", k->tag, k->cppType, k->desc,
                   k->container ? "yes" : "no", eventList(k).c_str());
            if (k->nprops > 0U) {
                printf("\n| property | type | default | description |\n|---|---|---|---|\n");
                for (size_t i = 0; i < k->nprops; ++i) {
                    mdPropRow(k->props[i]);
                }
            }
        } else {
            printf("%-12s %-16s container=%s events=%s\n", k->tag, k->cppType, k->container ? "yes" : "no",
                   eventList(k).c_str());
            for (size_t i = 0; i < k->nprops; ++i) {
                const EtProp& p = k->props[i];
                printf("    %-12s %-36s %s\n", p.name, typeText(&p).c_str(), p.desc);
            }
        }
    }
    if (!md) {
        printf("(all widgets also accept:");
        for (size_t i = 0; i < EtWidget::klass.nprops; ++i) {
            printf(" %s", EtWidget::klass.props[i].name);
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
        const bool hasNext = (i + 1 < argc);
        if (a == "--snapshot" && hasNext) {
            eo.snapshot = argv[++i];
        } else if (a == "--select" && hasNext) {
            eo.selectId = argv[++i];
        } else if (a == "--tab" && hasNext) {
            const std::string t = argv[++i];
            eo.tab = (t == "callbacks" || t == "1") ? 1 : ((t == "resources" || t == "2") ? 2 : 0);
        } else if (a == "--arm" && hasNext) {
            eo.arm = argv[++i];
        } else if (!a.empty() && a[0] != '-' && file.empty()) {
            file = a;
        } else {
            fprintf(stderr, "edit: unknown option '%s'\n", a.c_str());
            usage();
            return EXIT_FAILURE;
        }
    }
    return cmdEdit(file, eo);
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
    if ((cmd.size() > 4 && cmd.compare(cmd.size() - 4, 4, ".xml") == 0) || cmd.compare(0, 2, "--") == 0) {
        return runEdit(argc, argv, 1); // extkbldr ui.xml, extkbldr --snapshot out.png
    }
    if (cmd == "classes") {
        return cmdClasses(argc > 2 && strcmp(argv[2], "--md") == 0);
    }
    if (cmd == "build-run") {
        return cmdBuildRun(argc, argv);
    }
    if (argc < 3) {
        usage();
        return EXIT_FAILURE;
    }
    const std::string file = argv[2];
    std::string out;
    bool outline = false;
    std::vector<PropOverride> sets;
    EtCodegenOptions gopt;
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        const bool hasNext = (i + 1 < argc);
        if (a == "-o" && hasNext) {
            out = argv[++i];
        } else if (a == "--outline") {
            outline = true;
        } else if (a == "--set" && hasNext) {
            PropOverride po;
            if (!parseOverride(argv[++i], po)) {
                fprintf(stderr, "--set expects id.prop=value, got '%s'\n", argv[i]);
                return EXIT_FAILURE;
            }
            sets.push_back(po);
        } else if (a == "--class" && hasNext) {
            gopt.className = argv[++i];
        } else if (a == "--name" && hasNext) {
            gopt.baseName = argv[++i];
        } else if (a == "--no-stub") {
            gopt.stub = false;
        } else if (a == "--force") {
            gopt.force = true;
        } else if (a == "--main") {
            gopt.mainFile = true;
        } else {
            fprintf(stderr, "unknown option '%s'\n", a.c_str());
            usage();
            return EXIT_FAILURE;
        }
    }
    if ((cmd == "check" || cmd == "render" || cmd == "preview" || cmd == "gen") && isProjectDocument(file)) {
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
    if (cmd == "preview") {
        return cmdPreview(file, outline, sets);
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
    (void)setlocale(LC_ALL, "");
    etConsoleUtf8();  // Windows console: print UTF-8 messages as they are
    dprint_verbose = 0; // keep the tool's output clean; library traces are for apps
    etAppInit(&gBuilderWatch, argc, argv); // ExApp::init for this platform
    (void)gBuilderWatch.init(16UL, 0UL); // main thread only
    int rc = EXIT_FAILURE;
    try {
        rc = run(argc, argv);
    } catch (...) {
        fprintf(stderr, "extkbldr: unexpected exception\n");
    }
    fflush(stdout);
    (void)gBuilderWatch.cleanup();
    ExApp::fini(rc);
    return rc;
}
