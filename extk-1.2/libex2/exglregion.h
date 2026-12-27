/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exglregion_h__
#define __exglregion_h__

#ifdef EX_RENDER_EXGL
#include "exgeomet.h"

// Process-wide, sticky fault. An operation that runs out of storage discards
// its partial result. Stop presenting frames until the application restarts.
// Single rectangles are inline. Larger regions, including intermediate bands,
// share 64 x 12, 16 x 64 and 8 x 256 boxes (60 KiB plus occupancy masks).
// The pool is thread-safe. A particular ExRegion still needs one owner.
bool exglRegionFailed() noexcept;

struct ExRegion;
namespace ExGlRegionStorage {
ExBox* acquire(int32 minimum, int32& capacity) noexcept;
void release(ExBox* boxes) noexcept;
bool grow(ExRegion& region) noexcept;
}
#endif

#endif//__exglregion_h__
