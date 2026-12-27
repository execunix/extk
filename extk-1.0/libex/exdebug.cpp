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

#include <exdebug.h>
#include <stdio.h>

static int
debug_handler(int lvl, const wchar_t* str, int len)
{
	OutputDebugString(str);
	return len;
}

int            dprintf_verbose = 999;
int            dprintf_charset = 949;
const wchar_t* dprintf_appname = L"[*] ";
int (*ex_debug_handler)(int lvl, const wchar_t* str, int len) = &debug_handler;

int
debug_vprintf(int lvl, const wchar_t* fmt, va_list arg)
{
	if (lvl == 0) return 0;
	if (dprintf_verbose < (lvl < 0 ? -lvl : lvl)) return 0;
	int r = 0;
	wchar_t buf[1024+1];
	if (dprintf_appname && lvl > 0) {
		r = _snwprintf(buf, 1024, L"%s", dprintf_appname);
		if (r < 0) r = 0;
	}
	int len = _vsnwprintf(buf+r, 1024-r, fmt, arg);
	if (len < 0) len = 0;
	buf[len += r] = 0;
	r = ex_debug_handler(lvl, buf, len);
	return r;
}

int
debug_vprintf(int lvl, const char* fmt, va_list arg)
{
	if (lvl == 0) return 0;
	if (dprintf_verbose < (lvl < 0 ? -lvl : lvl)) return 0;
	char buf[1024+1];
	int len = _vsnprintf(buf, 1024, fmt, arg);
	if (len < 0) len = 0;
	buf[len] = 0;
	wchar_t wcs[1024+1];
	len = MultiByteToWideChar(dprintf_charset, 0, buf, len, wcs, 1024);
//	len = mbstowcs(wcs, buf, 1024); if (len < 0) len = 0;
	wcs[len] = 0;
	return debug_printf(lvl, wcs);
}

int
debug_printf(int lvl, const wchar_t* fmt, ...)
{
	va_list arg;
	va_start(arg, fmt);
	int r = debug_vprintf(lvl, fmt, arg);
	va_end(arg);
	return r;
}

int
debug_printf(int lvl, const char* fmt, ...)
{
	va_list arg;
	va_start(arg, fmt);
	int r = debug_vprintf(lvl, fmt, arg);
	va_end(arg);
	return r;
}

int
debug_printf(const wchar_t* fmt, ...)
{
	va_list arg;
	va_start(arg, fmt);
	int r = debug_vprintf(1, fmt, arg);
	va_end(arg);
	return r;
}

int
debug_printf(const char* fmt, ...)
{
	va_list arg;
	va_start(arg, fmt);
	int r = debug_vprintf(1, fmt, arg);
	va_end(arg);
	return r;
}

