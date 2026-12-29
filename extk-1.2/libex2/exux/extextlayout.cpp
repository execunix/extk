/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "extextlayout.h"
#include <exglfont.h>
#include <exiconv.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <numeric>

#ifdef _MSC_VER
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

bool ExTextLayout::shape(Exgl::Context* cr, std::string_view text, float64 tabWidth, float64 cellWidth) {
    glyphs.clear();
    positions.clear();
    offsets = exGraphemeBoundaries(text);
    if (offsets.empty() || !cr || !cr->font) return false;
    Exgl::TextExtents ext{};
    if (tabWidth <= 0.) {
        exglTextExtents(cr->font, cr->fontSize, " ", &ext);
        tabWidth = std::max(1., 4. * (cellWidth > 0. ? cellWidth : ext.x_advance));
    }
    // Keep the original byte boundaries for the caret, even after composition.
    double x = 0.;
    positions.push_back(x);
    for (size_t i = 1; i < offsets.size(); ++i) {
        const auto cluster = text.substr(offsets[i-1], offsets[i] - offsets[i-1]);
        auto& label = glyphs.emplace_back();
        if (cluster == "\t") {
            x = (std::floor(x / tabWidth) + 1.) * tabWidth;
        } else {
            if (cluster.size() == 1) label.assign(cluster);
            else if (!exNormalizeNfc(cluster, label)) {
                positions.clear();
                glyphs.clear();
                return false;
            }
            exglTextExtents(cr->font, cr->fontSize, label.c_str(), &ext);
            x += cellWidth > 0. ? cellWidth * exGraphemeCells(cluster) : ext.x_advance;
        }
        positions.push_back(x);
    }
    return true;
}

float64 ExTextLayout::xAt(size_t byte) const noexcept {
    if (positions.empty()) return 0.;
    const auto next = std::upper_bound(offsets.begin(), offsets.end(), byte);
    return positions[static_cast<size_t>(next - offsets.begin() - 1)];
}

size_t ExTextLayout::byteAt(float64 x) const noexcept {
    if (positions.empty() || x <= 0.) return 0;
    const auto next = std::lower_bound(positions.begin(), positions.end(), x);
    if (next == positions.end()) return offsets.back();
    const size_t i = static_cast<size_t>(next - positions.begin());
    return offsets[i && x - positions[i - 1] < positions[i] - x ? i - 1 : i];
}

Exgl::Point ExTextLayout::align(Exgl::Context* cr, const Exgl::Rect& rc, uint32 flags) const {
    Exgl::FontExtents fe{};
    Exgl::TextExtents te{};
    exglFontExtents(cr->font, cr->fontSize, &fe);
    te.width = width();
    return Exgl::text_align(fe, te, rc, flags);
}

void ExTextLayout::draw(Exgl::Context* cr, float64 x, float64 baseline) const {
    if (glyphs.empty()) return;
    for (size_t i = 0; i < glyphs.size(); ++i)
        exglText(cr, glyphs[i].c_str(), x + positions[i], baseline);
}
