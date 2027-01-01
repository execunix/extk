/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exim_lzw_h__
#define __exim_lzw_h__

#include "extypes.h"

// GIF and TIFF use the same prefix dictionary. Their bit order, code width
// transitions, clear codes and end-of-data checks belong to the readers.
class ExLzwDictionary {
    static constexpr int capacity = 4096;
    uint16 prefix[capacity];
    uint8 suffix[capacity];
    uint8 stack[capacity];
    int clear, next, previous, first, depth;

public:
    void reset(int clearCode) noexcept
    {
        clear = clearCode;
        next = clear + 2;
        previous = -1;
        depth = 0;
    }

    int nextCode() const noexcept { return next; }
    int pending() const noexcept { return depth; }
    uint8 pop() noexcept { return stack[--depth]; }

    // Expand one data code in reverse order. A full dictionary remains
    // readable until a clear code, with no need to zero it on reset.
    bool expand(int code) noexcept
    {
        if (code < 0 || code > next || code >= capacity || depth) return false;
        int index = code;
        if (index == next) {
            // The previous string followed by its own first symbol.
            if (previous < 0) return false;
            stack[depth++] = static_cast<uint8>(first);
            index = previous;
        }
        while (index >= clear) {
            if (index < clear + 2 || index >= next || depth >= capacity - 1) return false;
            stack[depth++] = suffix[index];
            index = prefix[index];
        }
        first = index;
        stack[depth++] = static_cast<uint8>(first);
        if (previous >= 0 && next < capacity) {
            prefix[next] = static_cast<uint16>(previous);
            suffix[next++] = static_cast<uint8>(first);
        }
        previous = code;
        return true;
    }
};

#endif//__exim_lzw_h__
