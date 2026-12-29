/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exlabel_p_h__
#define __exlabel_p_h__

#include "excore.h"

inline bool exSetLabelFont(Exgl& cr, const ExRes& resources, double size)
{
    auto* const face = resources.font("");
    if (!face) return false;
    cr.set_font(face, size);
    return true;
}

#endif//__exlabel_p_h__
