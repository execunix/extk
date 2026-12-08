/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exui_h__
#define __exui_h__

// libexui - standard widgets, property reflection and UI documents for extk.
//
//   exuicore.h     value types, property/class descriptors, registry, resources, theme
//   exuiwidget.h   ExUiWidget and the standard widgets
//   exuixml.h      XML reader/writer
//   exuidoc.h      document model (validation) and runtime loader (ExUiDoc)
//   exuicodegen.h  C++ code generation
//   exuihost.h     desktop window host (X11 or Win32): display, input, main loop
//   exuiplat.h     platform services (paths, files, process, app init)

#include "exuicore.h"
#include "exuiwidget.h"
#include "exuixml.h"
#include "exuidoc.h"
#include "exuicodegen.h"
#include "exuihost.h"
#include "exuiplat.h"

#define EXUILIBNAME     "libexui"
#define EXUILIBVER      0x20261208

#endif//__exui_h__
