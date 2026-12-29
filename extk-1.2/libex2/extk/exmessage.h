/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exmessage_h__
#define __exmessage_h__

#include "exlink.h"
#include "excallback.h"
#include "exgeomet.h"
#include "exmemory.h"
#include "exthread.h"
#include <array>

#ifdef __linux__

constexpr int32 WM_NULL             = 0x0000;
constexpr int32 WM_CREATE           = (WM_NULL + 0x0001);
constexpr int32 WM_DESTROY          = (WM_NULL + 0x0002);
constexpr int32 WM_MOVE             = (WM_NULL + 0x0003);
constexpr int32 WM_SIZE             = (WM_NULL + 0x0005);
constexpr int32 WM_ACTIVATE         = (WM_NULL + 0x0006);
constexpr int32 WM_SETFOCUS         = (WM_NULL + 0x0007);
constexpr int32 WM_KILLFOCUS        = (WM_NULL + 0x0008);
constexpr int32 WM_PAINT            = (WM_NULL + 0x000F);
constexpr int32 WM_CLOSE            = (WM_NULL + 0x0010);
constexpr int32 WM_QUIT             = (WM_NULL + 0x0012);
constexpr int32 WM_ERASEBKGND       = (WM_NULL + 0x0014);
constexpr int32 WM_SHOWWINDOW       = (WM_NULL + 0x0018);
constexpr int32 WM_GETMINMAXINFO    = (WM_NULL + 0x0024);

constexpr int32 WM_KEYDOWN          = (WM_NULL + 0x0100);
constexpr int32 WM_KEYUP            = (WM_NULL + 0x0101);
constexpr int32 WM_CHAR             = (WM_NULL + 0x0102);
constexpr int32 WM_COMMAND          = (WM_NULL + 0x0111);

constexpr int32 WM_MOUSEFIRST       = (WM_NULL + 0x0200);
constexpr int32 WM_MOUSEMOVE        = (WM_NULL + 0x0200);
constexpr int32 WM_LBUTTONDOWN      = (WM_NULL + 0x0201);
constexpr int32 WM_LBUTTONUP        = (WM_NULL + 0x0202);
constexpr int32 WM_LBUTTONDBLCLK    = (WM_NULL + 0x0203);
constexpr int32 WM_RBUTTONDOWN      = (WM_NULL + 0x0204);
constexpr int32 WM_RBUTTONUP        = (WM_NULL + 0x0205);
constexpr int32 WM_RBUTTONDBLCLK    = (WM_NULL + 0x0206);
constexpr int32 WM_MBUTTONDOWN      = (WM_NULL + 0x0207);
constexpr int32 WM_MBUTTONUP        = (WM_NULL + 0x0208);
constexpr int32 WM_MBUTTONDBLCLK    = (WM_NULL + 0x0209);
constexpr int32 WM_MOUSEWHEEL       = (WM_NULL + 0x020A);
constexpr int32 WM_MOUSEHWHEEL      = (WM_NULL + 0x020E);
constexpr int32 WM_MOUSELEAVE       = (WM_NULL + 0x02A3);
constexpr int32 WHEEL_DELTA         = 120;
constexpr int32 WM_MOUSELAST        = (WM_NULL + 0x020E);

/*
 * WM_SIZE message wParam values
 */
constexpr int32 SIZE_RESTORED       = 0;
constexpr int32 SIZE_MINIMIZED      = 1;
constexpr int32 SIZE_MAXIMIZED      = 2;
constexpr int32 SIZE_MAXSHOW        = 3;
constexpr int32 SIZE_MAXHIDE        = 4;

/*
 * Virtual Keys, Standard Set
 */
constexpr int32 VK_NULL             = 0x0000;
constexpr int32 VK_LBUTTON          = (VK_NULL + 0x01);
constexpr int32 VK_RBUTTON          = (VK_NULL + 0x02);
constexpr int32 VK_CANCEL           = (VK_NULL + 0x03);
constexpr int32 VK_MBUTTON          = (VK_NULL + 0x04); /* NOT contiguous with L & RBUTTON */

#if(_WIN32_WINNT >= 0x0500)
constexpr int32 VK_XBUTTON1         = (VK_NULL + 0x05); /* NOT contiguous with L & RBUTTON */
constexpr int32 VK_XBUTTON2         = (VK_NULL + 0x06); /* NOT contiguous with L & RBUTTON */
#endif /* _WIN32_WINNT >= 0x0500 */
/*
 * 0x07 : reserved
 */
constexpr int32 VK_BACK             = (VK_NULL + 0x08);
constexpr int32 VK_TAB              = (VK_NULL + 0x09);
/*
 * 0x0A - 0x0B : reserved
 */
constexpr int32 VK_CLEAR            = (VK_NULL + 0x0C);
constexpr int32 VK_RETURN           = (VK_NULL + 0x0D);
/*
 * 0x0E - 0x0F : unassigned
 */
constexpr int32 VK_SHIFT            = (VK_NULL + 0x10);
constexpr int32 VK_CONTROL          = (VK_NULL + 0x11);
constexpr int32 VK_MENU             = (VK_NULL + 0x12);
constexpr int32 VK_PAUSE            = (VK_NULL + 0x13);
constexpr int32 VK_CAPITAL          = (VK_NULL + 0x14);

constexpr int32 VK_KANA             = (VK_NULL + 0x15);
constexpr int32 VK_HANGEUL          = (VK_NULL + 0x15); /* old name - should be here for compatibility */
constexpr int32 VK_HANGUL           = (VK_NULL + 0x15);
constexpr int32 VK_IME_ON           = (VK_NULL + 0x16);
constexpr int32 VK_JUNJA            = (VK_NULL + 0x17);
constexpr int32 VK_FINAL            = (VK_NULL + 0x18);
constexpr int32 VK_HANJA            = (VK_NULL + 0x19);
constexpr int32 VK_KANJI            = (VK_NULL + 0x19);
constexpr int32 VK_IME_OFF          = (VK_NULL + 0x1A);

constexpr int32 VK_ESCAPE           = (VK_NULL + 0x1B);

constexpr int32 VK_CONVERT          = (VK_NULL + 0x1C);
constexpr int32 VK_NONCONVERT       = (VK_NULL + 0x1D);
constexpr int32 VK_ACCEPT           = (VK_NULL + 0x1E);
constexpr int32 VK_MODECHANGE       = (VK_NULL + 0x1F);

constexpr int32 VK_SPACE            = (VK_NULL + 0x20);
constexpr int32 VK_PRIOR            = (VK_NULL + 0x21);
constexpr int32 VK_NEXT             = (VK_NULL + 0x22);
constexpr int32 VK_END              = (VK_NULL + 0x23);
constexpr int32 VK_HOME             = (VK_NULL + 0x24);
constexpr int32 VK_LEFT             = (VK_NULL + 0x25);
constexpr int32 VK_UP               = (VK_NULL + 0x26);
constexpr int32 VK_RIGHT            = (VK_NULL + 0x27);
constexpr int32 VK_DOWN             = (VK_NULL + 0x28);
constexpr int32 VK_SELECT           = (VK_NULL + 0x29);
constexpr int32 VK_PRINT            = (VK_NULL + 0x2A);
constexpr int32 VK_EXECUTE          = (VK_NULL + 0x2B);
constexpr int32 VK_SNAPSHOT         = (VK_NULL + 0x2C);
constexpr int32 VK_INSERT           = (VK_NULL + 0x2D);
constexpr int32 VK_DELETE           = (VK_NULL + 0x2E);
constexpr int32 VK_HELP             = (VK_NULL + 0x2F);
/*
 * VK_0 - VK_9 are the same as ASCII '0' - '9' (0x30 - 0x39)
 * 0x3A - 0x40 : unassigned
 * VK_A - VK_Z are the same as ASCII 'A' - 'Z' (0x41 - 0x5A)
 */
constexpr int32 VK_LWIN             = (VK_NULL + 0x5B);
constexpr int32 VK_RWIN             = (VK_NULL + 0x5C);
constexpr int32 VK_APPS             = (VK_NULL + 0x5D);
/*
 * 0x5E : reserved
 */
constexpr int32 VK_SLEEP            = (VK_NULL + 0x5F);

constexpr int32 VK_NUMPAD0          = (VK_NULL + 0x60);
constexpr int32 VK_NUMPAD1          = (VK_NULL + 0x61);
constexpr int32 VK_NUMPAD2          = (VK_NULL + 0x62);
constexpr int32 VK_NUMPAD3          = (VK_NULL + 0x63);
constexpr int32 VK_NUMPAD4          = (VK_NULL + 0x64);
constexpr int32 VK_NUMPAD5          = (VK_NULL + 0x65);
constexpr int32 VK_NUMPAD6          = (VK_NULL + 0x66);
constexpr int32 VK_NUMPAD7          = (VK_NULL + 0x67);
constexpr int32 VK_NUMPAD8          = (VK_NULL + 0x68);
constexpr int32 VK_NUMPAD9          = (VK_NULL + 0x69);
constexpr int32 VK_MULTIPLY         = (VK_NULL + 0x6A);
constexpr int32 VK_ADD              = (VK_NULL + 0x6B);
constexpr int32 VK_SEPARATOR        = (VK_NULL + 0x6C);
constexpr int32 VK_SUBTRACT         = (VK_NULL + 0x6D);
constexpr int32 VK_DECIMAL          = (VK_NULL + 0x6E);
constexpr int32 VK_DIVIDE           = (VK_NULL + 0x6F);
constexpr int32 VK_F1               = (VK_NULL + 0x70);
constexpr int32 VK_F2               = (VK_NULL + 0x71);
constexpr int32 VK_F3               = (VK_NULL + 0x72);
constexpr int32 VK_F4               = (VK_NULL + 0x73);
constexpr int32 VK_F5               = (VK_NULL + 0x74);
constexpr int32 VK_F6               = (VK_NULL + 0x75);
constexpr int32 VK_F7               = (VK_NULL + 0x76);
constexpr int32 VK_F8               = (VK_NULL + 0x77);
constexpr int32 VK_F9               = (VK_NULL + 0x78);
constexpr int32 VK_F10              = (VK_NULL + 0x79);
constexpr int32 VK_F11              = (VK_NULL + 0x7A);
constexpr int32 VK_F12              = (VK_NULL + 0x7B);
constexpr int32 VK_F13              = (VK_NULL + 0x7C);
constexpr int32 VK_F14              = (VK_NULL + 0x7D);
constexpr int32 VK_F15              = (VK_NULL + 0x7E);
constexpr int32 VK_F16              = (VK_NULL + 0x7F);
constexpr int32 VK_F17              = (VK_NULL + 0x80);
constexpr int32 VK_F18              = (VK_NULL + 0x81);
constexpr int32 VK_F19              = (VK_NULL + 0x82);
constexpr int32 VK_F20              = (VK_NULL + 0x83);
constexpr int32 VK_F21              = (VK_NULL + 0x84);
constexpr int32 VK_F22              = (VK_NULL + 0x85);
constexpr int32 VK_F23              = (VK_NULL + 0x86);
constexpr int32 VK_F24              = (VK_NULL + 0x87);
constexpr int32 VK_NUMLOCK          = (VK_NULL + 0x90);
constexpr int32 VK_SCROLL           = (VK_NULL + 0x91);
constexpr int32 VK_OEM_1            = (VK_NULL + 0xBA);
constexpr int32 VK_OEM_PLUS         = (VK_NULL + 0xBB);
constexpr int32 VK_OEM_COMMA        = (VK_NULL + 0xBC);
constexpr int32 VK_OEM_MINUS        = (VK_NULL + 0xBD);
constexpr int32 VK_OEM_PERIOD       = (VK_NULL + 0xBE);
constexpr int32 VK_OEM_2            = (VK_NULL + 0xBF);
constexpr int32 VK_OEM_3            = (VK_NULL + 0xC0);
constexpr int32 VK_OEM_4            = (VK_NULL + 0xDB);
constexpr int32 VK_OEM_5            = (VK_NULL + 0xDC);
constexpr int32 VK_OEM_6            = (VK_NULL + 0xDD);
constexpr int32 VK_OEM_7            = (VK_NULL + 0xDE);

// WM_GWES 0x0000~0x03FF : Messages reserved for use by the system
// WM_USER 0x0400~0x7FFF : Integer messages for use by private window classes
// WM_APP  0x8000~0xBFFF : Messages available for use by applications

// X11 keyboard message lParam. Bits 30 and 31 retain the Win32 repeat/release flags.
constexpr int64 Ex_KeyModShift = 1LL;
constexpr int64 Ex_KeyModCtrl  = 2LL;
constexpr int64 Ex_KeyModAlt   = 4LL;

constexpr int32 WM_APP              = (WM_NULL + 0x8000);

/*
 * Message structure
 */
typedef struct tagMSG {
    HWND        hwnd;
    int32       message;
    uint32      wParam;
    int64       lParam;
    uint32      time;
    ExPoint     pt;
} MSG, *PMSG;

#endif // __linux__

constexpr int32 WM_CbRemove         = (WM_APP + 0x3FFD);
constexpr int32 WM_ExEvEmit         = (WM_APP + 0x3FFE);
constexpr int32 WM_ExEvWake         = (WM_APP + 0x3FFF);

// A cancelled gesture ends with a release carrying this flag.
constexpr uint32 Ex_PtrCancelled = 1U;

// Pointer message wParam bits, matching MK_SHIFT and MK_CONTROL.
constexpr uint32 Ex_PtrModShift = 0x0004U;
constexpr uint32 Ex_PtrModCtrl  = 0x0008U;

// ExMsg
//
struct ExMsg {
    HWND        hwnd;
    int32       message;
    uint32      wParam;
    int64       lParam;
    int64       lResult;
    uint32      time;
    uint32      flag;
    ExPoint     pt;
    ExSize      sz;
    uint64      u64[2]; // 16 bytes
    ExObject*   emitter;
    ExObject*   collector;
    void*       data;
    ExMsg() noexcept : ExMsg(None) {}
    ExMsg(HWND hwnd, int32 message = 0, uint32 wParam = 0U, int64 lParam = 0LL) noexcept
        : hwnd(hwnd), message(message), wParam(wParam), lParam(lParam)
        , lResult(0LL), time(0U), flag(0U), pt(0), sz(0), u64{0ULL,}
        , emitter(nullptr), collector(nullptr), data(nullptr) {
    }
    ExMsg(const ExMsg&) noexcept = default;
    ExMsg& operator = (const ExMsg&) noexcept = default;
    ExMsg& set(HWND wnd, int32 msg, int32 wpa, int64 lpa) noexcept {
        hwnd = wnd;
        message = msg;
        wParam = wpa;
        lParam = lpa;
        return *this;
    }
    void clear() noexcept {
        hwnd = None;
        message = 0;
        wParam = 0U;
        lParam = 0LL;
        lResult = 0LL;
        time = 0U;
        flag = 0U;
        pt.set(0, 0);
        sz.set(0, 0);
        (void)memset(u64, 0, sizeof(u64));
        emitter = nullptr;
        collector = nullptr;
        data = nullptr;
    }
};

class ExMsgFifo : private tmemfifo<ExMsg, 256U> {
    using Base = tmemfifo<ExMsg, 256U>;
    // A guarded message never participates in pointer move coalescing.
    struct Slot {
        enum class Mode : uint8 { Normal, MergeMove, Guarded };
        ExWeakLife context;
        Mode mode = Mode::Normal;
        bool expired() const noexcept { return mode == Mode::Guarded && context.expired(); }
    };
    ExMutex mutex;
    std::array<Slot, 256U> slots{};
    uint16 guarded = 0;
    bool wakePending = false;

    // releaseSlot and compact require the queue lock. enqueue and filterImpl acquire it.
    void releaseSlot(size_t i) noexcept;
    uint32 compact(int32 low, int32 high, HWND hwnd, bool isMain);
    bool enqueue(const ExMsg& em, bool mergeMoves, const ExWeakLife* context, ExWatch* watch);
    uint32 filterImpl(int32 msg_min, int32 msg_max, HWND hwnd);
    friend class ExWatch;
    // Even expired slots must be drained to reset the coalesced wakeup.
    bool needsDispatch() const {
        const ExAutoLock lock(mutex);
        return !Base::empty();
    }
    friend bool ExPostMessage(const ExMsg&, bool);
    friend bool ExPostMessage(const ExMsg&, const ExWeakLife&);
public:
    ExMsgFifo() noexcept = default;
    bool enter() const { return mutex.lock(); }
    bool leave() const { return mutex.unlock(); }
    using Base::capacity;
    size_t size() const;
    size_t spare() const { return capacity() - size(); }
    bool is_full() const { return size() == capacity(); }
    bool empty() const { return size() == 0; }
    void clear();

    // Local posts do not wake a watch. Use ExPostMessage for GUI delivery.
    bool post(const ExMsg& em, bool mergeMoves = false);
    bool post(const ExMsg& em, const ExWeakLife& receiver);
    // Copy a live message under lock. On failure em is unchanged.
    bool getMessage(ExMsg& em);
    bool seekMessage(ExMsg& em, size_t index = 0) const;
    // On Windows, filter on the GUI thread with the GUI watch locked.
    uint32 filter(int32 msg_min, int32 msg_max);
    // Include implicit routing to the main window. None selects no window.
    uint32 filter(int32 msg_min, int32 msg_max, HWND hwnd);
};

extern ExMsgFifo exMsgList;

// Pointer payloads remain borrowed. Capture the receiver guard on the UI
// thread before starting a worker. Drain the queue before waiting again.
bool ExPostMessage(const ExMsg& em, bool mergeMoves = false);
bool ExPostMessage(const ExMsg& em, const ExWeakLife& receiver);
bool ExEmitMessage(const ExMsg& em);
bool ExEmitMessage(int32 message, uint32 wParam, int64 lParam = 0LL);
bool ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y);
bool ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y, uint32 pointerModifiers);
#ifdef __linux__
bool PostMessage(HWND hwnd, int32 message, uint32 wparam = 0U, int64 lparam = 0LL);
bool ExPeekMessage(ExMsg& em);
#endif // __linux__
#ifdef WIN32
// Called by a custom GUI loop with the GUI watch locked.
bool ExPeekMessage(MSG& msg);
#endif // WIN32

#endif//__exmessage_h__
