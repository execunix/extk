/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "osal/osal.h"
#include <exmodule.h>
#include <explat.h>
#include <extools.h>
#include <fstream>
#include <exiconv.h>
#include <cerrno>
#include <charconv>
#include <cwchar>
#include <stdio.h>
#include "env.h"

Env env;

static void set_env_locale(const char* const env_locale)
{
    if (setlocale(LC_ALL, env_locale) == nullptr) {
        dprint("setlocale(%s) failed.\n", env_locale);
    }
}

bool initEnv()
{
    #ifdef __linux__
    if (!ExPath::currentDirectory(env.cwd))
        return false;
    #else
    env.cwd = ExModule::getPath();
    if (env.cwd.empty())
        return false;
    #endif // __linux__
    #ifdef WIN32
    env.sm_w = GetSystemMetrics(SM_CXSCREEN);
    env.sm_h = GetSystemMetrics(SM_CYSCREEN);
    env.wnd.show = SW_SHOWNORMAL;
    env.wnd.x = CW_USEDEFAULT;
    env.wnd.y = CW_USEDEFAULT;
    #else // !WIN32
    env.sm_w = 1280;
    env.sm_h = 720;
    #endif // WIN32

    env.fb0_w = 0;
    env.fb0_h = 0;
    env.fb0_bpp = 0;
    env.fb0_bpl = 0;
    env.fb0_bits = nullptr;
    env.fb0_rotate = 0;

    env.fb1_w = 0;
    env.fb1_h = 0;
    env.fb1_bpp = 0;
    env.fb1_bpl = 0;
    env.fb1_bits = nullptr;

    env.abs_x_min = 0;
    env.abs_x_max = 799;
    env.abs_y_min = 0;
    env.abs_y_max = 479;

    env.rel_x_min = 0;
    env.rel_x_max = 0;
    env.rel_y_min = 0;
    env.rel_y_max = 0;

    env.tch_flip_h = 0;
    env.tch_flip_v = 0;
    env.tch_rotate = 0;
    env.is_run_tchcal = 0;
    env.is_set_tchcal_dat = 0;

    env.board_type = 1;
    (void)snprintf(&env.locale[0], 32U, "%s", "en_US.UTF-8"); // tbd - install "ko_KR.UTF-8"
    /* # localectl set-locale LANG=en_US.UTF-8
       # localectl set-keymap en
       # localectl status
    */

    env.gui_tick = 0UL;
    env.key_flags = 0UL;

    env.wnd.show = 1;
    env.wnd.x = 5;
    env.wnd.y = 5;
    env.wnd.w = 800;
    env.wnd.h = 480;

    env.dp_bit = 9;
    env.dp_gps = 5;
    env.dp_isr = 999;
    env.dp_pkt = 3;

    if (!loadEnv()) {
        dprint("Cannot read %s.\n", def_envfile);
        return false;
    }

    set_env_locale(&env.locale[0]);

    return true;
}

bool loadEnv(const char* const envfile)
{
    if (!envfile)
        return false;
    #ifdef WIN32
    std::wstring path;
    if (!ExPath::toWin32(envfile, path))
        return false;
    env.wnd.show = GetPrivateProfileIntW(L"wnd", L"show", env.wnd.show, path.c_str());
    env.wnd.x = GetPrivateProfileIntW(L"wnd", L"x", env.wnd.x, path.c_str());
    env.wnd.y = GetPrivateProfileIntW(L"wnd", L"y", env.wnd.y, path.c_str());
    env.wnd.w = GetPrivateProfileIntW(L"wnd", L"w", env.wnd.w, path.c_str());
    env.wnd.h = GetPrivateProfileIntW(L"wnd", L"h", env.wnd.h, path.c_str());

    if (env.wnd.show != SW_SHOWMAXIMIZED &&
        env.wnd.show != SW_SHOWNORMAL)
        env.wnd.show = SW_SHOWNORMAL;
    if (env.wnd.w > env.sm_w)
        env.wnd.w = env.sm_w;
    if (env.wnd.h > env.sm_h)
        env.wnd.h = env.sm_h;
    if (env.wnd.x < 0)
        env.wnd.x = 0;
    if (env.wnd.y < 0)
        env.wnd.y = 0;
    #else // !WIN32
    errno = 0;
    std::ifstream fp(envfile);
    if (!fp)
        return errno == ENOENT; // The first run uses defaults.
    std::string line;
    while (std::getline(fp, line)) {
        char* const str = strtrim(line.data(), " \t\r\n");
        if (!str || !*str)
            continue;
        char* token[3];
        if (strsplit(token, 3, str, '=') == 2) {
            const char* const key = strtrim(token[0], " ='\"\t\r\n");
            const char* const val = strtrim(token[1], " ='\"\t\r\n");
            if (!key || !val || !*val)
                continue;
            if (exstrcmp(key, "locale") == 0) {
                if (strlen(val) < sizeof(env.locale) && exValidUtf8(val))
                    strcpy(env.locale, val);
                continue;
            }
            int32 value = 0;
            const char* const end = val + strlen(val);
            const auto result = std::from_chars(val, end, value);
            if (result.ec != std::errc() || result.ptr != end)
                continue;
            if (0 == exstrcmp(key, "wnd.show")) {
                env.wnd.show = value;
            }
            else if (0 == exstrcmp(key, "wnd.x")) {
                env.wnd.x = value;
            }
            else if (0 == exstrcmp(key, "wnd.y")) {
                env.wnd.y = value;
            }
            else if (0 == exstrcmp(key, "wnd.w")) {
                if (value > 0) env.wnd.w = value;
            }
            else if (0 == exstrcmp(key, "wnd.h")) {
                if (value > 0) env.wnd.h = value;
            }
            else if (0 == exstrcmp(key, "dp_bit")) {
                env.dp_bit = value;
            }
            else if (0 == exstrcmp(key, "dp_gps")) {
                env.dp_gps = value;
            }
            else if (0 == exstrcmp(key, "dp_isr")) {
                env.dp_isr = value;
            }
            else if (0 == exstrcmp(key, "dp_pkt")) {
                env.dp_pkt = value;
            }
            else if (0 == exstrcmp(key, "fb0_rotate")) {
                env.fb0_rotate = value;
            }
            else if (0 == exstrcmp(key, "tch_rotate")) {
                env.tch_rotate = value;
            }
            else if (0 == exstrcmp(key, "tch_flip_h")) {
                env.tch_flip_h = value;
            }
            else if (0 == exstrcmp(key, "tch_flip_v")) {
                env.tch_flip_v = value;
            }
        }
    }
    if (!fp.eof() || fp.bad())
        return false;
    #endif
    return true;
}

bool saveEnv(const char* const envfile)
{
    if (!envfile)
        return false;
    #ifdef WIN32
    std::wstring path;
    if (!ExPath::toWin32(envfile, path))
        return false;
    auto save = [&path](const wchar_t* key, int value) {
        wchar_t text[32];
        return std::swprintf(text, 32, L"%d", value) > 0 &&
               WritePrivateProfileStringW(L"wnd", key, text, path.c_str()) != FALSE;
    };
    return save(L"show", env.wnd.show) && save(L"x", env.wnd.x) &&
           save(L"y", env.wnd.y) && save(L"w", env.wnd.w) && save(L"h", env.wnd.h);
    #else // !WIN32
    int32 n;
    char line[256];
    std::ofstream fp;

    fp.open(envfile);
    if (fp.fail()) {
        dprint("ofstream(%s) fail. %s\n", envfile, exstrerr());
        return false;
    }
    n = snprintf(&line[0], 256UL, "%s=%d\n", "dp_bit", env.dp_bit);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "dp_gps", env.dp_gps);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "dp_isr", env.dp_isr);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "dp_pkt", env.dp_pkt);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "fb0_rotate", env.fb0_rotate);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "tch_rotate", env.tch_rotate);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "tch_flip_h", env.tch_flip_h);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "tch_flip_v", env.tch_flip_v);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%s\n", "locale", &env.locale[0]);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "wnd.show", env.wnd.show);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "wnd.x", env.wnd.x);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "wnd.y", env.wnd.y);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "wnd.w", env.wnd.w);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));
    n = snprintf(&line[0], 256UL, "%s=%d\n", "wnd.h", env.wnd.h);
    (void)fp.write(&line[0], static_cast<std::streamsize>(n));

    (void)fp.flush();
    fp.close();
    return !fp.fail();
    #endif // WIN32
}

