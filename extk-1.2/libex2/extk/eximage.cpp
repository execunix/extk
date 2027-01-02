/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "eximage.h"
#include "explat.h"
#include <new>
#include "exim-io.h"
#include "exgl.h"

ExImage::~ExImage()
{
    clear();
}

ExImage* // static
ExImage::create(int32 width, int32 height, uint32 type)
{
    ExImage* image = new (std::nothrow) ExImage;
    if (!image)
        return nullptr;
    image->flags |= Ex_ImageFreeMemory;
    if (!image->init(width, height, type)) {
        delete image;
        image = nullptr;
    }
    return image;
}

bool ExImage::init(int32 width, int32 height, uint32 type)
{
    if (bits || !setInfo(width, height, type))
        return false;
    this->flags |= Ex_ImageAlloc;
    if ((this->bits = (uint8*)malloc(getBitsSize())) == nullptr) {
        exerror("%s(%d,%d,%08x) - malloc fail.\n", _func_, width, height, type);
        this->clear();
        return false;
    }
    return true;
}

bool ExImage::init(int32 width, int32 height, uint32 type, Buffer buffer)
{
    const int32 minimum = getBytesPerLine(width, getBitsPerPixel(type));
    const int32 stride = buffer.stride ? buffer.stride : minimum;
    if (bits || !buffer.data || (reinterpret_cast<uintptr_t>(buffer.data) & 3U) ||
        !minimum || stride < minimum || (stride & 3) || height <= 0 ||
        stride > INT32_MAX / height || buffer.bytes < static_cast<size_t>(stride) * height)
        return false;
    if (!setInfo(width, height, type)) return false;
    bpl = stride;
    bits = static_cast<uint8*>(buffer.data);
    flags |= Ex_ShmemBits;
    return true;
}

void ExImage::clear()
{
    if (bits != nullptr) {
        if (!(flags & Ex_ShmemBits)) free(bits);
        bits = nullptr;
    }
    type = 0U;
    bpp = bpl = 0;
    width = height = 0;
    format = 0U;
    chroma = 0U;
    flags &= Ex_ImageFreeMemory;
}

bool ExImage::setInfo(int32 width, int32 height, uint32 type)
{
    exassert(this->bits == nullptr);
    const int32 bpp = getBitsPerPixel(type);
    const int32 stride = getBytesPerLine(width, bpp);
    // Drawing and presentation use signed 32-bit byte offsets.
    if (!stride || height <= 0 || stride > INT32_MAX / height) {
        exerror("%s(%d,%d,%08x) - invalid param.\n", _func_, width, height, type);
        return false;
    }
    if (flags & Ex_ImageQuery) {
        format = 0U;
        chroma = 0U;
        flags &= ~Ex_ImageQuery;
    }
    this->type = type;
    this->bpp = bpp;
    this->bpl = stride;
    this->width = width;
    this->height = height;
    return true;
}

namespace {

bool imageExtension(std::string_view ext, std::string_view lower) noexcept
{
    if (ext.size() != lower.size()) return false;
    for (size_t i = 0; i < ext.size(); ++i) {
        const char c = ext[i];
        if ((c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c) != lower[i]) return false;
    }
    return true;
}

} // namespace

bool ExImage::load(const char* fname, bool query)
{
    const auto ext = fname ? ExPath::extension(fname) : std::string_view{};
    uint32 imageFormat;
    if (imageExtension(ext, "jpg") || imageExtension(ext, "jpeg") || imageExtension(ext, "jpe"))
        imageFormat = Ex_IMM_JPG;
    else if (imageExtension(ext, "png"))
        imageFormat = Ex_IMM_PNG;
    else if (imageExtension(ext, "tif") || imageExtension(ext, "tiff"))
        imageFormat = Ex_IMM_TIFF;
    else if (imageExtension(ext, "gif"))
        imageFormat = Ex_IMM_GIF;
    else if (imageExtension(ext, "bmp"))
        imageFormat = Ex_IMM_BMP;
    else {
        clear();
        return false;
    }
#ifdef WIN32
    std::wstring path;
    const ExIoFd file = ExPath::toWin32(fname, path)
        ? CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                      OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)
        : INVALID_HANDLE_VALUE;
    if (file == INVALID_HANDLE_VALUE) {
#else
    const ExIoFd file = open(fname, O_RDONLY);
    if (file < 0) {
#endif
        clear();
        return false;
    }
    const bool ok = loadFd(file, imageFormat, query);
#ifdef WIN32
    CloseHandle(file);
#else
    close(file);
#endif
    return ok;
}

bool ExImage::loadFd(ExIoFd file, uint32 imageFormat, bool query)
{
    // Keep a caller-supplied BMP color key across a metadata query.
    const uint32 key = bits ? 0U : chroma;
    clear();
    if (file == ExIoFdNone)
        return false;
#ifdef WIN32
    if (file == INVALID_HANDLE_VALUE)
        return false;
#endif
    const int64 pos = exImagePosition(file);
    if (pos < 0 || (pos && !exImageSeek(file, 0)))
        return false;
    bool ok = false;
    switch (imageFormat) {
        case Ex_IMM_BMP:
            chroma = key;
            ok = loadBmp(file, query);
            break;
        case Ex_IMM_TIFF:
            ok = loadTiff(file, query);
            break;
        case Ex_IMM_GIF:
            ok = loadGif(file, query);
            break;
        case Ex_IMM_JPG:
            ok = loadJpg(file, query);
            break;
        case Ex_IMM_PNG:
            ok = loadPng(file, query);
            break;
    }
    if (!exImageSeek(file, pos))
        ok = false;
    if (!ok) {
        clear();
        return false;
    }
    format = imageFormat;
    if (query) {
        flags |= Ex_ImageQuery;
        return true;
    }

    if (format == Ex_IMM_PNG)
        preMultiply();
    return true;
}

void ExImage::markReadOnly() noexcept
{
    exglBitmapInvalidate(*this);
    const auto image = ExglSource::from(*this);
    if (!image.valid())
        return;
    bool opaque = false;
    bool transparent = false;
    for (int32 y = 0; y < image.height; ++y) {
        const auto* p = image.row(y);
        for (int32 x = 0; x < image.width; ++x) {
            if (!p[x])
                transparent = true;
            else if ((p[x] >> 24) == 255)
                opaque = true;
            else
                return;
        }
    }
    flags |= transparent ? (opaque ? ExglBitmapBinary : ExglBitmapTransparent) : ExglBitmapOpaque;
}

uint32 ExImage::premultiplyArgb(uint32 argb) noexcept
{
    return exglScale(argb | 0xff000000U, argb >> 24);
}

bool ExImage::getPixel(int32 x, int32 y, uint32& argb) const noexcept
{
    const auto image = ExglSource::from(*this);
    if (!image.contains(x, y))
        return false;
    argb = image.row(y)[x];
    return true;
}

bool ExImage::setPixel(int32 x, int32 y, uint32 argb) noexcept
{
    const auto image = ExglBitmap::from(*this);
    if (!image.contains(x, y))
        return false;
    exglBitmapInvalidate(*this);
    image.row(y)[x] = argb;
    return true;
}

bool ExImage::fill(uint32 argb) noexcept
{
    return exglBitmapFill(*this, ExBox(0), argb);
}

bool ExImage::makeTrans(uint32 transColor) noexcept
{
    const auto image = ExglBitmap::from(*this);
    if (!image.valid()) return false;
    exglBitmapInvalidate(*this);
    exglBitmapColorKey(image, transColor);
    return true;
}

bool ExImage::applyOpacity(uint8 opacity) noexcept
{
    const auto image = ExglBitmap::from(*this);
    if (!image.valid()) return false;
    if (opacity == 255) return true;
    exglBitmapInvalidate(*this);
    exglBitmapApplyOpacity(image, opacity);
    return true;
}

bool ExImage::grayscale() noexcept
{
    const auto image = ExglBitmap::from(*this);
    if (!image.valid()) return false;
    exglBitmapInvalidate(*this);
    exglBitmapGrayscale(image);
    return true;
}

bool ExImage::invert() noexcept
{
    const auto image = ExglBitmap::from(*this);
    if (!image.valid()) return false;
    exglBitmapInvalidate(*this);
    exglBitmapInvert(image);
    return true;
}

bool ExImage::flip(bool horizontal, bool vertical) noexcept
{
    const auto image = ExglBitmap::from(*this);
    if (!image.valid()) return false;
    if ((!horizontal || width == 1) && (!vertical || height == 1)) return true;
    exglBitmapInvalidate(*this);
    exglBitmapFlip(image, horizontal, vertical);
    return true;
}

void ExImage::preMultiply()
{
    exglBitmapPremultiply(ExglBitmap::from(*this));
}
