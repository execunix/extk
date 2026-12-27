/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __render_alloc_h__
#define __render_alloc_h__
#include <cstdlib>
// This executable exports these symbols to the dynamically linked libraries too.
// Only used in the separate allocation audit on glibc Linux.
extern "C" {
void* __libc_malloc(size_t);
void* __libc_calloc(size_t, size_t);
void* __libc_realloc(void*, size_t);
void __libc_free(void*);
static thread_local bool counting;
static thread_local size_t allocations, releases, bytes;
static void record(size_t n) {
    if (counting) {
        ++allocations;
        bytes += n;
    }
}
void* malloc(size_t n) noexcept { record(n); return __libc_malloc(n); }
void* calloc(size_t n, size_t s) noexcept { record(n * s); return __libc_calloc(n, s); }
void* realloc(void* p, size_t n) noexcept { record(n); return __libc_realloc(p, n); }
void free(void* p) noexcept {
    if (counting && p) ++releases;
    __libc_free(p);
}
}

#endif//__render_alloc_h__
