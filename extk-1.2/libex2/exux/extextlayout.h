/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extextlayout_h__
#define __extextlayout_h__

#include <exgltypes.h>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

// Grapheme and normalization functions require libexux.
// Offsets are UTF-8 byte positions in the original string. The boundary list
// includes 0 and text.size(), and is empty on invalid input or an ICU error.
std::vector<size_t> exGraphemeBoundaries(std::string_view text);
size_t exPrevGrapheme(std::string_view text, size_t pos) noexcept;
size_t exNextGrapheme(std::string_view text, size_t pos) noexcept;
int32 exGraphemeCells(std::string_view cluster) noexcept; // 1 or 2 fixed-width cells
bool exNormalizeNfc(std::string_view text, std::string& out);

// One left-to-right line. Select the same face and size on the drawing
// context for shape(), align() and draw(). Tab stops use user units.
class ExTextLayout {
public:
    class Block;

    // The line width includes spacing and tab stops.
    bool shape(ExglCtx* gc, std::string_view text, float64 tabWidth = 0., float64 cellWidth = 0.);
    float64 width() const noexcept { return positions.empty() ? 0. : positions.back(); }
    float64 xAt(size_t byte) const noexcept; // round down to a grapheme boundary
    float64 xAfter(size_t byte) const noexcept; // round up to a grapheme boundary
    size_t byteAt(float64 x) const noexcept; // nearest grapheme boundary
    ExglPoint align(ExglCtx* gc, const ExglRect& rc, uint32 flags = 0U) const;
    void draw(ExglCtx* gc, float64 x, float64 baseline) const;

private:
    struct ScalableLine;
    struct Paint;
    // A block keeps only these glyphs alongside the planner's boundaries
    // and advances, without retaining an entire single-line layout per run.
    struct GlyphRun {
        std::shared_ptr<const ScalableLine> scalable;
        std::vector<std::string> packed;
        void drawRun(ExglCtx* gc, float64 x, float64 baseline, const std::vector<float64>& positions,
                     const Paint* paint, float64 clipMargin = 0.) const;
    };
    GlyphRun glyphs;
    float64 clipMargin = 0.; // overhang for long, independently drawn lines
    bool shapeRun(ExglCtx* gc, std::string_view text, float64 tabWidth, float64 cellWidth, bool rtl,
                  float64* margin = nullptr);
    void runMetrics(ExglCtx* gc, float64& height, float64& descent, bool rtl, float64& margin) const;
    std::vector<size_t> offsets;
    std::vector<float64> positions;
};

// Multi-line layout. All coordinates, including the caret and selection, are
// in the original box. Position::byte always refers to the original UTF-8.
class ExTextLayout::Block {
public:
    enum class Wrap { NoWrap, Unicode, PreferSpaces };
    enum class Direction { Auto, Ltr, Rtl };
    struct Options {
        Wrap wrap = Wrap::PreferSpaces;
        Direction direction = Direction::Auto;
        uint32 align = ExglText::Left | ExglText::Top;
        float64 lineGap = 0., paragraphGap = 0., firstLineIndent = 0.;
        float64 tabWidth = 0., cellWidth = 0.;
    };
    struct Line {
        size_t start, end, next; // [start,end) is displayed, [end,next) is the separator
        float64 x, y, width, height, baseline;
        bool rtl;
    };
    struct Position {
        size_t byte = 0;
        bool trailing = false; // attached to the preceding grapheme at a shared boundary
    };
    struct Style {
        size_t start, end; // [start,end) in the original UTF-8, sorted and non-overlapping
        uint32 color; // straight ARGB, 0xAARRGGBB
    };

    bool layout(ExglCtx* gc, std::string_view text, const ExglRect& box, const Options& options);
    size_t lineCount() const noexcept;
    const Line& line(size_t index) const; // index < lineCount()
    float64 width() const noexcept;
    float64 height() const noexcept;
    void draw(ExglCtx* gc, float64 dx = 0., float64 dy = 0., const std::vector<Style>& styles = {}) const;
    size_t lineAt(Position pos) const noexcept;
    Position hitTest(float64 x, float64 y) const noexcept;
    ExglRect caretRect(Position pos) const noexcept;
    Position moveVisual(Position pos, int dir) const noexcept;
    std::vector<ExglRect> selectionRects(size_t start, size_t end) const;

private:
    friend class ExTextEditor;
    bool layoutRows(ExglCtx* gc, std::string_view text, const ExglRect& box, const Options& options,
                    const std::vector<size_t>* starts, double tabOrigin);
    void collectSelection(size_t start, size_t end, const ExglRect* clip, std::vector<ExglRect>& rects) const;
    void collectMarkers(const std::vector<size_t>& bytes, const ExglRect* clip, std::vector<ExglRect>& rects) const;
    struct Data;
    std::shared_ptr<const Data> data;
};

#endif//__extextlayout_h__
