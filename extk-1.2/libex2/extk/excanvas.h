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
#include "exgl.h"
#include <exception>
#include <type_traits>

struct ExAppGl;

// class ExCanvas
//
class ExCanvas : public ExObject {
public:
    ExPoint     origin;     // origin point to translate
    ExRegion    update;     // update region
    ExRegion    opaque;     // opaque region
    ExRegion    copyRgn;    // OwnGC pixels visible on the parent canvas
    ExImage     fbo;        // frame buffer with owned or borrowed pixels
#ifdef WIN32
    ExMemDC*    memDC = nullptr; // tbd
#endif

    int32 reservedHeight = 0; // pitch remains fixed across logical resizes
    int32 reservedWidth = 0;  // row padding is never part of the image

    // App-defined and app-owned. Reacquire fbo.bits and fbo.bpl on each draw.
    ExAppGl* dc = nullptr;

public:
    ~ExCanvas() noexcept override;
    explicit ExCanvas() noexcept;

    // Prepare the selected backend explicitly. Accessors only borrow it.
    template<class T> bool prepare() noexcept {
        static_assert(std::is_same_v<T, ExglCtx>, "Unsupported canvas backend");
        return isReady();
    }
    ExglCtx& gc() noexcept { return graphics; }
    template<class T> T& gc() noexcept {
        static_assert(std::is_same_v<T, ExglCtx>, "Unsupported canvas backend");
        return gc();
    }

    bool isReady() const noexcept;
    // The box is in window coordinates, not relative to the pixel buffer.
    bool covers(const ExBox& box) const noexcept;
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
    void initBuffer();

    friend struct ExglCtx;
    friend struct AppGlStorage;
    bool drawFailed = false;
    unsigned adapterDepth = 0;
    bool drawing() const noexcept { return graphics.drawing() || adapterDepth; }
    ExglCtx graphics;
    alignas(void*) unsigned char adapter[(4 + ExglCtx::SaveCapacity) * sizeof(void*)];
    void (*releaseAdapter)(void*) noexcept = nullptr;
    void detachAdapter() noexcept {
        if (releaseAdapter) releaseAdapter(adapter);
        releaseAdapter = nullptr;
    }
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
    ExglCtx* crBuf[3];
public:
    ~ExTripleCanvas() noexcept override;
    explicit ExTripleCanvas();
public:
    // tbd
};

HRGN ExRegionToGdi(HDC hdc, const ExRegion* srcrgn);
#endif

#endif//__excanvas_h__
