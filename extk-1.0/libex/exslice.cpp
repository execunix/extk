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

#include <exslice.h>
#include <exdebug.h>
#include <exerror.h>
#include <exmemory.h>
#include <exutil.h>

#define LARGEALIGNMENT          (256)
#define P2ALIGNMENT             (2 * sizeof(uint))
#define ALIGN(size, base)       ((base) * (uint)(((size) + (base) - 1) / (base)))
#define NATIVE_MALLOC_PADDING   P2ALIGNMENT
#define SLAB_INFO_SIZE          P2ALIGN(sizeof(SlabInfo) + NATIVE_MALLOC_PADDING)
#define MAX_SLAB_CHUNK_SIZE(al) (((al)->max_page_size - SLAB_INFO_SIZE) / 8)
#define MAX_SLAB_INDEX(al)      (SLAB_INDEX(al, MAX_SLAB_CHUNK_SIZE(al)) + 1)
#define SLAB_INDEX(al, asize)   ((asize) / P2ALIGNMENT - 1)
#define SLAB_CHUNK_SIZE(al, ix) (((ix) + 1) * P2ALIGNMENT)
#define SLAB_BPAGE_SIZE(al,csz) (8 * (csz) + SLAB_INFO_SIZE)
#define SLICE_COLOR_INCREMENT	1 // alt: 0x7FFFFFFF

#if     Ex_SIZEOF_SIZE_T * 2 == 8  /* P2ALIGNMENT */
#define P2ALIGN(size)   (((size) + 0x7) & ~(uint)0x7)
#elif   Ex_SIZEOF_SIZE_T * 2 == 16 /* P2ALIGNMENT */
#define P2ALIGN(size)   (((size) + 0xf) & ~(uint)0xf)
#else
#define P2ALIGN(size)   ALIGN(size, P2ALIGNMENT)
#endif

struct ChunkLink
{
	ChunkLink* next;
	ChunkLink* data;
};

struct SlabInfo
{
	ChunkLink* chunks;
	uint       n_allocated;
	SlabInfo*  next;
	SlabInfo*  prev;
};

struct Allocator
{
	size_t				min_page_size;
	size_t				max_page_size;
	CRITICAL_SECTION	slab_mutex;
	SlabInfo**			slab_stack;
	uint				color_accu;
};

#if 1
static size_t sys_page_size;
static Allocator ex_allocator[1];
static ExTrashStack* compat_valloc_trash;
#else
static size_t sys_page_size = 0;
static Allocator ex_allocator[1] = { { 0, }, };
static ExTrashStack* compat_valloc_trash = NULL;
#endif

static inline uint
AllocatorCategorize(size_t aligned_chunk_size)
{
	if (aligned_chunk_size &&
		aligned_chunk_size <= MAX_SLAB_CHUNK_SIZE(ex_allocator))
		return 2; // use slab allocator
	return 0; // use malloc()
}

static void*
AllocatorMemAlign(size_t alignment, size_t mem_size)
{
	assert(alignment == sys_page_size);
	assert(mem_size <= sys_page_size);
	void* aligned_memory = NULL;
	int err = ENOMEM;
	if (!compat_valloc_trash) {
		const uint n_pages = 256;//64;//16;
		uint8* mem = (uint8*)malloc(n_pages * sys_page_size);
		err = errno;
		if (mem) {
			int i = n_pages;
			uint8* amem = (uint8*)ALIGN((uint)mem, sys_page_size);
			if (amem != mem) i--; // mem wasn't page aligned
			while (--i >= 0) ExTrashStackPush(&compat_valloc_trash, amem + i * sys_page_size);
		}
	}
	aligned_memory = ExTrashStackPop(&compat_valloc_trash);
	if (!aligned_memory) errno = err;
	return aligned_memory;
}

static void
AllocatorMemFree(size_t mem_size, void* mem)
{
	assert(mem_size <= sys_page_size);
	ExTrashStackPush(&compat_valloc_trash, mem);
}

static void
AllocatorSlabStackPush(Allocator* allocator, uint ix, SlabInfo* sinfo)
{
	// insert slab at slab ring head
	if (!allocator->slab_stack[ix]) {
		sinfo->next = sinfo;
		sinfo->prev = sinfo;
	} else {
		SlabInfo* next = allocator->slab_stack[ix];
		SlabInfo* prev = next->prev;
		next->prev = sinfo;
		prev->next = sinfo;
		sinfo->next = next;
		sinfo->prev = prev;
	}
	allocator->slab_stack[ix] = sinfo;
}

static size_t
AllocatorAlignedPageSize(Allocator* allocator, size_t bytes)
{
	size_t val = 1 << ExBitStorage(bytes - 1);
	val = MAX(val, allocator->min_page_size);
	return val;
}

static void
AllocatorAddSlab(Allocator* allocator, uint ix, size_t chunk_size)
{
	size_t page_size = AllocatorAlignedPageSize(allocator, SLAB_BPAGE_SIZE(allocator, chunk_size));
	// allocate 1 page for the chunks and the slab
	void* aligned_memory = AllocatorMemAlign(page_size, page_size - NATIVE_MALLOC_PADDING);
	uint8* mem = (uint8*)aligned_memory;
	if (!mem) {
		const wchar* syserr = _wcserror(errno);
		ExError(L"%s - failed to allocate %u bytes (alignment: %u): %s\n",
			__funcw__, (uint)(page_size - NATIVE_MALLOC_PADDING), (uint)page_size, syserr);
	}
	// mask page adress
	size_t addr = ((uint)mem / page_size) * page_size;
	// assert alignment
	assert(aligned_memory == (void*)addr);
	// basic slab info setup
	SlabInfo* sinfo = (SlabInfo*)(mem + page_size - SLAB_INFO_SIZE);
	sinfo->n_allocated = 0;
	sinfo->chunks = NULL;
	// figure cache colorization
	size_t color = 0;
	size_t n_chunks = ((uint8*)sinfo - mem) / chunk_size;
	size_t padding = ((uint8*)sinfo - mem) - n_chunks * chunk_size;
	if (padding) {
		color = (allocator->color_accu * P2ALIGNMENT) % padding;
		allocator->color_accu += SLICE_COLOR_INCREMENT;
	}
	// add chunks to free list
	ChunkLink* chunk = (ChunkLink*)(mem + color);
	sinfo->chunks = chunk;
	for (uint i = 0; i < n_chunks - 1; i++) {
		chunk->next = (ChunkLink*)((uint8*)chunk + chunk_size);
		chunk = chunk->next;
	}
	chunk->next = NULL; // last chunk
	// add slab to slab ring
	AllocatorSlabStackPush(allocator, ix, sinfo);
}

static void*
SlabAllocatorAllocChunk(size_t chunk_size)
{
	uint ix = SLAB_INDEX(ex_allocator, chunk_size);
	// ensure non-empty slab
	if (!ex_allocator->slab_stack[ix] || !ex_allocator->slab_stack[ix]->chunks)
		AllocatorAddSlab(ex_allocator, ix, chunk_size);
	// allocate chunk
	ChunkLink* chunk = ex_allocator->slab_stack[ix]->chunks;
	ex_allocator->slab_stack[ix]->chunks = chunk->next;
	ex_allocator->slab_stack[ix]->n_allocated++;
	// rotate empty slabs
	if (!ex_allocator->slab_stack[ix]->chunks)
		ex_allocator->slab_stack[ix] = ex_allocator->slab_stack[ix]->next;
	return chunk;
}

static void
SlabAllocatorFreeChunk(size_t chunk_size, void* mem)
{
	uint ix = SLAB_INDEX(ex_allocator, chunk_size);
	size_t page_size = AllocatorAlignedPageSize(ex_allocator, SLAB_BPAGE_SIZE(ex_allocator, chunk_size));
	size_t addr = ((uint)mem / page_size) * page_size;
	// mask page adress
	uint8* page = (uint8*)addr;
	SlabInfo* sinfo = (SlabInfo*)(page + page_size - SLAB_INFO_SIZE);
	// assert valid chunk count
	assert(sinfo->n_allocated > 0);
	// add chunk to free list
	bool was_empty = sinfo->chunks == NULL;
	ChunkLink* chunk = (ChunkLink*)mem;
	chunk->next = sinfo->chunks;
	sinfo->chunks = chunk;
	sinfo->n_allocated--;
	// keep slab ring partially sorted, empty slabs at end
	if (was_empty) {
		// unlink slab
		SlabInfo* next = sinfo->next;
		SlabInfo* prev = sinfo->prev;
		next->prev = prev;
		prev->next = next;
		if (ex_allocator->slab_stack[ix] == sinfo)
			ex_allocator->slab_stack[ix] = next == sinfo ? NULL : next;
		// insert slab at head
		AllocatorSlabStackPush(ex_allocator, ix, sinfo);
	}
	// eagerly free complete unused slabs
	if (!sinfo->n_allocated) {
		// unlink slab
		SlabInfo* next = sinfo->next;
		SlabInfo* prev = sinfo->prev;
		next->prev = prev;
		prev->next = next;
		if (ex_allocator->slab_stack[ix] == sinfo)
			ex_allocator->slab_stack[ix] = next == sinfo ? NULL : next;
		// free slab
		AllocatorMemFree(page_size, page);
	}
}

static void
ExSliceFini()
{
	DeleteCriticalSection(&ex_allocator->slab_mutex);
}

static void
ExSliceInit()
{
#if 1
	static SlabInfo* ex_slab_stack[64] = { NULL, };
	sys_page_size = 4096;
	exmemset4(ex_allocator, 0, sizeof(Allocator));
	ex_allocator->min_page_size = sys_page_size;
	ex_allocator->max_page_size = sys_page_size;
	InitializeCriticalSection(&ex_allocator->slab_mutex);
	//int max_slab_index = MAX_SLAB_INDEX(ex_allocator); // 64
	ex_allocator->slab_stack = ex_slab_stack;
	ex_allocator->color_accu = 0;
	compat_valloc_trash = NULL;
	atexit(ExSliceFini);
#else
	assert(sys_page_size == 0);
	#ifdef WIN32
	SYSTEM_INFO system_info;
	GetSystemInfo(&system_info);
	sys_page_size = system_info.dwPageSize;
	#else
	sys_page_size = sysconf(_SC_PAGESIZE); // = getpagesize()
	#endif
	assert(sys_page_size >= 2 * LARGEALIGNMENT);
	assert((sys_page_size & (sys_page_size - 1)) == 0);
	ex_allocator->min_page_size = sys_page_size;
	// we can only align to system page size
	ex_allocator->max_page_size = sys_page_size;
	InitializeCriticalSection(&ex_allocator->slab_mutex);
	int max_slab_index = MAX_SLAB_INDEX(ex_allocator);
	ex_allocator->slab_stack = (SlabInfo**)calloc(sizeof(SlabInfo*), max_slab_index);
//	ex_allocator->slab_stack = (SlabInfo**)calloc(sizeof(SlabInfo*) * MAX_SLAB_INDEX(ex_allocator));
	ex_allocator->color_accu = 0;
	// values cached for performance reasons
#endif
}

void*
ExSliceAlloc(size_t mem_size)
{
	static int ex_slice_init = 0;
	if (ex_slice_init == 0) {
		ex_slice_init = 1;
		ExSliceInit();
	}
	void* mem_block;
	size_t chunk_size = P2ALIGN(mem_size);
	uint acat = AllocatorCategorize(chunk_size);
	if (acat == 2) { // allocate through slab allocator
		EnterCriticalSection(&ex_allocator->slab_mutex);
		mem_block = SlabAllocatorAllocChunk(chunk_size);
		LeaveCriticalSection(&ex_allocator->slab_mutex);
	} else { // delegate to system malloc
		mem_block = malloc(mem_size);
	}
	return mem_block;
}

void*
ExSliceAlloc0(size_t mem_size)
{
	void* mem_block = ExSliceAlloc(mem_size);
//	if (mem_block) memset(mem_block, 0, mem_size);
	if (mem_block) exmemset4(mem_block, 0, mem_size);
	return mem_block;
}

void*
ExSliceCopy(size_t mem_size, const void* mem_block)
{
	void* new_block = ExSliceAlloc(mem_size);
	if (new_block) memcpy(new_block, mem_block, mem_size);
	return new_block;
}

void
ExSliceFree1(size_t mem_size, void* mem_block)
{
	if (!mem_block) return;
	size_t chunk_size = P2ALIGN(mem_size);
	uint acat = AllocatorCategorize(chunk_size);
	if (acat == 2) { // allocate through slab allocator
		EnterCriticalSection(&ex_allocator->slab_mutex);
		SlabAllocatorFreeChunk(chunk_size, mem_block);
		LeaveCriticalSection(&ex_allocator->slab_mutex);
	} else { // delegate to system malloc
		free(mem_block);
	}
}

void
ExSliceFreeChainWithOffset(size_t mem_size, void* mem_chain, size_t next_offset)
{
	void* slice = mem_chain;
	size_t chunk_size = P2ALIGN(mem_size);
	uint acat = AllocatorCategorize(chunk_size);
	if (acat == 2) { // allocate through slab allocator
		EnterCriticalSection(&ex_allocator->slab_mutex);
		while (slice) {
			uint8* current = (uint8*)slice;
			slice = *(void**)(current + next_offset);
			SlabAllocatorFreeChunk(chunk_size, current);
		}
		LeaveCriticalSection(&ex_allocator->slab_mutex);
	} else { // delegate to system malloc
		while (slice) {
			uint8* current = (uint8*)slice;
			slice = *(void**)(current + next_offset);
			free(current);
		}
	}
}

