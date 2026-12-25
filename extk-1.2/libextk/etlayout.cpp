/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etlayout.h"

namespace {
int32 etGap(int32 available, int32 count, int32 requested) noexcept
{
    return count > 1 ? std::min(requested, available / (count - 1)) : 0;
}
}

void EtLayout::addWidget(ExWidget* widget, int32 stretch, int32 minimum)
{
    if (widget) {
        items.push_back({widget, std::max(0, stretch), std::max(0, minimum)});
    }
}

ExRect EtLayout::inner(ExRect bounds) const noexcept
{
    bounds.w = std::max(0, bounds.w);
    bounds.h = std::max(0, bounds.h);
    bounds.inset(std::min(margin, bounds.w / 2), std::min(margin, bounds.h / 2));
    return bounds;
}

void EtLayout::distribute(ExRect bounds, bool vertical) const
{
    if (items.empty()) {
        return;
    }
    const ExRect box = inner(bounds);
    const int32 count = static_cast<int32>(items.size());
    const int32 length = vertical ? box.h : box.w;
    const int32 space = etGap(length, count, spacing);
    int32 available = length - space * (count - 1);
    int64 minimum = 0, weight = 0;
    for (const auto& item : items) {
        minimum += item.minimum;
        weight += item.stretch;
    }
    const bool shrink = minimum > available;
    if (shrink) {
        weight = minimum;
    } else {
        available -= static_cast<int32>(minimum);
    }
    int32 position = 0;
    for (const auto& item : items) {
        const int32 factor = shrink ? item.minimum : item.stretch;
        const int32 share = weight ? static_cast<int32>(static_cast<int64>(available) * factor / weight) : 0;
        const int32 size = (shrink ? 0 : item.minimum) + share;
        ExRect rect = vertical ? ExRect(box.x, box.y + position, box.w, size)
                               : ExRect(box.x + position, box.y, size, box.h);
        item.widget->layout(rect);
        available -= share;
        weight -= factor;
        position += size + space;
    }
}

void EtGridLayout::apply(ExRect bounds) const
{
    if (items.empty()) {
        return;
    }
    const ExRect box = inner(bounds);
    const int32 rows = 1 + static_cast<int32>(items.size() - 1) / columns;
    const int32 dx = etGap(box.w, columns, spacing);
    const int32 dy = etGap(box.h, rows, rowGap < 0 ? spacing : rowGap);
    const int64 w = box.w - dx * (columns - 1);
    const int64 h = box.h - dy * (rows - 1);
    int32 index = 0;
    for (const auto& item : items) {
        const int32 col = index % columns, row = index / columns;
        const int32 x = static_cast<int32>(w * col / columns);
        const int32 y = static_cast<int32>(h * row / rows);
        ExRect rect(box.x + x + dx * col, box.y + y + dy * row,
                    static_cast<int32>(w * (col + 1) / columns) - x,
                    static_cast<int32>(h * (row + 1) / rows) - y);
        item.widget->layout(rect);
        ++index;
    }
}

void EtStackLayout::apply(ExRect bounds) const
{
    for (const auto& item : items) {
        ExRect rect = inner(bounds);
        item.widget->layout(rect);
    }
}

bool EtStackLayout::setCurrentIndex(int32 index) const
{
    if (index < 0 || static_cast<size_t>(index) >= items.size()) {
        return false;
    }
    for (const auto& item : items) {
        item.widget->setVisible(item.widget == items[index].widget);
    }
    return true;
}
