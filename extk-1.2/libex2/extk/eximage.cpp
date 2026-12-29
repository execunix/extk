/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "eximage.h"
#include "extools.h"
#include <new>
#include "exiconv.h"
#include "exim-io.h"
#include "exglbitmap.h"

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
        image = NULL;
    }
    return image;
}

bool ExImage::init(int32 width, int32 height, uint32 type)
{
    if (bits || crs || !setInfo(width, height, type))
        return false;
    this->flags |= Ex_ImageAlloc;
    if ((this->bits = (uint8*)malloc(getBitsSize())) == NULL) {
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
    if (bits || crs || !buffer.data || (reinterpret_cast<uintptr_t>(buffer.data) & 3U) ||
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
    crs = nullptr;
    if (bits != NULL) {
        if (!(flags & Ex_ShmemBits)) free(bits);
        bits = NULL;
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
    exassert(this->bits == NULL);
    const int32 bpp = getBitsPerPixel(type);
    const int32 stride = getBytesPerLine(width, bpp);
    // Drawing and presentation use signed 32-bit byte offsets.
    if (!stride || height <= 0 || stride > INT32_MAX / height) {
        exerror("%s(%d,%d,%08x) - invalid param.\n", _func_, width, height, type);
        return false;
    }
    this->flags |= Ex_ImageQuery;
    this->type = type;
    this->bpp = bpp;
    this->bpl = stride;
    this->width = width;
    this->height = height;
    return true;
}

static bool imageExtension(std::string_view ext, std::string_view lower) noexcept
{
    if (ext.size() != lower.size()) return false;
    for (size_t i = 0; i < ext.size(); ++i) {
        const char c = ext[i];
        if ((c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c) != lower[i]) return false;
    }
    return true;
}

bool ExImage::load(const char* fname, bool query)
{
    const auto ext = fname ? ExPath::extension(fname) : std::string_view{};
    uint32 imageFormat;
    if (imageExtension(ext, "jpg") || imageExtension(ext, "jpeg") || imageExtension(ext, "jpe"))
        imageFormat = Ex_IMM_JPG;
    else if (imageExtension(ext, "png"))
        imageFormat = Ex_IMM_PNG;
    else if (imageExtension(ext, "bmp"))
        imageFormat = Ex_IMM_BMP;
    else {
        clear();
        return false;
    }
#ifdef WIN32
    std::wstring path;
    const ExIoFd file = exWin32Path(fname, path)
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
    const uint32 key = (bits || crs) ? 0U : chroma;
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
    format = imageFormat;
    bool ok = false;
    switch (imageFormat) {
        case Ex_IMM_BMP:
            chroma = key;
            ok = loadBmp(file, query);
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
    if (query)
        return true;

    if (format == Ex_IMM_PNG)
        preMultiply();
    crs = this;
    return true;
}

namespace {

using ExglBitmapOp::Fill;

ExglBitmap writable(ExImage& image) noexcept
{
    image.flags &= ~ExglBitmapOp::AlphaMask;
    return { image.bpp == 32 ? image.bits : nullptr, image.width, image.height, image.bpl };
}

ExglSource readable(const ExImage& image) noexcept
{
    return { image.bpp == 32 ? image.bits : nullptr, image.width, image.height, image.bpl };
}

// Distinct borrowed images may overlap even when their first rows differ.
// Copy and transform kernels require disjoint storage, including row padding.
bool overlaps(const ExImage& a, const ExImage& b) noexcept
{
    if (!((a.flags | b.flags) & Ex_ShmemBits)) return false;
    const auto x = reinterpret_cast<uintptr_t>(a.bits);
    const auto y = reinterpret_cast<uintptr_t>(b.bits);
    return x <= y ? y - x < a.getBitsSize() : x - y < b.getBitsSize();
}

void transfer(ExImage* dst, int32 dx, int32 dy, int32 w, int32 h,
              const ExImage* src, int32 sx, int32 sy, ExglBitmapOp::Blit mode) noexcept
{
    if (dst && src && dst != src && !overlaps(*dst, *src))
        ExglBitmapOp::blit(writable(*dst), dx, dy, w, h, readable(*src), sx, sy, mode, src->flags);
}

} // namespace

void exglMarkReadOnly(ExImage& src) noexcept
{
    using namespace ExglBitmapOp;
    src.flags &= ~AlphaMask;
    const auto image = readable(src);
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
    src.flags |= transparent ? (opaque ? Binary : Transparent) : Opaque;
}

bool ExImage::getPixel(int32 x, int32 y, uint32& argb) const noexcept
{
    const auto image = readable(*this);
    if (!image.contains(x, y))
        return false;
    argb = image.row(y)[x];
    return true;
}

bool ExImage::setPixel(int32 x, int32 y, uint32 argb) noexcept
{
    if (!readable(*this).contains(x, y))
        return false;
    writable(*this).row(y)[x] = argb;
    return true;
}

bool ExImage::fill(uint32 argb) noexcept
{
    if (!readable(*this).valid())
        return false;
    ExglBitmapOp::fill(writable(*this), nullptr, Fill::Replace, argb);
    return true;
}

bool ExImage::makeTrans(uint32 transColor) noexcept
{
    if (!readable(*this).valid())
        return false;
    ExglBitmapOp::colorKey(writable(*this), transColor);
    return true;
}

bool ExImage::makeGhost() noexcept
{
    return applyOpacity(128);
}

bool ExImage::applyOpacity(uint8 opacity) noexcept
{
    if (!readable(*this).valid())
        return false;
    ExglBitmapOp::applyOpacity(writable(*this), opacity);
    return true;
}

bool ExImage::grayscale() noexcept
{
    if (!readable(*this).valid())
        return false;
    ExglBitmapOp::grayscale(writable(*this));
    return true;
}

bool ExImage::invert() noexcept
{
    if (!readable(*this).valid())
        return false;
    ExglBitmapOp::invert(writable(*this));
    return true;
}

bool ExImage::flip(bool horizontal, bool vertical) noexcept
{
    if (!readable(*this).valid())
        return false;
    ExglBitmapOp::flip(writable(*this), horizontal, vertical);
    return true;
}

bool ExImage::scaleFrom(const ExImage& src, const ExBox* area) noexcept
{
    if (overlaps(*this, src)) return false;
    return ExglBitmapOp::scale(writable(*this), readable(src), area);
}

bool ExImage::rotateFrom(const ExImage& src, int32 degrees) noexcept
{
    if (overlaps(*this, src)) return false;
    return ExglBitmapOp::rotate(writable(*this), readable(src), degrees);
}

void ExImage::preMultiply()
{
    ExglBitmapOp::premultiply(writable(*this));
}

void ExImage::fillBoxAlphaEx(const ExBox* box, uint8 alpha, uint8 a_out)
{
    const uint32 outside = uint32(a_out) << 24;
    ExglBitmapOp::fill(writable(*this), box, Fill::Alpha, uint32(alpha) << 24, &outside);
}

void ExImage::fillBoxAlpha(const ExBox* box, uint8 alpha)
{
    ExglBitmapOp::fill(writable(*this), box, Fill::Alpha, uint32(alpha) << 24);
}

void ExImage::fillBoxRgbEx(const ExBox* box, uint32 rgb, uint32 rgb_out)
{
    const uint32 outside = rgb_out & 0x00ffffffU;
    ExglBitmapOp::fill(writable(*this), box, Fill::Rgb, rgb & 0x00ffffffU, &outside);
}

void ExImage::fillBoxRgb(const ExBox* box, uint32 rgb)
{
    ExglBitmapOp::fill(writable(*this), box, Fill::Rgb, rgb & 0x00ffffffU);
}

void ExImage::fillBoxEx(const ExBox* box, uint32 color, uint32 c_out)
{
    ExglBitmapOp::fill(writable(*this), box, Fill::Color, color, &c_out);
}

void ExImage::fillBox(const ExBox* box, uint32 color)
{
    ExglBitmapOp::fill(writable(*this), box, Fill::Color, color);
}

void ExImage::drawBox(const ExBox* box, uint32 color)
{
    ExglBitmapOp::fill(writable(*this), box, Fill::Border, color);
}

void ExImage::Blit(ExImage* dst, int32 dx, int32 dy, int32 w, int32 h,
                   const ExImage* src, int32 sx, int32 sy)
{
    transfer(dst, dx, dy, w, h, src, sx, sy, ExglBitmapOp::Blit::Copy);
}

void ExImage::BlitRgb(ExImage* dst, int32 dx, int32 dy, int32 w, int32 h,
                      const ExImage* src, int32 sx, int32 sy)
{
    Blit(dst, dx, dy, w, h, src, sx, sy);
}

void ExImage::BlitAlpha(ExImage* dst, int32 dx, int32 dy, int32 w, int32 h,
                        const ExImage* src, int32 sx, int32 sy)
{
    transfer(dst, dx, dy, w, h, src, sx, sy, ExglBitmapOp::Blit::Alpha);
}

void ExImage::BlitAlphaOver(ExImage* dst, int32 dx, int32 dy, int32 w, int32 h,
                            const ExImage* src, int32 sx, int32 sy)
{
    transfer(dst, dx, dy, w, h, src, sx, sy, ExglBitmapOp::Blit::Over);
}
