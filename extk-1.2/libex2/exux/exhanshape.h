/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exhanshape_h__
#define __exhanshape_h__

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

struct FT_FaceRec_;

// Internal line shaper shared by EXGL and Cairo. A cached plan owns only
// the OpenType tables used for layout. It never retains a live FT_Face.
class ExHanShape {
public:
    struct Font {
        const ExHanShape* shape;
        void* context;
        // Only unpositioned combining marks need access to the outline.
        FT_FaceRec_* (*lock)(void*);
        void (*unlock)(void*);
    };
    struct Glyph {
        uint32_t id; // Index in the selected face, not a Unicode code point.
        uint32_t cluster; // Index of the first original grapheme in offsets.
        double x, y; // Relative to the baseline, positive down.
        size_t fallback; // 0 for primary, 1 for fallback, 2 + index for extra faces.
    };

    static std::unique_ptr<ExHanShape> load(FT_FaceRec_* face);
    ~ExHanShape();
    ExHanShape(const ExHanShape&) = delete;
    ExHanShape& operator=(const ExHanShape&) = delete;

    // Pass exGraphemeBoundaries(text). Positions correspond to original
    // UTF-8 byte boundaries even when NFC or a ligature changes the length.
    // A directional run stays in logical order. Measure positions from the
    // leading edge, but draw glyphs at their physical x from the left edge.
    static bool layout(Font primary, Font fallback, std::string_view text,
                       const std::vector<size_t>& offsets, double xSize, double ySize,
                       double tabWidth, double cellWidth, std::vector<Glyph>& glyphs,
                       std::vector<double>& positions, bool rtl = false,
                       const std::vector<Font>* extra = nullptr);

private:
    ExHanShape();
    struct Impl;
    std::unique_ptr<Impl> impl;
};

#endif//__exhanshape_h__
