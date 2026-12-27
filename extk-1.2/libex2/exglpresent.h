/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exglpresent_h__
#define __exglpresent_h__

#ifdef EX_RENDER_EXGL
#include "exscreen.h"

// Caller-owned, disjoint, premultiplied ARGB32 buffers. Pitches are in bytes.
class ExGlPresenter {
    ExScreenTransform screen;
    ExPoint offset{0};
    uint32* target = nullptr;
    int32 pitch = 0;
public:
    // X11 rotates an untransposed viewport about its center. A physical
    // panel uses the full transposed logical viewport on quarter turns.
    bool bind(uint8* bits, int32 w, int32 h, int32 bpl, int32 degrees,
              bool centered = false) noexcept;
    // Composite the damaged source area and return the physical update box.
    ExBox present(const uint8* bits, int32 w, int32 h, int32 bpl, ExBox damage) const noexcept;
};
#endif

#endif//__exglpresent_h__
