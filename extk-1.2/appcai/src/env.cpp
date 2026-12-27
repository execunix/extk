/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "env.h"

#include <charconv>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <utility>

namespace cai {
namespace {

std::string_view trim(std::string_view text) noexcept
{
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string_view::npos)
        return {};
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

std::string upperName(std::string_view text)
{
    std::string name(trim(text));
    for (char& ch : name) {
        if (ch >= 'a' && ch <= 'z')
            ch -= 'a' - 'A';
    }
    return name;
}

bool readNumber(std::string_view text, int low, int high, int& value) noexcept
{
    if (text.empty())
        return false;
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end && value >= low && value <= high;
}

} // namespace

bool loadConfig(const std::string& path, Config& config, std::string& error)
{
    std::ifstream input(std::filesystem::u8path(path), std::ios::binary);
    if (!input) {
        error = "Cannot open configuration file";
        return false;
    }

    Config next;
    bool inView = false;
    int camera = -1;
    size_t lineNumber = 0;
    const auto invalid = [&](const char* reason) {
        error = "Configuration line " + std::to_string(lineNumber) + ": " + reason;
        return false;
    };

    std::string line;
    while (std::getline(input, line)) {
        ++lineNumber;
        std::string_view text(line);
        if (lineNumber == 1 && text.substr(0, 3) == "\xef\xbb\xbf")
            text.remove_prefix(3);
        text = trim(text);
        if (text.empty() || text.front() == ';' || text.front() == '#')
            continue;
        if (text.find('\0') != std::string_view::npos)
            return invalid("unexpected null character");

        if (text.front() == '[') {
            if (text.back() != ']')
                return invalid("invalid section header");
            const auto name = upperName(text.substr(1, text.size() - 2));
            inView = name == "VIEW";
            camera = -1;
            if (name.compare(0, 4, "CAM-") == 0
                && !readNumber(std::string_view(name).substr(4), 0, 24, camera))
                return invalid("camera index must be 0 to 24");
            continue;
        }

        const auto equals = text.find('=');
        if (equals == std::string_view::npos)
            return invalid("expected key=value");
        const auto key = upperName(text.substr(0, equals));
        auto value = trim(text.substr(equals + 1));
        if (value.size() >= 2 && (value.front() == '"' || value.front() == '\'')
            && value.front() == value.back())
            value = value.substr(1, value.size() - 2);

        if (inView) {
            if (key == "COL" && !readNumber(value, 1, 5, next.columns))
                return invalid("COL must be 1 to 5");
            if (key == "ROW" && !readNumber(value, 1, 5, next.rows))
                return invalid("ROW must be 1 to 5");
            if (key == "FPS" && !readNumber(value, 1, 60, next.fps))
                return invalid("FPS must be 1 to 60");
        } else if (camera >= 0 && key == "URL") {
            next.urls[camera] = value;
        }
    }
    if (input.bad() || !input.eof()) {
        error = "Cannot read configuration file";
        return false;
    }

    config = std::move(next);
    error.clear();
    return true;
}

} // namespace cai
