/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "view/wndmain.h"

#include <etplat.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string_view>
#include <thread>

namespace {

void usage(FILE* out)
{
    std::fputs("Usage: appcai [--config FILE] [--snapshot FILE.png]\n"
               "       appcai --help\n"
               "Default configuration: caminfo.ini in the working directory.\n", out);
}

bool snapshot(EtHost& host, cai::CameraView& view, const cai::Config& config,
              const cai::Monitor& monitor, const std::string& path)
{
    using namespace std::chrono_literals;
    const auto limit = std::chrono::steady_clock::now() + 5s;
    for (int id = 0; id < config.count(); ++id) {
        if (config.urls[id].empty()) continue;
        while (!monitor.frame(id)) {
            if (monitor.state(id) == cai::State::Error || std::chrono::steady_clock::now() >= limit) {
                std::fprintf(stderr, "appcai: no video frame from CAM-%d\n", id);
                return false;
            }
            std::this_thread::sleep_for(10ms);
        }
    }
    view.refresh();
    if (host.renderPng(path)) return true;
    std::fputs("appcai: cannot write PNG\n", stderr);
    return false;
}

int runViewer(EtHost& host, const cai::Config& config, const char* output)
{
    if (!host.open("appcai - CamEE", 1280, 720, output ? EtHost::Headless : EtHost::Resizable)) {
        std::fputs("appcai: cannot open the window or canvas. For headless use try --snapshot.\n", stderr);
        return EXIT_FAILURE;
    }

    cai::Monitor monitor(!output);
    auto* view = cai::CameraView::create(host, config, monitor);
    if (!view) {
        std::fputs("appcai: cannot create the screen. Check the ET_FONT setting.\n", stderr);
        host.close();
        return EXIT_FAILURE;
    }
    for (int id = 0; id < config.count(); ++id) {
        if (!config.urls[id].empty() && !monitor.start(id, config.urls[id])) {
            std::fprintf(stderr, "appcai: cannot start CAM-%d. Check that playback is enabled in this build.\n", id);
            host.close();
            return EXIT_FAILURE;
        }
    }
    // Close the screen and its timer before the monitor joins decoder threads.
    if (!output) return host.run();
    const bool ok = snapshot(host, *view, config, monitor, output);
    host.close();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

} // namespace

#ifdef WIN32
int wmain(int argc, wchar_t* wide[])
{
    etConsoleUtf8();
    std::vector<std::string> args(argc);
    std::vector<char*> pointers(args.size() + 1, nullptr);
    for (int i = 0; i < argc; ++i) {
        if (!exWideToUtf8(wide[i], args[i])) return EXIT_FAILURE;
        pointers[i] = args[i].data();
    }
    char** const argv = pointers.data();
#else
int main(int argc, char* argv[])
{
#endif
    const char* file = nullptr;
    const char* output = nullptr;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--help" || arg == "-h") {
            usage(stdout);
            return EXIT_SUCCESS;
        }
        if (i + 1 < argc && argv[i + 1][0] && argv[i + 1][0] != '-') {
            if (arg == "--config" && !file) {
                file = argv[++i];
                continue;
            }
            if (arg == "--snapshot" && !output) {
                output = argv[++i];
                continue;
            }
        }
        usage(stderr);
        return EXIT_FAILURE;
    }

    cai::Config config;
    std::string error;
    std::error_code ec;
    if (file || std::filesystem::exists("caminfo.ini", ec) || ec) {
        if (!cai::loadConfig(file ? file : "caminfo.ini", config, error)) {
            std::fprintf(stderr, "appcai: %s\n", error.c_str());
            return EXIT_FAILURE;
        }
    }

    EtHost app(argc, argv);
    if (output) return app.finish(runViewer(app, config, output));
    return app.finish(EtHost::runGui([&config] {
        EtHost host;
        return runViewer(host, config, nullptr);
    }));
}
