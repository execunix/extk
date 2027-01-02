/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __demo_gl_h__
#define __demo_gl_h__

#if CONF_CAIRO
#include "../../appcommon/appgl.h"
#else
#include <exgl.h>
#endif

namespace demo2 {
#if CONF_CAIRO
using DemoGl = AppGl;
#else
using DemoGl = ExglCtx;
#endif
} // namespace demo2

#endif//__demo_gl_h__
