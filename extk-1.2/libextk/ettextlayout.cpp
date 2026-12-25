/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "ettextlayout.h"
#include <exiconv.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <numeric>

#ifndef EXTK_USE_HARFBUZZ
#define EXTK_USE_HARFBUZZ 1
#endif

#if EXTK_USE_HARFBUZZ
#if defined(_MSC_VER) && __has_include(<harfbuzz/hb-ft.h>)
#include <harfbuzz/hb-ft.h>
#else
#include <hb-ft.h>
#endif
#endif

#if defined(_MSC_VER) && !EXTK_USE_HARFBUZZ
#include <icu.h>
#else
#include <unicode/bytestream.h>
#include <unicode/normalizer2.h>
#include <unicode/ubrk.h>
#include <unicode/uchar.h>
#include <unicode/uscript.h>
#include <unicode/utext.h>
#include <unicode/utf8.h>
#endif

namespace {

using Breaks = std::unique_ptr<UBreakIterator, decltype(&ubrk_close)>;

Breaks openBreaks(std::string_view text) noexcept {
    UErrorCode status = U_ZERO_ERROR;
    Breaks it(ubrk_open(UBRK_CHARACTER, "root", nullptr, 0, &status), ubrk_close);
    UText input = UTEXT_INITIALIZER;
    utext_openUTF8(&input, text.data(), static_cast<int32_t>(text.size()), &status);
    if (U_SUCCESS(status)) ubrk_setUText(it.get(), &input, &status); // shallow clone
    utext_close(&input);
    if (U_FAILURE(status)) it.reset();
    return it;
}

bool ascii(char ch) noexcept {
    return static_cast<unsigned char>(ch) < 0x80U;
}

#if EXTK_USE_HARFBUZZ
// Keep combining sequences together, including when switching between
// Latin and Hangul. HarfBuzz guesses one script per buffer.
size_t runEnd(std::string_view text, const std::vector<size_t>& offsets, size_t start) noexcept {
    hb_script_t script = HB_SCRIPT_UNKNOWN;
    size_t end = start;
    while (end + 1 < offsets.size() && text[offsets[end]] != '\t') {
        size_t pos = offsets[end];
        UChar32 cp;
        U8_NEXT_UNSAFE(text.data(), pos, cp); // validated before segmentation
        const auto next = hb_unicode_script(hb_unicode_funcs_get_default(), cp);
        if (next != HB_SCRIPT_COMMON && next != HB_SCRIPT_INHERITED && next != HB_SCRIPT_UNKNOWN) {
            if (script != HB_SCRIPT_UNKNOWN && script != next) break;
            script = next;
        }
        ++end;
    }
    return end;
}
#endif

} // namespace

std::vector<size_t> etGraphemeBoundaries(std::string_view text) {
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

size_t etPrevGrapheme(std::string_view text, size_t pos) noexcept {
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

size_t etNextGrapheme(std::string_view text, size_t pos) noexcept {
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

int32 etGraphemeCells(std::string_view cluster) noexcept {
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

bool etNormalizeNfc(std::string_view text, std::string& out) {
    if (text.size() > INT32_MAX || !exValidUtf8(text)) return false;
    UErrorCode status = U_ZERO_ERROR;
#if defined(_MSC_VER) && !EXTK_USE_HARFBUZZ
    // The Windows SDK exposes ICU's C API. Keep the caller's UTF-8 bytes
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

// Cairo handles non-FreeType fonts and all fonts without HarfBuzz.
// Compose for display only, keeping offsets in the original string.
bool EtTextLayout::shapeNative(cr_scaled_font_t* font, std::string_view text, float64 tabWidth, float64 cellWidth) {
    cr_text_extents_t ext{};
    if (tabWidth <= 0.) {
        cr_scaled_font_text_extents(font, " ", &ext);
        tabWidth = std::max(1., 4. * ext.x_advance);
    }
    float64 x = 0.;
    positions.push_back(x);
    for (size_t i = 1; i < offsets.size(); ++i) {
        const auto cluster = text.substr(offsets[i - 1], offsets[i] - offsets[i - 1]);
        if (cluster == "\t") {
            x = (std::floor(x / tabWidth) + 1.) * tabWidth;
        } else {
            std::string nfc;
            if (cluster.size() == 1) nfc.assign(cluster);
            else if (!etNormalizeNfc(cluster, nfc)) return false;
            cr_glyph_t single;
            cr_glyph_t* data = &single;
            int32 count = 1;
            const auto status = cr_scaled_font_text_to_glyphs(font, x, 0., nfc.c_str(), -1, &data, &count);
            std::unique_ptr<cr_glyph_t, decltype(&cr_glyph_free)> owner(data == &single ? nullptr : data, cr_glyph_free);
            if (status != CR_STATUS_SUCCESS) return false;
            if (count) glyphs.insert(glyphs.end(), data, data + count);
            if (cellWidth <= 0.) cr_scaled_font_glyph_extents(font, data, count, &ext);
            x += cellWidth > 0. ? cellWidth * etGraphemeCells(cluster) : ext.x_advance;
        }
        positions.push_back(x);
    }
    return true;
}

bool EtTextLayout::shape(cr_t* cr, std::string_view text, float64 tabWidth, float64 cellWidth) {
    glyphs.clear();
    positions.clear();
    offsets = etGraphemeBoundaries(text);
    if (offsets.empty() || !cr || cr_status(cr) != CR_STATUS_SUCCESS) return false;
    if (text.empty()) return true;

    auto* scaled = cr_get_scaled_font(cr);
    if (tabWidth <= 0. && cellWidth > 0.) tabWidth = 4. * cellWidth;
    const auto native = [&]() {
        if (shapeNative(scaled, text, tabWidth, cellWidth)) return true;
        positions.clear();
        glyphs.clear();
        return false;
    };
#if EXTK_USE_HARFBUZZ
    if (cr_scaled_font_get_type(scaled) != CR_FONT_TYPE_FT) return native();
    cr_matrix_t matrix;
    cr_get_font_matrix(cr, &matrix);

    // Cairo owns the FT_Face. Finish all HarfBuzz operations and release
    // the font before unlocking it or making any further Cairo calls.
    const auto unlock = [scaled](FT_Face) { cr_ft_scaled_font_unlock_face(scaled); };
    std::unique_ptr<FT_FaceRec_, decltype(unlock)> face(cr_ft_scaled_font_lock_face(scaled), unlock);
    if (!face) return false;
    std::unique_ptr<hb_font_t, decltype(&hb_font_destroy)> font(
        hb_ft_font_create_referenced(face.get()), hb_font_destroy);
    std::unique_ptr<hb_buffer_t, decltype(&hb_buffer_destroy)> buffer(hb_buffer_create(), hb_buffer_destroy);
    int sx, sy;
    hb_font_get_scale(font.get(), &sx, &sy);
    if (!sx || !sy) return false;
    const float64 dx = matrix.xx / sx;
    const float64 dy = matrix.yy / sy;
    if (tabWidth <= 0. && text.find('\t') != std::string_view::npos) {
        hb_codepoint_t space;
        tabWidth = hb_font_get_nominal_glyph(font.get(), ' ', &space) ?
                   4. * dx * hb_font_get_glyph_h_advance(font.get(), space) : 2. * matrix.xx;
        tabWidth = std::max(1., tabWidth);
    }

    positions.resize(offsets.size());
    float64 x = 0.;
    size_t placed = 0;
    // A ligature may cover several graphemes. Keep an editable position
    // for each one, but never introduce a stop inside a grapheme.
    const auto place = [&](size_t byte) {
        size_t end = placed;
        while (end + 1 < offsets.size() && offsets[end + 1] <= byte) ++end;
        if (end == placed) return;
        if (cellWidth > 0. && text[offsets[placed]] != '\t') {
            x = positions[placed];
            for (size_t i = placed; i < end; ++i) {
                x += cellWidth * etGraphemeCells(text.substr(offsets[i], offsets[i + 1] - offsets[i]));
                positions[i + 1] = x;
            }
        } else {
            const float64 step = (x - positions[placed]) / (end - placed);
            for (size_t i = placed + 1; i < end; ++i) positions[i] = positions[placed] + step * (i - placed);
        }
        positions[end] = x;
        placed = end;
    };

    for (size_t start = 0; start + 1 < offsets.size();) {
        if (text[offsets[start]] == '\t') {
            x = (std::floor(x / tabWidth) + 1.) * tabWidth;
            place(offsets[++start]);
            continue;
        }
        const size_t end = runEnd(text, offsets, start);
        hb_buffer_reset(buffer.get());
        hb_buffer_add_utf8(buffer.get(), text.data(), static_cast<int>(text.size()),
                           static_cast<unsigned>(offsets[start]), static_cast<int>(offsets[end] - offsets[start]));
        hb_buffer_set_direction(buffer.get(), HB_DIRECTION_LTR);
        hb_buffer_guess_segment_properties(buffer.get());
        static const hb_feature_t grid[] = {
            {HB_TAG('k','e','r','n'), 0, 0, UINT_MAX},
            {HB_TAG('l','i','g','a'), 0, 0, UINT_MAX},
            {HB_TAG('c','l','i','g'), 0, 0, UINT_MAX},
        };
        hb_shape(font.get(), buffer.get(), grid, cellWidth > 0. ? 3U : 0U);
        if (!hb_buffer_allocation_successful(buffer.get())) {
            positions.clear();
            glyphs.clear();
            return false;
        }
        unsigned count;
        const auto* info = hb_buffer_get_glyph_infos(buffer.get(), &count);
        const auto* pos = hb_buffer_get_glyph_positions(buffer.get(), nullptr);
        for (unsigned i = 0; i < count; ++i) {
            place(info[i].cluster);
            glyphs.push_back({info[i].codepoint, x + pos[i].x_offset * dx, -pos[i].y_offset * dy});
            x += pos[i].x_advance * dx;
        }
        place(offsets[end]);
        start = end;
    }
    return true;
#else
    return native();
#endif
}

float64 EtTextLayout::xAt(size_t byte) const noexcept {
    if (positions.empty()) return 0.;
    const auto next = std::upper_bound(offsets.begin(), offsets.end(), byte);
    return positions[static_cast<size_t>(next - offsets.begin() - 1)];
}

size_t EtTextLayout::byteAt(float64 x) const noexcept {
    if (positions.empty() || x <= 0.) return 0;
    const auto next = std::lower_bound(positions.begin(), positions.end(), x);
    if (next == positions.end()) return offsets.back();
    const size_t i = static_cast<size_t>(next - positions.begin());
    return offsets[i && x - positions[i - 1] < positions[i] - x ? i - 1 : i];
}

ExCairo::Point EtTextLayout::align(cr_t* cr, const ExCairo::Rect& rc, uint32 flags) const {
    cr_font_extents_t fe{};
    cr_text_extents_t te{};
    cr_font_extents(cr, &fe);
    if (!glyphs.empty()) cr_glyph_extents(cr, glyphs.data(), static_cast<int32>(glyphs.size()), &te);
    return ExCairo::text_align(fe, te, rc, flags);
}

void EtTextLayout::draw(cr_t* cr, float64 x, float64 baseline) const {
    if (glyphs.empty()) return;
    cr_save(cr);
    cr_translate(cr, x, baseline);
    cr_show_glyphs(cr, glyphs.data(), static_cast<int32>(glyphs.size()));
    cr_restore(cr);
}
