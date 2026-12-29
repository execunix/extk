/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <cinttypes>
#include <cstdlib>
#include <exdebug.h>
#ifdef __linux__
#include <fcntl.h>
#include <linux/fb.h>
#include <sys/stat.h>
#include <linux/input.h>
#include <sys/mman.h>
#endif // __linux__
#include "watch.h"
#include "wdmgr.h"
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
#endif // __linux__

// Keep the four terminal rings out of thread stacks, including on Windows.
static WatchNet::Storage channelStorage;
WatchNet gWatchNet(channelStorage);

// WatchGui
//

#ifdef __linux__
#ifdef CONF_X11
uint32 WatchGui::onX11(ExWatch* watch, const epoll_event* ev) {
    return onXeventSample(watch, ev);
}
#else // CONF_X11
uint32 WatchGui::on_ev2dev(ExWatch*, const epoll_event* const ev)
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

void WatchGui::onCommand(char* bytes, size_t size, bool fromFifo)
{
    if (fromFifo) {
        if (size) dispatchCommand("cmd", bytes);
        return;
    }
    // A pipe may yield a partial line, several lines, or EOF without '\n'.
    for (size_t i = 0; i < size && !ExIsHalt(getHalt()); ++i) {
        if (bytes[i] == '\n') {
            if (used < sizeof(line)) {
                line[used] = '\0';
                dispatchCommand("app", line);
            }
            used = 0;
        } else if (used < sizeof(line)) {
            line[used++] = bytes[i];
        }
    }
    if (!size && used && used < sizeof(line)) {
        line[used] = '\0';
        dispatchCommand("app", line);
        used = 0;
    }
}

void WatchGui::dispatchCommand(const char* prompt, char* cmdline)
{
    char* str = strtrim(cmdline, " \t\r\n");
    static char cmd_bk[512] = "help";
    if (*str == '\0') { // is empty ?
        (void)exstrcpy(&cmdline[0], &cmd_bk[0]); // use previous command
        str = &cmdline[0];
    } else {
        (void)exstrcpy(&cmd_bk[0], &str[0]); // backup command
    }
    dprint("%s: %s\n", prompt, str);
    if (*str != '\0') { // is not empty ?
        char* argv[32];
        int32 argc = strsplit(argv, 32, str, ' ');
        exassert(argc > 0);
        cmdline_callback_list.invoke(&argc, &argv[0]);
    }
}

void WatchGui::cleanup()
{
    dprint("%s\n", "WatchGui::cleanup");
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
}

bool WatchGui::startup()
{
#ifdef CONF_X11
    // Use the same reader for epoll notifications and input buffered by XFlush.
    if (!ExApp::initX11(this) ||
        !ioAdd(x11Handler, ConnectionNumber(ExApp::x11.display))) {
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
    if (!ioAdd(inputHandler, ev2dev_fd)) return false;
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
void WatchGui::cleanup()
{
}

bool WatchGui::startup()
{
    return true;
}
#endif // __linux__

WatchGui gWatchGui;

// WatchApp
//

bool WatchApp::startup()
{
    timerTest.init(this, [](void*, ExTimer* timer, ExCbInfo*) -> uint32 {
        dprint("timerTest: %u %" PRIu64 " %" PRIu64 "\n",
               timer->u32[0]++, static_cast<uint64>(*timer), timer->tick());
        return Ex_Continue;
    }, static_cast<void*>(nullptr));
    timerTest.start(1U, 1000U);
    if (!timerTest.isActive()) return false;
#ifdef WIN32
    char value[128]{};
    const DWORD length = GetEnvironmentVariableA("APPDEMO_CORE", value, sizeof(value));
    if (length >= sizeof(value)) return false;
    const char* const endpoint = length ? value : nullptr;
#else
    const char* const endpoint = std::getenv("APPDEMO_CORE");
#endif
    if (endpoint && *endpoint) {
        coreClient.emplace();
        if (!coreClient->init(*this, endpoint, &titleStorage)) {
            dprint1("APPDEMO_CORE requires a numeric address and port.\n");
            return false;
        }
    }
#ifdef __linux__
    (void)gWatchdog.init(); // Optional on hosts without a hardware watchdog.
    open_fifo();
    startCommands(STDIN_FILENO, fifo.fd);
#endif
#ifdef WIN32
    initIomux();
#endif
    return true;
}

void WatchApp::cleanup()
{
    coreClient.reset();
    timerTest.fini();
#ifdef __linux__
    // runGui() has joined the GUI thread. Neither sender can post again.
    deliveries.timer.fini();
    acknowledgments.timer.fini();
    (void)ioDel(terminal.fd);
    fini_fifo();
    (void)gWatchdog.fini();
#endif
#ifdef WIN32
    finiIomux();
#endif
}

#ifdef __linux__
void WatchApp::CommandQueue::init(ExWatch& sender, ExWatch& receiver, ExCallback& handler)
{
    destination = &receiver;
    callback = &handler;
    pending[0] = pending[1] = nullptr;
    timer.init(&sender, this, &CommandQueue::retry);
}

void WatchApp::CommandQueue::send(CommandInput& input)
{
    if (ExIsHalt(destination->getHalt())) return;
    if (pending[0]) {
        // Do not let a later read pass a rejected post from the other input.
        exassert2(!pending[1] && pending[0] != &input, "duplicate command buffer");
        pending[1] = &input;
    } else if (!destination->post(*callback, &input)) {
        pending[0] = &input;
        timer.start(1U, 1U);
    }
}

uint32 WatchApp::CommandQueue::retry(ExTimer*, ExCbInfo*)
{
    while (pending[0] && !ExIsHalt(destination->getHalt())) {
        if (!destination->post(*callback, pending[0])) return Ex_Continue;
        pending[0] = pending[1];
        pending[1] = nullptr;
    }
    return Ex_Break;
}

void WatchApp::startCommands(int terminalFd, int fifoFd)
{
    deliveries.init(*this, gWatchGui, delivery);
    acknowledgments.init(gWatchGui, *this, rearm);
    terminal.fd = terminalFd;
    fifo.fd = fifoFd;
    (void)ioAdd(commandHandler, terminal.fd, EPOLLIN);
    if (fifo.fd >= 0 && !ioAdd(commandHandler, fifo.fd, EPOLLIN)) fini_fifo();
}

uint32 WatchApp::on_cmdline(ExWatch*, const epoll_event* ev)
{
    CommandInput& input = ev->data.fd == fifo.fd ? fifo : terminal;
    const ssize_t n = read(input.fd, input.bytes, sizeof(input.bytes) - 1U);
    if (n < 0) {
        if (errno == EINTR || errno == EAGAIN) return Ex_Continue;
        return Ex_Remove;
    }
    input.size = static_cast<size_t>(n);
    input.bytes[n] = '\0';
    // The GUI borrows this buffer until it posts resume. Leave any further
    // input in the kernel instead of overwriting a pending command.
    deliveries.send(input);
    return Ex_Remove;
}

uint32 WatchApp::deliver(ExWatch* gui, CommandInput* input)
{
    gWatchGui.onCommand(input->bytes, input->size, input == &fifo);
    if (input->size && !ExIsHalt(gui->getHalt())) acknowledgments.send(*input);
    return Ex_Continue;
}

uint32 WatchApp::resume(ExWatch*, const CommandInput* input)
{
    return ioAdd(commandHandler, input->fd, EPOLLIN) ? Ex_Continue : Ex_Halt;
}

void WatchApp::fini_fifo()
{
    if (fifo.fd < 0) return;
    (void)ioDel(fifo.fd);
    struct stat opened{}, current{};
    if (fstat(fifo.fd, &opened) == 0 && lstat(APP_FIFO, &current) == 0 &&
        opened.st_dev == current.st_dev && opened.st_ino == current.st_ino) {
        (void)unlink(APP_FIFO);
    }
    (void)close(fifo.fd);
    fifo.fd = -1;
}

void WatchApp::open_fifo()
{
    // Leave another instance's command channel or an unrelated file alone.
    if (mkfifo(APP_FIFO, 0600) != 0) {
        dprint("mkfifo(%s) error. %s\n", APP_FIFO, exstrerr());
        return;
    }
    fifo.fd = open(APP_FIFO, O_RDWR | O_NONBLOCK | O_NOFOLLOW);
    if (fifo.fd < 0) {
        dprint("open(%s) error. %s\n", APP_FIFO, exstrerr());
        (void)unlink(APP_FIFO);
        return;
    }
}
#endif // __linux__

#ifdef WIN32
// Win32 I/O sample: register two waitable handles on the Main Watch
// from a one-shot timer, then emulate an external signal every five ticks.
void WatchApp::initIomux()
{
    launchInputTimer.init(this, this, &WatchApp::launchInput);
    launchInputTimer.start(1000U);
}

uint32 WatchApp::launchInput(ExTimer*, ExCbInfo*)
{
    dprint("launchInputTimer: %" PRIu64 "\n", getTick());
    wakeEvent = CreateEventW(nullptr, FALSE, FALSE, L"AppDemo");
    if (wakeEvent) {
        if (ioAdd(wakeHandler, wakeEvent)) {
            signalInputTimer.init(this, this, &WatchApp::signalInput);
            signalInputTimer.u32[0] = 0U;
            signalInputTimer.start(1U, 1000U);
        } else {
            (void)CloseHandle(wakeEvent);
            wakeEvent = nullptr;
        }
    }

    storageEvent = FindFirstChangeNotificationW(L"\\", TRUE, FILE_NOTIFY_CHANGE_DIR_NAME);
    if (storageEvent != INVALID_HANDLE_VALUE && !ioAdd(storageHandler, storageEvent)) {
        (void)FindCloseChangeNotification(storageEvent);
        storageEvent = INVALID_HANDLE_VALUE;
    }
    return Ex_Continue;
}

uint32 WatchApp::signalInput(ExTimer* timer, ExCbInfo*)
{
    if (++timer->u32[0] % 5U == 0U) (void)SetEvent(wakeEvent);
    return Ex_Continue;
}

uint32 WatchApp::onWakeEvent(ExWatch*, const epoll_event*)
{
    dprint("hWakeupNoti signaled...\n");
    return Ex_Continue;
}

uint32 WatchApp::onStorageEvent(ExWatch*, const epoll_event*)
{
    dprint("hStorageNoti root fs changed...\n");
    return FindNextChangeNotification(storageEvent) ? Ex_Continue : Ex_Remove;
}

void WatchApp::finiIomux()
{
    launchInputTimer.fini();
    signalInputTimer.fini();
    if (wakeEvent) {
        (void)ioDel(wakeEvent);
        (void)CloseHandle(wakeEvent);
        wakeEvent = nullptr;
    }
    if (storageEvent != INVALID_HANDLE_VALUE) {
        (void)ioDel(storageEvent);
        (void)FindCloseChangeNotification(storageEvent);
        storageEvent = INVALID_HANDLE_VALUE;
    }
}
#endif // WIN32

WatchApp gWatchApp;

ExCallbackList cmdline_callback_list;
