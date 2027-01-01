/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exglpattern.h"
#include <algorithm>
#include <cmath>

void ExglPattern::addColorStop(double offset, double r, double g, double b, double a) noexcept
{
    if (used == StopCapacity || !std::isfinite(offset)) return;
    offset = std::clamp(offset, 0., 1.);
    int i = used++;
    while (i && stops[i - 1].offset > offset) {
        stops[i] = stops[i - 1];
        --i;
    }
    stops[i] = {r, g, b, a, offset};
}
