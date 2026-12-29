/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../../appcommon/appcr.h"
#include "lcdout.h"
#include "env.h"


LcdOut gLcdOut;

#ifdef __linux__

void LcdOut::onFlush(WndMain* window, const ExRegion* /*updateRgn*/)
{
#ifdef CONF_X11
    // UnmapNotify can precede DestroyNotify by a separate socket read.
    if (!window->x11Mapped) {
        (void)onXeventSample(exWatchDisp, nullptr);
        return;
    }
#endif
    // Drawing consumes canvas->update. Keep the final damage including newly exposed areas.
    ExRegion painted;
    (void)window->render(painted);
    if (painted.empty()) {
#ifdef CONF_X11
        (void)onXeventSample(exWatchDisp, nullptr);
#endif
        return;
    }

#if !CONF_CAIRO
    if (ExRegion::poolFailed())
        return; // Keep the last complete frame on a region capacity fault.
    const ExImage& gc = window->canvas->gc;
    const ExBox area = presenter.present(gc.bits, gc.width, gc.height, gc.bpl, painted.extent);
    if (area.empty()) {
#ifdef CONF_X11
        (void)onXeventSample(exWatchDisp, nullptr);
#endif
        return;
    }
#else
    cairo_save(cr);

    if (env.fb0_rotate != 0) {
#ifdef CONF_X11
        constexpr bool swap = false;
#else
        const bool swap = env.fb0_rotate % 180 != 0;
#endif
        cairo_translate(cr, env.fb0_w * .5, env.fb0_h * .5);
        cairo_rotate(cr, (static_cast<float64>(env.fb0_rotate) * M_PI) / 180.);
        cairo_translate(cr, (swap ? env.fb0_h : env.fb0_w) * -.5, (swap ? env.fb0_w : env.fb0_h) * -.5);
    }

    const ExBox& clip = painted.extent;
    cairo_rectangle(cr, clip.u.ul.x, clip.u.ul.y, clip.width(), clip.height());
    cairo_clip(cr);

    cairo_set_source_surface(cr, AppCr::surface(window->canvas->gc).get(), 0., 0.);
    cairo_paint(cr);

    cairo_restore(cr);
#endif

#ifdef CONF_X11
    ExApp::EnvX11& x11 = ExApp::x11;
#if CONF_CAIRO
    cairo_surface_flush(crs); // XPutImage reads the backing pixels directly.
    const ExBox full(0, 0, x11.ximg->width, x11.ximg->height);
    const ExBox& area = env.fb0_rotate == 0 && full.contain(clip) ? clip : full;
#endif
    XLockDisplay(x11.display);
    // The XImage and window share the default screen's visual and depth.
    XPutImage(x11.display, window->getHwnd(), DefaultGC(x11.display, x11.screen), x11.ximg,
              area.u.ul.x, area.u.ul.y, area.u.ul.x, area.u.ul.y, area.width(), area.height());
    XFlush(x11.display);
    XUnlockDisplay(x11.display);
    // A round trip may have moved events off the socket, without another epoll wakeup.
    (void)onXeventSample(exWatchDisp, nullptr);
#endif // CONF_X11

    env.gui_tick = ExGetTickCount() - ExWatch::tickAppLaunch;
}

bool LcdOut::fini()
{
#if !CONF_CAIRO
    presenter = ExglPresenter{};
#else
    if (cr != nullptr) {
        cairo_destroy(cr);
        cr = nullptr;
    }
    if (crs != nullptr) {
        cairo_surface_destroy(crs);
        crs = nullptr;
    }
#endif
#ifdef CONF_X11
    ExApp::EnvX11& x11 = ExApp::x11;
    if (x11.ximg != nullptr) {
        if (x11.ximg->data != nullptr) {
            ExHeapManager<uint8>::deallocate(x11.ximg->data);
            x11.ximg->data = nullptr;
            env.fb0_bits = nullptr;
        }
        XDestroyImage(x11.ximg);
        x11.ximg = nullptr;
    }
#endif // CONF_X11
    return true;
}

bool LcdOut::init()
{
#if CONF_CAIRO
    bool result = false;

    cr = nullptr;
    crs = nullptr;
#endif

#ifdef CONF_X11
    // XCreateImage computes the stride. The pixel buffer remains owned by this app.
    XImage* ximage = nullptr;
    int32 bitmap_pad = 32; // 32-bits alignment
    int32 bytes_per_line = 0;
    size_t buf_size;

    ExApp::EnvX11& x11 = ExApp::x11;
    ximage = XCreateImage(x11.display, x11.visual, x11.depth, ZPixmap, 0, nullptr,
                          env.fb0_w, env.fb0_h, bitmap_pad, bytes_per_line);
    if (ximage == nullptr) {
        dprint("XCreateImage() error.\n");
        return false;
    }
#if !CONF_CAIRO
    const bool validStride = ximage->bytes_per_line % 4 == 0 && ximage->bytes_per_line / 4 >= env.fb0_w;
#else
    const bool validStride = ximage->bytes_per_line == cairo_format_stride_for_width(CAIRO_FORMAT_ARGB32, env.fb0_w);
#endif
    if (ximage->bits_per_pixel != 32 || !validStride) {
        dprint("XImage format is incompatible with the ARGB32 buffer.\n");
        XDestroyImage(ximage);
        return false;
    }
    buf_size = static_cast<size_t>(ximage->bytes_per_line) * ximage->height;
    env.fb0_bits = ExHeapManager<uint8>::allocate(buf_size);
    if (env.fb0_bits == nullptr) {
        dprint("alloc ximage.data error.\n");
        XDestroyImage(ximage);
        return false;
    }
    (void)memset(env.fb0_bits, 0x7f, buf_size);
    env.fb0_bpp = ximage->bits_per_pixel;
    env.fb0_bpl = ximage->bytes_per_line;
    ximage->data = reinterpret_cast<char*>(env.fb0_bits);
    x11.ximg = ximage;
#endif // CONF_X11

#if !CONF_CAIRO
#ifdef CONF_X11
    constexpr bool centered = true;
#else
    constexpr bool centered = false;
#endif
    if (env.fb0_bpp != 32 || !presenter.bind(env.fb0_bits, env.fb0_w, env.fb0_h,
                                             env.fb0_bpl, env.fb0_rotate, centered)) {
        dprint("EXGL requires an ARGB32 buffer and rotation in quarter turns.\n");
        return false;
    }
    return true;
#else
    cairo_status_t status;
    const cairo_format_t format = CAIRO_FORMAT_ARGB32;
    crs = cairo_image_surface_create_for_data(env.fb0_bits, format,
                                           env.fb0_w, env.fb0_h, env.fb0_bpl);
    //static const cairo_user_data_key_t key;
    //cairo_surface_set_user_data(gc.crs, &key, gc.bits, (cairo_destroy_func_t)free);
    //cairo_content_t crc_image = cairo_surface_get_content(gc.crs);
    //exassert2(crc_image == CAIRO_CONTENT_COLOR_ALPHA, _fileline_);
    status = cairo_surface_status(crs);
    if (status == CAIRO_STATUS_SUCCESS) {
        cr = cairo_create(crs);
        status = cairo_status(cr);
        if (status == CAIRO_STATUS_SUCCESS) {
            result = true;
        }
    }
    return result;
#endif
}

#endif // __linux__
