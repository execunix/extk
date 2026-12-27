/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __ex_h__
#define __ex_h__

#ifdef EX_CORE_ONLY
#include "excore.h"
#else
#include "exapp.h"
#include "excairo.h"
#include "exdebug.h"
#include "exevent.h"
#include "exfocus.h"
#include "exgeomet.h"
#include "exiconv.h"
#include "eximage.h"
//#include "exinput.h"
//#include "exlabel.h"
#include "exlink.h"
//#include "exlist.h"
#include "exmemory.h"
#include "exmessage.h"
#include "exobject.h"
#include "exoverlap.h"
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

#endif//__ex_h__
