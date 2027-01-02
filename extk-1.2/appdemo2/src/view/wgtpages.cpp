/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../osal/osal.h"
#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <system_error>
#include <thread>
#include "../watch.h"
#include "wgtpages.h"
#include "wndmain.h"
#include "drawing.h"
#include "../message.h"
#include "../env.h"
#include "../res.h"
#include "../appdemo2.h"
#include "../widgetcommand.h"

namespace demo2 {

// The page background and its heading, shared by every page.
/**
 * @brief 페이지 패널과 제목을 그리고 본문 영역을 계산한다.
 *
 * 위젯의 캔버스 좌표에 패널을 그린 뒤, 제목 높이와 좌우 여백을 제외해 후속 그리기에 사용할 사각형을
 * 반환한다.
 *
 * @param gl 현재 손상 영역으로 클립된 DemoGl 문맥.
 * @param wgtres 페이지 사각형을 제공하는 위젯 리소스.
 * @param heading 패널 위쪽에 배치할 제목.
 * @return 캔버스 좌표계에서 제목과 여백을 제외한 본문 사각형.
 */
static ExglRect pageBody(DemoGl& gl, const ExWgtRes* const wgtres,
                              const char* const heading)
{
    const ExglRect all(wgtres->calcRect());

    drawPane(gl, all, 8., res.c.pane, res.c.line);

    ExglRect rc(all);
    rc.x += 20.;
    rc.w -= 40.;
    rc.y += 14.;
    rc.h = 28.;
    drawText(gl, heading, rc, 20., res.c.fg, ExglText::Left | ExglText::VCenter, true);

    // the body, below the heading
    ExglRect body(all);
    body.x += 20.;
    body.w -= 40.;
    body.y += 54.;
    body.h -= 74.;
    return body;
}

// WgtPageWidgets
//

static constexpr int32 hit_margin_x = 22;
static constexpr int32 hit_margin_y = 10;

/**
 * @brief 위젯 데모의 본문과 개별 표시 영역을 그린다.
 *
 * 호출 대상에 따라 카운터와 토글 상태, 게이지, 터치 판정 범위 또는 임시 필터 결과를 그린다. 점선
 * 판정 영역은 작은 버튼의 배치에 실제 setSelect() 여백을 더해 표시한다.
 *
 * @param canvas 위젯을 그릴 캔버스.
 * @param wgtres 페이지 또는 해당 표시 영역의 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtPageWidgets::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    if (wgtres != this && wgtres != &gauge && wgtres != &hit_demo && wgtres != &filter_demo) return;
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    try {

        if (wgtres == this) {
            const ExglRect body(pageBody(gl, wgtres, res.s.widgets_heading));

            char line[128];
            ExglRect rc(body);
            rc.h = 20.;
            (void)snprintf(&line[0], sizeof(line), res.s.widgets_counter_fmt,
                           counter, counter_max);
            drawText(gl, &line[0], rc, 16., res.c.fg, ExglText::Left | ExglText::VCenter);

            rc.y += 19.;
            const bool set = (btn_toggle.getFlags(Ex_Set) != 0U);
            (void)snprintf(&line[0], sizeof(line), res.s.widgets_toggle_fmt,
                           (set ? res.s.state_on : res.s.state_off),
                           (btn_reset.isEnabled() ? res.s.state_enabled : res.s.state_disabled));
            drawText(gl, &line[0], rc, 16., res.c.fg_dim, ExglText::Left | ExglText::VCenter);

            rc.y += 19.;
            drawText(gl, res.s.widgets_hold_hint,
                     rc, 14., res.c.fg_dim, ExglText::Left | ExglText::VCenter);
        } else if (wgtres == &gauge) {
            const ExglRect rc(wgtres->calcRect());
            const int32 span = ((counter_max > 0) ? counter_max : 1);
            const int32 val = ((counter < 0) ? 0 : ((counter > span) ? span : counter));

            drawPane(gl, rc, 4., res.c.btn_N[1], res.c.line);

            if (val > 0) {
                ExglRect bar(rc);
                bar.x += 2.;
                bar.y += 2.;
                bar.h -= 4.;
                bar.w = ((rc.w - 4.) * static_cast<float64>(val)) / static_cast<float64>(span);
                pathRoundRect(gl, bar, 3.);
                const auto& accent = res.c.accent;
#if CONF_CAIRO
                cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, accent.a);
                cairo_fill(gl);
#else
                gl.setSourceRgba(accent.r, accent.g, accent.b, accent.a);
                gl.fill();
#endif
            }
        } else if (wgtres == &hit_demo) {
            const ExglRect card(wgtres->calcRect());
            drawPane(gl, card, 6., res.c.bg, res.c.line);

            ExRect hit_area(hit_target.calcRect());
            hit_area.inset(-hit_margin_x, -hit_margin_y);
            const ExglRect caption(card.x + 10., card.y + 7., hit_area.x - card.x - 20., 24.);
            drawText(gl, res.s.widgets_hit_heading, caption, 15., res.c.fg,
                     ExglText::Left | ExglText::VCenter, true);
            char line[64];
            (void)snprintf(line, sizeof(line), res.s.widgets_hit_count_fmt, hit_count);
            drawText(gl, line, ExglRect(caption.x, card.y + 32., caption.w, 20.),
                     13., res.c.fg_dim, ExglText::Left | ExglText::VCenter);

            const auto& accent = res.c.accent;
#if CONF_CAIRO
            cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, accent.a);
            cairo_set_line_width(gl, 1.4);
            cairo_new_path(gl);
            constexpr float64 dash[] = {4., 3.};
            cairo_set_dash(gl, dash, 2, 0.);
            cairo_rectangle(gl, hit_area.x, hit_area.y, hit_area.w, hit_area.h);
            cairo_stroke(gl);
#else
            gl.setSourceRgba(accent.r, accent.g, accent.b, accent.a);
            gl.setLineWidth(1.4);
            gl.newPath();
            // EXGL has no dash state. Keep the phase across corners and stroke
            // each complete dash separately, so path storage stays bounded.
            constexpr int ink = 4;
            constexpr int period = ink + 3;
            int phase = 0;
            const auto side = [&](int x, int y, int dx, int dy, int length) {
                while (length > 0) {
                    const bool draw = phase < ink;
                    const int step = std::min(length, (draw ? ink : period) - phase);
                    if (phase == 0) gl.moveTo(x, y);
                    x += dx * step;
                    y += dy * step;
                    phase = (phase + step) % period;
                    if (draw) {
                        gl.lineTo(x, y);
                        if (phase == ink) gl.stroke();
                    }
                    length -= step;
                }
            };
            side(hit_area.x, hit_area.y, 1, 0, hit_area.w);
            side(hit_area.x + hit_area.w, hit_area.y, 0, 1, hit_area.h);
            side(hit_area.x + hit_area.w, hit_area.y + hit_area.h, -1, 0, hit_area.w);
            side(hit_area.x, hit_area.y + hit_area.h, 0, -1, hit_area.h);
            if (phase > 0 && phase < ink) gl.stroke();
#endif
        } else if (wgtres == &filter_demo) {
            const ExglRect card(wgtres->calcRect());
            drawPane(gl, card, 6., res.c.bg, res.c.line);

            char line[128];
            const char* caption = inputFilter ? res.s.widgets_filter_idle : res.s.state_off;
            if (filter_sampled) {
                (void)snprintf(line, sizeof(line), res.s.widgets_filter_point_fmt,
                               filter_point.x, filter_point.y);
                caption = line;
            }
            drawText(gl, caption, ExglRect(card.x + 10., card.y + 35., card.w - 20., 19.),
                     12., res.c.fg_dim, ExglText::Left | ExglText::VCenter);
        }
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

/**
 * @brief 위젯 데모의 카운터 조작과 두 실습 영역을 배치한다.
 *
 * 본문에서 게이지와 네 버튼의 공간을 확보한 뒤 아래에 터치 범위와 필터 영역을 나란히 배치한다. 작은
 * 버튼의 판정 여백까지 카드에 들어오도록 배치한다.
 *
 * @param widget 레이아웃을 요청한 위젯.
 * @param[in,out] cbinfo 레이아웃 콜백 정보. 처리 후 Ex_LayoutDone으로 표시한다.
 * @return 다른 레이아웃 리스너가 계속 처리할 수 있도록 Ex_Continue.
 */
uint32 WgtPageWidgets::onLayout(ExWidget* widget, ExCbInfo* cbinfo)
{
    if (widget == this) {
        ExRect ar(0, 0, area.w, area.h);
        ar.inset(20, 20);
        ar.offset(0, 34, 0, 0); // leave the room of the heading

        ExRect rc;
        const int32 y0 = ar.y + 60;
        (void)gauge.layout(rc.set(ar.x, y0, ar.w, 20));

        const int32 y1 = y0 + 29;
        const int32 bw = ((ar.w - (3 * 12)) / 4);
        (void)btn_dec.layout(rc.set(ar.x, y1, bw, 36));
        (void)btn_inc.layout(rc.set(ar.x + (bw + 12), y1, bw, 36));
        (void)btn_reset.layout(rc.set(ar.x + ((bw + 12) * 2), y1, bw, 36));
        (void)btn_toggle.layout(rc.set(ar.x + ((bw + 12) * 3), y1, bw, 36));

        const int32 card_y = y1 + 46;
        const int32 card_width = (ar.w - 12) / 2;
        const int32 filter_x = ar.x + card_width + 12;
        constexpr int32 card_height = 60;
        constexpr int32 target_width = 28;
        constexpr int32 target_height = 22;
        (void)hit_demo.layout(rc.set(ar.x, card_y, card_width, card_height));
        (void)filter_demo.layout(rc.set(filter_x, card_y, card_width, card_height));
        setPaneOpaque(hit_demo, 6, res.c.bg);
        setPaneOpaque(filter_demo, 6, res.c.bg);
        (void)hit_target.layout(rc.set(ar.x + card_width - target_width - hit_margin_x - 10,
                                       card_y + (card_height - target_height) / 2,
                                       target_width, target_height));
        (void)filter_button.layout(rc.set(filter_x + 10, card_y + 6, card_width - 20, 28));
    }
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

/**
 * @brief 카운터를 변경하고 숫자와 게이지를 갱신한다.
 *
 * 값을 0부터 counter_max까지 제한한 뒤 0이면 초기화 버튼을 비활성화한다. 값의 표시가 있는 페이지와
 * 게이지에 갱신을 요청한다.
 *
 * @param delta 카운터에 더할 값.
 */
void WgtPageWidgets::addCounter(const int32 delta)
{
    const int32 next = counter + delta;
    counter = ((next < 0) ? 0 : ((next > counter_max) ? counter_max : next));
    btn_reset.setEnabled(counter != 0);
    (void)gauge.damage();
    (void)damage();
}

/**
 * @brief 카운터와 터치·필터 데모의 조작을 처리한다.
 *
 * 증가와 감소는 클릭과 자동 반복에 모두 반응한다. 초기화와 토글, 터치 횟수 집계, 필터 전환은
 * Ex_CbActivate 단계에서만 처리한다.
 *
 * @param widget 입력을 받은 버튼.
 * @param cbinfo 활성화 단계와 반복 상태를 담은 호출 정보.
 * @return 다른 리스너가 입력을 계속 처리할 수 있도록 Ex_Continue.
 */
uint32 WgtPageWidgets::onActivate(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtPageWidgets::onActivate", widget, *cbinfo);
    // Ex_CbActivate is the click, Ex_CbButRepeat is the auto repeat while the
    // button stays down. Everything else (press, move, release) is ignored.
    const bool is_click = (cbinfo->type == Ex_CbActivate);
    const bool is_repeat = (cbinfo->type == Ex_CbButRepeat);
    if (!is_click && !is_repeat) {
        return Ex_Continue;
    }
    if (widget == &btn_dec) {
        addCounter(-1);
    } else if (widget == &btn_inc) {
        addCounter(+1);
    } else if ((widget == &btn_reset) && is_click) {
        if (!btn_reset.isEnabled()) {
            return Ex_Continue; // a ghost button takes no click
        }
        counter = 0;
        btn_reset.setEnabled(false);
        (void)gauge.damage();
        (void)damage();
    } else if ((widget == &btn_toggle) && is_click) {
        const bool set = (btn_toggle.getFlags(Ex_Set) != 0U);
        (void)btn_toggle.setFlags(Ex_Set, (set ? Ex_BitFalse : Ex_BitTrue));
        btn_toggle.setText(set ? res.s.toggle_off : res.s.toggle_on);
        (void)damage();
    } else if ((widget == &hit_target) && is_click) {
        ++hit_count;
        (void)hit_demo.damage();
    } else if ((widget == &filter_button) && is_click) {
        setInputFilter(!inputFilter);
    } else {
        // not ours
    }
    return Ex_Continue;
}

/**
 * @brief 임시 실습 필터에서 누른 좌표를 기록하고 Esc로 필터를 해제한다.
 *
 * 위젯 페이지의 윈도우 좌표를 검사해 필터 버튼을 제외한 왼쪽 누름만 가로채고 해당 카드에 좌표를
 * 표시한다. 놓기는 기본 처리로 보내 페이지 밖에서 시작한 누름을 정리할 수 있게 한다.
 *
 * @param window 이 필터를 등록한 윈도우.
 * @param cbinfo 메시지 종류와 윈도우 좌표를 전달하는 윈도우 필터 정보.
 * @retval Ex_Break Esc로 필터를 해제했거나 페이지 안 누름을 기록했다.
 * @retval Ex_Continue 다른 필터와 기본 위젯 처리가 입력을 계속 받는다.
 */
uint32 WgtPageWidgets::onInputFilter(ExWindow* window, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtPageWidgets::onInputFilter", window, *cbinfo);
    const ExMsg* const event = cbinfo->exmsg;
    if (event == nullptr) {
        return Ex_Continue;
    }
    if ((event->message == WM_KEYDOWN) && (event->wParam == VK_ESCAPE)) {
        stopInputFilter();
        return Ex_Break;
    }
    // Consume presses in this page before libex2 can activate a widget.
    // Let releases run normally so a press started outside the page can end.
    if ((event->message == WM_LBUTTONDOWN) && calcRect().contain(event->pt) &&
        !filter_button.calcRect().contain(event->pt)) {
        filter_point = event->pt;
        filter_sampled = true;
        (void)filter_demo.damage();
        return Ex_Break;
    }
    return Ex_Continue;
}

/**
 * @brief 위젯 페이지의 임시 입력 필터를 등록하거나 해제한다.
 *
 * 등록 핸들을 보관해 해당 필터만 해제한다. 우선순위 3으로 등록하므로 커서 표시와 녹화가
 * 먼저 입력을 관찰할 수 있다.
 *
 * @param enabled 필터를 등록하면 true. false이면 기존 등록을 해제한다.
 */
void WgtPageWidgets::setInputFilter(const bool enabled)
{
    if (enabled == static_cast<bool>(inputFilter)) {
        return;
    }
    if (enabled) {
        ExWindow* const window = getWindow();
        if (!window) {
            return;
        }
        // The recording and cursor filters observe the input first.
        inputFilter = window->tryAddFilterCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtPageWidgets::onInputFilter), 3U);
        if (!inputFilter) {
            return;
        }
        filter_sampled = false;
    } else {
        (void)inputFilter.unbind();
        inputFilter = {};
    }
    if (getFlags(Ex_Destroyed) == 0U) {
        refreshFilterButton();
    }
}

/**
 * @brief 페이지를 벗어나거나 실습을 종료할 때 입력 필터를 해제한다.
 *
 * 등록 중인 필터의 콜백을 제거하고, 아직 표시할 수 있는 페이지라면 조작 버튼의 상태도 반영한다.
 */
void WgtPageWidgets::stopInputFilter()
{
    setInputFilter(false);
}

/**
 * @brief 활성 데이터에 맞춰 임시 필터 버튼의 표시를 동기화한다.
 *
 * 등록 여부에 따라 Ex_Set 상태와 현재 언어의 설치 또는 해제 라벨을 선택하고 필터 실습 영역을 다시
 * 그리도록 한다.
 */
void WgtPageWidgets::refreshFilterButton()
{
    const bool enabled = static_cast<bool>(inputFilter);
    (void)filter_button.setFlags(Ex_Set, enabled ? Ex_BitTrue : Ex_BitFalse);
    filter_button.setText(enabled ? res.s.widgets_filter_stop : res.s.widgets_filter_start);
    (void)filter_demo.damage();
}

/**
 * @brief 현재 언어에 맞춰 위젯 데모의 라벨을 갱신한다.
 *
 * 증감, 초기화, 토글, 필터 버튼의 문구를 각 조작 상태에 맞춰 선택하고 본문을 다시 그리도록
 * 표시한다.
 */
void WgtPageWidgets::refreshStrings()
{
    btn_dec.setText(res.s.adjust_down);
    btn_inc.setText(res.s.adjust_up);
    btn_reset.setText(res.s.reset);
    const bool set = (btn_toggle.getFlags(Ex_Set) != 0U);
    btn_toggle.setText(set ? res.s.toggle_on : res.s.toggle_off);
    refreshFilterButton();
    (void)damage();
}

/**
 * @brief 위젯 시연 페이지의 자식과 콜백을 초기화한다.
 *
 * 게이지와 두 실습 카드, 카운터 버튼을 만들고 레이아웃과 활성화를 연결한다. 터치 실습 버튼에는 표시
 * 크기와 별도로 입력 판정 여백을 지정한다.
 *
 * @param parent 페이지를 붙일 부모 위젯.
 */
bool WgtPageWidgets::init(ExWidget* const parent)
{
    (void)ExWidget::init(parent, "PageWidgets", nullptr);

    drawFunc = ExDrawFunc(this, &WgtPageWidgets::onDraw);
    if (!tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtPageWidgets::onLayout), Ex_CbLayout)) return false;

    (void)gauge.init(this, "gauge", nullptr);
    gauge.drawFunc = ExDrawFunc(this, &WgtPageWidgets::onDraw);
    (void)hit_demo.init(this, "hit_demo", nullptr);
    hit_demo.drawFunc = ExDrawFunc(this, &WgtPageWidgets::onDraw);
    (void)filter_demo.init(this, "filter_demo", nullptr);
    filter_demo.drawFunc = ExDrawFunc(this, &WgtPageWidgets::onDraw);

    (void)btn_dec.init(this, "btn_dec", res.s.adjust_down, 0);
    (void)btn_inc.init(this, "btn_inc", res.s.adjust_up, 0);
    (void)btn_reset.init(this, "btn_reset", res.s.reset,
                         static_cast<int32>(CMD_COUNTER_RESET));
    (void)btn_toggle.init(this, "btn_toggle", res.s.toggle_off, 0);
    (void)hit_target.init(this, "hit_target", "", 0);
    hit_target.setSelect(ExBox(hit_margin_x, hit_margin_y, hit_margin_x, hit_margin_y));
    (void)filter_button.init(this, "input_filter", res.s.widgets_filter_start, 0);

    const ExCallback activate(this, &WgtPageWidgets::onActivate);
    for (WgtButton* button : { &btn_dec, &btn_inc, &btn_reset, &btn_toggle, &hit_target, &filter_button }) {
        if (!button->tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
    }
    return true;
}

// WgtPageAnim
//

/**
 * @brief 로봇 장면에 단색 원을 그린다.
 *
 * 새 원형 경로를 만들고 전달받은 RGBA 색상으로 채운다. 그림자처럼 비율을 바꿔 그릴 때는 호출자의
 * DemoGl 좌표 변환을 적용한다.
 *
 * @param gl 현재 장면의 DemoGl 문맥.
 * @param x 로컬 좌표에서 원 중심의 가로 위치.
 * @param y 로컬 좌표에서 원 중심의 세로 위치.
 * @param radius 원의 반지름.
 * @param color 내부를 채울 색상과 알파.
 */
static void drawToyCircle(DemoGl& gl, float64 x, float64 y, float64 radius,
                          const ExglColor& color)
{
#if CONF_CAIRO
    cairo_new_path(gl);
    cairo_arc(gl, x, y, radius, 0., 2. * pi);
    cairo_set_source_rgba(gl, color.r, color.g, color.b, color.a);
    cairo_fill(gl);
#else
    gl.newPath();
    gl.arc(x, y, radius, 0., 2. * pi);
    gl.setSourceRgba(color.r, color.g, color.b, color.a);
    gl.fill();
#endif
}

// Draw the robot around its feet, so the scene can scale without changing its pose.
/**
 * @brief 로봇을 발밑을 원점으로 하는 로컬 좌표에 그린다.
 *
 * 회전각으로 태엽과 팔다리 자세를 계산한다. 도 단위의 위상에서 가슴 표시등과 눈을 선택하고, 크기와
 * 위치는 호출자의 캔버스 변환을 따른다.
 *
 * @param gl 로봇의 원점과 배율이 적용된 DemoGl 문맥.
 * @param angle 보행과 태엽 회전에 사용하는 라디안 단위 각도.
 * @param phase 표시등과 눈 상태에 사용하는 0부터 359까지의 도 단위 위상.
 * @param colors GUI에서 복사한 현재 스킨의 색상.
 */
static void drawWindupRobot(DemoGl& gl, float64 angle, int32 phase, const Res::Colors& colors)
{
    const ExglColor& outline = colors.toy_outline;
    const ExglColor& joint = colors.toy_joint;
    const ExglColor& gold = colors.toy_gold;
    const ExglColor& light = colors.toy_light;
    const float64 stride = 10. * sin(2. * angle);
    const float64 lift = cos(2. * angle);

    // The key turns behind the body and the boots alternate as it walks.
#if CONF_CAIRO
    cairo_set_line_cap(gl, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(gl, 4.);
    cairo_set_source_rgba(gl, gold.r, gold.g, gold.b, gold.a);
    cairo_move_to(gl, 23., -56.);
    cairo_line_to(gl, 46., -56.);
    cairo_stroke(gl);
    cairo_save(gl);
    cairo_translate(gl, 46., -56.);
    cairo_rotate(gl, 2. * angle);
    cairo_arc(gl, 0., -7., 6., 0., 2. * pi);
    cairo_stroke(gl);
    cairo_arc(gl, 0., 7., 6., 0., 2. * pi);
    cairo_stroke(gl);
    cairo_restore(gl);
#else
    gl.setLineCap(ExglLineCap::Round);
    gl.setLineWidth(4.);
    gl.setSourceRgba(gold.r, gold.g, gold.b, gold.a);
    gl.moveTo(23., -56.);
    gl.lineTo(46., -56.);
    gl.stroke();
    gl.save();
    gl.translate(46., -56.);
    gl.rotate(2. * angle);
    gl.arc(0., -7., 6., 0., 2. * pi);
    gl.stroke();
    gl.arc(0., 7., 6., 0., 2. * pi);
    gl.stroke();
    gl.restore();
#endif

    for (const float64 side : {-1., 1.}) {
        const float64 hip = 13. * side;
        const float64 foot = hip + (side * stride);
        const float64 foot_y = -std::max(0., side * lift * 8.);
        const float64 hand = (41. * side) - (.5 * stride);
        const float64 hand_y = -36. + (side * stride);
#if CONF_CAIRO
        cairo_set_line_width(gl, 7.);
        cairo_set_source_rgba(gl, joint.r, joint.g, joint.b, joint.a);
        cairo_move_to(gl, hip, -26.);
        cairo_line_to(gl, foot, foot_y - 8.);
        cairo_move_to(gl, 25. * side, -50.);
        cairo_line_to(gl, hand, hand_y);
        cairo_stroke(gl);
#else
        gl.setLineWidth(7.);
        gl.setSourceRgba(joint.r, joint.g, joint.b, joint.a);
        gl.moveTo(hip, -26.);
        gl.lineTo(foot, foot_y - 8.);
        gl.moveTo(25. * side, -50.);
        gl.lineTo(hand, hand_y);
        gl.stroke();
#endif
        drawToyCircle(gl, hand, hand_y, 6., gold);
        drawPane(gl, ExglRect(foot - 10., foot_y - 10., 20., 10.), 4.,
                 joint, outline);
    }

    drawPane(gl, ExglRect(-27., -62., 54., 39.), 9., colors.accent, outline);
    drawPane(gl, ExglRect(-17., -52., 34., 18.), 5., outline, joint);
    for (int32 i = 0; i < 3; ++i) {
        drawToyCircle(gl, (i - 1) * 9., -43., 2.6,
                      (i == (phase / 120)) ? gold : joint);
    }

#if CONF_CAIRO
    cairo_set_source_rgba(gl, joint.r, joint.g, joint.b, joint.a);
    cairo_set_line_width(gl, 3.);
    cairo_move_to(gl, 0., -99.);
    cairo_line_to(gl, 5., -112.);
    cairo_stroke(gl);
#else
    gl.setSourceRgba(joint.r, joint.g, joint.b, joint.a);
    gl.setLineWidth(3.);
    gl.moveTo(0., -99.);
    gl.lineTo(5., -112.);
    gl.stroke();
#endif
    drawToyCircle(gl, 5., -115., 4., gold);
    drawPane(gl, ExglRect(-31., -101., 62., 42.), 10., colors.accent, outline);
    drawPane(gl, ExglRect(-23., -93., 46., 29.), 7., outline, joint);
    const float64 eye_height = (phase >= 78 && phase <= 102) ? 2. : 7.;
    for (const float64 x : {-11., 11.}) {
        drawPane(gl, ExglRect(x - 2.5, -84. - eye_height / 2., 5., eye_height),
                 2.5, light, light);
    }
#if CONF_CAIRO
    cairo_set_source_rgba(gl, light.r, light.g, light.b, light.a);
    cairo_set_line_width(gl, 1.5);
    cairo_move_to(gl, -5., -76.);
    cairo_curve_to(gl, -3., -73., 3., -73., 5., -76.);
    cairo_stroke(gl);
#else
    gl.setSourceRgba(light.r, light.g, light.b, light.a);
    gl.setLineWidth(1.5);
    gl.moveTo(-5., -76.);
    gl.curveTo(-3., -73., 3., -73., 5., -76.);
    gl.stroke();
#endif
}

// Stage-local coordinates preserve subpixel positioning when the sprite moves.
struct RobotPose {
    int32 phase;
    float64 angle;
    float64 scale;
    float64 x;
    float64 floor_y;

    RobotPose(const ExRect& stage, int32 phase) noexcept
        : phase(phase), angle(phase * pi / 180.)
        , scale(scaleFor(stage))
        , x(stage.w / 2. + (stage.w / 2. - 58. * scale - 10.) * sin(angle))
        , floor_y((stage.h + 116. * scale) / 2.) {}

    static float64 scaleFor(const ExRect& stage) noexcept
    {
        return std::min({(stage.w - 20.) / 116., (stage.h - 16.) / 130., 2.});
    }

    ExRect bounds() const noexcept
    {
        // Include the turning key, antenna, shadow and antialiasing fringe.
        return ExRect(static_cast<int32>(std::floor(x - 63. * scale)),
                      static_cast<int32>(std::floor(floor_y - 126. * scale)),
                      static_cast<int32>(std::ceil(126. * scale)) + 2,
                      static_cast<int32>(std::ceil(132. * scale)) + 2);
    }

    void draw(DemoGl& gl, const Res::Colors& colors) const
    {
        const float64 bob = 3. - 3. * cos(4. * angle);
#if CONF_CAIRO
        cairo_translate(gl, x, floor_y);
        cairo_scale(gl, scale, scale);
        cairo_save(gl);
        cairo_scale(gl, 1., .16);
        drawToyCircle(gl, 0., 0., 32. - bob, colors.toy_shadow);
        cairo_restore(gl);
        cairo_translate(gl, 0., -bob);
#else
        gl.translate(x, floor_y);
        gl.scale(scale, scale);
        gl.save();
        gl.scale(1., .16);
        drawToyCircle(gl, 0., 0., 32. - bob, colors.toy_shadow);
        gl.restore();
        gl.translate(0., -bob);
#endif
        drawWindupRobot(gl, angle, phase, colors);
    }
};

// Keep just the newest request. Rendering and presentation never hold the
// request lock, and only the page destructor joins the thread.
struct WgtPageAnim::RobotWorker {
    struct Frame {
        RobotPose pose;
        Res::Colors colors;

        bool paint(ExImage* image) const
        {
            const ExRect rc = pose.bounds();
            ExCanvas canvas;
            if (!canvas.init(rc.w, rc.h, {image->bits, image->getBitsSize(), image->bpl})) return false;
            const ExRegion clip(ExBox(0, 0, rc.w, rc.h));
            bool ok = false;
            {
#if CONF_CAIRO
                if (!canvas.prepare<AppGl>()) return false;
                AppGl& gl = canvas.gc<AppGl>();
                if (!gl.saveDraw()) return false;
                cairo_identity_matrix(gl);
#else
                if (!canvas.isReady()) return false;
                ExglCtx& gl = canvas.gc();
                if (!gl.saveDraw()) return false;
                gl.identityMatrix();
#endif
                gl.clip(&clip);
#if CONF_CAIRO
                cairo_set_operator(gl, CAIRO_OPERATOR_CLEAR);
                cairo_paint(gl);
                cairo_set_operator(gl, CAIRO_OPERATOR_OVER);
                cairo_set_antialias(gl, CAIRO_ANTIALIAS_GRAY);
                cairo_translate(gl, -rc.x, -rc.y);
#else
                gl.setOperator(ExglOperator::Clear);
                gl.paint();
                gl.setOperator(ExglOperator::Over);
                gl.setAntialias(ExglAntialias::Gray);
                gl.translate(-rc.x, -rc.y);
#endif
                pose.draw(gl, colors);
#if CONF_CAIRO
                ok = cairo_status(gl) == CAIRO_STATUS_SUCCESS;
#else
                ok = gl.status() == ExglStatus::Ok;
#endif
                gl.restoreDraw();
            }
            return ok;
        }
    };

    std::mutex mutex;
    std::condition_variable wake;
    bool stopping = false;
    std::optional<Frame> next;
    uint64 revision = 0;
    ExRect ready{0};
    std::thread thread;

    explicit RobotWorker(const ExSurface::Producer& producer)
        : thread([this, producer] {
            std::unique_lock lock(mutex);
            for (;;) {
                wake.wait(lock, [this] { return stopping || next.has_value(); });
                if (stopping) {
                    return;
                }
                const uint64 requestId = revision;
                const Frame frame = *next;
                next.reset();
                lock.unlock();
                const ExRect rc = frame.pose.bounds();
                const bool ok = producer.publish(rc.w, rc.h, [&frame](ExImage* image) {
                    return frame.paint(image);
                });
                lock.lock();
                // A replacement or cancellation can arrive while painting.
                if (ok && requestId == revision) {
                    ready = rc;
                }
            }
        }) {}

    ~RobotWorker() noexcept
    {
        {
            std::lock_guard lock(mutex);
            stopping = true;
        }
        wake.notify_one();
        thread.join();
    }

    void request(const std::optional<Frame>& frame)
    {
        {
            std::lock_guard lock(mutex);
            ++revision;
            next = frame;
            ready.init0();
        }
        if (frame) wake.notify_one();
    }

    bool take(ExRect& rc)
    {
        std::lock_guard lock(mutex);
        rc = ready;
        ready.init0();
        return rc.valid();
    }
};

WgtPageAnim::WgtPageAnim(WndMain& window) noexcept : ExWidget(), mainWindow(window)
    , phase(0), step(6), running(false), paused(false) {}

WgtPageAnim::~WgtPageAnim() noexcept = default;

void WgtPageAnim::prepareFrame()
{
    if (!worker) return;
    if (running && RobotPose::scaleFor(stage.area) > 0.) {
        worker->request(RobotWorker::Frame{RobotPose(stage.area, (phase + step) % 360), res.c});
    } else {
        worker->request(std::nullopt);
    }
}

/**
 * @brief 애니메이션 페이지의 상태 문구 또는 로봇 무대를 그린다.
 *
 * 페이지 콜백은 제목과 속도를 표시한다. 무대 콜백은 크기에 맞춰 로봇을 축소하거나 확대하고, 위상에
 * 따른 가로 이동과 높이를 무대 좌표에 반영한다.
 *
 * @param canvas 페이지와 무대를 그릴 캔버스.
 * @param wgtres 현재 그리기 대상인 페이지 또는 무대 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtPageAnim::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    if (wgtres != this && wgtres != &stage) return;
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    try {

        if (wgtres == this) {
            const ExglRect body(pageBody(gl, wgtres, res.s.animation_heading));

            char line[128];
            ExglRect rc(body);
            rc.h = 24.;
            (void)snprintf(&line[0], sizeof(line), res.s.animation_status_fmt,
                           (running ? res.s.animation_running : res.s.animation_paused), step);
            drawText(gl, &line[0], rc, 16., res.c.fg_dim, ExglText::Left | ExglText::VCenter);
        } else {
            const ExglRect rc(wgtres->calcRect());

            // The stage still covers the background when the figure cannot fit.
            drawPane(gl, rc, 6., res.c.toy_stage, res.c.line);
            const RobotPose pose(stage.area, phase);
            if (pose.scale <= 0.) {
                return gl.restoreDraw();
            }
            const auto& floorColor = res.c.toy_floor;
#if CONF_CAIRO
            cairo_translate(gl, rc.x, rc.y);
            cairo_set_source_rgba(gl, floorColor.r, floorColor.g, floorColor.b, floorColor.a);
            cairo_set_line_width(gl, 1.);
            cairo_move_to(gl, 12., pose.floor_y);
            cairo_line_to(gl, rc.w - 12., pose.floor_y);
            cairo_stroke(gl);
#else
            gl.translate(rc.x, rc.y);
            gl.setSourceRgba(floorColor.r, floorColor.g, floorColor.b, floorColor.a);
            gl.setLineWidth(1.);
            gl.moveTo(12., pose.floor_y);
            gl.lineTo(rc.w - 12., pose.floor_y);
            gl.stroke();
#endif

            // First paint, resized or paused captures and missed frames use
            // the same pose without waiting for the worker.
            if (!robot.isFlagVisible()) {
                pose.draw(gl, res.c);
            }
        }
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

/**
 * @brief 애니메이션 무대와 재생 조작 버튼을 배치한다.
 *
 * 제목과 상태 문구의 공간을 남긴 뒤 본문에 무대를 두고, 아래쪽에 같은 너비의 재생·감속·가속 버튼을
 * 배치한다.
 *
 * @param widget 레이아웃을 요청한 위젯.
 * @param[in,out] cbinfo 레이아웃 콜백 정보. 처리 후 Ex_LayoutDone으로 표시한다.
 * @return 다른 레이아웃 리스너가 계속 처리할 수 있도록 Ex_Continue.
 */
uint32 WgtPageAnim::onLayout(ExWidget* widget, ExCbInfo* cbinfo)
{
    if (widget == this) {
        ExRect ar(0, 0, area.w, area.h);
        ar.inset(20, 20);
        ar.offset(0, 34, 0, 0);

        ExRect rc;
        const int32 bh = 46;
        const int32 stage_h = (ar.h - (bh + 12 + 34));
        (void)stage.layout(rc.set(ar.x, ar.y + 34, ar.w, stage_h));
        setPaneOpaque(stage, 6, res.c.toy_stage);
        robot.setVisible(false);
        prepareFrame();

        const int32 by = (ar.y + ar.h) - bh;
        const int32 bw = ((ar.w - (2 * 12)) / 3);
        (void)btn_run.layout(rc.set(ar.x, by, bw, bh));
        (void)btn_slower.layout(rc.set(ar.x + (bw + 12), by, bw, bh));
        (void)btn_faster.layout(rc.set(ar.x + ((bw + 12) * 2), by, bw, bh));
    }
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

// Each start or speed change anchors the new timeline at the displayed pose.
void WgtPageAnim::updateMotion()
{
    frame = 0;
    mainWindow.setMotion(phase, running ? step : 0);
    prepareFrame();
    btn_run.setText(running ? res.s.animation_stop : res.s.animation_start);
    (void)damage();
}

void WgtPageAnim::applyMotion(uint64 tick, int32 nextPhase)
{
    // The worker predicted only the very next frame. If the GUI missed
    // one or more samples, draw the current pose on the stage immediately.
    const bool predicted = tick == frame + 1U;
    frame = tick;
    phase = nextPhase;
    if (RobotPose::scaleFor(stage.area) <= 0.) return;

    ExRect rc;
    if (predicted && worker && worker->take(rc) && robot.present()) {
        if (!robot.isFlagVisible()) {
            (void)stage.damage(); // erase the previously drawn fallback pose
        }
        if (robot.area != rc) {
            (void)robot.layout(rc);
        }
        robot.setVisible(true);
    } else {
        robot.setVisible(false);
        (void)stage.damage();
    }
    prepareFrame();
}

/**
 * @brief 로봇 재생 여부와 위상 증가량을 조절한다.
 *
 * 클릭에서 재생을 전환하거나 속도 단계를 1도에서 30도 사이에서 조절한다. 속도를 바꾸면 상태 문구가
 * 표시되는 페이지도 갱신한다.
 *
 * @param widget 재생·감속·가속 중 활성화한 버튼.
 * @param cbinfo 활성화 단계를 담은 호출 정보.
 * @return 다른 리스너가 입력을 계속 처리할 수 있도록 Ex_Continue.
 */
uint32 WgtPageAnim::onActivate(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtPageAnim::onActivate", widget, *cbinfo);
    if (cbinfo->type != Ex_CbActivate) {
        return Ex_Continue;
    }
    if (widget == &btn_run) {
        paused = running;
        setRunning(true);
    } else if (widget == &btn_slower || widget == &btn_faster) {
        const int32 speed = std::clamp(step + (widget == &btn_slower ? -2 : 2), 1, 30);
        if (step != speed) {
            step = speed;
            updateMotion();
        }
    }
    return Ex_Continue;
}

/**
 * @brief 페이지 표시 여부와 사용자의 일시정지 설정에 맞춰 애니메이션을 조정한다.
 *
 * 실행 상태가 바뀌면 50ms 주기의 애니메이션을 시작하거나 중지한다. 현재 상태가 표시되도록 버튼 문구와
 * 페이지를 갱신한다.
 *
 * @param run 애니메이션 실행을 요청하면 true. 일시정지가 해제된 상태에서만 실행된다.
 */
void WgtPageAnim::setRunning(const bool run)
{
    const bool should_run = (run && !paused);
    if (running == should_run) {
        return;
    }
    running = should_run;
    if (running && !worker) {
        try {
            worker = std::make_unique<RobotWorker>(robot.producer());
        } catch (const std::system_error&) {
            // Draw directly until the next start if a thread is unavailable.
        }
    }
    updateMotion();
}

/**
 * @brief 재생 조작 버튼의 라벨을 현재 언어로 바꾼다.
 *
 * 재생 상태에 맞춰 시작 또는 정지 문구를 선택하며 속도 조작 버튼과 본문도 현재 언어로 다시
 * 표시한다.
 */
void WgtPageAnim::refreshStrings()
{
    robot.setVisible(false);
    prepareFrame();
    btn_run.setText(running ? res.s.animation_stop : res.s.animation_start);
    btn_slower.setText(res.s.animation_slower);
    btn_faster.setText(res.s.animation_faster);
    (void)damage();
}

/**
 * @brief 애니메이션 페이지와 무대, 조작 버튼을 초기화한다.
 *
 * 무대를 독립 그리기 대상으로 연결하고 버튼의 활성화를 등록한다.
 */
bool WgtPageAnim::init()
{
    (void)ExWidget::init(&mainWindow, "PageAnim", nullptr);

    drawFunc = ExDrawFunc(this, &WgtPageAnim::onDraw);
    if (!tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtPageAnim::onLayout), Ex_CbLayout)) return false;

    (void)stage.init(this, "stage", nullptr);
    stage.drawFunc = ExDrawFunc(this, &WgtPageAnim::onDraw);
    (void)robot.init(&stage, "robot");
    robot.setVisible(false);

    (void)btn_run.init(this, "btn_run", res.s.animation_start, 0);
    (void)btn_slower.init(this, "btn_slower", res.s.animation_slower, 0);
    (void)btn_faster.init(this, "btn_faster", res.s.animation_faster, 0);

    const ExCallback activate(this, &WgtPageAnim::onActivate);
    for (WgtButton* button : { &btn_run, &btn_slower, &btn_faster }) {
        if (!button->tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
    }

    return true;
}

// WgtPageAbout
//

static constexpr int32 about_margin = 20;
static constexpr int32 about_body_top = 54;
static constexpr int32 about_button_height = 46;
static constexpr int32 about_image_gap = 10;

/**
 * @brief 정보 페이지에서 이미지를 움직일 수 있는 범위를 계산한다.
 *
 * 제목과 하단 버튼, 좌우 여백을 제외한 사각형을 만들고 윈도우가 작으면 너비와 높이를 각각 0까지 줄인다.
 *
 * @return 정보 페이지에 상대적인 이미지 이동 영역.
 */
ExRect WgtPageAbout::imageBounds() const noexcept
{
    const int32 bottom = area.h - (about_margin + about_button_height + about_image_gap);
    return ExRect(about_margin, about_body_top,
                  std::max(0, area.w - 2 * about_margin), std::max(0, bottom - about_body_top));
}

/**
 * @brief 이미지 비율과 드래그 위치를 유지하며 캔버스에 배치한다.
 *
 * 이미지를 원본 크기 이하에서 양쪽 이동 여백이 남도록 축소한다. 이전 위치 비율로 원점을 계산하며
 * 이미지나 유효한 범위가 없으면 위젯을 숨긴다.
 */
void WgtPageAbout::layoutImage()
{
    const ExRect bounds = imageBounds();
    const ExImage& logo = res.i.logo;
    if ((logo.bits == nullptr) || (logo.width <= 0) || (logo.height <= 0) || bounds.empty()) {
        image.setVisible(false);
        return;
    }

    // Leave room to move on both axes, including in the smallest window.
    const float64 scale = std::min({1., .8 * bounds.w / logo.width, .8 * bounds.h / logo.height});
    const int32 width = std::max(1, static_cast<int32>(logo.width * scale));
    const int32 height = std::max(1, static_cast<int32>(logo.height * scale));
    const int32 x = bounds.x + static_cast<int32>(std::lround((bounds.w - width) * image_x_fraction));
    const int32 y = bounds.y + static_cast<int32>(std::lround((bounds.h - height) * image_y_fraction));
    ExRect rect(x, y, width, height);
    (void)image.layout(rect);
    image.setVisible(true);
}

/**
 * @brief 이미지가 본문을 벗어나지 않도록 드래그 위치를 적용한다.
 *
 * 윈도우 좌표를 페이지 좌표로 바꾼 뒤 잡은 오프셋을 빼고 이동 범위로 제한한다. 위치가 바뀌면 배치
 * 비율도 갱신해 다음 윈도우 크기 변경에 보존한다.
 *
 * @param pointer 윈도우 좌표로 표현한 현재 포인터 위치.
 */
void WgtPageAbout::moveImage(const ExPoint& pointer)
{
    const ExRect bounds = imageBounds();
    const ExRect page = calcRect();
    const int32 span_x = bounds.w - image.area.w;
    const int32 span_y = bounds.h - image.area.h;
    const int64 x = static_cast<int64>(pointer.x) - page.x - image_grab.x;
    const int64 y = static_cast<int64>(pointer.y) - page.y - image_grab.y;
    const ExPoint position(static_cast<int32>(std::clamp<int64>(x, bounds.x, bounds.x + span_x)),
                           static_cast<int32>(std::clamp<int64>(y, bounds.y, bounds.y + span_y)));
    if (position == image.area.u.pt) {
        return;
    }
    if (span_x > 0) {
        image_x_fraction = static_cast<float64>(position.x - bounds.x) / span_x;
    }
    if (span_y > 0) {
        image_y_fraction = static_cast<float64>(position.y - bounds.y) / span_y;
    }
    image.setPos(position);
}

/**
 * @brief 정보 이미지가 사용 중인 포인터 캡처를 정리한다.
 *
 * 이미지가 현재 캡처 대상이면 해제한다. 같은 이미지가 누름 상태이면 반복 타이머와 누름 대상 및
 * 플래그도 초기화한다.
 */
void WgtPageAbout::cancelImageDrag()
{
    ExWindow* const window = getWindow();
    if ((window == nullptr) || (window->getCapture() != &image)) {
        return;
    }
    window->setCapture(nullptr);
    if (window->getPressed() == &image) {
        ExApp::but_timer.stop();
        window->setPressed(nullptr);
        (void)image.setFlags(Ex_ButPressed, Ex_BitFalse);
    }
}

/**
 * @brief 정보 이미지의 누름, 이동, 놓기로 드래그를 처리한다.
 *
 * 누른 좌표를 이미지에 상대적인 오프셋으로 저장하고 포인터를 캡처한다. 캡처 중 유효한 이동을
 * 이미지에 반영하며 놓을 때 캡처를 해제한다.
 *
 * @param widget 포인터 입력을 받은 이미지 위젯.
 * @param cbinfo 포인터 이벤트 종류, 좌표, 취소 플래그를 담은 호출 정보.
 * @return 다른 리스너가 입력을 계속 처리할 수 있도록 Ex_Continue.
 */
uint32 WgtPageAbout::onImagePointer(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtPageAbout::onImagePointer", widget, *cbinfo);
    ExWindow* const window = getWindow();
    if (window == nullptr) {
        return Ex_Continue;
    }
    if (cbinfo->type == Ex_CbButPress) {
        const ExRect rect = widget->calcRect();
        image_grab.set(cbinfo->exmsg->pt.x - rect.x, cbinfo->exmsg->pt.y - rect.y);
        window->setCapture(widget);
    } else if ((window->getCapture() == widget) &&
               ((cbinfo->type == Ex_CbPtrMove) || (cbinfo->type == Ex_CbButRelease))) {
        if (widget->isVisible() && ((cbinfo->exmsg->flag & PTR_CANCELLED) == 0U)) {
            moveImage(cbinfo->exmsg->pt);
        }
        if (cbinfo->type == Ex_CbButRelease) {
            window->setCapture(nullptr);
        }
    }
    return Ex_Continue;
}

/**
 * @brief 정보 페이지의 배경 이미지와 실행 환경을 표시한다.
 *
 * 현재 이미지 사각형으로 추가 클립을 지정하고 알파 합성한 뒤 빌드 정보, 화면, 터치 범위, 리소스
 * 위치, 명령 경로를 그 위에 그린다.
 *
 * @param canvas 정보 페이지를 그릴 캔버스.
 * @param wgtres 페이지의 좌표를 제공하는 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtPageAbout::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    if (wgtres != this) return;
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    try {

        const ExglRect body(pageBody(gl, wgtres, res.s.about_heading));

        // Draw the image here so the hit area can move without covering the report text.
        if (image.isFlagVisible() && (res.i.logo.bits != nullptr)) {
            const ExRect rect = image.calcRect();
#if CONF_CAIRO
            cairo_save(gl);
            cairo_rectangle(gl, rect.x, rect.y, rect.w, rect.h);
            cairo_clip(gl);
            cairo_translate(gl, rect.x, rect.y);
            cairo_scale(gl, static_cast<float64>(rect.w) / res.i.logo.width,
                        static_cast<float64>(rect.h) / res.i.logo.height);
            cairo_set_source_surface(gl, AppGl::surface(res.i.logo).get(), 0., 0.);
            cairo_paint_with_alpha(gl, res.c.image_alpha);
            cairo_restore(gl);
#else
            gl.save();
            gl.rectangle(rect.x, rect.y, rect.w, rect.h);
            gl.clip();
            gl.translate(rect.x, rect.y);
            gl.scale(static_cast<float64>(rect.w) / res.i.logo.width,
                     static_cast<float64>(rect.h) / res.i.logo.height);
            gl.setSourceSurface(&res.i.logo, 0., 0.);
            gl.paintWithAlpha(res.c.image_alpha);
            gl.restore();
#endif
        }

        char line[640];
        ExglRect rc(body);
        rc.h = 22.;

        drawText(gl, res.s.build, rc, 16., res.c.fg, ExglText::Left | ExglText::VCenter);

        rc.y += 26.;
        (void)snprintf(&line[0], sizeof(line), res.s.about_display_fmt,
                       env.fb0_w, env.fb0_h, env.fb0_bpp, env.fb0_bpl);
        drawText(gl, &line[0], rc, 15., res.c.fg_dim, ExglText::Left | ExglText::VCenter);

        rc.y += 26.;
        (void)snprintf(&line[0], sizeof(line), res.s.about_touch_fmt,
                       env.abs_x_min, env.abs_x_max, env.abs_y_min, env.abs_y_max,
                       env.tch_rotate);
        drawText(gl, &line[0], rc, 15., res.c.fg_dim, ExglText::Left | ExglText::VCenter);

        rc.y += 26.;
        (void)snprintf(&line[0], sizeof(line), res.s.about_resource_fmt,
                       ((res.path[0] != '\0') ? &res.path[0] : res.s.about_resource_missing));
        drawText(gl, &line[0], rc, 15., res.c.fg_dim, ExglText::Left | ExglText::VCenter);

        rc.y += 26.;
        (void)snprintf(&line[0], sizeof(line), res.s.about_fifo_fmt, APP_CMDPATH);
        drawText(gl, &line[0], rc, 15., res.c.fg_dim, ExglText::Left | ExglText::VCenter);
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

/**
 * @brief 정보 페이지 이미지와 하단 버튼을 다시 배치한다.
 *
 * 진행 중인 이미지 드래그를 정리한 뒤 저장된 상대 위치로 이미지를 옮긴다. 팝업과 종료 버튼은 본문
 * 안쪽 아래에 배치한다.
 *
 * @param widget 레이아웃을 요청한 위젯.
 * @param[in,out] cbinfo 레이아웃 콜백 정보. 처리 후 Ex_LayoutDone으로 표시한다.
 * @return 다른 레이아웃 리스너가 계속 처리할 수 있도록 Ex_Continue.
 */
uint32 WgtPageAbout::onLayout(ExWidget* widget, ExCbInfo* cbinfo)
{
    if (widget == this) {
        cancelImageDrag();
        layoutImage();
        ExRect ar(0, 0, area.w, area.h);
        ar.inset(about_margin, about_margin);

        ExRect rc;
        const int32 bw = 150;
        const int32 bh = about_button_height;
        const int32 by = (ar.y + ar.h) - bh;
        (void)btn_popup.layout(rc.set(ar.x, by, bw, bh));
        (void)btn_quit.layout(rc.set(ar.x + (bw + 12), by, bw, bh));
    }
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

/**
 * @brief 정보 페이지에서 메시지 팝업 또는 종료 확인을 요청한다.
 *
 * 버튼의 최종 활성화 단계에서 동작을 확인하고, 알맞은 팝업 ID를 담은 WM_APP_SHOW 동작을 윈도우로
 * 전달한다.
 *
 * @param widget 활성화한 팝업 또는 종료 버튼.
 * @param cbinfo 활성화 단계와 입력 출처를 포함한 호출 정보.
 * @return 처리 후 다른 리스너를 위해 Ex_Continue.
 */
uint32 WgtPageAbout::onActivate(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtPageAbout::onActivate", widget, *cbinfo);
    if (cbinfo->type != Ex_CbActivate) {
        return Ex_Continue;
    }
    if (widget == &btn_popup) {
        SendWidgetAction(widget, cbinfo, WM_APP_SHOW, POPUP_MODAL_DEMO);
    } else if (widget == &btn_quit) {
        SendWidgetAction(widget, cbinfo, WM_APP_SHOW, POPUP_QUIT_ASK);
    } else {
        // not ours
    }
    return Ex_Continue;
}

/**
 * @brief 정보 페이지의 버튼 라벨과 안내를 현재 언어로 표시한다.
 *
 * 팝업 및 종료 버튼에 새 문자열을 지정하고 실행 환경 보고서가 다시 그려지도록 페이지 갱신을
 * 요청한다.
 */
void WgtPageAbout::refreshStrings()
{
    btn_popup.setText(res.s.about_modal);
    btn_quit.setText(res.s.quit);
    (void)damage();
}

/**
 * @brief 정보 페이지와 이미지 입력 대상, 팝업 조작을 초기화한다.
 *
 * 이미지 위젯에는 포인터 이벤트 콜백을 연결하고 실제 이미지는 페이지 자체에서 그린다. 하단의 팝업과
 * 종료 버튼에 활성화 콜백을 연결한다.
 *
 * @param parent 페이지를 붙일 부모 위젯.
 */
bool WgtPageAbout::init(ExWidget* const parent)
{
    (void)ExWidget::init(parent, "PageAbout", nullptr);

    drawFunc = ExDrawFunc(this, &WgtPageAbout::onDraw);
    if (!tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtPageAbout::onLayout), Ex_CbLayout)) return false;

    (void)image.init(this, "about_image", nullptr);
    image.drawFunc = ExDrawFunc();
    (void)image.setFlags(Ex_AutoHighlight); // pointer hit area, outside the keyboard focus ring
    if (!image.tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtPageAbout::onImagePointer), Ex_CbActivate)) return false;

    (void)btn_popup.init(this, "btn_popup", res.s.about_modal, 0);
    (void)btn_quit.init(this, "btn_quit", res.s.quit, static_cast<int32>(CMD_QUIT));

    if (!btn_popup.tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtPageAbout::onActivate), Ex_CbActivate)) return false;
    if (!btn_quit.tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtPageAbout::onActivate), Ex_CbActivate)) return false;
    return true;
}

} // namespace demo2
