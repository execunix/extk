/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "workfiles.h"
#include <extextlayout.h>
#include <exiconv.h>
#include <explat.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <utility>

namespace {

namespace fs = std::filesystem;

// Bound synchronous work in the sidebar, including trees with no matching files.
constexpr size_t entryLimit = 4096;
constexpr size_t searchLimit = 8U * 1024U * 1024U;
constexpr size_t hitLimit = 500;

bool validName(const std::string& name) noexcept {
    return !name.empty() && name.find_first_of("\r\n\t") == std::string::npos && isWorkText(name);
}

enum class Read { Ok, Error, TooLarge, Binary, Limit };

Read readText(const fs::path& file, std::string& text, size_t& budget) {
    std::error_code ec;
    if (!fs::is_regular_file(file, ec)) return Read::Error;
    const auto size = fs::file_size(file, ec);
    if (ec) return Read::Error;
    if (size > workFileLimit) return Read::TooLarge;
    if (size > budget) return Read::Limit;
    budget -= static_cast<size_t>(size);

    std::ifstream in(file, std::ios::binary);
    if (!in) return Read::Error;
    // One extra byte detects growth during the read without an unbounded allocation.
    std::string bytes(static_cast<size_t>(size) + 1U, '\0');
    in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (in.bad() || !in.eof() || in.gcount() != static_cast<std::streamsize>(size)) return Read::Error;
    bytes.pop_back();
    if (!isWorkText(bytes)) return Read::Binary;
    text = std::move(bytes);
    return Read::Ok;
}

// The browser may follow a link selected by the user. Recursive searches never
// follow one, even if the target is outside the workspace or points to a parent.
bool readDirectory(const std::string& dir, bool searching, size_t& remaining,
                   std::vector<WorkEntry>& out, std::string& err) {
    out.clear();
    if (!validName(dir)) {
        err = "폴더 경로를 확인하세요.";
        return false;
    }
    std::error_code ec;
    const auto root = fs::absolute(fs::u8path(dir), ec);
    if (ec) {
        err = "폴더 경로를 찾을 수 없습니다.";
        return false;
    }
    fs::directory_iterator it(root, ec);
    if (ec) {
        err = "폴더를 열 수 없습니다.";
        return false;
    }
    for (; it != fs::directory_iterator(); it.increment(ec)) {
        if (remaining == 0) {
            err = searching ? "파일과 폴더가 많아 일부만 검색했습니다." : "파일과 폴더가 많아 일부만 표시합니다.";
            break;
        }
        --remaining;
        const auto name = it->path().filename().u8string();
        if (!validName(name)) continue;
        std::error_code statusError;
        const auto status = searching ? it->symlink_status(statusError) : it->status(statusError);
        if (statusError || (!fs::is_directory(status) && !fs::is_regular_file(status))) continue;
        if (searching && fs::is_directory(status) &&
            (name == ".git" || name == ".svn" || name == ".hg" || name == "out" ||
             name == "build" || name == "node_modules")) continue;
        out.push_back({it->path().u8string(), name, fs::is_directory(status)});
    }
    if (ec) err = "폴더의 일부 항목을 읽을 수 없습니다.";
    std::sort(out.begin(), out.end(), [](const WorkEntry& a, const WorkEntry& b) {
        if (a.directory != b.directory) return a.directory;
        return a.name < b.name;
    });
    return true;
}

std::string lowerAscii(std::string s) {
    for (char& ch : s) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return s;
}

std::string snippet(std::string_view line, const std::vector<size_t>& breaks, size_t index) {
    const size_t hit = breaks[index];
    const size_t begin = *std::lower_bound(breaks.begin(), breaks.end(), hit > 30 ? hit - 30 : 0);
    const size_t end = *std::prev(std::upper_bound(breaks.begin(), breaks.end(), begin + 140));
    std::string text(line.substr(begin, end - begin));
    std::replace(text.begin(), text.end(), '\t', ' ');
    std::replace(text.begin(), text.end(), '\r', ' ');
    if (begin != 0) text.insert(0, "…");
    if (end < line.size()) text += "…";
    return text;
}

void findLines(const std::string& path, const std::string& text, const std::string& needle,
               std::vector<SearchHit>& out) {
    std::string folded;
    if (!exNormalizeNfc(text, folded)) return;
    folded = lowerAscii(std::move(folded));
    size_t begin = text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3U : 0U;
    size_t original = begin;
    int32 line = 1;
    // Canonical normalization preserves line and grapheme boundaries but may
    // change the UTF-8 byte offsets. Use the same ordinal in the original line.
    while (out.size() < hitLimit) {
        const size_t pos = folded.find(needle, begin);
        if (pos == std::string::npos) break;
        size_t next;
        while ((next = folded.find('\n', begin)) < pos) {
            begin = next + 1;
            original = text.find('\n', original) + 1;
            ++line;
        }
        const auto normalized = std::string_view(folded).substr(begin, next - begin);
        const auto boundaries = exGraphemeBoundaries(normalized);
        if (boundaries.empty()) return;
        const size_t index = std::upper_bound(boundaries.begin(), boundaries.end(), pos - begin)
                             - boundaries.begin() - 1;
        const size_t end = text.find('\n', original);
        auto raw = std::string_view(text).substr(original, end - original);
        if (!raw.empty() && raw.back() == '\r') raw.remove_suffix(1);
        const auto offsets = exGraphemeBoundaries(raw);
        if (index < offsets.size()) {
            out.push_back({path, snippet(raw, offsets, index), line, static_cast<int32>(index + 1)});
        }
        if (next == std::string::npos) break;
        begin = next + 1;
        original = end + 1;
        ++line;
    }
}

} // namespace

bool sameWorkFile(const std::string& a, const std::string& b) {
    if (a.empty() || b.empty()) return false;
    if (a == b) return true;
    std::error_code error;
    const auto first = fs::u8path(a);
    const auto second = fs::u8path(b);
    if (fs::equivalent(first, second, error)) return true;
    const auto left = fs::weakly_canonical(first, error);
    if (error) return false;
    const auto right = fs::weakly_canonical(second, error);
    return !error && left == right;
}

bool readDesignFile(const std::string& path, std::string& text) {
    if (path.empty() || path.find('\0') != path.npos || !exValidUtf8(path)) return false;
#ifdef WIN32
    std::wstring native;
    if (!ExPath::toWin32(path, native)) return false;
    const fs::path file(native);
#else
    const auto file = fs::u8path(path);
#endif
    std::error_code ec;
    if (!fs::is_regular_file(file, ec)) return false;
    std::ifstream in(file, std::ios::binary);
    if (!in) return false;
    std::string bytes;
    char buf[8192];
    while (in.read(buf, sizeof(buf)) || in.gcount() > 0)
        bytes.append(buf, static_cast<size_t>(in.gcount()));
    if (in.bad() || !in.eof()) return false;
    text = std::move(bytes);
    return true;
}

bool isWorkText(std::string_view text) noexcept {
    if (!exValidUtf8(text)) return false;
    for (size_t i = 0; i < text.size(); ++i) {
        const auto ch = static_cast<unsigned char>(text[i]);
        if ((ch < 0x20 && ch != '\t' && ch != '\r' && ch != '\n') || ch == 0x7f ||
            (ch == 0xc2 && static_cast<unsigned char>(text[i + 1]) < 0xa0)) return false;
    }
    return true;
}

bool readWorkText(const std::string& path, std::string& text, std::string& err) {
    err.clear();
    if (!validName(path)) {
        err = "파일 경로를 확인하세요.";
        return false;
    }
    size_t budget = workFileLimit;
    switch (readText(fs::u8path(path), text, budget)) {
        case Read::Ok: return true;
        case Read::Binary: err = "UTF-8 텍스트 파일만 열 수 있습니다."; break;
        case Read::TooLarge:
        case Read::Limit: err = "2 MiB 이하의 파일만 열 수 있습니다."; break;
        case Read::Error: err = "파일을 읽을 수 없습니다."; break;
    }
    return false;
}

bool listWorkFiles(const std::string& dir, std::vector<WorkEntry>& out, std::string& err) {
    err.clear();
    size_t remaining = entryLimit;
    return readDirectory(dir, false, remaining, out, err);
}

bool searchWorkFiles(const std::string& dir, const std::string& query,
                     std::vector<SearchHit>& out, std::string& err) {
    out.clear();
    err.clear();
    if (query.empty() || !isWorkText(query) || query.find_first_of("\r\n") != std::string::npos) {
        err = "한 줄로 검색어를 입력하세요.";
        return false;
    }
    std::string needle;
    if (!exNormalizeNfc(query, needle)) return false;
    needle = lowerAscii(std::move(needle));
    size_t remaining = entryLimit;
    size_t budget = searchLimit;
    std::vector<std::string> folders{dir};
    std::vector<WorkEntry> entries;
    for (size_t i = 0; i < folders.size(); ++i) {
        if (!readDirectory(folders[i], true, remaining, entries, err)) {
            if (i == 0) return false;
            err = "일부 폴더를 검색할 수 없습니다.";
            continue;
        }
        for (const auto& entry : entries) {
            if (entry.directory) {
                folders.push_back(entry.path);
                continue;
            }
            std::string text;
            const auto result = readText(fs::u8path(entry.path), text, budget);
            if (result == Read::Limit) {
                err = "검색 범위가 커서 일부 파일만 검색했습니다. 하위 폴더를 선택하세요.";
                return true;
            }
            if (result == Read::Error) err = "일부 파일을 읽을 수 없습니다.";
            if (result != Read::Ok) continue;
            findLines(entry.path, text, needle, out);
            if (out.size() == hitLimit) {
                err = "검색 결과를 500줄까지 표시합니다.";
                return true;
            }
        }
        if (remaining == 0 && i + 1 < folders.size()) {
            err = "파일과 폴더가 많아 일부만 검색했습니다.";
            break;
        }
    }
    return true;
}
