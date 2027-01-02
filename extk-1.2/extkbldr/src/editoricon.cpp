/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "editorstyle.h"
#if CONF_CAIRO
#include "../../appcommon/appgl.h"
#endif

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

#if CONF_CAIRO
using IconGl = AppGl;
#else
using IconGl = ExglCtx;
#endif

static void drawBackground(IconGl& gl) {
    const auto arc = [&gl](double x, double y, double radius, double start, double end) {
#if CONF_CAIRO
        cairo_arc(gl, x, y, radius, start, end);
#else
        gl.gc()->arc(x, y, radius, start, end);
#endif
    };
    arc(42., 10., 10., -1.57079633, 0.);
    arc(42., 42., 10., 0., 1.57079633);
    arc(10., 42., 10., 1.57079633, 3.14159265);
    arc(10., 10., 10., 3.14159265, 4.71238898);
#if CONF_CAIRO
    cairo_set_source_rgb(gl, FD8V(0x19U), FD8V(0x1BU), FD8V(0x22U));
    cairo_fill(gl);
#else
    gl.setSourceRgb(FD8V(0x19U), FD8V(0x1BU), FD8V(0x22U));
    gl.fill();
#endif
}

// The horizontal menu mark and square window icon share the same outlines.
template <typename Composite>
static void drawLetters(IconGl& gl, bool square, Composite composite) {
    constexpr uint32 red = 0xFFFF464FU, green = 0xFF26E387U, blue = 0xFF3688FFU;
    const auto glyph = [&](int x, int y, uint32 color, std::initializer_list<ExPoint> points) {
#if CONF_CAIRO
        cairo_move_to(gl, x + points.begin()->x, y + points.begin()->y);
        for (auto p = points.begin() + 1; p != points.end(); ++p)
            cairo_line_to(gl, x + p->x, y + p->y);
        cairo_close_path(gl);
        cairo_set_source_rgb(gl, FD8V((color >> 16) & 255U), FD8V((color >> 8) & 255U), FD8V(color & 255U));
        cairo_fill(gl);
#else
        gl.moveTo(x + points.begin()->x, y + points.begin()->y);
        for (auto p = points.begin() + 1; p != points.end(); ++p)
            gl.lineTo(x + p->x, y + p->y);
        gl.closePath();
        gl.setSourceRgb(FD8V((color >> 16) & 255U), FD8V((color >> 8) & 255U), FD8V(color & 255U));
        gl.fill();
#endif
        composite();
    };
    glyph(0, 0, red, {{0,0}, {17,0}, {17,5}, {6,5}, {6,9}, {15,9}, {15,14},
                      {6,14}, {6,19}, {17,19}, {17,24}, {0,24}});
    glyph(square ? 14 : 13, 7, green, {{0,0}, {7,0}, {10,5}, {13,0}, {20,0}, {14,8},
                                      {20,17}, {13,17}, {10,12}, {7,17}, {0,17}, {6,8}});
    const int x = square ? 1 : 23, y = square ? 22 : 0;
    glyph(x, y, blue, {{0,0}, {21,0}, {21,5}, {14,5}, {14,24}, {7,24}, {7,5}, {0,5}});
    glyph(x + 16, y, red, {{0,0}, {6,0}, {6,13}, {11,7}, {18,7}, {11,15},
                          {18,24}, {11,24}, {6,17}, {6,24}, {0,24}});
}

#if CONF_CAIRO
static void paintLogo(AppGl& gl, const ExglRect& r) {
    cairo_t* const c = gl.gc();
    const bool square = r.w == r.h;
    cairo_save(c);
    cairo_rectangle(c, r.x, r.y, r.w, r.h);
    cairo_clip(c);
    cairo_translate(c, r.x, r.y);
    if (square) {
        cairo_scale(c, r.w / 52., r.h / 52.);
        drawBackground(gl);
        cairo_translate(c, 10., 3.);
    } else {
        cairo_scale(c, r.w / 60., r.h / 24.);
        cairo_translate(c, 3., 0.);
    }
    cairo_push_group(c);
    cairo_set_operator(c, CAIRO_OPERATOR_SCREEN);
    const cairo_matrix_t slant{1., 0., -.105, 1., 0., 0.};
    cairo_transform(c, &slant);
    drawLetters(gl, square, [] {});
    cairo_pop_group_to_source(c);
    cairo_paint(c);
    cairo_restore(c);
}

void drawLogo(ExglCtx& gl, const ExglRect& r) {
    auto* const canvas = gl.getCanvas();
    if (!canvas || !canvas->prepare<AppGl>()) return;
    AppGl& cr = canvas->gc<AppGl>();
    if (!cr.saveDraw()) return;
    cairo_identity_matrix(cr);
    cr.clip(gl.damage);
    paintLogo(cr, r);
    cr.restoreDraw();
}
#else
// EXGL fills polygon interiors. Average 4 x 4 samples per pixel once at
// icon creation, keeping only the final pixels for the menu.
static void paintLogo(ExImage& image) {
    constexpr int samples = 4;
    const int w = image.width * samples, h = image.height * samples;
    const bool square = w == h;
    ExCanvas mask, letters;
    if (!mask.init(w, h) || !letters.init(w, h)) return;

    ExglCtx gl(&mask, &mask.update);
    auto* const gc = gl.gc();
    gc->save();
    gc->scale(w / (square ? 52. : 60.), h / (square ? 52. : 24.));
    gc->save();
    gc->translate(square ? 10. : 3., square ? 3. : 0.);
    const ExglMatrix slant{1., 0., -.105, 1., 0., 0.};
    gc->transform(slant);
    drawLetters(gl, square, [&] {
        // Screen premultiplied channels only where letters overlap.
        for (size_t i = 0; i < mask.fbo.getBitsSize(); ++i) {
            const unsigned a = letters.fbo.bits[i], b = mask.fbo.bits[i];
            letters.fbo.bits[i] = static_cast<uint8>(a + b - (a * b + 127) / 255);
            mask.fbo.bits[i] = 0;
        }
    });
    gc->restore();
    if (square) drawBackground(gl);
    gc->restore();
    gc->drawImage(letters.fbo, 0., 0., w, h);

    for (int y = 0; y < image.height; ++y) {
        const auto* row = mask.fbo.bits + y * samples * mask.fbo.bpl;
        auto* dst = image.bits + y * image.bpl;
        for (int x = 0; x < image.width; ++x) {
            for (int channel = 0; channel < 4; ++channel) {
                unsigned sum = 0;
                for (int j = 0; j < samples; ++j)
                    for (int i = 0; i < samples; ++i)
                        sum += row[j * mask.fbo.bpl + (x * samples + i) * 4 + channel];
                dst[x * 4 + channel] = static_cast<uint8>((sum + samples * samples / 2) / (samples * samples));
            }
        }
    }
}

void drawLogo(ExglCtx& gl, const ExglRect& r) {
    struct MenuLogo {
        ExCanvas layer;
        MenuLogo() {
            if (layer.init(kRailW - 12, 20)) paintLogo(layer.fbo);
        }
    };
    static const MenuLogo logo;
    gl.gc()->drawImage(logo.layer.fbo, r.x, r.y, r.w, r.h);
}
#endif

#if defined(WIN32) || defined(CONF_X11)
static std::vector<uint32> iconPixels(int32 size) {
    std::vector<uint32> pixels(size * size);
    ExCanvas icon;
    if (!icon.init(size, size, {pixels.data(), pixels.size() * sizeof(uint32), size * 4}))
        return pixels;
#if CONF_CAIRO
    AppGl gl(&icon, &icon.update);
    paintLogo(gl, {0., 0., double(size), double(size)});
#else
    paintLogo(icon.fbo);
#endif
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

void setBuilderIcon(ExHost& host) {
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
