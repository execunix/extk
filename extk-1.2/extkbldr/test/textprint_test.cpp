/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "textprint.h"
#include <excore.h>
#include <exglfont.h>
#include <exproject_p.h>
#include <extextlayout.h>
#include <zlib.h>

#undef NDEBUG
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace {

namespace fs = std::filesystem;

std::string readFile(const fs::path& file) {
    std::ifstream input(file, std::ios::binary);
    assert(input);
    return {std::istreambuf_iterator<char>(input), {}};
}

// Read the cross-reference table and inflate each page independently.
std::vector<std::string> readPages(const fs::path& file) {
    const auto pdf = readFile(file);
    assert(pdf.find("%PDF-1.4\n") == 0 && pdf.rfind("%%EOF\n") == pdf.size() - 6);
    const size_t xref = std::stoull(pdf.substr(pdf.rfind("startxref\n") + 10));
    assert(pdf.compare(xref, 7, "xref\n0 ") == 0);
    const size_t objects = std::stoull(pdf.substr(xref + 7));
    assert(objects >= 6 && objects % 2 == 0);
    const size_t entries = pdf.find('\n', xref + 7) + 1;
    std::vector<std::string> pages;
    for (size_t i = 1; i < objects; ++i) {
        const size_t offset = std::stoull(pdf.substr(entries + 20 * i, 10));
        const auto header = std::to_string(i) + " 0 obj\n";
        assert(pdf.compare(offset, header.size(), header) == 0);
        if (i < 5 || i % 2 == 0) continue;
        const size_t bytes = std::stoull(pdf.substr(pdf.find("/Length ", offset) + 8));
        const size_t image = pdf.find("stream\n", offset) + 7;
        assert(image + bytes < xref);
        auto& gray = pages.emplace_back(1190 * 1684, '\0');
        uLongf size = static_cast<uLongf>(gray.size());
        assert(uncompress(reinterpret_cast<Bytef*>(gray.data()), &size,
                          reinterpret_cast<const Bytef*>(pdf.data() + image), bytes) == Z_OK);
        assert(size == gray.size());
    }
    assert(pdf.find("/Count " + std::to_string(pages.size()) + " /Kids [") != pdf.npos);
    return pages;
}

bool hasInk(const std::string& page) {
    return page.find_first_not_of(char(255)) != page.npos;
}

} // namespace

int main(int argc, char** argv) {
    const auto base = argc > 1 ? fs::u8path(argv[1]) : fs::temp_directory_path();
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = base / ("print-" + std::to_string(stamp));
    assert(fs::create_directories(root));
    const auto file = root / fs::u8path(u8"\uC778\uC1C4.pdf");
    const auto path = file.u8string();
    auto fonts = ExRes::makeIsolated();
    std::string err;
    assert(fonts->loadFont("test", "../appdemo/res/font/NanumGothicCoding.ttf", err));
    auto* const gff = fonts->font("test");
    assert(printTextPdf("", gff, path, false, err) && err.empty());
    const auto blank = readPages(file);
    assert(blank.size() == 1 && !hasInk(blank.front()));
    const auto original = readFile(file);
    // Another process can create the requested file while a long PDF is printing.
    const auto race = root / "other.pdf";
    assert(!exWriteStagedFile(race.u8string(), true, [&](std::ostream& out) {
        std::ofstream(race, std::ios::binary) << "other writer";
        out << "staged";
        return true;
    }, err));
    assert(!err.empty() && readFile(race) == "other writer" && fs::remove(race));
    assert(!exWriteStagedFile(path, true, [&](std::ostream& out) {
        out << "partial";
        out.setstate(std::ios::badbit);
        return true;
    }, err));
    assert(!err.empty() && readFile(file) == original);
#ifndef WIN32
    fs::create_symlink(file.filename(), race);
    assert(!printTextPdf("abc", gff, race.u8string(), true, err));
    assert(fs::is_symlink(race) && readFile(file) == original && fs::remove(race));
#endif
    assert(!printTextPdf("abc", gff, path, false, err) && !err.empty());
    assert(!printTextPdf("abc", nullptr, path, true, err) && !err.empty());
    assert(!printTextPdf("\xff", gff, path, true, err) && !err.empty());
    assert(!printTextPdf("abc", gff, root.u8string(), true, err) && !err.empty());
    assert(!printTextPdf("abc", gff, (root / "missing/out.pdf").u8string(), false, err));
    // Fail while laying out a later paragraph after staging has begun.
    std::string joined = "first\n";
    for (int i = 0; i < 3000; ++i) joined += u8"A\u00a0";
    assert(!printTextPdf(joined, gff, path, true, err) && !err.empty());
    assert(readFile(file) == original);
    assert(std::distance(fs::directory_iterator(root), fs::directory_iterator()) == 1);

    assert(printTextPdf(u8"A\t\uD55C\r\nB", gff, path, true, err) && err.empty());
    const auto composed = readPages(file);
    assert(composed.size() == 1 && hasInk(composed.front()));
    assert(printTextPdf(u8"A   \u1112\u1161\u11ab\nB", gff, path, true, err));
    assert(readPages(file) == composed);
    assert(printTextPdf("A   X\nB", gff, path, true, err));
    assert(readPages(file) != composed);

    ExglFontExtents fe{};
    exglFontExtents(gff, 22., &fe);
    const auto rows = size_t(1540 / fe.height);
    std::string lines;
    for (size_t i = 0; i < rows; ++i) lines += "x\r\n";
    assert(printTextPdf(lines + "x", gff, path, true, err));
    const auto explicitBreak = readPages(file);
    assert(explicitBreak.size() == 2 && hasInk(explicitBreak.front()) && hasInk(explicitBreak.back()));
    // Fill two pages across layout batches, then print a single 'x'.
    ExglCtx gc;
    gc.font = gff;
    gc.fontSize = 22.;
    ExTextLayout digit;
    assert(digit.shape(&gc, "x") && digit.width() > 0.);
    const auto cells = size_t(1046 / digit.width());
    assert(printTextPdf(std::string(2 * cells * rows + 1, 'x'), gff, path, true, err));
    const auto wrapped = readPages(file);
    assert(wrapped.size() == 3 && wrapped.front() != explicitBreak.front());
    assert(wrapped[0] == wrapped[1]);
    assert(wrapped.back() == explicitBreak.back());
    fs::remove_all(root);
    std::puts("textprint_test: ok");
}
