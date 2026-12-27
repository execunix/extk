/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exdebug_h__
#define __exdebug_h__

#include "exconfig.h"
#include "exmacro.h"
#include <stdarg.h>
#include <atomic>
#include <cstdlib>

extern int32 dprint_charset; // CP_UTF8 by default
extern std::atomic<int32> dprint_verbose; // default 999 (0:quiet)
extern int32 (*ex_dprint_appinfo)(char* const mbs, const int32 len); // default "[*] "
extern int32 (*ex_dprint_handler)(const int32 lvl, const char* mbs);

int32 debug_vprintf(int32 lvl, const wchar* fmt, va_list arg);
int32 debug_vprintf(int32 lvl, const char* fmt, va_list arg);

void debug_print(int32 lvl, const wchar* fmt, ...);
void debug_print(int32 lvl, const char* fmt, ...);
void debug_print(const wchar* fmt, ...);
void debug_print(const char* fmt, ...);

#if defined(_MSC_VER) && (_MSC_VER < 1400) // M$ eVC4
#define dprint0 0 && (*(int32(*)(...))0)
#define dprint1 debug_print
#elif defined(__GNUC__)
#define dprint0(...)
#define dprint1      debug_print
#else // std C99
#define dprint0(...) ((void)0)
#define dprint1(...) debug_print(__VA_ARGS__)
#endif

#ifndef DPRINT
#define dprint dprint0
#else
#define dprint dprint1
#endif
// WIN32 : dprint(7, L"%s %S", L"App", "Test");
// LINUX : dprint(7, L"%ls %s", L"App", "Test");

// customizing usage:
// 	#undef dprint1
// 	#define dprint1(...) printf("ExLib@" __VA_ARGS__)

// assertion
#ifndef DEBUG
#define exassert(expr) ( static_cast<bool>(expr) ? void(0) : debug_print(9, \
        "Assertion failed %s:%d (%s)\n", __FILE__, __LINE__, #expr))
#else
#define exassert(expr) ( static_cast<bool>(expr) ? void(0) : debug_print(0, \
        "Assertion failed %s:%d (%s)\n", __FILE__, __LINE__, #expr))
#endif//DEBUG

#if 1 // __cplusplus >= 201103L // assertion c++11
inline void exassert2(bool expr, const char* msg = "internal error") {
    if (expr == false) {
        dprint1("Assertion failed: %s\n", msg);
        #ifdef __linux__
        __builtin_trap();
        #else // WIN32
        DebugBreak();
        #endif // __linux__
        std::abort();
    }
}
#endif

#define exassertstatic(expr) \
        typedef struct { \
            char compile_time_assertion[(expr) ? 1 : -1]; \
        } Ex_PASTE_DEFS(_assert_static_, __LINE__)

/*
 * The purpose of this function is to allow the user to set a breakpoint
 * in error_handler() to generate a stack trace for when the user causes
 * exlib to detect an error.
 */
extern int32 (*ex_error_handler)(const char* mbs);
int32 exerror(const wchar* fmt, ...);
int32 exerror(const char* fmt, ...);

const char* exstrerr();

#endif//__exdebug_h__
