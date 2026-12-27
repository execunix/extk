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
#include <exerror.h>
#include <stdio.h>

#ifdef _WIN32_WCE
static int _err_no_int = 0;
_CRTIMP extern int * __cdecl _errno(void)
{
	return &_err_no_int;
}
errno_t __cdecl _set_errno(__in int _Value)
{
	int _no = _err_no_int;
	_err_no_int = _Value;
	return _no;
}
errno_t __cdecl _get_errno(__out int * _Value)
{
	*_Value = _err_no_int;
	return _err_no_int;
}
#endif

#ifdef _WIN32_WCE
const char*
strerror(int errval)
{
	return "syserr";
}

const wchar_t*
_wcserror(int errval)
{
	return L"syserr";
}
#endif//_WIN32_WCE

static int
error_handler(const wchar_t* msg)
{
	dprint1(0, L"[ExErr] %s", msg);
	//DebugBreak();
	return -1;
}

int (*ex_error_handler)(const wchar_t* msg) = &error_handler;

int
ExError(const wchar_t* fmt, ...)
{
	va_list arg;
	va_start(arg, fmt);
	wchar_t buf[1024+1];
	int len = _vsnwprintf(buf, 1024, fmt, arg);
	if (len < 0) len = 0;
	buf[len] = 0;
	int r = ex_error_handler(buf);
	va_end(arg);
	return r;
}

int
ExError(const char* fmt, ...)
{
	va_list arg;
	va_start(arg, fmt);
	char buf[1024+1];
	int len = _vsnprintf(buf, 1024, fmt, arg);
	if (len < 0) len = 0;
	buf[len] = 0;
	wchar_t wcs[1024+1];
	len = MultiByteToWideChar(dprintf_charset, 0, buf, len, wcs, 1024);
	wcs[len] = 0;
	int r = ex_error_handler(wcs);
	va_end(arg);
	return r;
}

