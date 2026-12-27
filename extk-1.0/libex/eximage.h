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

#ifndef __eximage_h__
#define __eximage_h__

#include <exgraph.h>
#include <exregion.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Macro to calculate 16.16 percentage a of b */
#define ExCalcPercentage(a, b) \
	(((((a) * 100) / (b)) << 16) | (((((a) * 100) % (b)) << 16) / (b)))

/* ExImageFunc format definitions */
#define Ex_IMM_BMP				0x00
#define Ex_IMM_GIF				0x01
#define Ex_IMM_JPG				0x02
#define Ex_IMM_PCX				0x03
#define Ex_IMM_TGA				0x04
#define Ex_IMM_PNG				0x05
#define Ex_IMM_TIFF				0x06
#define Ex_IMM_XBM				0x07
#define Ex_IMM_PHIMAGE			0x08

/* ExMethods flags definitions */
#define Ex_IMM_LOAD				0x00
#define Ex_IMM_QUERY			0x01
#define Ex_IMM_SUPPRESS_CRC		0x02
#define Ex_IMM_SUPPRESS_TAG		0x02
#define Ex_IMM_DIRECT_COLOR		0x04
#define Ex_IMM_TRANSPARENT		0x08
#define Ex_IMM_SCALE			0x10
#define Ex_IMM_USECOLORS		0x20
#define Ex_IMM_DODITHER			0x40

/* free/alloc type definitions */
#define Ex_IMM_NORMAL			0x00
#define Ex_IMM_IMAGE			0x01
#define Ex_IMM_PALETTE			0x02
#define Ex_IMM_METHODS			0x80000000

struct ExMethods // TBD
{
	int flags;
	void* (*free)(void* memory, int type);
	void* (*alloc)(long nbytes, int type);
	void* (*error)(wchar* msg);
	void* (*warning)(wchar* msg);
	void* (*progress)(int percent);
	ExSize scale;
	void* colors;
	int ncolors;
};

/* ExImage flags bits */
#define Ex_ImageAlloc			0x00000001
#define Ex_ImageQuery			0x00000080

#define Ex_ShmemBits			0x00000100	// RO
#define Ex_ShmemPalette			0x00000200	// RO
#define Ex_ShmemMaskBits		0x00000400	// RO
#define Ex_ShmemGhostBits		0x00000800	// RO
#define Ex_ShmemAlphaMap		0x00001000	// RO
#define Ex_ShmemAllocAll		0x00001f00	// RO

#define Ex_ReleaseBits			0x00010000
#define Ex_ReleasePalette		0x00020000
#define Ex_ReleaseMaskBits		0x00040000
#define Ex_ReleaseGhostBits		0x00080000
#define Ex_ReleaseAlphaMap		0x00100000
#define Ex_ReleaseImageAll		0x001f0000

#define Ex_UseTransparency		0x01000000
#define Ex_ImageFreeMemory		0x80000000	// RO

/* ExImageCreate,ExImageLoad flags args */
#define Ex_ImageUseShmem		0x7fffffff
#define Ex_ImageUseLocal		0x7fff00ff

struct ExImage // TBD
{
	int			type;			/* image type ( milti, pseudo, direct ) */
								/* bitmap type (backfilled, transparent fill)*/
	int			bpp;			/* image bits per pixel (channels=bpp/8) */
	int			bpl;			/* image bytes per line (len=bpl*height) */
	int			width;			/* image size.width */
	int			height;			/* image size.height */
	long		format;			/* graphic format */
	long		flags;			/* image flags */
	uchar*		bits;			/* image bitmap data */
//	ulong		image_tag;		/* image data tag */
//	ulong		palette_tag;	/* palette data tag */
//	ExColor*	palette;		/* image palette */
//	int			colors;			/* number of colors in image */
//	int			mask_bpl;		/* bytes per line for transparency mask */
//	uchar*		mask_bits;		/* pointer to transparency mask bitmap */
//	int			ghost_bpl;		/* bpl for ghosting bitmap ghost_bitmap */
//	uchar*		ghost_bits;		/* transparency bitmap for ghosting a image */
	ExColor		chroma;			/* color to mask out when drawing */
	ExAlpha*	alpha;			/* image alpha map used if src alpha map option enabled */
};

static inline int
ExGetBitsPerPixel(int type)
{
	if (type == Ex_IMAGE_DIRECT_8888) return 32;
	if (type == Ex_IMAGE_DIRECT_888 ) return 24;
	if (type == Ex_IMAGE_DIRECT_565 ) return 16;
	if (type == Ex_IMAGE_DIRECT_555 ) return 15;
	if (type == Ex_IMAGE_DIRECT_444 ) return 12;
	if (type == Ex_IMAGE_DIRECT_4444) return 16;
	if (type == Ex_IMAGE_DIRECT_1555) return 16;
	return 0;
}

#if 1
static inline int
ExGetBytesPerLine(int w, uint bpp)
{
//#define ExGetBytesPerLine(w,bpp)	((((bpp)*(w)+7)/8+sizeof(uint32)-1)&~(sizeof(uint32)-1))
	return (((bpp*w+7)/8 + (sizeof(uint32)-1)) & ~(sizeof(uint32)-1));
}

static inline int
ExGetImageSize(ExImage* image)
{
	return image->bpl*image->height;
}
#else
#define ExGetBytesPerLine(w,bpp)	((((w) * (bpp) + 31) & (~31)) / 8)
#define ExGetImageSize(image)		(((image)->bpl)*((image)->height))
#endif

/////////////////////////////////////////////////////////////////////////////
// image functions

/*
ExImageRelease()
	Release the allocated members of an image
Description:
	This function releases the allocated members of the ExImage pointed to by image,
	based on the value of image->flags. The valid flags are:
		- Ex_ReleaseBits
		- Ex_ReleasePalette
		- Ex_ReleaseMaskBits
		- Ex_ReleaseGhostBits
		- Ex_ReleaseAlphaMap
		- Ex_ReleaseImageAll -- free all the above.
	This function doesn't release the image structure itself.
*/

/*
ExImageCreate()
	Create a new ExImage structure
Description:
	The image argument lets you pass in a pointer to a ExImage structure to fill in.
	If this value is NULL, the function allocates a structure for you.
	The shmem argument specifies whether or not shared memory should be allocated for
	the image's data. For large images, shared memory facilitates faster data transfer
	to local graphics drivers, and hence quicker rendering of the image.
	If you wish to use shared memory to store the image data, set this value to 1.
	Otherwise, set it to 0.
*/

void     ExImageRelease(ExImage* image);
ExImage* ExImageCreate(ExImage* image, int width, int height, int type, long flags = -1);
ExImage* ExImageLoad(ExImage* image, const wchar* fname, long flags = -1);
#if 0 // TBD
ExImage* ExImageLoadEx(ExImage* image, const wchar* fname, const ExMethods* methods);
int      ExImageMakeTrans(ExImage* image, ExColor trans_color);
int      ExImageMakeGhost(ExImage* image);
#endif

void ExImageFillRectAlphaEx(ExImage* img, const ExRect* rect, uchar alpha, uchar a_out);
void ExImageFillRectAlpha(ExImage* img, const ExRect* rect, uchar alpha);
void ExImageFillRectRgbEx(ExImage* img, const ExRect* rect, ExColor rgb, ExColor rgb_out);
void ExImageFillRectRgb(ExImage* img, const ExRect* rect, ExColor rgb);
void ExImageFillRectEx(ExImage* img, const ExRect* rect, ExColor color, ExColor c_out);
void ExImageFillRect(ExImage* img, const ExRect* rect, ExColor color);
void ExImageBlitAlpha(ExImage* dstimg, int dx, int dy, int w, int h, const ExImage* srcimg, int sx, int sy); // TBD
void ExImageBlitRgb(ExImage* dstimg, int dx, int dy, int w, int h, const ExImage* srcimg, int sx, int sy); // TBD
void ExImageBlit(ExImage* dstimg, int dx, int dy, int w, int h, const ExImage* srcimg, int sx, int sy); // TBD
void ExImageAlphaBlendOver(ExImage* dstimg, int dx, int dy, int w, int h, const ExImage* srcimg, int sx, int sy); // TBD
void ExImageAlphaBlend(ExImage* dstimg, int dx, int dy, int w, int h, const ExImage* srcimg, int sx, int sy, long op); // TBD

typedef enum {
	Ex_ImageOpCopy,
	Ex_ImageOpOver,
} ExImageOperator;

#ifdef __cplusplus
}
#endif

#endif//__eximage_h__
