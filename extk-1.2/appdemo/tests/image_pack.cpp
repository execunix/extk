/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exglpack.h"
#include <cassert>
#include <cstring>

int main(int argc, char** argv)
{
    assert(argc == 4);
    ExImage bmp, png;
    ExImage* const pair[] = { &bmp, &png };
    if (!strcmp(argv[3], "reject")) {
        assert(!ExGlPack::load(argv[1], pair, 2));
        assert(!bmp.bits && !bmp.crs && !png.bits && !png.crs);
    }
    assert(!ExGlPack::load(argv[2], pair, 1));
    assert(ExGlPack::load(argv[2], pair, 2));
    assert(bmp.width == 1024 && bmp.height == 640 && bmp.crs == &bmp);
    assert(png.width == 1024 && png.height == 640 && png.crs == &png);
    uint32 pixel = 0;
    assert(bmp.getPixel(0, 0, pixel) && pixel == 0xffd4f3f2U);
    assert(png.getPixel(0, 0, pixel) && pixel == 0xff9f6b7eU);
    assert(!ExGlPack::load(argv[2], pair, 2));
    assert(png.getPixel(0, 0, pixel) && pixel == 0xff9f6b7eU);
    if (!strcmp(argv[3], "compare")) {
        const auto compare = [](const ExImage& image, const char* path) {
            ExImage original;
            assert(original.load(path));
            assert(original.getBitsSize() == image.getBitsSize());
            assert(!memcmp(original.bits, image.bits, image.getBitsSize()));
        };
        compare(bmp, "appdemo/res/img/S01090.bmp");
        compare(png, "appdemo/res/img/S01051.PNG");
    }
#ifdef EX_NO_PNG
    ExImage disabled;
    assert(!disabled.load("appdemo/res/img/S01051.PNG"));
    assert(!png.savePng(argv[1]));
#endif
    return 0;
}
