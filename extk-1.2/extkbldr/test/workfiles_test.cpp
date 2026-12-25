/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "workfiles.h"

#undef NDEBUG
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace {

namespace fs = std::filesystem;

void writeFile(const fs::path& path, const std::string& bytes) {
    std::ofstream file(path, std::ios::binary);
    file << bytes;
    file.close();
    assert(file);
}

void testFiles(const fs::path& root) {
    const auto dir = root.u8string();
    const auto nested = root / fs::u8path("문서");
    fs::create_directory(nested);
    fs::create_directory(root / ".git");
    fs::create_directory(root / "out");
    const std::string content = "\xEF\xBB\xBF" "Search here\r\n가나다😃\tSEARCH | Search\r\n";
    writeFile(root / "a.txt", content);
    writeFile(root / "b.txt", "");
    writeFile(root / ".git/ignore", "search");
    writeFile(root / "out/skip", "search");
    writeFile(root / "c.bin", std::string("Search\0", 7));
    writeFile(root / "d.bin", "Search\xed\xa0\x80");
    writeFile(nested / fs::u8path("한 글.txt"), "첫 줄\n두 번째 Search");
#ifndef WIN32
    fs::create_directory_symlink(root, nested / "back");
    fs::create_symlink(root / "a.txt", nested / "a|link");
    writeFile(root / "bad\nname", "search");
    writeFile(root / "bad\xff", "search");
    assert(mkfifo((root / "pipe").c_str(), 0600) == 0);
#endif

    std::string err;
    std::vector<WorkEntry> entries;
    assert(listWorkFiles(dir, entries, err) && err.empty());
    assert(entries.size() == 7 && entries[0].directory && entries[0].name == ".git");
    assert(entries[2].directory && entries[2].path == nested.u8string());
    assert(!entries[3].directory && entries[3].name == "a.txt" && entries[3].path == (root / "a.txt").u8string());
#ifndef WIN32
    assert(listWorkFiles(nested.u8string(), entries, err) && entries.size() == 3);
    assert(entries[0].directory && entries[0].name == "back" && entries[1].name == "a|link");
#endif
    assert(!listWorkFiles((root / "a.txt").u8string(), entries, err) && entries.empty() && !err.empty());

    std::string text;
    assert(readWorkText((root / "a.txt").u8string(), text, err) && text == content && err.empty());
    for (const auto* name : {"missing", "out", "c.bin", "d.bin"}) {
        assert(!readWorkText((root / name).u8string(), text, err) && text == content && !err.empty());
    }
    assert(readWorkText((root / "b.txt").u8string(), text, err) && text.empty());

    std::vector<SearchHit> hits;
    assert(searchWorkFiles(dir, "seaRCh", hits, err) && err.empty() && hits.size() == 3);
    assert(hits[0].path == (root / "a.txt").u8string() && hits[0].line == 1 && hits[0].column == 1);
    assert(hits[0].preview == "Search here");
    assert(hits[1].line == 2 && hits[1].column == 6 && hits[1].preview.find("SEARCH | Search") != std::string::npos);
    assert(hits[2].line == 2 && hits[2].column == 6 && hits[2].preview == "두 번째 Search");
    assert(searchWorkFiles(dir, "번", hits, err) && hits.size() == 1 && hits[0].column == 3);
    assert(searchWorkFiles(dir, "not present", hits, err) && hits.empty() && err.empty());
    const auto decomposed = nested / fs::u8path("한.txt");
    const std::string original = "\xef\xbb\xbf" "한e\u0301\t글\r\n한글";
    writeFile(decomposed, original);
    for (const auto* query : {"글", "글"}) {
        assert(searchWorkFiles(dir, query, hits, err) && hits.size() == 2);
        assert(hits[0].path == decomposed.u8string() && hits[0].column == 4);
        assert(hits[0].preview == "한e\u0301 글" && hits[1].column == 2);
    }
    assert(readWorkText(decomposed.u8string(), text, err) && text == original);
    assert(!searchWorkFiles(dir, "", hits, err) && !err.empty());
    assert(!searchWorkFiles(dir, "two\nlines", hits, err) && !err.empty());
    assert(!searchWorkFiles((root / "missing").u8string(), "test", hits, err) && !err.empty());
}

void testLimits(const fs::path& root) {
    const auto path = root / "limit.txt";
    std::string err, text;
    writeFile(path, std::string(workFileLimit, 'x'));
    assert(readWorkText(path.u8string(), text, err) && text.size() == workFileLimit);
    writeFile(path, text + "x");
    assert(!readWorkText(path.u8string(), text, err) && text.size() == workFileLimit && !err.empty());

    std::string longLine;
    for (int i = 0; i < 100; ++i) longLine += "😃";
    writeFile(path, longLine + "find" + longLine);
    std::vector<SearchHit> hits;
    assert(searchWorkFiles(root.u8string(), "find", hits, err) && hits.size() == 1);
    assert(hits.front().column == 101 && hits.front().preview.find("find") != std::string::npos);
    assert(isWorkText(hits.front().preview) && hits.front().preview.size() < 160);
    std::string many;
    for (int i = 0; i < 600; ++i) many += "find\n";
    writeFile(path, many);
    assert(searchWorkFiles(root.u8string(), "find", hits, err) && !err.empty());
    assert(hits.size() == 500 && hits.front().line == 1 && hits.back().line == 500);
}

} // namespace

int main() {
    for (const auto* bytes : {"\x01", "\x7f", "\xc0\x80", "\xc2\x9f", "\xe0\x80\x80", "\xed\xa0\x80",
                              "\xf0\x8f\xbf\xbf", "\xf4\x90\x80\x80", "\xef\xbc", "\x80", "\xf8"}) {
        assert(!isWorkText(bytes));
    }
    assert(isWorkText("\xC2\xA0\xE0\xA0\x80\xED\x9F\xBF\xF0\x90\x80\x80\xF4\x8F\xBF\xBF"));
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = fs::temp_directory_path() / ("extkbldr-files-" + std::to_string(stamp));
    assert(fs::create_directory(root));
    testFiles(root);
    testLimits(root);
    fs::remove_all(root);
    std::puts("workfiles_test: ok");
}
