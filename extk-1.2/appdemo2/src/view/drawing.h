/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __drawing_h__
#define __drawing_h__

#include "../../../appcommon/appgl.h"
#include <extk2.h>
#include <vector>
#include <string_view>
#include "../res.h"

namespace demo2 {

// One left-to-right line. Select the same face and size on the drawing
// context for shape(), align() and draw(). Tab stops use user units.
class AppTextLayout {
public:
    bool shape(AppGl::Context* cr, std::string_view text, float64 tabWidth = 0., float64 cellWidth = 0.);
    float64 width() const noexcept { return positions.empty() ? 0. : positions.back(); }
    float64 xAt(size_t byte) const noexcept; // round down to a grapheme boundary
    size_t byteAt(float64 x) const noexcept; // nearest grapheme boundary
    Exgl::Point align(AppGl::Context* cr, const Exgl::Rect& rc, uint32 flags = 0U) const;
    void draw(AppGl::Context* cr, float64 x, float64 baseline) const;

private:
    std::vector<cairo_glyph_t> glyphs;
    bool shapeNative(cairo_scaled_font_t* font, std::string_view text, float64 tabWidth, float64 cellWidth);
    std::vector<size_t> offsets;
    std::vector<float64> positions;
};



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

void setSourceColor(cairo_t* cr, const AppGl::Color& color);

// Append a rounded rectangle to the current path.
void pathRoundRect(cairo_t* const cr, const AppGl::Rect& rc, const float64 radius);

// A flat filled and stroked rounded box, used for the panes and the bars.
void drawPane(AppGl& cr, const AppGl::Rect& rc, const float64 radius,
              const AppGl::Color& fill, const AppGl::Color& line);

// Use the same radius and fill as drawPane, in widget-local coordinates.
void setPaneOpaque(ExWidget& widget, int32 radius, const AppGl::Color& fill);

// Use a fresh context clipped to damage. The remaining text belongs inside the panel.
void drawModalPane(AppGl& cr, const AppGl::Rect& bounds, const ExRect& dialog, const ExRegion* damage);

// A push button: a vertical gradient, a border that shows the focus, and the
// text centered on top. Pass nullptr to use the widget name as the text.
void drawButton(AppGl& cr, const ExWgtRes* const wgtres,
                const char* const text, const float64 font_size);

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

void drawMenuItem(AppGl& cr, const ExWgtRes* const wgtres, const char* const text,
                  const float64 font_size, const int32 indent, const int32 caret);

// One row of a list. A row with Ex_Ghost holds no item and is left empty, a
// selected row gets the accent bar on its left and the pointer highlight is
// drawn below the text.
void drawListRow(AppGl& cr, const ExWgtRes* const wgtres,
                 const char* const text, const bool selected);

// A vertical scroll bar. The thumb rect comes from scrollThumbRect() so that
// the drawing and the drag arithmetic can never disagree; an empty thumb
// means everything fits and only the track is drawn.
void drawScrollBar(AppGl& cr, const AppGl::Rect& track,
                   const AppGl::Rect& thumb);

// Text in a box. The face is the regular gothic, or the bold one when bold
// is true; both fall back to the cairo default when no font file was found.
void drawText(AppGl& cr, const char* const text, const AppGl::Rect& rc,
              const float64 font_size, const AppGl::Color& color,
              const uint32 align, const bool bold = false);

// A horizontal bar that fills from the left, value is clamped to 0..range.
void drawGauge(AppGl& cr, const AppGl::Rect& rc,
               const int32 value, const int32 range);

} // namespace demo2

#endif//__drawing_h__
