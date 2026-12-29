/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// ExHost backend: Win32 (Windows, Visual Studio; WIN32 defined).
//
// libex2 creates the Unicode window and runs the message loop. The host subclasses
// its procedure to handle text, keys, wheel, right button, WM_CLOSE and WM_SIZE.

#include "exhost_p.h"

#ifdef WIN32

#include <cstdio>
#include <cstdlib>
#include <windows.h>
#include <windowsx.h>

namespace {

const wchar_t* const kHostProp = L"ExHost.Platform";

uint32 keyMods() {
    uint32 m = 0U;
    if (GetKeyState(VK_SHIFT) & 0x8000) m |= ExModShift;
    if (GetKeyState(VK_CONTROL) & 0x8000) m |= ExModCtrl;
    if (GetKeyState(VK_MENU) & 0x8000) m |= ExModAlt;
    return m;
}

} // namespace

struct ExHost::Platform {
    ExHost* host = nullptr;
    HWND hwnd = nullptr;
    WNDPROC prevProc = nullptr;

    static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    bool key(WPARAM vk);
    bool chr(wchar_t c);
};

bool ExHost::Platform::key(WPARAM vk) {
    ExKey k;
    k.mods = keyMods();
    switch (vk) {
        case VK_LEFT: k.code = ExKeyCode::Left; break;
        case VK_RIGHT: k.code = ExKeyCode::Right; break;
        case VK_UP: k.code = ExKeyCode::Up; break;
        case VK_DOWN: k.code = ExKeyCode::Down; break;
        case VK_HOME: k.code = ExKeyCode::Home; break;
        case VK_END: k.code = ExKeyCode::End; break;
        case VK_PRIOR: k.code = ExKeyCode::PageUp; break;
        case VK_NEXT: k.code = ExKeyCode::PageDown; break;
        case VK_BACK: k.code = ExKeyCode::BackSpace; break;
        case VK_DELETE: k.code = ExKeyCode::Delete; break;
        case VK_RETURN: k.code = ExKeyCode::Return; break;
        case VK_ESCAPE: k.code = ExKeyCode::Escape; break;
        case VK_TAB: k.code = ExKeyCode::Tab; break;
        default:
            // Text and AltGr arrive separately as WM_CHAR. As on X11, ch is
            // the unshifted character, with Shift retained in mods.
            if ((k.mods & (ExModCtrl | ExModAlt)) != ExModCtrl) break;
            if (vk >= 'A' && vk <= 'Z') k.ch = static_cast<char32_t>(vk - 'A' + 'a');
            else if (vk >= '0' && vk <= '9') k.ch = static_cast<char32_t>(vk);
            else if (vk == VK_ADD) k.ch = U'+';
            else if (vk == VK_SUBTRACT || vk == VK_OEM_MINUS) k.ch = U'-';
            else if (vk == VK_NUMPAD0) k.ch = U'0';
            else if (vk == VK_OEM_PLUS) k.ch = MapVirtualKeyW(VK_OEM_PLUS, MAPVK_VK_TO_CHAR) == '+' ? U'+' : U'=';
            if (k.ch != 0) k.code = ExKeyCode::Char;
            break;
    }
    return k.code != ExKeyCode::NoKey && host->dispatchKey(k);
}

bool ExHost::Platform::chr(wchar_t c) {
    const std::string text = host->inputMethod.character(c);
    if (text.empty()) return true;
    const uint32 mods = keyMods();
    if ((mods & ExModCtrl) != 0U && (mods & ExModAlt) == 0U) {
        return true; // Ctrl shortcut, not text (AltGr = Ctrl+Alt still types)
    }
    ExKey k;
    k.code = ExKeyCode::Char;
    k.mods = mods;
    k.text = text;
    return host->dispatchKey(k);
}

LRESULT CALLBACK ExHost::Platform::proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Platform* p = static_cast<Platform*>(GetPropW(hwnd, kHostProp));
    if (p == nullptr) {
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    ExHost* host = p->host;
    const WNDPROC prev = p->prevProc;
    const auto alive = host->win->lifetime();
    if (host->inputMethod.filterWin32(msg, wp, lp)) return 0;
    if (msg != WM_DESTROY && alive.expired()) return 0;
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
            if (host->onPointerDown.linked()) {
                ExHostPoint point{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
                if (!host->onPointerDown.invoke(host, &point)) return 0; // host destroyed
            }
            break; // libex2 handles the press
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
            if (host->onButton.linked()) {
                ExHostButton button{(msg == WM_RBUTTONDOWN) ? 3 : 2, GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
                (void)host->onButton.invoke(host, &button);
            }
            return 0;
        case WM_MOUSEWHEEL: {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            (void)ScreenToClient(hwnd, &pt);
            const int delta = GET_WHEEL_DELTA_WPARAM(wp);
            const int steps = (std::abs(delta) + WHEEL_DELTA - 1) / WHEEL_DELTA;
            for (int i = 0; i < steps && !alive.expired() && host->onButton.linked(); ++i) {
                ExHostButton button{(delta > 0) ? 4 : 5, static_cast<int32>(pt.x), static_cast<int32>(pt.y)};
                if (!host->onButton.invoke(host, &button)) return 0; // host destroyed
            }
            return 0;
        }
        case WM_CLOSE:
            {
                ExHostClose request{true};
                if (!host->onCloseRequest.invoke(host, &request)) return 0; // host destroyed
                if (request.allow) {
                    host->quit(0); // run() destroys the window
                }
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
    if (msg != WM_DESTROY && alive.expired()) return 0;
    return CallWindowProcW(prev, hwnd, msg, wp, lp);
}

bool ExHost::platOpen() {
    DWORD style = WS_OVERLAPPEDWINDOW;
    if ((flags & Resizable) == 0U) {
        style &= ~static_cast<DWORD>(WS_THICKFRAME | WS_MAXIMIZEBOX);
    }
    ExApp::mainWnd = win;
    if (!win->showWindow(0, style, CW_USEDEFAULT, CW_USEDEFAULT) || win->getHwnd() == nullptr) {
        fprintf(stderr, "ExHost: cannot create the window\n");
        return false;
    }
    plat = new Platform();
    plat->host = this;
    plat->hwnd = win->getHwnd();
    if (!SetPropW(plat->hwnd, kHostProp, plat)) {
        plat->hwnd = nullptr;
        return false;
    }
    plat->prevProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(plat->hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Platform::proc)));
    if (!plat->prevProc) {
        (void)RemovePropW(plat->hwnd, kHostProp);
        plat->hwnd = nullptr;
        return false;
    }
    inputMethod.open(*win);
    return true;
}

void ExHost::platClose() {
    if (plat->hwnd != nullptr) {
        (void)RemovePropW(plat->hwnd, kHostProp);
        (void)SetWindowLongPtrW(plat->hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(plat->prevProc));
        plat->hwnd = nullptr;
    }
}

void ExHost::platFinish() {
    delete plat;
    plat = nullptr;
}

std::string ExHost::platDisplayName() const {
    return std::string();
}

void ExHost::platResized() {
    if (plat != nullptr && plat->hwnd != nullptr) {
        (void)InvalidateRect(plat->hwnd, nullptr, FALSE);
    }
}

void ExHost::platPresent(const ExRegion* updateRgn) {
    win->defaultFlush(updateRgn); // render + SetDIBitsToDevice (libex2)
    inputMethod.update();
}

#endif // WIN32
