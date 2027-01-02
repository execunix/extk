/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../osal/osal.h"
#include "wndmain.h"
#include <exlayout.h>
#include "drawing.h"
#include "wgtlist.h"
#include "../message.h"
#include "../watch.h"
#include "../appdemo2.h"
#include "../env.h"
#include "../res.h"
#include <algorithm>
#include <time.h>
#include <utility>
#include <cstdio>
#include "../lcdout.h"

namespace demo2 {

static constexpr const char* Res::Strings::*page_labels[WndMain::page_count] = {
    &Res::Strings::menu_widgets,
    &Res::Strings::menu_animation,
    &Res::Strings::menu_about,
};

// Geometry of the frame, in pixels of the unrotated screen.
static constexpr int32 title_h = 44;
static constexpr int32 status_h = 30;
static constexpr int32 nav_w = 150;
static constexpr int32 gap = 8;

/**
 * @brief 윈도우 배경과 제목·상태 바를 같은 그리기 콜백에서 처리한다.
 * @details 대상 위젯에 맞게 스킨 색상을 사용한다. 제목 바에는 제목과 시각을
 * 배치하고, 상태 바에는 상태 문구와 갱신 통계가 겹치지 않도록 클립을 적용한다.
 * @param[in,out] canvas 결과를 그릴 윈도우 캔버스.
 * @param[in] wgtres 윈도우, 제목 바 또는 상태 바 위젯.
 * @param[in] damage 다시 그릴 영역.
 */
void WndMain::onDrawBkgd(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    if (wgtres != this && wgtres != &wgtTitle && wgtres != &wgtStatus) return;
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
        const ExglRect rc(wgtres->calcRect());

        if (wgtres == this) {
#if CONF_CAIRO
            cairo_set_source_rgba(gl, res.c.bg.r, res.c.bg.g, res.c.bg.b, res.c.bg.a);
            cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(rc, res.c.bg);
#endif
        } else if (wgtres == &wgtTitle) {
            drawPane(gl, rc, 0., res.c.bar, res.c.line);

            ExglRect tr(rc);
            tr.x += 16.;
            tr.w -= 32.;
            drawText(gl, res.s.title, tr, 22., res.c.fg,
                     ExglText::Left | ExglText::VCenter, true);
            drawText(gl, clock_text.data(), tr, 20., res.c.accent,
                     ExglText::Right | ExglText::VCenter);
        } else {
            drawPane(gl, rc, 0., res.c.bar, res.c.line);

            ExglRect sr(rc);
            sr.x += 16.;
            sr.w -= 32.;
#if CONF_CAIRO
            cairo_save(gl);
            cairo_rectangle(gl, sr.x, sr.y, sr.w - 152., sr.h);
            cairo_clip(gl);
#else
            gl.save();
            gl.rectangle(sr.x, sr.y, sr.w - 152., sr.h);
            gl.clip();
#endif
            try {
                drawText(gl, &status_text[0], sr, 14., res.c.fg_dim,
                         ExglText::Left | ExglText::VCenter);
            } catch (...) {
#if CONF_CAIRO
                cairo_restore(gl);
#else
                gl.restore();
#endif
                throw;
            }
#if CONF_CAIRO
            cairo_restore(gl);
#else
            gl.restore();
#endif

            char line[96];
            (void)snprintf(&line[0], sizeof(line), res.s.status_performance_fmt,
                           env.flush_count, env.gui_tick / 1000000UL);
            drawText(gl, &line[0], sr, 14., res.c.fg_dim,
                     ExglText::Right | ExglText::VCenter);
        }
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

/**
 * @brief 윈도우의 현재 크기에 맞춰 주요 자식 위젯의 배치를 정한다.
 * @details 세 페이지에 같은 본문 영역을 미리 배치한다. 모달 위젯은 윈도우 전체를
 * 차지하며 각각의 레이아웃 콜백에서 패널과 버튼 위치를 정한다.
 * @param[in] widget 레이아웃을 요청한 위젯.
 * @param[in,out] cbinfo 배치 완료 상태를 기록할 콜백 정보.
 * @return 다음 레이아웃 리스너를 허용하는 `Ex_Continue`.
 */
uint32 WndMain::onLayout(ExWidget* widget, ExCbInfo* cbinfo)
{
    ExRect rc;

    if (widget == this) {
        dprint("%s(%s) %d,%d-%dx%d\n", _func_, widget->getName(),
               area.x, area.y, area.w, area.h);

        const int32 body_y = title_h + gap;
        const int32 body_h = (area.h - status_h) - (body_y + gap);

        (void)wgtTitle.layout(rc.set(0, 0, area.w, title_h));
        (void)wgtStatus.layout(rc.set(0, area.h - status_h, area.w, status_h));
        (void)menu.layout(rc.set(gap, body_y, nav_w, body_h));

        // Every page gets the same box, even the hidden ones, so that a page
        // is ready to be shown without a new layout pass.
        ExRect content((gap + nav_w) + gap, body_y,
                       ((area.w - nav_w) - (gap * 3)), body_h);
        ExStackLayout stack;
        for (auto* page : pages) {
            stack.addWidget(page);
        }
        stack.apply(content);
        setPaneOpaque(wgtTitle, 0, res.c.bar);
        setPaneOpaque(wgtStatus, 0, res.c.bar);
        setPaneOpaque(menu, 8, res.c.pane);
        for (auto* page : pages) {
            setPaneOpaque(*page, 8, res.c.pane);
        }

        // The modal panels and their scrims blend with the scene below.
        (void)popup.layout(rc.set(0, 0, area.w, area.h));
        (void)listPopup.layout(rc.set(0, 0, area.w, area.h));
        (void)userList.layout(rc.set(0, 0, area.w, area.h));
        (void)userEdit.layout(rc.set(0, 0, area.w, area.h));
        (void)settings.layout(rc.set(0, 0, area.w, area.h));
    } else {
        // the menu and the pages lay out their own children
    }
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

/**
 * @brief 메인 윈도우를 파괴할 때 애니메이션과 입력 필터를 정리한다.
 * @details 시계와 로봇의 갱신을 멈추고 커서 표시 및
 * 임시 입력 필터의 등록을 해제한다.
 * @param[in] widget 파괴 알림을 보낸 위젯.
 * @param[in] cbinfo 위젯 파괴 단계의 콜백 정보.
 * @return 다음 파괴 리스너를 허용하는 `Ex_Continue`.
 */
uint32 WndMain::onDestroyed(ExWidget* widget, ExCbInfo* /*cbinfo*/)
{
    dprint("%s(%s)\n", _func_, widget->getName());
    if (widget == this) {
        stopDisplay();
        gWatchGui.inputMethod.close();
        cursorFeedback.fini();
        pageWidgets.stopInputFilter();
        pageAnim.setRunning(false);
    }
    return Ex_Continue;
}

static constexpr uint64 robotInterval = 50U;
static constexpr uint64 pointerInterval = 33U;
static constexpr uint64 pointerHold = 650U;
static constexpr uint64 pointerFade = 350U;

WndMain::ClockText WndMain::readClock()
{
    ClockText text{};
    const time_t now = time(nullptr);
    struct tm local{};
    if (now != static_cast<time_t>(-1) && localtime_r(&now, &local) != nullptr) {
        (void)strftime(text.data(), text.size(), "%H:%M:%S", &local);
    }
    return text;
}

WndMain::~WndMain() noexcept
{
    stopDisplay();
}

void WndMain::stopDisplay() noexcept
{
    if (!displayWatch) return;
    // Wait out a running MainThread callback before invalidating its data.
    const auto lock = displayWatch->guard();
    displayTimer.fini();
    displayWatch = nullptr;
    displayWindow = None;
    displaySession = 0;
    framePending = presenting = false;
    robotDue = pointerDue = 0;
    latest = {};
}

void WndMain::setMotion(int32 phase, int32 step)
{
    if (!displayWatch) return;
    const auto lock = displayWatch->guard();
    latest.tick = 0; // invalidate even a frame already announced to the GUI
    robotOrigin = phase;
    robotStep = step;
    robotStart = ExGetTickCount() / 1000U;
    robotDue = step ? robotStart + robotInterval : 0;
    if (step) displayTimer.start(1U);
}

void WndMain::setPointer(bool visible)
{
    if (!displayWatch) return;
    const auto lock = displayWatch->guard();
    if (!visible) {
        latest.opacity = -1.;
        pointerDue = 0;
        return;
    }
    lastPointer = ExGetTickCount() / 1000U;
    // A late fade or hide must never cover the new pointer.
    if (latest.opacity >= 0.) latest.opacity = 1.;
    if (!pointerDue) {
        pointerDue = lastPointer + 1U;
        displayTimer.start(1U);
    }
}

// Main thread. Sample all due values together, arm the earliest next
// deadline and send at most one notification per window at a time.
uint32 WndMain::onDisplay(ExTimer* timer, ExCbInfo*)
{
    if (!displayWindow) return Ex_Break;
    const uint64 now = ExGetTickCount() / 1000U;
    if (now >= clockDue) {
        latest.clock = readClock();
        clockDue += ((now - clockDue) / 1000U + 1U) * 1000U;
    }
    uint64 next = clockDue;
    if (robotDue) {
        if (now >= robotDue) {
            latest.tick = (now - robotStart) / robotInterval;
            const int32 delta = static_cast<int32>(latest.tick % 360U) * robotStep;
            latest.phase = (robotOrigin + delta) % 360;
            robotDue = robotStart + (latest.tick + 1U) * robotInterval;
        }
        next = std::min(next, robotDue);
    }
    if (pointerDue) {
        if (now >= pointerDue) {
            const uint64 age = now - lastPointer;
            const uint64 end = pointerHold + pointerFade;
            if (age >= end) {
                latest.opacity = 0.;
                pointerDue = 0;
            } else {
                latest.opacity = age <= pointerHold ? 1. : static_cast<float64>(end - age) / pointerFade;
                pointerDue = now + std::min(pointerInterval, end - age);
            }
        }
        if (pointerDue) next = std::min(next, pointerDue);
    }
    if (!framePending && !presenting && !latest.empty()) {
#ifdef WIN32
        framePending = PostMessageW(displayWindow, WM_APP_FRAME, displaySession, 0) != FALSE;
#else
        framePending = gWatchGui.postFrame(displaySession);
#endif
        if (!framePending) next = now + 1U;
    }
    const uint64 current = ExGetTickCount() / 1000U;
    timer->start(current < next ? static_cast<uint32>(next - current) : 1U);
    return Ex_Break;
}

bool WndMain::takeFrame(uint32 id, DisplayFrame& frame)
{
    if (!displayWatch) return false;
    const auto lock = displayWatch->guard();
    if (!framePending || presenting || id != displaySession) return false;
    framePending = false;
    if (latest.empty()) return false;
    frame = std::exchange(latest, DisplayFrame{});
    presenting = true;
    return true;
}

void WndMain::finishFrame()
{
    if (!displayWatch) return;
    const auto lock = displayWatch->guard();
    presenting = false;
    if (!latest.empty()) displayTimer.start(1U); // new sample during flush
}

#ifdef WIN32
// Native moves and resizes run a nested Win32 loop outside ExMainLoop.
uint32 WndMain::onFrame(ExWindow*, ExCbInfo* info)
{
    ExMsg* const em = info->exmsg;
    if (!em || em->message != WM_APP_FRAME) return Ex_Continue;
    em->lResult = 0;
    try {
        if (em->wParam) presentFrame(em->wParam);
    } catch (...) {
        // Do not unwind through the native window procedure.
        gWatchGui.failDispatch();
    }
    return Ex_Break;
}
#endif

void WndMain::presentFrame(uint32 session)
{
    const ExWeakLife alive = lifetime();
    DisplayFrame frame;
    if (alive.expired() || !getHwnd() || !takeFrame(session, frame)) return;
    struct Finish {
        WndMain& window;
        const ExWeakLife& alive;
        ~Finish() { if (!alive.expired()) window.finishFrame(); }
    } finish{*this, alive};
    if (frame.clock[0]) onClock(frame.clock);
    if (frame.tick && !alive.expired()) pageAnim.applyMotion(frame.tick, frame.phase);
    if (frame.opacity >= 0. && !alive.expired()) cursorFeedback.applyOpacity(frame.opacity);
#ifdef WIN32
    if (!alive.expired() && getHwnd() && canvas) (void)flush();
#endif
}

void WndMain::onClock(const ClockText& text)
{
    clock_text = text;
    // Damage only the boxes that really changed instead of the whole bars.
    // damage(box) takes window coordinates and does not set Ex_Damaged, so
    // the draw function still runs but the painter clips it to this box.
    (void)wgtTitle.damage(ExBox(area.w - 200, 0, area.w, title_h));
    (void)wgtStatus.damage(ExBox(area.w - 280, area.h - status_h, area.w, area.h));
}

/**
 * @brief 표시 중인 위젯 순서에서 키보드 포커스를 한 칸 이동한다.
 * @details 위젯을 다시 열거해 현재 후보를 구한다. 목록 끝에서는 반대쪽 끝으로
 * 돌아가며 현재 포커스가 후보에 없으면 이동 방향의 시작점에서 시작한다.
 * @param[in] dir 정방향은 1, 역방향은 -1.
 * @return `giveFocus()`가 돌려준 포커스 위젯. 후보가 없으면 nullptr.
 */
ExWidget* WndMain::moveFocus(const int32 dir)
{
    return ExFocusScope(*this).move(dir);
}

#ifdef WIN32
// Normalize before the recorder so a replay is independent of desktop coordinates
// and of the keyboard state at the time it is played back.
uint32 WndMain::normalizeInput(ExWindow* window, ExCbInfo* cbinfo)
{
    if (!cbinfo->exmsg) {
        return Ex_Continue;
    }
    ExMsg& em = *cbinfo->exmsg;
    if (wheelTarget && wheelTarget != ExDialog::active(*window)) {
        wheelTarget = nullptr;
    }
    switch (em.message) {
    case WM_APP_KEYDOWN:
    case WM_APP_KEYUP:
        em.message = em.message == WM_APP_KEYDOWN ? WM_KEYDOWN : WM_KEYUP;
        break;
    case WM_KEYDOWN:
    case WM_KEYUP:
        em.lParam = (em.lParam & 0x40000000LL) | (GetKeyState(VK_SHIFT) < 0 ? KEY_MOD_SHIFT : 0LL);
        break;
    case WM_MOUSEWHEEL: {
        POINT point{em.pt.x, em.pt.y};
        ExDialog* const modal = ExDialog::active(*window);
        if (!modal || !ScreenToClient(window->getHwnd(), &point)) {
            wheelTarget = nullptr;
            return Ex_Continue;
        }
        const ExPoint client(point.x, point.y);
        if (!((modal == &listPopup && listPopup.containsList(client)) ||
              (modal == &userList && userList.containsList(client)))) {
            wheelTarget = nullptr;
            return Ex_Continue;
        }
        if (modal != wheelTarget) {
            wheelTarget = modal;
            wheelRemainder = 0;
        }
        const int32 delta = wheelRemainder + GET_WHEEL_DELTA_WPARAM(em.wParam);
        wheelRemainder = delta % WHEEL_DELTA;
        if (delta / WHEEL_DELTA == 0) {
            return Ex_Break;
        }
        em.pt = client;
        em.message = WM_APP_LIST_WHEEL;
        em.wParam = 0U;
        em.lParam = -3LL * (delta / WHEEL_DELTA);
        break;
    }
    default:
        break;
    }
    return Ex_Continue;
}
#endif

/**
 * @brief 키보드, 목록 휠, 이름 기반 위젯 명령을 대상에 전달한다.
 * @details 열린 모달을 먼저 확인하고 편집기에는 문자 메시지도 보낸다.
 * 일반 화면에서는 키보드 포커스 순회, 페이지 단축키, 현재 위젯 활성화를 처리한다.
 * @param[in,out] window 메시지가 도착한 윈도우.
 * @param[in,out] cbinfo 처리할 메시지를 담은 필터 콜백 정보.
 * @return 처리한 메시지는 `Ex_Break`, 다음 단계로 넘길 때는 `Ex_Continue`.
 * 모달이나 위젯 명령에 전달한 경우에는 해당 처리기의 값을 반환한다.
 */
uint32 WndMain::onFilter(ExWindow* window, ExCbInfo* cbinfo)
{
    LogViewCallback("WndMain::onFilter", window, *cbinfo);
    ExMsg* const em = cbinfo->exmsg;

    if (em == nullptr) {
        return Ex_Continue;
    }
    auto& input = gWatchGui.inputMethod;
#ifdef WIN32
    LPARAM parameter = em->lParam;
    if (input.filterWin32(em->message, em->wParam, parameter)) {
        em->lResult = 0;
        return Ex_Break;
    }
    em->lParam = parameter;
#endif
    ExDialog* const modal = ExDialog::active(*window);
    if (em->message == WM_APP_WIDGET_COMMAND) {
        return handleWidgetCommand(*em, modal);
    }
    if (em->message == WM_APP_LIST_WHEEL) {
        if (modal != nullptr) {
            (void)modal->onWheel(*em);
        }
        return Ex_Break;
    }
    if (em->message == WM_CHAR) {
        const auto text = input.character(em->wParam);
        // A Space press may already have activated a button and opened a
        // nested editor. Its companion character still belongs to that button.
        ExWidget* const owner = std::exchange(spaceOwner, nullptr);
        if (em->wParam == ' ' && owner != nullptr && owner != getFocused()) {
            return Ex_Break;
        }
        if (em->wParam > 0x7f
#ifdef CONF_X11
            || em->lParam == 1
#endif
        ) {
            if (auto* target = ExTextInputTarget::focused(*window)) {
                if (!text.empty()) (void)target->textInput({ExTextInput::Commit, text});
                return Ex_Break;
            }
        }
        return modal ? modal->onChar(em->wParam) : Ex_Continue;
    }
    if (em->message == WM_KEYDOWN || em->message == WM_KEYUP) {
        ExWidget& root = modal ? static_cast<ExWidget&>(*modal) : *window;
        if (ExFocusScope(root).dispatchKey(*em)) {
            return Ex_Break;
        }
    }
    if (em->message != WM_KEYDOWN) {
        return Ex_Continue;
    }
    const bool shift = (em->lParam & KEY_MOD_SHIFT) != 0LL;
    spaceOwner = em->wParam == VK_SPACE ? getFocused() : nullptr;
    if (modal != nullptr) {
        return modal->onKeyDown(*em, shift);
    }
    switch (em->wParam) {
        case VK_UP:
        case VK_LEFT:
            (void)moveFocus(-1);
            break;
        case VK_DOWN:
        case VK_RIGHT:
            (void)moveFocus(+1);
            break;
        case VK_TAB:
            (void)moveFocus(shift ? -1 : 1);
            break;
        case VK_HOME:
            (void)giveFocus(menu.getPageItem(cur_page));
            break;
        case VK_SPACE:
        case VK_RETURN:
            (void)ExFocusScope(*this).activate(*em);
            break;
        case VK_F1:
            showPage(0);
            break;
        case VK_F2:
            showPage(1);
            break;
        case VK_F3:
            showPage(2);
            break;
        case VK_F4:
            return openPopup(POPUP_LIST);
        case VK_ESCAPE:
            dprint("%s: escape, quit.\n", _func_);
            ExQuitMainLoop();
            break;
        default:
            return Ex_Continue; // let the other filters see it
    }
    return Ex_Break;
}

/**
 * @brief PNG 캡처의 경로를 보관하고 실행 메시지를 발행한다.
 * @details 경로를 문자열로 복사해 명령 입력 버퍼와 수명을 분리한다.
 * 메시지를 큐에 넣을 수 없으면 방금 복사한 경로를 제거한다.
 * @param[in] filename 캡처 이미지를 새로 저장할 파일 경로.
 */
void WndMain::queueCapture(const char* filename)
{
    if (!filename || !*filename) {
        return;
    }
    const uint32 id = ++nextCapture;
    const auto entry = capturePaths.try_emplace(id, filename);
    if (!entry.second) {
        return;
    }
    if (!ExPostMessage(ExMsg(getHwnd(), WM_APP_CAPTURE, id), lifetime())) {
        capturePaths.erase(entry.first);
        std::fprintf(stderr, "capture: cannot queue %s\n", filename);
    }
}

/**
 * @brief 화면 전환, 팝업, 캡처, 종료 메시지를 실행한다.
 * @details 캡처는 요청 식별자로 경로를 찾아 실행한다. 이미 모달이 열려 있으면
 * 별도의 팝업 열기 요청을 소비해 같은 모달 컨트롤에 다시 진입하는 일을 막는다.
 * @param[in] window 핸들러를 호출한 메인 윈도우.
 * @param[in] cbinfo 윈도우 메시지를 담은 핸들러 콜백 정보.
 * @return 처리한 요청은 `Ex_Break`, 처리할 대상이 없으면 `Ex_Continue`.
 */
uint32 WndMain::onHandler(ExWindow* window, ExCbInfo* cbinfo)
{
    LogViewCallback("WndMain::onHandler", window, *cbinfo);
    const ExMsg* const em = cbinfo->exmsg;

    if (em == nullptr) {
        return Ex_Continue;
    }
    if (em->message == WM_APP_CAPTURE) {
        const auto entry = capturePaths.find(em->wParam);
        if (entry != capturePaths.end()) {
            const std::string filename = std::move(entry->second);
            capturePaths.erase(entry);
            if (gLcdOut.capturePng(*this, filename.c_str())) {
                std::printf("capture: saved %s\n", filename.c_str());
                std::fflush(stdout);
            }
        }
        return Ex_Break;
    }
    if (em->message == WM_COMMAND) {
        dprint("%s: WM_COMMAND %u\n", _func_, em->wParam);
        switch (em->wParam) {
            case CMD_QUIT:
                ExQuitMainLoop();
                return Ex_Break;
            case CMD_PAGE_SHOW:
                showPage(static_cast<int32>(em->lParam));
                return Ex_Break;
            default:
                break;
        }
        return Ex_Continue;
    }
    if (em->message == WM_APP_SHOW) {
        return openPopup(em->wParam);
    }
    return Ex_Continue;
}

/**
 * @brief 윈도우의 팝업 요청과 F4 단축키가 공유하는 경로로 모달을 연다.
 * @details 이미 열린 모달이 있으면 새 요청을 소비한다. 팝업에 도달할
 * 입력을 위젯 데모가 가로채지 않도록 임시 필터를 먼저 해제한다.
 * @param[in] popupId 열 팝업의 식별자.
 * @return 처리한 요청은 `Ex_Break`, 알 수 없는 요청은 `Ex_Continue`.
 */
uint32 WndMain::openPopup(const uint32 popupId)
{
    if (ExDialog::active(*this)) {
        return Ex_Break;
    }

    pageWidgets.stopInputFilter();
    switch (popupId) {
        case POPUP_ABOUT:
            (void)popup.askModal(res.s.title, res.s.build, false);
            break;
        case POPUP_MODAL_DEMO:
            (void)popup.askModal(res.s.title, res.s.popup_demo_message, false);
            break;
        case POPUP_QUIT_ASK:
            if (popup.askModal(res.s.quit, res.s.popup_quit_message, true)) {
                ExQuitMainLoop();
            }
            break;
        case POPUP_LIST:
            showListDemo();
            break;
        case POPUP_USER_EDIT:
            showUserList();
            break;
        case POPUP_SETTINGS:
            showSettings();
            break;
        default:
            return Ex_Continue;
    }
    return Ex_Break;
}

/**
 * @brief 지정한 본문 페이지를 표시하고 메뉴 상태를 동기화한다.
 * @details 페이지를 바꿀 때 임시 필터와 정보 이미지 드래그를 끝낸다.
 * 새 페이지에서 이전 포커스를 사용할 수 없으면 해당 메뉴 항목으로 이동한다.
 * 토이 애니메이션에는 현재 페이지의 표시 여부를 전달한다.
 * @param[in] index 표시할 페이지의 0부터 시작하는 인덱스. 범위 밖의 요청은 무시한다.
 */
void WndMain::showPage(const int32 index)
{
    if ((index < 0) || (index >= page_count)) {
        return;
    }
    if (index != cur_page) {
        pageWidgets.stopInputFilter();
        pageAbout.cancelImageDrag();
    }
    cur_page = index;
    for (int32 i = 0; i < page_count; ++i) {
        pages[i]->setVisible(i == index);
    }
    menu.setCurrentPage(index);
    if (!ExDialog::active(*this) && getFocused() && !ExFocusScope::available(*this, getFocused())) {
        (void)giveFocus(menu.getPageItem(index));
    }
    // The animation only runs while its page is on screen.
    pageAnim.setRunning(index == 1);

    setStatus(res.s.*page_labels[index]);
}

/**
 * @brief 현재 언어의 샘플을 사용하는 리스트 모달을 연다.
 * @details 모달을 닫은 뒤 선택한 항목 이름이나 취소 결과를 상태 바에 표시한다.
 */
void WndMain::showListDemo()
{
    const int32 index = listPopup.askModal(res.s.menu_list, res.s.demo_list_items,
                                          res.s.demo_list_count);
    if (index >= 0) {
        char line[192];
        (void)snprintf(&line[0], sizeof(line), res.s.list_selected_fmt, res.s.demo_list_items[index]);
        setStatus(&line[0]);
    } else {
        setStatus(res.s.list_cancelled);
    }
}

/**
 * @brief 사용자 목록의 복사본을 편집하고 확인한 내용만 저장한다.
 * @details 편집을 확인하면 복사본을 환경에 적용하고 INI에 저장한다.
 * 파일 오류 시 이전 목록을 복원한다. 동시 편집 충돌이 발생하면
 * 저장된 최신 목록을 불러오고 결과를 상태 바에 표시한다.
 */
void WndMain::showUserList()
{
    UserProfiles edited = env.users;
    if (!userList.askModal(edited, userEdit)) {
        return;
    }
    env.users.swap(edited);
    const EnvSaveResult result = saveEnv(EnvSaveMode::ConfirmUserList);
    if (result == EnvSaveResult::UserConflict) {
        setStatus(res.s.users_save_conflict);
        return;
    }
    if (result == EnvSaveResult::Error) {
        env.users.swap(edited);
        setStatus(res.s.users_save_failed);
        return;
    }
    char status[sizeof(status_text)];
    (void)snprintf(status, sizeof(status), res.s.users_saved_fmt, env.users.size());
    setStatus(status);
}

/**
 * @brief 모달에서 선택한 스킨과 언어를 저장하고 화면에 적용한다.
 * @details 파일 저장에 성공한 뒤 공용 팔레트와 문구를 교체하고
 * 이미 생성된 페이지의 버튼 문구와 화면을 갱신한다.
 * 저장에 실패하면 환경의 이전 설정을 복원한다.
 */
void WndMain::showSettings()
{
    UiSettings edited = env.ui;
    if (!settings.askModal(edited)) {
        return;
    }
    const UiSettings previous = env.ui;
    env.ui = edited;
    if (saveEnv() != EnvSaveResult::Saved) {
        env.ui = previous;
        setStatus(res.s.settings_save_failed);
        return;
    }

    applyUiSettings(env.ui);
    (void)setTitle(res.s.title);
    if (env.ui.theme != previous.theme) {
        // Recompute the opaque regions with the new palette.
        ExRect bounds(area);
        (void)layout(bounds);
    }
    pageWidgets.refreshStrings();
    pageAnim.refreshStrings();
    pageAbout.refreshStrings();
    setStatus(res.s.settings_saved);
    (void)damage();
}

/**
 * @brief 상태 바의 왼쪽에 표시할 문구를 갱신한다.
 * @details 보관 버퍼 길이 안에서 문구를 복사하고 널 종료한 뒤 상태 바를 갱신한다.
 * @param[in] text 표시할 널 종료 문자열.
 */
void WndMain::setStatus(const char* const text)
{
    (void)exstrncpy(&status_text[0], text, sizeof(status_text) - 1UL);
    status_text[sizeof(status_text) - 1UL] = '\0';
    (void)wgtStatus.damage();
}

/**
 * @brief 메인 윈도우, 캔버스, 자식 위젯과 메시지 처리기를 초기화한다.
 * @details 첫 `WM_CREATE`에서 한 번 배치하고 위젯 페이지의 메뉴에
 * 포커스를 둔다. 첫 시각을 표시한 뒤 메인 스레드의 표시 타이머를 시작한다.
 * @param[in] app 표시 타이머를 실행할 Main Watch.
 * @return 윈도우를 표시하고 초기화를 끝냈으면 0. 윈도우나 캔버스 초기화 실패는 -1.
 */
int32 WndMain::start(WatchApp& app)
{
    dprint("%s() %s\n", _func_, _fileline_);

    if (ExWindow::init(APP_NAME, env.wnd.w, env.wnd.h) != 0U) {
        return -1;
    }

    // The back buffer every widget draws into. LcdOut replaces it on a desktop resize.
    canvas = new ExCanvas;
    if (!canvas->init(env.sm_w, env.sm_h)) {
        return -1;
    }

    drawFunc = ExDrawFunc(this, &WndMain::onDrawBkgd);
    if (!tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WndMain::onLayout), Ex_CbLayout)) return -1;
    if (!tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WndMain::onDestroyed), Ex_CbDestroyed)) return -1;
#ifdef WIN32
    if (!addFilter(frameFilter, 0U) ||
        !tryAddFilterCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::normalizeInput), 0U)) return -1;
#endif
    if (!tryAddFilterCopy(gWatchGui.cbpool, ExCallback(this, &WndMain::onFilter)) ||
        !addHandler(mainHandler)) return -1;

    // frame
    //
    (void)wgtTitle.init(this, "title", nullptr);
    wgtTitle.drawFunc = ExDrawFunc(this, &WndMain::onDrawBkgd);

    // The menu draws itself and lays out its own items; it reports an
    // activated line by message, so the window only sees WM_COMMAND.
    if (!menu.init(this)) return -1;

    (void)wgtStatus.init(this, "status", nullptr);
    wgtStatus.drawFunc = ExDrawFunc(this, &WndMain::onDrawBkgd);

    // content
    //
    if (!pageWidgets.init(this)) return -1;
    if (!pageAnim.init()) return -1;
    if (!pageAbout.init(this)) return -1;
    pages[0] = &pageWidgets;
    pages[1] = &pageAnim;
    pages[2] = &pageAbout;

    // modal dialogs, on top of everything
    //
    if (!popup.init(this)) return -1;
    if (!listPopup.init(this)) return -1;
    if (!userList.init(this)) return -1;
    if (!userEdit.init(this)) return -1;
    if (!settings.init(this)) return -1;
    if (!cursorFeedback.init()) return -1;

    for (int32 i = 1; i < page_count; ++i) {
        pages[i]->setVisible(false);
    }
    menu.setCurrentPage(0);
    setStatus(res.s.*page_labels[0]);

    // The widgets are laid out when the window reports its client size. The
    // filter removes itself after the first WM_CREATE, which is why it may
    // be an anonymous lambda: return Ex_Remove and it is gone.
    if (!tryAddFilterCopy(gWatchGui.cbpool, ExCallback(+[](void* data, ExWindow* window, ExCbInfo* cbinfo) -> uint32 {
        LogViewCallback("WndMain::start", window, *cbinfo);
        if (cbinfo->exmsg->message != WM_CREATE) {
            return Ex_Continue;
        }
        WndMain* const self = static_cast<WndMain*>(data);
        dprint("[%s] WM_CREATE %dx%d\n", window->getName(),
               self->area.w, self->area.h);
        cbinfo->exmsg->lResult = 0;
        ExRect ar(0, 0, self->area.w, self->area.h);
        (void)window->layout(ar);
        return (Ex_Break | Ex_Remove);
    }, static_cast<void*>(this)))) return -1;

#ifdef WIN32
    if (!showWindow(0UL, WS_OVERLAPPEDWINDOW, env.wnd.x, env.wnd.y)) {
        return -1;
    }
    gWatchGui.inputMethod.open(*this);
#else
    if (!showWindow(0UL, env.wnd.x, env.wnd.y)) {
        dprint("%s: showWindow fail.\n", _func_);
        return -1;
    }
#endif
    (void)setTitle(res.s.title);
    (void)giveFocus(menu.getPageItem(cur_page));
    onClock(readClock());
    if (!getHwnd() || lifetime().expired()) return -1;
    // Only the GUI thread creates windows. Reject stale posts on handle reuse.
    static uint32 nextSession = 0;
    if (++nextSession == 0) ++nextSession;
    const auto lock = app.guard();
    displayWatch = &app;
    displayWindow = getHwnd();
    displaySession = nextSession;
    clockDue = ExGetTickCount() / 1000U + 1000U;
    displayTimer.init(&app, this, &WndMain::onDisplay);
    displayTimer.start(1000U);
    return 0;
}

} // namespace demo2
