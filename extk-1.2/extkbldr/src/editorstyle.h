/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __editorstyle_h__
#define __editorstyle_h__

#include <exbuilder.h>
#include "../../appcommon/appgl.h"

// Local to the builder. Never change the theme of the screen being designed.
namespace EditorStyle {

inline constexpr int32 kMenuH = 30;
inline constexpr int32 kToolH = 40;
inline constexpr int32 kChromeTop = kMenuH + kToolH;
inline constexpr int32 kStatusH = 24;
inline constexpr int32 kRailW = 60;
inline constexpr int32 kLeftW = 244;
inline constexpr int32 kRightW = 340;
inline constexpr int32 kPad = 24;
inline constexpr int32 kRowH = 30;
inline constexpr int32 kSnap = 4;
inline constexpr int32 kHandle = 7;
inline constexpr int32 kFontSize = 13;

inline constexpr uint32 cPanel = 0xFF252526U;
inline constexpr uint32 cBar = 0xFF2D2D2DU;
inline constexpr uint32 cDesign = 0xFF1E1E1EU;
inline constexpr uint32 cButton = 0xFF37373DU;
inline constexpr uint32 cAccent = 0xFF007ACCU;
inline constexpr uint32 cText = 0xFFD4D4D4U;
inline constexpr uint32 cDim = 0xFFAAAAAAU;
inline constexpr uint32 cError = 0xFFFFCBCBU;
inline constexpr uint32 cSet = 0xFF9CDCFEU;
inline constexpr uint32 cField = 0xFF3C3C3CU;

void drawLogo(cairo_t* c, const Exgl::Rect& r);
void setBuilderIcon(ExHost& host);

// Keep the original size differences between labels, buttons and headings.
inline void shiftFonts(ExBasic* root, int32 delta) {
    if (delta == 0) return;
    if (root->getFontSize() > 0) root->setFontSize(root->getFontSize() + delta);
    for (auto* child = root->getChildHead(); child; child = child->getBroNext()) {
        if (ExIsBase<ExBasic>(child)) shiftFonts(static_cast<ExBasic*>(child), delta);
    }
}

inline void source(exgl_t* c, uint32 argb) {
    exgl_set_source_rgba(c, FD8V((argb >> 16) & 0xFFU), FD8V((argb >> 8) & 0xFFU), FD8V(argb & 0xFFU),
                       FD8V(argb >> 24));
}

template <typename W>
W* chrome(W* w, int32 size = 13) {
    w->setFontSize(size);
    return w;
}

inline ExLabel* mkLabel(ExWidget* parent, int32 x, int32 y, int32 w, int32 h, const std::string& text,
                 uint32 fg = cDim, int32 size = 13) {
    ExLabel* l = chrome(ExLabel::create(parent), size);
    l->setGeometry(x, y, w, h);
    l->setText(text);
    l->setFg(fg);
    return l;
}

inline ExXmlButton* mkButton(ExWidget* parent, int32 x, int32 y, int32 w, int32 h, const std::string& text,
                   uint32 bg = cButton, int32 size = 13) {
    ExXmlButton* b = chrome(ExXmlButton::create(parent), size);
    b->setGeometry(x, y, w, h);
    b->setText(text);
    b->setBg(bg);
    b->setRadius(2);
    b->setFg(bg == cAccent ? 0xFFFFFFFFU : cText);
    return b;
}

} // namespace EditorStyle

#endif//__editorstyle_h__
