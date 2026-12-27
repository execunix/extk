/* Ex Library.
   Copyright (C) 2001-2006 C.H Park <execunix@gmail.com>

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#ifndef __exmacro_h__
#define __exmacro_h__

#define WIN32_LEAN_AND_MEAN
#ifdef _WIN32_WCE
#define WINVER _WIN32_WCE
#include <ceconfig.h>
#endif

#include <windows.h>
//#include <stddef.h>
//#include <stdio.h>

#define Ex_STRINGIFY_ARG(contents)      #contents
#define Ex_STRINGIFY(macro_or_string)   Ex_STRINGIFY_ARG(macro_or_string)

#define Ex_WCSTR_ARG(contents)          L##contents
#define Ex_WCSTR(macro_or_string)       Ex_WCSTR_ARG(macro_or_string)

#define Ex_PASTE_ARGS(identifier1,identifier2)  identifier1 ## identifier2
#define Ex_PASTE_DEFS(identifier1,identifier2)  Ex_PASTE_ARGS(identifier1, identifier2)

#if defined(__GNUC__)
# define __func__       ((const char*)(__PRETTY_FUNCTION__))
# define __funcw__      ((const wchar*)(__PRETTY_FUNCTIONW__))
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 19901L
# define __func__       ((const char*)(__func__))
# define __funcw__      ((const wchar*)Ex_WCSTR(__func__))
#else
# define __func__       ((const char*)(__FUNCTION__))
# define __funcw__      ((const wchar*)Ex_WCSTR(__FUNCTION__))
#endif

/* Provide a string identifying the current code position */
#if defined(__GNUC__) && (__GNUC__ < 3) && !defined(__cplusplus)
# define Ex_STRLOC      __FILE__ ":" Ex_STRINGIFY(__LINE__) ":" __PRETTY_FUNCTION__ "()"
# define Ex_WCSLOC      Ex_WCSTR(__FILE__) L":" Ex_WCSTR(__LINE__) L":" __PRETTY_FUNCTIONW__ L"()"
#else
# define Ex_STRLOC      __FILE__ ":" Ex_STRINGIFY(__LINE__)
# define Ex_WCSLOC      Ex_WCSTR(__FILE__) L":" Ex_WCSTR(__LINE__)
#endif

#ifndef NULL
#ifdef __cplusplus
#define NULL (0L)
#else//!__cplusplus
#define NULL ((void*)0)
#endif//__cplusplus
#endif

#ifndef Bool
#define Bool int
#endif

#ifndef False
#define False (0)
#endif

#ifndef True
#define True (!False)
#endif

#undef  ABS
#define ABS(a)                  (((a) < 0) ? -(a) : (a))

#undef  MAX
#define MAX(a, b)               (((a) > (b)) ? (a) : (b))

#undef  MIN
#define MIN(a, b)               (((a) < (b)) ? (a) : (b))

#undef  CLAMP
#define CLAMP(x, low, high)     (((x) > (high)) ? (high) : (((x) < (low)) ? (low) : (x)))

#define Ex_PTR_TO_SIZE(p)                   ((size_t)(p))
#define Ex_SIZE_TO_PTR(s)                   ((void*)(size_t)(s))
#define Ex_NUM_ELEMENTS(a)                  (sizeof(a)/sizeof((a)[0]))
#define Ex_STRUCT_OFFSET(type, member)      ((long)((char*)&((type*)0)->member))
#define Ex_STRUCT_MEMBER_P(ptr, offset)     ((void*)((char*)(ptr) + (long)(offset)))
#define Ex_STRUCT_MEMBER(member_type, p, o) (*(member_type*)Ex_STRUCT_MEMBER_P((p), (o)))

#endif//__exmacro_h__
