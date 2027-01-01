/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extk2_h__
#define __extk2_h__

#ifdef EX_CORE_ONLY
#include "excu2.h"
#else
#include "exapp.h"
#include "excbfunc.h"
#include "exglctx.h"
#include "exgl.h"
#include "exgltypes.h"
#include "exdebug.h"
#include "exfocus.h"
#include "exgeomet.h"
#include "exiconv.h"
#include "eximage.h"
//#include "exinput.h"
//#include "exlabel.h"
#include "exlink.h"
//#include "exlist.h"
#include "exmemory.h"
#include "exmodule.h"
#include "exmessage.h"
#include "exobject.h"
#include "exoverlap.h"
#include "explat.h"
#include "exregion.h"
#include "exrender.h"
#include "exscreen.h"
//#include "exsearch.h"
#include "exserial.h"
#include "exsocket.h"
#include "exstream.h"
//#include "exstyle.h"
#include "exthread.h"
#include "extimer.h"
#include "extools.h"
#include "exwatch.h"
#include "exwidget.h"
#include "exwindow.h"
#endif // EX_CORE_ONLY

#define EXTK2LIBNAME    "libextk2"
#define EXTK2LIBVER     0x20050101

#endif//__extk2_h__
