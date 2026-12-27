/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "settings.h"
#include <extools.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include <sys/stat.h>

namespace {

const char* const kSourceKeys[3] = { "source.video", "source.music", "source.pictures" };
const char* const kPlayerKeys[] = { "auto", "mpv", "ffplay", "gstreamer", "custom" };

std::string trim(const std::string& s) {
    const size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) {
        return std::string();
    }
    const size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

std::vector<std::string> splitSources(const std::string& v) {
    std::vector<std::string> out;
    std::stringstream ss(v);
    std::string item;
    while (std::getline(ss, item, ';')) {
        item = trim(item);
        if (!item.empty()) {
            out.push_back(Library::expandHome(item));
        }
    }
    return out;
}

int32 clampInt(const std::string& v, int32 lo, int32 hi, int32 def) {
    char* end = nullptr;
    const long n = strtol(v.c_str(), &end, 10);
    if (end == v.c_str()) {
        return def;
    }
    return static_cast<int32>(std::max<long>(lo, std::min<long>(hi, n)));
}

bool mkdirs(const std::string& dir) {
    if (dir.empty() || dir == "/" || dir == ".") {
        return true;
    }
    struct stat st;
    if (stat(dir.c_str(), &st) == 0) {
        return S_ISDIR(st.st_mode);
    }
    if (!mkdirs(Library::parentDir(dir))) {
        return false;
    }
    return mkdir(dir.c_str(), 0755) == 0;
}

} // namespace

void Settings::setDefaults() {
    player = PlayerChoice::Auto;
    customCommand = "mpv --fs {file}";
    volume = 80;
    slideshowSec = 5;
    showHidden = false;
    repeat = false;
    shuffle = false;
    sort = SortMode::Name;
    theme = SkinTheme::Night;
    sources[0] = { Library::expandHome("~/Videos") };
    sources[1] = { Library::expandHome("~/Music") };
    sources[2] = { Library::expandHome("~/Pictures") };
}

bool Settings::load(const std::string& file) {
    path = file;
    setDefaults();
    std::ifstream in(file);
    if (!in) {
        return false;
    }
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') {
            continue;
        }
        const size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string k = trim(line.substr(0, eq));
        const std::string v = trim(line.substr(eq + 1));
        if (k == "player") {
            for (int i = 0; i < static_cast<int>(PlayerChoice::Max); ++i) {
                if (v == kPlayerKeys[i]) {
                    player = static_cast<PlayerChoice>(i);
                }
            }
        } else if (k == "player.custom") {
            customCommand = v;
        } else if (k == "volume") {
            volume = clampInt(v, 0, 100, volume);
        } else if (k == "slideshow") {
            slideshowSec = clampInt(v, 1, 60, slideshowSec);
        } else if (k == "hidden") {
            showHidden = clampInt(v, 0, 1, 0) != 0;
        } else if (k == "repeat") {
            repeat = clampInt(v, 0, 1, 0) != 0;
        } else if (k == "shuffle") {
            shuffle = clampInt(v, 0, 1, 0) != 0;
        } else if (k == "sort") {
            sort = static_cast<SortMode>(clampInt(v, 0, 2, 0));
        } else if (k == "theme") {
            if (v == "night") theme = SkinTheme::Night;
            else if (v == "day") theme = SkinTheme::Day;
        } else {
            for (int i = 0; i < 3; ++i) {
                if (k == kSourceKeys[i]) {
                    sources[i] = splitSources(v);
                }
            }
        }
    }
    return true;
}

bool Settings::save(std::string& err) const {
    if (!mkdirs(Library::parentDir(path))) {
        err = "cannot create " + Library::parentDir(path);
        return false;
    }
    std::ofstream out(path, std::ios::trunc);
    if (!out) {
        err = "cannot write " + path;
        return false;
    }
    out << "# appkodi settings (written by appkodi; edit while it is not running)\n"
        << "player=" << kPlayerKeys[static_cast<int>(player)] << "\n"
        << "player.custom=" << customCommand << "\n"
        << "volume=" << volume << "\n"
        << "slideshow=" << slideshowSec << "\n"
        << "hidden=" << (showHidden ? 1 : 0) << "\n"
        << "repeat=" << (repeat ? 1 : 0) << "\n"
        << "shuffle=" << (shuffle ? 1 : 0) << "\n"
        << "sort=" << static_cast<int>(sort) << "\n"
        << "theme=" << (theme == SkinTheme::Day ? "day" : "night") << "\n";
    for (int i = 0; i < 3; ++i) {
        out << kSourceKeys[i] << "=";
        for (size_t j = 0; j < sources[i].size(); ++j) {
            out << (j > 0 ? ";" : "") << Library::displayPath(sources[i][j]);
        }
        out << "\n";
    }
    if (!out) {
        err = "write failed: " + path;
        return false;
    }
    return true;
}

const std::vector<std::string>& Settings::sourcesOf(MediaKind kind) const {
    static const std::vector<std::string> none;
    const int i = static_cast<int>(kind);
    return (i >= 0 && i < 3) ? sources[i] : none;
}

std::vector<std::string> Settings::allSources() const {
    std::vector<std::string> out;
    for (int i = 0; i < 3; ++i) {
        for (const std::string& s : sources[i]) {
            if (std::find(out.begin(), out.end(), s) == out.end()) {
                out.push_back(s);
            }
        }
    }
    const std::string home = Library::expandHome("~");
    if (!home.empty() && std::find(out.begin(), out.end(), home) == out.end()) {
        out.push_back(home);
    }
    out.push_back("/");
    return out;
}

std::string Settings::defaultPath() {
    const char* xdg = getenv("XDG_CONFIG_HOME");
    const std::string base = (xdg != nullptr && *xdg != '\0') ? std::string(xdg) : Library::expandHome("~/.config");
    return ExPath::join(base, "appkodi/appkodi.ini");
}

const char* Settings::playerName(PlayerChoice c) {
    switch (c) {
        case PlayerChoice::Mpv: return "mpv";
        case PlayerChoice::Ffplay: return "ffplay";
        case PlayerChoice::GStreamer: return "GStreamer";
        case PlayerChoice::Custom: return "사용자 지정";
        default: return "자동";
    }
}
