/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exlabel_p_h__
#define __exlabel_p_h__

#include "excore.h"

inline void exSetLabelFont(Exgl& cr, double size)
{
    cr.set_font(ExRes::get().font(""), size);
}


#endif//__exlabel_p_h__
