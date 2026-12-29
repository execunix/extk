/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exbasic_p_h__
#define __exbasic_p_h__

#include "exxmldialog.h"
#include <cmath>
#include <type_traits>

// Nested widget clips are in window coordinates, damage stays on the canvas.
class ExGlClip {
    ExglCtx* const context;
    const ExBox* const previous;
    ExBox box;
public:
    ExGlClip(ExglCtx* c, const Exgl::Rect& r)
        : context(c), previous(c->clip),
          box(int(std::round(r.x)) - c->ox, int(std::round(r.y)) - c->oy,
              int(std::round(r.x+r.w)) - c->ox, int(std::round(r.y+r.h)) - c->oy) {
        if (previous && !box.intersect(*previous)) box = ExBox(0, 0, 0, 0);
        context->clip = &box;
    }
    void restore() { context->clip = previous; }
    ~ExGlClip() { restore(); }
    ExGlClip(const ExGlClip&) = delete;
    ExGlClip& operator=(const ExGlClip&) = delete;
};

// Modal presentation temporarily inserts an ExDialog between the document
// parent and its XML child. Keep layout, ID lookup and event binding in sync.
template <typename Widget>
inline auto exDocumentChild(Widget* raw) {
    using Child = std::conditional_t<std::is_const_v<Widget>, const ExBasic, ExBasic>;
    if (ExIsBase<ExDialog>(raw)) {
        auto* content = raw->getChildHead();
        return content && ExIsBase<ExXmlDialog>(content) ? static_cast<Child*>(content) : nullptr;
    }
    return ExIsBase<ExBasic>(raw) ? static_cast<Child*>(raw) : nullptr;
}

#endif//__exbasic_p_h__
