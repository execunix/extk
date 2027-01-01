/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __drawing_h__
#define __drawing_h__

#include "../../../appcommon/appgl.h"
#include <extk2.h>
#include <extextdraw_p.h>
#include <memory>
#include <vector>
#include <string_view>
#include "../res.h"

namespace demo2 {

// One left-to-right line. Select the same face and size on the drawing
// context for shape(), align() and draw(). Tab stops use user units.
#if CONF_CAIRO
class AppTextLayout {
public:
    bool shape(AppGl::Context* cr, std::string_view text, float64 tabWidth = 0., float64 cellWidth = 0.);
    float64 width() const noexcept { return positions.empty() ? 0. : positions.back(); }
    float64 xAt(size_t byte) const noexcept; // round down to a grapheme boundary
    float64 xAfter(size_t byte) const noexcept; // round up to a grapheme boundary
    size_t byteAt(float64 x) const noexcept; // nearest grapheme boundary
    ExglCtx::Point align(AppGl::Context* cr, const ExglCtx::Rect& rc, uint32 flags = 0U) const;
    void draw(AppGl::Context* cr, float64 x, float64 baseline) const;

private:
    friend class AppTextBlock;
    bool useInk = false;
    struct GlyphRun {
        size_t first;
        int32 count;
        bool fallback;
    };
    std::vector<cairo_glyph_t> glyphs;
    std::vector<GlyphRun> runs;
    std::unique_ptr<cairo_scaled_font_t, decltype(&cairo_scaled_font_destroy)> fallbackFont{nullptr, cairo_scaled_font_destroy};
    bool shapeRun(AppGl::Context* cr, std::string_view text, float64 tabWidth, float64 cellWidth, bool rtl);
    bool shapeNative(cairo_scaled_font_t* font, std::string_view text, float64 tabWidth, float64 cellWidth, bool rtl);
    std::vector<size_t> offsets;
    std::vector<float64> positions;
};

// Retain the Cairo glyphs for each visual run of the shared paragraph plan.
class AppTextBlock {
public:
    bool layout(AppGl::Context* cr, std::string_view text, const AppGl::Rect& box,
                const ExTextLayout::Block::Options& options);
    float64 height() const noexcept { return blockHeight; }
    void draw(AppGl::Context* cr, float64 dx = 0., float64 dy = 0.) const;
private:
    struct Run {
        AppTextLayout layout;
        AppGl::Point origin;
    };
    std::vector<Run> runs;
    float64 blockHeight = 0.;
};
#else
using AppTextLayout = ExTextLayout;
using AppTextBlock = ExTextLayout::Block;
#endif
using AppTextCache = ExTextLineCache<AppTextLayout>;

inline constexpr float64 pi = 3.14159265358979323846;

// The visual state of a widget, derived from its flags. Every draw function
// uses the same mapping so that the whole application reacts alike.
enum WgtState : int32 {
    WgtNormal = 0,
    WgtHighlight = 1,  // the pointer is inside
    WgtPressed = 2,    // the button is held down
    WgtGhost = 3,      // Ex_Ghost, the widget ignores the activation
};

int32 wgtStateOf(const ExWgtRes* const wgtres) noexcept;

void setSourceColor(AppGl& gl, const AppGl::Color& color);

// A flat filled and stroked rounded box, used for the panes and the bars.
void drawPane(AppGl& gl, const AppGl::Rect& rc, const float64 radius,
              const AppGl::Color& fill, const AppGl::Color& line);

// Use the same radius and fill as drawPane, in widget-local coordinates.
void setPaneOpaque(ExWidget& widget, int32 radius, const AppGl::Color& fill);

// The caller has already applied the damage clip. The remaining text belongs inside the panel.
void drawModalPane(AppGl& gl, const AppGl::Rect& bounds, const ExRect& dialog, const ExRegion* damage);

// A push button: a vertical gradient, a border that shows the focus, and the
// text centered on top. Pass nullptr to use the widget name as the text.
void drawButton(AppGl& gl, const ExWgtRes* const wgtres,
                const char* const text, const float64 font_size, AppTextCache* cache = nullptr);

// A navigation menu item: the same face as a button, but the label is left
// aligned and pushed right by indent pixels, which is how the menu depth is
// shown. caret tells what the triangle on the right says:
//   CaretNone      no triangle, the item is a leaf
//   CaretCollapsed the item is a group and its children are hidden
//   CaretExpanded  the item is a group and its children are shown
enum MenuCaret : int32 {
    CaretNone = -1,
    CaretCollapsed = 0,
    CaretExpanded = 1,
};

void pathRoundRect(AppGl& gl, const AppGl::Rect& rc, float64 radius);
void fillGradient(AppGl& gl, const AppGl::Rect& rc, const AppGl::Color* face);

// Text in a box using the regular or bold face from the application resources.
void drawText(AppGl& gl, const char* const text, const AppGl::Rect& rc,
              const float64 font_size, const AppGl::Color& color,
              const uint32 align, const bool bold = false, AppTextCache* cache = nullptr);

} // namespace demo2

#endif//__drawing_h__
