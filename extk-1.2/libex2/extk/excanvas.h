/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __excanvas_h__
#define __excanvas_h__

#include "exobject.h"
#include "exregion.h"
#include "exgdiobj.h"
#include "eximage.h"
#include "exglctx.h"
#include "exglapi.h"

struct ExAppGdc;

// class ExCanvas
//
class ExCanvas : public ExObject {
public:
    ExPoint     origin;     // origin point to translate
    ExRegion    update;     // update region
    ExRegion    opaque;     // opaque region
    ExRegion    copyRgn;    // OwnGC pixels visible on the parent canvas
    ExImage     gc;
#ifdef WIN32
    ExMemDC*    memDC = nullptr; // tbd
#endif
    ExglCtx base;
    int32 reservedHeight = 0; // pitch remains fixed across logical resizes
    int32 reservedWidth = 0;  // row padding is never part of the image
    exgl_t* cr;
    mutable exgl_font_extents_t fe;
    // App-defined and app-owned. Reacquire gc.bits and gc.bpl on each draw.
    ExAppGdc* dc = nullptr;
    // tbd - protect with window->mutex

public:
    ~ExCanvas() noexcept override;
    explicit ExCanvas() noexcept;
public:
    // A failed frame may have partially modified the backing pixels.
    bool frameFailed() const noexcept { return retryDelay != 0; }
    bool init(ExWidget* widget);
    bool init(int32 w, int32 h);
    // Bind an empty canvas to its maximum extent. The owner keeps the
    // borrowed pixels and stride stable until deleteMemGC() or destruction.
    bool init(int32 w, int32 h, ExImage::Buffer buffer);
    bool resize(int32 w, int32 h);
    // Unlike resize(), an owned buffer can be allocated or replaced.
    bool ensureSize(int32 w, int32 h);
    virtual void deleteMemGC();
    virtual bool createMemGC(int32 width, int32 height); // sample
public:
    Ex_DECLARE_TYPEINFO(ExCanvas, ExObject);
private:
    friend struct ExRender;
    friend class ExWatch;
    int64 retryDelay = 0; // microseconds, bounded even for a permanently complex scene
    bool createContext();
};

#ifdef WIN32
class ExImageCanvas : public ExCanvas {
protected:
    // tbd
public:
    void* begin(const ExRegion*) { return nullptr; }
    void* end() { return nullptr; }
    // tbd
    Ex_DECLARE_TYPEINFO(ExImageCanvas, ExCanvas);
};

class ExGdiCanvas : public ExCanvas {
protected:
public:
    void* begin(const ExRegion*) { return nullptr; }
    void* end() { return nullptr; }
    // tbd
    Ex_DECLARE_TYPEINFO(ExGdiCanvas, ExCanvas);
};

// for thread model
//
class ExTripleCanvas : public ExCanvas {
protected:
    ExImage* gcBuf[3];
    decltype(cr) crBuf[3];
public:
    ~ExTripleCanvas() noexcept override;
    explicit ExTripleCanvas();
public:
    // tbd
};

HRGN ExRegionToGdi(HDC hdc, const ExRegion* srcrgn);
#endif

#endif//__excanvas_h__
