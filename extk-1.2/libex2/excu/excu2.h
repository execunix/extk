/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __excu2_h__
#define __excu2_h__

// Include first, or define EX_CORE_ONLY throughout a headless program.
// Link one implementation of ExWatch per executable.
#ifndef EX_CORE_ONLY
#ifdef __exconfig_h__
#error Include excu2.h before other extk headers or define EX_CORE_ONLY
#endif
#define EX_CORE_ONLY
#endif

#include "excallback.h"
#include "exlink.h"
#include "exmemory.h"
#include "exmodule.h"
#include "exobject.h"
#include "exoverlap.h"
#include "explat.h"
#include "exserial.h"
#include "exsocket.h"
#include "exstream.h"
#include "exthread.h"
#include "extimer.h"
#include "extools.h"
#include "exwatch.h"

#endif//__excu2_h__
