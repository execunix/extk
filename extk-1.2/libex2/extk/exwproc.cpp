/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exwproc.h"
#include "exwatch.h"
#include "exapp.h"

#define logproc dprint
#define logpro0 dprint0

ExWindowMap exWndProcMap;

#if defined(WIN32) || defined(CONF_X11)
static constexpr int32 minWindowWidth = 640;
static constexpr int32 minWindowHeight = 360;
#endif

static uint64 getDoubleClickDiff(const uint64 (&click_time)[2]) noexcept
{
    // Input times are 32-bit milliseconds. Subtract across rollover before
    // comparing with the microsecond thresholds.
    constexpr uint64 period = (uint64{1} << 32) * 1000U;
    return (click_time[1] + period - click_time[0] % period) % period;
}

static uint32 getDoubleClickDist(const int32 (&x)[2], const int32 (&y)[2])
{
    const int32 abs_x = std::abs(x[1] - x[0]);
    const int32 abs_y = std::abs(y[1] - y[0]);
    const int32 dist = abs_x + abs_y;
    return static_cast<uint32>(dist);
}

static int64 procPtrLeaveEnter(ExWindow* const window, ExWidget* const widget, ExCbInfo* const cbinfo)
{
    int64 lResult = 0;
    if (window->getEntered() != widget) {
        ExWidget* wgttmp; // prev entered
        wgttmp = window->getEntered();
        window->setEntered(widget);
        if (wgttmp != nullptr) {
            (void)wgttmp->setFlags(Ex_PtrEntered, 0U);
            (void)wgttmp->invokeListener(Ex_CbActivate, cbinfo->set(Ex_CbPtrLeave, 0U));
            // tbd - check halt and result code
            if (wgttmp->getFlags(Ex_Highlighted | Ex_AutoHighlight) == Ex_AutoHighlight) {
                (void)wgttmp->damage();
            }
        }
        // The leave callback may have hidden or detached the next target.
        if (widget != nullptr && widget == window->getEntered()) {
            (void)widget->setFlags(Ex_PtrEntered, Ex_PtrEntered);
            (void)widget->invokeListener(Ex_CbActivate, cbinfo->set(Ex_CbPtrEnter, 0U));
            // tbd - check halt and result code
            if (widget->getFlags(Ex_Highlighted | Ex_AutoHighlight) == Ex_AutoHighlight) {
                (void)widget->damage();
            }
        }
        //ExApp::butRepeatCnt() = 0U; // tbd
    }
    if (cbinfo->exmsg != nullptr) {
        lResult = cbinfo->exmsg->lResult;
    }
    return lResult;
}

bool exPrepareFullScreenCanvas(ExCanvas& canvas, const ExSize& size)
{
    if (size.empty() || !canvas.origin.equal(0, 0)) return false;
    if (size.equal(canvas.fbo.width, canvas.fbo.height) && canvas.isReady()) return true;
    if (canvas.resize(size.w, size.h)) return canvas.isReady();
    if (canvas.fbo.flags & Ex_ShmemBits) return false;
    // Keep the old root usable until its replacement has been allocated.
    return canvas.createMemGC(size.w, size.h) && canvas.covers(ExBox(0, 0, size.w, size.h));
}

static uint32 procWndEvent(ExWindow* const window, ExCbInfo* const cbinfo, WPARAM wParam)
{
    uint32 cbret_code;
    const int32 message = cbinfo->exmsg->message;
    LPARAM lParam = static_cast<LPARAM>(cbinfo->exmsg->lParam);

    switch (message) {
#ifdef CONF_X11
        case WM_CLOSE:
            // Filters may veto a close. Only destruction of the main window quits.
            (void)window->destroy();
            return Ex_Break;
        case WM_MOUSELEAVE:
            if (!window->getCapture()) (void)procPtrLeaveEnter(window, nullptr, cbinfo);
            return Ex_Continue;
        case WM_SHOWWINDOW:
        case WM_KILLFOCUS: {
            if (message == WM_SHOWWINDOW && wParam) return Ex_Continue;
            ExApp::key_state = 0U;
            ExApp::key_flags = 0U;
            ExApp::keyRepeatCnt() = 0U;
            window->setCapture(nullptr);
            const auto owner = window->lifetime();
            if (window->getPressed()) {
                ExMsg cancel(window->getHwnd(), WM_LBUTTONUP, 0U, MAKELPARAM(-1, -1));
                cancel.pt.set(-1, -1);
                cancel.flag = Ex_PtrCancelled;
                cancel.time = cbinfo->exmsg->time;
                (void)DefWndProc(cancel);
            }
            if (!owner.expired()) (void)procPtrLeaveEnter(window, nullptr, cbinfo);
            return Ex_Continue;
        }
#endif
        case WM_PAINT: {
            if (window->canvas) (void)window->paint();
            // An application should return zero if it processes this message.
            //cbinfo->exmsg->lResult = 0;
            cbret_code = Ex_Break;
            break;
        }
        case WM_ERASEBKGND: {
#if 0
            HDC hdc = (HDC)wParam;
            logproc("[0x%p] WM_ERASEBKGND hdc=0x%p\n", hwnd, hdc);
#endif
            // An application should return nonzero if it erases the background;
            // otherwise, it should return zero.
            cbinfo->exmsg->lResult = 1;
            cbret_code = Ex_Break;
            break;
        }
#if 0
        case WM_NCCALCSIZE: {
            RECT* r = (RECT*)lParam;
            //NCCALCSIZE_PARAMS* rc = (NCCALCSIZE_PARAMS*)lParam;
            logproc("[0x%p] WM_NCCALCSIZE wParam=%d %d,%d-%d,%d\n", hwnd, wParam,
                    r->left, r->top, r->right, r->bottom);
            cbinfo->exmsg->lResult = 0;
            cbret_code = Ex_Break;
            break;
        }
#endif
        case WM_GETMINMAXINFO: {
#ifdef WIN32
            MINMAXINFO* mmi = (MINMAXINFO*)lParam;
            logproc("[0x%p] WM_GETMINMAXINFO %d %d,%d\n", window->getHwnd(), wParam,
                    mmi->ptMinTrackSize.x, mmi->ptMinTrackSize.y);
            const HWND hwnd = window->getHwnd();
            RECT frame{0, 0, minWindowWidth, minWindowHeight};
            if (AdjustWindowRectEx(&frame, GetWindowLong(hwnd, GWL_STYLE), FALSE,
                                   GetWindowLong(hwnd, GWL_EXSTYLE))) {
                mmi->ptMinTrackSize.x = frame.right - frame.left;
                mmi->ptMinTrackSize.y = frame.bottom - frame.top;
            }
#elif defined(CONF_X11)
            ExSize* sz = (ExSize*)lParam;
            logproc("[0x%p] WM_GETMINMAXINFO %d %d,%d\n", window->getHwnd(), wParam, sz->w, sz->h);
            sz->w = minWindowWidth + 16;
            sz->h = minWindowHeight + 39;
#endif
            cbret_code = Ex_Continue;
            break;
        }
        case WM_SIZE: {
            ExSize sz = cbinfo->exmsg->sz;
            logproc("[0x%p] WM_SIZE wParam=0x%d w=%u h=%u\n", window->getHwnd(), wParam, sz.w, sz.h);
            if (wParam != SIZE_MINIMIZED) {
#ifdef CONF_X11
                if (!window->isFullScreen() && sz.w < minWindowWidth) {
                    sz.w = minWindowWidth;
                }
                if (!window->isFullScreen() && sz.h < minWindowHeight) {
                    sz.h = minWindowHeight;
                }
#endif
                // Custom display filters may already have consumed this resize.
                ExCanvas* const canvas = window->canvas;
                if (window->isFullScreen() && !sz.empty()) {
                    if (!canvas || !exPrepareFullScreenCanvas(*canvas, sz)) return Ex_Break;
                }
                // fb0 uses the logical pixel grid shared by its canvas and touch input.
                if (!sz.empty() && window->area.u.sz != sz) {
                    ExRect ar(window->area.u.pt, sz);
                    (void)window->layout(ar);
                }
            }
            cbret_code = Ex_Continue;
            break;
        }
        case WM_MOUSEMOVE: {
            ExPoint pt = cbinfo->exmsg->pt;
            logpro0("[%p] WM_MOUSEMOVE     fwKeys=0x%x xPos=%d yPos=%d\n",
                     reinterpret_cast<void*>(window->getHwnd()), static_cast<UINT>(wParam), pt.x, pt.y);
            ExWidget* widget;
            // process already capture
            widget = window->getCapture();
            if (widget != nullptr) {
                if (widget->isFlagVisible() &&
                    (widget == window->getEntered()) &&
                    (widget == window->getPressed())) {
                    cbret_code = widget->invokeListener(Ex_CbActivate, cbinfo->set(Ex_CbPtrMove, 0U));
                    break;
                } else {
                    window->setCapture(nullptr); // cancel event
                }
            }
            widget = window->getSelectable(pt);
            (void)procPtrLeaveEnter(window, widget, cbinfo);
            if (widget != nullptr && widget == window->getEntered()) {
                (void)widget->invokeListener(Ex_CbActivate, cbinfo->set(Ex_CbPtrMove, 0U));
                // tbd - check return code
            }
            // An application should return zero if it processes this message.
            //cbinfo->exmsg->lResult = 0;
            cbret_code = Ex_Continue;
            break;
        }
        case WM_LBUTTONDOWN: {
            ExPoint pt = cbinfo->exmsg->pt;
            logpro0("[%p] WM_LBUTTONDOWN   fwKeys=0x%x xPos=%d yPos=%d\n",
                     reinterpret_cast<void*>(window->getHwnd()), static_cast<UINT>(wParam), pt.x, pt.y);
            ExWidget* widget;
            widget = window->getSelectable(pt);
            ExApp::button_x[0] = ExApp::button_x[1];
            ExApp::button_x[1] = pt.x;
            ExApp::button_y[0] = ExApp::button_y[1];
            ExApp::button_y[1] = pt.y;
            ExApp::button_click_time[0] = ExApp::button_click_time[1];
            const uint32 stamp = cbinfo->exmsg->time;
            ExApp::button_click_time[1] = stamp ? uint64{stamp} * 1000U : ExGetTickCount();
            const uint64 elapsed = getDoubleClickDiff(ExApp::button_click_time);
            ExApp::button_widget[0] = ExApp::button_widget[1];
            ExApp::button_widget[1] = widget;
            ExApp::button_window[0] = ExApp::button_window[1];
            ExApp::button_window[1] = window;
            if ((widget != nullptr) && (widget == ExApp::button_widget[0]) &&
                (window == ExApp::button_window[0]) &&
                (ExApp::double_click_time > elapsed) &&
                (ExApp::double_click_distance > getDoubleClickDist(ExApp::button_x, ExApp::button_y))) {
                // tbd: proc double_click_event callback
                ExApp::double_click_count++;
                cbinfo->exmsg->message = WM_LBUTTONDBLCLK;
            } else {
                ExApp::double_click_count = 0U;
                if ((widget != nullptr) && (widget != ExApp::button_widget[0]) &&
                    (ExApp::button_react_delay > elapsed)) {
                    cbret_code = Ex_Continue;
                    break;
                }
            }
            (void)procPtrLeaveEnter(window, widget, cbinfo);
            if (widget != window->getEntered()) {
                cbret_code = Ex_Continue; // a callback changed the target
                break;
            }
            window->setPressed(widget);
            if (widget != nullptr) {
                ex_but_timer_instant_initial = ex_but_timer_default_initial;
                ex_but_timer_instant_repeat = ex_but_timer_default_repeat;
                (void)widget->setFlags(Ex_ButPressed, Ex_ButPressed);
                (void)widget->invokeListener(Ex_CbActivate, cbinfo->set(Ex_CbButPress, 0U));
                // tbd: proc double_click_event callback
                if (widget->getFlags(Ex_Highlighted | Ex_AutoHighlight) == Ex_AutoHighlight) {
                    (void)widget->damage();
                }
                if (widget == window->getPressed()) {
                    //SetTimer(hwnd, ID_TIMER_REPEAT_BUT, 99, nullptr);
                    window->repeatMsg = *cbinfo->exmsg;
                    ExApp::but_timer.initBound(exWatchDisp, window, &ExWindow::onRepeatBut);
                    ExApp::but_timer.start(ex_but_timer_instant_initial, ex_but_timer_instant_repeat);
                    ExApp::butRepeatCnt() = 0U;
                }
            }
            // An application should return zero if it processes this message.
            //cbinfo->exmsg->lResult = 0;
            cbret_code = Ex_Continue;
            break;
        }
#if 0
        case WM_LBUTTONDBLCLK: {
            ExPoint pt = cbinfo->exmsg->pt;
            logproc("[%p] WM_LBUTTONDBLCLK fwKeys=0x%x xPos=%d yPos=%d\n",
                     reinterpret_cast<void*>(window->getHwnd()), static_cast<UINT>(wParam), pt.x, pt.y);
            /*  Only windows that have the CS_DBLCLKS style can receive WM_LBUTTONDBLCLK
                messages, which the OS generates when the user presses, releases, and
                again presses the left mouse button within the time limit for double-clicks
                for the system. Double-clicking the left mouse button actually generates
                the following series of four messages:
                    1. WM_LBUTTONDOWN
                    2. WM_LBUTTONUP
                    3. WM_LBUTTONDBLCLK
                    4. WM_LBUTTONUP
            */
            cbret_code = Ex_Continue;
            break;
        }
#endif
        case WM_LBUTTONUP: {
            ExPoint pt = cbinfo->exmsg->pt;
            logpro0("[%p] WM_LBUTTONUP     fwKeys=0x%x xPos=%d yPos=%d\n",
                     reinterpret_cast<void*>(window->getHwnd()), static_cast<UINT>(wParam), pt.x, pt.y);
            ExWidget* widget;
            ExWidget* wgttmp = window->getPressed();
            ExApp::but_timer.stop();
            if (wgttmp != nullptr) {
                (void)wgttmp->setFlags(Ex_ButPressed, 0U);
                (void)wgttmp->invokeListener(Ex_CbActivate, cbinfo->set(Ex_CbButRelease, 0U));
                // tbd: proc double_click_event callback
                if (wgttmp->getFlags(Ex_Highlighted | Ex_AutoHighlight) == Ex_AutoHighlight) {
                    (void)wgttmp->damage();
                }
                if (wgttmp != window->getPressed()) {
                    wgttmp = nullptr; // cancel event
                } else {
                    window->setPressed(nullptr);
                }
            }
            widget = window->getSelectable(pt);
            if ((widget == wgttmp) && widget != nullptr &&
                (cbinfo->exmsg->flag & Ex_PtrCancelled) == 0U) {
                (void)widget->invokeListener(Ex_CbActivate, cbinfo->set(Ex_CbActivate, ExApp::butRepeatCnt()));
                // tbd: proc double_click_event callback
                //if (ExApp::butRepeatCnt() == 0U)
                //  ExApp::button_click_time[1] = exWatchDisp->getTick();
            }
            // An application should return zero if it processes this message.
            //cbinfo->exmsg->lResult = 0;
            cbret_code = Ex_Continue;
            break;
        }
        case WM_ACTIVATE: {
            logproc("[0x%p] WM_ACTIVATE fActive=%d fMinimized=%d hwndPrevious=0x%p\n",
                    window->getHwnd(), LOWORD(wParam), HIWORD(wParam) != 0,
                    reinterpret_cast<void*>(lParam));
#if 0
            // tbd: set widget flags
            if (fMinimized) {
                ExWidget::unrealize();
            } else {
                ExWidget::realize();
            }
#endif
            // An application should return zero if it processes this message.
            //cbinfo->exmsg->lResult = 0;
            cbret_code = Ex_Continue;
            break;
        }
        case WM_KEYDOWN: {
            const uint64 key_flags = static_cast<uint64>(lParam);
            if ((ExApp::key_state == static_cast<uint32>(wParam)) &&
                ((key_flags & 0xC0000000UL) == 0x40000000UL)) {
                ++ExApp::keyRepeatCnt();
                const uint32 key_repeat_cnt = (ExApp::keyRepeatCnt() & 0xFFFFU);
                ExApp::key_flags = ((key_flags & 0xFFFF0000UL) | static_cast<uint64>(key_repeat_cnt));
            } else {
                ExApp::keyRepeatCnt() = 1U;
                ExApp::key_state = static_cast<uint32>(wParam);
            }
            cbret_code = Ex_Continue;
            break;
        }
        case WM_KEYUP: {
            ExApp::keyRepeatCnt() = 0U;
            ExApp::key_state = 0U;
            cbret_code = Ex_Continue;
            break;
        }
    #if 0
        case WM_TIMER: {
            //logproc("[0x%p] WM_TIMER wParam=%d\n", hwnd, wParam);
            //window->onWmTimer((UINT)wParam);
            // An application should return zero if it processes this message.
            //cbinfo->exmsg->lResult = 0;
            cbret_code = Ex_Break; // skip handler
            break;
        }
    #endif
    #if 0 // secure FindWindow()
        case WM_GETTEXTLENGTH: {
            cbret_code = Ex_Break; // skip handler
            break;
        }
        case WM_GETTEXT: {
            cbret_code = Ex_Break; // skip handler
            break;
        }
    #endif
        default: {
            LRESULT lResult;
#ifdef WIN32
            lResult = DefWindowProcW(window->getHwnd(), message, wParam, lParam);
#endif // WIN32
#ifdef __linux__
            lResult = 0; // tbd
#endif // __linux__
            cbinfo->exmsg->lResult = lResult;
            cbret_code = Ex_Continue;
#if 0 // tbd - pass to handler ?
            if (cbinfo->exmsg->lResult != 0) {
                logproc("hwnd=%p msg=%p lResult=%d\n", hwnd, message, cbinfo->exmsg->lResult);
                cbret_code = Ex_Break;
            }
#endif
            break;
        }
    } // end switch
    return cbret_code;
}

uint32 ProcWndEvent(ExWindow* window, ExCbInfo* cbinfo)
{
    return procWndEvent(window, cbinfo, cbinfo->exmsg->wParam);
}

static int64 dispatchWindowMessage(ExMsg& em, WPARAM wParam)
{
    if (em.hwnd == None && ExApp::mainWnd) {
        em.hwnd = ExApp::mainWnd->getHwnd();
    }
    ExWindow* window = em.hwnd != None ? exWndProcMap.search(em.hwnd) : nullptr;
    em.lResult = 0;
#ifdef WIN32
    const HWND hwnd = em.hwnd;
    const LPARAM lParam = static_cast<LPARAM>(em.lParam);
#ifdef _WIN32_WCE
    constexpr int32 wm_create = WM_CREATE;
#else
    constexpr int32 wm_create = WM_NCCREATE;
#endif
    if (em.message == wm_create) {
        const auto* const create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        window = static_cast<ExWindow*>(create->lpCreateParams);
        if (!window || window->getHwnd() || !exWndProcMap.attach(hwnd, window)) {
            return wm_create == WM_NCCREATE ? FALSE : -1;
        }
        window->setHwnd(hwnd);
        em.lResult = wm_create == WM_NCCREATE ? TRUE : 0;
    }
    // Explicit widget destruction invalidates its lifetime before DestroyWindow.
    // Detach first, without binding this stack message to a dead widget.
    if (window && em.message == WM_DESTROY) {
        window->setHwnd(None);
        (void)exWndProcMap.detach(hwnd);
        ExApp::addCollectWindow(window);
        if (ExApp::mainWnd == window) {
            ExApp::mainWnd = nullptr;
            PostQuitMessage(EXIT_SUCCESS);
        }
        return 0;
    }
#endif
    if (!window || window->getHwnd() != em.hwnd || window->lifetime().expired()) {
#ifdef WIN32
        return DefWindowProcW(hwnd, em.message, wParam, lParam);
#else
        return 0;
#endif
    }

    const ExWeakLife owner = window->lifetime();
    struct RestoreMessage {
        ExWindow* window;
        const ExWeakLife& owner;
        ExMsg* previous;
        ~RestoreMessage() noexcept {
            if (!owner.expired()) window->exmsg = previous;
        }
    } restore{window, owner, window->exmsg};
    window->exmsg = &em;
    const uint32 original = em.wParam;
    ExCbInfo cbinfo(Ex_CbFilter, 0U, &em);
    if ((window->invokeFilter(&cbinfo) & Ex_Break) == 0U && !owner.expired()) {
        cbinfo.type = Ex_CbUnknown;
        // Filters may rewrite the application argument before default processing.
        const WPARAM argument = em.wParam == original ? wParam : em.wParam;
        const uint32 result = procWndEvent(window, &cbinfo, argument);
        if ((result & Ex_Break) == 0U && !owner.expired() && window->getHwnd() == em.hwnd) {
            cbinfo.type = Ex_CbHandler;
            (void)window->invokeHandler(&cbinfo);
        }
    }
    return em.lResult;
}

int64 DefWndProc(ExMsg& em)
{
#ifdef CONF_X11
    if (em.message == WM_DESTROY) {
        // A server-side destroy bypasses WM_CLOSE. A local destroy has already
        // detached the handle, so its later DestroyNotify is harmless.
        if (ExWindow* window = exWndProcMap.search(em.hwnd)) {
            window->releaseHandle(em.hwnd, true);
        }
        return 0;
    }
#endif
    return dispatchWindowMessage(em, em.wParam);
}

#ifdef WIN32
LRESULT CALLBACK DefWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    ExMsg em(hwnd, message, static_cast<uint32>(wParam), lParam);
    em.time = static_cast<uint32>(GetMessageTime());
    // Only native input is UTF-16. Posted ExMsg values are already code points.
    if (message == WM_CHAR || message == WM_KILLFOCUS || message == WM_DESTROY) {
        if (ExWindow* const window = exWndProcMap.search(hwnd)) {
            const uint32 high = window->pendingHigh;
            window->pendingHigh = 0;
            if (message == WM_CHAR) {
                if (wParam >= 0xd800 && wParam <= 0xdbff) {
                    window->pendingHigh = static_cast<uint16>(wParam);
                    return DefWindowProcW(hwnd, message, wParam, lParam);
                }
                if (wParam >= 0xdc00 && wParam <= 0xdfff)
                    em.wParam = high ? 0x10000U + ((high - 0xd800U) << 10) + (em.wParam - 0xdc00U)
                                     : 0xfffdU;
            }
        }
    }
    if (message >= WM_MOUSEFIRST && message <= WM_MOUSELAST) {
        em.pt.set(static_cast<int16>(LOWORD(lParam)), static_cast<int16>(HIWORD(lParam)));
    } else if (message == WM_SIZE) {
        em.sz.set(LOWORD(lParam), HIWORD(lParam));
    }
    if (message == WM_LBUTTONDOWN) {
        (void)SetCapture(hwnd);
    } else if (message == WM_CAPTURECHANGED) {
        ExWindow* const window = exWndProcMap.search(hwnd);
        if (window && window->getPressed()) {
            ExMsg cancel(hwnd, WM_LBUTTONUP);
            cancel.time = em.time;
            cancel.flag = Ex_PtrCancelled;
            cancel.pt.set(-1, -1);
            cancel.lParam = MAKELPARAM(-1, -1);
            (void)DefWndProc(cancel);
        }
    }
    // DefWindowProc needs the full pointer-sized WPARAM on Win64.
    const LRESULT result = static_cast<LRESULT>(dispatchWindowMessage(em, wParam));
    if ((message == WM_LBUTTONUP || message == WM_CANCELMODE) && GetCapture() == hwnd) {
        (void)ReleaseCapture();
    }
    return result;
}
#endif

// custom usage:
// #ifdef __linux__
//__attribute__((weak))
// #else
// #pragma comment(linker, "/alternatename:procWndEvent=ProcWndEvent")
// #pragma comment(linker, "/alternatename:defWndProc=DefWndProc")
// #endif // __linux__
