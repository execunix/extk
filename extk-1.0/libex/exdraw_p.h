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

#ifndef __exdraw_p_h__
#define __exdraw_p_h__

#include <exdraw.h>
#include <exthread.h>
#include <expackpush.h>

#ifdef __cplusplus
extern "C" {
#endif

struct Ex_soul_entry {
	void*			next;
	unsigned short	hold_count;
	unsigned short	num_souls;
	unsigned short	size;
	unsigned short	min;
	unsigned		reserved[2];
};

struct _Ex_Draw_Context {
	int		(*flush)(ExDrawContext* dc, int subtype);
	int		(*modify)(ExDrawContext* dc, int acquire, void* data);
	int32_t	type;
	long	flags;
	void*	dc_exp;
	ExGC	*dflt_gc, *gc, *buf_gc;
	struct _Ex_g_info gin;
	ExTile*	event_clip_tiles;
};

/* Draw context flags */
#define Ex_INLINE_SHMEM_OBJECTS	0x00000001
#define Ex_TEXT_EXTENTS			0x00000002
#define Ex_SUPRESS_PARENT_CLIP	0x00000004
#define Ex_SYNC_GCS				0x00000008	/* swaps gc-> bug_gc of activating gc. */
#define Ex_LOCAL_RENDERER		0x00000010	/* the renderer for this context is in the same address space as the Context.*/
#define Ex_RESIZE_DRAW_BUFFERS	0x00000020	/* Draw buffer of the dc will automatically attempt to resize itself
											   if full, up to the maximum size of a draw buffer */
#define Ex_DIRECT_EVENTS		0x00000040

/* modify acquire values. */
#define Ex_QUERY_DC_GRAFX_INFO	0x80000000

/* Draw target manifests for ExCreateDC ( Draw context TYPEs ) */
#define Ex_DRAW_TO_PHOTON			0
#define Ex_DRAW_TO_PRINT_CONTEXT	1
#define Ex_DRAW_TO_MEMORY_CONTEXT	2
#define Ex_DRAW_TO_OFFSCREEN_MEMORY	4
#define	Ex_DRAW_DIRECT				5
#define Ex_DRAW_TO_OPENGL			6
/* Not yet supported */
#define Ex_DRAW_TO_SERVICE			300000

/* The channel control structure */
struct _Ex_ctrl {
#if defined(__linux__) || defined(__CYGWIN__)
	COID_T				phipc;
#else
	int					fd;
	int					channel;
	int					connection;
	int					pulse_code;
	int					pulse_value;
#endif
	long				id;
	unsigned			reserved[ 8 ];
	char*				device;
	struct _Pf_ctrl*	font;
	ExThreadMutex		draw_context_lock;	 /* lock for the draw_context */
	ExDrawContext*		draw_context;
	ExThreadMutex		dflt_draw_context_lock; /* lock for the dflt_draw_context, for flush functions that must use this */
	ExDrawContext*		dflt_draw_context;
	void*				data;
};

/* manifests for use in draw context modify functions
   modify state */
#define Ex_CREATED_DC		3
#define Ex_ACTIVATE_DC		0
#define Ex_DEACTIVATE_DC	1
#define Ex_DESTROYING_DC	2
#define Ex_REACTIVATE_DC	4
#define Ex_MODFLAGS_DC		5
/* Context specific >1 */

#ifdef __cplusplus
}
#endif

#include <expackpop.h>

#endif//__exdraw_p_h__
