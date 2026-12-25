/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <iostream>
#include <exdebug.h>
#ifdef __linux__
#include <fcntl.h>
#include <linux/fb.h>
#include <sys/stat.h>
#include <linux/input.h>
#include <sys/mman.h>
#endif // __linux__
#include "watch.h"
#include "exapp.h"
#include "env.h"
#include "res.h"

#ifdef __linux__
#ifndef CONF_X11
static const char* const FB0DEV_NAME = "/dev/fb0";
static const char* const EV2DEV_NAME = "/dev/input/event2";
#endif // CONF_X11
static const char* const APP_FIFO = "/tmp/appdemo.fifo";

// WatchDev
//

uint32 WatchDev::cleanup(uint32 hook)
{
    return 0U;
}

uint32 WatchDev::process(uint32 hook)
{
    return ExWatch::process(hook);
}

uint32 WatchDev::startup(uint32 hook)
{
    #if 0 // test
    struct sched_param param;
    param.sched_priority = 80; // SCHED_FIFO priority range is typically 1-99
    if (pthread_setschedparam(pthread_self(), SCHED_FIFO, &param) != 0) {
        dprint1("pthread_setschedparam(SCHED_FIFO, %d) fail.\n", param.sched_priority);
    }
    #endif
    return 0U;
}

WatchDev gWatchDev;

// WatchMap
//

WatchMap gWatchMap;

// WatchNet
//

WatchNet gWatchNet;

// WatchApp
//

#ifdef CONF_X11
#else // CONF_X11
uint32 WatchApp::on_ev2dev(const epoll_event* const ev)
{
    static ExMsg em0(None);
    ExMsg em(None);
    uint32 xy = 0U;
    uint32 packet_count = 0U;
    em.message = em0.message;
    em.pt.x = em0.pt.x;
    em.pt.y = em0.pt.y;

    exassert2(ev->data.fd == ev2dev_fd, _fileline_);
    dprint0("%s: ev2dev_fd=%d\n", _func_, ev2dev_fd);

    while (true) {
        ssize_t rsize;
        struct input_event ev2;
        rsize = read(ev2dev_fd, &ev2, sizeof(ev2));
        if (rsize <= 0) {
            break; // no more input
        }
        if (rsize != ssizeof(ev2)) {
            dprint("%s: rsize=%d, %s\n", _func_, rsize, exstrerr());
            goto done; // size error
        }
        dprint0("%s: rsize=%d type:%d code:%d value:%d\n", _func_, rsize, ev2.type, ev2.code, ev2.value);
        packet_count++;

        if (ev2.type == static_cast<uint16>(EV_KEY)) {
            if (ev2.code == static_cast<uint16>(BTN_TOUCH)) {
                if (ev2.value != 0) {
                    em.message = WM_LBUTTONDOWN;
                } else {
                    em.message = WM_LBUTTONUP;
                }
            }
        } else if (ev2.type == static_cast<uint16>(EV_ABS)) {
            if ((ev2.code == static_cast<uint16>(ABS_X)) || (ev2.code == static_cast<uint16>(ABS_MT_POSITION_X))) {
                em.pt.x = ev2.value;
                xy |= 1U;
            } else if ((ev2.code == static_cast<uint16>(ABS_Y)) || (ev2.code == static_cast<uint16>(ABS_MT_POSITION_Y))) {
                em.pt.y = ev2.value;
                xy |= 2U;
            } else {
                // defense code
            }
        } else if ((ev2.type == static_cast<uint16>(EV_SYN)) || (((em.pt.x != em0.pt.x) || (em.pt.y != em0.pt.y)) && (xy == 3U))) {
            dprint0("%s.%d: %d - %d,%d\n", _func_, tickCount, em.message, em.pt.x, em.pt.y);
            (void)EmitPtrEvent(em);
            em0.pt.x = em.pt.x;
            em0.pt.y = em.pt.y;
            xy = 0U;
            if (em.message == WM_LBUTTONDOWN) {
                em.message = WM_MOUSEMOVE;
            }
        } else {
            // defense code
        }
    }

    if (env.is_run_tchcal == 1) {
        touch_ic_overheat_dataset.truncat2(0U);
    } else {
        touch_ic_overheat_dataset.push(packet_count, tickCount);
    }

    if (((em.pt.x != em0.pt.x) || (em.pt.y != em0.pt.y)) && (xy != 0U)) { // check broken event
        dprint0("%s.%d: %d - %d,%d\n", _func_, tickCount, em.message, em.pt.x, em.pt.y);
        (void)EmitPtrEvent(em);
        em0.pt.x = em.pt.x;
        em0.pt.y = em.pt.y;
    }
    em0.message = em.message;
done:
    return 0U;
}
#endif // CONF_X11

bool WatchApp::cleanup()
{
    dprint("%s\n", "WatchApp::cleanup");
    if (ev2dev_fd >= 0) {
        (void)ioDel(ev2dev_fd);
        (void)close(ev2dev_fd);
        ev2dev_fd = -1;
    }
    ExHeapManager<uint8>::deallocate(env.fb1_bits);
    env.fb1_bits = nullptr;
#ifdef CONF_X11
    if (ExApp::x11.display) {
        (void)ioDel(ConnectionNumber(ExApp::x11.display));
        (void)ExApp::finiX11(this);
    }
#else // CONF_X11
    if (env.fb0_bits != nullptr) {
        const size_t size = static_cast<size_t>(env.fb0_bpl) * env.fb0_h;
        (void)memset(env.fb0_bits, 0x7f, size);
        if (munmap(env.fb0_bits, size) == -1) {
            dprint("munmap(fb0_bits) failed.\n");
        }
        env.fb0_bits = nullptr;
    }
    if (fb0dev_fd >= 0) {
        (void)close(fb0dev_fd);
        fb0dev_fd = -1;
    }
#endif // CONF_X11

    (void)ioDel(STDIN_FILENO);

    fini_fifo();

    tid = 0U;
    exassert(joinable == false);
    return ExWatch::fini();
}

bool WatchApp::startup()
{
    if (!ExWatch::init(16UL, 0UL)) return false; // run on the GUI thread

    (void)ioAdd(this, &WatchApp::on_cmdline, STDIN_FILENO, EPOLLIN);
    open_fifo();

#ifdef CONF_X11
    // Use the same reader for epoll notifications and input buffered by XFlush.
    if (!ExApp::initX11(this) ||
        !ioAdd(&onXeventSample, this, ConnectionNumber(ExApp::x11.display))) {
        dprint1("Cannot start the X11 event reader.\n");
        return false;
    }

    env.fb0_w = env.sm_w;
    env.fb0_h = env.sm_h;
#else
    fb0dev_fd = open(FB0DEV_NAME, O_RDWR);
    if (fb0dev_fd < 0) {
        dprint("open(%s) error. %s\n", FB0DEV_NAME, exstrerr());
        return false;
    }
    struct fb_var_screeninfo vinfo{};
    struct fb_fix_screeninfo finfo{};
    if (ioctl(fb0dev_fd, FBIOGET_VSCREENINFO, &vinfo) != 0 ||
        ioctl(fb0dev_fd, FBIOGET_FSCREENINFO, &finfo) != 0) {
        dprint("ioctl(%s) error. %s\n", FB0DEV_NAME, exstrerr());
        return false;
    }
    // A driver may pad each row. Cairo and mmap must use the same stride.
    const uint64 size = static_cast<uint64>(finfo.line_length) * vinfo.yres;
    if (vinfo.bits_per_pixel != 32U || vinfo.xres == 0U || vinfo.yres == 0U ||
        vinfo.yres > INT32_MAX || finfo.line_length > INT32_MAX ||
        finfo.line_length % 4U != 0U || vinfo.xres > finfo.line_length / 4U ||
        size > SIZE_MAX || (finfo.smem_len != 0U && size > finfo.smem_len)) {
        dprint("Unsupported framebuffer geometry or pixel format.\n");
        return false;
    }
    void* const va = mmap(nullptr, static_cast<size_t>(size), PROT_READ | PROT_WRITE,
                          MAP_SHARED, fb0dev_fd, 0L);
    if (va == MAP_FAILED) {
        dprint("mmap(%s) error. %s\n", FB0DEV_NAME, exstrerr());
        return false;
    }
    env.fb0_w = static_cast<int32>(vinfo.xres);
    env.fb0_h = static_cast<int32>(vinfo.yres);
    env.fb0_bpp = static_cast<int32>(vinfo.bits_per_pixel);
    env.fb0_bpl = static_cast<int32>(finfo.line_length);
    env.fb0_bits = static_cast<uint8*>(va);
    dprint("fb0: %dx%dx%dbpp bits=%p\n", env.fb0_w, env.fb0_h, env.fb0_bpp, env.fb0_bits);
#endif // CONF_X11
    env.fb1_w = 800; // MAP_W;
    env.fb1_h = 480; // MAP_H;
    env.fb1_bpp = 32;
    env.fb1_bpl = (env.fb1_bpp * env.fb1_w) / 8;
    const int32 fb1_size = (env.fb1_bpl * env.fb1_h);
    env.fb1_bits = ExHeapManager<uint8>::allocate(static_cast<size_t>(fb1_size));
    if (env.fb1_bits == nullptr) return false;

#ifdef CONF_X11
    //env.tch_flip_h = 0;
    //env.tch_flip_v = 0;
    env.tch_rotate = 0;
    env.board_type = 0; // evk
    env.abs_x_min = 0;
    env.abs_x_max = env.fb0_w - 1;
    env.abs_y_min = 0;
    env.abs_y_max = env.fb0_h - 1;
#else
    ev2dev_fd = open(EV2DEV_NAME, O_RDONLY | O_NONBLOCK);
    if (ev2dev_fd < 0) {
        dprint("open(%s) error. %s\n", EV2DEV_NAME, exstrerr());
        return false;
    }
    struct input_absinfo x{}, y{};
    const auto readAxes = [&](int axisX, int axisY) {
        return ioctl(ev2dev_fd, EVIOCGABS(axisX), &x) == 0 &&
               ioctl(ev2dev_fd, EVIOCGABS(axisY), &y) == 0 &&
               x.maximum > x.minimum && y.maximum > y.minimum;
    };
    if (!readAxes(ABS_X, ABS_Y) && !readAxes(ABS_MT_POSITION_X, ABS_MT_POSITION_Y)) {
        dprint("No usable touch axes on %s.\n", EV2DEV_NAME);
        return false;
    }
    env.abs_x_min = x.minimum;
    env.abs_x_max = x.maximum;
    env.abs_y_min = y.minimum;
    env.abs_y_max = y.maximum;
    if (!ioAdd(this, &WatchApp::on_ev2dev, ev2dev_fd)) return false;
    env.tch_rotate = 1;
    env.board_type = 1; // pdu default
    if ((env.abs_x_max > 799) && (env.abs_y_max > 479)) { // is ft5x06 ?
        env.tch_flip_h = 1;
        env.tch_flip_v = 0;
        env.abs_x_min = 250;
        env.abs_x_max = 3750;
        env.abs_y_min = 180;
        env.abs_y_max = 3800;
    } else {
        env.board_type = 0; // evk
    }
#endif // CONF_X11
    return true;
}
#else // WIN32
uint32 WatchDev::cleanup(uint32 hook)
{
    return 0U;
}

uint32 WatchDev::process(uint32 hook)
{
    return ExWatch::process(hook);
}

uint32 WatchDev::startup(uint32 hook)
{
    return 0U;
}

WatchDev gWatchDev;
WatchMap gWatchMap;

bool WatchApp::cleanup()
{
    hThread = nullptr;
    exassert(joinable == false);
    return ExWatch::fini();
}

bool WatchApp::startup()
{
    int32 r = 0;

    if (!ExWatch::init(16UL, 0UL)) return false; // run on the GUI thread

    return (r == 0);
}
#endif // __linux__

#ifdef __linux__
uint32 WatchApp::on_cmdline(const epoll_event* const ev)
{
    const char* prompt = "app";
    char cmdline[512];
    char* str;

    //dprint("%s\n", _func_);
    if (ev->data.fd == app_fifo) { // fifo
        ssize_t n;
        n = read(app_fifo, &cmdline[0], 511UL);
        if (n <= 0) {
            goto done;
        }
        cmdline[n] = '\0';
        prompt = "cmd";
    } else { // stdin
        if (!std::cin.getline(&cmdline[0], 512)) {
            return Ex_Remove;
        }
    }

    // parse cmdline
    str = strtrim(&cmdline[0], " \t\r\n"); // trim white char...
#if 1
    static char cmd_bk[512] = "help";
    if (*str == '\0') { // is empty ?
        (void)exstrcpy(&cmdline[0], &cmd_bk[0]); // use previous command
        str = &cmdline[0];
    } else {
        (void)exstrcpy(&cmd_bk[0], &str[0]); // backup command
    }
#endif
    dprint("%s: %s\n", prompt, str);
    if (*str != '\0') { // is not empty ?
        char* argv[32];
        int32 argc = strsplit(argv, 32, str, ' ');
        exassert(argc > 0);
        cmdline_callback_list.invoke(&argc, &argv[0]);
    }
done:
    ev_serial++;
    return 0U;
}

void WatchApp::fini_fifo()
{
    if (app_fifo < 0) return;
    (void)ioDel(app_fifo);
    struct stat opened{}, current{};
    if (fstat(app_fifo, &opened) == 0 && lstat(APP_FIFO, &current) == 0 &&
        opened.st_dev == current.st_dev && opened.st_ino == current.st_ino) {
        (void)unlink(APP_FIFO);
    }
    (void)close(app_fifo);
    app_fifo = -1;
}

void WatchApp::open_fifo()
{
    // Leave another instance's command channel or an unrelated file alone.
    if (mkfifo(APP_FIFO, 0600) != 0) {
        dprint("mkfifo(%s) error. %s\n", APP_FIFO, exstrerr());
        return;
    }
    app_fifo = open(APP_FIFO, O_RDWR | O_NONBLOCK | O_NOFOLLOW);
    if (app_fifo < 0) {
        dprint("open(%s) error. %s\n", APP_FIFO, exstrerr());
        (void)unlink(APP_FIFO);
        return;
    }
    if (!ioAdd(this, &WatchApp::on_cmdline, app_fifo, EPOLLIN)) {
        fini_fifo();
    }
}
#endif // __linux__

WatchApp gWatchApp;

ExCallbackList cmdline_callback_list;
