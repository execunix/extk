/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglfont_h__
#define __exglfont_h__

#include "exgltypes.h"

// A face can supply transient 8-bit coverage masks instead of packed strikes.
// Consume the mask before requesting another glyph from the same face.
struct ExglGlyph {
    int left, top, width, height;
    double advance;
    const uint8* mask;
};
struct ExglFontFace {
    bool bold = false;
    void (*metrics)(ExglFontFace*, double, ExglFontExtents*) noexcept = nullptr;
    bool (*glyph)(ExglFontFace*, double, uint32, bool, ExglGlyph&) noexcept = nullptr;
};

// One immutable pack shared by all canvases. Load before starting any drawing
// threads and release after they have stopped and the faces have been detached.
bool exglLoadFonts(const char* file) noexcept;
// A borrowed pack must remain readable and unchanged until exglFreeFonts().
bool exglLoadFonts(const uint8* data, size_t bytes) noexcept;
// Validate all required UTF-8 labels before the first draw. Missing glyphs
// still use the usual '?' fallback at draw time.
bool exglHasGlyphs(const char* text) noexcept;
void exglFreeFonts() noexcept;
size_t exglFontBytes() noexcept;

ExglFontFace* exglFontFace(bool bold = false) noexcept;
void exglFontExtents(ExglFontFace*, double, ExglFontExtents*) noexcept;
void exglTextExtents(ExglFontFace*, double, const char*, ExglTextExtents*) noexcept;
void exglDrawText(ExglFontFace*, double, const char*, double x, double y, void* user,
                  void (*blit)(void*, int, int, int, int, const uint8*)) noexcept;
double exglAdvance16(ExglFontFace*, unsigned char ascii) noexcept;

// Shared wire format for the host baker and target reader. All multi-byte
// integers are little endian. No serialized C++ objects or native pointers.
struct ExglFontStrike { const char* name; int pixels; };
constexpr ExglFontStrike ExglFontStrikes[] = {
    {"NanumGothic.ttf", 12}, {"NanumGothicBold.ttf", 16}, {"NanumGothicBold.ttf", 18}
};
// XGT1 uses the same wire layout but different strikes for toolkit labels.
constexpr ExglFontStrike ExglFontWidgetStrikes[] = {
    {"NanumGothic.ttf", 14}, {"NanumGothic.ttf", 15}, {"NanumGothicBold.ttf", 16}
};
static_assert(sizeof(ExglFontWidgetStrikes) == sizeof(ExglFontStrikes));
constexpr size_t ExglFontStrikeCount = sizeof(ExglFontStrikes) / sizeof(ExglFontStrikes[0]);
constexpr size_t ExglFontAsciiCount = 127 - 32;
constexpr size_t ExglFontMaxBytes = 4 * 1024 * 1024;
// "XGF1" or "XGT1", u32 count, (ascent, descent, height, maxAdvance) per strike
constexpr size_t ExglFontHeaderBytes = 8 + 4 * ExglFontStrikeCount;
// u32 mask offset, width, height, left + 128, top + 128, advance
constexpr size_t ExglFontGlyphBytes = 9;
// u32 codepoint, u16 advance in 1/16 px, glyph per strike
constexpr size_t ExglFontRecordBytes = 6 + ExglFontGlyphBytes * ExglFontStrikeCount;

inline uint32 exglFontNextCodepoint(const char*& p) noexcept {
    const uint8 lead = static_cast<uint8>(*p++);
    if (lead < 0x80) return lead;
    if (lead < 0xc2 || lead > 0xf4) return 0xfffd;
    const unsigned n = lead < 0xe0 ? 1 : (lead < 0xf0 ? 2 : 3);
    uint32 cp = lead & (0x3fu >> n);
    for (unsigned i = 0; i < n; ++i) {
        const uint8 b = static_cast<uint8>(*p);
        if ((b & 0xc0) != 0x80) return 0xfffd;
        ++p;
        cp = cp * 64 + (b & 0x3f);
    }
    if ((n == 2 && cp < 0x800) || (n == 3 && cp < 0x10000) ||
        (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff) return 0xfffd;
    return cp;
}

#endif//__exglfont_h__
