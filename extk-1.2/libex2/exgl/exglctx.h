/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglctx_h__
#define __exglctx_h__

#include "exgltypes.h"
#include <optional>

// Draw context for an EXGL surface. The current path is independent of
// the drawing state pushed and popped by exgl_save() and exgl_restore().
struct ExglCtx : ExglState {
    ExglCtx() = default;
    ~ExglCtx();
    ExglCtx(const ExglCtx&) = delete;
    ExglCtx& operator=(const ExglCtx&) = delete;
    const ExImage* target = nullptr;
    const ExRegion* damage = nullptr;
    int ox = 0, oy = 0;
    const ExBox* clip = nullptr; // borrowed widget clip, independent of exgl_reset_clip
    struct Vertex { double x, y; bool start, close; };
    static constexpr int PathCapacity = 64;
    static constexpr int SaveCapacity = 8;
    Vertex path[PathCapacity];
    int count = 0;
    int first = 0;
    bool newSubpath = false;
    bool overflow = false;
    exgl_status_t error = EXGL_STATUS_SUCCESS;
    int depth = 0;
    std::optional<ExglState> saved[SaveCapacity];
    ExglGradient scratch{};

    // A trailing move changes the current point but encloses no area.
    bool isRectangle() const noexcept {
        if (overflow || !(count == 4 || (count == 5 && path[4].start)) ||
            path[1].start || path[2].start || path[3].start) return false;
        const auto* p = path;
        return (p[0].x == p[1].x && p[1].y == p[2].y && p[2].x == p[3].x && p[3].y == p[0].y) ||
               (p[0].y == p[1].y && p[1].x == p[2].x && p[2].y == p[3].y && p[3].x == p[0].x);
    }
};

#endif//__exglctx_h__
