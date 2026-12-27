/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __res_h__
#define __res_h__

#include <ex2.h>

namespace demo2 {

struct UiSettings;

// Res - every static resource of the application.
//
// The faces stay null when the font files are not found; cairo then falls
// back to its own default face, so a missing res directory never crashes a
// draw function. Images keep bits and crs null for the same reason, every
// user must check them.
/** @brief 화면 그리기에 사용하는 공용 폰트, 색상, 이미지, 문구를 모은다. */
struct Res {
    char path[512];     // the found resource directory, "" when none

    /** @brief 일반체와 굵은체를 그리는 데 재사용하는 Cairo 글꼴 자원. */
    struct Fonts {
        ExCairo::Face gothic;       // NanumGothic.ttf
        ExCairo::Face gothic_B;     // NanumGothicBold.ttf
    } f;

    /** @brief 스킨과 위젯 상태별 색상 및 불투명도. */
    struct Colors {
        ExCairo::Color bg;          // window background
        ExCairo::Color bar;         // title and status bar background
        ExCairo::Color pane;        // content pane background
        ExCairo::Color line;        // pane and widget border
        ExCairo::Color fg;          // normal text
        ExCairo::Color fg_dim;      // secondary text
        ExCairo::Color accent;      // focus ring, gauge, selected nav item

        // Button face, indexed by the state the widget is in.
        // [0] pattern color at offset 0.f, [1] at offset 1.f
        ExCairo::Color btn_N[2];    // normal
        ExCairo::Color btn_H[2];    // highlighted (pointer entered)
        ExCairo::Color btn_P[2];    // pressed
        ExCairo::Color btn_G[2];    // ghost (disabled)

        ExCairo::Color modal_scrim;
        ExCairo::Color modal_pane;
        ExCairo::Color accent_tint;
        ExCairo::Color row_selected;
        ExCairo::Color row_hover;
        ExCairo::Color row_line;
        ExCairo::Color scroll_thumb;
        ExCairo::Color transparent;
        ExCairo::Color toy_stage;
        ExCairo::Color toy_floor;
        ExCairo::Color toy_shadow;
        ExCairo::Color toy_outline;
        ExCairo::Color toy_joint;
        ExCairo::Color toy_gold;
        ExCairo::Color toy_light;
        float64 image_alpha;
    } c;

    /** @brief 앱에서 공유하는 이미지 자원. */
    struct Images {
        ExImage logo;               // img/S01051.PNG
    } i;

    /** @brief 선택한 언어의 UI 문구, 출력 형식, 리스트 샘플. */
    struct Strings {
        const char* title;
        const char* build;

        const char* menu_widgets;
        const char* menu_animation;
        const char* menu_about;
        const char* menu_demo;
        const char* menu_list;
        const char* menu_users;
        const char* menu_settings;
        const char* status_performance_fmt;
        const char* popup_demo_message;
        const char* popup_quit_message;
        const char* list_selected_fmt;
        const char* list_cancelled;
        const char* users_save_failed;
        const char* users_save_conflict;
        const char* users_saved_fmt;
        const char* settings_save_failed;
        const char* settings_saved;

        const char* settings_title;
        const char* settings_theme;
        const char* settings_language;
        const char* theme_day;
        const char* theme_night;
        const char* language_english;
        const char* language_korean;
        const char* action_ok;
        const char* action_cancel;
        const char* action_save;
        const char* action_add;
        const char* action_edit;
        const char* action_delete;
        const char* list_no_selection_fmt;
        const char* user_profiles_title;
        const char* user_edit_title;
        const char* user_display_name;
        const char* user_role_fmt;
        const char* role_operator;
        const char* role_observer;
        const char* input_dubeolsik;
        const char* input_cheonjiin;
        const char* input_shift;
        const char* input_shift_on;
        const char* input_commit;
        const char* input_space;
        const char* input_backspace;

        const char* widgets_heading;
        const char* widgets_counter_fmt;
        const char* widgets_toggle_fmt;
        const char* widgets_hold_hint;
        const char* widgets_hit_heading;
        const char* widgets_hit_count_fmt;
        const char* widgets_filter_start;
        const char* widgets_filter_stop;
        const char* widgets_filter_idle;
        const char* widgets_filter_point_fmt;
        const char* toggle_off;
        const char* toggle_on;
        const char* state_on;
        const char* state_off;
        const char* state_enabled;
        const char* state_disabled;
        const char* adjust_down;
        const char* adjust_up;
        const char* reset;
        const char* animation_heading;
        const char* animation_status_fmt;
        const char* animation_running;
        const char* animation_paused;
        const char* animation_start;
        const char* animation_stop;
        const char* animation_slower;
        const char* animation_faster;
        const char* about_heading;
        const char* about_display_fmt;
        const char* about_touch_fmt;
        const char* about_resource_fmt;
        const char* about_resource_missing;
        const char* about_fifo_fmt;
        const char* about_modal;
        const char* quit;
        const char* list_empty;
        const char* scroll_up;
        const char* scroll_down;
        const char* const* demo_list_items;
        int32 demo_list_count;
    } s;
};

bool initRes() noexcept;
bool finiRes() noexcept;
void applyUiSettings(const UiSettings& settings) noexcept;

extern Res res;

} // namespace demo2

#endif//__res_h__
