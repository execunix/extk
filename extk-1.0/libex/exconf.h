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

#ifndef __exconf_h__
#define __exconf_h__

#ifndef __cplusplus
#error FrameWork of the Widget requires C++ compilation (use a *.cpp suffix)
#endif

#if defined(_MSC_VER)
#if defined(__cplusplus)
//#pragma warning(disable:4075)
//#pragma warning(disable:4390)
//#pragma warning(disable:4786)
#else//!defined(__cplusplus)
#pragma warning(error:4002) /* too many actual parameters for macro */
#pragma warning(error:4003) /* not enough actual parameters for macro */
#pragma warning(1:4010)     /* single-line comment contains line-continuation character */
//#pragma warning(error:4013) /* 'function' undefined; assuming extern returning int */
#pragma warning(1:4016)     /* no function return type; using int as default */
#pragma warning(error:4020) /* too many actual parameters */
#pragma warning(error:4021) /* too few actual parameters */
#pragma warning(error:4027) /* function declared without formal parameter list */
#pragma warning(error:4029) /* declared formal parameter list different from definition */
#pragma warning(error:4033) /* 'function' must return a value */
#pragma warning(error:4035) /* 'function' : no return value */
#pragma warning(error:4045) /* array bounds overflow */
//#pragma warning(error:4047) /* different levels of indirection */
#pragma warning(error:4049) /* terminating line number emission */
#pragma warning(error:4053) /* An expression of type void was used as an operand */
#pragma warning(error:4071) /* no function prototype given */
#pragma warning(disable:4101) /* unreferenced local variable */
#pragma warning(disable:4103)
#pragma warning(error:4150)
#pragma warning(disable:4244) /* No possible loss of data warnings */
#pragma warning(disable:4305) /* No truncation from int to char warnings */
/* work around Microsoft's premature attempt to deprecate the C-Library */
#pragma warning(disable:4996) /* This function or variable may be unsafe. */
#endif//__cplusplus
#endif//_MSC_VER

#define SIZEOF_CHAR      1
#define SIZEOF_SHORT     2
#define SIZEOF_INT       4
#define SIZEOF_LONG      4
#define SIZEOF_SIZE_T    4
#define SIZEOF_VOID_P    4
#define SIZEOF___INT64   8
#ifndef _MSC_VER
#define SIZEOF_LONG_LONG 8
#else  /* _MSC_VER */
#define SIZEOF_LONG_LONG 0
#endif /* _MSC_VER */

#ifndef _MSC_VER
#define HAVE_ISO_VARARGS 1
#define _POSIX_
#endif /* _MSC_VER */

#if defined(_MSC_VER)
#define _CRT_NONSTDC_NO_DEPRECATE
#define _CRT_SECURE_NO_DEPRECATE
#endif

/////////////////////////////////////////////////////////////////////////////
// exlib configuration

#include <exmacro.h>
#include <exposix.h>
#include <exdebug.h>

#include <limits.h>
#include <float.h>

#include <assert.h>
#include <malloc.h>
#include <memory.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include <cairo.h>

#ifdef __cplusplus
extern "C" {
#endif

#include <pixman.h>

#if defined(_MSC_VER)
typedef          __int8  int8_t;
typedef          __int16 int16_t;
typedef          __int32 int32_t;
typedef          __int64 int64_t;

typedef   signed __int8  sint8_t;
typedef   signed __int16 sint16_t;
typedef   signed __int32 sint32_t;
typedef   signed __int64 sint64_t;

typedef unsigned __int8  uint8_t;
typedef unsigned __int16 uint16_t;
typedef unsigned __int32 uint32_t;
typedef unsigned __int64 uint64_t;
#else
typedef             char int8_t;
typedef            short int16_t;
typedef              int int32_t;
typedef          __int64 int64_t;

typedef   signed    char sint8_t;
typedef   signed   short sint16_t;
typedef   signed     int sint32_t;
typedef   signed __int64 sint64_t;

typedef unsigned    char uint8_t;
typedef unsigned   short uint16_t;
typedef unsigned     int uint32_t;
typedef unsigned __int64 uint64_t;
#endif

#if defined(_MSC_VER)
typedef   signed    char  schar_t;
typedef   signed   short sshort_t;
typedef   signed     int   sint_t;
typedef   signed    long  slong_t;

typedef unsigned    char  uchar_t;
typedef unsigned   short ushort_t;
typedef unsigned     int   uint_t;
typedef unsigned    long  ulong_t;
#endif

typedef   signed     int  intptr_t;
typedef unsigned     int uintptr_t;
typedef   signed __int64  intmax_t;
typedef unsigned __int64 uintmax_t;

typedef   signed     int offset32_t;
typedef   signed __int64 offset64_t;
typedef   signed     int ssize32_t;
typedef   signed __int64 ssize64_t;
typedef unsigned     int size32_t;
typedef unsigned __int64 size64_t;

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

typedef unsigned    char uchar;
typedef unsigned   short ushort;
typedef unsigned    long ulong;
typedef unsigned     int uint;

typedef wchar_t         wchar;

#ifndef _MSC_VER
#define Ex_INT64(val)		(val##LL)
#define Ex_UINT64(val)		(val##ULL)
#else
#define Ex_INT64(val)		(val##i64)
#define Ex_UINT64(val)		(val##Ui64)
#endif

#if defined(_WIN64) || defined(_M_X64) || defined(_M_AMD64)
#define Ex_SIZEOF_LONG		4
#define Ex_SIZEOF_SIZE_T	8
#define Ex_SIZEOF_VOID_P	8
#define Ex_MINSSIZE			Ex_MININT64
#define Ex_MAXSSIZE			Ex_MAXINT64
#define Ex_MAXSIZE			Ex_MAXUINT64
#define ssize_t				ssize64_t
#define size_t				size64_t
#else
#define Ex_SIZEOF_LONG		4
#define Ex_SIZEOF_SIZE_T	4
#define Ex_SIZEOF_VOID_P	4
#define Ex_MINSSIZE			Ex_MININT32
#define Ex_MAXSSIZE			Ex_MAXINT32
#define Ex_MAXSIZE			Ex_MAXUINT32
#define ssize_t				ssize32_t
#define size_t				size32_t
#endif

#define Ex_MINOFFSET		Ex_MININT64
#define Ex_MAXOFFSET		Ex_MAXINT64
#define offset_t			offset64_t // wince support 64-bit offset default

#define Ex_PTR_TO_INT(p)	(( int)(p))
#define Ex_PTR_TO_UINT(p)	((uint)(p))

#define Ex_INT_TO_PTR(i)	((void*)(i))
#define Ex_UINT_TO_PTR(u)	((void*)(u))

#ifdef NeXT
# define Ex_ATEXIT(proc) (!atexit(proc))
#else
# define Ex_ATEXIT(proc) (atexit(proc))
#endif

#define ex_memmove(dst,src,len) do { memmove((dst), (src), (len)); } while (0)

#define Ex_MAJOR_VERSION 2
#define Ex_MINOR_VERSION 2
#define Ex_MICRO_VERSION 2
#define Ex_INTERFACE_AGE 4
#define Ex_BINARY_AGE 2011

#define Ex_THREADS_ENABLED
typedef struct _ExMutex* ExStaticMutex;
#define Ex_STATIC_MUTEX_INIT NULL

#define Ex_INT16_TO_LE(val)		(( int16)(val))
#define Ex_UINT16_TO_LE(val)	((uint16)(val))
#define Ex_INT16_TO_BE(val)		(( int16)Ex_UINT16_SWAP_LE_BE(val))
#define Ex_UINT16_TO_BE(val)	(Ex_UINT16_SWAP_LE_BE(val))
#define Ex_INT32_TO_LE(val)		(( int32)(val))
#define Ex_UINT32_TO_LE(val)	((uint32)(val))
#define Ex_INT32_TO_BE(val)		(( int32)Ex_UINT32_SWAP_LE_BE(val))
#define Ex_UINT32_TO_BE(val)	(Ex_UINT32_SWAP_LE_BE(val))
#define Ex_INT64_TO_LE(val)		(( int64)(val))
#define Ex_UINT64_TO_LE(val)	((uint64)(val))
#define Ex_INT64_TO_BE(val)		(( int64)Ex_UINT64_SWAP_LE_BE(val))
#define Ex_UINT64_TO_BE(val)	(Ex_UINT64_SWAP_LE_BE(val))
#define Ex_LONG_TO_LE(val)		(( long)Ex_INT32_TO_LE(val))
#define Ex_ULONG_TO_LE(val)		((ulong)Ex_UINT32_TO_LE(val))
#define Ex_LONG_TO_BE(val)		(( long)Ex_INT32_TO_BE(val))
#define Ex_ULONG_TO_BE(val)		((ulong)Ex_UINT32_TO_BE(val))
#define Ex_INT_TO_LE(val)		((  int)Ex_INT32_TO_LE(val))
#define Ex_UINT_TO_LE(val)		(( uint)Ex_UINT32_TO_LE(val))
#define Ex_INT_TO_BE(val)		((  int)Ex_INT32_TO_BE(val))
#define Ex_UINT_TO_BE(val)		(( uint)Ex_UINT32_TO_BE(val))
#define Ex_BYTE_ORDER			Ex_LITTLE_ENDIAN

#define Ex_SYSDEF_POLLIN		= 1
#define Ex_SYSDEF_POLLOUT		= 4
#define Ex_SYSDEF_POLLPRI		= 2
#define Ex_SYSDEF_POLLHUP		= 16
#define Ex_SYSDEF_POLLERR		= 8
#define Ex_SYSDEF_POLLNVAL		= 32

typedef void* ex_pid_t;

#ifdef __cplusplus
}
#endif

/////////////////////////////////////////////////////////////////////////////
// exlib types

#ifdef __cplusplus
extern "C" {
#endif

#define Ex_MININT8		(( int8)0x80)
#define Ex_MAXINT8		(( int8)0x7f)
#define Ex_MAXUINT8		((uint8)0xff)

#define Ex_MININT16		(( int16)0x8000)
#define Ex_MAXINT16		(( int16)0x7fff)
#define Ex_MAXUINT16	((uint16)0xffff)

#define Ex_MININT32		(( int32)0x80000000)
#define Ex_MAXINT32		(( int32)0x7fffffff)
#define Ex_MAXUINT32	((uint32)0xffffffff)

#define Ex_MININT64		(( int64)Ex_INT64(0x8000000000000000))
#define Ex_MAXINT64		(( int64)Ex_INT64(0x7fffffffffffffff))
#define Ex_MAXUINT64	((uint64)Ex_INT64(0xffffffffffffffffU))

#define Ex_E        2.7182818284590452353602874713526624977572470937000
#define Ex_LN2      0.69314718055994530941723212145817656807550013436026
#define Ex_LN10     2.3025850929940456840179914546843642076011014886288
#define Ex_PI       3.1415926535897932384626433832795028841971693993751
#define Ex_PI_2     1.5707963267948966192313216916397514420985846996876
#define Ex_PI_4     0.78539816339744830961566084581987572104929234984378
#define Ex_SQRT2    1.4142135623730950488016887242096980785696718753769

#define Ex_LITTLE_ENDIAN	1234
#define Ex_BIG_ENDIAN		4321
#define Ex_PDP_ENDIAN		3412

#define Ex_UINT16_SWAP_LE_BE_CONSTANT(val) ((uint16)( \
		(uint16)((uint16)(val) >> 8) | \
		(uint16)((uint16)(val) << 8)))

#define Ex_UINT32_SWAP_LE_BE_CONSTANT(val) ((uint32)( \
		(((uint32)(val) & (uint32)0x000000ffU) << 24) | \
		(((uint32)(val) & (uint32)0x0000ff00U) <<  8) | \
		(((uint32)(val) & (uint32)0x00ff0000U) >>  8) | \
		(((uint32)(val) & (uint32)0xff000000U) >> 24)))

#define Ex_UINT64_SWAP_LE_BE_CONSTANT(val) ((uint64)( \
		(((uint64)(val) & (uint64)Ex_INT64(0x00000000000000ffU)) << 56) | \
		(((uint64)(val) & (uint64)Ex_INT64(0x000000000000ff00U)) << 40) | \
		(((uint64)(val) & (uint64)Ex_INT64(0x0000000000ff0000U)) << 24) | \
		(((uint64)(val) & (uint64)Ex_INT64(0x00000000ff000000U)) <<  8) | \
		(((uint64)(val) & (uint64)Ex_INT64(0x000000ff00000000U)) >>  8) | \
		(((uint64)(val) & (uint64)Ex_INT64(0x0000ff0000000000U)) >> 24) | \
		(((uint64)(val) & (uint64)Ex_INT64(0x00ff000000000000U)) >> 40) | \
		(((uint64)(val) & (uint64)Ex_INT64(0xff00000000000000U)) >> 56)))

#define Ex_UINT16_SWAP_LE_BE(val) (Ex_UINT16_SWAP_LE_BE_CONSTANT(val))
#define Ex_UINT32_SWAP_LE_BE(val) (Ex_UINT32_SWAP_LE_BE_CONSTANT(val))
#define Ex_UINT64_SWAP_LE_BE(val) (Ex_UINT64_SWAP_LE_BE_CONSTANT(val))

#define Ex_UINT16_SWAP_LE_PDP(val) ((uint16)(val))
#define Ex_UINT16_SWAP_BE_PDP(val) (Ex_UINT16_SWAP_LE_BE(val))
#define Ex_UINT32_SWAP_LE_PDP(val) ((uint32)( \
		(((uint32)(val) & (uint32)0x0000ffffU) << 16) | \
		(((uint32)(val) & (uint32)0xffff0000U) >> 16)))
#define Ex_UINT32_SWAP_BE_PDP(val) ((uint32)( \
		(((uint32)(val) & (uint32)0x00ff00ffU) << 8) | \
		(((uint32)(val) & (uint32)0xff00ff00U) >> 8)))

#define Ex_INT16_FROM_LE(val)	(Ex_INT16_TO_LE(val))
#define Ex_UINT16_FROM_LE(val)	(Ex_UINT16_TO_LE(val))
#define Ex_INT16_FROM_BE(val)	(Ex_INT16_TO_BE(val))
#define Ex_UINT16_FROM_BE(val)	(Ex_UINT16_TO_BE(val))
#define Ex_INT32_FROM_LE(val)	(Ex_INT32_TO_LE(val))
#define Ex_UINT32_FROM_LE(val)	(Ex_UINT32_TO_LE(val))
#define Ex_INT32_FROM_BE(val)	(Ex_INT32_TO_BE(val))
#define Ex_UINT32_FROM_BE(val)	(Ex_UINT32_TO_BE(val))

#define Ex_INT64_FROM_LE(val)	(Ex_INT64_TO_LE(val))
#define Ex_UINT64_FROM_LE(val)	(Ex_UINT64_TO_LE(val))
#define Ex_INT64_FROM_BE(val)	(Ex_INT64_TO_BE(val))
#define Ex_UINT64_FROM_BE(val)	(Ex_UINT64_TO_BE(val))

#define Ex_LONG_FROM_LE(val)	(Ex_LONG_TO_LE(val))
#define Ex_ULONG_FROM_LE(val)	(Ex_ULONG_TO_LE(val))
#define Ex_LONG_FROM_BE(val)	(Ex_LONG_TO_BE(val))
#define Ex_ULONG_FROM_BE(val)	(Ex_ULONG_TO_BE(val))

#define Ex_INT_FROM_LE(val)		(Ex_INT_TO_LE(val))
#define Ex_UINT_FROM_LE(val)	(Ex_UINT_TO_LE(val))
#define Ex_INT_FROM_BE(val)		(Ex_INT_TO_BE(val))
#define Ex_UINT_FROM_BE(val)	(Ex_UINT_TO_BE(val))

#define exntohl(val)	(Ex_UINT32_FROM_BE(val))
#define exntohs(val)	(Ex_UINT16_FROM_BE(val))
#define exhtonl(val)	(Ex_UINT32_TO_BE(val))
#define exhtons(val)	(Ex_UINT16_TO_BE(val))

/* IEEE Standard 754 Single Precision Storage Format (float):
 *
 *        31 30           23 22            0
 * +--------+---------------+---------------+
 * | s 1bit | e[30:23] 8bit | f[22:0] 23bit |
 * +--------+---------------+---------------+
 * B0------------------->B1------->B2-->B3-->
 *
 * IEEE Standard 754 Double Precision Storage Format (double):
 *
 *        63 62            52 51            32   31            0
 * +--------+----------------+----------------+ +---------------+
 * | s 1bit | e[62:52] 11bit | f[51:32] 20bit | | f[31:0] 32bit |
 * +--------+----------------+----------------+ +---------------+
 * B0--------------->B1---------->B2--->B3---->  B4->B5->B6->B7->
 */
/* subtract from biased_exponent to form base2 exponent (normal numbers) */
#define Ex_IEEE754_FLOAT_BIAS  (127)
#define Ex_IEEE754_DOUBLE_BIAS (1023)
/* multiply with base2 exponent to get base10 exponent (normal numbers) */
#define Ex_LOG_2_BASE_10 (0.30102999566398119521)
#if Ex_BYTE_ORDER == Ex_LITTLE_ENDIAN
typedef union _ExFloatIEEE754 {
	float v_float;
	struct {
		uint mantissa : 23;
		uint biased_exponent : 8;
		uint sign : 1;
	} mpn;
} ExFloatIEEE754;
typedef union _ExDoubleIEEE754 {
	double v_double;
	struct {
		uint mantissa_low : 32;
		uint mantissa_high : 20;
		uint biased_exponent : 11;
		uint sign : 1;
	} mpn;
} ExDoubleIEEE754;
#elif Ex_BYTE_ORDER == Ex_BIG_ENDIAN
typedef union _ExFloatIEEE754 {
	float v_float;
	struct {
		uint sign : 1;
		uint biased_exponent : 8;
		uint mantissa : 23;
	} mpn;
} ExFloatIEEE754;
typedef union _ExDoubleIEEE754 {
	double v_double;
	struct {
		uint sign : 1;
		uint biased_exponent : 11;
		uint mantissa_high : 20;
		uint mantissa_low : 32;
	} mpn;
} ExDoubleIEEE754;
#else
#error Unknown ENDIAN Type
#endif

#ifdef __cplusplus
}
#endif

/////////////////////////////////////////////////////////////////////////////
// exlib messages

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_DEBUG) || defined(DEBUG)
#define Ex_DEBUG
#endif

// assertion
#ifndef Ex_DEBUG
#define exassert(expr)
#define exassert2(expr,str)
#define ExReturnValIfFail(expr,val) { if (!(expr)) { return (val); } }
#else
#define exassert(expr) { if (!(expr)) dprint1(0, \
	L"Assertion failed %s:%d (%s)\n", Ex_WCSTR(__FILE__), __LINE__, Ex_WCSTR_ARG(#expr)); }
#define exassert2(expr,str) { if (!(expr)) dprint1(0, \
	L"Assertion failed %s:%d (%s)\n", Ex_WCSTR(__FILE__), __LINE__, str); }
#define ExReturnValIfFail(expr,val) { if (!(expr)) { dprint1(0, \
	L"ExReturnValIfFail %s:%d (%s)\n", Ex_WCSTR(__FILE__), __LINE__, Ex_WCSTR_ARG(#expr)); \
	return (val); } }
#endif//Ex_DEBUG

#define exassertstatic(expr) \
		typedef struct { \
			char compile_time_assertion[(expr) ? 1 : -1]; \
		} Ex_PASTE_DEFS(_assert_static_, __LINE__)

#ifdef _WIN32_WCE
#undef RETAILMSG
#define RETAILMSG(exp,msg) ((exp)?(dprint1 msg),1:0)
#endif

#ifdef __cplusplus
}
#endif

#endif//__exconf_h__
