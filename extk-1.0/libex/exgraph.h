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

#ifndef __exgraph_h__
#define __exgraph_h__

#include <extype.h>
#include <exgeomet.h>
#include <expackpush.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef ExColor
typedef unsigned long ExColor;
#endif
typedef long ExRid;

#define Ex_LEFT					0x1
#define Ex_RIGHT				0x2
#define Ex_TOP					0x4
#define Ex_BOTTOM				0x8

#define Ex_DO_EXTENT			0x0002
#define Ex_ITEST_CURSOR_HIDE	0x0010
#define Ex_CLIPTEST_CURSOR_HIDE	0x0020
#define Ex_CURSOR_SHOW			0x0080

#define Ex_SET					1
#define Ex_UNSET				0

#define 	__ExShmemF_Valid	1
#define 	__ExShmemF_Disabled	2

/* Trend flags	*/
#define Ex_TREND_HORIZ			0x00	/* Horizontal trend				*/
#define Ex_TREND_VERT			0x01	/* Vertical trend				*/

/* ExDrawBeveled flags */
#define Ex_BEVEL_SET			0x1000
#define Ex_BEVEL_ARROW			0x2000

#define Ex_BEVEL_SQUARE			0x0000
#define Ex_BEVEL_ROUND			0xC000
#define Ex_BEVEL_CLIP			0x8000

#define Ex_BEVEL_ALEFT			0x2000
#define Ex_BEVEL_ARIGHT			0x6000
#define Ex_BEVEL_AUP			0xA000
#define Ex_BEVEL_ADOWN			0xE000

#define Ex_BEVEL_TYPE_MASK		0xE000
#define Ex_BEVEL_MAX			15


typedef struct pgpulse {
	uint32_t reserved[8]; /* will define later */
} ExPulse;

#if 0
#ifndef __CYGWIN__
/* ExSem typedef */

typedef struct pgsemaphore {
        sem_t *sem;
        char  *name;
        uint32_t flags;
} ExSemaphore;

/* ExSem related flags */

/* Semaphore flags */
#define Ex_SEM_NAMED 0x00000001

/* ExDestroySemaphore flags */
#define Ex_SEM_KEEP	 0x00000001

#endif
#endif

typedef uint32_t ExVidMemTag;
typedef uint32_t ExPluginTag;

typedef struct pg_surface_props {
	uint32_t type;
	ExSize size;
	ExPoint trans;
	unsigned long bpl;
	uint32_t reserved[2];
} ExSurfaceProps;

typedef struct pg_surface ExSurface;

/* ExVidMemDesc struct */
typedef struct {
	ExVidMemTag tag;
	ExSize size;
	unsigned long type;
	uint32_t pitch;
} ExVidMemDesc;

/* Xtended Bevelbox def struct */
typedef struct {
	ExPoint	ul;
	ExPoint	lr;
	short	width;
	short	depth;
	ExColor	ul_flat_color;
	ExColor	lr_flat_color;
	ExColor	light_color;
	ExColor	dark_color;
	ExColor	outline_color;
	ExColor	inline_color;
	int		flags;
} ExBevelBoxDef;

/* Xtended Bevelbox flags */

#define Ex_BVB_FILL					0x00000001
#define Ex_BVB_FULL_GRADIENTS		0x00000002
#define Ex_BVB_DRAW_INLINE			0x00000004
#define Ex_BVB_DRAW_OUTLINE			0x00000008

#define Ex_BVB_DRAW_LEFT			0x00000010
#define Ex_BVB_DRAW_RIGHT			0x00000020
#define Ex_BVB_DRAW_TOP				0x00000040
#define Ex_BVB_DRAW_BOTTOM			0x00000080

#define Ex_BVB_DRAW_TOP_OUTLINE 	0x00000100
#define Ex_BVB_DRAW_BOTTOM_OUTLINE	0x00000200
#define Ex_BVB_DRAW_LEFT_OUTLINE	0x00000400
#define Ex_BVB_DRAW_RIGHT_OUTLINE	0x00000800
#define Ex_BVB_DRAW_TOP_INLINE 		0x00001000
#define Ex_BVB_DRAW_BOTTOM_INLINE	0x00002000
#define Ex_BVB_DRAW_LEFT_INLINE		0x00004000
#define Ex_BVB_DRAW_RIGHT_INLINE	0x00008000

#define Ex_BVB_DRAW_ALL_INLINE	(Ex_BVB_DRAW_LEFT_INLINE | Ex_BVB_DRAW_RIGHT_INLINE | Ex_BVB_DRAW_TOP_INLINE | Ex_BVB_DRAW_BOTTOM_INLINE)
#define Ex_BVB_DRAW_ALL_OUTLINE	(Ex_BVB_DRAW_LEFT_OUTLINE | Ex_BVB_DRAW_RIGHT_OUTLINE | Ex_BVB_DRAW_TOP_OUTLINE | Ex_BVB_DRAW_BOTTOM_OUTLINE)
#define Ex_BVB_DRAW_ALL_BV		(Ex_BVB_DRAW_LEFT | Ex_BVB_DRAW_RIGHT | Ex_BVB_DRAW_TOP | Ex_BVB_DRAW_BOTTOM)
#define Ex_BVB_DRAW_ALL			(Ex_BVB_DRAW_ALL_INLINE | Ex_BVB_DRAW_ALL_OUTLINE | Ex_BVB_DRAW_ALL_BV)
#define Ex_BVB_DRAW_BITS		(Ex_BVB_DRAW_ALL | Ex_BVB_DRAW_OUTLINE | Ex_BVB_DRAW_INLINE | Ex_BVB_FULL_GRADIENTS | Ex_BVB_FILL )

/*
 * Mode for draw operations, all drivers
 *	Ex_SetDrawMode
 */
/*
 Raster Op Defines

 Reverse Polish Notation Defines of ROPS
 This follows Microsofts 256 raster operation
 definitions

 D = Dest Bit
 S = Source Bit
 P = Pattern Bit
 o = bitwise or operation
 a = bitwise and operation
 x = bitwise exclusive or operation
 n = bitwise not operation

 Truth Table
	P	S	D	ropbit
	0	0	0	0
	0	0	1	1
	0	1	0	2
	0	1	1	3
	1	0	0	4
	1	0	1	5
	1	1	0	6
	1	1	1	7

 if the condition in the table is true for
 each test turned on then dst bit=1, else 0

 So: DrawMode CC =  Source Copy
		if ((conditions 2 | 3 | 6 | 7) == 1) on current bits, dst bit=1, else 0
	 DrawMode 66 = S ^ D
		if ((conditions 1 | 2 | 5 | 6) == 1) on current bits, dst bit=1, else 0
	 DrawMode 03 = ~ (P | S)
		if ((conditions 0 | 1) == 1) on current bits, dst bit=1, else 0

 It's a little confusing at first, but it does make sense once you wrap
 your brain around it.

          Name                Rop #            Operation
--------------------------------------------------------------------------*/

/* OLD */
#define Ex_DRAWMODE_OPAQUE		0		/* GXcopy			S		7		R2_COPYPEN */
#define Ex_DRAWMODE_XOR			1		/* GXxor			D ^ S	5		R2_XORPEN */
#define Ex_DRAWMODE_AND			2		/* GXand			D & S	C		R2_MASKPEN */
#define Ex_DRAWMODE_OR			3		/* GXor				D | S	B		R2_MERGEPEN */
/*		Ex_DrawModeXXXX name	value		X				Logic	Mach	MSWin */

/* NEW */
#define Ex_DrawModeZERO			0x0080	/* 0 */
#define Ex_DrawModeDPSoon		0x0180	/* ~ ( (D | (P | S) ) ) */
#define Ex_DrawModeDPSona		0x0280	/* D & ( ~ (P | S) ) */
#define Ex_DrawModePSon			0x0380	/* ~ (P | S) */
#define Ex_DrawModeSDPona		0x0480	/* S & ( ~ (D | P) ) */
#define Ex_DrawModeDPon			0x0580	/* ~ (D | P) */
#define Ex_DrawModePDSxnon		0x0680	/* ~ (P | (~ (D ^ S))) */
#define Ex_DrawModePDSaon		0x0780	/* ~ (P | (D & S)) */
#define Ex_DrawModeSDPnaa		0x0880	/* S & (D & (~ P)) */
#define Ex_DrawModePDSxon		0x0980	/* ~ (P | (D ^ S)) */
#define Ex_DrawModeDPna			0x0A80	/* D & (~ P) */
#define Ex_DrawModePSDnaon		0x0B80	/* ~ (P | (S & (~ D))) */
#define Ex_DrawModeSPna			0x0C80	/* S & (~ P) */
#define Ex_DrawModePDSnaon		0x0D80	/* ~ (P | (D & (~ S))) */
#define Ex_DrawModePDSonon		0x0E80	/* ~ (P | (~(D | S))) */
#define Ex_DrawModePn			0x0F80	/* ~ P */
#define Ex_DrawModePDSona		0x1080	/* P & (~ (D | S)) */
#define Ex_DrawModeDSon			0x1180	/* ~ (D | S) */
#define Ex_DrawModeSDPxnon		0x1280	/* ~ (S | (~ (D ^ P))) */
#define Ex_DrawModeSDPaon		0x1380	/* ~ (S | (D & P)) */
#define Ex_DrawModeDPSxnon		0x1480	/* ~ (D | (~ (P ^ S))) */
#define Ex_DrawModeDPSaon		0x1580	/* ~ (D | (P & S)) */
#define Ex_DrawModePSDPSanaxx	0x1680	/* P ^ (S ^ (D & (~ (P & S)))) */
#define Ex_DrawModeSSPxDSxaxn	0x1780	/* ~ (S ^ ((S ^ P) & (D ^ S))) */
#define Ex_DrawModeSPxPDxa		0x1880	/* (S ^ P) & (P ^ D) */
#define Ex_DrawModeSDPSanaxn	0x1980	/* ~ (S ^ (D & (~ (P & S)))) */
#define Ex_DrawModePDSPaox		0x1A80	/* P ^ (D | (S & P)) */
#define Ex_DrawModeSDPSxaxn		0x1B80	/* ~ (S ^ (D & (P ^ S)))) */
#define Ex_DrawModePSDPaox		0x1C80	/* P ^ (S | (D & P))) */
#define Ex_DrawModeDSPDxaxn		0x1D80	/* ~ (D ^ (S & (P ^ D))) */
#define Ex_DrawModePDSox		0x1E80	/* P ^ (D | S) */
#define Ex_DrawModePDSoan		0x1F80	/* ~ (P & (D | S)) */
#define Ex_DrawModeDPSnaa		0x2080	/* D & (P & (~S)) */
#define Ex_DrawModeSDPxon		0x2180	/* ~ (S | (D ^ P)) */
#define Ex_DrawModeDSna			0x2280	/* ~ (D & S) */
#define Ex_DrawModeSPDnaon		0x2380	/* ~ (S | (P & (~D))) */
#define Ex_DrawModeSPxDSxa		0x2480	/* (S ^ P) & (D ^ S) */
#define Ex_DrawModePDSPanaxn	0x2580	/* ~ (P ^ (D & (~ (S & P)))) */
#define Ex_DrawModeSDPSaox		0x2680	/* S ^ (D | (P & S)) */
#define Ex_DrawModeSDPSxnox		0x2780	/* S ^ (D | (~ (P ^ S))) */
#define Ex_DrawModeDPSxa		0x2880	/* D & (P ^ S) */
#define Ex_DrawModePSDPSaoxxn	0x2980	/* ~ (P ^ (S ^ (D | (P & S)))) */
#define Ex_DrawModeDPSana		0x2A80	/* D & (~ (P & S)) */
#define Ex_DrawModeSSPxPDxaxn	0x2B80	/* ~ (S ^ ((S ^ P) & (P ^ D)) */
#define Ex_DrawModeSPDSoax		0x2C80	/* S ^ (P & (D | S)) */
#define Ex_DrawModePSDnox		0x2D80	/* P ^ (S | (~D)) */
#define Ex_DrawModePSDPxox		0x2E80	/* P ^ (S | (D ^ P)) */
#define Ex_DrawModePSDnoan		0x2F80	/* ~ (P & (S | (~D))) */
#define Ex_DrawModePSna			0x3080	/* P & (~ S) */
#define Ex_DrawModeSDPnaon		0x3180	/* ~ (S | (D & (~P))) */
#define Ex_DrawModeSDPSoox		0x3280	/* S ^ (D | (P | S)) */
#define Ex_DrawModeSn			0x3380	/* ~S */
#define Ex_DrawModeSPDSaox		0x3480	/* S ^ (P | (D & S)) */
#define Ex_DrawModeSPDSxnox		0x3580	/* S ^ (P | (~ (D ^ S))) */
#define Ex_DrawModeSDPox		0x3680	/* S ^ (D | P) */
#define Ex_DrawModeSDPoan		0x3780	/* ~ (S & (D | P)) */
#define Ex_DrawModePSDPoax		0x3880	/* P ^ (S & (D | P))) */
#define Ex_DrawModeSPDnox		0x3980	/* S ^ (P | (~ D))) */
#define Ex_DrawModeSPDSxox		0x3A80	/* S ^ (P | (D ^ S)) */
#define Ex_DrawModeSPDnoan		0x3B80	/* ~ (S & (P | (~ D))) */
#define Ex_DrawModePSx			0x3C80	/* P ^ S */
#define Ex_DrawModeSPDSonox		0x3D80	/* S ^ (P | (~ (D | S))) */
#define Ex_DrawModeSPDSnaox		0x3E80	/* S ^ (P | (D & (~ S))) */
#define Ex_DrawModePSan			0x3F80	/* ~ (P & S) */
#define Ex_DrawModePSDnaa		0x4080	/* P & (S & (~ D)) */
#define Ex_DrawModeDPSxon		0x4180	/* ~ (D | (P ^ S) */
#define Ex_DrawModeSDxPDxa		0x4280	/* (S ^ D) & (P ^ D) */
#define Ex_DrawModeSPDSanaxn	0x4380	/* ~ (S ^ (P & (~ (D & S)))) */
#define Ex_DrawModeSDna			0x4480	/* S & (~ D) */
#define Ex_DrawModeDPSnaon		0x4580	/* ~ (D | (P & (~ S))) */
#define Ex_DrawModeDSPDaox		0x4680	/* D ^ (S | (P & D))) */
#define Ex_DrawModePSDPxaxn		0x4780	/* ~ (P ^ (S & (D ^ P))) */
#define Ex_DrawModeSDPxa		0x4880	/* S & (D ^ P)) */
#define Ex_DrawModePDSPDoaxxn	0x4980	/* ~ (P ^ (D ^ (S & (P | D)))) */
#define Ex_DrawModeDPSDoax		0x4A80	/* D ^ (P & (S | D)) */
#define Ex_DrawModePDSnox		0x4B80	/* P ^ (D | (~ S)) */
#define Ex_DrawModeSDPana		0x4C80	/* S & (~ (D & P)) */
#define Ex_DrawModeSSPxDSxoxn	0x4D80	/* ~ (S ^ ((S ^ P) | (D ^ S))) */
#define Ex_DrawModePDSPxox		0x4E80	/* P ^ (D | (S ^ P)) */
#define Ex_DrawModePDSnoan		0x4F80	/* ~ (P & (D | (~S))) */
#define Ex_DrawModePDna			0x5080	/* (~D) & P */
#define Ex_DrawModeDSPnaon		0x5180	/* ~ (D | (S & (~P))) */
#define Ex_DrawModeDPSDaox		0x5280	/* D ^ (P | (S & D)) */
#define Ex_DrawModeSPDSxaxn		0x5380	/* ~ (S ^ (P & (D ^ S))) */
#define Ex_DrawModeDPSonon		0x5480	/* ~ (D | (~ (P | S))) */
#define Ex_DrawModeDn			0x5580	/* ~ D */
#define Ex_DrawModeDPSox		0x5680	/* D ^ (P | S) */
#define Ex_DrawModeDPSoan		0x5780	/* ~ (D & (P | S)) */
#define Ex_DrawModePDSPoax		0x5880	/* P ^ (D & (S | P)) */
#define Ex_DrawModeDPSnox		0x5980	/* D ^ (P | (~ S)) */
#define Ex_DrawModeDPx			0x5A80	/* D ^ P */
#define Ex_DrawModeDPSDonox		0x5B80	/* D ^ (P | (~ (S | D))) */
#define Ex_DrawModeDPSDxox		0x5C80	/* D ^ (P | (S ^ D)) */
#define Ex_DrawModeDPSnoan		0x5D80	/* ~ (D & (P | (~ S))) */
#define Ex_DrawModeDPSDnaox		0x5E80	/* D ^ (P | (S & (~ D))) */
#define Ex_DrawModeDPan			0x5F80	/* ~ (D & P) */
#define Ex_DrawModePDSxa		0x6080	/* P & (D ^ S) */
#define Ex_DrawModeDSPDSaoxxn	0x6180	/* ~ (D ^ (S ^ (P | (D & S)))) */
#define Ex_DrawModeDSPDoax		0x6280	/* D ^ (S & (P | D)) */
#define Ex_DrawModeSDPnox		0x6380	/* S ^ (D | (~ P)) */
#define Ex_DrawModeSDPSoax		0x6480	/* S ^ (D & (P | S)) */
#define Ex_DrawModeDSPnox		0x6580	/* D ^ (S | (~ P)) */
#define Ex_DrawModeDSx			0x6680	/* D ^ S */
#define Ex_DrawModeSDPSonox		0x6780	/* S ^ (D | (~ (P | S))) */
#define Ex_DrawModeDSPDSonoxxn	0x6880	/* ~ (D ^ (S ^ (P | (~ (D | S))))) */
#define Ex_DrawModePDSxxn		0x6980	/* ~ (P ^ (D ^ S)) */
#define Ex_DrawModeDPSax		0x6A80	/* D ^ (P & S) */
#define Ex_DrawModePSDPSoaxxn	0x6B80	/* ~ (P ^ (S ^ (D & (P | S)))) */
#define Ex_DrawModeSDPax		0x6C80	/* S ^ (D & P) */
#define Ex_DrawModePDSPDoaxx	0x6D80	/* P ^ (D ^ (S & (P | D))) */
#define Ex_DrawModeSDPSnoax		0x6E80	/* S ^ (D & (P | (~ S))) */
#define Ex_DrawModePDSxnan		0x6F80	/* ~ (P & (~ (D ^ S))) */
#define Ex_DrawModePDSana		0x7080	/* P & (~ (D & S)) */
#define Ex_DrawModeSSDxPDxaxn	0x7180	/* ~ (S ^ ((S ^ D) & (P ^ D))) */
#define Ex_DrawModeSDPSxox		0x7280	/* S ^ (D | (P ^ S)) */
#define Ex_DrawModeSDPnoan		0x7380	/* ~ (S & (D | (~P))) */
#define Ex_DrawModeDSPDxox		0x7480	/* D ^ (S | (P ^ D)) */
#define Ex_DrawModeDSPnoan		0x7580	/* ~ (D & (S | (~ P))) */
#define Ex_DrawModeSDPSnaox		0x7680	/* S ^ (D | (P & (~ S))) */
#define Ex_DrawModeDSan			0x7780	/* ~ (D & S) */
#define Ex_DrawModePDSax		0x7880	/* P ^ (D & S) */
#define Ex_DrawModeDSPDSoaxxn	0x7980	/* ~ (D ^ (S ^ (P & (D | S)))) */
#define Ex_DrawModeDPSDnoax		0x7A80	/* D ^ (P & (S | (~ D))) */
#define Ex_DrawModeSDPxnan		0x7B80	/* ~ (S & (~ (D ^ P))) */
#define Ex_DrawModeSPDSnoax		0x7C80	/* S ^ (P & (D | (~ S))) */
#define Ex_DrawModeDPSxnan		0x7D80	/* ~ (D & (~ (P ^ S))) */
#define Ex_DrawModeSPxDSxo		0x7E80	/* (S ^ P) | (D ^ S) */
#define Ex_DrawModeDPSaan		0x7F80	/* ~ (D & (P & S)) */
#define Ex_DrawModeDPSaa		0x8080	/* D & (P & S) */
#define Ex_DrawModeSPxDSxon		0x8180	/* ~ ((P ^ S) | (D ^ S)) */
#define Ex_DrawModeDPSxna		0x8280	/* D & (~ (P ^ S)) */
#define Ex_DrawModeSPDSnoaxn	0x8380	/* ~ (S ^ (P & (D | (~ S)))) */
#define Ex_DrawModeSDPxna		0x8480	/* S & (~ (D ^ P)) */
#define Ex_DrawModePDSPnoaxn	0x8580	/* ~ (P ^ (D & (S | (~ P)))) */
#define Ex_DrawModeDSPDSoaxx	0x8680	/* D ^ (S ^ (P & (D | S))) */
#define Ex_DrawModePDSaxn		0x8780	/* ~ (P ^ (D & S)) */
#define Ex_DrawModeDSa			0x8880	/* D & S */
#define Ex_DrawModeSDPSnaoxn	0x8980	/* ~ (S ^ (D | (P & (~ S)))) */
#define Ex_DrawModeDSPnoa		0x8A80	/* D & (S | (~ P)) */
#define Ex_DrawModeDSPSxoxn		0x8B80	/* ~ (D ^ (S | (P ^ S))) */
#define Ex_DrawModeSDPnoa		0x8C80	/* S & (D | (~ P)) */
#define Ex_DrawModeSDPSxoxn		0x8D80	/* ~ (S ^ (D | (P ^ S))) */
#define Ex_DrawModeSSDxPDxax	0x8E80	/* S ^ ((S ^ D) & (P ^ D)) */
#define Ex_DrawModePDSanan		0x8F80	/* ~ (P & (~ (D & S))) */
#define Ex_DrawModePDSxna		0x9080	/* P & (~ (D ^ S)) */
#define Ex_DrawModeSDPSnoaxn	0x9180	/* ~ (S ^ (D & (P | (~ S)))) */
#define Ex_DrawModeDPSDPoaxx	0x9280	/* D ^ (P ^ (S & (D | P))) */
#define Ex_DrawModeSPDaxn		0x9380	/* ~ (S ^ (P & D)) */
#define Ex_DrawModePSDPSoaxx	0x9480	/* P ^ (S ^ (D & (P | S))) */
#define Ex_DrawModeDPSaxn		0x9580	/* ~ (D ^ (P & S)) */
#define Ex_DrawModeDPSxx		0x9680	/* D ^ (P ^ S) */
#define Ex_DrawModePSDPSonoxx	0x9780	/* P ^ (S ^ (D | (~ (P | S)))) */
#define Ex_DrawModeSDPSonoxn	0x9880	/* ~ (S ^ (D | (~ (P | S)))) */
#define Ex_DrawModeDSxn			0x9980	/* ~ (D ^ S) */
#define Ex_DrawModeDPSnax		0x9A80	/* D ^ (P & (~ S)) */
#define Ex_DrawModeSDPSoaxn		0x9B80	/* ~ (S ^ (D & (P | S))) */
#define Ex_DrawModeSPDnax		0x9C80	/* S ^ (P & (~ D)) */
#define Ex_DrawModeDSPDoaxn		0x9D80	/* ~ (D ^ (S & (P | D))) */
#define Ex_DrawModeDSPDSaoxx	0x9E80	/* D ^ (S ^ (P | (D & S))) */
#define Ex_DrawModePDSxan		0x9F80	/* ~ (P & (D ^ S)) */
#define Ex_DrawModeDPa			0xA080	/* (D & P) */
#define Ex_DrawModePDSPnaoxn	0xA180	/* ~ (P ^ (D | (S & (~ P)))) */
#define Ex_DrawModeDPSnoa		0xA280	/* D & (P | (~ S)) */
#define Ex_DrawModeDPSDxoxn		0xA380	/* ~ (D ^ (P | (S ^ D))) */
#define Ex_DrawModePDSPonoxn	0xA480	/* ~ (P ^ (D | (~ (S | P)))) */
#define Ex_DrawModePDxn			0xA580	/* ~ (P ^ D) */
#define Ex_DrawModeDSPnax		0xA680	/* D ^ (S & (~ P)) */
#define Ex_DrawModePDSPoaxn		0xA780	/* ~ (P ^ (D & (S | P))) */
#define Ex_DrawModeDPSoa		0xA880	/* D & (P | S) */
#define Ex_DrawModeDPSoxn		0xA980	/* ~ (D ^ (P | S)) */
#define Ex_DrawModeD			0xAA80	/* D */
#define Ex_DrawModeDPSono		0xAB80	/* D | (~ (P | S)) */
#define Ex_DrawModeSPDSxax		0xAC80	/* S ^ (P & (D ^ S)) */
#define Ex_DrawModeDPSDaoxn		0xAD80	/* ~ (D ^ (P | (S & D))) */
#define Ex_DrawModeDSPnao		0xAE80	/* D | (S & (~ P)) */
#define Ex_DrawModeDPno			0xAF80	/* D | (~ P) */
#define Ex_DrawModePDSnoa		0xB080	/* P & (D | (~ S)) */
#define Ex_DrawModePDSPxoxn		0xB180	/* ~ (P ^ (D | (S ^ P))) */
#define Ex_DrawModeSSPxDSxox	0xB280	/* S ^ ((S ^ P) | (D ^ S)) */
#define Ex_DrawModeSDPanan		0xB380	/* ~ (S & (~ (D & P))) */
#define Ex_DrawModePSDnax		0xB480	/* P ^ (S & (~ D)) */
#define Ex_DrawModeDPSDoaxn		0xB580	/* ~ (D ^ (P & (S | D))) */
#define Ex_DrawModeDPSDPaoxx	0xB680	/* D ^ (P ^ (S | (D & P))) */
#define Ex_DrawModeSDPxan		0xB780	/* ~ (S & (D ^ P)) */
#define Ex_DrawModePSDPxax		0xB880	/* P ^ (S & (D ^ P)) */
#define Ex_DrawModeDSPDaoxn		0xB980	/* ~ (D ^ (S | (P & D))) */
#define Ex_DrawModeDPSnao		0xBA80	/* D | (P & (~ S)) */
#define Ex_DrawModeDSno			0xBB80	/* D | (~ S) */
#define Ex_DrawModeSPDSanax		0xBC80	/* S ^ (P & (~ (D & S))) */
#define Ex_DrawModeSDxPDxan		0xBD80	/* ~ ((S ^ D) & (P ^ D)) */
#define Ex_DrawModeDPSxo		0xBE80	/* D | (P ^ S) */
#define Ex_DrawModeDPSano		0xBF80	/* D | (~ (P & S)) */
#define Ex_DrawModePSa			0xC080	/* P & S */
#define Ex_DrawModeSPDSnaoxn	0xC180	/* ~ (S ^ (P | (D & (~ S)))) */
#define Ex_DrawModeSPDSonoxn	0xC280	/* ~ (S ^ (P | (~ (D | S)))) */
#define Ex_DrawModePSxn			0xC380	/* ~ (P ^ S) */
#define Ex_DrawModeSPDnoa		0xC480	/* S & (P | (~ D)) */
#define Ex_DrawModeSPDSxoxn		0xC580	/* ~ (S ^ (P | (D ^ S))) */
#define Ex_DrawModeSDPnax		0xC680	/* S ^ (D & (~ P)) */
#define Ex_DrawModePSDPoaxn		0xC780	/* ~ (P ^ (S & (D | P))) */
#define Ex_DrawModeSDPoa		0xC880	/* S & (D | P) */
#define Ex_DrawModeSPDoxn		0xC980	/* ~ (S ^ (P | D)) */
#define Ex_DrawModeDPSDxax		0xCA80	/* D ^ (P & (S ^ D)) */
#define Ex_DrawModeSPDSaoxn		0xCB80	/* ~ (S ^ (P | (D & S))) */
#define Ex_DrawModeS			0xCC80	/* S */
#define Ex_DrawModeSDPono		0xCD80	/* S | (~ (D | P)) */
#define Ex_DrawModeSDPnao		0xCE80	/* S | (D & (~ P)) */
#define Ex_DrawModeSPno			0xCF80	/* S | (~ P) */
#define Ex_DrawModePSDnoa		0xD080	/* P & (S | (~ D)) */
#define Ex_DrawModePSDPxoxn		0xD180	/* ~ (P ^ (S | (D ^ P))) */
#define Ex_DrawModePDSnax		0xD280	/* P ^ (D & (~ S)) */
#define Ex_DrawModeSPDSoaxn		0xD380	/* ~ (S ^ (P & (D | S))) */
#define Ex_DrawModeSSPxPDxax	0xD480	/* S ^ ((S ^ P) & (P ^ D)) */
#define Ex_DrawModeDPSanan		0xD580	/* ~ (D & (~ (P & S))) */
#define Ex_DrawModePSDPSaoxx	0xD680	/* P ^ (S ^ (D | (P & S))) */
#define Ex_DrawModeDPSxan		0xD780	/* ~ (D & (P ^ S)) */
#define Ex_DrawModePDSPxax		0xD880	/* P ^ (D & (S ^ P)) */
#define Ex_DrawModeSDPSaoxn		0xD980	/* ~ (S ^ (D | (P & S))) */
#define Ex_DrawModeDPSDanax		0xDA80	/* D ^ (P & (~ (S & D))) */
#define Ex_DrawModeSPxDSxan		0xDB80	/* ~ ((S ^ P) & (D ^ S)) */
#define Ex_DrawModeSPDnao		0xDC80	/* S | (P & (~ D)) */
#define Ex_DrawModeSDno			0xDD80	/* S | (~ D) */
#define Ex_DrawModeSDPxo		0xDE80	/* S | (D ^ P) */
#define Ex_DrawModeSDPano		0xDF80	/* S | (~ (D & P)) */
#define Ex_DrawModePDSoa		0xE080	/* P & (D | S) */
#define Ex_DrawModePDSoxn		0xE180	/* ~ (P ^ (D | S)) */
#define Ex_DrawModeDSPDxax		0xE280	/* D ^ (S & (P ^ D)) */
#define Ex_DrawModePSDPaoxn		0xE380	/* ~ (P ^ (S | (D & P))) */
#define Ex_DrawModeSDPSxax		0xE480	/* S ^ (S & (P ^ S)) */
#define Ex_DrawModePDSPaoxn		0xE580	/* ~ (P ^ (D | (S & P))) */
#define Ex_DrawModeSDPSanax		0xE680	/* S ^ (D & (~ (P & S))) */
#define Ex_DrawModeSPxDPxan		0xE780	/* ~ ((S ^ P) & (D ^ P)) */
#define Ex_DrawModeSSPxDSxax	0xE880	/* S ^ ((S ^ P) & (D ^ S)) */
#define Ex_DrawModeDSPDSanaxxn	0xE980	/* ~ (D ^ (S ^ (P & (~ (D & S))))) */
#define Ex_DrawModeDPSao		0xEA80	/* D | (P & S) */
#define Ex_DrawModeDPSxno		0xEB80	/* D | (~ (P ^ S)) */
#define Ex_DrawModeSDPao		0xEC80	/* S | (D & P) */
#define Ex_DrawModeSDPxno		0xED80	/* S | (~ (D ^ P)) */
#define Ex_DrawModeDSo			0xEE80	/* D | S */
#define Ex_DrawModeSDPnoo		0xEF80	/* S | (D | (~ P)) */
#define Ex_DrawModeP			0xF080	/* P */
#define Ex_DrawModePDSono		0xF180	/* P | (~ (D | S)) */
#define Ex_DrawModePDSnao		0xF280	/* P | (D & (~ S)) */
#define Ex_DrawModePSno			0xF380	/* P | (~ S) */
#define Ex_DrawModePSDnao		0xF480	/* P | (S & (~ D)) */
#define Ex_DrawModePDno			0xF580	/* P | (~ D) */
#define Ex_DrawModePDSxo		0xF680	/* P | (D ^ S) */
#define Ex_DrawModePDSano		0xF780	/* P | (~ (D & S)) */
#define Ex_DrawModePDSao		0xF880	/* P | (D & S) */
#define Ex_DrawModePDSxno		0xF980	/* P | (~ (D ^ S)) */
#define Ex_DrawModeDPo			0xFA80	/* D | P */
#define Ex_DrawModeDPSnoo		0xFB80	/* D | (P | (~ S)) */
#define Ex_DrawModePSo			0xFC80	/* P | S */
#define Ex_DrawModePSDnoo		0xFD80	/* P | (S | (~ D)) */
#define Ex_DrawModeDPSoo		0xFE80	/* D | (P | S) */
#define Ex_DrawModeONE			0xFF80	/* 1 */

/* New ROP Convenience Defines */
#define Ex_DrawModeBLACK		Ex_DrawModeZERO
#define Ex_DrawModeWHITE		Ex_DrawModeONE

#define Ex_DrawModeSRCCOPY		Ex_DrawModeS
#define Ex_DrawModeSRCINVERT	Ex_DrawModeSn

#define Ex_DrawModePATCOPY		Ex_DrawModeP
#define Ex_DrawModePATINVERT	Ex_DrawModePn

#define Ex_DrawModeNOP			Ex_DrawModeD
#define Ex_DrawModeDSTINVERT	Ex_DrawModeDn

#define Ex_DrawModeSRCXOR		Ex_DrawModeDSx
#define Ex_DrawModePATXOR		Ex_DrawModePDx
#define Ex_DrawModeSRCAND		Ex_DrawModeDSa
#define Ex_DrawModePATAND		Ex_DrawModePDa
#define Ex_DrawModeSRCOR		Ex_DrawModeDSo
#define Ex_DrawModePATOR		Ex_DrawModePDo

/////////////////////////////////////////////////////////////////////////////
// Graphics macro functions

#define _ExSWAPRGB(c)			(((c) & 0xFF00FF00) | ((c >> 16) & 0x000000FF) | ((c << 16) & 0x00FF0000))
#define _ExSWAPPRGB(c)			_ExSWAPRGB(c)
#define _ExSWAPARGB(c)			(((c >> 24) & 0x000000FF) | ((c >> 16) & 0x000000FF) | ((c) & 0x0000FF00) | ((c << 16) & 0x00FF0000))

/* Macros for manipulating color values */
#define ExRGB(r,g,b)			(((ExColor)((r) & 0xFF) << 16) | ((ExColor)((g) & 0xFF) << 8) | (ExColor)((b) & 0xFF))
#define ExRGBA(r,g,b,a)			(((ExColor)((r) & 0xFF) << 16) | ((ExColor)((g) & 0xFF) << 8) | (ExColor)((b) & 0xFF) | ((ExColor)((a) & 0xFF) << 24))
#define ExARGB(a,r,g,b)			(((ExColor)((a) & 0xFF) << 24) | ((ExColor)((r) & 0xFF) << 16) | ((ExColor)((g) & 0xFF) << 8) | (ExColor)((b) & 0xFF))
#define ExCMY(c,m,y)			(ExRGB( c, m, y ) ^ 0xFFFFFF)
#define ExCMYK(c,m,y,k)			ExRGB(					\
								0xff ^ min(c + k,255),	\
								0xff ^ min(m + k,255),	\
								0xff ^ min(y + k,255))
#define ExCMYK2RGB(a)			ExCMYK((a).c,(a).m,(a).y,(a).k)
#define ExGray(v)				(ExRGB( v, v, v ))
#define ExGrey(v)				ExGray(v)
#define ExBlueValue(c)			((int)((c) & 0xFF))
#define ExGreenValue(c)			((int)(((c) >> 8) & 0xFF))
#define ExRedValue(c)			((int)(((c) >> 16) & 0xFF))
#define ExAlphaValue(c)			((int)(((c) >> 24) & 0xFF))
#define ExBValue(c)				((int)((c) & 0xFF))
#define ExGValue(c)				((int)(((c) >> 8) & 0xFF))
#define ExRValue(c)				((int)(((c) >> 16) & 0xFF))
#define ExAValue(c)				((int)(((c) >> 24) & 0xFF))
#define ExGreyValue(c)			(((ExRedValue( c ) * 77) + (ExGreenValue( c ) * 151) + (ExBlueValue( c ) * 28)) >> 8)
#define ExGrayValue(c)			(((ExRedValue( c ) * 77) + (ExGreenValue( c ) * 151) + (ExBlueValue( c ) * 28)) >> 8)

/* Macros for manipulating 16-bit color values (565) */
#define Ex565to8888(c)			((((c) & 0x1F) << 3) | (((c) & 0x7E0) << 5) | (((c) & 0xF800) << 8))
#define Ex8888to565(c)			((((c) & 0xF8) >> 3) | (((c) & 0xFC00) >> 5) | (((c) & 0xF80000) >> 8))
#define ExRGB565(r,g,b)			((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | (((b) & 0xF8) >> 3))
#define ExBlueValue565(c)		(((c) & 0x1F) << 3)
#define ExGreenValue565(c)		(((c) & 0x7E0) >> 3)
#define ExRedValue565(c)		(((c) & 0xF800) >> 8)

/* Macros for manipulating 16-bit color values (555) */
#define Ex555to8888(c)			((((c) & 0x1F) << 3) | (((c) & 0x3E0) << 6) | (((c) & 0x7C00) << 9))
#define Ex8888to555(c)			((((c) & 0xF8) >> 3) | (((c) & 0xF800) >> 6) | (((c) & 0xF80000) >> 9))
#define ExRGB555(r,g,b)			((((r) & 0xF8) << 7) | (((g) & 0xF8) << 2) | (((b) & 0xF8) >> 3))
#define ExBlueValue555(c)		ExBlueValue565( c )
#define ExGreenValue555(c)		(((c) & 0x3E0) >> 2)
#define ExRedValue555(c)		(((c) & 0x7C00) >> 7)

/* Macros for manipulating 16-bit color values (555) */
#define Ex1555to8888(c)			((((c) & 0x80) << 16) |  (((c) & 0x1F) << 3) | (((c) & 0x3E0) << 6) | (((c) & 0x7C00) << 9))
#define Ex8888to1555(c)			((((c) & 0x80000000) >> 16) | (((c) & 0xF8) >> 3) | (((c) & 0xF800) >> 6) | (((c) & 0xF80000) >> 9))
#define ExRGB1555(a,r,g,b)		((((a) & 0x80) << 8) | (((r) & 0xF8) << 7) | (((g) & 0xF8) << 2) | (((b) & 0xF8) >> 3))
#define ExAlphaValue1555(c)		(((c) & 0x8000) >> 8)
#define ExBlueValue1555(c)		ExBlueValue565( c )
#define ExGreenValue1555(c)		(((c) & 0x3E0) >> 2)
#define ExRedValue1555(c)		(((c) & 0x7C00) >> 7)

/* Macros for manipulating 16-bit color values (444) */
#define Ex444to8888(c)			((((c) & 0xF) << 4) | (((c) & 0xF0) << 8) | (((c) & 0xF00) << 12))
#define Ex8888to444(c)			((((c) & 0xF0) >> 4) | (((c) & 0xF000) >> 8) | (((c) & 0xF00000) >> 12))
#define ExRGB444(r,g,b)			((((r) & 0xF0) << 4) | ((g) & 0xF0) |  (((b) & 0xF0) >> 4))
#define ExBlueValue444(c)		(((c) & 0xF) << 4)
#define ExGreenValue444(c)		((c) & 0xF0)
#define ExRedValue444(c)		(((c) & 0xF00) >> 4)

#define Ex4444to8888(c)			((((c) & 0xF) << 4) | (((c) & 0xF0) << 8) | (((c) & 0xF00) << 12) | (((c) & 0xF000) << 16))
#define Ex8888to4444(c)			((((c) & 0xF0) >> 4) | (((c) & 0xF000) >> 8) | (((c) & 0xF00000) >> 12) | (((c) & 0xF0000000) >> 16))
#define ExRGB4444(a,r,g,b)		((((a) & 0xF0) << 8) | (((r) & 0xF0) << 4) | ((g) & 0xF0) |  (((b) & 0xF0) >> 4))
#define ExBlueValue4444(c)		(((c) & 0xF) << 4)
#define ExGreenValue4444(c)		((c) & 0xF0)
#define ExRedValue4444(c)		(((c) & 0xF00) >> 4)
#define ExAlphaValue4444(c)		(((c) & 0xF000) >> 8)

#define ExLighterColor(c)		(ExRGB( (0xff-((0xff-ExRedValue( c )) >> 1)),	\
								(0xff-((0xff-ExGreenValue( c )) >> 1)),			\
								(0xff-((0xff-ExBlueValue( c )) >> 1)) ) )

#define ExALighterColor(c)		(ExARGB(ExAlphaValue(c), \
								(0xff - ((0xff - ExRedValue(c)) >> 1)), \
								(0xff - ((0xff - ExGreenValue(c)) >> 1)), \
								(0xff - ((0xff - ExBlueValue(c)) >> 1))))

#define ExDarkerColor(c)		(ExRGB( (ExRedValue( c ) >> 1),		\
								(ExGreenValue( c ) >> 1),			\
								(ExBlueValue( c ) >> 1) ) )

#define ExADarkerColor(c)		(ExARGB(ExAlphaValue(c), \
								(ExRedValue(c) >> 1),\
								(ExGreenValue(c) >> 1),\
								(ExBlueValue(c) >> 1)))

#define ExAverageColor(a,b)		(ExRGB( ((ExRedValue( a ) >> 1) + (ExRedValue( b ) >> 1)),	\
								((ExGreenValue( a ) >> 1) + (ExGreenValue( b ) >> 1)),		\
								((ExBlueValue( a ) >> 1) + (ExBlueValue( b ) >> 1)) ) )

#define ExAAverageColor(a,b)	(ExARGB(ExAlphaValue(c), \
								((ExRedValue( a ) >> 1) + (ExRedValue( b ) >> 1)), \
								((ExGreenValue( a ) >> 1) + (ExGreenValue( b ) >> 1)), \
								((ExBlueValue( a ) >> 1) + (ExBlueValue( b ) >> 1))))


/* convert rgb to/from channels using color model */

#define ExCalcRGB(m,c,r)		((m)->compose_f(c,r))
#define ExCalcChannels(m,r,c)	((m)->decompose_f(r,c))

#define ExCMChannelAbbrev(m,c)	((m)->channels[c].name ? *((m)->channels[c].name) : (c) + '0')

/* macro for identifying custom color spaces */

#define Ex_CM_CUSTOM_ID(x)		(((x) & 0xdf) + 32)

/* adjust only single channel when setting color resources */

#define ExSetChannel(c,v)		((ulong_t)((((c) & 3) << 16) | ((v) & 0xffff) | 0xc0000000))
#define ExAdjustChannel(c,v)	((ulong_t)((((c) & 3) << 16) | (((v) < 0 ? (-(v)) : ((v) | 0x20000000)) & 0x2000ffff) | 0x80000000))

/////////////////////////////////////////////////////////////////////////////
// TBD

#define MAX_FONT_TAG 80
/* Limits */
#define Ex_MAX_FONT_LEN		16
#define _Ex_MAX_DATA_MX		63

/* Defines for the yet to be named super cool blt */
typedef struct _pg_offscreen_blit_info {
	long unsigned	src_id;
	long unsigned	dest_id;
	ExRect			src_rect;
	ExRect			dest_rect;
} ExOffscreenBlitInfo;

/* Chroma Key BitBlt Operations */
#if 0
#define Ex_CHROMA_SRC_KEY 		0x00000000
#define Ex_CHROMA_DEST_KEY 		0x00000001
#define Ex_CHROMA_NOT_SRC_KEY 	0x00000002
#define Ex_CHROMA_NOT_DST_KEY	0x00000003
#else
#define Ex_CHROMA_SRC_MATCH		0
#define Ex_CHROMA_DEST_MATCH	1
#define Ex_CHROMA_DRAW			0
#define Ex_CHROMA_NODRAW		2
#endif
#define Ex_ENABLE_CHROMA		0x80000000

/* Hardware Scaling */
#define Ex_STRETCH_BLT			0x00000008

/* Wait for V_SYNC */
#define Ex_WAIT_VSYNC			0x00000010

/*
 * Palette Modes - ExSetPalette
 */
#define Ex_PALSET_TYPEMASK		0x0F
#define Ex_PALSET_SOFT			0x00
#define Ex_PALSET_HARD			0x01
#define Ex_PALSET_HARDLOCKED	0x02
#define Ex_PALSET_GLOBAL		0x03
#define Ex_PALSET_HARDINACTIVE	0x05
#define Ex_PALSET_FORCE_EXPOSE	0x80

/*
 * ExDrawExImagemx flags
 */
#define  Ex_GHOST	0x01000000

/*
 * Bitmap array types
 *	ExDrawBitmap
 */
#define Ex_BITMAP_TRANSPARENT	0xFF	/* Bitmap transparent backfill */
#define Ex_BITMAP_BACKFILL		0xFE	/* Bitmap backfill */

/*
 * Image array types
 *	ExDrawImage
 */
#define Ex_IMAGE_CLASS_MASK		0x38
#define Ex_IMAGE_CLASS_PALETTE	0x10
#define Ex_IMAGE_CLASS_GRADIENT	0x18
#define Ex_IMAGE_CLASS_BLEND	0x08
#define Ex_IMAGE_CLASS_DIRECT	0x20

#define Ex_IMAGE_PALETTE_BYTE	0x10	/* IIIIIIII */
#define Ex_IMAGE_BYTE_PALETTE	Ex_IMAGE_PALETTE_BYTE
#define Ex_IMAGE_PALETTE_NIBBLE	0x11	/* IIIIiiii (I first, i second ) */
#define Ex_IMAGE_NIBBLE_PALETTE	Ex_IMAGE_PALETTE_NIBBLE
#define Ex_IMAGE_PALETTE_BYTE_TRANSLATED	0x12 /* IIIIIIII (indexes to display native palette) */
#define Ex_IMAGE_TRANSLATED_BYTE_PALETTE Ex_IMAGE_PALETTE_BYTE_TRANSLATED
#define Ex_IMAGE_GRADIENT_BYTE	0x18
#define Ex_IMAGE_GRADIENT_NIBBLE 0x19
#define Ex_IMAGE_GBLEND_BYTE	0x08
#define Ex_IMAGE_GBLEND_NIBBLE	0x09
#define Ex_IMAGE_DBLEND_SHORT	0x0A
#define Ex_IMAGE_DBLEND_LONG	0x0B
#define Ex_IMAGE_DIRECT_8888	0x20	/* AAAAAAAARRRRRRRRGGGGGGGGBBBBBBBB */
#define Ex_IMAGE_DIRECT_888		0x21	/* RRRRRRRRGGGGGGGGBBBBBBBB */
#define Ex_IMAGE_DIRECT_565		0x22	/* RRRRRGGGGGGBBBBB */
#define Ex_IMAGE_DIRECT_555		0x23	/* xRRRRRGGGGGBBBBB	*/
#define Ex_IMAGE_DIRECT_444		0x24	/* xxxxRRRRGGGGBBBB	*/
#define Ex_IMAGE_DIRECT_4444	0x25	/* AAAARRRRGGGGBBBB	*/
#define Ex_IMAGE_DIRECT_1555	0x26	/* ARRRRRGGGGGBBBBB */
#define Ex_IMAGE_FIRST_TIME		0x10000l

typedef char* ExPattern;

typedef struct {
	unsigned short	hue;
	unsigned char	sat, vid;
} ExColorHSV;

typedef struct {
	unsigned char c,m,y,k;
} ExColorCMYK;

/* Some common colors */
#define Ex_TRANSPARENT		((ExColor)0xFFFFFFFF)
#define Ex_INVERT_COLOR		((ExColor)0xFFFFFFFE)
#define Ex_MIX_COLOR		((ExColor)0x1000000)
#define Ex_INDEX_COLOR		((ExColor)0x2000000)
#define Ex_DEVICE_COLOR		((ExColor)0x4000000)
#define ExColorByIndex( v )	(Ex_INDEX_COLOR | ((v) & 0xFF))
#define Ex_CLOSE_COLOR		((ExColor)0x4000000)
#define Ex_DEFAULT_WM_COLOR	((ExColor)0xFFFFFFFD)

#define Ex_BLACK			ExGrey( 0 )
#define Ex_WHITE			ExGrey( 255 )
#define Ex_LGREY			ExGrey( 216 )
#define Ex_GREY				ExGrey( 192 )
#define Ex_MGREY			ExGrey( 144 )
#define Ex_DGREY			ExGrey( 96 )
#define Ex_RED				ExRGB( 255, 0, 0 )
#define Ex_GREEN			ExRGB( 0, 255, 0 )
#define Ex_BLUE				ExRGB( 0, 0, 255 )
#define Ex_YELLOW			ExRGB( 255, 255, 0 )
#define Ex_MAGENTA			ExRGB( 255, 0, 255 )
#define Ex_CYAN				ExRGB( 0, 255, 255 )
#define Ex_CELIDON			(ExRGB( 39, 176, 136 ) | Ex_MIX_COLOR)

#define Ex_WINDOWGREEN		ExRGB( 0, 128, 112 )
#define Ex_BALLOONCOLOR		ExRGB( 254, 255, 177 )

#define Ex_GRAY				Ex_GREY
#define Ex_MGRAY			Ex_MGREY
#define Ex_DGRAY			Ex_DGREY

#define Ex_DGREEN			ExRGB( 0, 160, 0 )
#define Ex_DCYAN			ExRGB( 0, 128, 160 )
#define Ex_DBLUE			ExRGB( 0, 0, 160 )
#define Ex_BROWN			ExRGB( 96, 54, 0 )
#define Ex_PURPLE			ExRGB( 133, 0, 182 )

/* The standard VGA palette */
#define Ex_VGA0				ExRGB( 0, 0, 0 )
#define Ex_VGA1				ExRGB( 0, 0, 168 )
#define Ex_VGA2				ExRGB( 0, 168, 0 )
#define Ex_VGA3				ExRGB( 0, 168, 168 )
#define Ex_VGA4				ExRGB( 168, 0, 0 )
#define Ex_VGA5				ExRGB( 168, 0, 168 )
#define Ex_VGA6				ExRGB( 168, 84, 0 )
#define Ex_VGA7				ExRGB( 168, 168, 168 )
#define Ex_VGA8				ExRGB( 84, 84, 84 )
#define Ex_VGA9				ExRGB( 84, 84, 255 )
#define Ex_VGAA				ExRGB( 84, 255, 84 )
#define Ex_VGAB				ExRGB( 84, 255, 255 )
#define Ex_VGAC				ExRGB( 255, 84, 84 )
#define Ex_VGAD				ExRGB( 255, 84, 255 )
#define Ex_VGAE				ExRGB( 255, 255, 84 )
#define Ex_VGAF				ExRGB( 255, 255, 255 )

/* Some useful patterns */
#define Ex_PAT_DEFAULT		NULL
#define Ex_PAT_NONE			((ExPattern) "\x00\x00\x00\x00\x00\x00\x00\x00")
#define Ex_PAT_FULL			((ExPattern) "\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF")
#define Ex_PAT_HALF			((ExPattern) "\xAA\x55\xAA\x55\xAA\x55\xAA\x55")
#define Ex_PAT_CHECKB8		((ExPattern) "\xF0\xF0\xF0\xF0\x0F\x0F\x0F\x0F")
#define Ex_PAT_CHECKB4		((ExPattern) "\xCC\xCC\x33\x33\xCC\xCC\x33\x33")
#define Ex_PAT_BACK_HALF	((ExPattern) "\x55\xAA\x55\xAA\x55\xAA\x55\xAA")
#define Ex_PAT_DIAMOND		((ExPattern) "\x10\x38\x7C\xFE\x7C\x38\x10\x00")
#define Ex_PAT_HORIZ8		((ExPattern) "\xFF\x00\x00\x00\x00\x00\x00\x00")
#define Ex_PAT_HORIZ4		((ExPattern) "\xFF\x00\x00\x00\xFF\x00\x00\x00")
#define Ex_PAT_HORIZ2		((ExPattern) "\xFF\x00\xFF\x00\xFF\x00\xFF\x00")
#define Ex_PAT_VERT8		((ExPattern) "\x80\x80\x80\x80\x80\x80\x80\x80")
#define Ex_PAT_VERT4		((ExPattern) "\x88\x88\x88\x88\x88\x88\x88\x88")
#define Ex_PAT_VERT2		((ExPattern) "\xAA\xAA\xAA\xAA\xAA\xAA\xAA\xAA")
#define Ex_PAT_DIAGF8		((ExPattern) "\x80\x01\x02\x04\x08\x10\x20\x40")
#define Ex_PAT_DIAGF4		((ExPattern) "\x88\x11\x22\x44\x88\x11\x22\x44")
#define Ex_PAT_DIAGB8		((ExPattern) "\x80\x40\x20\x10\x08\x04\x02\x01")
#define Ex_PAT_DIAGB4		((ExPattern) "\x88\x44\x22\x11\x88\x44\x22\x11")
#define Ex_PAT_BRICK		((ExPattern) "\x20\x20\xFF\x02\x02\x02\xFF\x20")
#define Ex_PAT_WEAVE		((ExPattern) "\x3E\x1D\x88\xD1\xE3\xC5\x88\x5C")
#define Ex_PAT_RXHATCH8		((ExPattern) "\xFF\x80\x80\x80\x80\x80\x80\x80")
#define Ex_PAT_RXHATCH4		((ExPattern) "\xFF\x88\x88\x88\xFF\x88\x88\x88")
#define Ex_PAT_RXHATCH2		((ExPattern) "\xFF\xAA\xFF\xAA\xFF\xAA\xFF\xAA")
#define Ex_PAT_DXHATCH8		((ExPattern) "\x80\x41\x22\x14\x08\x14\x22\x41")
#define Ex_PAT_DXHATCH4		((ExPattern) "\x88\x55\x22\x55\x88\x55\x22\x55")

/*
 *	Flags used for various commands
 */

#define Ex_RELATIVE			(0x01 << 8)
#define Ex_CENTER_BASED		(0x00 << 8)
#define Ex_EXTENT_BASED		(0x01 << 8)
#define Ex_CLOSED			(0x10 << 8)
#define Ex_BACK_FILL		(0x01 << 8)
#define Ex_SMART_BLIT		(0x01 << 8)
#define Ex_EXPOSE_SOURCE	(0x02 << 8)
#define Ex_REPBM_ALTERNATE	(0x10ul<<16)

/*
 * Stroke and Fill rules
 *	ExDrawPolygon
 */
#define 	Ex_POLY_STROKE				Ex_DRAW_STROKE
#define 	Ex_POLY_STROKE_CLOSED		Ex_DRAW_STROKE | Ex_CLOSED
#define 	Ex_POLY_FILL				Ex_DRAW_FILL
#define 	Ex_POLY_RELATIVE			Ex_RELATIVE
#define 	Ex_REL_POLY_STROKE			(Ex_POLY_STROKE | Ex_POLY_RELATIVE)
#define 	Ex_REL_POLY_STROKE_CLOSED	(Ex_POLY_STROKE_CLOSED | Ex_POLY_RELATIVE)
#define 	Ex_REL_POLY_FILL			(Ex_POLY_FILL | Ex_POLY_RELATIVE)

/*
 * Draw arc flags
 *	ExDrawArc
 */
#define Ex_ARC_CHORD	(0x00 << 8)
#define Ex_ARC_PIE		(0x10 << 8)
#define Ex_ARC			(0x20 << 8)
#define Ex_ARC_FILL		Ex_DRAW_FILL
#define Ex_ARC_STROKE	Ex_DRAW_STROKE

#define 	Ex_ARC_STROKE_CHORD		Ex_DRAW_STROKE | Ex_ARC_CHORD
#define 	Ex_ARC_STROKE_PIE		Ex_DRAW_STROKE | Ex_ARC_PIE
#define 	Ex_ARC_STROKE_ARC		Ex_DRAW_STROKE | Ex_ARC
#define 	Ex_ARC_FILL_CHORD		Ex_DRAW_STROKE | Ex_ARC_CHORD
#define 	Ex_ARC_FILL_PIE			Ex_DRAW_FILL | Ex_ARC_PIE

/*
 * Line Joins - only relevant for lines thicker than 1 pixel
 *	ExSetLineJoin
 */
#define 	Ex_MITER_JOIN				0x00		/* default */
#define 	Ex_ROUND_JOIN				0x01
#define 	Ex_BEVEL_JOIN				0x02
#define 	Ex_QROUND_JOIN				0x03
#define 	Ex_BUTT_JOIN				0x04

/*
 * Line Caps - only relevant for lines thicker than 1 pixel
 *	ExSetLineCap
 */
#define 	Ex_BUTT_CAP					0x00		/* default */
#define 	Ex_ROUND_CAP				0x01
#define 	Ex_SQUARE_CAP				0x02
#define 	Ex_POINT_CAP				0x03

/*
 * Line dashing flags
 *	ExSetLineDash
 */
#define 	Ex_DASH_INVERT				0x40
#define 	Ex_DASH_SLOPE_ADJ			0x80

/*
 * Text Underline Flags
 */

#define Ex_DOUBLE_UNDERLINE	0x10

/*
 * Extended Text Flags
 * 0x01 is reserved for _ExGC_ExtendedFlagsSet.
 */
#define Ex_TEXT_SIMPLE_METRICS  0x02

/*
 * Text Justification Flags
 */

#define Ex_TEXT_UTF16CHAR (0x04 << 8)

/*******************************************************/
/* Fix a misunderstanding.                             */
/* It is either UTF-8, UTF-16 (UCS2), or UTF-32 (UCS2) */
/*******************************************************/

#define       Ex_TEXT_UTF2CHAR Ex_TEXT_UTF16CHAR  /* This is wrong, but history prevails. */
/*#define     Ex_TEXT_UTF32CHAR       (0x02 << 8)*/

#define       Ex_TEXT_WIDECHAR        (Ex_TEXT_UTF16CHAR)
/*#define     Ex_TEXT_VWIDECHAR       (Ex_TEXT_UTF32CHAR) */

/*#define Ex_TEXT_TERMCHAR		(0x06 << 8) */
#define Ex_TEXT_SIZE_HINT		(0x02 << 8)
#define Ex_TEXT_AREA			(0x08 << 8)

#define Ex_TEXT_ELLIPSIS		0x01
#define Ex_TEXT_ELLIPSIS_MIDDLE	0x02
#define Ex_TEXT_ELLIPSIS_INVERT	0x04

#define Ex_TEXT_LEFT			(0x10 << 8)
#define Ex_TEXT_RIGHT			(0x20 << 8)
#define Ex_TEXT_CENTER			( Ex_TEXT_LEFT | Ex_TEXT_RIGHT )
#define Ex_TEXT_TOP				(0x40 << 8)
#define Ex_TEXT_BOTTOM			(0x80 << 8)
#define Ex_TEXT_MIDDLE			( Ex_TEXT_TOP | Ex_TEXT_BOTTOM )

typedef struct {
	unsigned int c:16;
	unsigned int FGColor:4;
	unsigned int BGColor:4;
	unsigned int Highlight:1;
	unsigned int Blinking:1;
	unsigned int Underline:1;
	unsigned int ReverseVideo:1;
	unsigned int Italic:1;
	unsigned int Bold:1;
	unsigned int User:1;
	unsigned int Selected:1;
} ExTermChar;

/*
 * Color compare operators, Photon.mach specific
 *	ExSetAuxFn
 */
#define 	Ex_OVRFN_FALSE		0		/* default */
#define 	Ex_OVRFN_TRUE		1		/* don't draw */
#define 	Ex_OVRFN_GE			2
#define 	Ex_OVRFN_LT			3
#define 	Ex_OVRFN_NE			4
#define 	Ex_OVRFN_EQ			5
#define 	Ex_OVRFN_LE			6
#define 	Ex_OVRFN_GT			7

typedef struct {
	short		x1, x2;
	short		y;
} ExSpan_t;

typedef struct {
	signed char		x, y;
} ExTinyPoint;

/*
 * Cursor definition structure (for use with ExSetCursorBitmap)
 * An array of upto 2 of these may be used to define a cursor
 */
typedef struct {
	char		*Image;
	ExPoint		Size;
	ExPoint		Offset;
	ExColor		Color;
	char		BytesPerLine;
	char		Spare[3];
} ExCursorDef;

/* Limits */
#define _Ex_MAX_FONT_LEN		MAX_FONT_TAG
#define _Ex_MAX_SHMEM_NAME_LEN	32
#define _Ex_MAX_DATA_MX			63
#define _Ex_MAX_DASH_LIST		16
#define _Ex_MAX_PALETTE			256

/*
 * Graphics context "set" flags. (short)
 */
#define _ExGC_DitherSet				0x0001
#define _ExGC_TranspSet				0x0002
#define _ExGC_ScaleSet				0x0004
#define _ExGC_TranslationSet		0x0008
#define _ExGC_RotationSet			0x0010
#define _ExGC_UserClipSet			0x0020
#define _ExGC_SoftPaletteSet		0x0040
#define _ExGC_AuxClipSet			0x0080
#define _ExGC_XORColorSet			0x0100
#define _ExGC_AlphaSet				0x0200
#define _ExGC_ChromaSet				0x0400
#define _ExGC_GradientSet			0x0800
#define _ExGC_ColorModelSet			0x1000

#define _ExGC_ExtendedFlagsSet		0x0001

#define Ex_CHROMA_VALID				0x80000000

/*
 * Alpha OP defines.
 */
/* Alpha Mode */
#define Ex_ALPHA_VALID				0x80000000			/* Alpha is valid...apply it */
#define Ex_ALPHA_OP_TEST			0x00010000			/* Doing a test, not a blend operation */
#define Ex_ALPHA_OP_SRC_PIXEL		0					/* As is retrieved from the pixel */
#define Ex_ALPHA_OP_SRC_GLOBAL		0x00040000			/* As is equal to the global alpha value */
#define Ex_ALPHA_OP_SRC_MAP			0x00080000			/* As is retrieved from the alpha map */
#define Ex_ALPHA_OP_SRC_GRADIENT	0x00100000			/* As is retrieved from the alpha gradient */
#define Ex_ALPHA_OP_DST_PIXEL		0					/* Ad is retrieved from the pixel */
#define Ex_ALPHA_OP_DST_GLOBAL		0x00020000			/* Ad is equal to the global alpha value */
#define Ex_ALPHA_OP_DEST_PIXEL		Ex_ALPHA_OP_DST_PIXEL
#define Ex_ALPHA_OP_DEST_GLOBAL		Ex_ALPHA_OP_DST_GLOBAL

/* Alpha Blends -- Comments give examples of usage in an ARGB color model; d means destination and s means source,
 * 	so Rd means the Red component of the destination pixel.
 *
 * formula for alpha blending
 *
 * src_multiplier is one of Ex_BLEND_SRC_xxx
 * dst_multiplier is one of Ex_BLEND_DST_xxx
 *
 * Sm = src_pixel * src_multiplier
 * Dm = dst_pixel * dst_multiplier
 * dst_pixel = Sm + Dm
 */

/* Source pixel is multiplied by.... */
#define Ex_BLEND_SRC_MASK					0x0000FF00

#define Ex_BLEND_SRC_0						0x0000		/* (0,0,0,0) */
#define Ex_BLEND_SRC_1						0x0100		/* (1,1,1,1) */
#define Ex_BLEND_SRC_D						0x0200		/* (Ad,Rd,Gd,Bd) */
#define Ex_BLEND_SRC_1mD 					0x0300		/* (1-Ad,1-Rd,1-Gd,1-Bd) */
#define Ex_BLEND_SRC_As						0x0400		/* (As,As,As,As) */
#define Ex_BLEND_SRC_1mAs					0x0500		/* (1-As,1-As,1-As,1-As) */
#define Ex_BLEND_SRC_Ad						0x0600		/* (Ad,Ad,Ad,Ad) */
#define Ex_BLEND_SRC_1mAd					0x0700	    /* (1-Ad,1-Ad,1-Ad,1-Ad) */
#define Ex_BLEND_SRC_A1As					0x0800		/* (1,As,As,As) */
#define Ex_BLEND_SRC_1mA1As					0x0900		/* (1-1,1-As,1-As,1-As) */
#define Ex_BLEND_SRC_A1Ad					0x0A00		/* (1,Ad,Ad,Ad) */
#define Ex_BLEND_SRC_1mA1Ad					0x0B00		/* (1-1,1-Ad,1-Ad,1-Ad) */
#define Ex_BLEND_SRC_A0As					0x0C00		/* (0,As,As,As) */
#define Ex_BLEND_SRC_1mA0As					0x0D00		/* (1-0,1-As,1-As,1-As) */
#define Ex_BLEND_SRC_A0Ad					0x0E00		/* (0,Ad,Ad,Ad) */
#define Ex_BLEND_SRC_1mA0Ad					0x0F00		/* (1-0,1-Ad,1-Ad,1-Ad) */

#define Ex_BLEND_SRC_ZERO					Ex_BLEND_SRC_0
#define Ex_BLEND_SRC_ONE					Ex_BLEND_SRC_1
#define Ex_BLEND_SRC_DST_COLOR				Ex_BLEND_SRC_D
#define Ex_BLEND_SRC_ONE_MINUS_DST_COLOR	Ex_BLEND_SRC_1mD
#define Ex_BLEND_SRC_SRC_ALPHA				Ex_BLEND_SRC_As
#define Ex_BLEND_SRC_ONE_MINUS_SRC_ALPHA 	Ex_BLEND_SRC_1mAs
#define Ex_BLEND_SRC_DST_ALPHA				Ex_BLEND_SRC_Ad
#define Ex_BLEND_SRC_ONE_MINUS_DST_ALPHA 	Ex_BLEND_SRC_1mAd

/* destination pixel is multiplied by.... */
#define Ex_BLEND_DST_MASK					0x000000FF

#define Ex_BLEND_DST_0						0x00		/* (0,0,0,0) */
#define Ex_BLEND_DST_1						0x01		/* (1,1,1,1) */
#define Ex_BLEND_DST_S						0x02		/* (Ad,Rd,Gd,Bd) */
#define Ex_BLEND_DST_1mS 					0x03		/* (1-Ad,1-Rd,1-Gd,1-Bd) */
#define Ex_BLEND_DST_As						0x04		/* (As,As,As,As) */
#define Ex_BLEND_DST_1mAs					0x05		/* (1-As,1-As,1-As,1-As) */
#define Ex_BLEND_DST_Ad						0x06		/* (Ad,Ad,Ad,Ad) */
#define Ex_BLEND_DST_1mAd					0x07	    /* (1-Ad,1-Ad,1-Ad,1-Ad) */
#define Ex_BLEND_DST_A1As					0x08		/* (1,As,As,As) */
#define Ex_BLEND_DST_1mA1As					0x09		/* (1-1,1-As,1-As,1-As) */
#define Ex_BLEND_DST_A1Ad					0x0A		/* (1,Ad,Ad,Ad) */
#define Ex_BLEND_DST_1mA1Ad					0x0B		/* (1-1,1-Ad,1-Ad,1-Ad) */
#define Ex_BLEND_DST_A0As					0x0C		/* (0,As,As,As) */
#define Ex_BLEND_DST_1mA0As					0x0D		/* (1-0,1-As,1-As,1-As) */
#define Ex_BLEND_DST_A0Ad					0x0E		/* (0,Ad,Ad,Ad) */
#define Ex_BLEND_DST_1mA0Ad					0x0F		/* (1-0,1-Ad,1-Ad,1-Ad) */

#define Ex_BLEND_DST_ZERO					Ex_BLEND_DST_0
#define Ex_BLEND_DST_ONE					Ex_BLEND_DST_1
#define Ex_BLEND_DST_SRC_COLOR				Ex_BLEND_DST_S
#define Ex_BLEND_DST_ONE_MINUS_SRC_COLOR	Ex_BLEND_DST_1mS
#define Ex_BLEND_DST_SRC_ALPHA				Ex_BLEND_DST_As
#define Ex_BLEND_DST_ONE_MINUS_SRC_ALPHA 	Ex_BLEND_DST_1mAs
#define Ex_BLEND_DST_DST_ALPHA				Ex_BLEND_DST_Ad
#define Ex_BLEND_DST_ONE_MINUS_DST_ALPHA 	Ex_BLEND_DST_1mAd

/* Alpha Tests										Pixels are written in destination */
#define Ex_TEST_NEVER					0x00		/* Never */
#define Ex_TEST_ALWAYS					0x01		/* Always */
#define Ex_TEST_LESS_THAN				0x02		/* if As < Ad */
#define Ex_TEST_LESS_THAN_OR_EQUAL		0x03		/* if As <= Ad */
#define Ex_TEST_EQUAL					0x04		/* if As == Ad */
#define Ex_TEST_GREATER_THAN_OR_EQUAL	0x05		/* if As >= Ad */
#define Ex_TEST_GREATER_THAN			0x06		/* if As > Ad */
#define Ex_TEST_NOT_EQUAL				0x07		/* if As != Ad */

/*
 * The graphics context
 */
typedef struct _Ex_common_gc {
	ExColor			primary, secondary;
	char			dither_pattern[8];
	char			transp_pattern[8];
	unsigned long	flags;
	long			spare;
} _ExCommonGC;

typedef struct _Ex_stroke_gc {
	_ExCommonGC		com;
	long			width;
	char			join;
	char			cap;
	char			spareB[2];
	char			dash_list[_Ex_MAX_DASH_LIST];
	long			dash_flags;
	long			dash_scale;
	long			spare[4];
} _ExStrokeGC;

typedef struct _Ex_fill_gc {
	_ExCommonGC		com;
} _ExFillGC;

typedef struct _Ex_text_gc {
	_ExCommonGC	com;
	char			font[_Ex_MAX_FONT_LEN];
	ExColor			underline[2];
	unsigned short	underline_flags;
	unsigned short	extended_flags;
	long			uline; /* This could be smaller */
} _ExTextGC;

typedef struct _Ex_map {
	ExSize			dim;
	short unsigned	bpl;
	short unsigned	bpp;
	char unsigned*	map;
} ExMap;

typedef struct _Ex_gradient {
	int gradient_type;		/* Ex_GRAD_NOGRADIENT, Ex_GRAD_VECTOR, Ex_GRAD_RADIAL etc. */
	int transition_type;	/* Ex_GRAD_TABLE, Ex_GRAD_LINEAR etc. */
	int rotation;			/* Rotation of the gradient band in degrees. 0 means that the gradient */
							/* band is perpendicular to the gradient vector. Rotation only effects */
							/* vector gradients. */
	ExPoint start_point;	/* The start-point of the gradient vector or the center for radial gradients. */
							/* The effective start_point of the gradient vector is automatically recomputed */
							/* if a non-zero rotation is specified. */
	ExPoint end_point;		/* The end-point of the gradient vector  / end.x == radius for radial gradients */
	ExColor start_color;	/* Color at the start-point of the gradient vector. */
	ExColor end_color;		/* Color at the end-point of the gradient vector. */
	int table_size;			/* Number of entries in the transition table. */
	char unsigned* transition_table; /* table[i-1] = percentage of end-color at the start of the i-th color segment. 0% - 100% */
} ExGradient;

typedef struct _Ex_alpha {
	long unsigned	alpha_op;
	ExMap			src_alpha_map;
	ExGradient		src_alpha_gradient;
	char unsigned	src_global_alpha;
	char unsigned	dest_global_alpha;
	unsigned char	spare[2];	// Align to word boundary
	unsigned int	spare2[12];	// Pad to the full 104 byte sizeof
} ExAlpha;

typedef struct _Ex_chroma {
	int unsigned		color;
	long unsigned		op;
} _ExChroma;

typedef _ExChroma ExChroma;

typedef struct _Ex_palette {
	long			palette_id;			/* Palette identifier */
	ExColor*		palette;			/* Palette colors */
	unsigned short	num_colors;			/* Number of colors in the palette */
	unsigned short	start_color;		/* First index the palette starts at */
	unsigned short	palette_flags;		/* Palette flags */
	long			palette_tag;		/* Palette tag - used for remote caching */
	unsigned long	palette_max;		/* Palette maximum */
	unsigned long	palette_changed;	/* palette change counter */
} _ExPalette;

typedef struct _Ex_Draw_Context ExDrawContext;

typedef struct Ex_gc {
	int		dc_ref_count;				/* Number of DC's referencing the GC */
	_ExStrokeGC	stroke;				/* Stroke properties */
	_ExFillGC	fill;					/* Fill properties */
	_ExTextGC	text;					/* Text properties */
	ExAlpha		alpha;					/* Alpha properties */
	_ExChroma	chroma;					/* Chroma properties */
	_ExPalette	palette;			/* Palette Properties */
	unsigned long	plane_mask;			/* Plane mask */
	unsigned short	draw_mode;			/* Raster operation */
	uint32_t	color_model_id;			/* Color model */
	ExPoint	translation;				/* Translation */
	ExTile	*clip_tiles;				/* Clipping rectangles */
	unsigned short	max_clip_rects;		/* Maximum number of clipping rectangles */
	ExRect	*user_clip_rects;			/* User clipping rectangles */
	unsigned short	n_user_clip_rects;
	unsigned short	max_user_clip_rects;
	ExTile	*user_clip_tiles;
	ExRect	aux_clip_rect;				/* Aux clip rect */
	int		aux_clip_valid;				/* Is the aux clip rect valid? */
	ExRect	total_clip_extent;			/* Sum of all clip rects */
	ExTile	*cur_clip_tiles;
	unsigned long	context_set_flags;
	uint32_t	spare_array[10];
} ExGC_t;

/* Simple font metrics */
/* This is also defined in ExInternal.h ??? */
struct _Ex_font_widths {
	char			face[20];
	ExRect			extent;
	ushort_t		valid;
	ushort_t		ascii_offset;
	ushort_t		ascii_length;
	char			widths[256];
};

struct _Ex_font_widths2 {
	char			face[20];
	ExRect			extent;
	ushort_t		valid;
	ushort_t		ascii_offset;
	ushort_t		ascii_length;
	char			*widths;
};

#ifdef NEW_FONT_CACHE
typedef struct {
	int 		CurFontRangeL;
	int			CurFontRangeH;
	char 		*ScriptBasePtr;
	char 		*ScriptPtr;
	char 		*ScriptRuleFlags;
	int 		ScriptNRules;
	int 		ScriptSize;
} FontAliasInfoType;
#endif

/* Graphics library state */
typedef struct _Ex_g_info {
	unsigned long				cmd_buffer_size;
	long						*cmd_buffer;
	long						*cmd_ptr;
	long						*cmd_base_ptr;
	unsigned 					cmd_buf_limit;
	unsigned 					data_buf_len;
	#ifdef __QNXNTO__
		struct iovec 			data_mx[_Ex_MAX_DATA_MX + 1];
	#else
		void*					data_mx[_Ex_MAX_DATA_MX + 1];
	//	struct _mxfer_entry 	data_mx[_Ex_MAX_DATA_MX + 1];
	#endif
	unsigned					mx_offsets[_Ex_MAX_DATA_MX + 1];
	unsigned					n_data_mx;
	unsigned					context_len;
	unsigned					n_fonts;
#ifdef NEW_FONT_CACHE
	long						spare[2];
	uint32_t					cur_cmd_len;
	FontAliasInfoType			*falias_ctrl;
	struct _Ex_font_widths2		*fonts;
#else
	long						spare[3];
	uint32_t					cur_cmd_len;
	struct _Ex_font_widths		**fonts;
#endif
    ExRid           rid;                    /* Draw events will be emitted from this region */
    ExRid           target_rid;             /* Draw events are to go to this rid */
    ex_pid_t        target_pid;             /* Service messages are going to this pid */
} __Ex_g_info;

/*
 *  Shared memory reference record structure (embedded in the draw buffer)
 */

typedef struct {
	short			rec_size;
	short			rec_type;
	unsigned long	offset;
	unsigned long	limit;
	unsigned long	obj_size;
	long			spare;
	char			name[_Ex_MAX_SHMEM_NAME_LEN];
} _ExShmemRefStruct;

#define Ex_XADDR_SHMEM		0
#define Ex_XADDR_INLINE		1

/*
 * Draw command opcodes (embedded in the draw buffer)
 */

/* #define Ex_CMD_ADDR_EXTENDED		0x00010000 */
/* #define Ex_CMD_ADDR_INDIRECT		0x00020000 */

#define Ex_CMD_CMD_SIZE_MASK		0xFFFC0000
#define Ex_CMD_CAH_COUNT_MASK		0x00030000
#define Ex_CMD_CAH_COUNT_UNIT		0x00010000
#define Ex_CMD_CAH_COUNT_1			0x00010000
#define Ex_CMD_CAH_COUNT_2			0x00020000
#define Ex_CMD_CAH_COUNT_3			0x00030000

typedef struct {
	unsigned long		flags;
	unsigned short		inline_offset;
	unsigned short		inline_size;
	char				*shmem_name;
	unsigned long		shmem_limit;
	unsigned long		shmem_offset;
	unsigned long		srce_tag;
	unsigned long		srce_offset;
	unsigned long		srce_size;
} CAHinfo;

#define Ex_CAH_RECORD_SIZE_MASK		0x0000003F
#define Ex_CAH_INLINE_OFF_SIZE		0x00000040
#define Ex_CAH_SHMEM_NAME			0x00000080
#define Ex_CAH_SHMEM_LIMIT			0x00000100
#define Ex_CAH_SHMEM_OFFSET			0x00000200
#define Ex_CAH_SRCE_TAG				0x00000400
#define Ex_CAH_SRCE_OFFSET			0x00000800
#define Ex_CAH_SRCE_SIZE			0x00001000
#define Ex_CAH_RELAY_TAGGED			0x00002000
#define Ex_CAH_POINTER				0x00004000 /* Usefull for renderers that are
												  in the apps address space (eg: memory contexts) */

/*
 *  General set opcodes
 */

#define Ex_END_OF_DRAW				0x00
#define Ex_SET_DEFAULT_STATE		0x01
#define Ex_SET_DRAW_MODE			0x02
#define Ex_SET_PLANE_MASK			0x03
#define Ex_SET_XDRAW_MODE			0x04
#define Ex_SET_USER_CLIP			0x06
#define Ex_SET_AUX_CLIP				0x07
#define Ex_SET_PALETTE				0x08
#define Ex_SET_TRANSLATION			0x09
#define Ex_SET_SCALE				0x0A
#define Ex_SET_ROTATION				0x0B
#define Ex_SET_EXCLUSION_CLIP		0x0C
#define Ex_SET_ALPHA				0x0D
#define Ex_SET_CHROMA_MODE			0x0E
#define Ex_INCOMPLETE_STREAM		0x0F

/*
 *  Stroke set opcodes
 */

#define Ex_SET_STROKE_COLOR			0x10
#define Ex_SET_STROKE_XOR_COLOR		0x11
#define Ex_SET_STROKE_DITHER		0x12
#define Ex_SET_STROKE_TRANSP		0x13
#define Ex_SET_STROKE_WIDTH			0x14
#define Ex_SET_STROKE_CAP			0x15
#define Ex_SET_STROKE_JOIN			0x16
#define Ex_SET_STROKE_DASH			0x17

/*
 *  Extension draw commands.
 */
#define Ex_TARGET_STREAM			0x18
#define Ex_DRAW_GRADIENT			0x19
#define Ex_SYNC						0x1a
#define Ex_SWAP_DISPLAY				0x1b
#define Ex_DRAW_XBEVELBOX			0x1c
#define Ex_SET_TARGET_TRANSLATION	0x1d	/* This translation is "sticky" on the target */
#define Ex_SET_COLOR_MODEL			0x1e

#define Ex_PLUGIN_STREAM			0xD0
#define Ex_ENDIAN_TEST				0xD5

#define Ex_SWAP_BLIT				0x00000001	/* Blit after moving the crtc */
#define Ex_SWAP_VSYNC				0x00000020	/* Wait For Vsync during swap */

/*
 *  Fill set opcodes
 */
#define Ex_SET_FILL_COLOR			0x20
#define Ex_SET_FILL_XOR_COLOR		0x21
#define Ex_SET_FILL_DITHER			0x22
#define Ex_SET_FILL_TRANSP			0x23

/*
 *  Text (and bitmap) set opcodes
 */
#define Ex_SET_TEXT_COLOR			0x30
#define Ex_SET_TEXT_XOR_COLOR		0x31
#define Ex_SET_TEXT_DITHER			0x32
#define Ex_SET_TEXT_TRANSP			0x33
#define Ex_SET_TEXT_FONT			0x34
#define Ex_SET_TEXT_UNDERLINE		0x35
#define Ex_SET_TEXT_EXTENDED_FLAGS	0x36

/*
 *  Simple draw opcodes
 */
#define Ex_DRAW_POINT				0x40
#define Ex_DRAW_POINT_ARRAY			0x41
#define Ex_DRAW_LINE				0x42
#define Ex_DRAW_TEXT				0x43
#define Ex_DRAW_BITMAP				0x44
#define Ex_DRAW_IMAGE				0x45
#define Ex_DRAW_BITBLT				0x46
#define Ex_DRAW_BITBLIT				0x46
#define Ex_DRAW_GRID				0x47
#define Ex_DRAW_TREND				0x48
#define Ex_DRAW_VECTOR				0x49
#define Ex_OFFSCREEN_BLIT			0x4A
#define Ex_MOVE_DISPLAY				0x4D
#define Ex_DRAW_GETIMAGE			0x4F

/*
 *  Fill and/or Stroke draw opcodes
 *   OR with Ex_DRAW_FILL, Ex_DRAW_STROKE or Ex_DRAW_FILL_STROKE
 */
/* are actually in 0x50 - 0x77 range
 * 0x_8 - 0x_f available in each range...
 */

#define Ex_DRAW_POLYGON				0x40
#define Ex_DRAW_RECT				0x41
#define Ex_DRAW_RRECT				0x42
#define Ex_DRAW_ELLIPSE				0x43
#define Ex_DRAW_ARC					0x44
#define Ex_DRAW_BEVELBOX			0x45
#define Ex_DRAW_SPAN				0x46
#define Ex_DRAW_BEZIER				0x47

#define Ex_DRAW_STROKE				0x10
#define Ex_DRAW_FILL				0x20
#define Ex_DRAW_FILL_STROKE			(Ex_DRAW_FILL | Ex_DRAW_STROKE)
#define Ex_DRAW_STROKE_FILL			Ex_DRAW_FILL_STROKE


#define Ex_DELETE_CURSOR			0x80
#define Ex_SET_CURSOR_POSITION		0x81
#define Ex_SET_CURSOR_CHAR			0x82
#define Ex_SET_CURSOR_BITMAP		0x83
#define Ex_SET_DRAG_CURSOR			0x84

/*
 * Printer drawstream commands.
 */
#define Ex_PRINTER_CMD				0xF1

/*
 *	What to test before drawing
 */
#define Ex_TEST_STROKE				(Ex_DRAW_STROKE)
#define Ex_TEST_FILL				(Ex_DRAW_FILL)
#define Ex_TEST_FILL_STROKE			(Ex_DRAW_FILL | Ex_DRAW_STROKE)
#define Ex_TEST_TEXT				1		/* 0x0100	 0x1 */
#define Ex_TEST_BITMAP				2		/* 0x0200	 0x2 */
/* #define Ex_TEST_PALETTE				0x1000	 unused?? */

#define Ex_SETGAMMA_Factor			0x0001
#define Ex_SETGAMMA_CFactor			0x0002
#define Ex_SETGAMMA_CBlack			0x0004
#define Ex_SETGAMMA_CWhite			0x0008
#pragma pack()

typedef struct Ex_grafx_detail {
	ulong_t		valid_fields;
	ulong_t		reserved;
	ulong_t		video_opt;
	ulong_t		driver_opt;
	ulong_t		gui_opt;
	ulong_t		cardspec_opt;
	ulong_t		card_type;
	ulong_t		card_sub_type;
	ExPoint		presolution;
	ExPoint		vresolution;
	ulong_t		vram_size;
	ushort_t	num_cursor;
	ushort_t	num_palette;
	ulong_t		pointbuf_size;
	ulong_t		workspace_size;
	ulong_t		spareA[2];
	ulong_t		bytes_per_line;
	ulong_t		bits_per_pixel;
	uchar_t		bits_blue, bits_green, bits_red, bits_overlay;
	uchar_t		bpos_blue, bpos_green, bpos_red, bpos_overlay;
	uchar_t		dac_size;
	uchar_t		spareC[3];
	ulong_t		spareB[2];
} ExGrafxDetail;

#define Ex_GFXVAL_VOPT			0x00000001
#define Ex_GFXVAL_DOPT			0x00000002
#define Ex_GFXVAL_GOPT			0x00000004
#define Ex_GFXVAL_COPT			0x00000008
#define Ex_GFXVAL_CARDTYPE		0x00000010
#define Ex_GFXVAL_CARDSUBTYPE	0x00000020
#define Ex_GFXVAL_PRES			0x00000100
#define Ex_GFXVAL_VRES			0x00000200
#define Ex_GFXVAL_VRAMSIZE		0x00000800
#define Ex_GFXVAL_NCURSOR		0x00001000
#define Ex_GFXVAL_NPALETTE		0x00002000
#define Ex_GFXVAL_POINTBS		0x00004000
#define Ex_GFXVAL_WORKSPACES	0x00008000
#define Ex_GFXVAL_BPL			0x00100000
#define Ex_GFXVAL_BPP			0x00200000
#define Ex_GFXVAL_BITPOS		0x00400000
#define Ex_GFXVAL_DACSIZE		0x00800000

/* video_opt */
#define Ex_GFXV_MONOCHROME		0x00000001
#define Ex_GFXV_PALETTE16		0x00000002
#define Ex_GFXV_PALETTE256		0x00000004
#define Ex_GFXV_DIRECT			0x00000010
#define Ex_GFXV_OVERLAY			0x00000020
#define Ex_GFXV_VIDEO_READABLE	0x00001000
#define Ex_GFXV_NONINTERLACED	0x00002000

/* driver_opt */
#define Ex_GFXD_VPANNING		0x00000001
#define Ex_GFXD_HARDROT			0x00000002
#define Ex_GFXD_SCALEING		0x00000004
#define Ex_GFXD_DITHERSTROKE	0x00000008

/* gui_opt */
#define Ex_GFXG_HWCURSOR		 0x00000001
#define Ex_GFXG_HWBITBLT		 0x00000002
#define Ex_GFXG_MASKBLIT		 0x00000004
#define Ex_GFXG_OFFSCREEN		 0x00000008
#define Ex_GFXG_DMXOR			 0x00000010
#define Ex_GFXG_DMANDOR			 0x00000020
#define Ex_GFXG_DMEXTENDED		 0x00000040
#define Ex_GFXG_HWBITBLT_CHROMA  0x00000080
#define Ex_GFXG_HWBITBLT_STRETCH 0x00000100
#define Ex_GFXG_ALPHA			 0x00000200
#define Ex_GFXG_CHROMA			 0x00000400
#define Ex_GFXG_TERN_ROPS		 0x00000800
#define Ex_GFXG_OVERLAY			 0x00001000

typedef struct Ex_region_data_hdr {
	unsigned short		len;
	unsigned short		type;
} ExRegionDataHdr;

typedef struct Ex_grafx_detail_region_data {
	ExRegionDataHdr		hdr;
	ExGrafxDetail		detail;
} ExGrafxDetailRegionData;

typedef struct _ExVidMem {
	int type;			/*How Memory is to be interpreted (8-bit palette, 16-bit Direct Color, etc) */
	int bpl;			/*Bytes Per Line */
	int bpp;			/*Bits Per Pixel */
	ExSize size;		/*Width and Height of the Video Memory */
	unsigned long tag;	/*ID, do not mess with this!  The Video Driver sets it up and requires it unchanged! */

	volatile unsigned char  *vm_ptr8;		/* 8-bit pointer to Video memory for this area */
	volatile unsigned short *vm_ptr16;		/*16-bit pointer to Video memory for this area */
	volatile unsigned long  *vm_ptr32;		/*32-bit pointer to Video memory for this area */
} ExVidMem;

typedef struct pg_dll {
	int dll_tag;
	int gid;
} ExDll;

typedef struct Ex_Image_ {
	int			type;			/* image type ( milti, pseudo, direct ) */
								/* bitmap type (backfilled, transparent fill)*/
	ulong_t		image_tag;		/* image data tag */
	int			bpl;			/* image bytes per line */
	ExSize		size;			/* image size */
	ulong_t		palette_tag;	/* palette data tag */
	int			colors;			/* number of colors in image */
	ExAlpha*	alpha;			/* image alpha map used if src alpha map option enabled */
	ExColor		transparent;	/* color to mask out when drawing */
	char		format;			/* graphic format */
	char		flags;			/* image flags */
	char 		ghost_bpl;		/* bpl for ghosting bitmap ghost_bitmap */
	char		spare1;			/* reserved */
	char*		ghost_bitmap;	/* transparency bitmap for ghosting a image */
	int			mask_bpl;		/* bytes per line for transparency mask */
	char*		mask_bm;		/* pointer to transparency mask bitmap */
	ExColor*	palette;		/* image palette */
	char*		image;			/* image bitmap data */
} ExImage_t;

/* ExImage_t flags bits */
#define Ex_RELEASE_IMAGE				0x01
#define Ex_RELEASE_PALETTE				0x02
#define Ex_RELEASE_TRANSPARENCY_MASK	0x04
#define Ex_RELEASE_GHOST_BITMAP			0x08
#define Ex_RELEASE_ALPHA				0x10
#define Ex_RELEASE_IMAGE_ALL			0x1F
#define Ex_USE_TRANSPARENCY				0x80

//#ifndef __PH_GLIB_PG_GRADIENT_H_INCLUDED
//#include <photon/ExGradient.h>
//#endif

typedef struct {
	unsigned		mode;
	int 			xres, yres, refresh;
	unsigned		flags;
	unsigned long   reserved[22];
}	ExDisplaySettings;

	typedef struct pg_VideoModeInfo
ExVideoModeInfo;
	struct pg_VideoModeInfo {
		unsigned short width;
		unsigned short height;
		unsigned short bits_per_pixel;
		unsigned short bytes_per_scanline;
		unsigned long type;
		unsigned long mode_capabilities1;
		unsigned long mode_capabilities2;
		unsigned long mode_capabilities3;
		unsigned long mode_capabilities4;
		unsigned long mode_capabilities5;
		unsigned long mode_capabilities6;
		unsigned char refresh_rates[20];
	};

/* Capabilities Per Mode Defines */

/* 1 - General Capabilities */
#define ExVM_MODE_CAP1_OFFSCREEN		0x00000001	/* There is Offscreen Support */
#define ExVM_MODE_CAP1_2D_ACCEL			0x00000002	/* The 2D accelerator works in this mode */
#define ExVM_MODE_CAP1_3D_ACCEL			0x00000004	/* The 3D accelerator works in this mode */
#define ExVM_MODE_CAP1_VIDEO_OVERLAY	0x00000008	/* Video Overlay is available */
#define ExVM_MODE_CAP1_LINEAR			0x00000010	/* Flat Memory */
#define ExVM_MODE_CAP1_DOUBLE_BUFFER	0x00000020	/* This mode can be Double Buffered */
#define ExVM_MODE_CAP1_TRIPLE_BUFFER	0x00000040	/* This mode can be Triple Buffered */
#define ExVM_MODE_CAP1_REFRESH_RATE		0x00000080	/* This mode supports multiple refresh rates */

/* 2- 2D Acceleration Capabilities */
#define ExVM_MODE_CAP2_BITBLT			0x00000001	/* HW BitBlts */
#define ExVM_MODE_CAP2_RECTANGLE		0x00000002	/* HW Rectangles */
#define ExVM_MODE_CAP2_LINES			0x00000004	/* HW Lines */
#define ExVM_MODE_CAP2_POLYGONS			0x00000008	/* HW Polygons */
#define ExVM_MODE_CAP2_FULL_ROPS		0x00000010	/* All 256 ROPS in HW */
#define ExVM_MODE_CAP2_PATTERN			0x00000020	/* HW Stipples, Color Expansion, etc. */
#define ExVM_MODE_CAP2_CHROMA			0x00000040	/* HW Chroma Key */
#define ExVM_MODE_CAP2_ALPHA_BLEND		0x00000080	/* HW Alpha Blending */
#define ExVM_MODE_CAP2_ALPHA_TEST		0x00000100	/* HW Alpha Testing */
#define ExVM_MODE_CAP2_PLANE_MASK		0x00000200	/* HW Plane Mask */
#define ExVM_MODE_CAP2_IMAGE_CONVERSION	0x00000400	/* HW Image Conversion */
#define ExVM_MODE_CAP2_DWORD			0x00000800	/* Accelerated DWORD Alignment */
#define ExVM_MODE_CAP2_WORD				0x00001000	/* Accelerated WORD Alignment */
#define ExVM_MODE_CAP2_BYTE				0x00002000	/* Accelerated BYTE Alignment */
#define ExVM_MODE_CAP2_SCALED_BLIT		0x00004000  /* HW scaled blit */
#define ExVM_MODE_CAP2_SYSTEM_RAM		0x40000000	/* Transfers to and from System Ram */
#define ExVM_MODE_CAP2_VIDEO_RAM		0x80000000	/* Transfers to and from Video Ram */

/* 3 - 3D Acceleration Capabilities */
#define ExVM_MODE_CAP3_TRIANGLE			0x00000001	/* HW 3D Triangles */
#define ExVM_MODE_CAP3_RECTANGLE		0x00000002	/* HW 3D Rectangles */
#define ExVM_MODE_CAP3_LINES			0x00000004	/* HW 3D Lines */
#define ExVM_MODE_CAP3_RECTANGLES		0x00000008	/* HW 3D Rectangles */
#define ExVM_MODE_CAP3_CHROMA			0x00000010	/* HW Chroma Key */
#define ExVM_MODE_CAP3_ALPHA_BLEND		0x00000020	/* HW Alpha Blending */
#define ExVM_MODE_CAP3_ALPHA_TESTING	0x00000040	/* HW Alpha Testing */
#define ExVM_MODE_CAP3_GAROUD			0x00000080	/* HW Garoud Shading */
#define ExVM_MODE_CAP3_SPECULAR			0x00000100	/* HW Specular Highlighting */
#define ExVM_MODE_CAP3_FOG				0x00000200	/* HW Fogging */
#define ExVM_MODE_CAP3_TEXTURE_MAP		0x00000400	/* HW Texture Mapping */
#define ExVM_MODE_CAP3_MIP_MAP			0x00000800	/* HW Mip Mapping */
#define ExVM_MODE_CAP3_BUMP_MAP			0x00001000	/* HW Bump Mapping */
#define ExVM_MODE_CAP3_BILINEAR_FILTER	0x00002000	/* HW Bilinear Filtering */
#define ExVM_MODE_CAP3_TRILINEAR_FILTER	0x00004000	/* HW Trilinear Filtering */
#define ExVM_MODE_CAP3_ZBUFFER_16		0x00008000	/* HW 16 bit Z-Buffer */
#define ExVM_MODE_CAP3_ZBUFFER_32		0x00010000	/* HW 32 bit Z-Buffer */
#define ExVM_MODE_CAP3_SYTEM_RAM		0x40000000	/* Transfers to and from System Ram */
#define ExVM_MODE_CAP3_VIDEO_RAM		0x80000000	/* Transfers to and from Video Ram */

/* 4 - Texture Map Definitions */
#define ExVM_MODE_CAP4_TEXTURE_PALETTE_8 0x00000001	/* HW 8bit Palette */
#define ExVM_MODE_CAP4_TEXTURE_4444		0x00000100	/* HW A:4 R:4 G:4 B:4 */
#define ExVM_MODE_CAP4_TEXTURE_1555		0x00000200	/* HW A:1 R:5 G:5 B:5 */
#define ExVM_MODE_CAP4_TEXTURE_565		0x00000400	/* HW A:0 R:5 G:6 B:5 */
#define ExVM_MODE_CAP4_TEXTURE_888		0x00000800	/* HW A:0 R:8 G:8 B:8 */
#define ExVM_MODE_CAP4_TEXTURE_8888		0x00001000	/* HW A:8 R:8 G:8 B:8 */
/* Some dimensional flags? */

/* 5 - Image Conversion Table */
#define ExVM_MODE_CAP5_DIRECT_DIRECT	0x00000001 /* Convert betweeen Direct Color formats */
#define ExVM_MODE_CAP5_DIRECT_PALETTE	0x00000002 /* Direct to Palette */
#define ExVM_MODE_CAP5_PALETTE_DIRECT	0x00000004 /* Palette to Direct */
#define ExVM_MODE_CAP5_PALETTE_PALETTE	0x00000008 /* Palette to Palette */
#define ExVM_MODE_CAP5_YUV_DIRECT		0x00000010 /* YUV to Direct */
#define ExVM_MODE_CAP5_DIRECT_YUV		0x00000020 /* Direct to YUV */
#define ExVM_MODE_CAP5_YUV_PALETTE		0x00000040 /* YUV to Palette */
#define ExVM_MODE_CAP5_PALETTE_YUV		0x00000080 /* Palette to YUV */
#define ExVM_MODE_CAP5_YUV_YUV			0x00000100 /* YUV to YUV */

	typedef struct g_vmodes
ExVideoModes;
	struct g_vmodes {
		short unsigned num_modes;
		short unsigned modes[127];
	};

	typedef struct g_hwcaps
ExHWCaps;
	struct g_hwcaps {
		unsigned short current_video_mode;
		unsigned char current_rrate;
		unsigned char current_mode_flags;
		unsigned long rasteriser_version;
		unsigned long driver_version;
		unsigned long total_video_ram;
		unsigned long total_crtc_ram;
		unsigned long total_non_crtc_ram;
		unsigned long currently_available_video_ram;
		unsigned long currently_available_crtc_ram;
		unsigned long currently_available_non_crtc_ram;
		unsigned long card_capabilities;
		unsigned short min_pitch;
		unsigned short max_pitch;
		unsigned short mult_pitch;
		unsigned short reserved;
		unsigned char chip_name[40];
	};

#define Ex_2D_ACCELERATOR   			0x00000001 /* This video card has a 2D accelerator.  */
#define Ex_3D_ACCELERATOR				0x00000002 /* This video card has a 3D accelerator.  */
#define Ex_VIDEO_OVERLAY    			0x00000004 /* This video card has video-overlay support. */
#define Ex_OFFSCREEN 					0x00000008 /* This video card can use offscreen video memory/ */
#define Ex_LINEAR_FRAME_BUFFER_CAPABLE	0x00000010 /* This video card can use a linear frame buffer. */

#define Ex_CM_DOUBLE_BUFFERED			0x00000001

/*** Video overlay and capture support structs and defines ***/

#define Ex_VIDEO_CHANNEL_SCALER		0x00000001
#define Ex_VIDEO_CHANNEL_CAPTURE	0x00000002

/* RGB data formats */
#define Ex_VIDEO_FORMAT_RGB555		0x00000001
#define Ex_VIDEO_FORMAT_RGB565		0x00000002
#define Ex_VIDEO_FORMAT_RGB8888		0x00000004
#define Ex_VIDEO_FORMAT_RGB888		0x00000008

/*		YUV data formats			FourCC		Layout	H sample (YUV)	V sample (YUV)	BPP */
#define Ex_VIDEO_FORMAT_IYU1		0x31555949	/* U2Y2Y2V2Y2Y2		144		111		12  */
#define Ex_VIDEO_FORMAT_IYU2		0x32555949	/* U4Y4V4U4Y4V4		111		111		24  */
#define Ex_VIDEO_FORMAT_UYVY		0x59565955	/* U8Y8V8Y8			122		111		16  */
#define Ex_VIDEO_FORMAT_YUY2		0x32595559	/* Y8U8Y8V8			122		111		16  */
#define Ex_VIDEO_FORMAT_YVYU		0x55595659	/* Y8V8Y8U8			122		111		16  */
#define Ex_VIDEO_FORMAT_V422		0x56343232	/* V8Y8U8Y8			122		111		16  */
#define Ex_VIDEO_FORMAT_CLJR		0x524a4c43	/* V6U6Y5Y5Y5Y5		133		111		8   */

#define Ex_VIDEO_FORMAT_YVU9		0x39555659	/* Planar YVU		144		144		9   */
#define Ex_VIDEO_FORMAT_YV12		0x32315659	/* Planar YUV		122		122		12  */

/* There seems to be no FourCC that matches this */
#define Ex_VIDEO_FORMAT_YUV420		0x00000100	/* Planar YUV		122		111		16  */

/* These formats are the same as YV12, except the U and V planes do not have to contiguously follow the Y plane */
/* but they're all the same to us, since we always have 3 plane pointers */
#define Ex_VIDEO_FORMAT_CLPL	Ex_VIDEO_FORMAT_YV12	/* Cirrus Logic Planar format */
#define Ex_VIDEO_FORMAT_VBPL	Ex_VIDEO_FORMAT_YV12	/* VooDoo Banshee planar format */

/* Video Scaler capabilities flags */
#define Ex_SCALER_CAP_DST_CHROMA_KEY	0x00001000	/* Video viewport supports chroma-keying on desktop data */
#define Ex_SCALER_CAP_DOUBLE_BUFFER		0x00010000	/* Scaler channel can be double-buffered */
#define Ex_SCALER_CAP_BRIGHTNESS_ADJUST	0x00080000	/* Brightnesss of video viewport can be adjusted */
#define Ex_SCALER_CAP_CONTRAST_ADJUST	0x00100000	/* Contrast of video viewport can be adjusted */
#define Ex_SCALER_CAP_SATURATION_ADJUST	0x00200000
#define Ex_SCALER_CAP_HUE_ADJUST		0x00400000

/* Video Scaler property flags */
#define Ex_SCALER_PROP_CHROMA_ENABLE		0x00000010
#define Ex_SCALER_PROP_CHROMA_SPECIFY_KEY_MASK	0x00000020
#define Ex_SCALER_PROP_SCALER_ENABLE		0x00000100
#define Ex_SCALER_PROP_DOUBLE_BUFFER		0x00000200
#define Ex_SCALER_PROP_DISABLE_FILTERING	0x00000400
#define Ex_SCALER_PROP_TO_FRONT				0x00001000	/* Overlay should be positioned "on top" of other video scalers */
#define Ex_SCALER_PROP_TO_BACK				0x00002000	/* Overlay should be positioned "underneath" other video scalers */
#define Ex_SCALER_PROP_DRAW_TARGETABLE		0x00004000	/* App wants to be able to target the scaler Offscreen Contexts for drawing */

/* Video Capture property flags */
#define Ex_CAPTURE_PROP_AFT_ON				0x00000001	/* Auto fine-tuning */
#define Ex_CAPTURE_PROP_RUNNING				0x00000002	/* Enable capturing */
#define Ex_CAPTURE_PROP_DOUBLE_BUFFER		0x00000004	/* Capture frames into alternate buffers */
#define Ex_CAPTURE_PROP_SYNC_WITH_SCALER	0x00000008	/* Only effective when double buffering; the overlay scaler automatically "follows" the video-in buffer */

/* Video Capture property update flags */
#define Ex_CAPTURE_UPDATE_VIDEO_SOURCE		0x00000001	/* "video_source" has changed */
#define Ex_CAPTURE_UPDATE_AUDIO_SOURCE		0x00000002	/* "audio_source" has changed */
#define Ex_CAPTURE_UPDATE_INPUT_FORMAT		0x00000004	/* "input_format" has changed */
#define Ex_CAPTURE_UPDATE_OUTPUT_FORMAT		0x00000008	/* "output_format" has changed */
#define Ex_CAPTURE_UPDATE_TUNER				0x00000010	/* "tuner_channel" and/or "Fif" and/or "radio_modulation" has changed */
#define Ex_CAPTURE_UPDATE_OUTPUT_SIZE		0x00000020	/* one or more of "crop_top", "crop bottom", "crop_left", "crop_right", "dst_width" and "dst_height" has changed */
#define Ex_CAPTURE_UPDATE_BRIGHTNESS		0x00000040	/* "brightness" has changed */
#define Ex_CAPTURE_UPDATE_CONTRAST			0x00000080	/* "contrast" has changed */
#define Ex_CAPTURE_UPDATE_SATURATION		0x00000100	/* "u_saturation" and/or "v_saturation" has changed */
#define Ex_CAPTURE_UPDATE_HUE				0x00000200	/* "hue" has changed */
#define Ex_CAPTURE_UPDATE_VOLUME			0x00000400	/* "volume" has changed */
#define Ex_CAPTURE_UPDATE_OUTPUT_TARGET		0x00000800	/* one or more of ?plane? members have changed */

/* Video Capture device capabilities */
#define Ex_CAPTURE_CAP_SOURCE_TUNER			0x00000001
#define Ex_CAPTURE_CAP_SOURCE_SVIDEO		0x00000002
#define Ex_CAPTURE_CAP_SOURCE_COMPOSITE		0x00000004
#define Ex_CAPTURE_CAP_BRIGHTNESS_ADJUST	0x00000008
#define Ex_CAPTURE_CAP_CONTRAST_ADJUST		0x00000010
#define Ex_CAPTURE_CAP_SATURATION_ADJUST	0x00000020
#define Ex_CAPTURE_CAP_HUE_ADJUST			0x00000040
#define Ex_CAPTURE_CAP_VOLUME_ADJUST		0x00000080
#define Ex_CAPTURE_CAP_AUDIO_SOURCE_MUTE	0x00000100
#define Ex_CAPTURE_CAP_AUDIO_SOURCE_TUNER	0x00000200
#define Ex_CAPTURE_CAP_AUDIO_SOURCE_EXTERNAL	0x00000400	/* Line in */
#define Ex_CAPTURE_CAP_TEMPORAL_DECIMATION	0x00000800
#define Ex_CAPTURE_CAP_DOWNSCALING			0x00001000
#define Ex_CAPTURE_CAP_UPSCALING			0x00002000
#define Ex_CAPTURE_CAP_CROPPING				0x00004000
#define Ex_CAPTURE_CAP_DOUBLE_BUFFER		0x00008000
#define Ex_CAPTURE_CAP_SYNC_WITH_SCALER		0x00010000

#define Ex_CAPTURE_STATUS_TUNED				0x00000001	/* Tuner PLL has locked */
#define Ex_CAPTURE_STATUS_CHANNEL_PRESENT	0x00000002	/* Good signal detected on current Radio or TV channel */
#define Ex_CAPTURE_STATUS_VIDEO_PRESENT		0x00000004	/* Video signal detected */
#define Ex_CAPTURE_STATUS_STEREO			0x00000008	/* Stereo audio signal */

/* Input sources for Video Capture */
#define Ex_CAPTURE_SOURCE_TUNER				Ex_CAPTURE_CAP_SOURCE_TUNER
#define Ex_CAPTURE_SOURCE_SVIDEO			Ex_CAPTURE_CAP_SOURCE_SVIDEO
#define Ex_CAPTURE_SOURCE_COMPOSITE			Ex_CAPTURE_CAP_SOURCE_COMPOSITE

/* Audio sources for Video Capture */
#define Ex_CAPTURE_AUDIO_SOURCE_MUTE		Ex_CAPTURE_CAP_AUDIO_SOURCE_MUTE
#define Ex_CAPTURE_AUDIO_SOURCE_TUNER		Ex_CAPTURE_CAP_AUDIO_SOURCE_TUNER
#define Ex_CAPTURE_AUDIO_SOURCE_EXTERNAL	Ex_CAPTURE_CAP_AUDIO_SOURCE_EXTERNAL

/* Audio modulation types */
#define Ex_CAPTURE_MODULATION_AM			0x00000000
#define Ex_CAPTURE_MODULATION_FM			0x00000001

/* Audio output destination */
#define Ex_CAPTURE_AUDIO_OUT_SPEAKER		0x00000000
#define Ex_CAPTURE_AUDIO_OUT_HEADPHONE		0x00000001

/* Video Capture signal types */
#define Ex_CAPTURE_SIGNAL_NTSC				0x00000000
#define Ex_CAPTURE_SIGNAL_NTSC_JAPAN		0x00000001
#define Ex_CAPTURE_SIGNAL_PAL				0x00000002
#define Ex_CAPTURE_SIGNAL_PAL_M				0x00000003
#define Ex_CAPTURE_SIGNAL_PAL_N				0x00000004
#define Ex_CAPTURE_SIGNAL_PAL_N_COMBO		0x00000005
#define Ex_CAPTURE_SIGNAL_SECAM				0x00000006

typedef struct {
	unsigned char	src_alpha, dst_alpha;
	unsigned 		alpha_mode;
	unsigned short	x1, y1, x2, y2;
} ExVideoAlpha;

typedef struct {
	unsigned	size;
	unsigned	flags;
	ExColor		color_key;
	unsigned	reserved0;
	ExColor		color_key_mask;
	ExRect		viewport;	/* Where on the display the video appears */
	ExSize		src_dim;	/* Dimensions of the video data source */
	unsigned	format;		/* Ex_VIDEO_FORMAT_ */
	int			brightness;
	int			contrast;
	ExVideoAlpha	alpha[4];
	unsigned	reserved[10];
} ExScalerProps;

typedef struct {
	unsigned	size;
	unsigned	flags;
	unsigned	video_source;	/* Device to capture from */
	unsigned	audio_source;
	unsigned	input_format;	/* PAL, NTSC etc. */
	unsigned	output_format;	/* YUV, RGB etc. */
	int			tuner_channel;	/* In Hz */
	int			Fif;			/* Intermediate Frequency of picture carrier in Hz (region dependant) */
	short		dst_width;		/* Output width of scaled image */
	short		dst_height;		/* Output height of scaled image */
	short		crop_top;		/* Lines to skip at top of pre-scaled source image */
	short		crop_bottom;	/* Lines to skip at bottom of pre-scaled source image */
	short		crop_left;		/* Samples to skip at left of pre-scaled source image */
	short		crop_right;		/* Samples to skip at right of pre-scaled source image */
	short		brightness;		/* signed, 0 == normal */
	short		contrast;		/* signed, 0 == normal */
	short		u_saturation;	/* color (blue) signed, 0 == normal */
	short		v_saturation;	/* color (red) signed, 0 == normal */
	short		hue;			/* signed, 0 == normal */
	unsigned short	volume;		/* 0 == silent */
	unsigned short	audio_output;	/* Speaker, headphones etc. */
	short		radio_modulation;	/* AM FM etc */

	/* The offscreen contexts to which the data should be streamed */
	ExVidMemTag	yplane1;
	ExVidMemTag	uplane1;
	ExVidMemTag	vplane1;
	ExVidMemTag	yplane2;
	ExVidMemTag	uplane2;
	ExVidMemTag	vplane2;

	unsigned	update_flags;		/* Which members in this structure have changed since the last call */

	unsigned	reserved1[7];
} ExCaptureProps;

/* General capabilities of a Video Scaler */
typedef struct scaler_caps {
	unsigned	size;
	unsigned	format;
	unsigned	flags;
	short		src_max_x;
	short		src_max_y;
	short		max_mag_factor_x;
	short		max_mag_factor_y;
	short		max_shrink_factor_x;
	short		max_shrink_factor_y;
	unsigned	reserved[10];
} ExScalerCaps;

/* Status of a Video Frame Capture device */
typedef struct capture_status {
	unsigned	size;
	unsigned	flags;
	unsigned	current_channel;	/* In Hz */
	unsigned	reserved[12];
} ExCaptureStatus;

/* Video capture device's capabilities for a given video format */
typedef struct capture_caps {
	unsigned	size;
	unsigned	flags;

	/*  Info regarding capture unit input */
	unsigned	signal_format;		/* PAL, NTSC etc. */
	unsigned	frame_width;		/* Unscaled width of frames output by capture unit */
	unsigned	frame_height;		/* Unscaled height of frames output by capture unit */
	unsigned	frame_rate;		/* Frames (not fields) per second */

	/*  Info regarding capture unit output */
	unsigned	output_format;		/* YUV, RGB etc. */
	unsigned	stride_granularity;	/* Output buffer stride must be a multiple of this */

	unsigned	reserved[12];
} ExCaptureCaps;

/* Do not use */
typedef union pg_video_addrs {
	struct {
		unsigned long YAddr[2];
		unsigned long YStride;
		/* Following ignored for packed formats */
		unsigned long UAddr[2];
		unsigned long UStride;
		unsigned long VAddr[2];
		unsigned long VStride;
	} yuv;
	struct {
		unsigned long Addr[2];
		unsigned long Stride;
	} rgb;
} ExVideoAddrs;

typedef struct pg_scaler_channel {
	struct pdoffscreencontext*	yplane1;
	struct pdoffscreencontext*	uplane1;
	struct pdoffscreencontext*	vplane1;
	struct pdoffscreencontext*	yplane2;
	struct pdoffscreencontext*	uplane2;
	struct pdoffscreencontext*	vplane2;
	unsigned					flags;
	int							chid;
} ExVideoChannel;

typedef struct pg_tv_frequency_table {
	int			channel_start;
	int			channel_end;
	int			start_frequency;
	int			increment;
	unsigned	reserved[8];
} ExTvFrequencyTable;

typedef struct pg_tv_region {
	char*		name;
	int			Fif;			/* In Hz */
	unsigned	signal_format;	/* PAL, NTSC etc. */
	ExTvFrequencyTable* table;
	int			max_channel;
	unsigned	reserved[8];
} ExTvRegion;

#define Ex_SCALER_CHANNEL_FLAG_BUFFERS_CHANGED	0x00000002	/* Location of buffers moved since last call to Configure */
#define Ex_SCALER_CHANNEL_FLAG_UV_VALID			0x00000004	/* U and V plane buffers valid */

/* Not visible to app */
typedef struct pg_video_objects {
	ExVidMemDesc	yplane1;
	ExVidMemDesc	uplane1;
	ExVidMemDesc	vplane1;
	ExVidMemDesc	yplane2;
	ExVidMemDesc	uplane2;
	ExVidMemDesc	vplane2;
	int				flags;	/* Ex_SCALER_OBJECT_FLAGS_* */
	ExRid			rid;
	unsigned		chid;	/* Scaler channel ID */
} ExVideoObjects;

/* Offscreen Context Flags */
#define Ex_OSC_CRTC_SAFE	 0x00000001	 /* ensure that the crtc can be pointed at it */
#define Ex_OSC_MAIN_DISPLAY	 0x00000002  /* create an offscreen context out of
										    the main display -- NOT the same as Dup(NULL),
										    this one is actually the display, implies
										    CRTC_SAFE. */
#define Ex_OSC_MEM_PAGE_ALIGN 0x00000008 /* Align the offscreen memory to __PAGESIZE */

#define Ex_OSC_MEM_SYS_ONLY         0x00000004  /* This context can *ONLY* live in system ram. */
#define Ex_OSC_MEM_2D_WRITABLE      0x00000010  /* Context must be targetable by the 2D engine. */
#define Ex_OSC_MEM_2D_READABLE      0x00000020  /* Context must be readable by the 2D engine. */

#define Ex_OSC_MEM_HINT_CPU_READ    0x00000100  /* Hint. Allocate this RAM so that it is
                                                   optimized for reading by the CPU. */
#define Ex_OSC_MEM_HINT_CPU_WRITE   0x00000200  /* Hint. Allocate this RAM so that it is
                                                   optimized for writing by the CPU. */
/* misc offscreen flags */
#define __Ex_OSC_INTERNAL_OSC_CREATED 0x00010000
#define Ex_OSC_NO_SURF				  0x00020000	/* Create and offscreen context but do not allocate any memory on the server side */

/* Flags for PdSetOffscreenSurface */
#define Ex_OSC_FLUSH_IF_CURRENT		0x00000001		/* call ExFlush() if the offscreen context is the current context */

/* Offscreen Context Lock related flags */

/* -- creation / type */
#define Ex_OSC_LOCK_SIG     0x00000001  /* signal lock flag */

/* -- lock params */
#define PG_OSC_LOCK_TIMEOUT  0x00000010  /* Time out if lock cannot be obtained */

/* -- return codes */
#define Ex_OSC_LOCK_OK		 		0x00000000	/* No error */
#define Ex_OSC_LOCK_INVALID  		0x00000001  /* lock is invalid */
#define Ex_OSC_LOCK_TIMED_OUT		0x00000002  /* lock couldn't be acquired...timeout */
#define Ex_OSC_NOT_LOCKED 			0x00000003  /* context was already in an unlocked state */
#define Ex_OSC_LOCK_ALREADY_CREATED 0x00000004  /* context already has locks created for it */
#define Ex_OSC_CREATE_LOCK_FAILED   0x00000005  /* lock couldn't be created */
#define Ex_OSC_LOCKED				0x00000006  /* context is locked */
#define Ex_OSC_LOCK_DEADLOCK		0x00000007	/* attempting to lock the context resulted in a dead lock */

/* max # channels in a color model */

#define Ex_CM_MAX_CHANNELS	4

/* color converion fn return values */

#define Ex_CM_SUCCESS	0	/* color mapped cleanly */
#define Ex_CM_WARNING	1	/* color mapped to nearest match */
#define Ex_CM_ERROR		-1	/* error occurred, no mapping performed */

typedef int32_t ExColorChannel;

typedef struct pg_channel_info {
	char* name;
	ExColorChannel minimum;
	ExColorChannel maximum;
	ushort_t flags;
	ushort_t padding;
} ExColorChannelInfo;

/* flags for color channels */

#define Ex_CC_BASE_1		0x1	/* float (between 0.0= min and 1.0=max) entry permitted */
#define Ex_CC_DECIMAL		0x2	/* decimal entry permitted */
#define Ex_CC_HEX			0x4	/* hexadecimal entry permitted */
#define Ex_CC_PERCENT		0x8	/* percentage entry permitted */
#define Ex_CC_ENTRY_MODES	0xf

typedef struct pg_color_model {
	char* name;											/* Color model name */
	int (*compose_f)(ExColorChannel const*, ExColor*);	/* Builds an RGB value from channel info */
	int (*decompose_f)(ExColor, ExColorChannel*);		/* Converts an RGB into consituent channels */
	ExColorChannelInfo* channels;						/* specs for individual channels */
	uint8_t nchannels;									/* number of channels (not including alpha) */
	uint8_t id;											/* Numeric id for color model */
	uint16_t padding;
} ExColorModel;

typedef struct pg_palette {
	char* name;
	char** color_names;
	ExColorChannel* color_data;
	uint16_t flags;
	uint16_t ncolors;
	ExColorModel* model;
} ExPalette;

/* palette flags */

#define Ex_PALETTE_RELEASE_NAME			0x1
#define Ex_PALETTE_RELEASE_COLOR_NAMES	0x2
#define Ex_PALETTE_RELEASE_COLOR_DATA	0x4
#define Ex_PALETTE_RELEASE_COLOR_MODEL	0x8
#define Ex_PALETTE_RELEASE_ALL			0xf

/*
 * LAYERS
 */
typedef struct {
    unsigned int    op;
    unsigned int    salpha;
    unsigned int    dalpha;
} ExLayerAlpha;

typedef struct {
    unsigned int    format;
    long            owner;

    unsigned int    caps;
    unsigned int    alpha_caps;
    unsigned int    alpha_combine_caps;
    unsigned int    chroma_caps;

    /* data range */
    int     max_data_width;
    int     max_data_height;

    /* viewport ranges */
    int     max_src_width;
    int     max_src_height;

    int     max_dst_width;
    int     max_dst_height;
    int     min_dst_width;
    int     min_dst_height;

    /* max difference between src/dst viewports */
    int     max_x_scale;
    int     max_y_scale;
    int     min_x_scale;
    int     min_y_scale;

    unsigned long   reserved[4];
} ExLayerCaps;

/* Layer formats (DISP_LAYER_FORMAT_*) */
#define Ex_LAYER_FORMAT_PAL8            0x00000000
#define Ex_LAYER_FORMAT_ARGB1555        0x00000001
#define Ex_LAYER_FORMAT_RGB565          0x00000002
#define Ex_LAYER_FORMAT_RGB888          0x00000003
#define Ex_LAYER_FORMAT_ARGB8888        0x00000004
#define Ex_LAYER_FORMAT_YUY2            0x00010000
#define Ex_LAYER_FORMAT_UYVY            0x00010001
#define Ex_LAYER_FORMAT_YVYU            0x00010002
#define Ex_LAYER_FORMAT_V422            0x00010003
#define Ex_LAYER_FORMAT_YVU9            0x00020000
#define Ex_LAYER_FORMAT_YV12            0x00020001
#define Ex_LAYER_FORMAT_YUV420          0x00020002

/* General Capabilities (DISP_LAYER_CAP_*) */
#define Ex_LAYER_CAP_FILTER             0x00000001
#define Ex_LAYER_CAP_SCALE_REPLICATE    0x00000002
#define Ex_LAYER_CAP_PAN_SOURCE         0x00000004
#define Ex_LAYER_CAP_SIZE_DEST          0x00000008
#define Ex_LAYER_CAP_PAN_DEST           0x00000010
#define Ex_LAYER_CAP_EDGE_CLAMP         0x00000020
#define Ex_LAYER_CAP_EDGE_WRAP          0x00000040
#define Ex_LAYER_CAP_DISABLE            0x00000080
#define Ex_LAYER_CAP_SET_BRIGHTNESS     0x00000100
#define Ex_LAYER_CAP_SET_CONTRAST       0x00000200
#define Ex_LAYER_CAP_SET_SATURATION     0x00000400
#define Ex_LAYER_CAP_ALPHA_WITH_CHROMA  0x00000800
#define Ex_LAYER_CAP_MAIN_DISPLAY       0x80000000

/* Alpha Combine Capabilities (DISP_ALPHA_BLEND_CAP_*) */
#define Ex_LAYER_ALPHA_COMBINE_CAP_SPP_WITH_DG  0x00000001  /* Source Per-pixel with Dest global supported */
#define Ex_LAYER_ALPHA_COMBINE_CAP_SG_WITH_DPP  0x00000002  /* Source global with Dest Per-pixel supported */
#define Ex_LAYER_ALPHA_COMBINE_CAP_SPP_WITH_DPP 0x00000004  /* Source per-pixel with Dest per-pixel supported */

/* Alpha Operations (DISP_ALPHA_* | DISP_BLEND_*) */
#define Ex_LAYER_ALPHA_M1_SRC_PIXEL_ALPHA   0x00010000
#define Ex_LAYER_ALPHA_M1_DST_PIXEL_ALPHA   0x00020000
#define Ex_LAYER_ALPHA_M1_GLOBAL            0x00040000
#define Ex_LAYER_ALPHA_M1_MAP               0x00080000
#define Ex_LAYER_ALPHA_M2_SRC_PIXEL_ALPHA   0x01000000
#define Ex_LAYER_ALPHA_M2_DST_PIXEL_ALPHA   0x02000000
#define Ex_LAYER_ALPHA_M2_GLOBAL            0x04000000
#define Ex_LAYER_ALPHA_M2_MAP               0x08000000

#define Ex_LAYER_BLEND_SRC_M1_ALPHA             0x0100
#define Ex_LAYER_BLEND_SRC_ONE_MINUS_M1_ALPHA   0x0200
#define Ex_LAYER_BLEND_SRC_M2_ALPHA             0x0400
#define Ex_LAYER_BLEND_SRC_ONE_MINUS_M2_ALPHA   0x0800

#define Ex_LAYER_BLEND_DEST_M1_ALPHA            0x0001
#define Ex_LAYER_BLEND_DEST_ONE_MINUS_M1_ALPHA  0x0002
#define Ex_LAYER_BLEND_DEST_M2_ALPHA            0x0004
#define Ex_LAYER_BLEND_DEST_ONE_MINUS_M2_ALPHA  0x0008

/* Chromakey Capabilities (see DISP_LAYER_CHROMAKEY_CAP_*) */
#define Ex_LAYER_CHROMAKEY_CAP_SRC_SINGLE   0x00000001
#define Ex_LAYER_CHROMAKEY_CAP_DST_SINGLE   0x00000100
#define Ex_LAYER_CHROMAKEY_CAP_SHOWTHROUGH  0x00000800
#define Ex_LAYER_CHROMAKEY_CAP_BLOCK        0x00001000

/* Edge modes */
#define Ex_LAYER_EDGE_UNDEFINED     0
#define Ex_LAYER_EDGE_WRAP          1
#define Ex_LAYER_EDGE_CLAMP         2

/* Filter modes */
#define Ex_LAYER_NO_FILTER          0
#define Ex_LAYER_FILTER             1

/* ExSetLayerArg() parameters */
#define Ex_LAYER_ARG_ACTIVE         1
#define Ex_LAYER_ARG_FORMAT_INDEX   2
#define Ex_LAYER_ARG_SRC_VIEWPORT   3
#define Ex_LAYER_ARG_DST_VIEWPORT   4
#define Ex_LAYER_ARG_BRIGHTNESS     5
#define Ex_LAYER_ARG_SATURATION     6
#define Ex_LAYER_ARG_CONTRAST       7
#define Ex_LAYER_ARG_CHROMA         8
#define Ex_LAYER_ARG_ALPHA          9
#define Ex_LAYER_ARG_EDGE_MODE      10
#define Ex_LAYER_ARG_FILTER_MODE    11
#define Ex_LAYER_ARG_LIST_BEGIN     12
#define Ex_LAYER_ARG_LIST_END       13

#ifdef __cplusplus
}
#endif

#include <expackpop.h>

#endif//__exgraph_h__
