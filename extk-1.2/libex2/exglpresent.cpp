/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifdef EX_RENDER_EXGL
#include "exglpresent.h"
#include "exglpixel.h"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {
bool validBuffer(const uint8* bits, int32 w, int32 h, int32 bpl) noexcept
{
    return bits && reinterpret_cast<std::uintptr_t>(bits) % alignof(uint32) == 0 &&
           w > 0 && h > 0 && bpl % 4 == 0 && w <= bpl / 4 &&
           static_cast<uint64>(bpl) * h <= PTRDIFF_MAX;
}

void overRow(uint32* dst, const uint32* src, std::ptrdiff_t step, int32 width) noexcept
{
    int32 x = 0;
    if (step == 1) {
        // Avoid framebuffer reads for opaque spans.
        for (; x <= width - 8; x += 8) {
            const uint32* p = src + x;
            if ((p[0] & p[1] & p[2] & p[3] & p[4] & p[5] & p[6] & p[7]) >= 0xff000000U) {
                std::memcpy(dst + x, p, 8 * sizeof(*p));
            } else {
                for (int i = 0; i < 8; ++i)
                    dst[x + i] = exglOver(p[i], dst[x + i]);
            }
        }
    }
    for (; x < width; ++x) {
        const uint32 pixel = src[x * step];
        if (pixel >= 0xff000000U)
            dst[x] = pixel;
        else if (pixel)
            dst[x] = exglOver(pixel, dst[x]);
    }
}
} // namespace

bool ExGlPresenter::bind(uint8* bits, int32 w, int32 h, int32 bpl, int32 degrees,
                         bool centered) noexcept
{
    target = nullptr;
    if (!validBuffer(bits, w, h, bpl) || !screen.setRotation(degrees))
        return false;
    screen.setPhysicalSize(w, h);
    const ExSize sz = screen.logicalSize();
    offset = centered ? ExPoint((sz.w - w) / 2, (sz.h - h) / 2) : ExPoint(0);
    target = reinterpret_cast<uint32*>(bits);
    pitch = bpl / 4;
    return true;
}

ExBox ExGlPresenter::present(const uint8* bits, int32 w, int32 h, int32 bpl,
                             ExBox damage) const noexcept
{
    if (!target || !validBuffer(bits, w, h, bpl) || !damage.intersect(0, 0, w, h))
        return ExBox(0);
    const ExSize sz = screen.logicalSize();
    if (!damage.intersect(-offset.x, -offset.y, sz.w - offset.x, sz.h - offset.y))
        return ExBox(0);
    damage.move(offset);
    const ExBox area = screen.toPhysical(damage);
    // Iterate in display order even for a rotated source, keeping stores contiguous.
    const std::ptrdiff_t stride = bpl / 4;
    const auto* src = reinterpret_cast<const uint32*>(bits);
    const ExPoint delta = screen.toLogical(ExPoint(1, 0)) - screen.toLogical(ExPoint(0, 0));
    const std::ptrdiff_t step = delta.y * stride + delta.x;
    for (int32 y = area.t; y < area.b; ++y) {
        const ExPoint start = screen.toLogical(ExPoint(area.l, y)) - offset;
        overRow(target + static_cast<std::ptrdiff_t>(y) * pitch + area.l,
                src + start.y * stride + start.x, step, area.width());
    }
    return area;
}
#endif
