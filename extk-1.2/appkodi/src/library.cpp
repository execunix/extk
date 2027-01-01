/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "library.h"
#include <explat.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

std::string lowerExt(const std::string& path) {
    std::string ext(ExPath::extension(path));
    for (char& c : ext) {
        c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    }
    return ext;
}

bool inList(const std::string& ext, const char* const* list) {
    for (; *list != nullptr; ++list) {
        if (ext == *list) {
            return true;
        }
    }
    return false;
}

const char* const kVideoExt[] = { "mp4", "m4v", "mkv", "avi", "mov", "webm", "mpg", "mpeg", "ts", "m2ts",
                                  "wmv", "flv", "ogv", "3gp", "vob", nullptr };
const char* const kMusicExt[] = { "mp3", "flac", "wav", "ogg", "oga", "m4a", "aac", "opus", "wma", "ape",
                                  "aiff", "mka", nullptr };
const char* const kPictureExt[] = {
    "jpg", "jpeg", "png", "bmp",
#ifndef EX_NO_GIF
    "gif",
#endif
#ifndef EX_NO_TIFF
    "tif", "tiff",
#endif
    nullptr
};

// case-insensitive, digit runs compared by value ("track2" < "track10")
bool naturalLess(const std::string& a, const std::string& b) {
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        const unsigned char ca = static_cast<unsigned char>(a[i]);
        const unsigned char cb = static_cast<unsigned char>(b[j]);
        if (isdigit(ca) && isdigit(cb)) {
            size_t ie = i, je = j;
            while (ie < a.size() && isdigit(static_cast<unsigned char>(a[ie]))) ++ie;
            while (je < b.size() && isdigit(static_cast<unsigned char>(b[je]))) ++je;
            size_t az = i, bz = j;
            while (az < ie && a[az] == '0') ++az;
            while (bz < je && b[bz] == '0') ++bz;
            const size_t alen = ie - az, blen = je - bz;
            if (alen != blen) {
                return alen < blen;
            }
            const int cmp = a.compare(az, alen, b, bz, blen);
            if (cmp != 0) {
                return cmp < 0;
            }
            i = ie;
            j = je;
            continue;
        }
        const int la = tolower(ca);
        const int lb = tolower(cb);
        if (la != lb) {
            return la < lb;
        }
        ++i;
        ++j;
    }
    return (a.size() - i) < (b.size() - j);
}

int rank(EntryType t) {
    switch (t) {
        case EntryType::Parent: return 0;
        case EntryType::Source: return 1;
        case EntryType::Folder: return 2;
        default: return 3;
    }
}

uint32 be32(const uint8* p) { return (uint32(p[0]) << 24) | (uint32(p[1]) << 16) | (uint32(p[2]) << 8) | p[3]; }
uint32 le32(const uint8* p) { return (uint32(p[3]) << 24) | (uint32(p[2]) << 16) | (uint32(p[1]) << 8) | p[0]; }
#ifndef EX_NO_GIF
uint32 le16(const uint8* p) { return (uint32(p[1]) << 8) | p[0]; }
#endif

void walk(const std::string& dir, MediaKind kind, bool showHidden, int depth, size_t& budget,
          std::vector<MediaEntry>& out) {
    DIR* d = opendir(dir.c_str());
    if (d == nullptr) {
        return;
    }
    std::vector<std::string> subdirs;
    for (dirent* e = readdir(d); e != nullptr && budget > 0U; e = readdir(d)) {
        --budget;
        const char* n = e->d_name;
        if (n[0] == '.' && (!showHidden || n[1] == '\0' || (n[1] == '.' && n[2] == '\0'))) {
            continue;
        }
        const std::string path = ExPath::join(dir, n);
        struct stat st;
        if (stat(path.c_str(), &st) != 0) {
            continue;
        }
        if (S_ISDIR(st.st_mode)) {
            if (depth > 0) {
                subdirs.push_back(path);
            }
            continue;
        }
        const EntryType t = Library::classify(path);
        if (S_ISREG(st.st_mode) && Library::accepts(kind, t) && t != EntryType::Other) {
            MediaEntry m;
            m.type = t;
            m.name = n;
            m.path = path;
            m.size = static_cast<int64>(st.st_size);
            m.mtime = static_cast<int64>(st.st_mtime);
            out.push_back(m);
        }
    }
    closedir(d);
    for (const std::string& s : subdirs) {
        if (budget == 0U) {
            break;
        }
        walk(s, kind, showHidden, depth - 1, budget, out);
    }
}

} // namespace

namespace Library {

EntryType classify(const std::string& path) {
    const std::string ext = lowerExt(path);
    if (ext.empty()) {
        return EntryType::Other;
    }
    if (inList(ext, kVideoExt)) return EntryType::Video;
    if (inList(ext, kMusicExt)) return EntryType::Music;
    if (inList(ext, kPictureExt)) return EntryType::Picture;
    return EntryType::Other;
}

bool accepts(MediaKind kind, EntryType type) {
    switch (kind) {
        case MediaKind::Video: return type == EntryType::Video;
        case MediaKind::Music: return type == EntryType::Music;
        case MediaKind::Pictures: return type == EntryType::Picture;
        default: return true;
    }
}

const char* kindTitle(MediaKind kind) {
    switch (kind) {
        case MediaKind::Video: return "동영상";
        case MediaKind::Music: return "음악";
        case MediaKind::Pictures: return "사진";
        default: return "파일";
    }
}

const char* typeName(EntryType type) {
    switch (type) {
        case EntryType::Parent: return "상위 폴더";
        case EntryType::Source: return "미디어 소스";
        case EntryType::Folder: return "폴더";
        case EntryType::Video: return "동영상 파일";
        case EntryType::Music: return "음악 파일";
        case EntryType::Picture: return "사진 파일";
        default: return "파일";
    }
}

bool listDir(const std::string& dir, MediaKind kind, bool showHidden, std::vector<MediaEntry>& out,
             std::string& err) {
    out.clear();
    DIR* d = opendir(dir.c_str());
    if (d == nullptr) {
        err = std::string(strerror(errno)) + ": " + displayPath(dir);
        return false;
    }
    for (dirent* e = readdir(d); e != nullptr; e = readdir(d)) {
        const char* n = e->d_name;
        if (n[0] == '.' && (!showHidden || n[1] == '\0' || (n[1] == '.' && n[2] == '\0'))) {
            continue;
        }
        const std::string path = ExPath::join(dir, n);
        struct stat st;
        if (stat(path.c_str(), &st) != 0) {
            continue;
        }
        MediaEntry m;
        m.name = n;
        m.path = path;
        m.size = static_cast<int64>(st.st_size);
        m.mtime = static_cast<int64>(st.st_mtime);
        if (S_ISDIR(st.st_mode)) {
            m.type = EntryType::Folder;
        } else if (S_ISREG(st.st_mode)) {
            m.type = classify(path);
            if (!accepts(kind, m.type)) {
                continue;
            }
        } else {
            continue;
        }
        out.push_back(m);
    }
    closedir(d);
    return true;
}

void sort(std::vector<MediaEntry>& items, SortMode mode) {
    std::stable_sort(items.begin(), items.end(), [mode](const MediaEntry& a, const MediaEntry& b) {
        const int ra = rank(a.type);
        const int rb = rank(b.type);
        if (ra != rb) {
            return ra < rb;
        }
        if (ra <= 1) { // parent and sources keep their order
            return false;
        }
        if (mode == SortMode::Date && a.mtime != b.mtime) {
            return a.mtime > b.mtime; // newest first
        }
        if (mode == SortMode::Size && ra == 3 && a.size != b.size) {
            return a.size > b.size;   // largest first
        }
        return naturalLess(a.name, b.name);
    });
}

std::vector<MediaEntry> recent(const std::vector<std::string>& roots, MediaKind kind, bool showHidden,
                               size_t max) {
    std::vector<MediaEntry> all;
    if (max == 0U) {
        return all;
    }
    for (const std::string& r : roots) {
        size_t budget = 5000U; // directory entries per source
        walk(r, kind, showHidden, 4, budget, all);
    }
    const auto newestFirst = [](const MediaEntry& a, const MediaEntry& b) {
        return (a.mtime != b.mtime) ? (a.mtime > b.mtime) : naturalLess(a.name, b.name);
    };
    if (all.size() > max) {
        std::partial_sort(all.begin(), all.begin() + max, all.end(), newestFirst);
        all.resize(max);
    } else {
        std::sort(all.begin(), all.end(), newestFirst);
    }
    return all;
}

std::string findCover(const std::string& dir) {
    static const char* const names[] = {
        "folder.jpg", "folder.png", "cover.jpg", "cover.png", "front.jpg",
        "front.png", "poster.jpg", "poster.png", "Folder.jpg", "Cover.jpg",
#ifndef EX_NO_GIF
        "folder.gif", "cover.gif", "front.gif", "poster.gif", "Folder.gif", "Cover.gif",
#endif
#ifndef EX_NO_TIFF
        "folder.tif", "cover.tif", "front.tif", "poster.tif", "Folder.tif", "Cover.tif",
        "folder.tiff", "cover.tiff", "front.tiff", "poster.tiff", "Folder.tiff", "Cover.tiff",
#endif
        nullptr
    };
    for (const char* const* n = names; *n != nullptr; ++n) {
        const std::string p = ExPath::join(dir, *n);
        struct stat st;
        if (stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode)) {
            return p;
        }
    }
    return std::string();
}

int64 wavDurationMs(const std::string& path) {
    if (lowerExt(path) != "wav") {
        return -1;
    }
    std::ifstream in(path, std::ios::binary);
    uint8 hdr[12];
    if (!in.read(reinterpret_cast<char*>(hdr), 12) || memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0) {
        return -1;
    }
    uint32 byteRate = 0U;
    for (int guard = 0; guard < 64; ++guard) { // walk the chunks
        uint8 ch[8];
        if (!in.read(reinterpret_cast<char*>(ch), 8)) {
            return -1;
        }
        const uint32 len = le32(ch + 4);
        if (memcmp(ch, "fmt ", 4) == 0) {
            uint8 fmt[16];
            if (len < 16U || !in.read(reinterpret_cast<char*>(fmt), 16)) {
                return -1;
            }
            byteRate = le32(fmt + 8);
            in.seekg(static_cast<std::streamoff>(len - 16U + (len & 1U)), std::ios::cur);
        } else if (memcmp(ch, "data", 4) == 0) {
            return (byteRate > 0U) ? static_cast<int64>(len) * 1000 / byteRate : -1;
        } else {
            in.seekg(static_cast<std::streamoff>(len + (len & 1U)), std::ios::cur);
        }
    }
    return -1;
}

bool imageSize(const std::string& path, int32& w, int32& h) {
#ifndef EX_NO_TIFF
    // The first TIFF directory can be anywhere in the file.
    const std::string ext = lowerExt(path);
    if (ext == "tif" || ext == "tiff") {
        ExImage image;
        if (!image.load(path.c_str(), true)) return false;
        w = image.width;
        h = image.height;
        return true;
    }
#endif
    std::ifstream in(path, std::ios::binary);
    uint8 b[32];
    if (!in.read(reinterpret_cast<char*>(b), 26)) {
        return false;
    }
    if (memcmp(b, "\x89PNG", 4) == 0) {
        w = static_cast<int32>(be32(b + 16));
        h = static_cast<int32>(be32(b + 20));
        return true;
    }
#ifndef EX_NO_GIF
    if (memcmp(b, "GIF87a", 6) == 0 || memcmp(b, "GIF89a", 6) == 0) {
        w = static_cast<int32>(le16(b + 6));
        h = static_cast<int32>(le16(b + 8));
        return w > 0 && h > 0;
    }
#endif
    if (b[0] == 'B' && b[1] == 'M') {
        w = static_cast<int32>(le32(b + 18));
        h = std::abs(static_cast<int32>(le32(b + 22)));
        return true;
    }
    if (b[0] == 0xFF && b[1] == 0xD8) { // JPEG: find a SOFn marker
        in.seekg(2, std::ios::beg);
        for (int guard = 0; guard < 1000; ++guard) {
            uint8 m[4];
            if (!in.read(reinterpret_cast<char*>(m), 4) || m[0] != 0xFF) {
                return false;
            }
            const uint8 marker = m[1];
            const uint32 len = (uint32(m[2]) << 8) | m[3];
            if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC) {
                uint8 s[5];
                if (!in.read(reinterpret_cast<char*>(s), 5)) {
                    return false;
                }
                h = static_cast<int32>((uint32(s[1]) << 8) | s[2]);
                w = static_cast<int32>((uint32(s[3]) << 8) | s[4]);
                return true;
            }
            if (len < 2U) {
                return false;
            }
            in.seekg(static_cast<std::streamoff>(len - 2U), std::ios::cur);
        }
    }
    return false;
}

std::string expandHome(const std::string& path) {
    if (path.empty() || path[0] != '~') {
        return path;
    }
    const char* home = getenv("HOME");
    return std::string((home != nullptr) ? home : "") + path.substr(1);
}

std::string displayPath(const std::string& path) {
    const char* home = getenv("HOME");
    if (home != nullptr && *home != '\0') {
        const std::string h(home);
        if (path == h) {
            return "~";
        }
        if (path.compare(0, h.size(), h) == 0 && path.size() > h.size() && path[h.size()] == '/') {
            return "~" + path.substr(h.size());
        }
    }
    return path;
}

std::string parentDir(const std::string& path) {
    std::string_view p = path;
    while (p.size() > 1U && ExPath::isSeparator(p.back())) p.remove_suffix(1);
    return std::string(ExPath::dirName(p));
}

std::string formatSize(int64 bytes) {
    char buf[32];
    if (bytes < 1024) {
        snprintf(buf, sizeof(buf), "%lld B", static_cast<long long>(bytes));
    } else if (bytes < 1024LL * 1024) {
        snprintf(buf, sizeof(buf), "%.1f KB", static_cast<double>(bytes) / 1024.);
    } else if (bytes < 1024LL * 1024 * 1024) {
        snprintf(buf, sizeof(buf), "%.1f MB", static_cast<double>(bytes) / (1024. * 1024.));
    } else {
        snprintf(buf, sizeof(buf), "%.2f GB", static_cast<double>(bytes) / (1024. * 1024. * 1024.));
    }
    return buf;
}

std::string formatTime(int64 ms) {
    if (ms < 0) {
        return "--:--";
    }
    const int64 s = ms / 1000;
    char buf[32];
    if (s >= 3600) {
        snprintf(buf, sizeof(buf), "%lld:%02lld:%02lld", static_cast<long long>(s / 3600),
                 static_cast<long long>((s / 60) % 60), static_cast<long long>(s % 60));
    } else {
        snprintf(buf, sizeof(buf), "%lld:%02lld", static_cast<long long>(s / 60), static_cast<long long>(s % 60));
    }
    return buf;
}

std::string formatDate(int64 sec) {
    const time_t t = static_cast<time_t>(sec);
    struct tm tmv;
    localtime_r(&t, &tmv);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tmv);
    return buf;
}

} // namespace Library
