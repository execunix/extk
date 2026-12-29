/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exglfont.h>
#include <exiconv.h>
#include "watch_alloc.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <memory>

namespace {
struct Masks {
    const uint8* pack;
    size_t bytes;
    size_t count = 0;

    static void draw(void* user, int, int, int w, int h, const uint8* data) {
        auto& m = *static_cast<Masks*>(user);
        assert(data >= m.pack && data + w * h <= m.pack + m.bytes);
        ++m.count;
    }
};

void conversions() {
    constexpr char input[] = u8"status: \ud55c\uae00\0UTF-8 \U0001f600";
    constexpr int bytes = sizeof(input) - 1;
    wchar_t wide[64];
    char output[bytes + 1];
    const int n = mbs2wcs(wide, 64, input, bytes, CP_UTF8);
    assert(n > 0 && wide[n] == 0);
    assert(wcs2mbs(output, bytes + 1, wide, n, CP_UTF8) == bytes);
    assert(std::memcmp(input, output, sizeof(input)) == 0);
    assert(!wcs2mbs(output, bytes, wide, n, CP_UTF8) && output[0] == 0);
    assert(!mbs2wcs(wide, n, input, bytes, CP_UTF8) && wide[0] == 0);
    assert(!mbs2wcs(wide, 64, input, bytes - 1, CP_UTF8) && wide[0] == 0);
    wide[0] = wchar_t(0xd800);
    assert(!wcs2mbs(output, bytes + 1, wide, 1, CP_UTF8) && output[0] == 0);
#ifdef __linux__
    assert(mbs2wcs(wide, 64, input, -1, CP_ACP) == 10);
    assert(wcs2mbs(output, bytes + 1, wide, -1, CP_ACP) == 14);
    assert(!std::strcmp(input, output));
#endif
}
} // namespace

int main(int argc, char** argv) {
    assert(argc == 2);
    FILE* const stream = std::fopen(argv[1], "rb");
    assert(stream && !std::fseek(stream, 0, SEEK_END));
    const long size = std::ftell(stream);
    assert(size > 0 && size_t(size) <= ExglFontData::maxBytes);
    const size_t bytes = size_t(size);
    std::unique_ptr<uint8[]> data(new uint8[bytes]);
    std::rewind(stream);
    assert(std::fread(data.get(), 1, bytes, stream) == bytes);
    assert(!std::fclose(stream));

    constexpr char label[] = u8"0123\ud55c\uae00";
    Masks masks{data.get(), bytes};
    Exgl::Face face{};
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    assert(!exglLoadFonts(nullptr, bytes));
    assert(!exglLoadFonts(data.get(), bytes - 1));
    assert(!exglLoadFonts(data.get(), ExglFontData::maxBytes + 1));
    assert(!exglFontBytes() && !exglHasGlyphs(label));
    assert(exglLoadFonts(data.get(), bytes) && exglFontBytes() == bytes);
    assert(!exglLoadFonts(data.get(), bytes));
    assert(exglHasGlyphs(label) && !exglHasGlyphs(u8"\u2603"));
    assert(!exglHasGlyphs("\xf0\x9f") && !exglHasGlyphs(nullptr));
    assert(face.load("", "NanumGothic.ttf"));
    for (int i = 0; i < 1000; ++i) {
        exgl_text_extents_t extents{};
        exglTextExtents(face.crf, 12, label, &extents);
        assert(extents.width > 0 && extents.x_advance > 0);
        exglDrawText(face.crf, 12, label, 0, 0, &masks, &Masks::draw);
        conversions();
    }
    assert(masks.count == 6000);
    face.destroy();
    exglFreeFonts();
    assert(!exglFontBytes() && !exglHasGlyphs(label));
    assert(exglLoadFonts(data.get(), bytes));
    exglFreeFonts();
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
    assert(exglLoadFonts(argv[1]) && exglHasGlyphs(label));
    exglFreeFonts();
    std::puts("EXGL borrowed font pack, glyph masks and fixed UTF-8 buffers passed");
}
