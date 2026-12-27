/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __res_h__
#define __res_h__

#include <string>
#include <ex2.h>

struct Res {
    std::string path;
    static double backgroundAlpha;

    struct Fonts {
        ExCairo::Face gothic;        // NanumGothic.ttf
        ExCairo::Face gothic_B;      // NanumGothicBold.ttf
        ExCairo::Face square;        // NanumSquareB.ttf
        ExCairo::Face square_B;      // NanumSquareEB.ttf
    } f;

    struct Colors {
        uint32 bg;
        uint32 fg;

        // common button pattern color
        // [0] pattern color offset 0.f
        // [1] pattern color offset 1.f
        ExCairo::Color cbtn_pc_N[2]; // normal
        ExCairo::Color cbtn_pc_H[2]; // highlight

        ExCairo::Color cam_info_pc[2];

        // common button line color
        ExCairo::Color cbtn_lc_N; // normal
        ExCairo::Color cbtn_lc_P; // pressed
        ExCairo::Color cbtn_lc_F; // focused

    } c;

    struct Images {
        ExImage bg0;
        ExImage bg1;
    } i;

    struct Strings {
        const char* title;
    } s;

};

bool initRes();
//bool loadRes() noexcept;
//bool saveRes() noexcept;
bool finiRes() noexcept;

extern Res res;

#endif//__res_h__
