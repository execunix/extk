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

#ifndef __exerror_h__
#define __exerror_h__

#include <extype.h>
#ifdef _WIN32_WCE
//#include <crtdefs.h>
#else
#include <errno.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32_WCE
/* declare reference to errno */
#ifndef _CRT_ERRNO_DEFINED
#define _CRT_ERRNO_DEFINED
_CRTIMP extern int * __cdecl _errno(void);
#define errno   (*_errno())
errno_t __cdecl _set_errno(__in int _Value);
errno_t __cdecl _get_errno(__out int * _Value);
#endif//_CRT_ERRNO_DEFINED
/* Error Codes */
#define EPERM           1
#define ENOENT          2
#define ESRCH           3
#define EINTR           4
#define EIO             5
#define ENXIO           6
#define E2BIG           7
#define ENOEXEC         8
#define EBADF           9
#define ECHILD          10
#define EAGAIN          11
#define ENOMEM          12
#define EACCES          13
#define EFAULT          14
#define EBUSY           16
#define EEXIST          17
#define EXDEV           18
#define ENODEV          19
#define ENOTDIR         20
#define EISDIR          21
#define ENFILE          23
#define EMFILE          24
#define ENOTTY          25
#define EFBIG           27
#define ENOSPC          28
#define ESPIPE          29
#define EROFS           30
#define EMLINK          31
#define EPIPE           32
#define EDOM            33
#define EDEADLK         36
#define ENAMETOOLONG    38
#define ENOLCK          39
#define ENOSYS          40
#define ENOTEMPTY       41
/* Error codes used in the Secure CRT functions */
#ifndef RC_INVOKED
#if !defined(_SECURECRT_ERRCODE_VALUES_DEFINED)
#define _SECURECRT_ERRCODE_VALUES_DEFINED
#define EINVAL          22
#define ERANGE          34
#define EILSEQ          42
#define STRUNCATE       80
#endif//_SECURECRT_ERRCODE_VALUES_DEFINED
#endif//RC_INVOKED
/* Support EDEADLOCK for compatibiity with older MS-C versions. */
#define EDEADLOCK       EDEADLK
#endif//_WIN32_WCE

#ifdef _WIN32_WCE
const char* strerror(int errval);
const wchar_t* _wcserror(int errval);
#endif//_WIN32_WCE

#ifdef __cplusplus
}
#endif

/*
 * The purpose of this function is to allow the user to set a breakpoint
 * in error_handler() to generate a stack trace for when the user causes
 * ExLib to detect an error.
 */
extern int (*ex_error_handler)(const wchar_t* msg);
int ExError(const wchar_t* fmt, ...);
int ExError(const char* fmt, ...);

#endif//__exerror_h__
