/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifdef EX_RENDER_EXGL
#include "exglpack.h"
#include "exiconv.h"
#include <cstring>

namespace ExGlPack {
FILE* openRead(const char* path)
{
    if (!path || !*path) return nullptr;
#ifdef WIN32
    std::wstring wide;
    return exWin32Path(path, wide) ? _wfopen(wide.c_str(), L"rb") : nullptr;
#else
    return std::fopen(path, "rb");
#endif
}

static bool readPack(FILE* input, ExImage* const* images, size_t count)
{
    char magic[4];
    uint32 entries;
    if (fread(magic, 1, 4, input) != 4 || memcmp(magic, "XGI1", 4) ||
        fread(&entries, 4, 1, input) != 1 || entries != count)
        return false;

    uint32 left = maxBytes;
    for (size_t i = 0; i < count; ++i) {
        uint32 header[4];
        if (fread(header, 4, 4, input) != 4) return false;
        const uint32 width = header[0], height = header[1], size = header[2];
        if (!width || !height || size > left || width > left / 4 / height ||
            width * height * 4 != size)
            return false;
        ExImage& image = *images[i];
        if (!image.init(static_cast<int32>(width), static_cast<int32>(height), Ex_IMAGE_DIRECT_8888) ||
            image.getBitsSize() != size || fread(image.bits, 1, size, input) != size ||
            checksum(image.bits, size) != header[3])
            return false;
        image.crs = &image;
        left -= size;
    }
    return fgetc(input) == EOF && !ferror(input);
}

bool load(const char* path, ExImage* const* images, size_t count)
{
    if (!littleEndian() || !images || !count || count > maxBytes / 4) return false;
    for (size_t i = 0; i < count; ++i)
        if (!images[i] || images[i]->bits || images[i]->crs || images[i]->width) return false;
    FILE* input = openRead(path);
    if (!input) return false;
    const bool ok = readPack(input, images, count);
    if (fclose(input) || !ok) {
        for (size_t i = 0; i < count; ++i)
            images[i]->clear();
        return false;
    }
    return true;
}
}
#endif
