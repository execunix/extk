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

#include <eximage.h>
#include <exdebug.h>
#include <exerror.h>
#include <jpeglib.h>
#include <setjmp.h>
#include <stdio.h>

#pragma comment(lib, "libjpeg.lib")

static jmp_buf jpg_setjmp_buffer;

static void jpg_error_exit(j_common_ptr cinfo)
{
	char buffer[JMSG_LENGTH_MAX];
	(*cinfo->err->format_message)(cinfo, buffer);
	dprint1("jpg_error: %s\n", buffer);
	longjmp(jpg_setjmp_buffer, 1);
}

ExImage*
ExImageLoadJpg(ExImage* image, HANDLE hFile, const wchar* fname, long flags)
{
	struct jpeg_decompress_struct cinfo;
	struct jpeg_error_mgr jerr;
	JSAMPARRAY buffer;
	int row_stride;
	FILE* infile;

	if ((infile = _wfopen(fname, L"rb")) == NULL) {
		ExError(L"%s(%s) - open fail.\n", __funcw__, fname);
		return NULL;
	}
	cinfo.err = jpeg_std_error(&jerr);
	jerr.error_exit = jpg_error_exit;
	if (setjmp(jpg_setjmp_buffer)) {
		jpeg_destroy_decompress(&cinfo);
		fclose(infile);
		if (image) ExImageRelease(image);
		return NULL;
	}
	jpeg_create_decompress(&cinfo);
	jpeg_stdio_src(&cinfo, infile);
	jpeg_read_header(&cinfo, TRUE);

	cinfo.out_color_space		= JCS_RGB;
	cinfo.dct_method			= JDCT_FASTEST;
	cinfo.do_fancy_upsampling	= FALSE;
	cinfo.two_pass_quantize		= FALSE;
	cinfo.scale_num				= 1;
	cinfo.scale_denom			= 2;
	jpeg_calc_output_dimensions(&cinfo);
	if (cinfo.progressive_mode) {
		ExError(L"%s(%s) - progressive_mode.\n", __funcw__, fname);
		image = NULL;
		goto jpg_cleanup;
	}
	image = ExImageCreate(image, cinfo.output_width, cinfo.output_height, Ex_IMAGE_DIRECT_8888, flags);
	if (!(flags & Ex_ImageAlloc)) { // is Ex_ImageQuery ?
		goto jpg_cleanup;
	}
	if (image == NULL || image->bits == NULL) {
		ExError(L"%s(%s) - image alloc fail.\n", __funcw__, fname);
		goto jpg_cleanup;
	}
	jpeg_start_decompress(&cinfo);
	row_stride = cinfo.output_width * cinfo.output_components;
	buffer = (*cinfo.mem->alloc_sarray)((j_common_ptr)&cinfo, JPOOL_IMAGE, row_stride, 1);
	while (cinfo.output_scanline < cinfo.output_height) {
		uchar* dst_ptr = image->bits + image->bpl * cinfo.output_scanline;
		uchar* src_ptr = buffer[0];
		jpeg_read_scanlines(&cinfo, buffer, 1);
		for (uint x = 0; x < cinfo.output_width; x++) {
			*dst_ptr++ = src_ptr[2];
			*dst_ptr++ = src_ptr[1];
			*dst_ptr++ = src_ptr[0];
			*dst_ptr++ = 0xff;
			src_ptr += 3;
		}
	}
	jpeg_finish_decompress(&cinfo);
jpg_cleanup:
	jpeg_destroy_decompress(&cinfo);
	fclose(infile);
	if (jerr.num_warnings) {
		dprintf("jerr.num_warnings=%d\n", jerr.num_warnings);
	}
	return image;
}
