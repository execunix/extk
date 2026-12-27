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

int ex_image_shmem_serial = 0;

ExImage* ExImageLoadBmp(ExImage* image, HANDLE hFile, const wchar* fname, long flags);
ExImage* ExImageLoadGif(ExImage* image, HANDLE hFile, const wchar* fname, long flags);
ExImage* ExImageLoadJpg(ExImage* image, HANDLE hFile, const wchar* fname, long flags);
ExImage* ExImageLoadPng(ExImage* image, HANDLE hFile, const wchar* fname, long flags);

static void* dflt_free(void* memory, int type)
{
	free(memory);
	return NULL;
}

static void* dflt_alloc(long nbytes, int type)
{
	return malloc(nbytes);
}

static ExMethods dflt_methods = {
	0,
	dflt_free,
	dflt_alloc,
	NULL,//dflt_error,
	NULL,//dflt_warning,
	NULL,//dflt_progress,
	ExSize(0, 0),
	NULL,
	0
};

void
ExImageRelease(ExImage* image)
{
	assert(image);
	assert(image->alpha == NULL);
	if (image->alpha) {
		if (image->flags & Ex_ReleaseAlphaMap) {
			// TBD
		}
		image->alpha = NULL;
	}
	if (image->bits) {
		if (image->flags & Ex_ReleaseBits) {
			if (image->flags & Ex_ShmemBits) {
				ExShmemDestroy(image->bits);
			} else {
				free(image->bits);
			}
		}
		image->bits = NULL;
	}
	if (image->flags & Ex_ImageFreeMemory) {
		image->flags = 0;
		exfree(image);
	}
}

ExImage*
ExImageCreate(ExImage* image, int width, int height, int type, long flags)
{
	int bpp = ExGetBitsPerPixel(type);
	if (bpp == 0 || width <= 0 || height <= 0) {
		ExError(L"%s(%d,%d,%p,%p) - invalid param.\n",
			__funcw__, width, height, type, flags);
		return NULL;
	}
	if (image == NULL) { // alloc new instance
		image = (ExImage*)exalloc(sizeof(ExImage));
		if (image == NULL) {
			ExError(L"%s(%d,%d,%p,%p) - exalloc fail.\n",
				__funcw__, width, height, type, flags);
			return NULL;
		}
		flags |= Ex_ImageFreeMemory;
	} else { // use given instance
		flags &= ~Ex_ImageFreeMemory;
	}
	flags |= Ex_ImageQuery; // TBD
	exmemset4(image, 0, sizeof(ExImage));
	image->flags = flags;
	image->type = type;
	image->bpp = bpp;
	image->bpl = ExGetBytesPerLine(width, bpp);
	image->width = width;
	image->height = height;
	if (!(flags & Ex_ImageAlloc)) { // is Ex_ImageQuery ?
	//	image->flags &= Ex_ImageFreeMemory;
		return image;
	}
//	int size = image->bpl*image->height;
	int size = ExGetImageSize(image);
	assert(size > 0);
	if (flags & Ex_ShmemBits) {
		wchar name[256];
		_snwprintf(name, 255, L"ExImage%04d:%dx%d",
			++ex_image_shmem_serial, image->width, image->height);
		image->bits = (uchar*)ExShmemCreate(size, name);
		if (image->bits == NULL) {
			ExError(L"%s(%d,%d,%p,%p) - ExShmemCreate fail.\n",
				__funcw__, width, height, type, flags);
		}
	} else {
		image->bits = (uchar*)malloc(size);
		if (image->bits == NULL) {
			ExError(L"%s(%d,%d,%p,%p) - malloc fail.\n",
				__funcw__, width, height, type, flags);
		}
	}
//	assert(image->bits);
	if (image->bits == NULL) {
		ExImageRelease(image);
		image = NULL;
	}
	return image;
}

ExImage*
ExImageLoad(ExImage* image, const wchar* fname, long flags)
{
	if (!(fname && *fname)) {
		ExError(L"%s - invalid filename.\n", __funcw__);
		return NULL;
	}
	const wchar* ext = NULL;
	const wchar* p = fname;
	for (; *p; p++)
		if (*p == '.')
			ext = p + 1;
	if (ext == NULL) {
		ExError(L"%s(%s) - invalid extension.\n", __funcw__, fname);
		return NULL;
	}
	HANDLE hFile = CreateFile(fname, GENERIC_READ, 0, NULL,
							  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		ExError(L"%s(%s) - CreateFile fail.\n", __funcw__, fname);
		return NULL;
	}
	DWORD dwRead = 0;
	unsigned char hdr[8];
	ReadFile(hFile, hdr, 8, &dwRead, NULL);
	SetFilePointer(hFile, 0, NULL, FILE_BEGIN);
	if (_wcsnicmp(ext, L"png", 3) == 0) {
		assert(hdr[0] == 0x89 && hdr[1] == 'P' && hdr[2] == 'N' && hdr[3] == 'G');
		image = ExImageLoadPng(image, hFile, fname, flags);
		if (image) image->format = Ex_IMM_PNG;
		goto clean;
	}
	if (_wcsnicmp(ext, L"bmp", 3) == 0) {
		assert(hdr[0] == 'B' && hdr[1] == 'M');
		image = ExImageLoadBmp(image, hFile, fname, flags);
		if (image) image->format = Ex_IMM_BMP;
		goto clean;
	}
	if (_wcsnicmp(ext, L"jp", 2) == 0) {
		CloseHandle(hFile);
		assert(hdr[0] == 0xff && hdr[1] == 0xd8);
		image = ExImageLoadJpg(image, NULL, fname, flags);
		if (image) image->format = Ex_IMM_JPG;
		return image;
	}
	ExError(L"%s(%s) - unknown image format.\n", __funcw__, fname);
clean:
	CloseHandle(hFile);
	return image;
}

ExImage*
ExImageLoadEx(ExImage* image, const wchar* fname, const ExMethods* methods)
{
	// TBD
	return NULL;
}

int
ExImageMakeTrans(ExImage* image, ExColor trans_color)
{
	// TBD
	return 0;
}

int
ExImageMakeGhost(ExImage* image)
{
	// TBD
	return 0;
}

