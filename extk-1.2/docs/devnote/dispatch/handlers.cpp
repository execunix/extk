/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "bench.h"

template <unsigned I>
__attribute__((noinline)) uint32 Receiver::hit(ExWidget*, ExCbInfo* info) {
    sum += I + 1U + info->subtype;
    return Ex_Continue;
}

const Member targets[Count] = {
#define EACH(i) &Receiver::hit<i>,
#include "ids.inc"
#undef EACH
};

uint32 callBound(ExCallback& cb, ExWidget* widget, ExCbInfo* info) {
    return cb(widget, info);
}
