/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exlabel_p_h__
#define __exlabel_p_h__

#include "excore.h"

inline bool exSetLabelFont(ExglCtx& gl, const ExRes& resources, double size)
{
    auto* const gff = resources.font("");
    if (!gff) return false;
    gl.set_font(gff, size);
    return true;
}

#endif//__exlabel_p_h__
