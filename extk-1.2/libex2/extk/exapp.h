/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exapp_h__
#define __exapp_h__

#include "extypes.h"
#include "extimer.h"
#include "exmessage.h"
#include "exwindow.h"

extern uint32 ex_but_timer_default_initial;
extern uint32 ex_but_timer_default_repeat;
extern uint32 ex_key_timer_default_initial;
extern uint32 ex_key_timer_default_repeat;

extern uint32 ex_but_timer_instant_initial;
extern uint32 ex_but_timer_instant_repeat;
extern uint32 ex_key_timer_instant_initial;
extern uint32 ex_key_timer_instant_repeat;

#ifdef CONF_X11
struct epoll_event;
// Register a single reader per display. A null event drains input already buffered by Xlib.
uint32 onXeventSample(void* data, const epoll_event* ev);
#endif

// class ExApp
//
class ExApp {
    static inline ExWidget::Pending deleteWidgets, detachWindows;
    static inline unsigned destroyDepth = 0;
    struct DestroyScope {
        DestroyScope() noexcept { ++destroyDepth; }
        ~DestroyScope() noexcept { --destroyDepth; }
        DestroyScope(const DestroyScope&) = delete;
        DestroyScope& operator=(const DestroyScope&) = delete;
    };
public:
    static const char*  appName;
    static ExWindow*    mainWnd;
#ifdef WIN32
    static HINSTANCE    hInstance;
    static HINSTANCE    hPrevInstance;
    static LPSTR        lpCmdLine;
    static int32        nCmdShow;
#endif
#ifdef __linux__
    static int32        argc;
    static char**       argv;
#endif
#ifdef CONF_X11
    enum : int32 {
        WM_PROTOCOLS,
        WM_TAKE_FOCUS,
        WM_SAVE_YOURSELF,
        WM_DELETE_WINDOW,
        WM_MAX
    };
    struct EnvX11 {
        Atom            wm_atom[WM_MAX];
        Display*        display;
        Visual*         visual;
        int32           screen;
        int32           depth;
        Window          root;
        XImage*         ximg;
    };
    static EnvX11       x11;
#endif // CONF_X11
    static ExSize       smSize;                     // SystemMetrics
    static ExTimer      but_timer;
    static ExTimer      key_timer;
    static uint64       key_flags;
    static uint32       key_state;
    static int32        button_x[2];                /* The last 2 button click positions. */
    static int32        button_y[2];
    static uint32       double_click_distance;      /* Maximum distance between clicks in pixels */
    static uint32       double_click_count;
    static uint32       button_react_delay;
    static uint64       button_click_time[2];       /* The last 2 button click times. */
    static uint32       double_click_time;          /* Maximum time between clicks in microseconds */
    static uint32       button_number[2];           /* The last 2 buttons to be pressed. */
    static ExWidget*    button_widget[2];           /* The last 2 widgets to receive button presses. */
    static ExWindow*    button_window[2];           /* The last 2 windows to receive button presses. */
#ifdef OSAL_WIN32
    static uint32       regAppMsgIndex;
#endif
public:
    static void addCollectWidget(ExWidget* widget);
    static void addCollectWindow(ExWindow* window);
    static void collect();
    // Call on the unlocked, initialized main watch. The GUI entry runs with
    // its own watch locked and owns the windows through their destruction.
    // Returning from entry stops the main loop. Join before returning to main.
    static int32 runGui(ExWatch& gui, int32 (*entry)(void*), void* data = nullptr,
                        size_t maxIomux = 256U);
    static void fini(int32 retCode); // 0:EXIT_SUCCESS,1:EXIT_FAILURE
#ifdef WIN32
    static void init(ExWatch* self, HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int32 nCmdShow);
#endif
#ifdef __linux__
    static void init(ExWatch* self, int argc, char* argv[]);
#endif
    static bool initX11(ExWatch* watch);
    static bool finiX11(ExWatch* watch);
public:
    static uint64 btnClickTime() { return button_click_time[1]; }
    static uint32& butRepeatCnt() { return but_timer.u32[0]; };
    static uint32& keyRepeatCnt() { return key_timer.u32[0]; };
public:
    friend class ExWindow;
    friend class ExWidget;
    friend class ExTimer;
};

int32 ExMainLoop();
void ExQuitMainLoop();

#ifdef OSAL_WIN32
inline uint32 ExRegAppMessage() {
    return ExApp::regAppMsgIndex++;
}
#endif

// See docs/refdoc/en/api/ExApp.md for startup, GUI entry and teardown.

#endif//__exapp_h__
