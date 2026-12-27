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

#ifndef __exslice_h__
#define __exslice_h__

#include <extype.h>

#ifdef __cplusplus
extern "C" {
#endif

void* ExSliceAlloc(size_t mem_size);
void* ExSliceAlloc0(size_t mem_size);
void* ExSliceCopy(size_t mem_size, const void* mem_block);
void  ExSliceFree1(size_t mem_size, void* mem_block);
void  ExSliceFreeChainWithOffset(size_t mem_size, void* mem_chain, size_t next_offset);
#define ExSliceNew(type)  ((type*)ExSliceAlloc(sizeof(type)))
#define ExSliceNew0(type) ((type*)ExSliceAlloc0(sizeof(type)))
#define ExSliceDup(type, mem) (1 ? (type*)ExSliceCopy(sizeof(type), (mem)) : ((void)((type*)0 == (mem)), (type*)0))
#define ExSliceFree(type, mem) do { \
		if (1) ExSliceFree1(sizeof(type), (mem)); \
		else (void)((type*)0 == (mem)); \
	} while (0)
#define ExSliceFreeChain(type, mem_chain, next) do { \
		if (1) ExSliceFreeChainWithOffset(sizeof(type), (mem_chain), Ex_STRUCT_OFFSET(type, next)); \
		else (void)((type*)0 == (mem_chain)); \
	} while (0)

#ifdef __cplusplus
}
#endif

#endif//__exslice_h__
