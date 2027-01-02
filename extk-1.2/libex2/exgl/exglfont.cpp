/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exglfont.h"
#include "exglctx.h"
#include "exglpack.h"
#include "exiconv.h"
#include "explat.h"
#include <cmath>
#include <memory>

namespace {
ExglFontFace normal{false}, bold{true};
std::unique_ptr<uint8[]> ownedPack;
const uint8* pack = nullptr;
// Index sorted non-ASCII records once, before any drawing threads start.
// 64 BMP ranges plus a final boundary for supplementary code points.
constexpr unsigned pageBits = 10;
constexpr size_t pages = 0x10000U >> pageBits;
uint32 firstRecord[pages + 1]{};
size_t packBytes = 0;
size_t codeCount = 0;

uint32 read32(const uint8* p) noexcept {
    return uint32(p[0]) | (uint32(p[1]) << 8) | (uint32(p[2]) << 16) | (uint32(p[3]) << 24);
}

// Reject partial, reordered or out-of-range tables before exposing any masks.
bool validate(const uint8* p, size_t length) noexcept {
    if (length < ExglFontHeaderBytes || (memcmp(p, "XGF1", 4) && memcmp(p, "XGT1", 4))) return false;
    const size_t n = read32(p + 4);
    if (n < ExglFontAsciiCount || n > (length - ExglFontHeaderBytes) / ExglFontRecordBytes) return false;
    size_t offset = ExglFontHeaderBytes + ExglFontRecordBytes * n;
    p += ExglFontHeaderBytes;
    for (size_t i = 0; i < n; ++i) {
        const uint32 cp = read32(p + i * ExglFontRecordBytes);
        if (i < ExglFontAsciiCount) {
            if (cp != i + 32) return false;
        } else if (cp < 128 || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff) ||
                   cp <= read32(p + (i - 1) * ExglFontRecordBytes)) return false;
    }
    for (size_t s = 0; s < ExglFontStrikeCount; ++s) {
        for (size_t i = 0; i < n; ++i) {
            const uint8* g = p + i * ExglFontRecordBytes + 6 + s * ExglFontGlyphBytes;
            if (read32(g) != offset) return false;
            offset += g[4] * g[5];
            if (offset > length) return false;
        }
    }
    return offset == length;
}

const uint8* lookup(uint32 cp) noexcept {
    const uint8* table = pack + ExglFontHeaderBytes;
    if (cp >= 32 && cp < 127) return table + (cp - 32) * ExglFontRecordBytes;
    const size_t page = cp >> pageBits;
    size_t lo = firstRecord[page < pages ? page : pages];
    size_t hi = page < pages ? firstRecord[page + 1] : codeCount;
    while (lo < hi) {
        const size_t mid = (lo + hi) / 2;
        const auto record = table + mid * ExglFontRecordBytes;
        const uint32 value = read32(record);
        if (value == cp) return record;
        if (value < cp) lo = mid + 1;
        else hi = mid;
    }
    return table + ('?' - 32) * ExglFontRecordBytes;
}

// Select the same strike for measuring and drawing.
size_t selectStrike(const ExglFontFace* gff, double size) noexcept {
    if (pack[2] == 'T') return gff->bold ? 2 : (size < 14.5 ? 0 : 1);
    return gff->bold ? (size < 17. ? 1 : 2) : 0;
}

template<class Emit>
double walk(ExglFontFace* gff, double size, const char* text, bool render, Emit emit) noexcept {
    if (!gff || !text) return 0;
    if (gff->glyph) {
        double pen = 0.;
        while (*text) {
            ExglGlyph g{};
            if (!gff->glyph(gff, size, exglFontNextCodepoint(text), render, g)) continue;
            if (g.width && g.height) emit(pen + g.left, g.top, g.width, g.height, g.mask);
            pen += g.advance;
        }
        return pen;
    }
    if (!pack) return 0;
    const size_t at = 6 + selectStrike(gff, size) * ExglFontGlyphBytes;
    double pen = 0;
    while (*text) {
        const uint8* g = lookup(exglFontNextCodepoint(text)) + at;
        if (g[4] && g[5]) emit(pen + (g[6] - 128), 128 - g[7], g[4], g[5], pack + read32(g));
        pen += g[8];
    }
    return pen;
}
} // namespace

bool exglLoadFonts(const char* file) noexcept {
    if (!file || pack) return false;
    FILE* stream;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    try {
        stream = exglPackOpenRead(file);
    } catch (...) {
        return false;
    }
#else
    stream = exglPackOpenRead(file);
#endif
    if (!stream) return false;
    const long length = fseek(stream, 0, SEEK_END) ? -1 : ftell(stream);
    if (length <= 0 || size_t(length) > ExglFontMaxBytes || fseek(stream, 0, SEEK_SET)) {
        fclose(stream);
        return false;
    }
    const size_t bytes = static_cast<size_t>(length);
    std::unique_ptr<uint8[]> data(new (std::nothrow) uint8[bytes]);
    const bool ok = data && fread(data.get(), 1, bytes, stream) == bytes;
    if (fclose(stream) || !ok || !exglLoadFonts(data.get(), bytes)) return false;
    ownedPack = std::move(data);
    return true;
}

bool exglLoadFonts(const uint8* data, size_t bytes) noexcept {
    if (pack || !data || bytes > ExglFontMaxBytes || !validate(data, bytes)) return false;
    const uint32 count = read32(data + 4);
    const uint8* const table = data + ExglFontHeaderBytes;
    uint32 at = ExglFontAsciiCount;
    for (size_t page = 0; page <= pages; ++page) {
        while (at < count && read32(table + at * ExglFontRecordBytes) < (page << pageBits)) ++at;
        firstRecord[page] = at;
    }
    codeCount = count;
    packBytes = bytes;
    pack = data;
    return true;
}

bool exglHasGlyphs(const char* text) noexcept {
    if (!pack || !text || !exValidUtf8(text)) return false;
    while (*text) {
        const uint32 cp = exglFontNextCodepoint(text);
        if (read32(lookup(cp)) != cp) return false;
    }
    return true;
}

void exglFreeFonts() noexcept {
    pack = nullptr;
    ownedPack.reset();
    packBytes = codeCount = 0;
}

size_t exglFontBytes() noexcept { return packBytes; }

ExglFontFace* exglFontFace(bool heavy) noexcept {
    return pack ? (heavy ? &bold : &normal) : nullptr;
}

bool ExglCtx::Face::load(const char*, const char* name) {
    destroy();
    if (!pack || !name) return false;
    const auto file = ExPath::baseName(name);
    if (file == ExglFontStrikes[0].name) crf = &normal;
    else if (file == ExglFontStrikes[1].name) crf = &bold;
    return crf != nullptr;
}

void exglFontExtents(ExglFontFace* gff, double size, ExglFontExtents* out) noexcept {
    if (!out) return;
    *out = {};
    if (gff && gff->metrics) return gff->metrics(gff, size, out);
    if (!gff || !pack) return;
    const uint8* metrics = pack + 8 + selectStrike(gff, size) * 4;
    out->ascent = metrics[0];
    out->descent = metrics[1];
    out->height = metrics[2];
    out->max_x_advance = metrics[3];
}

void exglTextExtents(ExglFontFace* gff, double size, const char* text, ExglTextExtents* out) noexcept {
    if (!out) return;
    *out = {};
    double left = 0, top = 0, right = 0, bottom = 0;
    bool first = true;
    out->x_advance = walk(gff, size, text, false, [&](double x, double y, int w, int h, const uint8*) {
        left = first ? x : std::min(left, x);
        top = first ? y : std::min(top, y);
        right = first ? x + w : std::max(right, x + w);
        bottom = first ? y + h : std::max(bottom, y + h);
        first = false;
    });
    out->x_bearing = left;
    out->y_bearing = top;
    out->width = right - left;
    out->height = bottom - top;
}

void exglDrawText(ExglFontFace* gff, double size, const char* text, double x, double y, void* user,
                  void (*blit)(void*, int, int, int, int, const uint8*)) noexcept {
    if (!blit) return;
    x = std::floor(x + 0.5);
    y = std::floor(y + 0.5);
    walk(gff, size, text, true, [&](double left, int top, int w, int h, const uint8* g) {
        const double px = x + left, py = y + top;
        if (px >= INT_MIN && px <= INT_MAX - w && py >= INT_MIN && py <= INT_MAX - h)
            blit(user, int(px), int(py), w, h, g);
    });
}

double exglAdvance16(ExglFontFace* gff, unsigned char ascii) noexcept {
    if (!pack || gff != &bold) return 0;
    const uint8* p = lookup(ascii);
    return (p[4] | (p[5] << 8)) / 16.;
}
