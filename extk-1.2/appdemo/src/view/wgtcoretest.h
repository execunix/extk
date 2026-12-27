/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __wgtcoretest_h__
#define __wgtcoretest_h__

#include <ex2.h>
#include "corereport.h"
#include "coretest.h"

class WgtCoreTest : public ExWidget {
    CoreTest test;
    CoreReport report;
    ExTimer pollTimer;
    ExWidget dismiss;

    void onWidgetDestroyed() override;
    uint32 onTimer(ExTimer*, ExCbInfo*);
    uint32 onDismiss(ExWidget*, ExCbInfo* cbinfo);
    void onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage);
public:
    bool init();
    void arrange(const ExRect& space);
    void run(ExWindow& window);
    void close();
};

#endif//__wgtcoretest_h__
