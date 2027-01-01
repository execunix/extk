/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// Host-only pack writer. Use the normal ExImage decoders without a GUI loop.
#include "../../libex2/exgl/exglpack.h"
#include <cstdarg>

namespace {

int report(const char* fmt, va_list args)
{
    return vfprintf(stderr, fmt, args);
}

bool writeImages(FILE* file, uint32 count, char** inputs)
{
    if (fwrite("XGI1", 1, 4, file) != 4 || fwrite(&count, 4, 1, file) != 1)
        return false;
    uint32 left = ExglPackMaxBytes;
    for (uint32 i = 0; i < count; ++i) {
        ExImage image;
        if (!image.load(inputs[i]) || image.bpp != 32 || image.bpl != image.width * 4 ||
            image.getBitsSize() > left) {
            fprintf(stderr, "Cannot pack %s\n", inputs[i]);
            return false;
        }
        const auto size = static_cast<uint32>(image.getBitsSize());
        const uint32 header[] = { static_cast<uint32>(image.width), static_cast<uint32>(image.height),
                                  size, exglPackChecksum(image.bits, size) };
        if (fwrite(header, 4, 4, file) != 4 || fwrite(image.bits, 1, size, file) != size)
            return false;
        left -= size;
    }
    return true;
}

} // namespace

void debug_print(int32, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    report(fmt, args);
    va_end(args);
}

void debug_print(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    report(fmt, args);
    va_end(args);
}

int32 exerror(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    const int result = report(fmt, args);
    va_end(args);
    return result;
}

int exglBakeImages(int argc, char** argv)
{
    if (argc < 4 || !exglPackLittleEndian()) return 1;
    FILE* file = fopen(argv[2], "wb");
    if (!file) return 1;
    const bool ok = writeImages(file, static_cast<uint32>(argc - 3), argv + 3);
    if (fclose(file) || !ok) {
        remove(argv[2]);
        return 1;
    }
    return 0;
}
