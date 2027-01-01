/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// Host tool. Only the resulting A8 pack is needed on the target.
#include "../../libex2/exgl/exglfont.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace {

void put32(uint8* dst, uint32 v) {
    for (int i = 0; i < 4; ++i) dst[i] = static_cast<uint8>(v >> (8 * i));
}

bool bake(FT_Face face, size_t strike, int pixels, const std::set<uint32>& codes,
                 std::vector<uint8>& bytes) {
    if (FT_Select_Charmap(face, FT_ENCODING_UNICODE)) return false;
    // WndMain::onDrawToy uses a 16 px font with a 16x CTM to compute positions.
    if (pixels == 16) {
        if (FT_Set_Pixel_Sizes(face, 0, 256)) return false;
        size_t pos = ExglFontHeaderBytes + 4;
        for (const uint32 cp : codes) {
            if (FT_Load_Char(face, cp, FT_LOAD_NO_BITMAP)) return false;
            const long adv = face->glyph->advance.x / 64;
            if (adv < 0 || adv > 65535) return false;
            bytes[pos] = static_cast<uint8>(adv);
            bytes[pos + 1] = static_cast<uint8>(adv >> 8);
            pos += ExglFontRecordBytes;
        }
    }

    if (FT_Set_Pixel_Sizes(face, 0, pixels)) return false;
    const auto& m = face->size->metrics;
    size_t pos = 8 + strike * 4;
    for (auto value : {m.ascender, -m.descender, m.height, m.max_advance}) {
        if (value < 0 || value > 255 * 64) return false;
        bytes[pos++] = static_cast<uint8>((value + 32) / 64);
    }

    pos = ExglFontHeaderBytes + 6 + strike * ExglFontGlyphBytes;
    for (const uint32 cp : codes) {
        if (!FT_Get_Char_Index(face, cp) || FT_Load_Char(face, cp, FT_LOAD_RENDER | FT_LOAD_NO_BITMAP)) {
            fprintf(stderr, "Cannot bake U+%04X\n", cp);
            return false;
        }
        const auto g = face->glyph;
        const auto& b = g->bitmap;
        const long adv = (g->advance.x + 32) / 64;
        if (b.width > 255 || b.rows > 255 || g->bitmap_left < -128 || g->bitmap_left > 127 ||
            g->bitmap_top < -128 || g->bitmap_top > 127 || adv < 0 || adv > 255 ||
            bytes.size() + b.width * b.rows > ExglFontMaxBytes) return false;
        put32(&bytes[pos], bytes.size());
        bytes[pos + 4] = static_cast<uint8>(b.width);
        bytes[pos + 5] = static_cast<uint8>(b.rows);
        bytes[pos + 6] = static_cast<uint8>(g->bitmap_left + 128);
        bytes[pos + 7] = static_cast<uint8>(g->bitmap_top + 128);
        bytes[pos + 8] = static_cast<uint8>(adv);
        pos += ExglFontRecordBytes;
        if (!b.width || !b.rows) continue;
        if (!b.buffer || b.pixel_mode != FT_PIXEL_MODE_GRAY || b.num_grays != 256) return false;
        for (int y = 0; y < static_cast<int>(b.rows); ++y) {
            const auto row = b.buffer + y * b.pitch;
            bytes.insert(bytes.end(), row, row + b.width);
        }
    }
    return true;
}

} // namespace

int main(int argc, char** argv) {
#ifdef EX_BAKE_IMAGES
    extern int exglBakeImages(int, char**);
    if (argc > 1 && std::string(argv[1]) == "--images")
        return exglBakeImages(argc, argv);
#endif
    const bool widgets = argc > 1 && std::string(argv[1]) == "--widgets";
    const ExglFontStrike* const sizes = widgets ? ExglFontWidgetStrikes : ExglFontStrikes;
    if (argc < (widgets ? 4 : 3)) {
        fprintf(stderr, "Usage: %s [--widgets] appdemo/res output.bin [extra-utf8-text ...]\n", argv[0]);
        return 1;
    }
    if (widgets) {
        --argc;
        ++argv;
    }
    std::set<uint32> codes;
    for (uint32 cp = 32; cp < 127; ++cp) codes.insert(cp);
    constexpr std::u32string_view labels = U"\uc138\uacc4\ub85c\ud55c\uae00\ucf5c\ubc31";
    codes.insert(labels.begin(), labels.end());
    for (int i = 3; i < argc; ++i) {
        const char* text = argv[i];
        while (*text) {
            const uint32 cp = exglFontNextCodepoint(text);
            if (cp == 0xfffd) return 1;
            if (cp >= 128) codes.insert(cp);
        }
    }
    if (codes.size() > (ExglFontMaxBytes - ExglFontHeaderBytes) / ExglFontRecordBytes) return 1;
    std::vector<uint8> bytes(ExglFontHeaderBytes + ExglFontRecordBytes * codes.size());
    memcpy(bytes.data(), widgets ? "XGT1" : "XGF1", 4);
    put32(&bytes[4], codes.size());
    size_t pos = ExglFontHeaderBytes;
    for (const uint32 cp : codes) {
        put32(&bytes[pos], cp);
        pos += ExglFontRecordBytes;
    }

    FT_Library lib{};
    if (FT_Init_FreeType(&lib)) return 1;
    for (size_t i = 0; i < ExglFontStrikeCount; ++i) {
        FT_Face face{};
        const std::string file = std::string(argv[1]) + "/font/" + sizes[i].name;
        const bool ok = !FT_New_Face(lib, file.c_str(), 0, &face) && bake(face, i, sizes[i].pixels, codes, bytes);
        if (face) FT_Done_Face(face);
        if (!ok) {
            fprintf(stderr, "Cannot bake %s at %d px\n", file.c_str(), sizes[i].pixels);
            FT_Done_FreeType(lib);
            return 1;
        }
    }
    FT_Done_FreeType(lib);
    FILE* file = fopen(argv[2], "wb");
    if (!file) return 1;
    const bool ok = fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
    if (fclose(file) || !ok) {
        remove(argv[2]);
        return 1;
    }
    printf("EXGL A8: %zu codepoints x %zu strikes, %zu bytes\n", codes.size(), ExglFontStrikeCount, bytes.size());
}
