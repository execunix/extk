/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "eximage.h"
#ifndef EX_NO_PNG
#include "exim-io.h"
#include "exglbitmap.h"
#include "exiconv.h"
#include <memory>
#include <new>
#include <png.h>

#if defined(_MSC_VER)
#pragma comment(lib, "libpng.lib")
#endif

static void s_png_read_data(png_structp png, png_bytep data, png_size_t size)
{
    const auto* file = static_cast<const ExIoFd*>(png_get_io_ptr(png));
    if (!exImageRead(*file, data, size))
        png_error(png, "read error");
}

namespace {

void writeData(png_structp png, png_bytep data, png_size_t size)
{
    const auto file = *static_cast<const ExIoFd*>(png_get_io_ptr(png));
    while (size) {
#ifdef WIN32
        DWORD n = 0;
        const DWORD chunk = static_cast<DWORD>(std::min<size_t>(size, MAXDWORD));
        if (!WriteFile(file, data, chunk, &n, nullptr) || !n)
            png_error(png, "write error");
#else
        const ssize_t n = write(file, data, size);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            png_error(png, "write error");
#endif
        data += n;
        size -= n;
    }
}

bool canSave(const ExImage& image) noexcept
{
    return image.bpp == 32 && ExGlSource{image.bits, image.width, image.height, image.bpl}.valid();
}

} // namespace

bool ExImage::savePng(const char* fname) const
{
    if (!fname || !*fname || !canSave(*this))
        return false;
#ifdef WIN32
    std::wstring path;
    if (!exWin32Path(fname, path))
        return false;
    const ExIoFd file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
#else
    const ExIoFd file = open(fname, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (file < 0)
        return false;
#endif
    const bool ok = savePngFd(file);
#ifdef WIN32
    return CloseHandle(file) && ok;
#else
    return close(file) == 0 && ok;
#endif
}

bool ExImage::savePngFd(ExIoFd file) const
{
    if (file == ExIoFdNone || !canSave(*this))
        return false;
#ifdef WIN32
    if (file == INVALID_HANDLE_VALUE)
        return false;
#endif
    // Allocate before setjmp. No C++ objects need unwinding on a libpng error.
    std::unique_ptr<uint8[]> row(new (std::nothrow) uint8[size_t(width) * 4]);
    if (!row)
        return false;
    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png)
        return false;
    png_infop info = png_create_info_struct(png);
    if (!info) {
        png_destroy_write_struct(&png, nullptr);
        return false;
    }
    if (setjmp(png_jmpbuf(png))) {
        png_destroy_write_struct(&png, &info);
        return false;
    }
    png_set_write_fn(png, &file, writeData, nullptr);
    png_set_IHDR(png, info, width, height, 8, PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
    png_write_info(png, info);
    const ExGlSource src { bits, width, height, bpl };
    for (int32 y = 0; y < height; ++y) {
        const auto* s = src.row(y);
        uint8* d = row.get();
        for (int32 x = 0; x < width; ++x) {
            const uint32 p = s[x];
            const uint32 a = ExAValue(p);
            const auto straight = [a](uint32 v) {
                return static_cast<uint8>(a ? std::min(255U, (v * 255 + a / 2) / a) : 0);
            };
            *d++ = straight(ExRValue(p));
            *d++ = straight(ExGValue(p));
            *d++ = straight(ExBValue(p));
            *d++ = static_cast<uint8>(a);
        }
        png_write_row(png, row.get());
    }
    png_write_end(png, info);
    png_destroy_write_struct(&png, &info);
    return true;
}

bool ExImage::loadPng(ExIoFd file, bool query)
{
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png)
        return false;
    png_infop info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, nullptr, nullptr);
        return false;
    }
    if (setjmp(png_jmpbuf(png))) {
        png_destroy_read_struct(&png, &info, nullptr);
        return false;
    }
    png_set_read_fn(png, &file, s_png_read_data);
    png_read_info(png, info);
    const png_uint_32 w = png_get_image_width(png, info);
    const png_uint_32 h = png_get_image_height(png, info);
    if (query) {
        png_destroy_read_struct(&png, &info, nullptr);
        return setInfo(w, h, Ex_IMAGE_DIRECT_8888);
    }
    if (!init(w, h, Ex_IMAGE_DIRECT_8888)) {
        png_destroy_read_struct(&png, &info, nullptr);
        return false;
    }

    // Keep encoded colors and alpha. A suggested background (bKGD) must
    // not flatten a resource before the renderer knows its destination.
    const int depth = png_get_bit_depth(png, info);
    const int color = png_get_color_type(png, info);
    if (depth == 16)
        png_set_strip_16(png);
    if (color == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png);
    if (color == PNG_COLOR_TYPE_GRAY && depth < 8)
        png_set_expand_gray_1_2_4_to_8(png);
    if (png_get_valid(png, info, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(png);
    else if (!(color & PNG_COLOR_MASK_ALPHA))
        png_set_filler(png, 0xff, PNG_FILLER_AFTER);
    if (color == PNG_COLOR_TYPE_GRAY || color == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(png);
    png_set_bgr(png);
    const int passes = png_set_interlace_handling(png);
    png_read_update_info(png, info);
    if (png_get_bit_depth(png, info) != 8 || png_get_channels(png, info) != 4 ||
        png_get_rowbytes(png, info) != static_cast<png_size_t>(bpl))
        png_error(png, "unexpected pixel format");

    // Reuse the destination rows across Adam7 passes without a row table.
    for (int pass = 0; pass < passes; ++pass) {
        for (int32 y = 0; y < height; ++y)
            png_read_row(png, bits + y * bpl, nullptr);
    }
    png_read_end(png, nullptr);
    png_destroy_read_struct(&png, &info, nullptr);
    return true;
}
#else
bool ExImage::savePng(const char*) const { return false; }
bool ExImage::savePngFd(ExIoFd) const { return false; }
bool ExImage::loadPng(ExIoFd, bool) { return false; }
#endif
