/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __res_h__
#define __res_h__

#if CONF_CAIRO
#include "../../appcommon/appgl.h"
#endif
#include <string>
#include <extk2.h>

#if CONF_CAIRO
using DemoGl = AppGl;
#else
using DemoGl = ExglCtx;
#endif

struct Res {
    std::string path;
    static double backgroundAlpha;

    struct Fonts {
        DemoGl::Face gothic;        // NanumGothic.ttf
        DemoGl::Face gothic_B;      // NanumGothicBold.ttf
        DemoGl::Face square;        // NanumSquareB.ttf
        DemoGl::Face square_B;      // NanumSquareEB.ttf
    } f;

    struct Colors {
        uint32 bg;
        uint32 fg;

        // common button pattern color
        // [0] pattern color offset 0.f
        // [1] pattern color offset 1.f
        ExglColor cbtn_pc_N[2]; // normal
        ExglColor cbtn_pc_H[2]; // highlight

        ExglColor cam_info_pc[2];

        // common button line color
        ExglColor cbtn_lc_N; // normal
        ExglColor cbtn_lc_P; // pressed
        ExglColor cbtn_lc_F; // focused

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
