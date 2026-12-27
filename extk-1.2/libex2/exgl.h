/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exgl_h__
#define __exgl_h__
#include "exgeomet.h"

// CPU renderer for the appdemo drawing subset. Geometry is expressed in
// window coordinates. Damage boxes are borrowed until the draw returns.
struct ExGlGradient {
    double x, y, dx, dy;
    struct Stop { double r, g, b, a; } stops[2];
};

struct ExGlContext {
    const ExImage* target = nullptr;
    const ExRegion* damage = nullptr;
    int ox = 0, oy = 0;
    uint32 color = 0xff000000U;
    bool clear = false;
    const ExImage* image = nullptr;
    double imageX = 0., imageY = 0.;
    ExGlGradient gradient;
    bool linear = false;
    struct Vertex { double x, y; };
    static constexpr int PathCapacity = 16;
    Vertex path[PathCapacity];
    int count = 0;
    bool closed = false;
    bool overflow = false;
    double lineWidth = 1.;
    struct ExGlFontFace* font = nullptr;
    double fontSize = 0.;
};

// The caller promises to keep the image immutable until ExImage::clear().
void exglMarkReadOnly(ExImage& src) noexcept;
void exglText(ExGlContext*, const char* utf8, double x, double baseline);

#endif//__exgl_h__
