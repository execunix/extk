/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "eximage.h"
#ifndef EX_NO_GIF
#include "exim-io.h"
#include "exim-lzw.h"
#include <algorithm>
#include <cstring>
#include <memory>
#include <new>

namespace {

// Limit input through the first image and decoded canvas storage independently.
constexpr size_t maxBytes = 64U * 1024U * 1024U;

int little16(const uint8* p) noexcept
{
    return p[0] | (p[1] << 8);
}

// Buffer even short sub-blocks. The caller owns the handle and restores its
// original position after both metadata queries and full reads.
class GifInput {
    ExIoFd file;
    size_t remaining = maxBytes;
    uint8 buffer[4096];
    size_t pos = 0, end = 0;

    bool refill()
    {
        if (!remaining) return false;
        end = exImageReadSome(file, buffer, std::min(remaining, sizeof(buffer)));
        remaining -= end;
        pos = 0;
        return end != 0;
    }

public:
    explicit GifInput(ExIoFd file) noexcept : file(file) {}

    int byte()
    {
        if (pos == end && !refill()) return -1;
        return buffer[pos++];
    }

    bool read(uint8* dst, size_t count)
    {
        while (count) {
            if (pos == end && !refill()) return false;
            const size_t n = std::min(count, end - pos);
            if (dst) {
                std::memcpy(dst, buffer + pos, n);
                dst += n;
            }
            pos += n;
            count -= n;
        }
        return true;
    }

    bool skipBlocks()
    {
        for (;;) {
            const int length = byte();
            if (length == 0) return true;
            if (length < 0 || !read(nullptr, length)) return false;
        }
    }

    bool palette(uint32* colors, int count)
    {
        for (int i = 0; i < count; ++i) {
            uint8 rgb[3];
            if (!read(rgb, sizeof(rgb))) return false;
            colors[i] = ExARGB(255, rgb[0], rgb[1], rgb[2]);
        }
        return true;
    }
};

// A code may span two sub-blocks. End-of-information must precede the
// zero-length terminator, even when all requested pixels have been produced.
struct GifCodes {
    GifInput& input;
    int left = 0;
    uint32 value = 0;
    int bits = 0;

    int next(int width)
    {
        while (bits < width) {
            if (!left) {
                left = input.byte();
                if (left <= 0) return -1;
            }
            const int b = input.byte();
            if (b < 0) return -1;
            --left;
            value |= static_cast<uint32>(b) << bits;
            bits += 8;
        }
        const int code = value & ((1U << width) - 1);
        value >>= width;
        bits -= width;
        return code;
    }

    bool finish()
    {
        return input.read(nullptr, left) && input.skipBlocks();
    }
};

struct GifFrame {
    int left, top, width, height;
    bool interlaced;
    int count;
    uint32 colors[256];

    bool descriptor(GifInput& input, int w, int h)
    {
        uint8 desc[9];
        if (!input.read(desc, sizeof(desc))) return false;
        left = little16(desc);
        top = little16(desc + 2);
        width = little16(desc + 4);
        height = little16(desc + 6);
        if (!width || !height || left + width > w || top + height > h) return false;
        interlaced = (desc[8] & 0x40) != 0;
        if (desc[8] & 0x80) {
            count = 2 << (desc[8] & 7);
            return input.palette(colors, count);
        }
        return count != 0;
    }

    bool decode(GifInput& input, ExImage& image, int minimum) const;
};

bool findImage(GifInput& input, int& transparent)
{
    for (;;) {
        const int tag = input.byte();
        if (tag == 0x2c) return true;
        if (tag != 0x21) return false;
        const int label = input.byte();
        if (label < 0) return false;
        if (label == 0xf9) {
            uint8 control[4];
            if (input.byte() != 4 || !input.read(control, sizeof(control)) || input.byte() != 0)
                return false;
            transparent = (control[0] & 1) ? control[3] : -1;
        } else {
            // A plain text block consumes the preceding graphic control.
            // Comments and application extensions leave it in effect.
            if (label == 0x01) transparent = -1;
            if (!input.skipBlocks()) return false;
        }
    }
}

bool GifFrame::decode(GifInput& input, ExImage& image, int minimum) const
{
    std::unique_ptr<ExLzwDictionary> dict(new (std::nothrow) ExLzwDictionary);
    if (!dict) return false;
    GifCodes codes{input};
    const int clear = 1 << minimum;
    int bits = minimum + 1;
    dict->reset(clear);
    int pixels = width * height;
    int x = 0, y = 0, pass = interlaced ? 0 : 4;
    constexpr int starts[] = {0, 4, 2, 1};
    constexpr int steps[] = {8, 8, 4, 2, 1};
    auto* row = reinterpret_cast<uint32*>(image.bits + top * image.bpl) + left;

    for (;;) {
        const int code = codes.next(bits);
        if (code < 0) return false;
        if (code == clear) {
            dict->reset(clear);
            bits = minimum + 1;
            continue;
        }
        if (code == clear + 1) return !pixels && codes.finish();
        if (!pixels || !dict->expand(code) || dict->pending() > pixels) return false;
        if (bits < 12 && dict->nextCode() == (1 << bits)) ++bits;

        while (dict->pending()) {
            const int color = dict->pop();
            if (color >= count) return false;
            row[x++] = colors[color];
            if (--pixels && x == width) {
                x = 0;
                y += steps[pass];
                while (y >= height && pass < 3) y = starts[++pass];
                if (y >= height) return false;
                row = reinterpret_cast<uint32*>(image.bits + (top + y) * image.bpl) + left;
            }
        }
    }
}

} // namespace

bool ExImage::loadGif(ExIoFd file, bool query)
{
    GifInput input(file);
    uint8 header[13];
    if (!input.read(header, sizeof(header)) ||
        (std::memcmp(header, "GIF87a", 6) && std::memcmp(header, "GIF89a", 6)))
        return false;

    const int w = little16(header + 6), h = little16(header + 8);
    if (!w || !h || uint64(w) * h > maxBytes / sizeof(uint32)) return false;

    GifFrame frame;
    frame.count = (header[10] & 0x80) ? (2 << (header[10] & 7)) : 0;
    if (!input.palette(frame.colors, frame.count)) return false;
    // A local table replaces the global palette, but not its background.
    const uint32 background = header[11] < frame.count ? frame.colors[header[11]] : 0U;
    int transparent = -1;
    if (!findImage(input, transparent) || !frame.descriptor(input, w, h) || transparent >= frame.count)
        return false;
    const int minimum = input.byte();
    if (minimum < 2 || minimum > 8) return false;
    if (query) return setInfo(w, h, Ex_IMAGE_DIRECT_8888);

    if (!init(w, h, Ex_IMAGE_DIRECT_8888)) return false;
    // Preserve transparency for composition over the widget's own background.
    if (transparent >= 0) frame.colors[transparent] = 0;
    if ((frame.width != w || frame.height != h) && !fill(transparent >= 0 ? 0U : background))
        return false;
    return frame.decode(input, *this, minimum);
}
#else
bool ExImage::loadGif(ExIoFd, bool) { return false; }
#endif
