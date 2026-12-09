/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// EtHost backend: Win32 (Windows, Visual Studio; WIN32 defined).
//
// libex2 creates the window (ANSI window class) and runs the message loop, painting and
// pointer input. The host subclasses the window procedure with a Unicode one so that text
// typed through the IME arrives as UTF-16 WM_CHAR, and takes the keyboard, the wheel, the
// right button, WM_CLOSE and WM_SIZE before libex2 sees them.

#include "ethost_p.h"

#ifdef WIN32

#include <cstdio>
#include <cstdlib>
#include <windows.h>
#include <windowsx.h>

namespace {

const wchar_t* const kHostProp = L"EtHost.Platform";

std::wstring widen(const std::string& s) {
    if (s.empty()) {
        return std::wstring();
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    (void)MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

std::string narrow(const wchar_t* w, int len) {
    const int n = WideCharToMultiByte(CP_UTF8, 0, w, len, nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0');
    (void)WideCharToMultiByte(CP_UTF8, 0, w, len, &s[0], n, nullptr, nullptr);
    return s;
}

uint32 keyMods() {
    uint32 m = 0U;
    if (GetKeyState(VK_SHIFT) & 0x8000) m |= EtModShift;
    if (GetKeyState(VK_CONTROL) & 0x8000) m |= EtModCtrl;
    if (GetKeyState(VK_MENU) & 0x8000) m |= EtModAlt;
    return m;
}

} // namespace

struct EtHost::Platform {
    EtHost* host = nullptr;
    HWND hwnd = nullptr;
    WNDPROC prevProc = nullptr;
    wchar_t highSurrogate = 0;

    static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    bool key(WPARAM vk);
    bool chr(wchar_t c);
};

bool EtHost::Platform::key(WPARAM vk) {
    EtKey k;
    k.mods = keyMods();
    switch (vk) {
        case VK_LEFT: k.code = EtKeyCode::Left; break;
        case VK_RIGHT: k.code = EtKeyCode::Right; break;
        case VK_UP: k.code = EtKeyCode::Up; break;
        case VK_DOWN: k.code = EtKeyCode::Down; break;
        case VK_HOME: k.code = EtKeyCode::Home; break;
        case VK_END: k.code = EtKeyCode::End; break;
        case VK_PRIOR: k.code = EtKeyCode::PageUp; break;
        case VK_NEXT: k.code = EtKeyCode::PageDown; break;
        case VK_BACK: k.code = EtKeyCode::BackSpace; break;
        case VK_DELETE: k.code = EtKeyCode::Delete; break;
        case VK_RETURN: k.code = EtKeyCode::Return; break;
        case VK_ESCAPE: k.code = EtKeyCode::Escape; break;
        case VK_TAB: k.code = EtKeyCode::Tab; break;
        default:
            // shortcuts: Ctrl+letter/digit (text input arrives separately as WM_CHAR)
            if ((k.mods & EtModCtrl) != 0U && (k.mods & EtModAlt) == 0U &&
                ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))) {
                k.code = EtKeyCode::Char;
                k.ch = static_cast<char32_t>((vk >= 'A' && vk <= 'Z') ? vk - 'A' + 'a' : vk);
            }
            break;
    }
    if (k.code == EtKeyCode::NoKey || !host->onKey) {
        return false;
    }
    (void)host->onKey(k);
    return true;
}

bool EtHost::Platform::chr(wchar_t c) {
    if (c >= 0xD800 && c < 0xDC00) {
        highSurrogate = c; // first half of a pair
        return true;
    }
    wchar_t buf[2] = { c, 0 };
    int len = 1;
    if (c >= 0xDC00 && c < 0xE000) {
        if (highSurrogate == 0) {
            return true;
        }
        buf[0] = highSurrogate;
        buf[1] = c;
        len = 2;
    }
    highSurrogate = 0;
    if (len == 1 && (c < 0x20 || c == 0x7F)) {
        return true; // control characters: handled as keys in WM_KEYDOWN
    }
    const uint32 mods = keyMods();
    if ((mods & EtModCtrl) != 0U && (mods & EtModAlt) == 0U) {
        return true; // Ctrl shortcut, not text (AltGr = Ctrl+Alt still types)
    }
    if (!host->onKey) {
        return false;
    }
    EtKey k;
    k.code = EtKeyCode::Char;
    k.mods = mods;
    k.text = narrow(buf, len);
    (void)host->onKey(k);
    return true;
}

LRESULT CALLBACK EtHost::Platform::proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Platform* p = static_cast<Platform*>(GetPropW(hwnd, kHostProp));
    if (p == nullptr) {
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    EtHost* host = p->host;
    const WNDPROC prev = p->prevProc;
    switch (msg) {
        case WM_KEYDOWN:
            if (p->key(wp)) {
                return 0;
            }
            break;
        case WM_CHAR:
            if (p->chr(static_cast<wchar_t>(wp))) {
                return 0;
            }
            break;
        case WM_LBUTTONDOWN:
            if (host->onPointerDown) {
                host->onPointerDown(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            }
            break; // libex2 handles the press
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
            if (host->onButton) {
                (void)host->onButton((msg == WM_RBUTTONDOWN) ? 3 : 2, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            }
            return 0;
        case WM_MOUSEWHEEL: {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            (void)ScreenToClient(hwnd, &pt);
            const int delta = GET_WHEEL_DELTA_WPARAM(wp);
            const int steps = (std::abs(delta) + WHEEL_DELTA - 1) / WHEEL_DELTA;
            for (int i = 0; i < steps && host->onButton; ++i) {
                (void)host->onButton((delta > 0) ? 4 : 5, pt.x, pt.y);
            }
            return 0;
        }
        case WM_CLOSE:
            if (!host->onCloseRequest || host->onCloseRequest()) {
                host->quit(0); // run() destroys the window
            }
            return 0;
        case WM_SIZE:
            // the canvas follows the client area (libex2 would clamp it to its own minimum)
            if (wp != SIZE_MINIMIZED) {
                host->resizeTo(LOWORD(lp), HIWORD(lp));
            }
            return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lp);
            mmi->ptMinTrackSize.x = 200;
            mmi->ptMinTrackSize.y = 150;
            return 0;
        }
        case WM_DESTROY:
            (void)RemovePropW(hwnd, kHostProp);
            (void)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(prev));
            p->hwnd = nullptr;
            break;
        default:
            break;
    }
    return CallWindowProcW(prev, hwnd, msg, wp, lp);
}

bool EtHost::platOpen(const std::string& title, int32 w, int32 h) {
    DWORD style = WS_OVERLAPPEDWINDOW;
    if ((flags & Resizable) == 0U) {
        style &= ~static_cast<DWORD>(WS_THICKFRAME | WS_MAXIMIZEBOX);
    }
    ExApp::mainWnd = win;
    if (!win->showWindow(0, style, CW_USEDEFAULT, CW_USEDEFAULT) || win->getHwnd() == nullptr) {
        fprintf(stderr, "EtHost: cannot create the window\n");
        return false;
    }
    plat = new Platform();
    plat->host = this;
    plat->hwnd = win->getHwnd();
    (void)SetPropW(plat->hwnd, kHostProp, plat);
    plat->prevProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(plat->hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Platform::proc)));
    // libex2 created the window with the canvas size as the outer size: make the client
    // area exactly w x h (the WM_SIZE that follows also restores the canvas size)
    RECT r = { 0, 0, w, h };
    (void)AdjustWindowRectEx(&r, style, FALSE, 0);
    (void)SetWindowPos(plat->hwnd, nullptr, 0, 0, r.right - r.left, r.bottom - r.top,
                       SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    platSetTitle(title);
    return true;
}

void EtHost::platClose() {
    if (plat->hwnd != nullptr) {
        (void)RemovePropW(plat->hwnd, kHostProp);
        (void)SetWindowLongPtrW(plat->hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(plat->prevProc));
        plat->hwnd = nullptr;
    }
}

void EtHost::platFinish() {
    delete plat;
    plat = nullptr;
}

void EtHost::platSetTitle(const std::string& title) {
    if (plat != nullptr && plat->hwnd != nullptr) {
        (void)SetWindowTextW(plat->hwnd, widen(title).c_str());
    }
}

std::string EtHost::platDisplayName() const {
    return std::string();
}

void EtHost::platResized() {
    if (plat != nullptr && plat->hwnd != nullptr) {
        (void)InvalidateRect(plat->hwnd, nullptr, FALSE);
    }
}

void EtHost::platPresent(const ExRegion* updateRgn) {
    win->defaultFlush(updateRgn); // render + SetDIBitsToDevice (libex2)
}

#endif // WIN32
