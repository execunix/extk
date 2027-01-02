/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exgl_h__
#define __exgl_h__

// Public entry point for EXGL clients outside this directory.
#include "exgltypes.h"
#include "exglctx.h"
#include "exglsurface.h"
#include "exglfont.h"
#include "exglbitmap.h"
#include "exglblend.h"
#include "exglpack.h"
#include "exglpresent.h"

const char* exglStatusToString(ExglStatus status) noexcept;

// Direct ARGB32 operations in image coordinates. An empty box selects the
// whole image for one color or the border, and only the outside color for two.
// Fill returns false if the destination is invalid or no pixels are written.
bool exglBitmapFill(ExImage& dst, const ExBox& box, uint32 value,
                    ExglFillMode mode = ExglFillMode::Replace) noexcept;
bool exglBitmapFill(ExImage& dst, const ExBox& box, uint32 inside, uint32 outside,
                    ExglFillMode mode = ExglFillMode::Replace) noexcept;
void exglBitmapDrawBox(ExImage& dst, const ExBox& box, uint32 argb) noexcept;
// Copy from a disjoint source buffer. Clip source and destination together.
void exglBitmapBlit(ExImage& dst, const ExRect& area, const ExImage& src,
                    const ExPoint& from = {0, 0}, ExglBlitMode mode = ExglBlitMode::Copy) noexcept;

// Draw one RGB line without changing the current point. The rectangle
// selects the baseline origin and does not add a clip.
void exDrawText(ExglCtx& gl, const char* text, const ExglColor& color, const ExglPoint& point);
void exDrawText(ExglCtx& gl, const char* text, const ExglColor& color, const ExglRect& box, uint32 flags = 0U);

#endif//__exgl_h__
