/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "editorstyle.h"

#include <algorithm>
#include <initializer_list>
#include <vector>

#ifdef WIN32
#include <windows.h>
#elif defined(CONF_X11)
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#endif

namespace EditorStyle {

// One set of outlines for the horizontal menu mark and the square window icon.
// Compose the letters on their own layer so only their intersections mix colours.
void drawLogo(cr_t* c, const ExCairo::Rect& r) {
    constexpr uint32 red = 0xFFFF464FU, green = 0xFF26E387U, blue = 0xFF3688FFU;
    const bool square = r.w == r.h;
    cr_save(c);
    cr_rectangle(c, r.x, r.y, r.w, r.h);
    cr_clip(c);
    cr_translate(c, r.x, r.y);
    if (square) {
        cr_scale(c, r.w / 52., r.h / 52.);
        cr_new_sub_path(c);
        cr_arc(c, 42., 10., 10., -1.57079633, 0.);
        cr_arc(c, 42., 42., 10., 0., 1.57079633);
        cr_arc(c, 10., 42., 10., 1.57079633, 3.14159265);
        cr_arc(c, 10., 10., 10., 3.14159265, 4.71238898);
        source(c, 0xFF191B22U);
        cr_fill(c);
        cr_translate(c, 10., 3.);
    } else {
        cr_scale(c, r.w / 60., r.h / 24.);
        cr_translate(c, 3., 0.);
    }
    cr_push_group(c);
    cr_set_operator(c, CR_OPERATOR_SCREEN);
    const cr_matrix_t slant{1., 0., -.105, 1., 0., 0.};
    cr_transform(c, &slant);
    const auto glyph = [c](uint32 color, std::initializer_list<ExPoint> points) {
        cr_move_to(c, points.begin()->x, points.begin()->y);
        for (auto p = points.begin() + 1; p != points.end(); ++p) cr_line_to(c, p->x, p->y);
        cr_close_path(c);
        source(c, color);
        cr_fill(c);
    };
    glyph(red, {{0,0}, {17,0}, {17,5}, {6,5}, {6,9}, {15,9}, {15,14},
                {6,14}, {6,19}, {17,19}, {17,24}, {0,24}});
    cr_translate(c, square ? 14. : 13., 7.);
    glyph(green, {{0,0}, {7,0}, {10,5}, {13,0}, {20,0}, {14,8},
                  {20,17}, {13,17}, {10,12}, {7,17}, {0,17}, {6,8}});
    cr_translate(c, square ? -13. : 10., square ? 15. : -7.);
    glyph(blue, {{0,0}, {21,0}, {21,5}, {14,5}, {14,24}, {7,24}, {7,5}, {0,5}});
    cr_translate(c, 16., 0.);
    glyph(red, {{0,0}, {6,0}, {6,13}, {11,7}, {18,7}, {11,15},
                {18,24}, {11,24}, {6,17}, {6,24}, {0,24}});
    cr_pop_group_to_source(c);
    cr_paint(c);
    cr_restore(c);
}

#if defined(WIN32) || defined(CONF_X11)
static std::vector<uint32> iconPixels(int32 size) {
    std::vector<uint32> pixels(size * size);
    auto* surface = cr_image_surface_create_for_data(reinterpret_cast<uint8*>(pixels.data()),
                                                     CR_FORMAT_ARGB32, size, size, size * 4);
    auto* c = cr_create(surface);
    drawLogo(c, {0., 0., double(size), double(size)});
    cr_destroy(c);
    cr_surface_destroy(surface);
    return pixels;
}
#endif

#ifdef WIN32
namespace {
struct WindowIcon {
    HICON handle = nullptr;

    explicit WindowIcon(int32 size) {
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = size;
        info.bmiHeader.biHeight = -size;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        ICONINFO icon{};
        icon.fIcon = TRUE;
        icon.hbmColor = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        icon.hbmMask = CreateBitmap(size, size, 1, 1, nullptr);
        if (bits && icon.hbmMask) {
            const auto pixels = iconPixels(size);
            std::copy(pixels.begin(), pixels.end(), static_cast<uint32*>(bits));
            handle = CreateIconIndirect(&icon);
        }
        if (icon.hbmColor) DeleteObject(icon.hbmColor);
        if (icon.hbmMask) DeleteObject(icon.hbmMask);
    }

    ~WindowIcon() { if (handle) DestroyIcon(handle); }
};
} // namespace
#endif

void setBuilderIcon(EtHost& host) {
    if (!host.hasDisplay()) return;
#ifdef WIN32
    // WM_SETICON borrows its handle for the lifetime of the window.
    static const WindowIcon small(GetSystemMetrics(SM_CXSMICON)), large(GetSystemMetrics(SM_CXICON));
    const auto hwnd = host.window()->getHwnd();
    if (small.handle) SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(small.handle));
    if (large.handle) SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(large.handle));
#elif defined(CONF_X11)
    // Xlib takes longs for format 32, including on LP64. EWMH uses straight ARGB.
    std::vector<unsigned long> data;
    for (int32 size : {16, 24, 32, 48, 64, 128}) {
        data.push_back(size);
        data.push_back(size);
        for (const auto pixel : iconPixels(size)) {
            const uint32 a = pixel >> 24;
            const auto channel = [a](uint32 v) { return ((v & 255U) * 255U + a / 2U) / a; };
            data.push_back(a == 0 || a == 255 ? pixel : (a << 24) | (channel(pixel >> 16) << 16) |
                                                        (channel(pixel >> 8) << 8) | channel(pixel));
        }
    }
    auto* display = ExApp::x11.display;
    XChangeProperty(display, host.window()->getHwnd(), XInternAtom(display, "_NET_WM_ICON", False),
                    XA_CARDINAL, 32, PropModeReplace, reinterpret_cast<const unsigned char*>(data.data()),
                    static_cast<int>(data.size()));
#endif
}

} // namespace EditorStyle
