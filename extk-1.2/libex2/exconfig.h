/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exconfig_h__
#define __exconfig_h__

#ifndef __cplusplus
#error FrameWork of the Widget requires C++ compilation (use a *.cpp suffix)
#endif

#if defined(__LP64__) || defined(__aarch64__) || defined(__x86_64__) || defined(_M_X64) || defined(_WIN64)
#define EX2CONF_64BIT 1
#else
#define EX2CONF_64BIT 0
#endif

#define OSAL_LINUX
#define OSAL_WIN32

#if defined(_MSC_VER)
#define _CRT_NON_CONFORMING_SWPRINTFS
#define _CRT_NONSTDC_NO_DEPRECATE
#define _CRT_SECURE_NO_DEPRECATE
#endif

#define WIN32_LEAN_AND_MEAN
#ifdef _WIN32_WCE
#define WINVER _WIN32_WCE
#include <ceconfig.h>
#endif

#ifdef WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <stddef.h>
#include <malloc.h>
#include <memory.h>
#include <float.h>
#endif
#ifdef __linux__
#include <unistd.h>
#endif
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <signal.h>
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <wchar.h>
#ifdef __linux__
#include <math.h>
#include <time.h>
#include <sys/time.h>
#endif
#include <inttypes.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <type_traits>
#include <algorithm>

#ifndef STDCALL
#if defined(_MSC_VER)
#define STDCALL __stdcall
#else //  __GNUC__
#define STDCALL //__attribute__((stdcall)) /* ignored by modern gcc*/
#endif
#endif /* STDCALL */

#if defined(_MSC_VER) || defined(STDCPP_EABI) // MSC, ARM-GCC(AAPCS)
#define EX2CONF_DISABLE_STDCALL 0
#else // AMD64-GCC for Linux (System V ABI)
#define EX2CONF_DISABLE_STDCALL 1
#endif

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_MSC_VER)
typedef             char int8;
typedef            short int16;
typedef              int int32;
typedef          __int64 int64;

typedef   signed    char sint8;
typedef   signed   short sint16;
typedef   signed     int sint32;
typedef   signed __int64 sint64;

typedef unsigned    char uint8;
typedef unsigned   short uint16;
typedef unsigned     int uint32;
typedef unsigned __int64 uint64;
#else
typedef           int8_t int8;
typedef          int16_t int16;
typedef          int32_t int32;
typedef          int64_t int64;

typedef           int8_t sint8;
typedef          int16_t sint16;
typedef          int32_t sint32;
typedef          int64_t sint64;

typedef          uint8_t uint8;
typedef         uint16_t uint16;
typedef         uint32_t uint32;
typedef         uint64_t uint64;
#endif

#ifdef WIN32
typedef unsigned    char uchar;
typedef unsigned   short ushort;
typedef unsigned    long ulong;
typedef unsigned     int uint;
#if defined(_MSC_VER)
typedef   signed __int64 ssize_t;
#endif
#endif

typedef            float float32_t;
typedef        float32_t float32;
typedef           double float64_t;
typedef        float64_t float64;
typedef      long double float64x_t;
typedef       float64x_t float64x;
#if defined(__GNUC__) && (__GNUC__ >= 5) && defined(__FLOAT128__)
typedef       __float128 float128_t;
typedef       float128_t float128;
#endif

#ifdef WIN32
typedef          wchar_t ucs2_t;
typedef         uint32_t ucs4_t;
#else
typedef         uint16_t ucs2_t;
typedef          wchar_t ucs4_t;
#endif
typedef          wchar_t wchar;

#include "excompat.h"

#ifdef __cplusplus
}
#endif

#ifdef _DEBUG
#ifndef DEBUG
#define DEBUG 1
#endif
#else
#ifdef _DISABLE_STD_ASSERTION
#define NDEBUG 1
#endif
#endif

#endif//__exconfig_h__
