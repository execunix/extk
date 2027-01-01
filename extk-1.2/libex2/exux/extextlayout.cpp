/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "extextlayout_p.h"
#include "excore.h"
#include "exhanshape.h"
#include <exglfont.h>
#include <exglpack.h>
#include <exglpixel.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <exiconv.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>
#include <numeric>
#include <utility>

#if defined(_MSC_VER) && !EXTK_USE_EXTERNAL_ICU
#include <icu.h>
#else
#ifdef _MSC_VER
// Use the external ICU headers that match the import libraries.
#include <unicode/unorm2.h>
#include <unicode/ustring.h>
#else
#include <unicode/bytestream.h>
#include <unicode/normalizer2.h>
#endif
#include <unicode/ubrk.h>
#include <unicode/uchar.h>
#include <unicode/uscript.h>
#include <unicode/utext.h>
#include <unicode/utf8.h>
#endif

namespace {

// Only an idle iterator belongs to the thread. Nested calls use their own.
using BreakOwner = std::unique_ptr<UBreakIterator, decltype(&ubrk_close)>;
thread_local BreakOwner spareGraphemeBreaks{nullptr, ubrk_close};

struct ReleaseBreaks {
    void operator()(UBreakIterator* it) const noexcept {
        // Drop the shallow UText clone before the caller's UTF-8 buffer expires.
        static constexpr UChar empty[] = {0};
        UErrorCode status = U_ZERO_ERROR;
        ubrk_setText(it, empty, 0, &status);
        if (U_FAILURE(status) || spareGraphemeBreaks) ubrk_close(it);
        else spareGraphemeBreaks.reset(it);
    }
};
using Breaks = std::unique_ptr<UBreakIterator, ReleaseBreaks>;

Breaks openBreaks(std::string_view text) noexcept {
    UErrorCode status = U_ZERO_ERROR;
    Breaks it(spareGraphemeBreaks.release());
    if (!it) it.reset(ubrk_open(UBRK_CHARACTER, "root", nullptr, 0, &status));
    if (!it) return {};
    UText input = UTEXT_INITIALIZER;
    utext_openUTF8(&input, text.data(), static_cast<int32_t>(text.size()), &status);
    if (U_SUCCESS(status)) ubrk_setUText(it.get(), &input, &status);
    utext_close(&input);
    if (U_FAILURE(status)) ubrk_close(it.release());
    return it;
}

bool ascii(char ch) noexcept {
    return static_cast<unsigned char>(ch) < 0x80U;
}

} // namespace

std::vector<size_t> exGraphemeBoundaries(std::string_view text) {
    if (text.empty()) return {0};
    if (text.size() > INT32_MAX) return {};
    if (std::all_of(text.begin(), text.end(), ascii) && text.find("\r\n") == std::string_view::npos) {
        std::vector<size_t> offsets(text.size() + 1);
        std::iota(offsets.begin(), offsets.end(), size_t{0});
        return offsets;
    }
    if (!exValidUtf8(text)) return {};
    const auto it = openBreaks(text);
    if (!it) return {};
    std::vector<size_t> result;
    for (int32_t pos = ubrk_first(it.get()); pos != UBRK_DONE; pos = ubrk_next(it.get())) {
        result.push_back(static_cast<size_t>(pos));
    }
    return result;
}

size_t exPrevGrapheme(std::string_view text, size_t pos) noexcept {
    pos = std::min(pos, text.size());
    if (pos == 0 || text.size() > INT32_MAX) return pos;
    if (ascii(text[pos - 1]) && (pos == 1 || ascii(text[pos - 2]))) {
        return pos >= 2 && text[pos - 1] == '\n' && text[pos - 2] == '\r' ? pos - 2 : pos - 1;
    }
    const auto it = openBreaks(text);
    if (!it) return pos;
    while (pos < text.size() && U8_IS_TRAIL(text[pos])) ++pos;
    const int32_t prev = ubrk_preceding(it.get(), static_cast<int32_t>(pos));
    return prev == UBRK_DONE ? 0 : static_cast<size_t>(prev);
}

size_t exNextGrapheme(std::string_view text, size_t pos) noexcept {
    if (pos >= text.size()) return text.size();
    if (text.size() > INT32_MAX) return pos;
    if (ascii(text[pos]) && (pos + 1 == text.size() || ascii(text[pos + 1]))) {
        return pos + 1 < text.size() && text[pos] == '\r' && text[pos + 1] == '\n' ? pos + 2 : pos + 1;
    }
    const auto it = openBreaks(text);
    if (!it) return pos;
    const int32_t next = ubrk_following(it.get(), static_cast<int32_t>(pos));
    return next == UBRK_DONE ? text.size() : static_cast<size_t>(next);
}

int32 exGraphemeCells(std::string_view cluster) noexcept {
    if (cluster.size() > INT32_MAX || (cluster.size() == 1 && ascii(cluster.front()))) return 1;
    const int32_t len = static_cast<int32_t>(cluster.size());
    for (int32_t pos = 0; pos < len;) {
        UChar32 cp;
        U8_NEXT(cluster.data(), pos, len, cp);
        if (cp < 0) return 1;
        const int32_t width = u_getIntPropertyValue(cp, UCHAR_EAST_ASIAN_WIDTH);
        if (width == U_EA_WIDE || width == U_EA_FULLWIDTH || cp == 0xFE0F ||
            u_hasBinaryProperty(cp, UCHAR_EMOJI_PRESENTATION) ||
            u_getIntPropertyValue(cp, UCHAR_SCRIPT) == USCRIPT_HANGUL) return 2;
    }
    return 1;
}

bool exNormalizeNfc(std::string_view text, std::string& out) {
    if (text.size() > INT32_MAX || !exValidUtf8(text)) return false;
    UErrorCode status = U_ZERO_ERROR;
#ifdef _MSC_VER
    // Both MSVC configurations use ICU's C API. Keep the caller's UTF-8 bytes
    // intact until normalization and both conversions have succeeded.
    if (text.empty()) {
        out.clear();
        return true;
    }
    const auto* nfc = unorm2_getNFCInstance(&status);
    if (U_FAILURE(status)) return false;
    const auto size = static_cast<int32_t>(text.size());
    std::basic_string<UChar> input(size, 0);
    int32_t length = 0;
    u_strFromUTF8(input.data(), size, &length, text.data(), size, &status);
    if (U_FAILURE(status)) return false;
    if (unorm2_spanQuickCheckYes(nfc, input.data(), length, &status) == length && U_SUCCESS(status)) {
        out.assign(text);
        return true;
    }
    const int32_t units = unorm2_normalize(nfc, input.data(), length, nullptr, 0, &status);
    if (status != U_BUFFER_OVERFLOW_ERROR || units <= 0) return false;
    status = U_ZERO_ERROR;
    std::basic_string<UChar> normalized(units, 0);
    unorm2_normalize(nfc, input.data(), length, normalized.data(), units, &status);
    if (U_FAILURE(status)) return false;
    int32_t bytes = 0;
    u_strToUTF8(nullptr, 0, &bytes, normalized.data(), units, &status);
    if (status != U_BUFFER_OVERFLOW_ERROR || bytes <= 0) return false;
    status = U_ZERO_ERROR;
    std::string result(bytes, '\0');
    u_strToUTF8(result.data(), bytes, nullptr, normalized.data(), units, &status);
#else
    const auto* nfc = icu::Normalizer2::getNFCInstance(status);
    if (U_FAILURE(status)) return false;
    std::string result;
    icu::StringByteSink<std::string> sink(&result);
    nfc->normalizeUTF8(0, icu::StringPiece(text.data(), static_cast<int32_t>(text.size())), sink, nullptr, status);
#endif
    if (U_FAILURE(status)) return false;
    out.swap(result);
    return true;
}

namespace {
// Keep scalable font support in the widget library. The core only blends
// glyph masks, so packed-font applications need no FreeType dependency.
struct ScalableFont final : ExglFontFace {
    FT_Library library = nullptr;
    FT_Face face = nullptr;
    std::vector<uint8> bytes;
    std::unique_ptr<ExHanShape> shaper;
    std::weak_ptr<ExglFontFace> fallback;
    std::vector<std::weak_ptr<ExglFontFace>> extra;
    unsigned pixels = 0;
    // Cache coverage only. A change of text color never invalidates a mask.
    struct Mask {
        unsigned pixels = 0;
        uint32 id = 0;
        ExglGlyph glyph{};
        std::unique_ptr<uint8[]> coverage;
        size_t capacity = 0;
    };
    std::unique_ptr<Mask[]> masks;

    ~ScalableFont() {
        if (face) FT_Done_Face(face);
        if (library) FT_Done_FreeType(library);
    }
    bool load(const char* path) {
        const auto closeFile = [](FILE* stream) { fclose(stream); };
        std::unique_ptr<FILE, decltype(closeFile)> input(exglPackOpenRead(path), closeFile);
        if (!input || fseek(input.get(), 0, SEEK_END)) return false;
        const long count = ftell(input.get());
        if (count <= 0 || fseek(input.get(), 0, SEEK_SET)) return false;
        bytes.resize(static_cast<size_t>(count));
        if (fread(bytes.data(), 1, bytes.size(), input.get()) != bytes.size() ||
            FT_Init_FreeType(&library) ||
            FT_New_Memory_Face(library, bytes.data(), count, 0, &face)) return false;
        metrics = measure;
        glyph = lookup;
        shaper = ExHanShape::load(face);
        return true;
    }
    static ScalableFont* from(ExglFontFace* gff) noexcept {
        return gff && gff->glyph == lookup ? static_cast<ScalableFont*>(gff) : nullptr;
    }
    ExHanShape::Font layoutFont() const noexcept {
        return {shaper.get(), face, [](void* data) { return static_cast<FT_Face>(data); }, nullptr};
    }
    FT_Face select(double size) noexcept {
        if (!(size > 0. && size <= 4096.)) return nullptr;
        const unsigned px = std::max(1U, unsigned(size + .5));
        if (px != pixels && FT_Set_Pixel_Sizes(face, 0, px)) return nullptr;
        pixels = px;
        return face;
    }
    static void measure(ExglFontFace* gff, double size, ExglFontExtents* out) noexcept {
        const auto face = static_cast<ScalableFont*>(gff)->select(size);
        if (!face) return;
        const auto& m = face->size->metrics;
        *out = {m.ascender / 64., -m.descender / 64., m.height / 64., m.max_advance / 64., 0.};
    }
    static bool lookup(ExglFontFace* gff, double size, uint32 cp, bool render, ExglGlyph& g) noexcept {
        auto* const scaled = static_cast<ScalableFont*>(gff);
        // Share masks with shaped text. FT_Load_Char treats cp as an index
        // when there is no charmap, and can measure without rendering.
        if (render && scaled->face->charmap)
            return scaled->renderGlyph(size, FT_Get_Char_Index(scaled->face, cp), g);
        const auto face = scaled->select(size);
        if (!face || FT_Load_Char(face, cp, FT_LOAD_NO_BITMAP | (render ? FT_LOAD_RENDER : 0))) return false;
        return readSlot(face->glyph, render, g);
    }
    bool renderGlyph(double size, uint32 index, ExglGlyph& g) noexcept {
        if (!select(size)) return false;
        constexpr size_t count = 256;
        const size_t slot = (index + 31 * pixels) % count;
        if (masks && masks[slot].pixels == pixels && masks[slot].id == index) {
            g = masks[slot].glyph;
            return true;
        }
        if (FT_Load_Glyph(face, index, FT_LOAD_NO_BITMAP | FT_LOAD_RENDER) ||
            !readSlot(face->glyph, true, g)) return false;
        // The noexcept glyph provider can use FreeType's current bitmap
        // directly for large glyphs or if the cache cannot grow.
        const size_t bytes = size_t(g.width) * g.height;
        if (bytes > 4096) return true;
        if (!masks) {
            masks.reset(new (std::nothrow) Mask[count]);
            if (!masks) return true;
        }
        auto& entry = masks[slot];
        if (bytes > entry.capacity) {
            auto* const buffer = new (std::nothrow) uint8[bytes];
            if (!buffer) return true;
            entry.coverage.reset(buffer);
            entry.capacity = bytes;
        }
        if (bytes) std::memcpy(entry.coverage.get(), g.mask, bytes);
        entry.glyph = g;
        entry.glyph.mask = bytes ? entry.coverage.get() : nullptr;
        entry.pixels = pixels;
        entry.id = index;
        return true;
    }
    static bool readSlot(const FT_GlyphSlotRec_* slot, bool render, ExglGlyph& g) noexcept {
        const auto& b = slot->bitmap;
        g = {slot->bitmap_left, -slot->bitmap_top, int(b.width), int(b.rows), slot->advance.x / 64., b.buffer};
        return !render || !b.width || (b.pixel_mode == FT_PIXEL_MODE_GRAY && b.pitch == int(b.width));
    }
};
} // namespace

ExRes::Font ExRes::loadScalableFont(const char* file) {
    auto font = std::make_shared<ScalableFont>();
    if (!font->load(file)) return nullptr;
    return font;
}

namespace {
std::atomic<uint64> fontRevision{1};
}

uint64 exTextFontRevision() noexcept {
    return fontRevision.load(std::memory_order_relaxed);
}

void ExRes::updateFontFallbacks() {
    fontRevision.fetch_add(1, std::memory_order_relaxed);
    const auto found = fonts.find(defaultFont);
    const Font fallback = found != fonts.end() ? found->second : nullptr;
    for (const auto& entry : fonts) {
        auto* const face = ScalableFont::from(entry.second.get());
        if (!face) continue;
        face->fallback = entry.second != fallback ? fallback : nullptr;
        face->extra.clear();
        for (const auto& id : fallbackFonts) {
            const auto item = fonts.find(id);
            if (item == fonts.end() || item->second == entry.second || item->second == fallback) continue;
            const auto* other = ScalableFont::from(item->second.get());
            if (other && other->shaper) face->extra.push_back(item->second);
        }
    }
}

// Retain only faces from this registry. The primary is selected by gc.
struct ExTextLayout::ScalableLine {
    std::vector<ExHanShape::Glyph> glyphs;
    std::shared_ptr<ExglFontFace> fallback;
    std::vector<std::shared_ptr<ExglFontFace>> extra;

    ScalableFont* font(size_t index) const noexcept {
        return ScalableFont::from(index == 1 ? fallback.get() : extra[index - 2].get());
    }
};

void ExTextLayout::runMetrics(ExglCtx* gc, double& height, double& descent, bool rtl, double& margin) const {
    const auto& scalable = glyphs.scalable;
    if (!scalable) return;
    double top = height - descent;
    size_t last = SIZE_MAX;
    double extent = 0.;
    for (const auto& g : scalable->glyphs) {
        if (g.fallback != last) {
            last = g.fallback;
            auto* const font = last ? scalable->font(last) : ScalableFont::from(gc->font);
            if (last) {
                ExglFontExtents fe{};
                exglFontExtents(font, gc->fontSize, &fe);
                top = std::max(top, fe.height - fe.descent);
                descent = std::max(descent, fe.descent);
            }
            const auto& face = *font->face;
            const auto span = std::max(std::abs(double(face.bbox.xMin)), std::abs(double(face.bbox.xMax)));
            extent = 2. + span * std::ceil(gc->fontSize) / face.units_per_EM;
        }
        // Glyph origins need not be monotone (marks, kerning and RTL).
        // Bound the ink relative to the monotone source cluster instead.
        const double origin = rtl ? width() - positions[g.cluster] : positions[g.cluster];
        margin = std::max(margin, extent + std::abs(g.x - origin));
    }
    height = top + descent;
}

bool ExTextLayout::shape(ExglCtx* gc, std::string_view text, float64 tabWidth, float64 cellWidth) {
    offsets.clear();
    return shapeRun(gc, text, tabWidth, cellWidth, false);
}

bool ExTextLayout::shapeRun(ExglCtx* gc, std::string_view text, double tabWidth, double cellWidth, bool rtl,
                            double* margin) {
    // A block supplies its own overhang bound. For a single line, only
    // pay for a clip query and binary searches on long runs.
    constexpr size_t minClippedGlyphs = 128;
    clipMargin = 0.;
    glyphs.scalable.reset();
    glyphs.packed.clear();
    positions.clear();
    if (!gc || gc->error != ExglStatus::Ok || !gc->font || !(gc->fontSize > 0.) || !std::isfinite(gc->fontSize) ||
        !std::isfinite(tabWidth) || !std::isfinite(cellWidth)) return false;
    const auto* primary = ScalableFont::from(gc->font);
    if (primary && gc->fontSize > 4096.) return false;
    if (offsets.empty()) offsets = exGraphemeBoundaries(text);
    if (offsets.empty()) return false;
    if (primary && primary->shaper) {
        auto line = std::make_shared<ScalableLine>();
        line->fallback = primary->fallback.lock();
        const auto* other = ScalableFont::from(line->fallback.get());
        const auto fallback = other ? other->layoutFont() : ExHanShape::Font{};
        std::vector<ExHanShape::Font> extra;
        for (const auto& weak : primary->extra) {
            if (auto face = weak.lock()) {
                extra.push_back(ScalableFont::from(face.get())->layoutFont());
                line->extra.push_back(std::move(face));
            }
        }
        if (!ExHanShape::layout(primary->layoutFont(), fallback, text, offsets, gc->fontSize, gc->fontSize,
                                tabWidth, cellWidth, line->glyphs, positions, rtl, extra.empty() ? nullptr : &extra) ||
            positions.empty() || !std::isfinite(positions.back())) {
            positions.clear();
            return false;
        }
        glyphs.scalable = std::move(line);
        if (!margin && glyphs.scalable->glyphs.size() >= minClippedGlyphs) {
            double height = 0., descent = 0.;
            clipMargin = 3. * gc->fontSize;
            runMetrics(gc, height, descent, false, clipMargin);
        }
        return true;
    }
    // Packed strikes and other providers can only be addressed by code point.
    if (!margin && offsets.size() > minClippedGlyphs) {
        clipMargin = 3. * gc->fontSize;
        margin = &clipMargin;
    }
    ExglTextExtents ext{};
    // Keep the original byte boundaries for the caret, even after composition.
    // Reserve once, then allow geometric growth when editing the same line.
    if (!glyphs.packed.capacity()) glyphs.packed.reserve(offsets.size() - 1);
    if (!positions.capacity()) positions.reserve(offsets.size());
    double x = 0.;
    positions.push_back(x);
    for (size_t i = 1; i < offsets.size(); ++i) {
        const auto cluster = text.substr(offsets[i-1], offsets[i] - offsets[i-1]);
        auto& label = glyphs.packed.emplace_back();
        if (cluster == "\t") {
            if (tabWidth <= 0.) {
                if (cellWidth <= 0.) ext = gc->textExtents(" ");
                tabWidth = std::max(1., 4. * (cellWidth > 0. ? cellWidth : ext.x_advance));
            }
            x = (std::floor(x / tabWidth) + 1.) * tabWidth;
        } else {
            if (cluster.size() == 1) label.assign(cluster);
            else if (!exNormalizeNfc(cluster, label)) {
                positions.clear();
                glyphs.packed.clear();
                return false;
            }
            if (rtl && label.size() == 1 && ascii(label.front()))
                label.front() = static_cast<char>(u_charMirror(label.front()));
            if (cellWidth <= 0. || margin)
                ext = gc->textExtents(label.c_str());
            if (margin) *margin = std::max(*margin, 2. + std::abs(ext.x_bearing) + ext.width);
            x += cellWidth > 0. ? cellWidth * exGraphemeCells(cluster) : ext.x_advance;
        }
        if (!std::isfinite(x)) {
            positions.clear();
            glyphs.packed.clear();
            return false;
        }
        positions.push_back(x);
    }
    // A custom provider may return negative advances.
    if (clipMargin && gc->font->glyph && cellWidth <= 0. && !std::is_sorted(positions.begin(), positions.end()))
        clipMargin = 0.;
    return true;
}

float64 ExTextLayout::xAt(size_t byte) const noexcept {
    return exTextBoundaryX(offsets, positions, byte, false);
}

float64 ExTextLayout::xAfter(size_t byte) const noexcept {
    return exTextBoundaryX(offsets, positions, byte, true);
}

size_t ExTextLayout::byteAt(float64 x) const noexcept {
    return exTextNearestByte(offsets, positions, x);
}

ExglPoint ExTextLayout::align(ExglCtx* gc, const ExglRect& rc, uint32 flags) const {
    const auto fe = gc->fontExtents();
    return ExglText::align({0., width(), fe.height, fe.descent}, rc, flags);
}

namespace {
// A run's glyphs are visited in logical order in either direction. Seek once
// to the first visible source byte, then advance through the color ranges.
struct TextSource {
    using Style = ExTextLayout::Block::Style;
    ExglCtx* gc;
    const uint32 color = gc->color;
    ExImage* const image = gc->image;
    const bool linear = gc->linear;
    const Style* current = nullptr;
    size_t next = SIZE_MAX;

    void restore() const noexcept {
        gc->color = color;
        gc->image = image;
        gc->linear = linear;
    }
    ~TextSource() { if (current) restore(); }

    void apply(const std::vector<Style>& styles, size_t byte) {
        if (next == SIZE_MAX) {
            const auto it = std::upper_bound(styles.begin(), styles.end(), byte,
                [](size_t pos, const Style& s) { return pos < s.end; });
            next = static_cast<size_t>(it - styles.begin());
        }
        while (next < styles.size() && styles[next].end <= byte) ++next;
        const auto* style = next < styles.size() && styles[next].start <= byte ? &styles[next] : nullptr;
        if (current == style) return;
        current = style;
        if (!style) return restore();
        // Borrow the original source for the duration of the run. Avoid a
        // save-stack entry and keep ownership of any source image unchanged.
        gc->image = nullptr;
        gc->linear = false;
        const uint32 c = style->color;
        gc->color = exglScale(c | 0xff000000U, c >> 24);
    }
};
} // namespace

void ExTextLayout::GlyphRun::drawRun(ExglCtx* gc, double x, double baseline, const std::vector<double>& p,
                                     const Paint* paint, double clipMargin) const {
    if (!gc || gc->error != ExglStatus::Ok || p.empty()) return;
    double left = 0., right = p.back();
    if (paint) {
        left = paint->left;
        right = paint->right;
    } else if (clipMargin && gc->target) {
        // Like Block::draw, only cull before rasterization under translation.
        // Other transforms move glyph origins but leave mask sizes unchanged.
        const auto& m = gc->getMatrix();
        if (m.isTranslation()) {
            double top, bottom;
            gc->clipExtents(left, top, right, bottom);
            if (left >= right || top >= bottom) return;
            left -= x + clipMargin;
            right += clipMargin - x;
        }
    }
    TextSource source{gc};
    const bool styled = paint && !paint->styles.empty();
    const auto color = [&](size_t cluster) {
        if (styled) source.apply(paint->styles, paint->run.start + paint->run.offsets[cluster]);
    };
    if (scalable) {
        auto* const primary = ScalableFont::from(gc->font);
        auto it = scalable->glyphs.begin();
        auto end = scalable->glyphs.end();
        if (left > 0.) it = std::lower_bound(it, end, left,
            [&](const auto& g, double a) { return p[g.cluster] < a; });
        if (right < p.back()) end = std::upper_bound(it, end, right,
            [&](double a, const auto& g) { return a < p[g.cluster]; });
        for (; it != end; ++it) {
            const auto& g = *it;
            color(g.cluster);
            auto* const font = g.fallback ? scalable->font(g.fallback) : primary;
            ExglGlyph mask{};
            if (font && font->renderGlyph(gc->fontSize, g.id, mask))
                gc->blitGlyph(mask, x + g.x, baseline + g.y);
        }
        return;
    }
    const bool rtl = paint && paint->run.rtl;
    size_t begin = 0, end = packed.size();
    const auto first = p.begin() + (rtl ? 1 : 0);
    const auto last = first + end;
    if (left > 0.) begin = size_t(std::lower_bound(first, last, left) - first);
    if (right < p.back()) end = size_t(std::upper_bound(first, last, right) - first);
    for (size_t i = begin; i < end; ++i) {
        color(i);
        const double offset = rtl ? paint->run.width - p[i + 1] : p[i];
        gc->drawText(packed[i].c_str(), x + offset, baseline);
    }
}

void ExTextLayout::draw(ExglCtx* gc, float64 x, float64 baseline) const {
    glyphs.drawRun(gc, x, baseline, positions, nullptr, clipMargin);
}
