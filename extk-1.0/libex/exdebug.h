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

#ifndef __exdebug_h__
#define __exdebug_h__

#include <exconf.h>
#include <stdarg.h>

#ifndef __GNUC__
#define __attribute__(x)
#endif//__GNUC__

#define vdprintf debug_vprintf

extern int            dprintf_verbose; // default 999
extern int            dprintf_charset; // default 949
extern const wchar_t* dprintf_appname; // default L"[*] "
extern int (*ex_debug_handler)(int lvl, const wchar_t* str, int len);

int debug_vprintf(int lvl, const wchar_t* fmt, va_list arg);
int debug_vprintf(int lvl, const char* fmt, va_list arg);
int debug_printf(int lvl, const wchar_t* fmt, ...) __attribute__((format(printf, 2, 3)));
int debug_printf(int lvl, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
int debug_printf(const wchar_t* fmt, ...) __attribute__((format(printf, 1, 2)));
int debug_printf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if defined(_MSC_VER) && (_MSC_VER < 1400) // M$ eVC4
#define dprint0 0 && (*(int(*)(...))0)
#define dprint1 debug_printf
#else // std C99
#define dprint0(...) ((void)0)
#define dprint1(...) debug_printf(__VA_ARGS__)
#endif

#ifndef DPRINTF
#define dprintf dprint0
#else
#define dprintf dprint1
#endif

#endif//__exdebug_h__
