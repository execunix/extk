/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "excanvas.h"
#include <new>
#include "exwindow.h"
#include "exapp.h"

// class ExCanvas
//
ExCanvas::~ExCanvas() noexcept {
    deleteMemGC();
}

ExCanvas::ExCanvas() noexcept
    : ExObject()
    , origin(0)
    , update()
    , opaque()
    , copyRgn()
    , gc()
    , cr(nullptr) {
    memset(&fe, 0, sizeof(fe));
}

bool ExCanvas::init(ExWidget* widget) {
    const ExSize sz = (widget != nullptr) ? widget->area.u.sz : ExApp::smSize;
    return init(sz.w, sz.h);
}

bool ExCanvas::init(int32 w, int32 h) {
    return createMemGC(w, h);
}

bool ExCanvas::init(int32 w, int32 h, ExImage::Buffer buffer) {
    if (cr || !gc.init(w, h, Ex_IMAGE_DIRECT_8888, buffer)) return false;
    return createContext();
}

bool ExCanvas::ensureSize(int32 w, int32 h) {
    if (resize(w, h)) return true;
    if ((gc.flags & Ex_ShmemBits) || w <= 0 || h <= 0 || origin.x > INT32_MAX - w ||
        origin.y > INT32_MAX - h || w > INT32_MAX / 4 / h) return false;
    // A failed allocation must leave the layer eligible for a retry.
    deleteMemGC();
    if (!createMemGC(w, h)) return false;
    update.setRect(ExBox(origin.x, origin.y, origin.x + w, origin.y + h));
    return true;
}

bool ExCanvas::resize(int32 w, int32 h) {
    if (!cr || w <= 0 || h <= 0 || w > reservedWidth || h > reservedHeight ||
        origin.x > INT32_MAX - w || origin.y > INT32_MAX - h)
        return false;
    exgl_surface_mark_dirty(gc.crs);
    gc.width = w;
    gc.height = h;
    update.setRect(ExBox(origin.x, origin.y, origin.x + w, origin.y + h));
    return true;
}

void ExCanvas::deleteMemGC() {
    cr = nullptr;
    gc.clear();
    reservedWidth = reservedHeight = 0;
}

bool ExCanvas::createMemGC(int32 width, int32 height) {
    deleteMemGC();
    if (width <= 0 || height <= 0 || width > (INT32_MAX-31)/32 ||
        width > INT32_MAX/4/height) return false;
    if (!gc.init(width, height, Ex_IMAGE_DIRECT_8888)) {
        dprint1("%s(%d,%d) %s\n", _func_, width, height, "ExImage::create fail");
        return false;
    }
    return createContext();
}

bool ExCanvas::createContext() {
    gc.crs = &gc;
    base.~ExglCtx();
    new (&base) ExglCtx;
    cr = &base;
    cr->target = &gc;
    if (!(gc.flags & Ex_ShmemBits)) memset(gc.bits, 0, gc.getBitsSize());
    reservedWidth = gc.width;
    reservedHeight = gc.height;
    const ExBox full(0, 0, gc.width, gc.height);
    if (gc.flags & Ex_ShmemBits) update.setRect(full);
    else update.combine(full);
    return true;
}

#ifdef WIN32
ExTripleCanvas::~ExTripleCanvas() noexcept {
}

ExTripleCanvas::ExTripleCanvas()
    : ExCanvas() {
    gcBuf[0] = gcBuf[1] = gcBuf[2] = NULL;
    crBuf[0] = crBuf[1] = crBuf[2] = NULL;
}

HRGN
ExRegionToGdi(HDC hdc, const ExRegion* srcrgn)
{
    if (srcrgn->empty())
        return NULL;
#if 1
    RECT r;
    r.left = srcrgn->extent.l;
    r.top = srcrgn->extent.t;
    r.right = srcrgn->extent.r;
    r.bottom = srcrgn->extent.b;
    HRGN hrgn = CreateRectRgnIndirect(&r);
#else
    RECT r;
    r.left = srcrgn->boxes[0].l;
    r.top = srcrgn->boxes[0].t;
    r.right = srcrgn->boxes[0].r;
    r.bottom = srcrgn->boxes[0].b;
    HRGN hrgn = CreateRectRgnIndirect(&r);
    for (int32 i = 1; i < srcrgn->n_boxes; i++) {
        r.left = srcrgn->boxes[i].l;
        r.top = srcrgn->boxes[i].t;
        r.right = srcrgn->boxes[i].r;
        r.bottom = srcrgn->boxes[i].b;
        HRGN tmp_rgn = CreateRectRgnIndirect(&r);
        CombineRgn(hrgn, hrgn, tmp_rgn, RGN_OR);
        DeleteObject(tmp_rgn);
    }
#endif
    SelectClipRgn(hdc, hrgn);
    return hrgn;
}
#endif // WIN32
