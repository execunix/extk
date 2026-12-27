/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "ffctx.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>

namespace fs = std::filesystem;
using namespace std::chrono_literals;
using cai::State;

#define CHECK(expr) do { \
    if (!(expr)) { \
        std::cerr << "media_test failed at line " << __LINE__ << ": " #expr "\n"; \
        return false; \
    } \
} while (false)

static bool waitFor(const cai::Monitor& monitor, int id, State expected)
{
    const auto deadline = std::chrono::steady_clock::now() + 5s;
    while (monitor.state(id) != expected) {
        if (std::chrono::steady_clock::now() >= deadline)
            return false;
        std::this_thread::sleep_for(5ms);
    }
    return true;
}

static bool runTests(const fs::path& file)
{
    // Black, then white. The stream exercises scaling and presentation timing
    // without a network source, encoder or external media fixture.
    {
        std::ofstream clip(file, std::ios::binary);
        clip << "YUV4MPEG2 W1600 H900 F1:1 Ip A1:1 C420jpeg\n";
        for (const int luma : { 16, 235 }) {
            clip << "FRAME\n" << std::string(1600 * 900, char(luma))
                 << std::string(1600 * 900 / 2, char(128));
        }
        CHECK(clip.flush());
    }

    cai::Monitor monitor;
    const auto url = file.u8string();
    CHECK(!monitor.start(-1, url) && !monitor.start(25, url));
    CHECK(!monitor.start(0, "") && monitor.state(0) == State::Empty);
    CHECK(monitor.start(0, url + ".missing"));
    CHECK(monitor.start(24, url) && !monitor.start(24, url));
    monitor.select(24);
    CHECK(monitor.selected() == 24);
    CHECK(waitFor(monitor, 24, State::Playing));
    const auto first = monitor.frame(24);
    CHECK(first && first->width == 1280 && first->height == 720);
    CHECK(first->stride >= 4 * first->width && first->stride % 4 == 0);
    CHECK(first->pixels.size() == size_t(first->stride * first->height));
    CHECK(waitFor(monitor, 24, State::Ended));
    const auto last = monitor.frame(24);
    CHECK(last && last->pixels[1] > 240 && first->pixels[1] < 16);
    CHECK(waitFor(monitor, 0, State::Error) && !monitor.frame(0));
    monitor.stop();
    CHECK(!monitor.frame(24) && monitor.state(24) == State::Empty);
    CHECK(monitor.start(0, url) && waitFor(monitor, 0, State::Playing));
    monitor.stop();
    CHECK(monitor.state(0) == State::Empty && last->pixels[1] > 240);
    return true;
}

int main()
{
    const auto id = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("appcai-media-" + std::to_string(id));
    if (!fs::create_directory(dir))
        return 1;
    const auto file = dir / "test.y4m";
    const bool passed = runTests(file);
    fs::remove(file);
    fs::remove(dir);
    return passed ? 0 : 1;
}
