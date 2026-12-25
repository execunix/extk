/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __env_h__
#define __env_h__

#include <string>
#include <string_view>
#include <vector>
#include <extypes.h>
#include <exscreen.h>
#include "appdemo2.h"

namespace demo2 {

enum class UiTheme { Day, Night };
enum class UiLanguage { English, Korean };
enum class EnvSaveResult { Saved, UserConflict, Error };
enum class EnvSaveMode { ChangesOnly, ConfirmUserList };

/** @brief 저장하고 다시 불러올 수 있는 화면 스킨과 표시 언어 설정. */
struct UiSettings {
    UiTheme theme = UiTheme::Night;
    UiLanguage language = UiLanguage::English;
};

/** @brief UTF-8 표시 이름과 역할을 보관하는 사용자 프로필. */
struct UserProfile {
    enum class Role { Operator, Observer };
    static constexpr size_t name_length = 32;
    static constexpr size_t name_capacity = (3 * name_length) + 1;

    char name[name_capacity] = "Demo User";
    Role role = Role::Operator;
};

using UserProfiles = std::vector<UserProfile>;
inline constexpr size_t max_user_profiles = 100;

bool isUserNameCharacter(char32_t ch) noexcept;
std::u32string userNameFromUtf8(std::string_view text);
std::string userNameToUtf8(std::u32string_view text);

// Env - the whole runtime environment of the application.
//
// It is filled in three steps and every step may override the former one:
//   1. initEnv()           - the build time defaults.
//   2. loadEnv()           - the values stored in the ini file.
//   3. WatchApp::startup() - the values probed from the display and the
//                            touch device (fb0_*, abs_*, sm_*).
// The application updates these values on the GUI thread.
/** @brief 저장된 설정과 실행 중에 읽은 장치 정보, 화면 통계를 보관한다. */
struct Env {
    char    cwd[256];       // current working directory, used to find res/
    char    locale[32];     // setlocale(LC_ALL) value

    int32   sm_w;           // screen metrics, also the canvas size
    int32   sm_h;

    int32   fb0_w;          // frame buffer (or the X11 image) geometry
    int32   fb0_h;
    int32   fb0_bpp;        // bits per pixel, 32 is expected
    int32   fb0_bpl;        // bytes per line (stride)
    int32   fb0_rotate;     // 0, 90, 180 or 270 (degree)
    uint8*  fb0_bits;       // mmaped fb0, or the allocated XImage data

    int32   abs_x_min;      // touch panel raw value range
    int32   abs_x_max;
    int32   abs_y_min;
    int32   abs_y_max;
    int32   tch_flip_h;     // 0: as is, 1: flip horizontal
    int32   tch_flip_v;     // 0: as is, 1: flip vertical
    int32   tch_rotate;     // swap raw axes before mapping touch to physical pixels

    ExScreenTransform screen() const noexcept {
#if defined(CONF_X11) || defined(WIN32)
        return ExScreenTransform(fb0_w, fb0_h);
#else
        return ExScreenTransform(fb0_w, fb0_h, fb0_rotate);
#endif
    }

    uint64  gui_tick;       // usec from the app launch to the last flush
                            //   written by the gui thread in LcdOut::onFlush
    uint64  flush_count;    // number of the done flushes, shown on the status bar
                            //   written by the gui thread in LcdOut::onFlush

    struct {
        int32 show;         // 0: hidden, 1: normal
        int32 x;
        int32 y;
        int32 w;
        int32 h;
    } wnd;

    // Trace levels. A dprint line is printed when its level is not above
    // dprint_verbose (3 by default), so 9 keeps a trace quiet and 0 makes it
    // always printed. Switch one at runtime:
    //   # echo "dp fps" > /tmp/appdemo2.fifo      turn it on  (level 0)
    //   # echo "dp fps 9" > /tmp/appdemo2.fifo    turn it off (level 9)
    int32   dp_evt;         // input event trace
    int32   dp_fps;         // flush and render trace
    int32   dp_msg;         // app-defined message trace
    int32   dp_cbtrk;       // callback invocation trace
    UiSettings ui;
    UserProfiles users;
};

static constexpr const char* const def_envfile = APP_INIFILE;

bool initEnv();
bool loadEnv(const char* const envfile = def_envfile);
void beginEnvSession();
EnvSaveResult saveEnv(EnvSaveMode mode = EnvSaveMode::ChangesOnly,
                      const char* const envfile = def_envfile);

extern Env env;

} // namespace demo2

#endif//__env_h__
