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

#include <exmemory.h>
#include <exslice.h>
#include <exdebug.h>
#include <exerror.h>

void
exsfree(void* mem)
{
	if (mem) {
		uint* p = (uint*)mem;
		ExSliceFree1(*--p, p);
	}
}

void*
exsalloc(size_t n_bytes)
{
	if (n_bytes == 0)
		return NULL;
	n_bytes += sizeof(uint);
	uint* p = (uint*)ExSliceAlloc(n_bytes);
	*p++ = n_bytes;
	return p;
}

void*
exsalloc0(size_t num, size_t size)
{
	size_t n_bytes = num*size;
	if (n_bytes == 0)
		return NULL;
	n_bytes += sizeof(uint);
	uint* p = (uint*)ExSliceAlloc0(n_bytes);
	*p++ = n_bytes;
	return p;
}

void*
exsrealloc(void* mem, size_t n_bytes)
{
	if (n_bytes == 0) {
		if (mem)
			exsfree(mem);
		return NULL;
	}
	if (mem == NULL) {
		return exsalloc(n_bytes);
	}
	uint* sp = (uint*)mem;
	void* dp = exsalloc(n_bytes);
	if (dp) {
		uint n = sp[-1] - sizeof(uint);
		memcpy(dp, sp, MIN(n, n_bytes)+3);
	}
	exsfree(mem);
	return dp;
}

typedef struct {
	HANDLE hmap;
	size_t size;
	long refcnt;
	long spare1;
//	char name[240];
} Shmem;

void*
ExShmemCreate(size_t size, const wchar* name)
{
	uchar* addr;
	HANDLE hmap;
	Shmem* shmem;
	hmap = CreateFileMapping(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(Shmem) + size, name);
	if (hmap == NULL) {
		ExError(L"%s(%d,%s) - CreateFileMapping fail.\n", __funcw__, size, name);
		return NULL;
	}
	addr = (uchar*)MapViewOfFile(hmap, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Shmem) + size);
	if (addr == NULL) {
		ExError(L"%s(%d,%s) - MapViewOfFile fail.\n", __funcw__, size, name);
		CloseHandle(hmap);
		return NULL;
	}
	shmem = (Shmem*)addr;
	shmem->hmap = hmap;
	shmem->size = size;
	shmem->refcnt = 0;
	addr += sizeof(Shmem);
	return addr;
}

int
ExShmemDestroy(void* addr)
{
	HANDLE hmap;
	Shmem* shmem;
	if (!addr)
		return -1;
	shmem = (Shmem*)((uchar*)addr - sizeof(Shmem));
	assert(shmem->hmap && !shmem->refcnt); // TBD
	hmap = shmem->hmap;
	UnmapViewOfFile(shmem);
	CloseHandle(hmap);
	return 0;
}

int
ExShmemAttach(const wchar* name, size_t size, void* addr)
{
	// TBD
	return 0;
}

int
ExShmemDetach(void* addr)
{
	// TBD
	return 0;
}

void
ExShmemCleanup()
{
	// TBD
}

void
exmemory_apitest()
{
	char src_buf[256];
	char dst_buf[256];
	exmemset4(src_buf, 0, 256);
	exmemcpy4(dst_buf, src_buf, 256);
	exmemmov4(dst_buf, src_buf, 256);
	exmemcmp4(dst_buf, src_buf, 256);
	exmemsum4(dst_buf, 256-4);
	char* str = exstrdup("exstrdup");
	exfree(str);
	wchar* wcs = exwcsdup(L"exwcsdup");
	exfree(wcs);
}
