//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _builder_h_
#define _builder_h_

#include <et.h>

#include <string>
#include <vector>

class EtProject;

// Main-thread watch for the builder (no worker thread).
//
class BuilderWatch : public ExWatch {
public:
    BuilderWatch() noexcept : ExWatch("Builder") {}
    // The main thread is not joinable: clear tid before fini() (same as appdemo WatchApp).
    bool cleanup() {
        tid = 0U;
        return ExWatch::fini();
    }
};

extern BuilderWatch gBuilderWatch;

// A window that hosts a UI document: paints a neutral backdrop behind the screen.
//
class HostWindow : public ExWindow {
public:
    HostWindow() noexcept : ExWindow() {}
    void initHost(const char* name, int32 w, int32 h);
    void resizeHost(int32 w, int32 h);
    void onDrawBackdrop(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
};

// "--set id.prop=value" overrides applied after the document is built.
//
struct PropOverride {
    std::string id;
    std::string prop;
    std::string value;
};

bool parseOverride(const std::string& arg, PropOverride& out);
bool applyOverrides(EtDoc& doc, const std::vector<PropOverride>& sets, std::string& err);

int cmdPreview(const std::string& file, bool outline, const std::vector<PropOverride>& sets);

struct ProjectCodegenNames {
    std::string base;
    std::string type;
};
bool resolveProjectCodegenNames(const EtProject& project, const EtCodegenOptions& opt,
                                ProjectCodegenNames& names, std::string& err);
bool generateProject(const EtProject& project, const EtCodegenOptions& opt, EtCodegenResult& result,
                     std::string& err);

#endif // _builder_h_
