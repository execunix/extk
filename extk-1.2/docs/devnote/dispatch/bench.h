/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __bench_h__
#define __bench_h__
#include <extk2.h>
#include <cstdint>

constexpr unsigned Count = 5000;
struct Receiver {
    std::uint64_t sum = 0;
    template <unsigned I> uint32 hit(ExWidget*, ExCbInfo*);
};
using Member = uint32 (Receiver::*)(ExWidget*, ExCbInfo*);
extern const Member targets[Count];

struct Router {
    Receiver* objects;
    ExCallback* slots;
    uint32 dense(ExWidget*, ExCbInfo*);
    uint32 skew(ExWidget*, ExCbInfo*);
    uint32 sparse(ExWidget*, ExCbInfo*);
    uint32 bound(ExWidget*, ExCbInfo*);
};
uint32 callBound(ExCallback&, ExWidget*, ExCbInfo*);
#endif//__bench_h__
