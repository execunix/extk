/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../../appcommon/appgl.h"
#include "res.h"
#include "env.h"
#include <exiconv.h>
#include <exmodule.h>
#include <explat.h>
#include <cstdio>
#include <cstdlib>
#if !CONF_CAIRO
#include <exglfont.h>
#include <exglpack.h>

// The generated pack lives beside the executable. A deployment can supply
// a different location without relying on the process working directory.
static std::string packPath(const char* variable, const char* suffix)
{
    std::string path;
#ifdef WIN32
    std::wstring key;
    if (!exUtf8ToWide(variable, key)) return {};
    const DWORD size = GetEnvironmentVariableW(key.c_str(), nullptr, 0);
    if (size) {
        std::wstring value(size, L'\0');
        const DWORD length = GetEnvironmentVariableW(key.c_str(), value.data(), size);
        if (!length || length >= size || !exWideToUtf8({ value.data(), length }, path))
            return {};
        return path;
    }
#else
    const char* file = std::getenv(variable);
    if (file && *file) return file;
#endif
    const auto full = ExModule::getFullPath();
    const auto ext = ExPath::extension(full);
    if (ext != "bin" && ext != "exe") return {};
    const auto stem = ExPath::fileStem(full);
    const bool archive = ext == "bin" && stem.size() >= 2 && stem.substr(stem.size() - 2) == "_a";
    path.assign(full.substr(0, full.size() - (archive ? 6 : 4)));
    path += suffix;
    return path;
}
#endif

Res res;
double Res::backgroundAlpha = .75;

// Read once before the watches start. Leave the demo's original default
// intact when the option is absent or invalid.
static double backgroundOpacity() noexcept
{
#ifdef __linux__
    const char* p = std::getenv("APPDEMO_BG_ALPHA");
    if (p && *p) {
        unsigned value = 0;
        while (*p >= '0' && *p <= '9' && value <= 255) {
            value = value * 10 + unsigned(*p++ - '0');
        }
        if (!*p && value <= 255) return value / 255.;
        std::fprintf(stderr, "APPDEMO_BG_ALPHA must be 0..255. Using 75%%.\n");
    }
#endif
    return .75;
}

#ifndef EX_IMAGE_PACK
static bool img_init(ExImage* const img, const char* const name)
{
    const std::string pathname = ExPath::join(res.path, name);
    const bool result = img->load(pathname.c_str());
    if (!result)
        dprint("%s: %s fail.\n", _func_, pathname.c_str());
    return result;
}
#endif

bool initRes()
{
    Res::backgroundAlpha = backgroundOpacity();
#ifndef EX_IMAGE_PACK
    bool hasResPath = false;
    static constexpr const char* const res_tbl[] = {
        #ifdef WIN32
        "../../../../appdemo/res",
        "../../../appdemo/res",
        #endif // WIN32
        "../../res",
        "../res",
        "res",
        nullptr
    };
    for (int32 i = 0; res_tbl[i] != nullptr; ++i) {
        res.path = ExPath::join(env.cwd, res_tbl[i]);
#ifdef WIN32
        std::wstring path;
        if (!ExPath::toWin32(res.path, path))
            continue;
        const DWORD attr = GetFileAttributesW(path.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
#else
        struct stat statbuf;
        if (stat(res.path.c_str(), &statbuf) == 0 && S_ISDIR(statbuf.st_mode)) {
#endif
            hasResPath = true;
            break;
        }
    }
    dprint("%s: res.path = %s\n", _func_, res.path.c_str());
    if (!hasResPath) return false;
#endif

#if !CONF_CAIRO
    if (!exglLoadFonts(packPath("EXGL_FONTS", ".fonts").c_str())) {
        fprintf(stderr, "EXGL needs a valid .fonts pack (EXGL_FONTS).\n");
        return false;
    }
#else
    AppGl::Face::initFtLib();
#endif

    // Balance the acquired font library or pack even if a later load throws.
    struct Rollback {
        bool committed = false;
        ~Rollback() {
            if (!committed) (void)finiRes();
        }
    } rollback;
    if (!res.f.gothic.load(res.path.c_str(), "font/NanumGothic.ttf") ||
        !res.f.gothic_B.load(res.path.c_str(), "font/NanumGothicBold.ttf"))
        return false;
#if CONF_CAIRO
    if (!res.f.square.load(res.path.c_str(), "font/NanumSquareB.ttf") ||
        !res.f.square_B.load(res.path.c_str(), "font/NanumSquareEB.ttf"))
        return false;
#endif

    // color
    //
    res.c.bg = 0x202020U;
    res.c.fg = 0xc0c0c0U;

    // common button pattern color
    res.c.cbtn_pc_N[0].setv(88, 88, 88, 255); // normal 0
    res.c.cbtn_pc_N[1].setv(22, 22, 22, 33); // normal 1
    res.c.cbtn_pc_H[0].setv(199, 199, 199, 255); // highlight 0
    res.c.cbtn_pc_H[1].setv(66, 66, 66, 88); // highlight 1

    res.c.cam_info_pc[0].setv(199, 199, 0, 99);
    res.c.cam_info_pc[1].setv(0, 0, 0, 33);

    // common button line color
    res.c.cbtn_lc_N.setv(33, 33, 33, 255); // normal
    res.c.cbtn_lc_P.setv(255, 255, 255, 255); // pressed
    res.c.cbtn_lc_F.setv(64, 255, 64, 255); // focused

    // image
    //
#ifdef EX_IMAGE_PACK
    ExImage* const images[] = { &res.i.bg0, &res.i.bg1 };
    if (!exglPackLoad(packPath("EXGL_IMAGES", ".images").c_str(), images, 2)) {
        fprintf(stderr, "EXGL needs a valid .images pack (EXGL_IMAGES).\n");
#else
    if (!img_init(&res.i.bg0, "img/S01090.bmp") ||
        !img_init(&res.i.bg1, "img/S01051.PNG")) {
#endif
        return false;
    }
#if !CONF_CAIRO
    res.i.bg1.markReadOnly();
#endif

    // string
    //
    res.s.title = "AppDemo-extk-1.1";

    rollback.committed = true;
    return true;
}

bool finiRes() noexcept
{
    if (res.f.gothic.crf) res.f.gothic.destroy();
    if (res.f.gothic_B.crf) res.f.gothic_B.destroy();
    res.i.bg0.clear();
    res.i.bg1.clear();
#if !CONF_CAIRO
    exglFreeFonts();
#else
    if (res.f.square.crf) res.f.square.destroy();
    if (res.f.square_B.crf) res.f.square_B.destroy();

    AppGl::Face::finiFtLib();
#endif

    return true;
}

