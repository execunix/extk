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
//   extkbldr classes [--md]                           widget/property reference
//   extkbldr [edit] [<ui.xml>] [options]              GUI builder (X11 build)
//

#include "builder.h"
#include "editwin.h"

#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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

bool applyOverrides(ExUiDoc& doc, const std::vector<PropOverride>& sets, std::string& err) {
    for (const PropOverride& s : sets) {
        ExUiWidget* w = doc.find(s.id);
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
        "           edit options: --snapshot <out.png> [--select <id>] [--tab props|callbacks] [--arm <Widget>]\n"
        "  extkbldr check   <ui.xml>\n"
        "  extkbldr render  <ui.xml> -o <out.png> [--outline] [--set id.prop=value]...\n"
        "  extkbldr preview <ui.xml> [--outline] [--set id.prop=value]...\n"
        "  extkbldr gen     <ui.xml> [-o <dir>] [--class <Name>] [--name <base>] [--no-stub] [--main] [--force]\n"
        "  extkbldr classes [--md]\n");
}

static int cmdCheck(const std::string& file) {
    ExUiModel model;
    const bool ok = ExUiModel::parseFile(file, model);
    fputs(model.report().c_str(), stderr);
    printf("%s: %zu error(s), %zu warning(s)\n", file.c_str(),
           model.count(ExUiDiag::Error), model.count(ExUiDiag::Warning));
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

static int cmdRender(const std::string& file, const std::string& out, bool outline,
                     const std::vector<PropOverride>& sets) {
    ExUiModel model;
    (void)ExUiModel::parseFile(file, model);
    fputs(model.report().c_str(), stderr);
    if (!model.ok()) {
        return EXIT_FAILURE;
    }
    const int32 w = model.root->intProp("w", 0);
    const int32 h = model.root->intProp("h", 0);

    HostWindow* host = new HostWindow;
    host->initHost("extkbldr-render", w, h);
    ExApp::mainWnd = host;

    ExUiWidget::debugOutline = outline;
    ExUiDoc doc;
    const bool built = doc.build(model, host);
    // build() adds resource diagnostics (fonts/images) after the parse diagnostics
    for (const ExUiDiag& d : doc.diagnostics()) {
        if (d.line == 0 || d.level == ExUiDiag::Warning) {
            fprintf(stderr, "%s:%d: %s: %s\n", file.c_str(), d.line,
                    d.level == ExUiDiag::Error ? "error" : "warning", d.message.c_str());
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
    ExUiRes::get().clear();
    delete host->canvas;
    host->canvas = nullptr;
    delete host;
    return rc;
}

static int cmdGen(const std::string& file, const ExUiCodegenOptions& opt) {
    ExUiModel model;
    (void)ExUiModel::parseFile(file, model);
    fputs(model.report().c_str(), stderr);
    std::vector<ExUiCodegenFile> files;
    std::string err;
    if (!ExUiCodegen::generate(model, opt, files, err)) {
        fprintf(stderr, "gen: %s\n", err.c_str());
        return EXIT_FAILURE;
    }
    ExUiCodegenResult res;
    if (!ExUiCodegen::write(files, opt, res, err)) {
        fprintf(stderr, "gen: %s\n", err.c_str());
        return EXIT_FAILURE;
    }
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

static std::string eventList(const ExUiClass* k) {
    std::string out;
    for (int e = 0; e < static_cast<int>(ExUiEvent::Max); ++e) {
        if (k->hasEvent(static_cast<ExUiEvent>(e))) {
            out += (out.empty() ? "" : ", ") + std::string(exuiEventAttr(static_cast<ExUiEvent>(e)));
        }
    }
    return out.empty() ? "-" : out;
}

static std::string typeText(const ExUiProp* p) {
    std::string t = exuiTypeName(p->type);
    if (p->type == ExUiType::Enum) {
        t += " (";
        for (int i = 0; p->enumNames[i] != nullptr; ++i) {
            t += (i ? "|" : "") + std::string(p->enumNames[i]);
        }
        t += ")";
    } else if (p->type == ExUiType::Int) {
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

static void mdPropRow(const ExUiProp& p) {
    printf("| `%s` | %s | %s | %s |\n", p.name, mdCell(typeText(&p)).c_str(), p.defval ? p.defval : "",
           mdCell(p.desc).c_str());
}

static int cmdClasses(bool md) {
    if (md) {
        printf("# extk UI widget reference\n\n");
        printf("Common properties (all widgets):\n\n| property | type | default | description |\n|---|---|---|---|\n");
        for (size_t i = 0; i < ExUiWidget::klass.nprops; ++i) {
            mdPropRow(ExUiWidget::klass.props[i]);
        }
    }
    for (const ExUiClass* k : ExUiRegistry::all()) {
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
                const ExUiProp& p = k->props[i];
                printf("    %-12s %-36s %s\n", p.name, typeText(&p).c_str(), p.desc);
            }
        }
    }
    if (!md) {
        printf("(all widgets also accept:");
        for (size_t i = 0; i < ExUiWidget::klass.nprops; ++i) {
            printf(" %s", ExUiWidget::klass.props[i].name);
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
            eo.tab = (t == "callbacks" || t == "1") ? 1 : 0;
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
    if (argc < 3) {
        usage();
        return EXIT_FAILURE;
    }
    const std::string file = argv[2];
    std::string out;
    bool outline = false;
    std::vector<PropOverride> sets;
    ExUiCodegenOptions gopt;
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
    exuiConsoleUtf8();  // Windows console: print UTF-8 messages as they are
    dprint_verbose = 0; // keep the tool's output clean; library traces are for apps
    exuiAppInit(&gBuilderWatch, argc, argv); // ExApp::init for this platform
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
