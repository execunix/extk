/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exglsurface.h"
#include "exglbitmap.h"
#include "eximage.h"
#include <new>

ExglStatus ExglSurface::status(const ExImage* s) noexcept
{
    if (!s || !s->bits) return ExglStatus::NullPointer;
    return ExglSource::from(*s).valid()
        ? ExglStatus::Ok : ExglStatus::InvalidSize;
}

int ExglSurface::strideForWidth(ExglFormat format, int width) noexcept
{
    const int32 stride = ExImage::getBytesPerLine(width, 32);
    return format == ExglFormat::Argb32 && stride ? stride : -1;
}

ExImage* ExglSurface::create(ExglFormat format, int w, int h)
{
    if (strideForWidth(format, w) < 0 || h <= 0) return nullptr;
    auto* const s = ExImage::create(w, h, Ex_IMAGE_DIRECT_8888);
    if (s) {
        s->egRefs = 1;
        s->fill(0);
    }
    return s;
}

ExImage* ExglSurface::createForData(uint8* data, ExglFormat format, int w, int h, int stride)
{
    const int minimum = strideForWidth(format, w);
    if (!data || minimum < 0 || stride < minimum || h <= 0 || stride > INT32_MAX / h) return nullptr;
    auto* const s = new (std::nothrow) ExImage;
    if (!s || !s->init(w, h, Ex_IMAGE_DIRECT_8888, {data, size_t(stride) * h, stride})) {
        delete s;
        return nullptr;
    }
    s->egRefs = 1;
    return s;
}

void ExglSurface::markDirty(ExImage* surface) noexcept
{
    if (surface) exglBitmapInvalidate(*surface);
}

ExImage* ExglSurface::retain(ExImage* s) noexcept
{
    if (s && s->egRefs) ++s->egRefs;
    return s;
}

void ExglSurface::release(ExImage* s) noexcept
{
    if (s && s->egRefs && !--s->egRefs) delete s;
}
