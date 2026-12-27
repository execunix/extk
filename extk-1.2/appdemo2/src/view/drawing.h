/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __drawing_h__
#define __drawing_h__

#include <ex2.h>
#include "../res.h"

namespace demo2 {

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

void setSourceColor(cr_t* cr, const ExCairo::Color& color);

// Append a rounded rectangle to the current path.
void pathRoundRect(cr_t* const cr, const ExCairo::Rect& rc, const float64 radius);

// A flat filled and stroked rounded box, used for the panes and the bars.
void drawPane(ExCairo& cr, const ExCairo::Rect& rc, const float64 radius,
              const ExCairo::Color& fill, const ExCairo::Color& line);

// Use the same radius and fill as drawPane, in widget-local coordinates.
void setPaneOpaque(ExWidget& widget, int32 radius, const ExCairo::Color& fill);

// Draw a translucent modal panel over the scene, with a scrim outside it.
void drawModalPane(ExCairo& cr, const ExCairo::Rect& bounds, const ExCairo::Rect& pane);

// A push button: a vertical gradient, a border that shows the focus, and the
// text centered on top. Pass nullptr to use the widget name as the text.
void drawButton(ExCairo& cr, const ExWgtRes* const wgtres,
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

void drawMenuItem(ExCairo& cr, const ExWgtRes* const wgtres, const char* const text,
                  const float64 font_size, const int32 indent, const int32 caret);

// One row of a list. A row with Ex_Ghost holds no item and is left empty, a
// selected row gets the accent bar on its left and the pointer highlight is
// drawn below the text.
void drawListRow(ExCairo& cr, const ExWgtRes* const wgtres,
                 const char* const text, const bool selected);

// A vertical scroll bar. The thumb rect comes from scrollThumbRect() so that
// the drawing and the drag arithmetic can never disagree; an empty thumb
// means everything fits and only the track is drawn.
void drawScrollBar(ExCairo& cr, const ExCairo::Rect& track,
                   const ExCairo::Rect& thumb);

// Text in a box. The face is the regular gothic, or the bold one when bold
// is true; both fall back to the cairo default when no font file was found.
void drawText(ExCairo& cr, const char* const text, const ExCairo::Rect& rc,
              const float64 font_size, const ExCairo::Color& color,
              const uint32 align, const bool bold = false);

// A horizontal bar that fills from the left, value is clamped to 0..range.
void drawGauge(ExCairo& cr, const ExCairo::Rect& rc,
               const int32 value, const int32 range);

} // namespace demo2

#endif//__drawing_h__
