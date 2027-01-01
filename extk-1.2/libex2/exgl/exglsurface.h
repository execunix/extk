/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglsurface_h__
#define __exglsurface_h__

#include "exgltypes.h"

// Each factory returns one reference. createForData borrows the pixels
// until the last reference is released. Other ExImage objects stay borrowed.
class ExglSurface final {
    ExglSurface() = delete;
public:
    static ExImage* create(ExglFormat format, int width, int height);
    static ExImage* createForData(uint8* data, ExglFormat format, int width, int height, int stride);
    static int strideForWidth(ExglFormat format, int width) noexcept;
    static ExglStatus status(const ExImage* surface) noexcept;
    static ExImage* retain(ExImage* surface) noexcept;
    static void release(ExImage* surface) noexcept;
    // After a direct pixel write, discard the cached alpha classification.
    static void markDirty(ExImage* surface) noexcept;
};

#endif//__exglsurface_h__
