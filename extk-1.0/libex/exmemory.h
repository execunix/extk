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

#ifndef __exmemory_h__
#define __exmemory_h__

#include <extype.h>

#define Ex_MEM_ALIGN 4

inline void
bcopy(const void* src_ptr, void* dst_ptr, size_t n_bytes)
{
	char* dst = (char*)dst_ptr;
	char* dst_end = dst + n_bytes;
	const char* src = (const char*)src_ptr;
	while (dst < dst_end)
		*(dst++) = *(src++);
}

inline void
exmemmove(void* dst_ptr, const void* src_ptr, size_t n_bytes)
{
	char* dst = (char*)dst_ptr;
	char* dst_end = dst + n_bytes;
	const char* src = (const char*)src_ptr;
	const char* src_end = src + n_bytes;
	if (src_end < dst ||
		dst_end < src) {
		while (dst < dst_end)
			*dst++ = *src++;
	} else if (dst <= src) {
		while (dst < dst_end)
			*dst++ = *src++;
	} else {
		while (dst < dst_end)
			*--dst_end = *--src_end;
	}
}

inline void*
exmemdup(const void* mem, size_t n_bytes)
{
	void* dup = exalloc(n_bytes);
	if (dup) memcpy(dup, mem, n_bytes);
	return dup;
}

inline char*
exstrdup(const char* str)
{
	if (str == NULL) return NULL;
//	if (!(str && *str)) return NULL;
	return (char*)exmemdup(str, strlen(str)+1);
}

inline wchar_t*
exwcsdup(const wchar_t* wcs)
{
	if (wcs == NULL) return NULL;
//	if (!(wcs && *wcs)) return NULL;
	return (wchar_t*)exmemdup(wcs, (wcslen(wcs)+1)*sizeof(wchar_t));
}

inline void*
exmemset4(void* dst_ptr, uint32_t set_val, size_t n_bytes)
{
	uint32_t* dst = (uint32_t*)dst_ptr;
	uint32_t* dst_end = dst + n_bytes / sizeof(uint32_t);
	while (dst < dst_end)
		*dst++ = set_val;
	return dst_ptr;
}

inline void*
exmemcpy4(void* dst_ptr, const void* src_ptr, size_t n_bytes)
{
	uint32_t* dst = (uint32_t*)dst_ptr;
	uint32_t* dst_end = dst + n_bytes / sizeof(uint32_t);
	const uint32_t* src = (const uint32_t*)src_ptr;
	while (dst < dst_end)
		*dst++ = *src++;
	return dst_ptr;
}

inline void*
exmemmov4(void* dst_ptr, const void* src_ptr, size_t n_bytes)
{
	uint32_t* dst_end;
	const uint32_t* src_end;
	if (dst_ptr <= src_ptr)
		return exmemcpy4(dst_ptr, src_ptr, n_bytes);
	n_bytes /= sizeof(uint32_t);
	dst_end = (uint32_t*)dst_ptr + n_bytes;
	src_end = (const uint32_t*)src_ptr + n_bytes;
	while (dst_ptr < dst_end)
		*--dst_end = *--src_end;
	return dst_ptr;
}

inline int
exmemcmp4(const void* buf1, const void* buf2, size_t n_bytes)
{
	int r = 0;
	const uint32_t* p1 = (const uint32_t*)buf1;
	const uint32_t* p2 = (const uint32_t*)buf2;
	const uint32_t* p1_end = p1 + n_bytes / sizeof(uint32_t);
	while (p1 < p1_end) {
		if ((r = *p1 - *p2) != 0)
			break;
		p1++;
		p2++;
	}
	return r;
}

inline uint32_t
exmemsum4(const void* data, size_t n_bytes)
{
	uint32_t sum4 = 0;
	const uint32_t* src = (const uint32_t*)data;
	const uint32_t* src_end = src + n_bytes / sizeof(uint32_t);
	while (src < src_end)
		sum4 += *src++;
	return sum4;
}

inline unsigned char
exmemsum(const void* data, size_t n_bytes)
{
	unsigned char sum = 0;
	const unsigned char* src = (const unsigned char*)data;
	const unsigned char* src_end = src + n_bytes;
	while (src < src_end)
		sum += *src++;
	return sum;
}

#if 0 // deprecated
inline int
exchksum4(uint32_t* vals, uint32_t* data, size_t n_bytes)
{
	uint32_t sum4 = 0;
	uint32_t* data_end = data + n_bytes / sizeof(uint32_t) - 1;
	while (data < data_end)
		sum4 += *data++;
	if (vals) vals[1] = *data; // store old chksum
	if (vals) vals[0] = sum4;  // store new chksum
	if (*data == sum4)
		return 0;
	*data = sum4; // replace new chksum into data
	return -1;
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define ExNew(struct_type, n_structs) \
    ((struct_type*)exalloc(((size_t)sizeof(struct_type)) * ((size_t)(n_structs))))
#define ExNew0(struct_type, n_structs) \
    ((struct_type*)exalloc0(((size_t)sizeof(struct_type)), ((size_t)(n_structs))))
#define ExRenew(struct_type, mem, n_structs) \
    ((struct_type*)exrealloc((mem), ((size_t)sizeof(struct_type)) * ((size_t)(n_structs))))
#if 0 // TBD
#define ExTryNew(struct_type, n_structs) \
    ((struct_type*)ExTryAlloc(((size_t)sizeof(struct_type)) * ((size_t)(n_structs))))
#define ExTryNew0(struct_type, n_structs) \
    ((struct_type*)ExTryAlloc0(((size_t)sizeof(struct_type)) * ((size_t)(n_structs))))
#define ExTryRenew(struct_type, mem, n_structs) \
    ((struct_type*)ExTryRealloc((mem), ((size_t)sizeof(struct_type)) * ((size_t)(n_structs))))
#endif

#ifdef __cplusplus
}
#endif

static inline int32_t
ExAtomicInc(int32_t* addr)
{
	return InterlockedIncrement(reinterpret_cast<LONG*>(addr)) - 1;
}

static inline int32_t
ExAtomicDec(int32_t* addr)
{
	return InterlockedDecrement(reinterpret_cast<LONG*>(addr)) + 1;
}

/*
ExShmemCreate()
	Create a block of shared memory
Description:
	This function creates a block of shared memory. The size argument determines the
	size of the block.
	If you pass name as NULL, this function generates a unique name in the form Pg########;
	this is the preferred mode of operation. If you pass a name, make sure that it isn't
	already in use.
*/

/*
ExShmemDestroy()
	Remove a block of shared memory
*/

/*
ExShmemAttach()
	Record a shared memory reference
*/

/*
ExShmemDetach()
	Remove a shared memory reference
*/

/*
ExShmemCleanup()
	Remove shared memory references
*/

void* ExShmemCreate(size_t size, const wchar* name);
int   ExShmemDestroy(void* addr);
#if 0 // TBD
int   ExShmemAttach(const wchar* name, size_t size, void* addr);
int   ExShmemDetach(void* addr);
void  ExShmemCleanup();
#endif

#endif//__exmemory_h__
