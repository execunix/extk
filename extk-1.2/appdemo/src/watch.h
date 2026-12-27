/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __watch_h__
#define __watch_h__

#include <exdebug.h>
#include <exevent.h>
#include <exwproc.h>
#include <extimer.h>
#include <exwatch.h>
#include "message.h"
#include "tools.h"
#include "coreclient.h"
#include <memory>

// WatchDev
//
class WatchDev : public ExWatch { // run in watch thread
private:
    // inherit
public:
    bool init() {
        hookStartup = ExHookProc(this, &WatchDev::startup);
        hookProcess = ExHookProc(this, &WatchDev::process);
        hookCleanup = ExHookProc(this, &WatchDev::cleanup);
        return ExWatch::init(16UL, 32U*1024U*1024UL);
    }
    uint32 cleanup(uint32 hook);
    uint32 process(uint32 hook);
    uint32 startup(uint32 hook);
public:
    WatchDev() noexcept : ExWatch("Dev") {}
};

extern WatchDev gWatchDev;

// WatchMap
//
class WatchMap : public ExWatch { // run in watch thread
private:
    // inherit
public:
    // inherit bool init();
public:
    WatchMap() noexcept : ExWatch("Map") {}
};

extern WatchMap gWatchMap;

// WatchNet
//
class WatchNet : public ExWatch { // run in watch thread
private:
    // inherit
public:
    // inherit bool init();
public:
    WatchNet() noexcept : ExWatch("Net") {}
};

extern WatchNet gWatchNet;

// GUI thread. ExApp::runGui owns the watch and its lock.
class WatchGui : public ExWatch {
private:
    bool fini() = delete;
    bool init(size_t, size_t) = delete;
#ifdef WIN32
    bool dispatchFailed = false;
#endif
#ifdef __linux__
    char line[512];
    size_t used = 0;
    void dispatchCommand(const char* prompt, char* command);
#ifdef CONF_X11
    uint32 onX11(ExWatch*, const epoll_event* ev);
    ExCallback x11Handler{this, &WatchGui::onX11};
#else
    uint32 on_ev2dev(ExWatch*, const epoll_event* const ev);
    ExCallback inputHandler{this, &WatchGui::on_ev2dev};
#endif
    int32 fb0dev_fd;
    int32 fb1dev_fd;
    int32 ev2dev_fd;
public:
    void onCommand(char* bytes, size_t size, bool fromFifo);
    int32 get_ev2dev_fd() const noexcept { return ev2dev_fd; }
    ExCallback cbcmdline[4];
    ExCallback frameDelivery; // Queued notifications can outlive the window.
#endif // __linux__
public:
    // Shared by all copied registrations on the GUI thread.
    ExCallbackPool<ExCallback, 212> cbpool{*this, "cbpool"};
    // Written during GUI startup, read by the main thread only after join.
    bool ready = false;
#ifdef WIN32
    void failDispatch() { dispatchFailed = true; (void)setHalt(); }
#endif
    int32 runGui();
    bool startup();
    void cleanup();
#ifdef __linux__
    WatchGui() noexcept : ExWatch("Gui")
        , fb0dev_fd(-1), fb1dev_fd(-1), ev2dev_fd(-1) {}
#else // __linux__
    WatchGui() noexcept : ExWatch("Gui") {
    }
#endif // __linux__
};

extern WatchGui gWatchGui;

// Common I/O on the initial thread. Both watches outlive all posted work.
class WatchApp : public ExWatch {
    ExTimer timerTest;
    std::unique_ptr<CoreClient> coreClient;
#ifdef __linux__
    struct CommandInput {
        int fd = -1;
        size_t size = 0;
        char bytes[512];
    };
    // Each sender owns its own queue. One read per input may be outstanding.
    struct CommandQueue {
        ExTimer timer;
        ExWatch* destination = nullptr;
        ExCallback* callback = nullptr;
        CommandInput* pending[2]{};
        void init(ExWatch& sender, ExWatch& receiver, ExCallback& handler);
        void send(CommandInput& input);
        uint32 retry(ExTimer*, ExCbInfo*);
    };
    CommandInput terminal, fifo;
    CommandQueue deliveries, acknowledgments;
    uint32 on_cmdline(ExWatch*, const epoll_event* ev);
    uint32 deliver(ExWatch*, CommandInput* input);
    uint32 resume(ExWatch*, const CommandInput* input);
    ExCallback commandHandler{this, &WatchApp::on_cmdline};
    ExCallback delivery{this, &WatchApp::deliver};
    ExCallback rearm{this, &WatchApp::resume};
    void fini_fifo();
    void open_fifo();
#endif
#ifdef WIN32
    // Win32 I/O sample. ioAdd() borrows the callbacks until removal.
    void initIomux();
    void finiIomux();
    HANDLE wakeEvent = nullptr;
    HANDLE storageEvent = INVALID_HANDLE_VALUE;
    ExTimer launchInputTimer, signalInputTimer;
    uint32 launchInput(ExTimer*, ExCbInfo*);
    uint32 signalInput(ExTimer*, ExCbInfo*);
    uint32 onWakeEvent(ExWatch*, const epoll_event*);
    uint32 onStorageEvent(ExWatch*, const epoll_event*);
    ExCallback wakeHandler{this, &WatchApp::onWakeEvent};
    ExCallback storageHandler{this, &WatchApp::onStorageEvent};
#endif
public:
    WatchApp() noexcept : ExWatch("Main") {}
    const char* coreStatus() const noexcept { return coreClient ? coreClient->status() : ""; }
    [[nodiscard]] ExAutoLock guard() const noexcept { return ExAutoLock(mutex); }
#ifdef __linux__
    // Borrow the terminal and take ownership of the optional command FIFO.
    void startCommands(int terminalFd, int fifoFd);
#endif
    int32 runApp();
    bool startup();
    void cleanup();
};

extern WatchApp gWatchApp;

extern ExCallbackList cmdline_callback_list;

#endif//__watch_h__
