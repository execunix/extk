/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exrender.h"

void ExRender::render4MT(ExCanvas* canvas, ExWidget* w) {
    render(canvas, w);
}

// Front to back, once per geometry/stacking change. A widget outside the
// exposed area can still obscure another, independently damaged widget.
void ExRender::Culling4ST::startCull(ExWidget* w, ExCanvas* canvas) {
    visit(w, false, canvas);
    canvas->opaque.copy(opaqueAcc);
    canvas->update.combine(exposeAcc);
}

void ExRender::Culling4ST::hide(ExWidget* w) noexcept {
    w->extent.init0();
    w->visualRgn.setEmpty();
    w->flags &= ~(Ex_Rebuild | Ex_Exposed | Ex_Damaged);
    for (auto* c = w->getChildHead(); c; c = c->getBroNext()) {
        hide(c);
    }
}

void ExRender::Culling4ST::visit(ExWidget* w, bool inherited, ExCanvas* target) {
    const ExBox oldExtent = w->extent;
    const bool changed = inherited || w->getFlags(Ex_Exposed);
    if (!changed && !w->isFlagVisible() && oldExtent.empty()) {
        return; // The hidden subtree was already invalidated.
    }
    const bool visible = w->isFlagVisible() && (changed ? w->calcExtent() : oldExtent.valid());
    if (changed && !inherited) {
        // A changed ancestor already accounts for its entire clipped subtree.
        ExRegion repair;
        if (oldExtent.valid()) {
            repair.setRect(oldExtent);
        }
        if (visible) {
            repair.combine(w->extent);
        }
        repair.subtract(opaqueAcc);
        exposeAcc.combine(repair);
    }
    if (!visible) {
        hide(w);
        return;
    }
    if (w->canvas && w->canvas != target && w->getFlags(Ex_HasOwnGC)) {
        // A hidden ancestor can suppress damage notifications until it is
        // shown again, even if both changes occurred between two frames.
        layer(w, changed, inherited ? ExBox(0) : oldExtent);
    } else {
        contents(w, changed, target);
    }
    w->flags &= ~(Ex_Rebuild | Ex_Exposed | Ex_Damaged);
}

void ExRender::Culling4ST::contents(ExWidget* w, bool changed, ExCanvas* target) {
    for (auto* c = w->getChildTail(); c; c = c->getBroPrev()) {
        visit(c, changed, target);
    }
    w->calcOpaque(opaqueAcc);
}

void ExRender::Culling4ST::layer(ExWidget* w, bool changed, ExBox oldExtent) {
    auto* const gc = w->canvas;
    // The parent copies the complete layer, including its opaque children.
    // Inside the layer, those children can obscure the owner's own background.
    gc->copyRgn.setRect(w->extent);
    gc->copyRgn.subtract(opaqueAcc);
    if (changed || w->getFlags(Ex_Rebuild) || !gc->cr) {
        oldExtent.move(w->origin - gc->origin);
        gc->origin = w->origin;
        if (!gc->cr || gc->gc.width != w->area.w || gc->gc.height != w->area.h) {
            if (!gc->ensureSize(w->area.w, w->area.h)) {
                gc->copyRgn.setEmpty();
                gc->update.setEmpty();
                gc->opaque.setEmpty();
                w->visualRgn.setRect(w->extent);
                return;
            }
            if (!changed) {
                exposeAcc.combine(gc->copyRgn);
                changed = true;
            }
        }
        Culling4ST local;
        local.contents(w, changed, gc);
        gc->opaque.copy(local.opaqueAcc);
        if (changed) {
            // Reuse cached pixels on a pure translation. Pending damage is in
            // old window coordinates, so rebuild it at the new origin.
            if (!oldExtent.contain(w->extent) || w->getFlags(Ex_Rebuild) || !gc->update.empty()) {
                gc->update.setRect(w->extent);
            }
        } else {
            gc->update.combine(local.exposeAcc);
            gc->update.intersect(w->extent);
            local.exposeAcc.intersect(gc->copyRgn);
            exposeAcc.combine(local.exposeAcc);
        }
    }
    if (w->drawFunc) {
        opaqueAcc.combine(gc->opaque);
    }
}

// ExRender::Drawing4ST
//
void ExRender::Drawing4ST::startDraw(ExWidget* w) {
    if (w->isFlagVisible()) {
        drawRecurs(w);
    }
    canvas->update.setEmpty();
}

void ExRender::Drawing4ST::drawWidget(ExWidget* w, const ExRegion& visible) {
    if (w->drawFunc && !visible.empty() &&
        ExBox::isIntersect(visible.extent, canvas->update.extent)) {
        damageRgn.copy(visible);
        damageRgn.intersect(canvas->update);
        if (!damageRgn.empty()) {
            w->drawFunc(canvas, w, &damageRgn);
#ifdef DEBUG
            if (exDrawFuncTrap) {
                exDrawFuncTrap(canvas, w, &damageRgn);
            }
#endif
        }
    }
    w->flags &= ~(Ex_Rebuild | Ex_Exposed | Ex_Damaged);
}

void ExRender::Drawing4ST::drawRecurs(ExWidget* w) {
    exassert(w->isFlagVisible());
    drawWidget(w, w->visualRgn);
    for (auto* c = w->getChildHead(); c; c = c->getBroNext()) {
        if (!c->isFlagVisible() || c->extent.empty()) {
            continue;
        }
        auto* const gc = c->canvas;
        if (gc && c->getFlags(Ex_HasOwnGC)) {
            if (!gc->cr) {
                continue;
            }
            if (gc->update.overflowed()) gc->update.setRect(c->extent);
            if (!gc->update.empty()) {
                // Recreate translucent pixels without blending over the old frame.
                {
                    Exgl cr(gc, &gc->update);
                    exgl_set_operator(cr, EXGL_OPERATOR_CLEAR);
                    exgl_paint(cr);
                }
                Drawing4ST draw(gc);
                draw.startDraw(c);
            }
            drawWidget(c, gc->copyRgn);
        } else {
            drawRecurs(c);
        }
    }
}

void ExRender::render(ExCanvas* canvas, ExWidget* w) {
    render(canvas, w, nullptr);
}

void ExRender::render(ExCanvas* canvas, ExWidget* w, ExRegion* painted) {
    if ((w->flags & Ex_Rebuild) != 0U) {
        Culling4ST cull;
        cull.startCull(w, canvas);
    }
    // Explicit damage can extend beyond the window on frames without culling.
    if (!canvas->update.empty() && !w->extent.contain(canvas->update.extent)) {
        canvas->update.intersect(w->extent);
    }
    // A full repaint fits even a single caller-supplied box. Only recover
    // window damage here. Other region users retain the overflow flag.
    if (canvas->update.overflowed()) canvas->update.setRect(w->extent);
    if (painted != nullptr) {
        // Culling includes both old and new positions. Drawing consumes update.
        painted->copy(canvas->update);
    }
    if (!canvas->update.empty()) {
        Drawing4ST draw(canvas);
        draw.startDraw(w);
    }
}

#if defined(EXAPITEST) // sample pseudo code
void onDrawOwnGC(void* data, ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    Exgl cr(canvas, damage);
    Exgl::Rect rc(wgtres->calcRect());
    if ((wgtres->canvas == nullptr) || (wgtres->canvas == canvas)) {
        // draw self & child to my canvas
        // exgl_...
    } else { // copy the widget's contents to the canvas.
        exgl_set_source_surface(cr, &wgtres->canvas->gc, rc.x, rc.y);
        exgl_paint(cr);
    }
}
#endif

#if defined(EXAPITEST)
uint32 exrender_test1(void*, ExWidget* w, ExCbInfo* cbinfo) {
    if (cbinfo->type != Ex_CbEnumEnter) {
        return Ex_Continue;
    }
    if (!w->isFlagVisible()) {
        dprint("%s [%d,%d-%dx%d] invisible\n", w->getName(),
               w->area.x, w->area.y, w->area.w, w->area.h);
        return Ex_Discard;
    }
    dprint("%s [%d,%d-%dx%d] visible\n", w->getName(),
           w->area.x, w->area.y, w->area.w, w->area.h);
    return Ex_Continue;
}
#endif
