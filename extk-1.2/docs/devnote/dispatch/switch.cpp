/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "bench.h"

uint32 Router::ROUTE(ExWidget* widget, ExCbInfo* info) {
    switch (info->type) {
#ifdef BOUND
#define EACH(i) case Ex_CbUser + (i): return callBound(slots[i], widget, info);
#else
#define EACH(i) case Ex_CbUser + (i) * STEP: return objects[i].hit<i>(widget, info);
#endif
#include "ids.inc"
#undef EACH
    default:
        return Ex_Continue;
    }
}
