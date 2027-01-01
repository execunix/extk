/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "excanvas.h"
#include "exglbitmap.h"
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
    , fbo()
    , graphics(this, nullptr) {
}

static bool validExtent(const ExPoint& origin, int32 w, int32 h) noexcept {
    return w > 0 && h > 0 && origin.x <= INT32_MAX - w && origin.y <= INT32_MAX - h;
}

static bool validAllocation(const ExPoint& origin, int32 w, int32 h) noexcept {
    return validExtent(origin, w, h) && w <= (INT32_MAX - 31) / 32 && w <= INT32_MAX / 4 / h;
}

bool ExCanvas::isReady() const noexcept {
    return reservedWidth && reservedHeight && ExglSource::from(fbo).valid();
}

bool ExCanvas::covers(const ExBox& box) const noexcept {
    return isReady() && box.valid() && box.l >= origin.x && box.t >= origin.y &&
           int64(box.r) - origin.x <= fbo.width && int64(box.b) - origin.y <= fbo.height;
}

bool ExCanvas::init(ExWidget* widget) {
    const ExSize sz = (widget != nullptr) ? widget->area.u.sz : ExApp::smSize;
    return init(sz.w, sz.h);
}

bool ExCanvas::init(int32 w, int32 h) {
    return createMemGC(w, h);
}

bool ExCanvas::init(int32 w, int32 h, ExImage::Buffer buffer) {
    if (drawing() || fbo.bits || !validExtent(origin, w, h) || !fbo.init(w, h, Ex_IMAGE_DIRECT_8888, buffer)) return false;
    initBuffer();
    return true;
}

bool ExCanvas::ensureSize(int32 w, int32 h) {
    if (drawing()) return false;
    if (resize(w, h)) return true;
    if ((fbo.flags & Ex_ShmemBits) || !validAllocation(origin, w, h)) return false;
    // An override can fail before calling the base implementation. Leave the buffer
    // empty in that case so the renderer retries the layer on the next frame.
    if (fbo.bits) deleteMemGC();
    return createMemGC(w, h);
}

bool ExCanvas::resize(int32 w, int32 h) {
    if (drawing() || !isReady() || w > reservedWidth || h > reservedHeight || !validExtent(origin, w, h))
        return false;
    if (w != fbo.width || h != fbo.height) detachAdapter();
    ExglSurface::markDirty(&fbo);
    fbo.width = w;
    fbo.height = h;
    update.setRect(ExBox(origin.x, origin.y, origin.x + w, origin.y + h));
    return true;
}

void ExCanvas::deleteMemGC() {
    if (drawing()) return;
    detachAdapter();
    graphics.reset();
    graphics.target = nullptr;
    fbo.clear();
    reservedWidth = reservedHeight = 0;
}

bool ExCanvas::createMemGC(int32 width, int32 height) {
    if (drawing() || !validAllocation(origin, width, height)) return false;
    // A window switching to full screen must keep its old image on failure.
    // ensureSize() already releases the old storage for disposable layers.
    ExImage next;
    if (!next.init(width, height, Ex_IMAGE_DIRECT_8888)) {
        dprint1("%s(%d,%d) %s\n", _func_, width, height, "ExImage::create fail");
        return false;
    }
    if (fbo.bits) deleteMemGC();
    fbo.type = next.type;
    fbo.bpp = next.bpp;
    fbo.bpl = next.bpl;
    fbo.width = next.width;
    fbo.height = next.height;
    fbo.flags = next.flags;
    fbo.bits = next.bits;
    next.bits = nullptr;
    initBuffer();
    return true;
}

void ExCanvas::initBuffer() {
    graphics.target = &fbo;
    graphics.ox = origin.x;
    graphics.oy = origin.y;
    if (!(fbo.flags & Ex_ShmemBits)) memset(fbo.bits, 0, fbo.getBitsSize());
    reservedWidth = fbo.width;
    reservedHeight = fbo.height;
    update.setRect(ExBox(origin.x, origin.y, origin.x + fbo.width, origin.y + fbo.height));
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
