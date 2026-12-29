/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __watch_alloc_h__
#define __watch_alloc_h__

// Include once in a single translation unit per test executable.
// Build with -DCOUNT_ALLOC -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free.
#include <atomic>
#include <cstdlib>
#include <new>
#include <stddef.h>
#ifdef WIN32
#include <malloc.h>
#endif

#ifdef COUNT_ALLOC
// This executable is separate from the timing executable. Linker wrapping
// only sees calls in the executable and the linked static library.
namespace watch_alloc {
static std::atomic<bool> measuring{false};
static std::atomic<size_t> requests{0}, releases{0}, requestedBytes{0};
inline void start() {
    requests = releases = requestedBytes = 0;
    measuring = true;
}

inline void stop() {
    measuring = false;
}

inline void record(size_t n) {
    if (measuring) {
        ++requests;
        requestedBytes += n;
    }
}
} // namespace watch_alloc

extern "C" {
void* __real_malloc(size_t);
void* __real_calloc(size_t, size_t);
void* __real_realloc(void*, size_t);
void __real_free(void*);
void* __wrap_malloc(size_t n) {
    watch_alloc::record(n);
    return __real_malloc(n);
}
void* __wrap_calloc(size_t n, size_t s) {
    watch_alloc::record(n * s);
    return __real_calloc(n, s);
}
void* __wrap_realloc(void* p, size_t n) {
    watch_alloc::record(n);
    return __real_realloc(p, n);
}
void __wrap_free(void* p) {
    if (p && watch_alloc::measuring) ++watch_alloc::releases;
    __real_free(p);
}
}

void* operator new(size_t n) {
    if (void* p = __wrap_malloc(n ? n : 1U)) return p;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    throw std::bad_alloc();
#else
    std::abort();
#endif
}
void* operator new[](size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { __wrap_free(p); }
void operator delete(void* p, size_t) noexcept { __wrap_free(p); }
void operator delete[](void* p) noexcept { __wrap_free(p); }
void operator delete[](void* p, size_t) noexcept { __wrap_free(p); }

void* operator new(size_t n, const std::nothrow_t&) noexcept { return __wrap_malloc(n ? n : 1U); }
void* operator new[](size_t n, const std::nothrow_t& tag) noexcept { return ::operator new(n, tag); }
void operator delete(void* p, const std::nothrow_t&) noexcept { __wrap_free(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { __wrap_free(p); }

#if defined(__cpp_aligned_new)
void* operator new(size_t n, std::align_val_t alignment, const std::nothrow_t&) noexcept {
    watch_alloc::record(n);
    const auto a = static_cast<size_t>(alignment);
#ifdef WIN32
    return _aligned_malloc(n ? n : 1U, a);
#else
    void* p = nullptr;
    return posix_memalign(&p, a < sizeof(p) ? sizeof(p) : a, n ? n : 1U) ? nullptr : p;
#endif
}
void* operator new[](size_t n, std::align_val_t alignment, const std::nothrow_t& tag) noexcept {
    return ::operator new(n, alignment, tag);
}
void* operator new(size_t n, std::align_val_t alignment) {
    if (void* p = ::operator new(n, alignment, std::nothrow)) return p;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    throw std::bad_alloc();
#else
    std::abort();
#endif
}
void* operator new[](size_t n, std::align_val_t a) { return ::operator new(n, a); }
void operator delete(void* p, std::align_val_t) noexcept {
#ifdef WIN32
    if (p && watch_alloc::measuring) ++watch_alloc::releases;
    _aligned_free(p);
#else
    __wrap_free(p);
#endif
}
void operator delete[](void* p, std::align_val_t a) noexcept { ::operator delete(p, a); }
void operator delete(void* p, size_t, std::align_val_t a) noexcept { ::operator delete(p, a); }
void operator delete[](void* p, size_t, std::align_val_t a) noexcept { ::operator delete(p, a); }
void operator delete(void* p, std::align_val_t a, const std::nothrow_t&) noexcept { ::operator delete(p, a); }
void operator delete[](void* p, std::align_val_t a, const std::nothrow_t&) noexcept { ::operator delete(p, a); }
#endif // __cpp_aligned_new
#endif // COUNT_ALLOC

#endif//__watch_alloc_h__
