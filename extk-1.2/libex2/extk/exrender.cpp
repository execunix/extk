/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exrender.h"
#include <algorithm>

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
    if (w->visualRgn.overflowed()) failed = true;
}

void ExRender::Culling4ST::layer(ExWidget* w, bool changed, ExBox oldExtent) {
    auto* const layerCanvas = w->canvas;
    // The parent copies the complete layer, including its opaque children.
    // Inside the layer, those children can obscure the owner's own background.
    layerCanvas->copyRgn.setRect(w->extent);
    layerCanvas->copyRgn.subtract(opaqueAcc);
    if (layerCanvas->copyRgn.overflowed()) {
        // Enlarging this exact clip would overwrite an occluding sibling.
        failed = true;
        return;
    }
    if (changed || w->getFlags(Ex_Rebuild) || !layerCanvas->isReady()) {
        oldExtent.move(w->origin - layerCanvas->origin);
        layerCanvas->origin = w->origin;
        if (!layerCanvas->isReady() || layerCanvas->fbo.width != w->area.w || layerCanvas->fbo.height != w->area.h) {
            if (!layerCanvas->ensureSize(w->area.w, w->area.h)) {
                failed = true;
                return;
            }
            if (!changed) {
                exposeAcc.combine(layerCanvas->copyRgn);
                changed = true;
            }
        }
        Culling4ST local;
        local.contents(w, changed, layerCanvas);
        if (local.failed) {
            failed = true;
            return;
        }
        layerCanvas->opaque.copy(local.opaqueAcc);
        if (changed) {
            // Reuse cached pixels on a pure translation. Pending damage is in
            // old window coordinates, so rebuild it at the new origin.
            if (!oldExtent.contain(w->extent) || w->getFlags(Ex_Rebuild) || !layerCanvas->update.empty()) {
                layerCanvas->update.setRect(w->extent);
            }
        } else {
            layerCanvas->update.combine(local.exposeAcc);
            layerCanvas->update.intersect(w->extent);
            local.exposeAcc.intersect(layerCanvas->copyRgn);
            exposeAcc.combine(local.exposeAcc);
        }
    }
    if (w->drawFunc) {
        opaqueAcc.combine(layerCanvas->opaque);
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

static void clearLayer(ExCanvas* canvas) {
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(&canvas->update);
    gl.setOperator(ExglOperator::Clear);
    gl.paint();
    gl.restoreDraw();
}

void ExRender::Drawing4ST::drawRecurs(ExWidget* w) {
    exassert(w->isFlagVisible());
    drawWidget(w, w->visualRgn);
    for (auto* c = w->getChildHead(); c; c = c->getBroNext()) {
        if (!c->isFlagVisible() || c->extent.empty()) {
            continue;
        }
        auto* const layerCanvas = c->canvas;
        if (layerCanvas && c->getFlags(Ex_HasOwnGC)) {
            if (!layerCanvas->isReady()) {
                continue;
            }
            if (layerCanvas->update.lostSharedStorage()) {
                ++ExRegion::capacityFailures;
                return;
            }
            if (layerCanvas->update.overflowed()) layerCanvas->update.setRect(c->extent);
            if (!layerCanvas->update.empty()) {
                // Recreate translucent pixels without blending over the old frame.
                layerCanvas->drawFailed = false;
                clearLayer(layerCanvas);
                Drawing4ST draw(layerCanvas);
                draw.startDraw(c);
                if (layerCanvas->drawFailed) canvas->drawFailed = true;
            }
            drawWidget(c, layerCanvas->copyRgn);
        } else {
            drawRecurs(c);
        }
    }
}

void ExRender::render(ExCanvas* canvas, ExWidget* w) {
    render(canvas, w, nullptr);
}

void ExRender::discard(ExCanvas* canvas, ExWidget* root, ExRegion* painted) noexcept {
    if (painted) painted->setEmpty();
    canvas->retryDelay = canvas->retryDelay ? std::min<int64>(canvas->retryDelay * 2, 1000000) : 16000;
    // Release cached blocks before trying again. A translated OwnGC must
    // redraw too, as the failed pass may already have changed its pixels.
    canvas->update.setEmpty();
    canvas->opaque.setEmpty();
    const auto* const end = root->last();
    for (auto* w = root; w; w = w->next()) {
        w->flags |= Ex_Rebuild | Ex_Exposed;
        w->visualRgn.setEmpty();
        if (auto* const layer = w->canvas) {
            layer->opaque.setEmpty();
            layer->copyRgn.setEmpty();
            layer->update.setEmpty();
        }
        if (w == end) break;
    }
}

void ExRender::render(ExCanvas* canvas, ExWidget* w, ExRegion* painted) {
    if (ExRegion::invalidPool() || canvas->update.lostSharedStorage())
        return discard(canvas, w, painted);
    const uint64 before = ExRegion::capacityFailures;
    if ((w->flags & Ex_Rebuild) != 0U) {
        Culling4ST cull;
        cull.startCull(w, canvas);
        if (cull.failed) {
            if (!canvas->frameFailed()) dprint1("ExRender: cannot prepare a clipped frame\n");
            return discard(canvas, w, painted);
        }
    }
    // Detached canvases also support damage-only passes without pixels.
    if (w->canvas == canvas &&
        !(w->extent.valid() ? canvas->covers(w->extent) : canvas->isReady()))
        return discard(canvas, w, painted);
    // Explicit damage can extend beyond the window on frames without culling.
    if (!canvas->update.empty() && !w->extent.contain(canvas->update.extent)) {
        canvas->update.intersect(w->extent);
    }
    // A full repaint fits even a single caller-supplied box. Only recover
    // window damage here. Other region users retain the overflow flag.
    if (before != ExRegion::capacityFailures || canvas->update.lostSharedStorage())
        return discard(canvas, w, painted);
    if (canvas->update.overflowed()) canvas->update.setRect(w->extent);
    if (painted != nullptr) {
        // Culling includes both old and new positions. Drawing consumes update.
        painted->copy(canvas->update);
        if (painted->lostSharedStorage()) return discard(canvas, w, painted);
        if (painted->overflowed()) painted->setRect(w->extent);
    }
    if (!canvas->update.empty()) {
        canvas->drawFailed = false;
        Drawing4ST draw(canvas);
        draw.startDraw(w);
        if (canvas->drawFailed) return discard(canvas, w, painted);
    }
    if (before != ExRegion::capacityFailures || ExRegion::invalidPool())
        return discard(canvas, w, painted);
    canvas->retryDelay = 0;
}

#if defined(EXAPITEST) // sample pseudo code
void onDrawOwnGC(void* data, ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    ExglCtx::Rect rc(wgtres->calcRect());
    if ((wgtres->canvas == nullptr) || (wgtres->canvas == canvas)) {
        // draw self & child to my canvas
        // exgl_...
    } else { // copy the widget's contents to the canvas.
        gl.set_source_surface(&wgtres->canvas->fbo, rc.x, rc.y);
        gl.paint();
    }
    gl.restoreDraw();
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
