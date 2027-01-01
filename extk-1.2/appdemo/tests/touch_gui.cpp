/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// Feed a nonblocking pipe through the fb0 reader and the actual watch. Only
// EVIOCGABS is simulated. No framebuffer or input device is opened.
#include <exmodule.h>
#include "watch.h"
#include "env.h"
#include <exapp.h>
#include <cassert>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <fcntl.h>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <sys/ioctl.h>
#include <unistd.h>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

namespace {
struct Device {
    int fd = -1;
    int x = 42;
    int y = 61;
    bool mt = false;
    bool failY = false;
} device;

struct Watch : WatchGui {
    void poll() { (void)iomuxmap.invoke(0); }
};

constexpr input_event down{{}, EV_KEY, BTN_TOUCH, 1};
constexpr input_event up{{}, EV_KEY, BTN_TOUCH, 0};
constexpr input_event syncReport{{}, EV_SYN, SYN_REPORT, 0};
constexpr input_event dropped{{}, EV_SYN, SYN_DROPPED, 0};

struct Pipe {
    Watch& watch;
    int writer;

    explicit Pipe(Watch& watch, bool mt = false) : watch(watch) {
        int fds[2];
        assert(pipe2(fds, O_CLOEXEC | O_NONBLOCK) == 0);
        writer = fds[1];
        device = {fds[0], 42, 61, mt, false};
        assert(watch.attachTouch(device.fd));
        assert(watch.get_ev2dev_fd() == device.fd);
    }
    void send(std::initializer_list<input_event> events) {
        const auto bytes = static_cast<ssize_t>(events.size() * sizeof(input_event));
        assert(write(writer, events.begin(), bytes) == bytes);
    }
    void finish() {
        assert(close(writer) == 0);
        writer = -1;
    }
    ~Pipe() {
        if (writer >= 0) finish();
        watch.poll();
        assert(watch.get_ev2dev_fd() == -1 && !watch.ioDel(device.fd));
        assert(fcntl(device.fd, F_GETFL) == -1 && errno == EBADF);
        assert(exMsgList.empty());
    }
};

ExMsg expect(int32 type, int x, int y, uint32 flag = 0U) {
    ExMsg sample;
    assert(exMsgList.getMessage(sample) && sample.message == type);
    assert(sample.pt == ExPoint(x, y) && sample.flag == flag);
    return sample;
}

enum class Ending { Release, Drop, End, Short };

void failedAttach(Watch& watch) {
    int fds[2];
    assert(pipe(fds) == 0);
    device = {fds[0]};
    assert(!watch.attachTouch(device.fd)); // Blocking reads cannot hold the GUI queue lock.
    assert(fcntl(device.fd, F_SETFL, O_NONBLOCK) == 0);
    device.failY = true;
    assert(!watch.attachTouch(device.fd)); // Neither axis pair is usable.
    assert(watch.get_ev2dev_fd() == -1 && !watch.ioDel(device.fd));
    assert(close(fds[0]) == 0 && close(fds[1]) == 0);
}

void saturated(Watch& watch, size_t spare, Ending ending) {
    Pipe pipe(watch);
    const size_t filled = exMsgList.capacity() - spare;
    for (size_t i = 0; i < filled; ++i) assert(ExPostMessage(ExMsg(None, WM_NULL)));
    pipe.send({down, syncReport});
    switch (ending) {
        case Ending::Release: pipe.send({up, syncReport}); break;
        case Ending::Drop: pipe.send({dropped, dropped, up, syncReport}); break;
        case Ending::End: pipe.finish(); break;
        case Ending::Short: assert(write(pipe.writer, "x", 1) == 1); break;
    }
    watch.poll();
    assert(exMsgList.size() == filled + (spare < 2 ? spare : 2));
    for (size_t i = 0; i < filled; ++i) expect(WM_NULL, 0, 0);
    if (!spare) watch.poll();
    ExMsg press = expect(WM_LBUTTONDOWN, 42, 61);
    watch.poll();
    const bool cancelled = ending != Ending::Release;
    ExMsg release = cancelled ? expect(WM_LBUTTONUP, -1, -1, Ex_PtrCancelled)
                              : expect(WM_LBUTTONUP, 42, 61);
    assert(exMsgList.empty());

    ExWindow window;
    window.init("touch", 128, 128);
    window.canvas = new ExCanvas;
    ExWidget target;
    const ExRect area(0, 0, 100, 100);
    target.init(&window, "hit", &area);
    target.setFlags(Ex_Selectable, Ex_Selectable);
    window.render();
    unsigned activations = 0;
    target.addListener([](void* data, ExWidget*, ExCbInfo* info) -> uint32 {
        if (info->type == Ex_CbActivate) ++*static_cast<unsigned*>(data);
        return Ex_Continue;
    }, &activations, Ex_CbActivate);
    ExCbInfo begin(Ex_CbUnknown, 0U, &press);
    ProcWndEvent(&window, &begin);
    assert(window.getPressed() == &target && ExApp::but_timer.isActive());
    ExCbInfo end(Ex_CbUnknown, 0U, &release);
    ProcWndEvent(&window, &end);
    assert(!window.getPressed() && !ExApp::but_timer.isActive());
    assert(activations == (cancelled ? 0U : 1U));
    window.destroy();
    ExApp::collect();
}

void resync(Watch& watch, const char* path) {
    Pipe pipe(watch, true);
    assert(startTouchRecord(path));
    pipe.send({down, {{}, EV_ABS, ABS_MT_POSITION_X, 37}, {{}, EV_SYN, SYN_MT_REPORT, 0}});
    watch.poll();
    assert(exMsgList.empty());
    pipe.send({syncReport, {{}, EV_ABS, ABS_MT_POSITION_Y, 28}, syncReport});
    watch.poll();
    expect(WM_LBUTTONDOWN, 37, 61);
    expect(WM_MOUSEMOVE, 37, 28);
    device.x = 12;
    device.y = 34;
    pipe.send({dropped, {{}, EV_ABS, ABS_MT_POSITION_Y, 99}, up, syncReport, down, syncReport});
    watch.poll();
    expect(WM_LBUTTONUP, -1, -1, Ex_PtrCancelled);
    expect(WM_LBUTTONDOWN, 12, 34);
    device.failY = true;
    pipe.send({dropped, syncReport, down, syncReport});
    watch.poll();
    expect(WM_LBUTTONUP, -1, -1, Ex_PtrCancelled);
    assert(exMsgList.empty());
    pipe.send({{{}, EV_ABS, ABS_MT_POSITION_Y, 17}, syncReport, up, syncReport});
    watch.poll();
    expect(WM_LBUTTONDOWN, 12, 17);
    expect(WM_LBUTTONUP, 12, 17);
    assert(stopTouchRecord());
    std::ifstream input(path);
    const std::string log{std::istreambuf_iterator<char>(input), {}};
    assert(log.find("touch down 37 61 #") != std::string::npos);
    assert(log.find("touch up 12 17 #") != std::string::npos);
    assert(log.find("touch up -1 -1 #") != std::string::npos);
    assert(log.find(" cancelled\n") != std::string::npos);
    assert(EmitPtrEvent(WM_LBUTTONUP, -1, -1));
    expect(WM_LBUTTONUP, -1, -1, Ex_PtrCancelled);
}
}

extern "C" int __wrap_ioctl(int fd, unsigned long request, ...) {
    assert(fd == device.fd);
    const bool x = request == EVIOCGABS(device.mt ? ABS_MT_POSITION_X : ABS_X);
    const bool y = request == EVIOCGABS(device.mt ? ABS_MT_POSITION_Y : ABS_Y);
    if (!x && (!y || device.failY)) {
        errno = EINVAL;
        return -1;
    }
    va_list args;
    va_start(args, request);
    auto* axis = va_arg(args, input_absinfo*);
    va_end(args);
    axis->value = x ? device.x : device.y;
    axis->minimum = 0;
    axis->maximum = x ? env.fb0_w : env.fb0_h;
    return 0;
}

int main(int argc, char** argv) {
    assert(argc == 2);
    Watch watch;
    assert(ExModule::init(&watch, argv[0]) && watch.ExWatch::init(8, 0) && watch.enter());
    env.fb0_w = env.sm_w = 800;
    env.fb0_h = env.sm_h = 480;
    failedAttach(watch);
    for (size_t spare = 0; spare <= 3; ++spare) {
        for (auto end : {Ending::Release, Ending::Drop, Ending::End, Ending::Short}) {
            saturated(watch, spare, end);
        }
    }
    resync(watch, argv[1]);
    ExApp::but_timer.fini();
    assert(watch.leave() && watch.ExWatch::fini());
    ExModule::fini();
    std::puts("touch_gui PASS");
}
