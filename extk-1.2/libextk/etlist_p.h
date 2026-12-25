/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etlist_p_h__
#define __etlist_p_h__

#include <exmessage.h>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

// Item lists preserve empty fields on either side of a separator.
inline void etListSplit(const std::string& s, std::vector<std::string>& out)
{
    out.clear();
    if (s.empty()) {
        return;
    }
    size_t b = 0;
    for (;;) {
        const size_t e = s.find('|', b);
        out.push_back(s.substr(b, (e == std::string::npos) ? std::string::npos : e - b));
        if (e == std::string::npos) {
            break;
        }
        b = e + 1;
    }
}

// Preserve the no-selection sentinel when a model shrinks.
inline int32 etListSelection(int32 index, int32 count) noexcept
{
    return std::clamp(index, -1, count - 1);
}

inline int32 etListStep(int32 selected, int32 first, int32 count, int32 delta) noexcept
{
    if (count == 0) {
        return -1;
    }
    const int64 next = selected < 0 ? first : static_cast<int64>(selected) + delta;
    return static_cast<int32>(std::clamp<int64>(next, 0, count - 1));
}

// An empty result lets the enclosing control handle a non-navigation key.
inline std::optional<int32> etListNavigate(uint32 key, int32 selected, int32 first,
                                          int32 count, int32 page) noexcept
{
    switch (key) {
        case VK_UP:    return etListStep(selected, first, count, -1);
        case VK_DOWN:  return etListStep(selected, first, count, 1);
        case VK_PRIOR: return etListStep(selected, first, count, -page);
        case VK_NEXT:  return etListStep(selected, first, count, page);
        case VK_HOME:  return count > 0 ? 0 : -1;
        case VK_END:   return count - 1;
        default:       return std::nullopt;
    }
}

// Offset and extent use rows in EtListView and pixels in EtListBox.
inline int64 etListVisibleOffset(int32 offset, int32 index, int32 extent, int32 rowHeight = 1) noexcept
{
    const int64 top = static_cast<int64>(index) * rowHeight;
    return std::clamp<int64>(offset, top - std::max(0, extent - rowHeight), top);
}

#endif//__etlist_p_h__
