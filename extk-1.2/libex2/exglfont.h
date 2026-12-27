/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exglfont_h__
#define __exglfont_h__

#include "excairo.h"

// One immutable pack shared by all canvases. Load before starting any drawing
// threads and release after they have stopped and the faces have been detached.
bool exglLoadFonts(const char* file) noexcept;
void exglFreeFonts() noexcept;
size_t exglFontBytes() noexcept;

void exglFontExtents(cr_font_face_t*, double, cr_font_extents_t*) noexcept;
void exglTextExtents(cr_font_face_t*, double, const char*, cr_text_extents_t*) noexcept;
void exglDrawText(cr_font_face_t*, double, const char*, double x, double y, void* user,
                  void (*blit)(void*, int, int, int, int, const uint8*)) noexcept;
double exglAdvance16(cr_font_face_t*, unsigned char ascii) noexcept;

// Shared wire format for the host baker and target reader. All multi-byte
// integers are little endian. No serialized C++ objects or native pointers.
namespace ExGLFontData {
struct Strike { const char* name; int pixels; };
constexpr Strike strikes[] = {
    {"NanumGothic.ttf", 12}, {"NanumGothicBold.ttf", 16}, {"NanumGothicBold.ttf", 18}
};
// XGT1 uses the same wire layout but different strikes for toolkit labels.
constexpr Strike widgetStrikes[] = {
    {"NanumGothic.ttf", 14}, {"NanumGothic.ttf", 15}, {"NanumGothicBold.ttf", 16}
};
static_assert(sizeof(widgetStrikes) == sizeof(strikes));
constexpr size_t strikeCount = sizeof(strikes) / sizeof(strikes[0]);
constexpr size_t asciiCount = 127 - 32;
constexpr size_t maxBytes = 4 * 1024 * 1024;
// "XGF1" or "XGT1", u32 count, (ascent, descent, height, maxAdvance) per strike
constexpr size_t headerBytes = 8 + 4 * strikeCount;
// u32 mask offset, width, height, left + 128, top + 128, advance
constexpr size_t glyphBytes = 9;
// u32 codepoint, u16 advance in 1/16 px, glyph per strike
constexpr size_t recordBytes = 6 + glyphBytes * strikeCount;

inline uint32 nextCodepoint(const char*& p) noexcept {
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
}

#endif//__exglfont_h__
