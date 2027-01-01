/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exbuilder_h__
#define __exbuilder_h__

// XML widgets, reflection and UI documents. The <Button> tag uses ExXmlButton.
//
//   excore.h     value types, property/class descriptors, registry, resources, theme
//   exbasic.h    ExBasic and the standard widgets
//   exxml.h      XML reader/writer
//   exdoc.h      document model (validation) and runtime loader (ExDoc)
//   exproject.h  file saves and projects of Screen documents with dialog links
//   exprojectview.h  runtime for the startup screen and in-window dialogs
//   excodegen.h  C++ code generation
//   exhost.h     app initialization and desktop host (X11 or Win32)

#include "exux2.h"
#include "exxml.h"
#include "exdoc.h"
#include "exproject.h"
#include "exprojectview.h"
#include "excodegen.h"
#include "exhost.h"

#define EXLIBNAME     "libexux"
#define EXLIBVER      0x20261219

#endif//__exbuilder_h__
