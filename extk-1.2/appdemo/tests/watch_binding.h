/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __watch_binding_h__
#define __watch_binding_h__

#include "exwatch.h"
#include "extimer.h"

// Some benchmark revisions have the current watch API but predate ExModule.
#if __has_include(<exmodule.h>)
#include <exmodule.h>
#else
namespace ExModule {
inline constexpr auto init = &ExInitProcess;
inline constexpr auto fini = &ExFiniProcess;
}
#endif

// Compile the same workload against historical headers for comparisons.
// In the current build each binding lives with its receiver through fini().
template <class T, uint32 (T::*Ready)(const epoll_event*)>
class WatchInput {
#if defined(BASELINE) || defined(PREVIOUS)
    T* owner;
public:
    explicit WatchInput(T* p) : owner(p) {}
    bool add(ExWatch& loop, int fd) { return loop.ioAdd(owner, Ready, fd); }
    bool mod(ExWatch& loop, int fd) { return loop.ioMod(owner, Ready, fd, EPOLLIN); }
#else
    ExCallback callback;
    static uint32 invoke(T* p, ExWatch*, const epoll_event* ev) { return (p->*Ready)(ev); }
public:
    explicit WatchInput(T* p) : callback(&invoke, p) {}
    bool add(ExWatch& loop, int fd) { return loop.ioAdd(callback, fd); }
    bool mod(ExWatch& loop, int fd) { return loop.ioMod(callback, fd, EPOLLIN); }
#endif
};

#ifndef BASELINE
template <class T, class P, uint32 (T::*Receive)(const P*)>
struct WatchMessage {
#ifdef PREVIOUS
    ExNotify callback;
    explicit WatchMessage(T* p) : callback(p, Receive) {}
#else
    ExCallback callback;
    static uint32 invoke(T* p, ExWatch*, const P* payload) { return (p->*Receive)(payload); }
    explicit WatchMessage(T* p) : callback(&invoke, p) {}
#endif
};
#endif

#endif//__watch_binding_h__
