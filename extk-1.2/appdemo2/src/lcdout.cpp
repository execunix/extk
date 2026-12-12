//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#include "osal/osal.h"
#include <cerrno>
#include <cstdio>
#include <limits>
#include <memory>
#include <string>
#include "lcdout.h"
#include "env.h"
// capturePng() uses the cairo PNG writer directly; the wrappers of excairo.h
// do not cover it. On Windows the header sits under ../extk/include/cairo.
#include <cairo/cairo.h>
#ifdef CONF_X11
#include "watch.h"
#endif // CONF_X11

namespace demo2 {

LcdOut gLcdOut;

// Only the builds that can be resized make a canvas after the startup one.
#if defined(CONF_X11) || defined(WIN32)
/**
 * @brief ARGB32 행 바이트 수와 높이의 곱이 캔버스 할당 범위에 드는지 확인한다.
 *
 * Cairo가 계산한 행 바이트 수를 사용해 할당 크기가 부호 있는 32비트 범위인지
 * 곱셈 전에 검사한다.
 * @param size 요청한 캔버스의 픽셀 크기.
 * @return 행 바이트 수와 높이가 양수이며 전체 바이트 수를 표현할 수 있으면 참.
 */
static bool valid_canvas_size(const ExSize& size)
{
    const int32 stride = cr_format_stride_for_width(CR_FORMAT_ARGB32, size.w);
    // ExCanvas calculates the allocation size using a signed stride and height.
    return (stride > 0) && (size.h > 0) && (size.h <= std::numeric_limits<int32>::max() / stride);
}
#endif // CONF_X11 || WIN32

#ifdef __linux__

#ifdef CONF_X11
/**
 * @brief 준비된 출력 이미지의 사각형을 X11 창에 전송한다.
 *
 * 출력 사각형의 위치를 이미지와 창에 동일하게 적용한다. 전송 요청을 보낸 뒤
 * Xlib 버퍼에 들어온 이벤트도 GUI watch에 넘긴다.
 * @param window X11 출력 대상 창.
 * @param clip 출력 이미지에서 전송할 픽셀 영역.
 */
static void blit_x11(ExWindow* const window, const ExBox& clip)
{
    const ExApp::EnvX11& x11 = ExApp::x11;
    XPutImage(x11.display, window->getHwnd(), DefaultGC(x11.display, x11.screen), x11.ximg,
              clip.l, clip.t, clip.l, clip.t,
              static_cast<uint32>(clip.width()), static_cast<uint32>(clip.height()));
    XFlush(x11.display);
    gWatchApp.drainBufferedX11Events();
}

/**
 * @brief 노출된 X11 창에 마지막으로 준비한 프레임을 전송한다.
 *
 * 출력 이미지가 아직 준비되지 않았으면 일반 flush 경로에서 첫 화면을 그린다.
 * @param window 노출 통지를 받은 창.
 * @param updateRgn 첫 화면을 그릴 때 사용할 캔버스 갱신 영역.
 */
void LcdOut::onPaint(ExWindow* window, const ExRegion* updateRgn)
{
    if (!frame_ready) {
        onFlush(window, updateRgn);
        return;
    }
    // The window was exposed, but the display image still contains the last frame.
    blit_x11(window, ExBox(0, 0, env.fb0_w, env.fb0_h));
}

/**
 * @brief XImage와 그 픽셀을 공유하는 Cairo 출력 표면을 만든다.
 *
 * X11 이미지가 ARGB32에 필요한 픽셀 크기와 행 바이트 수를 갖는지 검사한다.
 * 새 이미지, 데이터, 표면, 컨텍스트를 모두 확보한 뒤 기존 출력을 교체한다.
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
    const int32 stride = cr_format_stride_for_width(CR_FORMAT_ARGB32, size.w);
    if (!image || (image->bits_per_pixel != 32) || (image->bytes_per_line < stride)) {
        return false;
    }

    // XDestroyImage owns the malloc-compatible backing data from this point on.
    image->data = static_cast<char*>(calloc(static_cast<size_t>(size.h),
                                            static_cast<size_t>(image->bytes_per_line)));
    if (image->data == nullptr) {
        return false;
    }
    std::unique_ptr<cr_surface_t, decltype(&cr_surface_destroy)> surface(
        cr_image_surface_create_for_data(reinterpret_cast<uint8*>(image->data), CR_FORMAT_ARGB32,
                                         size.w, size.h, image->bytes_per_line), cr_surface_destroy);
    if (cr_surface_status(surface.get()) != CR_STATUS_SUCCESS) {
        return false;
    }
    std::unique_ptr<cr_t, decltype(&cr_destroy)> context(cr_create(surface.get()), cr_destroy);
    if (cr_status(context.get()) != CR_STATUS_SUCCESS) {
        return false;
    }

    // Keep the old drawable alive until all allocations for the new one succeed.
    (void)fini();
    cr = context.release();
    crs = surface.release();
    x11.ximg = image.release();
    env.fb0_bits = reinterpret_cast<uint8*>(x11.ximg->data);
    env.fb0_w = size.w;
    env.fb0_h = size.h;
    env.fb0_bpp = x11.ximg->bits_per_pixel;
    env.fb0_bpl = x11.ximg->bytes_per_line;
    return true;
}

/**
 * @brief X11 창 크기에 맞춰 위젯 캔버스와 출력 이미지를 교체한다.
 *
 * 크기가 바뀌면 두 버퍼를 먼저 준비한다. 교체가 끝나면 환경의 화면 크기와
 * 입력 좌표 상한을 갱신하고, 위젯을 다시 배치한 뒤 창 전체를 갱신 대상으로 표시한다.
 * @param window 캔버스의 소유자이자 다시 배치할 창.
 * @param size X11에서 보고한 새 창 크기.
 * @return 기존 크기와 같거나 교체가 끝났으면 참, 크기 검사나 생성에 실패하면 거짓.
 */
bool LcdOut::resizeX11(ExWindow* window, const ExSize& size)
{
    if (size == window->area.u.sz) {
        return true;
    }
    if (!valid_canvas_size(size)) {
        return false;
    }
    std::unique_ptr<ExCanvas> canvas(new (std::nothrow) ExCanvas);
    if (!canvas || !canvas->init(size.w, size.h) || !initX11(size)) {
        return false;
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

/**
 * @brief 창 필터에서 X11 크기 변경 메시지를 처리한다.
 *
 * @c WM_SIZE 의 새 크기로 출력 버퍼를 조정하고, 실패하면 로그에 남긴다.
 * @param window 크기가 변경된 창.
 * @param cbinfo 메시지와 새 픽셀 크기를 전달하는 필터 콜백 정보.
 * @return @c WM_SIZE 를 처리하면 @c Ex_Break, 그 밖의 메시지는 @c Ex_Continue.
 */
uint32 LcdOut::onSize(ExWindow* window, ExCbInfo* cbinfo)
{
    if (cbinfo->exmsg->message != WM_SIZE) {
        return Ex_Continue;
    }
    const ExSize size = cbinfo->exmsg->sz;
    if (!resizeX11(window, size)) {
        dprint1("%s: cannot resize display to %dx%d\n", _func_, size.w, size.h);
    }
    return Ex_Break;
}
#endif // CONF_X11

/**
 * @brief 창을 렌더링한 뒤 갱신 범위를 출력 표면에 복사한다.
 *
 * 렌더링 전에 갱신 여부를 기억한다. 렌더링이 변경된 영역의 사각형 목록을 비운
 * 뒤에도 경계값은 남으므로, 그 경계와 출력 크기의 교집합만 복사한다.
 * fb0에서는 출력 회전을 이 복사에 적용한다. X11에서는 창 좌표 그대로 전송한다.
 * @param window 렌더링할 창과 위젯 캔버스의 소유자.
 * @param updateRgn 렌더링 전후에 참조하는 창의 갱신 영역.
 */
void LcdOut::onFlush(ExWindow* window, const ExRegion* updateRgn)
{
    if ((cr == nullptr) || (window->canvas == nullptr)) {
        return; // init() failed, there is nowhere to flush
    }

    // Ask before rendering whether there is anything to show. render() both
    // grows the update region (culling) and empties it (drawing), so after
    // the call only its extent is left to tell what was painted.
    const bool is_dirty = (!updateRgn->empty()) ||
                          (window->getFlags(Ex_Rebuild | Ex_Exposed | Ex_Damaged) != 0U);

    (void)window->render();

    if (!is_dirty) {
        return; // nothing was damaged, do not blit the whole screen again
    }

    // The extent survives ExRegion::setEmpty(), it is the smallest box that
    // covers everything render() has just painted.
    ExBox clip(updateRgn->extent);
    (void)clip.intersect(ExBox(0, 0, env.fb0_w, env.fb0_h));
    if (clip.empty()) {
        return;
    }
    dprint(env.dp_fps, "%s: clip %d,%d-%dx%d\n", _func_,
           clip.l, clip.t, clip.width(), clip.height());

    cr_save(cr);

#ifndef CONF_X11
    if (env.fb0_rotate != 0) {
        const float64 cx = static_cast<float64>(env.fb0_w) / 2.;
        const float64 cy = static_cast<float64>(env.fb0_h) / 2.;
        cr_translate(cr, cx, cy);
        cr_rotate(cr, (static_cast<float64>(env.fb0_rotate) * M_PI) / 180.);
        cr_translate(cr, -cx, -cy);
    }
#endif // CONF_X11

    cr_rectangle(cr, static_cast<float64>(clip.l), static_cast<float64>(clip.t),
                 static_cast<float64>(clip.width()), static_cast<float64>(clip.height()));
    cr_clip(cr);

    cr_set_source_surface(cr, cr_get_target(window->canvas->cr), 0., 0.);
    cr_paint(cr);

    cr_restore(cr);

#ifdef CONF_X11
    frame_ready = true;
    blit_x11(window, clip);
#endif // CONF_X11

    env.gui_tick = ExGetTickCount() - ExWatch::tickAppLaunch;
    env.flush_count++;
}

/**
 * @brief 현재 빌드의 화면 출력에 맞는 Cairo 표면과 컨텍스트를 준비한다.
 *
 * X11에서는 설정된 화면 크기로 출력 이미지를 생성한다. fb0에서는 매핑된 메모리를
 * 사용하며, 장치가 제공한 행 바이트 수로 줄 간격을 보존한다.
 * @return 출력 표면과 컨텍스트를 사용할 수 있으면 참.
 */
bool LcdOut::init()
{
#ifdef CONF_X11
    const ExSize size(env.fb0_w, env.fb0_h);
    return valid_canvas_size(size) && initX11(size);
#else // CONF_X11
    if (env.fb0_bits == nullptr) {
        dprint("%s: no display memory, see the fb0 messages above.\n", _func_);
        return false;
    }

    const cr_format_t format = CR_FORMAT_ARGB32;
    const int32 stride = cr_format_stride_for_width(format, env.fb0_w);
    if (stride != env.fb0_bpl) {
        // A padded frame buffer line needs its own stride, cairo accepts it
        // as long as it is a multiple of 4 bytes.
        dprint("%s: cairo stride %d, display stride %d\n", _func_, stride, env.fb0_bpl);
    }
    crs = cr_image_surface_create_for_data(env.fb0_bits, format,
                                           env.fb0_w, env.fb0_h, env.fb0_bpl);
    if (cr_surface_status(crs) != CR_STATUS_SUCCESS) {
        dprint("%s: cr_image_surface_create_for_data fail.\n", _func_);
        return false;
    }
    cr = cr_create(crs);
    if (cr_status(cr) != CR_STATUS_SUCCESS) {
        dprint("%s: cr_create fail.\n", _func_);
        return false;
    }
    return true;
#endif // CONF_X11
}

/**
 * @brief Cairo 출력 컨텍스트와 표면을 해제한다.
 *
 * X11에서는 픽셀 메모리를 소유한 XImage를 함께 해제하고 프레임 준비 상태를
 * 초기화한다. fb0 매핑은 `WatchApp`에서 관리한다.
 * @return 정리를 마치면 참.
 */
bool LcdOut::fini()
{
    if (cr != nullptr) {
        cr_destroy(cr);
        cr = nullptr;
    }
    if (crs != nullptr) {
        cr_surface_destroy(crs);
        crs = nullptr;
    }
#ifdef CONF_X11
    ExApp::EnvX11& x11 = ExApp::x11;
    if (x11.ximg != nullptr) {
        XDestroyImage(x11.ximg);
        x11.ximg = nullptr;
    }
    env.fb0_bits = nullptr;
    frame_ready = false;
#endif // CONF_X11
    return true;
}

#endif // __linux__

#if defined(__linux__) || defined(WIN32)

/**
 * @brief 기존 파일을 덮어쓰지 않고 새 파일을 쓰기용으로 연다.
 *
 * 경로가 이미 있으면 실패한다. POSIX는 `O_EXCL`로, Windows는 CRT가 제공하는
 * 배타 생성 모드로 같은 보호를 얻는다.
 * @param filename 운영체제의 기본 표현으로 변환한 새 파일 경로.
 * @return 열린 스트림. 실패하면 nullptr이며 `errno`가 원인을 담는다.
 */
#ifdef WIN32
static std::FILE* create_new_file(const wchar_t* const filename)
{
    // The x subspecifier of the CRT fails when the file already exists.
    std::FILE* output = nullptr;
    const errno_t err = _wfopen_s(&output, filename, L"wbx");
    if (err != 0) {
        errno = err;
        return nullptr;
    }
    return output;
}
#else // WIN32
static std::FILE* create_new_file(const char* const filename)
{
    const int fd = open(filename, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    if (fd < 0) {
        return nullptr;
    }
    std::FILE* const output = fdopen(fd, "wb");
    if (output == nullptr) {
        const int saved = errno;
        (void)close(fd);
        (void)std::remove(filename);
        errno = saved;
    }
    return output;
}
#endif // WIN32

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

/**
 * @brief 창 캔버스를 새 PNG 파일로 저장한다.
 *
 * 기존 파일을 보호하도록 경로를 배타적으로 연다. 저장 직전에 창을 flush하고
 * 화면 출력용 회전을 적용하기 전의 캔버스를 읽는다. 파일 스트림 생성, PNG 쓰기,
 * 닫기 중 실패하면 이번 요청에서 만든 파일의 삭제를 시도한다.
 * @param window 캡처할 캔버스의 소유자.
 * @param filename 생성할 PNG 파일 경로.
 * @return PNG 쓰기와 파일 닫기가 모두 끝났으면 참.
 */
bool LcdOut::capturePng(ExWindow& window, const char* filename)
{
    if (window.canvas == nullptr) {
        std::fprintf(stderr, "capture: window canvas unavailable\n");
        return false;
    }
#ifdef WIN32
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, filename, -1, nullptr, 0);
    std::wstring wide_path(static_cast<size_t>(length), L'\0');
    if (length == 0 || MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, filename, -1,
                                          wide_path.data(), length) == 0) {
        std::fprintf(stderr, "capture: %s: invalid UTF-8 path\n", filename);
        return false;
    }
    const wchar_t* const native_path = wide_path.c_str();
#else // WIN32
    const char* const native_path = filename;
#endif // WIN32
    std::FILE* const output = create_new_file(native_path);
    if (output == nullptr) {
        std::perror(filename);
        return false;
    }

    // Flush pending widget changes before reading the unrotated window canvas.
    (void)window.flush();
    const cairo_status_t status = cairo_surface_write_to_png_stream(
        cairo_get_target(window.canvas->cr), &write_png_chunk, output);
    const bool closed = (std::fclose(output) == 0);
    if (status != CAIRO_STATUS_SUCCESS) {
        std::fprintf(stderr, "capture: %s: %s\n", filename, cairo_status_to_string(status));
    } else if (!closed) {
        std::perror(filename);
    }
    if (status != CAIRO_STATUS_SUCCESS || !closed) {
#ifdef WIN32
        (void)_wremove(native_path);
#else // WIN32
        (void)std::remove(native_path);
#endif // WIN32
        return false;
    }
    return true;
}

#endif // __linux__ || WIN32

#ifdef WIN32

// On Windows there is no frame buffer to wrap. The window owns a GDI device
// context and libex2 copies the widget canvas into it in
// ExWindow::onExFlush(), so LcdOut keeps no surface of its own; it stays in
// the flush path only to count the frames the status bar shows.
//
// env.fb0_rotate is not applied here: rotating the output is a property of the
// frame buffer, and the desktop window manager owns the screen instead.

/**
 * @brief 창 크기에 맞춰 위젯 캔버스를 교체하고 위젯을 다시 배치한다.
 *
 * 새 캔버스를 먼저 확보한 뒤에만 기존 캔버스를 버린다. 교체가 끝나면 환경의
 * 화면 크기와 입력 좌표 상한을 갱신하고 창 전체를 갱신 대상으로 표시한다.
 * @param window 캔버스의 소유자이자 다시 배치할 창.
 * @param size 창이 보고한 새 클라이언트 영역 크기.
 * @return 기존 크기와 같거나 교체가 끝났으면 참, 크기 검사나 생성에 실패하면 거짓.
 */
bool LcdOut::resizeCanvas(ExWindow* const window, const ExSize& size)
{
    if (size == window->area.u.sz) {
        return true;
    }
    if (!valid_canvas_size(size)) {
        return false;
    }
    std::unique_ptr<ExCanvas> canvas(new (std::nothrow) ExCanvas);
    if (!canvas || !canvas->init(size.w, size.h)) {
        return false;
    }

    delete window->canvas;
    window->canvas = canvas.release();
    env.sm_w = env.wnd.w = size.w;
    env.sm_h = env.wnd.h = size.h;
    env.fb0_w = size.w;
    env.fb0_h = size.h;
    env.abs_x_max = size.w - 1;
    env.abs_y_max = size.h - 1;
    ExRect area(window->area.u.pt, size);
    (void)window->layout(area);
    window->canvas->update.setRect(ExBox(0, 0, size.w, size.h));
    return true;
}

/**
 * @brief 창 필터에서 크기 변경 메시지를 처리한다.
 *
 * 최소화는 클라이언트 영역이 없으므로 캔버스를 그대로 둔다. 그 밖의 경우는
 * @c WM_SIZE 의 새 크기로 캔버스를 조정하고, 실패하면 로그에 남긴다.
 * @param window 크기가 변경된 창.
 * @param cbinfo 메시지와 새 픽셀 크기를 전달하는 필터 콜백 정보.
 * @return @c WM_SIZE 를 처리하면 @c Ex_Break, 그 밖의 메시지는 @c Ex_Continue.
 */
uint32 LcdOut::onSize(ExWindow* window, ExCbInfo* cbinfo)
{
    if (cbinfo->exmsg->message != WM_SIZE) {
        return Ex_Continue;
    }
    if (cbinfo->exmsg->wParam == SIZE_MINIMIZED) {
        return Ex_Break; // no client area to render into, keep the canvas
    }
    const ExSize size = cbinfo->exmsg->sz;
    if (!resizeCanvas(window, size)) {
        dprint1("%s: cannot resize canvas to %dx%d\n", _func_, size.w, size.h);
    }
    return Ex_Break;
}

/**
 * @brief Windows 빌드의 출력 경로를 준비한다.
 *
 * 창의 디바이스 컨텍스트가 출력 대상이므로 자체 표면을 만들지 않는다.
 * @return 준비할 자원이 없어 항상 true.
 */
bool LcdOut::init()
{
    crs = nullptr;
    cr = nullptr;
    return true;
}

/**
 * @brief Windows 빌드의 출력 경로를 정리한다.
 *
 * 직접 할당한 표면이 없으므로 해제할 자원이 없다.
 * @return 정리할 자원이 없어 항상 true.
 */
bool LcdOut::fini()
{
    return true;
}

/**
 * @brief 창을 렌더링한 뒤 갱신 범위를 창의 디바이스 컨텍스트로 전송한다.
 *
 * 렌더링 전에 갱신 여부를 기억한다. 전송은 libex2의 GDI 경로에 맡기고
 * 실제로 그린 프레임만 상태 바의 통계에 반영한다.
 * @param window 렌더링할 창과 위젯 캔버스의 소유자.
 * @param updateRgn 렌더링 전후에 참조하는 창의 갱신 영역.
 */
void LcdOut::onFlush(ExWindow* const window, const ExRegion* const updateRgn)
{
    if (window->canvas == nullptr) {
        return; // nothing has been rendered yet, there is nowhere to flush
    }

    // Ask before rendering whether there is anything to show. render() both
    // grows the update region (culling) and empties it (drawing), so after
    // the call only its extent is left to tell what was painted.
    const bool is_dirty = (!updateRgn->empty()) ||
                          (window->getFlags(Ex_Rebuild | Ex_Exposed | Ex_Damaged) != 0U);

    // Renders the window and blits the canvas with SetDIBitsToDevice().
    window->onExFlush(window, updateRgn);

    if (!is_dirty) {
        return; // nothing was damaged, do not count a frame that showed nothing
    }
    dprint(env.dp_fps, "%s: clip %d,%d-%dx%d\n", _func_,
           updateRgn->extent.l, updateRgn->extent.t,
           updateRgn->extent.width(), updateRgn->extent.height());

    env.gui_tick = ExGetTickCount() - ExWatch::tickAppLaunch;
    env.flush_count++;
}

#endif // WIN32

} // namespace demo2
