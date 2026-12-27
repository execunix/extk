/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "eximage.h"
#ifndef EX_NO_BMP
#include "exim-io.h"

bool ExImage::loadBmp(ExIoFd file, bool query)
{
    BITMAPFILEHEADER bf;
    BITMAPINFOHEADER bi;
    if (!exImageRead(file, &bf, sizeof(bf)) || bf.bfType != 0x4d42 ||
        !exImageRead(file, &bi, sizeof(bi)) || bi.biSize < sizeof(bi) ||
        bi.biPlanes != 1 || bi.biCompression != BI_RGB ||
        bi.biHeight == INT32_MIN)
        return false;

    const int32 depth = bi.biBitCount;
    if (depth != 8 && depth != 16 && depth != 24 && depth != 32)
        return false;

    const bool topDown = bi.biHeight < 0;
    const int32 rows = topDown ? -bi.biHeight : bi.biHeight;
    const int32 stride = getBytesPerLine(bi.biWidth, depth);
    const uint64 table = sizeof(bf) + static_cast<uint64>(bi.biSize);
    const uint32 count = depth == 8 ? (bi.biClrUsed ? bi.biClrUsed : 256U) : 0U;
    if (!stride || rows <= 0 || count > 256 ||
        table + count * sizeof(uint32) > bf.bfOffBits)
        return false;

    uint32 palette[256];
    if (count) {
        if (!exImageSeek(file, static_cast<uint32>(table)) ||
            !exImageRead(file, palette, count * sizeof(uint32)))
            return false;
        const uint32 key = chroma & 0xfefefeU;
        for (uint32 i = 0; i < count; ++i) {
            const uint32 color = palette[i];
            const bool transparent = (key && (color & 0xfefefeU) == key) ||
                                     (color & 0xfc000000U) == 0xfc000000U;
            palette[i] = transparent ? 0U : color | 0xff000000U;
        }
    }
    if (query)
        return setInfo(bi.biWidth, rows, Ex_IMAGE_DIRECT_8888);
    if (!exImageSeek(file, bf.bfOffBits) || !init(bi.biWidth, rows, Ex_IMAGE_DIRECT_8888))
        return false;

    // The padded source row always fits in a 32-bit destination row.
    // Expand backwards so each pixel is read before its bytes are replaced.
    for (int32 i = 0; i < rows; ++i) {
        const int32 y = topDown ? i : rows - 1 - i;
        uint8* row = bits + y * bpl;
        if (!exImageRead(file, row, stride))
            return false;
        auto* dst = reinterpret_cast<uint32*>(row);
        for (int32 x = width - 1; x >= 0; --x) {
            if (depth == 8) {
                const uint32 index = row[x];
                if (index >= count)
                    return false;
                dst[x] = palette[index];
            } else if (depth == 16) {
                const uint32 c = row[x * 2] | (row[x * 2 + 1] << 8);
                dst[x] = 0xff000000U | Ex555to8888(c);
            } else if (depth == 24) {
                const uint8* p = row + x * 3;
                const uint32 rgb = ExRGB(p[2], p[1], p[0]);
                dst[x] = chroma && chroma == rgb ? 0U : 0xff000000U | rgb;
            } else {
                dst[x] |= 0xff000000U;
            }
        }
    }
    return true;
}
#else
bool ExImage::loadBmp(ExIoFd, bool) { return false; }
#endif
