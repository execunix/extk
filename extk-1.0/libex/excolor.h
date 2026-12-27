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

#ifndef __excolor_h__
#define __excolor_h__

#include <extype.h>

/* The color type.
 *   A color consists of red, green and blue values in the
 *    range 0-65535 and a pixel value. The pixel value is highly
 *    dependent on the depth and colormap which this color will
 *    be used to draw into. Therefore, sharing colors between
 *    colormaps is a bad idea.
 */
struct ExColor16
{
	uint32 pixel;
	uint16 red;
	uint16 green;
	uint16 blue;
};

struct ExColormap
{
	int         size;
	ExColor16*  colors;
	ExVisual*   visual;
	void*       windowing_data;
};

#if 0 // deprecated
struct ExColorContextDither
{
	int fast_rgb[32][32][32];
	int fast_err[32][32][32];
	int fast_erg[32][32][32];
	int fast_erb[32][32][32];
};

struct ExColorContext
{
	ExVisual* visual;
	ExColormap* colormap;

	int num_colors;
	int max_colors;
	int num_allocated;

	ExColorContextMode mode;
	int need_to_free_colormap;
	ExAtom std_cmap_atom;

	ulong* clut;
	ExColor16* cmap;

	ExHashTable* color_hash;
	ExColor16* palette;
	int num_palette;

	ExColorContextDither* fast_dither;

	struct {
		int red;
		int green;
		int blue;
	} shifts;
	struct {
		ulong red;
		ulong green;
		ulong blue;
	} masks;
	struct {
		int red;
		int green;
		int blue;
	} bits;

	ulong max_entry;

	ulong black_pixel;
	ulong white_pixel;
};

struct ExTimeCoord
{
	uint32 time;
	double x;
	double y;
	double pressure;
	double xtilt;
	double ytilt;
};
#endif // deprecated

ExColormap* ExColormapNew(ExVisual* visual, Bool allocate);
ExScreen*   ExColormapGetScreen(ExColormap* cmap);
int         ExColormapAllocColors(ExColormap* colormap, ExColor16* colors, int n_colors, Bool writable, Bool best_match, Bool* success);
Bool        ExColormapAllocColor(ExColormap* colormap, ExColor16* color, Bool writable, Bool best_match);
void        ExColormapFreeColors(ExColormap* colormap, const ExColor16* colors, int n_colors);
void        ExColormapQueryColor(ExColormap* colormap, uint pixel, ExColor16* result);
ExVisual*   ExColormapGetVisual(ExColormap* colormap);
ExColor16*  ExColorCopy(const ExColor16* color);
void        ExColorFree(ExColor16* color);
Bool        ExColorParse(const char* spec, ExColor16* color);
uint        ExColorHash(const ExColor16* colora);
Bool        ExColorEqual(const ExColor16* colora, const ExColor16* colorb);
char*       ExColorToString(const ExColor16* color);

enum ExRgbDither
{
	Ex_RGB_DITHER_NONE,
	Ex_RGB_DITHER_NORMAL,
	Ex_RGB_DITHER_MAX
};

struct ExRgbCmap
{
	uint32  colors[256];
	int     n_colors;
	void*   info_list;
};

void        ExDrawRgbImage(ExDrawable* drawable, ExGC* gc, int x, int y, int width, int height, ExRgbDither dith, const char* rgb_buf, int rowstride);
void        ExDrawRgbImageDithAlign(ExDrawable* drawable, ExGC* gc, int x, int y, int width, int height, ExRgbDither dith, const char* rgb_buf, int rowstride, int xdith, int ydith);
void        ExDrawRgb32Image(ExDrawable* drawable, ExGC* gc, int x, int y, int width, int height, ExRgbDither dith, const char* buf, int rowstride);
void        ExDrawRgb32ImageDithAlign(ExDrawable* drawable, ExGC* gc, int x, int y, int width, int height, ExRgbDither dith, const char* buf, int rowstride, int xdith, int ydith);
void        ExDrawGrayImage(ExDrawable* drawable, ExGC* gc, int x, int y, int width, int height, ExRgbDither dith, const char* buf, int rowstride);
void        ExDrawIndexedImage(ExDrawable* drawable, ExGC* gc, int x, int y, int width, int height, ExRgbDither dith, const char* buf, int rowstride, ExRgbCmap* cmap);
ExRgbCmap*  ExRgbCmapNew(uint32* colors, int n_colors);
void        ExRgbCmapFree(ExRgbCmap* cmap);
void        ExRgbFindColor(ExColormap* colormap, ExColor16* color);
void        ExRgbSetVerbose(Bool verbose);
void        ExRgbSetInstall(Bool install);
void        ExRgbSetMinColors(int min_colors);

ExColormap* ExRgbGetColormap(void);
ExVisual*   ExRgbGetVisual(void);
Bool        ExRgbDitherable(void);
Bool        ExRgbColormapDitherable(ExColormap* cmap);

#endif//__excolor_h__
