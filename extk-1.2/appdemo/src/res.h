/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __res_h__
#define __res_h__

#include "../../appcommon/appgl.h"
#include <string>
#include <extk2.h>

struct Res {
    std::string path;
    static double backgroundAlpha;

    struct Fonts {
        AppGl::Face gothic;        // NanumGothic.ttf
        AppGl::Face gothic_B;      // NanumGothicBold.ttf
        AppGl::Face square;        // NanumSquareB.ttf
        AppGl::Face square_B;      // NanumSquareEB.ttf
    } f;

    struct Colors {
        uint32 bg;
        uint32 fg;

        // common button pattern color
        // [0] pattern color offset 0.f
        // [1] pattern color offset 1.f
        AppGl::Color cbtn_pc_N[2]; // normal
        AppGl::Color cbtn_pc_H[2]; // highlight

        AppGl::Color cam_info_pc[2];

        // common button line color
        AppGl::Color cbtn_lc_N; // normal
        AppGl::Color cbtn_lc_P; // pressed
        AppGl::Color cbtn_lc_F; // focused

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
