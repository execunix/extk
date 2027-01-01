/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../../appcommon/appgl.h"
#include "osal/osal.h"
#include "lcdout.h"
#include "env.h"
#include <cstdio>
#if defined(CONF_X11) || defined(WIN32)
#include <limits>
#include <memory>
#include "watch.h"
#endif

namespace demo2 {

LcdOut gLcdOut;

#if defined(CONF_X11) || defined(WIN32)
static int32 displayStride(int32 width) noexcept
{
#if CONF_CAIRO
    return cairo_format_stride_for_width(CAIRO_FORMAT_ARGB32, width);
#else
    return ExglSurface::strideForWidth(ExglFormat::Argb32, width);
#endif
}
#endif

#ifdef CONF_X11
/**
 * @brief 준비된 출력 이미지의 사각형을 X11 윈도우에 전송한다.
 *
 * 출력 사각형의 위치를 이미지와 윈도우에 동일하게 적용한다. 전송 요청을 보낸 뒤
 * Xlib 버퍼에 들어온 이벤트도 GUI Watch에 넘긴다.
 * @param window X11 출력 대상 윈도우.
 * @param region 출력 이미지에서 전송할 픽셀 영역.
 */
static void blit_x11(ExWindow* const window, const ExRegion& region)
{
    const ExApp::EnvX11& x11 = ExApp::x11;
    for (int32 i = 0; i < region.n_boxes; ++i) {
        const ExBox& clip = region.boxes[i];
        XPutImage(x11.display, window->getHwnd(), DefaultGC(x11.display, x11.screen), x11.ximg,
                  clip.l, clip.t, clip.l, clip.t,
                  static_cast<uint32>(clip.width()), static_cast<uint32>(clip.height()));
    }
    XFlush(x11.display);
    gWatchGui.drainBufferedX11Events();
}

/**
 * @brief 노출된 X11 윈도우에 마지막으로 준비한 프레임을 전송한다.
 *
 * 출력 이미지가 아직 준비되지 않았으면 일반 flush 경로에서 첫 화면을 그린다.
 * @param window 노출 통지를 받은 윈도우.
 * @param updateRgn 첫 화면을 그릴 때 사용할 캔버스 갱신 영역.
 */
void LcdOut::onPaint(ExWindow* window, const ExRegion* updateRgn)
{
    if (!frame_ready) {
        onFlush(window, updateRgn);
        return;
    }
    // The window was exposed, but the display image still contains the last frame.
    blit_x11(window, ExRegion(ExBox(0, 0, env.fb0_w, env.fb0_h)));
}

/**
 * @brief XImage의 픽셀을 공유하는 출력 버퍼를 준비한다.
 *
 * X11 이미지가 ARGB32에 필요한 픽셀 크기와 행 바이트 수를 갖는지 검사한다.
 * 새 이미지와 렌더러의 출력 준비가 모두 끝난 뒤 기존 출력을 교체한다.
 * @param size 새 출력 이미지의 픽셀 크기.
 * @return 새 출력을 설치했으면 참, 형식이 맞지 않거나 생성에 실패하면 거짓.
 */
bool LcdOut::initX11(const ExSize& size)
{
    ExApp::EnvX11& x11 = ExApp::x11;
    const auto destroy_image = [](XImage* image) { XDestroyImage(image); };
    std::unique_ptr<XImage, decltype(destroy_image)> image(
        XCreateImage(x11.display, x11.visual, x11.depth, ZPixmap, 0, nullptr,
                     size.w, size.h, 32, 0), destroy_image);
    const int32 stride = displayStride(size.w);
    if (!image || (image->bits_per_pixel != 32) || (image->bytes_per_line < stride)) {
        return false;
    }

    // XDestroyImage owns the malloc-compatible backing data from this point on.
    image->data = static_cast<char*>(calloc(static_cast<size_t>(size.h),
                                            static_cast<size_t>(image->bytes_per_line)));
    if (image->data == nullptr) {
        return false;
    }
#if CONF_CAIRO
    std::unique_ptr<cairo_surface_t, decltype(&cairo_surface_destroy)> surface(
        cairo_image_surface_create_for_data(reinterpret_cast<uint8*>(image->data), CAIRO_FORMAT_ARGB32,
                                            size.w, size.h, image->bytes_per_line), cairo_surface_destroy);
    if (cairo_surface_status(surface.get()) != CAIRO_STATUS_SUCCESS) {
        return false;
    }
    std::unique_ptr<cairo_t, decltype(&cairo_destroy)> context(cairo_create(surface.get()), cairo_destroy);
    if (cairo_status(context.get()) != CAIRO_STATUS_SUCCESS) {
        return false;
    }
#else
    ExglPresenter next;
    if (!next.bind(reinterpret_cast<uint8*>(image->data), size.w, size.h, image->bytes_per_line, 0)) {
        return false;
    }
#endif
    // Keep the old drawable alive until all allocations for the new one succeed.
    (void)fini();
#if CONF_CAIRO
    cr = context.release();
    crs = surface.release();
#else
    presenter = next;
#endif
    x11.ximg = image.release();
    env.fb0_bits = reinterpret_cast<uint8*>(x11.ximg->data);
    env.fb0_w = size.w;
    env.fb0_h = size.h;
    env.fb0_bpp = x11.ximg->bits_per_pixel;
    env.fb0_bpl = x11.ximg->bytes_per_line;
    return true;
}
#endif // CONF_X11

#ifdef WIN32
/**
 * @brief 노출 영역에 마지막으로 렌더링한 캔버스를 전송한다.
 * @details BeginPaint가 설정한 실제 갱신 영역을 유지한다. 첫 프레임과 크기
 * 변경 직후에는 아직 초기화되지 않은 픽셀을 읽지 않도록 먼저 렌더링한다.
 */
void LcdOut::onPaint(ExWindow* const window, const ExRegion* const updateRgn)
{
    if (!frame_ready) {
        onFlush(window, updateRgn);
    }
    const HWND hwnd = window->getHwnd();
    PAINTSTRUCT paint{};
    const HDC dc = BeginPaint(hwnd, &paint);
    if (dc == nullptr) {
        dprint1("%s: BeginPaint failed (%lu)\n", _func_, GetLastError());
        return;
    }
    if (frame_ready && window->canvas != nullptr) {
        const ExImage& image = window->canvas->fbo;
        ExBox clip(paint.rcPaint);
        if (clip.intersect(0, 0, image.width, image.height)) {
            // Supply a top-down band with the original row stride and copy
            // only the requested columns. The DC clips holes in rcPaint.
            BITMAPINFO bitmap{};
            bitmap.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bitmap.bmiHeader.biWidth = image.width;
            bitmap.bmiHeader.biHeight = -clip.height();
            bitmap.bmiHeader.biPlanes = 1;
            bitmap.bmiHeader.biBitCount = 32;
            bitmap.bmiHeader.biCompression = BI_RGB;
            const uint8* const bits = image.bits + static_cast<size_t>(clip.t) * image.bpl;
            if (!SetDIBitsToDevice(dc, clip.l, clip.t, clip.width(), clip.height(),
                                   clip.l, 0, 0, clip.height(), bits, &bitmap, DIB_RGB_COLORS)) {
                dprint1("%s: SetDIBitsToDevice failed\n", _func_);
            }
        }
    }
    (void)EndPaint(hwnd, &paint);
}
#endif // WIN32

#if defined(CONF_X11) || defined(WIN32)
/**
 * @brief ARGB32 행 바이트 수와 높이의 곱이 캔버스 할당 범위에 드는지 확인한다.
 *
 * 렌더러가 계산한 행 바이트 수를 사용해 할당 크기가 부호 있는 32비트 범위인지
 * 곱셈 전에 검사한다.
 * @param size 요청한 캔버스의 픽셀 크기.
 * @return 행 바이트 수와 높이가 양수이며 전체 바이트 수를 표현할 수 있으면 참.
 */
static bool valid_canvas_size(const ExSize& size) noexcept
{
    const int32 stride = displayStride(size.w);
    // ExCanvas calculates the allocation size using a signed stride and height.
    return (stride > 0) && (size.h > 0) && (size.h <= std::numeric_limits<int32>::max() / stride);
}

/**
 * @brief 윈도우 크기에 맞춰 캔버스와 출력 버퍼를 교체한다.
 * @details 새 버퍼를 모두 확보한 뒤에 화면 크기와 입력 상한을 갱신하고
 * 위젯을 다시 배치한다. 실패하면 기존 캔버스를 유지한다.
 */
bool LcdOut::resizeCanvas(ExWindow* const window, const ExSize& size)
{
    if (size == window->area.u.sz && window->canvas != nullptr &&
        size.w == window->canvas->fbo.width && size.h == window->canvas->fbo.height) {
        return true;
    }
    if (!valid_canvas_size(size)) {
        return false;
    }
    std::unique_ptr<ExCanvas> canvas(new (std::nothrow) ExCanvas);
    if (!canvas || !canvas->init(size.w, size.h)) {
        return false;
    }
#ifdef CONF_X11
    if (!initX11(size)) {
        return false;
    }
#else
    env.fb0_w = size.w;
    env.fb0_h = size.h;
    env.fb0_bpp = canvas->fbo.bpp;
    env.fb0_bpl = canvas->fbo.bpl;
#endif
    frame_ready = false;
    if (window->canvas) {
        canvas->dc = window->canvas->dc;
    }
    delete window->canvas;
    window->canvas = canvas.release();
    env.sm_w = env.wnd.w = size.w;
    env.sm_h = env.wnd.h = size.h;
    env.abs_x_max = size.w - 1;
    env.abs_y_max = size.h - 1;
    ExRect area(window->area.u.pt, size);
    (void)window->layout(area);
    window->canvas->update.setRect(ExBox(0, 0, size.w, size.h));
    return true;
}

/** @brief 윈도우의 클라이언트 영역 크기를 반영하되 최소화 중에는 버퍼를 유지한다. */
uint32 LcdOut::onSize(ExWindow* const window, ExCbInfo* const cbinfo)
{
    if (cbinfo->exmsg == nullptr || cbinfo->exmsg->message != WM_SIZE) {
        return Ex_Continue;
    }
    const ExSize size = cbinfo->exmsg->sz;
    if (cbinfo->exmsg->wParam != SIZE_MINIMIZED && !size.empty() && !resizeCanvas(window, size)) {
        dprint1("%s: cannot resize display to %dx%d\n", _func_, size.w, size.h);
    }
    return Ex_Break;
}
#endif // CONF_X11 || WIN32

/**
 * @brief 윈도우를 렌더링한 뒤 갱신 범위를 출력 표면에 복사한다.
 *
 * 렌더러가 노출 영역을 합친 결과를 논리 화면 크기로 자른다.
 * fb0에서는 클립과 픽셀을 함께 회전한다. X11에서는 윈도우 좌표 그대로 전송하고
 * Windows에서는 그린 영역만 갱신 영역에 더해 WM_PAINT에서 전송한다.
 * @param window 렌더링할 윈도우와 위젯 캔버스의 소유자.
 */
void LcdOut::onFlush(ExWindow* window, const ExRegion* /*updateRgn*/)
{
#ifdef WIN32
    const HWND hwnd = window->getHwnd();
    if (hwnd == nullptr || window->canvas == nullptr) {
#elif CONF_CAIRO
    if (cr == nullptr || window->canvas == nullptr) {
#else
    if (env.fb0_bits == nullptr || window->canvas == nullptr) {
#endif
        return;
    }

    const bool complete = window->render(painted) == 0U;
#if defined(CONF_X11) || defined(WIN32)
    gWatchGui.inputMethod.update();
#endif
#ifdef WIN32
    const ExBox bounds(0, 0, window->canvas->fbo.width, window->canvas->fbo.height);
#else
    const ExScreenTransform screen = env.screen();
    const ExSize size = screen.logicalSize();
    const ExBox bounds(0, 0, size.w, size.h);
#endif
    if (!painted.empty() && !bounds.contain(painted.extent)) {
        painted.intersect(bounds);
    }
    if (!complete || painted.empty()) {
#ifdef WIN32
        if (!complete) frame_ready = false;
#endif
#ifdef CONF_X11
        // A full GUI queue can leave input pending even on an idle frame.
        gWatchGui.drainBufferedX11Events();
#endif
        return;
    }

#ifdef WIN32
    frame_ready = true;
    for (int32 i = 0; i < painted.n_boxes; ++i) {
        const ExBox& clip = painted.boxes[i];
        const RECT rect{clip.l, clip.t, clip.r, clip.b};
        dprint(env.dp_fps, "%s: clip %d,%d-%dx%d\n", _func_,
               clip.l, clip.t, clip.width(), clip.height());
        if (!InvalidateRect(hwnd, &rect, FALSE)) {
            dprint1("%s: InvalidateRect failed (%lu)\n", _func_, GetLastError());
            window->canvas->update.combine(clip);
        }
    }
#else
#if CONF_CAIRO
    cairo_save(cr);
    const auto mtx = screen.matrix();
    const cairo_matrix_t transform{mtx.xx(), mtx.yx(), mtx.xy(), mtx.yy(), mtx.x0(), mtx.y0()};
    cairo_transform(cr, &transform);
    for (int32 i = 0; i < painted.n_boxes; ++i) {
        const ExBox& clip = painted.boxes[i];
        dprint(env.dp_fps, "%s: clip %d,%d-%dx%d\n", _func_,
               clip.l, clip.t, clip.width(), clip.height());
        cairo_rectangle(cr, clip.l, clip.t, clip.width(), clip.height());
    }
    cairo_clip(cr);

    cairo_set_source_surface(cr, AppGl::surface(window->canvas->fbo).get(), 0., 0.);
    cairo_paint(cr);

    cairo_restore(cr);
#else
    const ExImage& image = window->canvas->fbo;
    for (int32 i = 0; i < painted.n_boxes; ++i) {
        const ExBox& clip = painted.boxes[i];
        dprint(env.dp_fps, "%s: clip %d,%d-%dx%d\n", _func_,
               clip.l, clip.t, clip.width(), clip.height());
        (void)presenter.present(image.bits, image.width, image.height, image.bpl, clip);
    }
#endif

#ifdef CONF_X11
    frame_ready = true;
    blit_x11(window, painted);
#endif // CONF_X11
#endif // WIN32

    env.gui_tick = ExGetTickCount() - ExWatch::tickAppLaunch;
    env.flush_count++;
}

#if CONF_CAIRO
/**
 * @brief Cairo PNG 인코더가 제공한 바이트를 파일에 기록한다.
 * @param data 출력용 `std::FILE` 포인터.
 * @param bytes 이번 호출에서 기록할 바이트.
 * @param length 기록할 바이트 수.
 * @return 전부 썼으면 @c CAIRO_STATUS_SUCCESS, 짧게 썼으면 @c CAIRO_STATUS_WRITE_ERROR.
 */
static cairo_status_t write_png_chunk(void* data, const unsigned char* bytes, unsigned int length)
{
    auto* const output = static_cast<std::FILE*>(data);
    return std::fwrite(bytes, 1, length, output) == length
           ? CAIRO_STATUS_SUCCESS : CAIRO_STATUS_WRITE_ERROR;
}
#endif

/**
 * @brief 윈도우 캔버스를 새 PNG 파일로 저장한다.
 *
 * 기존 파일을 보호하도록 경로를 배타적으로 연다. 저장 직전에 윈도우를 flush하고
 * 화면 출력용 회전을 적용하기 전의 캔버스를 읽는다. 파일 스트림 생성, PNG 쓰기,
 * 닫기 중 실패하면 이번 요청에서 만든 파일의 삭제를 시도한다.
 * @param window 캡처할 캔버스의 소유자.
 * @param filename 생성할 PNG 파일 경로.
 * @return PNG 쓰기와 파일 닫기가 모두 끝났으면 참.
 */
bool LcdOut::capturePng(ExWindow& window, const char* filename)
{
    if (window.canvas == nullptr || !window.canvas->isReady()) {
        std::fprintf(stderr, "capture: window canvas unavailable\n");
        return false;
    }
    const NativePath path = nativePath(filename);
    std::FILE* const output = createNewFile(path);
    if (output == nullptr) {
        std::perror(filename);
        return false;
    }

    // Flush pending widget changes before reading the unrotated window canvas.
    (void)window.flush();
    if (window.canvas->frameFailed()) {
        (void)std::fclose(output);
        removeFile(path);
        return false;
    }
#if CONF_CAIRO
    const cairo_status_t status = cairo_surface_write_to_png_stream(
        AppGl::surface(window.canvas->fbo).get(), &write_png_chunk, output);
    const bool written = status == CAIRO_STATUS_SUCCESS;
    if (!written) {
        std::fprintf(stderr, "capture: %s: %s\n", filename, cairo_status_to_string(status));
    }
#else
#ifdef WIN32
    // Borrow the underlying handle. The FILE stream still owns it.
    const int fd = _fileno(output);
    const ExIoFd file = fd < 0 ? INVALID_HANDLE_VALUE : reinterpret_cast<ExIoFd>(_get_osfhandle(fd));
#else
    const ExIoFd file = fileno(output);
#endif
    const auto& image = window.canvas->fbo;
    const bool written = image.savePngFd(file);
    if (!written) {
        std::fprintf(stderr, "capture: %s: PNG write failed\n", filename);
    }
#endif
    const bool closed = (std::fclose(output) == 0);
    if (written && !closed) {
        std::perror(filename);
    }
    if (!written || !closed) {
        removeFile(path);
        return false;
    }
    return true;
}

/**
 * @brief 현재 빌드의 렌더러에 맞게 화면 출력을 준비한다.
 *
 * Windows는 윈도우 캔버스를 직접 출력하므로 크기와 행 바이트 수만 준비한다.
 * X11은 출력 이미지를 생성하고 fb0는 매핑된 메모리의 행 간격을 보존한다.
 * @return 화면 출력을 사용할 수 있으면 참.
 */
bool LcdOut::init()
{
#ifdef WIN32
    if (!valid_canvas_size(ExSize(env.sm_w, env.sm_h))) {
        return false;
    }
    env.fb0_w = env.sm_w;
    env.fb0_h = env.sm_h;
    env.fb0_bpp = 32;
    env.fb0_bpl = displayStride(env.sm_w);
    return true;
#elif defined(CONF_X11)
    const ExSize size(env.fb0_w, env.fb0_h);
    return valid_canvas_size(size) && initX11(size);
#else // CONF_X11
    if (env.fb0_bits == nullptr) {
        dprint("%s: no display memory, see the fb0 messages above.\n", _func_);
        return false;
    }

#if CONF_CAIRO
    const cairo_format_t format = CAIRO_FORMAT_ARGB32;
    const int32 stride = cairo_format_stride_for_width(format, env.fb0_w);
    if (stride != env.fb0_bpl) {
        // A padded frame buffer line needs its own stride, cairo accepts it
        // as long as it is a multiple of 4 bytes.
        dprint("%s: cairo stride %d, display stride %d\n", _func_, stride, env.fb0_bpl);
    }
    crs = cairo_image_surface_create_for_data(env.fb0_bits, format,
                                           env.fb0_w, env.fb0_h, env.fb0_bpl);
    if (cairo_surface_status(crs) != CAIRO_STATUS_SUCCESS) {
        dprint("%s: cairo_image_surface_create_for_data fail.\n", _func_);
        return false;
    }
    cr = cairo_create(crs);
    if (cairo_status(cr) != CAIRO_STATUS_SUCCESS) {
        dprint("%s: cairo_create fail.\n", _func_);
        return false;
    }
    return true;
#else
    return env.fb0_bpp == 32 &&
           presenter.bind(env.fb0_bits, env.fb0_w, env.fb0_h, env.fb0_bpl, env.fb0_rotate);
#endif
#endif // CONF_X11
}

/**
 * @brief 화면 출력에 사용하는 자원을 해제한다.
 *
 * X11에서는 픽셀 메모리를 소유한 XImage를 함께 해제하고 프레임 준비 상태를
 * 초기화한다. fb0 매핑은 `WatchGui`에서 관리한다.
 * @return 정리를 마치면 참.
 */
bool LcdOut::fini()
{
#ifdef __linux__
#if CONF_CAIRO
    if (cr != nullptr) {
        cairo_destroy(cr);
        cr = nullptr;
    }
    if (crs != nullptr) {
        cairo_surface_destroy(crs);
        crs = nullptr;
    }
#else
    presenter = ExglPresenter{};
#endif
#ifdef CONF_X11
    ExApp::EnvX11& x11 = ExApp::x11;
    if (x11.ximg != nullptr) {
        XDestroyImage(x11.ximg);
        x11.ximg = nullptr;
    }
    env.fb0_bits = nullptr;
#endif // CONF_X11
#endif // __linux__
#if defined(CONF_X11) || defined(WIN32)
    frame_ready = false;
#endif
    return true;
}

} // namespace demo2
