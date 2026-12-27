/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exdebug.h"
#include "exiconv.h"
#include "exwatch.h"
#include <stdio.h>
#include <errno.h>

#ifdef WIN32
#define swprintf _snwprintf
#define vswprintf _vsnwprintf
#endif

static int32
dprint_appinfo(char* const mbs, const int32 len)
{
#if 1
    char buf[32];
    const ExThread* const self = ExThread::getTlsSelf();
    const char* name = (self != nullptr) ? self->name : nullptr;
    if (name == nullptr) {
        uint32 tid;
        #ifdef __linux__
        tid = (uint32)pthread_self();
        #else
        tid = (uint32)GetCurrentThreadId();
        #endif // __linux__
        (void)snprintf(&buf[0], 32UL, "%03u", static_cast<uint32>(tid % 1000UL));
        name = buf;
    }
    const int64 tick = ExGetTickCount() - ExWatch::tickAppLaunch;
    return snprintf(mbs, static_cast<size_t>(len), "[%04" PRId64 ".%06" PRId64 ":%s] ",
                    tick / 1000000L, tick % 1000000L, name);
#else
    return snprintf(mbs, len, "%s", "[*] ");
#endif
}

static int32
dprint_handler(const int32 lvl, const char* mbs)
{
#ifdef WIN32
    wchar_t text[1024];
    if (mbs2wcs(text, 1024, mbs, -1, dprint_charset))
        OutputDebugStringW(text);
#else
    #if 0
    printf("%s", mbs);
    #else
    dprintf(STDOUT_FILENO/*stdout*/, "%s", mbs); // tbd
    #endif
#endif
    return 0;
}

int32 dprint_charset = CP_UTF8;
std::atomic<int32> dprint_verbose{999};
int32 (*ex_dprint_appinfo)(char* const mbs, const int32 len) = &dprint_appinfo;
int32 (*ex_dprint_handler)(const int32 lvl, const char* mbs) = &dprint_handler;

// vsnprintf reports the required length. Drop any incomplete UTF-8 suffix.
static int32 finishMessage(char* text, int32 required, int32 capacity)
{
    int32 length = std::clamp(required, 0, capacity - 1);
    if (required >= capacity && dprint_charset == CP_UTF8 && length) {
        int32 first = length - 1;
        while (first > 0 && (text[first] & 0xc0) == 0x80)
            --first;
        const auto lead = static_cast<unsigned char>(text[first]);
        const int count = lead < 0xc0 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 : 4;
        if (length - first < count)
            length = first;
    }
    text[length] = 0;
    return length;
}

int32 debug_vprintf(int32 lvl, const wchar* fmt, va_list arg)
{
    int32 r = 0, n;
    char mbs[1024];
    wchar wcs[1024];

    if (dprint_verbose.load(std::memory_order_relaxed) < (lvl < 0 ? -lvl : lvl)) {
        return r;
    }
    if (lvl > 0) {
        r = std::clamp(ex_dprint_appinfo(mbs, 64), 0, 63);
    }
    n = vswprintf(wcs, 1020, fmt, arg);
    n = std::clamp(n, 0, 1019);
    wcs[n] = 0;

    n = wcs2mbs(mbs + r, 1020 - r, wcs, n, dprint_charset);
    n += r;

    r = ex_dprint_handler(lvl, mbs);
    if (r < 0) {
        return r;
    }
    return n;
}

int32 debug_vprintf(int32 lvl, const char* fmt, va_list arg)
{
    int32 r = 0, n;
    char mbs[1024];

    if (dprint_verbose.load(std::memory_order_relaxed) < (lvl < 0 ? -lvl : lvl)) {
        return r;
    }
    if (lvl > 0) {
        r = std::clamp(ex_dprint_appinfo(mbs, 64), 0, 63);
    }
    n = vsnprintf(mbs + r, 1020 - r, fmt, arg);
    n = r + finishMessage(mbs + r, n, 1020 - r);

    r = ex_dprint_handler(lvl, mbs);
    if (r < 0) {
        return r;
    }
    return n;
}

void debug_print(int32 lvl, const wchar* fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    debug_vprintf(lvl, fmt, arg);
    va_end(arg);
}

void debug_print(int32 lvl, const char* fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    debug_vprintf(lvl, fmt, arg);
    va_end(arg);
}

void debug_print(const wchar* fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    debug_vprintf(1, fmt, arg);
    va_end(arg);
}

void debug_print(const char* fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    debug_vprintf(1, fmt, arg);
    va_end(arg);
}

#ifdef _WIN32_WCE
static int32 _err_no_int = 0;
_CRTIMP extern int32* __cdecl _errno(void)
{
    return &_err_no_int;
}

errno_t __cdecl _set_errno(__in int32 _Value)
{
    int32 _no = _err_no_int;
    _err_no_int = _Value;
    return _no;
}

errno_t __cdecl _get_errno(__out int32* _Value)
{
    *_Value = _err_no_int;
    return _err_no_int;
}

const char* strerror(int32 errval)
{ // tbd
    return "syserr";
}

const wchar* _wcserror(int32 errval)
{ // tbd
    return L"syserr";
}
#endif // _WIN32_WCE

static int32
error_handler(const char* mbs)
{
    dprint1("err: %s", mbs);
#ifdef WIN32
    //DebugBreak();
#endif
    return 0;
}

int32 (*ex_error_handler)(const char* mbs) = &error_handler;

int32 exerror(const wchar* fmt, ...)
{
    int32 r, n;
    char mbs[1024];
    wchar wcs[1024];
    va_list arg;

    va_start(arg, fmt);
    n = vswprintf(wcs, 1020, fmt, arg);
    n = std::clamp(n, 0, 1019);
    wcs[n] = 0;

    n = wcs2mbs(mbs, 1020, wcs, n, dprint_charset);

    r = ex_error_handler(mbs);
    va_end(arg);
    return r;
}

int32 exerror(const char* fmt, ...)
{
    int32 r, n;
    char mbs[1024];
    va_list arg;

    va_start(arg, fmt);
    n = vsnprintf(mbs, 1020, fmt, arg);
    (void)finishMessage(mbs, n, 1020);

    r = ex_error_handler(mbs);
    va_end(arg);
    return r;
}

const char* exstrerr()
{
    return strerror(errno);
}
