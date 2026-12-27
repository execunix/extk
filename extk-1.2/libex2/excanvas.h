/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __excanvas_h__
#define __excanvas_h__

#include "exobject.h"
#include "exregion.h"
#include "exgdiobj.h"
#include "eximage.h"
#include "excairo.h"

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
    ExMemDC*    dc; // tbd
#endif
#ifdef EX_RENDER_EXGL
    ExGlContext base;
    int32 reservedHeight = 0; // pitch remains fixed across logical resizes
#endif
    cr_t*       cr;
    mutable cr_font_extents_t fe;
    // tbd - protect with window->mutex
    //static cr_font_face_t* crf[8];
public:
    ~ExCanvas() noexcept override;
    explicit ExCanvas() noexcept;
public:
    bool init(ExWidget* widget);
    bool init(int32 w, int32 h);
    bool resize(int32 w, int32 h);
    virtual void deleteMemGC();
    virtual bool createMemGC(int32 width, int32 height); // sample
public:
    Ex_DECLARE_TYPEINFO(ExCanvas, ExObject);
};

inline ExCairo::operator cr_t* () const noexcept {
    return cr();
}

inline cr_t* ExCairo::cr() const noexcept {
#ifdef EX_RENDER_EXGL
    return &local;
#else
    return canvas->cr;
#endif
}

#ifdef WIN32
class ExCairoCanvas : public ExCanvas {
protected:
    // tbd
public:
    void* begin(const ExRegion*) { return nullptr; }
    void* end() { return nullptr; }
    // tbd
    Ex_DECLARE_TYPEINFO(ExCairoCanvas, ExCanvas);
};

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
    cr_t*    crBuf[3];
public:
    ~ExTripleCanvas() noexcept override;
    explicit ExTripleCanvas();
public:
    // tbd
};

HRGN ExRegionToGdi(HDC hdc, const ExRegion* srcrgn);
#endif

#endif//__excanvas_h__
