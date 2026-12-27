/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "gameview.h"

#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string_view>

#ifdef _MSC_VER
#include <etplat.h>
#include <string>
#include <vector>
#endif

namespace {

void usage(FILE* stream, const char* program) {
    std::fprintf(stream, "Usage: %s [--seed N] [--snapshot FILE.png]\n"
                         "       %s --help\n", program, program);
}

int runGame(EtHost& host, std::optional<uint32_t> seed, const char* snapshot);

} // namespace

#ifdef _MSC_VER
int wmain(int argc, wchar_t* wide[]) {
    // The host and PNG writer expect UTF-8, including for non-ASCII paths.
    etConsoleUtf8();
    std::vector<std::string> args(static_cast<size_t>(argc));
    std::vector<char*> pointers(args.size() + 1, nullptr);
    for (size_t i = 0; i < args.size(); ++i) {
        if (!exWideToUtf8(wide[i], args[i])) {
            std::fputs("apptetris: invalid UTF-16 command line\n", stderr);
            return EXIT_FAILURE;
        }
        pointers[i] = args[i].data();
    }
    char** const argv = pointers.data();
#else
int main(int argc, char* argv[]) {
#endif
    std::optional<uint32_t> seed;
    const char* snapshot = nullptr;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "-h" || arg == "--help") {
            usage(stdout, argv[0]);
            return EXIT_SUCCESS;
        }
        if (arg == "--seed" && !seed && i + 1 < argc) {
            const std::string_view value(argv[++i]);
            uint32_t n;
            const char* const end = value.data() + value.size();
            const auto result = std::from_chars(value.data(), end, n);
            if (result.ec == std::errc() && result.ptr == end) {
                seed = n;
                continue;
            }
        } else if (arg == "--snapshot" && !snapshot && i + 1 < argc &&
                   argv[i + 1][0] && argv[i + 1][0] != '-') {
            snapshot = argv[++i];
            continue;
        }
        usage(stderr, argv[0]);
        return EXIT_FAILURE;
    }

    EtHost app(argc, argv);
    if (snapshot) return runGame(app, seed, snapshot);
    return app.finish(EtHost::runGui([seed] {
        EtHost host;
        return runGame(host, seed, nullptr);
    }));
}

namespace {

int runGame(EtHost& host, std::optional<uint32_t> seed, const char* snapshot) {
    if (!host.open("libextk Tetris", GameView::Size, GameView::Size,
                   snapshot ? EtHost::Headless : EtHost::Resizable)) {
#ifdef WIN32
        std::fputs("apptetris: cannot open the Win32 window or canvas.\n", stderr);
#else
        std::fputs("apptetris: cannot open window. Use an X11 build with DISPLAY or --snapshot.\n", stderr);
#endif
        return host.finish(EXIT_FAILURE);
    }
    if (!GameView::create(host, seed ? *seed : std::random_device{}())) {
        std::fprintf(stderr, "apptetris: cannot load a font. Set ET_FONT to a font file.\n");
        return host.finish(EXIT_FAILURE);
    }
    if (!snapshot) return host.run();

    const bool ok = host.renderPng(snapshot);
    if (!ok) std::fprintf(stderr, "apptetris: cannot write %s\n", snapshot);
    return host.finish(ok ? EXIT_SUCCESS : EXIT_FAILURE);
}

} // namespace
