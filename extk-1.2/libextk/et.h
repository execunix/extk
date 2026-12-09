/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __et_h__
#define __et_h__

// libextk - standard widgets, property reflection and UI documents for extk.
//
//   etcore.h     value types, property/class descriptors, registry, resources, theme
//   etwidget.h   EtWidget and the standard widgets
//   etxml.h      XML reader/writer
//   etdoc.h      document model (validation) and runtime loader (EtDoc)
//   etproject.h  a project of Screen documents with declarative dialog links
//   etprojectview.h  runtime for the startup screen and in-window dialogs
//   etcodegen.h  C++ code generation
//   ethost.h     desktop window host (X11 or Win32): display, input, main loop
//   etplat.h     platform services (paths, files, process, app init)

#include "etcore.h"
#include "etwidget.h"
#include "etxml.h"
#include "etdoc.h"
#include "etproject.h"
#include "etprojectview.h"
#include "etcodegen.h"
#include "ethost.h"
#include "etplat.h"

#define ETLIBNAME     "libextk"
#define ETLIBVER      0x20261208

#endif//__et_h__
