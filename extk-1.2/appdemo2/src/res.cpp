/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../../appcommon/appgl.h"
#include "osal/osal.h"
#include "res.h"
#if !CONF_CAIRO
#include <excore.h>
#include <utility>
#endif
#include <cstring>
#include <exmodule.h>
#include <explat.h>
#include <exception>
#include "env.h"
#include "appdemo2.h"

namespace demo2 {

Res res;

/**
 * @brief 8비트 색상 성분으로 그리기에 사용할 RGBA 색을 만든다.
 * @details `AppGl::Color::setv()`가 각 성분을 0에서 1 사이의 값으로 바꾼다.
 * @param[in] r 빨간색 성분. 0~255.
 * @param[in] g 녹색 성분. 0~255.
 * @param[in] b 파란색 성분. 0~255.
 * @param[in] alpha 불투명도. 기본값 255는 불투명.
 * @return 변환한 RGBA 색상 값.
 */
static AppGl::Color color(const int32 r, const int32 g, const int32 b, const int32 alpha = 255) noexcept
{
    AppGl::Color value;
    value.setv(r, g, b, alpha);
    return value;
}

/**
 * @brief 선택한 스킨에 사용할 전체 팔레트를 초기화한다.
 * @details 배경, 글자, 버튼 상태 및 로봇 무대 색을 스킨별로 정한다.
 * 선택 행의 강조 색과 모달 패널의 알파 값을 같은 팔레트에서 파생한다.
 * @param[in] theme 팔레트에 사용할 Day 또는 Night 스킨.
 * @return 주어진 스킨에 해당하는 색상과 불투명도 표.
 */
static Res::Colors makeColors(const UiTheme theme) noexcept
{
    Res::Colors colors{};
    if (theme == UiTheme::Day) {
        colors.bg = color(224, 232, 241);
        colors.bar = color(237, 243, 250);
        colors.pane = color(246, 249, 253);
        colors.line = color(137, 156, 176);
        colors.fg = color(23, 37, 54);
        colors.fg_dim = color(63, 80, 98);
        colors.accent = color(10, 112, 82);
        colors.btn_N[0] = color(236, 243, 252);
        colors.btn_N[1] = color(211, 224, 240);
        colors.btn_H[0] = color(225, 240, 250);
        colors.btn_H[1] = color(194, 219, 237);
        colors.btn_P[0] = color(183, 208, 226);
        colors.btn_P[1] = color(217, 234, 246);
        colors.btn_G[0] = color(224, 231, 241, 190);
        colors.btn_G[1] = color(211, 220, 232, 190);
        colors.toy_stage = color(226, 236, 244);
        colors.toy_outline = color(22, 49, 63);
        colors.toy_joint = color(71, 98, 111);
        colors.toy_gold = color(220, 133, 16);
        colors.toy_light = color(238, 255, 250);
    } else {
        colors.bg = color(24, 26, 30);
        colors.bar = color(38, 42, 50);
        colors.pane = color(32, 36, 43);
        colors.line = color(72, 80, 92);
        colors.fg = color(222, 226, 232);
        colors.fg_dim = color(140, 148, 160);
        colors.accent = color(64, 200, 140);
        colors.btn_N[0] = color(72, 80, 92);
        colors.btn_N[1] = color(44, 50, 60);
        colors.btn_H[0] = color(104, 116, 132);
        colors.btn_H[1] = color(62, 70, 84);
        colors.btn_P[0] = color(44, 50, 60);
        colors.btn_P[1] = color(88, 98, 112);
        colors.btn_G[0] = color(52, 56, 62, 160);
        colors.btn_G[1] = color(38, 42, 48, 160);
        colors.toy_stage = color(28, 38, 46);
        colors.toy_outline = color(20, 41, 51);
        colors.toy_joint = color(59, 92, 99);
        colors.toy_gold = color(255, 189, 74);
        colors.toy_light = color(214, 255, 232);
    }

    colors.transparent = color(0, 0, 0, 0);
    colors.modal_scrim = AppGl::Color(0., 0., 0., .55);
    colors.modal_pane = colors.pane;
    colors.modal_pane.a = .95;
    colors.accent_tint = colors.accent;
    colors.accent_tint.a = .28;
    colors.row_selected = colors.accent;
    colors.row_selected.a = .22;
    colors.row_hover = colors.btn_H[0];
    colors.row_hover.a = .55;
    colors.row_line = colors.line;
    colors.row_line.a = .45;
    colors.scroll_thumb = colors.accent;
    colors.scroll_thumb.a = .70;
    colors.toy_floor = colors.accent;
    colors.toy_floor.a = .36;
    colors.toy_shadow = AppGl::Color(0., 0., 0., .35);
    colors.image_alpha = .85;
    return colors;
}

static const char* const demo_items_en[] = {
    "01  System information", "02  Display settings", "03  Backlight brightness",
    "04  Screen rotation", "05  Touch calibration", "06  Date and time",
    "07  Time zone", "08  Language settings", "09  Network status",
    "10  Ethernet address", "11  Wi-Fi scan", "12  Serial port",
    "13  Baud rate", "14  CAN bus settings", "15  GPS reception",
    "16  Satellite signal strength", "17  Storage capacity", "18  Log files",
    "19  Send logs", "20  Delete logs", "21  Firmware version",
    "22  Firmware update", "23  Bootloader information", "24  Kernel messages",
    "25  Memory usage", "26  CPU temperature", "27  Power status",
    "28  Battery level", "29  Fan control", "30  Buzzer volume",
    "31  User permissions", "32  Change password", "33  Factory reset",
    "34  Diagnostic mode", "35  Run self-test", "36  Developer options",
};

static const char* const demo_items_ko[] = {
    "01  시스템 정보", "02  디스플레이 설정", "03  백라이트 밝기",
    "04  화면 회전", "05  터치 보정", "06  날짜와 시간",
    "07  시간대 선택", "08  언어 설정", "09  네트워크 상태",
    "10  유선 LAN 주소", "11  무선 LAN 검색", "12  시리얼 포트",
    "13  보드 레이트", "14  CAN 버스 설정", "15  GPS 수신 상태",
    "16  위성 신호 세기", "17  저장 장치 용량", "18  로그 파일 목록",
    "19  로그 전송", "20  로그 삭제", "21  펌웨어 버전",
    "22  펌웨어 갱신", "23  부트로더 정보", "24  커널 메시지",
    "25  메모리 사용량", "26  CPU 온도", "27  전원 상태",
    "28  배터리 잔량", "29  팬 제어", "30  부저 음량",
    "31  사용자 권한", "32  비밀번호 변경", "33  공장 초기화",
    "34  진단 모드", "35  자체 시험 실행", "36  개발자 옵션",
};
static_assert(sizeof(demo_items_en) == sizeof(demo_items_ko));

/**
 * @brief 선택한 언어에 사용할 UI 문구 표를 구성한다.
 * @details 메뉴, 상태 메시지, 팝업, 입력기 버튼, 리스트 예제의 문자열을 연결한다.
 * 문자열과 예제 항목은 실행 중에 유지되는 정적 데이터다.
 * @param[in] language 표시할 영어 또는 한국어.
 * @return 선택한 언어의 문구와 목록을 참조하는 표.
 */
static Res::Strings makeStrings(const UiLanguage language) noexcept
{
    const bool korean = language == UiLanguage::Korean;
    const auto text = [korean](const char* en, const char* ko) { return korean ? ko : en; };
    Res::Strings strings{};
    strings.title = text(APP_TITLE, "libex2 위젯 데모");
    strings.build = APP_NAME "-" APP_VERSION " " __DATE__;
    strings.menu_widgets = text("Widgets", "위젯");
    strings.menu_animation = text("Toy Animation", "장난감 애니메이션");
    strings.menu_about = text("About", "정보");
    strings.menu_demo = text("Demos", "데모");
    strings.menu_list = text("List demo", "리스트 데모");
    strings.menu_users = text("Edit users", "사용자 편집");
    strings.menu_settings = text("Settings", "설정");
    strings.status_performance_fmt = text("flush %" PRIu64 "  up %" PRIu64 "s",
                                          "갱신 %" PRIu64 "  실행 %" PRIu64 "초");
    strings.popup_demo_message = text("A modal dialog runs a nested GUI loop.",
                                       "모달 대화상자는 별도의 GUI 루프에서 동작합니다.");
    strings.popup_quit_message = text("Close the application?", "프로그램을 종료할까요?");
    strings.list_selected_fmt = text("List: %s", "목록: %s");
    strings.list_cancelled = text("List selection cancelled", "목록 선택을 취소했습니다");
    strings.users_save_failed = text("Unable to save user profiles", "사용자 목록을 저장하지 못했습니다");
    strings.users_save_conflict = text("Users changed elsewhere. Reopen to edit.",
                                       "사용자 목록이 바뀌었습니다. 다시 열어 주세요.");
    strings.users_saved_fmt = text("User profiles saved (%zu)", "사용자 %zu명을 저장했습니다");
    strings.settings_save_failed = text("Unable to save settings", "설정을 저장하지 못했습니다");
    strings.settings_saved = text("Settings saved", "설정을 저장했습니다");

    strings.settings_title = strings.menu_settings;
    strings.settings_theme = text("Skin", "스킨");
    strings.settings_language = text("Language", "언어");
    strings.theme_day = text("Day", "주간");
    strings.theme_night = text("Night", "야간");
    strings.language_english = "English";
    strings.language_korean = "한국어";
    strings.action_ok = text("OK", "확인");
    strings.action_cancel = text("Cancel", "취소");
    strings.action_save = text("Save", "저장");
    strings.action_add = text("Add", "추가");
    strings.action_edit = text("Edit", "편집");
    strings.action_delete = text("Delete", "삭제");
    strings.list_no_selection_fmt = text("%d items, none selected", "%d개 항목, 선택 없음");
    strings.user_profiles_title = text("User profiles", "사용자 목록");
    strings.user_edit_title = text("Edit user", "사용자 편집");
    strings.user_display_name = text("Display name", "표시 이름");
    strings.user_role_fmt = text("Role: %s", "역할: %s");
    strings.role_operator = text("Operator", "운영자");
    strings.role_observer = text("Observer", "관찰자");
    strings.input_dubeolsik = text("Dubeolsik", "두벌식");
    strings.input_cheonjiin = text("Cheonjiin", "천지인");
    strings.input_shift = text("Shift", "시프트");
    strings.input_shift_on = text("Shift on", "시프트 켜짐");
    strings.input_commit = text("Commit", "확정");
    strings.input_space = text("Space", "공백");
    strings.input_backspace = text("Backspace", "지우기");

    strings.widgets_heading = text("Widgets and callbacks", "위젯과 콜백");
    strings.widgets_counter_fmt = text("Counter: %d / %d", "카운터: %d / %d");
    strings.widgets_toggle_fmt = text("Toggle: %s, reset: %s", "토글: %s, 초기화: %s");
    strings.widgets_hold_hint = text("Hold - or + to repeat", "- 또는 + 버튼을 누르고 있으면 반복됩니다");
    strings.widgets_hit_heading = text("Touch area", "터치 영역");
    strings.widgets_hit_count_fmt = text("Hits %u", "입력 %u회");
    strings.widgets_filter_start = text("Install input filter", "입력 필터 설치");
    strings.widgets_filter_stop = text("Remove input filter", "입력 필터 해제");
    strings.widgets_filter_idle = text("Click a widget to sample input", "위젯을 눌러 입력 확인");
    strings.widgets_filter_point_fmt = text("Captured %d, %d", "감지 좌표 %d, %d");
    strings.toggle_off = text("Toggle off", "토글 꺼짐");
    strings.toggle_on = text("Toggle on", "토글 켜짐");
    strings.state_on = text("on", "켜짐");
    strings.state_off = text("off", "꺼짐");
    strings.state_enabled = text("enabled", "사용 가능");
    strings.state_disabled = text("disabled", "사용 불가");
    strings.adjust_down = "-";
    strings.adjust_up = "+";
    strings.reset = text("Reset", "초기화");
    strings.animation_heading = text("Wind-up robot", "태엽 로봇");
    strings.animation_status_fmt = text("%s, %d deg/tick at 20 Hz", "%s, 20 Hz에서 틱당 %d도");
    strings.animation_running = text("Running", "재생 중");
    strings.animation_paused = text("Paused", "정지 중");
    strings.animation_start = text("Start", "시작");
    strings.animation_stop = text("Stop", "정지");
    strings.animation_slower = text("Slower", "느리게");
    strings.animation_faster = text("Faster", "빠르게");
    strings.about_heading = text("About and environment", "프로그램 및 환경 정보");
    strings.about_display_fmt = text("Display: %dx%d %dbpp stride %d", "화면: %dx%d %dbpp 스트라이드 %d");
    strings.about_touch_fmt = text("Touch: x %d..%d y %d..%d rotate %d", "터치: x %d..%d y %d..%d 회전 %d");
    strings.about_resource_fmt = text("Resources: %s", "리소스: %s");
    strings.about_resource_missing = text("(not found)", "(없음)");
    strings.about_fifo_fmt = text("Command FIFO: %s", "명령 FIFO: %s");
    strings.about_modal = text("Modal popup", "모달 팝업");
    strings.quit = text("Quit", "종료");
    strings.list_empty = text("(empty)", "(비어 있음)");
    strings.scroll_up = "^";
    strings.scroll_down = "v";
    strings.demo_list_items = korean ? demo_items_ko : demo_items_en;
    strings.demo_list_count = static_cast<int32>(sizeof(demo_items_en) / sizeof(demo_items_en[0]));
    return strings;
}

/**
 * @brief 그리기 함수에서 조회하는 스킨과 문구 표를 교체한다.
 * @details 기존에 로드한 폰트와 이미지는 계속 재사용한다. 호출자가 이미 열린
 * 화면의 버튼 문구를 갱신하고 필요한 그리기를 요청한다.
 * @param[in] settings 적용할 스킨과 표시 언어.
 */
void applyUiSettings(const UiSettings& settings) noexcept
{
    res.c = makeColors(settings.theme);
    res.s = makeStrings(settings.language);
}

/**
 * @brief 현재 리소스 디렉터리에서 이미지 파일을 읽는다.
 * @details 디렉터리와 상대 경로를 결합해 `ExImage::load()`를 호출하고 실패를 기록한다.
 * @param[in,out] img 이미지 데이터를 담을 리소스 객체.
 * @param[in] name 리소스 디렉터리 기준의 이미지 파일 경로.
 * @return 이미지를 로드했으면 true.
 */
static bool img_load(ExImage* const img, const char* const name) noexcept
{
    char pathname[640];
    if (!ExPath::join(pathname, sizeof(pathname), res.path, name)) {
        return false;
    }
    const bool result = img->load(&pathname[0]);
    if (result != true) {
        dprint("%s: %s fail.\n", _func_, &pathname[0]);
    }
    return result;
}

/**
 * @brief 현재 작업 디렉터리 기준으로 리소스를 찾고 설치된 실행 파일 옆도 확인한다.
 * @details 기존 작업 경로가 우선한다. 앱 설정과 캡처 경로는 변경하지 않는다.
 * @return 리소스 디렉터리를 찾았으면 true.
 */
static bool find_res_path() noexcept
{
    const auto use_directory = [](std::string_view base, const char* relative) {
        if (!ExPath::join(res.path, sizeof(res.path), base, relative)) {
            return false;
        }
#ifdef WIN32
        const NativePath path = nativePath(res.path);
        if (path.empty()) {
            return false;
        }
        const DWORD attr = GetFileAttributesW(path.c_str());
        return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
#else
        struct stat statbuf;
        return stat(res.path, &statbuf) == 0 && S_ISDIR(statbuf.st_mode);
#endif
    };
    static constexpr const char* const res_tbl[] = {
        "res",
        "../res",
        "../../res",
        "appdemo/res",
        "../appdemo/res",
        "../../appdemo/res",
        "../../../appdemo/res",
#ifdef WIN32
        "../../../../appdemo/res",
        "../../../../../appdemo/res",
#endif
    };
    const auto search = [&use_directory](std::string_view base) {
        for (const char* relative : res_tbl) {
            if (use_directory(base, relative)) {
                return true;
            }
        }
        return false;
    };
    // Prefer the working directory, then try resources beside the installed binary.
    try {
#ifdef WIN32
        if (search(".")) return true;
#else
        if (search(env.cwd)) return true;
#endif
        const auto directory = ExModule::getPath();
        if (!directory.empty()) {
#ifdef WIN32
            if (search(directory)) return true;
#else
            if (use_directory(directory, "res") || use_directory(directory, "../../appdemo/res"))
                return true;
#endif
        }
    } catch (const std::exception&) {
        // Keep the default resources if conversion or allocation fails.
    }
    res.path[0] = '\0';
    return false;
}

/**
 * @brief 그리기에 사용할 공용 리소스를 초기화한다.
 * @details FreeType을 초기화하고 디렉터리가 있으면 나눔고딕과 정보 페이지 이미지를
 * 읽는다. 리소스 디렉터리의 유무와 관계없이 스킨과 언어 설정을 적용한다.
 * @return 리소스 디렉터리를 찾았으면 true. 개별 파일의 로드 상태는 각 자원에 남는다.
 */
bool initRes() noexcept
{
    const bool hasResPath = find_res_path();
    dprint("%s: res.path = %s\n", _func_, &res.path[0]);

#if CONF_CAIRO
    AppGl::Face::initFtLib();

    if (hasResPath) {
        (void)res.f.gothic.load(res.path, "font/NanumGothic.ttf");
        (void)res.f.gothic_B.load(res.path, "font/NanumGothicBold.ttf");
    }
#else
    // Keep the scalable faces alive while widgets borrow them.
    try {
        auto fonts = ExRes::makeIsolated();
        std::string error;
        if (hasResPath) {
            (void)fonts->loadFont("regular", ExPath::join(res.path, "font/NanumGothic.ttf"), error);
        }
        // Resolve the fallback before loading the bold face.
        (void)fonts->ensureDefaultFont(res.path);
        if (hasResPath) {
            (void)fonts->loadFont("bold", ExPath::join(res.path, "font/NanumGothicBold.ttf"), error);
        }
        res.f.gothic.crf = fonts->font("");
        res.f.gothic_B.crf = fonts->font("bold");
        res.f.resources = std::move(fonts);
    } catch (const std::exception& e) {
        dprint1("%s: cannot initialize fonts: %s\n", _func_, e.what());
        res.f.gothic.destroy();
        res.f.gothic_B.destroy();
        res.f.resources.reset();
    }
#endif

    applyUiSettings(env.ui);

    if (hasResPath) {
        (void)img_load(&res.i.logo, "img/S01051.PNG");
    }

    return hasResPath;
}

/**
 * @brief 폰트 자원을 해제하고 FreeType 사용을 종료한다.
 * @details 글꼴 참조를 정리한 뒤 글꼴을 보유한 리소스를 해제한다.
 * 공용 이미지 자원은 전역 `Res` 객체의 수명 동안 유지된다.
 * @return 폰트 정리 완료를 뜻하는 true.
 */
bool finiRes() noexcept
{
    res.f.gothic.destroy();
    res.f.gothic_B.destroy();

#if CONF_CAIRO
    AppGl::Face::finiFtLib();
#else
    res.f.resources.reset();
#endif

    return true;
}

} // namespace demo2
