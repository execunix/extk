/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "env.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace fs = std::filesystem;

#define CHECK(expr) do { \
    if (!(expr)) { \
        std::cerr << "env_test failed at line " << __LINE__ << ": " #expr "\n"; \
        return false; \
    } \
} while (false)

static bool runTests(const fs::path& file)
{
    cai::Config config;
    std::string error;
    const auto path = file.u8string();
    CHECK(!cai::loadConfig(path, config, error));
    CHECK(!error.empty());

    const auto testFile = [&](const std::string& contents, bool valid) {
        {
            std::ofstream output(file, std::ios::binary);
            CHECK(output << contents);
        }
        CHECK(cai::loadConfig(path, config, error) == valid);
        CHECK(error.empty() == valid);
        std::ifstream input(file, std::ios::binary);
        const std::string after(std::istreambuf_iterator<char>(input), {});
        CHECK(after == contents);
        return true;
    };
    CHECK(testFile("", true));
    CHECK(config.count() == 25 && config.fps == 50);
    for (const auto& url : config.urls)
        CHECK(url.empty());

    CHECK(testFile("\xef\xbb\xbf[vIeW]\r\n Col = 1\r\nROW=5\r\nfps=60\r\n"
                   "; comment\r\n# comment\r\n[cam-0]\r\nuRl = \"Ab?a=1&b=2#C;D\"\r\n"
                   "[CAM-1]\r\nURL=old\r\nURL=\r\n[Other]\r\nURL=ignore\r\n"
                   "[Cam-24]\r\nURL='last'", true));
    CHECK(config.columns == 1 && config.rows == 5 && config.fps == 60);
    CHECK(config.urls[0] == "Ab?a=1&b=2#C;D");
    CHECK(config.urls[1].empty() && config.urls[24] == "last");

    const auto saved = config;
    for (const auto* invalid : { "COL=6", "COL=0", "ROW=-1", "ROW=6", "FPS=0", "FPS=61",
             "FPS=", "FPS=2x", "FPS=9999999999999", "[CAM-25]", "[CAM--1]",
             "[CAM-]", "[CAM-2", "FPS=private-value", "private-value" }) {
        CHECK(testFile(std::string("[CAM-0]\nURL=private-value\n[VIEW]\n") + invalid, false));
        CHECK(error.find("private-value") == std::string::npos);
        CHECK(config.columns == saved.columns && config.rows == saved.rows);
        CHECK(config.fps == saved.fps && config.urls == saved.urls);
    }

    CHECK(testFile("[VIEW]\nCOL=5\nROW=1\nFPS=1", true));
    CHECK(config.count() == 5 && config.fps == 1 && config.urls[0].empty());
    return true;
}

int main()
{
    const auto id = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("appcai-env-" + std::to_string(id));
    if (!fs::create_directory(dir))
        return 1;
    const auto file = dir / fs::u8path(u8"\uc124\uc815.ini");
    const bool passed = runTests(file);
    fs::remove(file);
    fs::remove(dir);
    return passed ? 0 : 1;
}
