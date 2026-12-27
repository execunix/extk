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

#include <exposix.h>
#include <exdebug.h>
#include <exthread.h>

#ifdef _WIN32_WCE
extern "C" {

FILE*
fdopen(int fd, const char* mode)
{
	dprint1(L"**** fdopen(%d,%p)\n", fd, mode);
	int i;
	wchar_t wmode[256];
	for (i = 0; i < 255 && mode[i]; i++)
		wmode[i] = mode[i];
	wmode[i] = 0;
	return _wfdopen((void*)fd, wmode);
}

int
_open_osfhandle(intptr_t osfhandle, int flags)
{
	dprint1(L"**** _open_osfhandle(%p,%d)\n", osfhandle, flags);
	return -1;
}

int
_close(int fd)
{
	dprint1(L"**** _close(%d)\n", fd);
	return -1;
}

char*
strdup(const char* str)
{
	return _strdup(str);
}

} // extern "C"
#endif // _WIN32_WCE

#ifdef _WIN32_WCE

time_t time(time_t* t)
{
	// Returns 100s of nanoseconds since start of 1601
	time_t ttime = ExThreadGetTime();
	if (t) *t = ttime;
	return ttime;
}

void abort(void)
{
	#if 1
	fprintf(stderr, "ExLib abort.\n");
	exit(EXIT_FAILURE);
	#else
	printf("ExAbort\n");
	ExitProcess(0);
	#endif
}

#endif

void
exposix_apitest()
{
}
