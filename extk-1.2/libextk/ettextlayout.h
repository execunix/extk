/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __ettextlayout_h__
#define __ettextlayout_h__

#include <excairo.h>
#include <string>
#include <string_view>
#include <vector>

// Offsets are UTF-8 byte positions in the original string. The boundary list
// includes 0 and text.size(), and is empty on invalid input or an ICU error.
std::vector<size_t> etGraphemeBoundaries(std::string_view text);
size_t etPrevGrapheme(std::string_view text, size_t pos) noexcept;
size_t etNextGrapheme(std::string_view text, size_t pos) noexcept;
int32 etGraphemeCells(std::string_view cluster) noexcept; // 1 or 2 fixed-width cells
bool etNormalizeNfc(std::string_view text, std::string& out);

// One left-to-right line. Select the same face and size on the Cairo
// context for shape(), align() and draw(). Tab stops use user units.
class EtTextLayout {
public:
    bool shape(cr_t* cr, std::string_view text, float64 tabWidth = 0., float64 cellWidth = 0.);
    float64 width() const noexcept { return positions.empty() ? 0. : positions.back(); }
    float64 xAt(size_t byte) const noexcept; // round down to a grapheme boundary
    size_t byteAt(float64 x) const noexcept; // nearest grapheme boundary
    ExCairo::Point align(cr_t* cr, const ExCairo::Rect& rc, uint32 flags = 0U) const;
    void draw(cr_t* cr, float64 x, float64 baseline) const;

private:
    bool shapeNative(cr_scaled_font_t* font, std::string_view text, float64 tabWidth, float64 cellWidth);
    std::vector<size_t> offsets;
    std::vector<float64> positions;
    std::vector<cr_glyph_t> glyphs;
};

#endif//__ettextlayout_h__
