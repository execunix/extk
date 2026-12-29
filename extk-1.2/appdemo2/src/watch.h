/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __watch_h__
#define __watch_h__

#include <exdebug.h>
#include <exthread.h>
#include <exwproc.h>
#include <extimer.h>
#include <exwatch.h>
#include <extextinput.h>
#include <deque>
#include <string>
#include "inputrecording.h"
#include "message.h"

namespace demo2 {

// The GUI thread owns display devices, widgets and command execution.
class WatchGui : public ExWatch {
private:
    bool fini() = delete;
    bool init(size_t, size_t) = delete;
#ifdef WIN32
    bool dispatchFailed = false;
#endif

#ifdef __linux__
    uint32 on_frame(ExWatch*, const void*);
    ExCallback frameHandler{this, &WatchGui::on_frame};
#endif
    ExTimer command_timer;
    uint32 on_commands(ExWatch*, const void*);
    ExCallback commandsHandler{this, &WatchGui::on_commands};
#ifdef __linux__
#ifdef CONF_X11
    uint32 on_x11(ExWatch*, const epoll_event* ev);
    void postX11(const ExMsg& message);
    std::deque<ExMsg> x11_pending;
    ExCallback x11Handler{this, &WatchGui::on_x11};
    bool x11_window_configured = false;
    ExSize x11_min_size_request{0};
public:
    uint32 configureX11Window(ExWindow* window, ExCbInfo* cbinfo);
    bool startX11Events();
    void drainBufferedX11Events();
private:
#endif // CONF_X11
    uint32 on_ev2dev(ExWatch*, const epoll_event* const ev);
    ExCallback inputHandler{this, &WatchGui::on_ev2dev};
    void cancel_touch();
    int32 fb0dev_fd = -1;    // -1: not open
    int32 ev2dev_fd = -1;    // -1: not open
    int32 ev_serial = 0;    // counts the handled io events, for a trace
    int32 touch_x_axis = 0;
    int32 touch_y_axis = 0;
    ExPoint touch_pos{0};
    ExPoint reported_touch_pos{0};
    bool touch_down = false;
    bool reported_touch_down = false;
    bool touch_sync_lost = false;
    bool open_fb0dev();
    bool open_ev2dev();
public:
    bool postFrame(uint32 session);
    int32 get_ev2dev_fd() const noexcept { return ev2dev_fd; }
#endif // __linux__
public:
    bool postCommands() { return post(commandsHandler); }
    ExCallbackPool<ExCallback, 184> cbpool{*this, "cbpool"};
    ExInputMethod inputMethod;
    // Prepared before the GUI thread starts, then used only by that thread.
    InputRecording recording;
#ifdef WIN32
    void failDispatch() { dispatchFailed = true; (void)setHalt(); }
#endif
    int32 runGui();
    bool startup();
    void cleanup();
    WatchGui() : ExWatch("Gui") {}
};

extern WatchGui gWatchGui;

// Commands run on the GUI thread. Ex_Break marks a line as handled.
extern ExCallbackList cmdline_callback_list;

// The process thread reads at most one chunk per source until the GUI
// acknowledges its last command. Both watches live until after runGui joins.
class WatchApp : public ExWatch {
private:
    /** @brief 입력원 하나의 줄 조립과 대기 명령 실행 상태. */
    struct CommandInput {
        char line[512];
        size_t length = 0;
        std::deque<std::string> lines;
        bool pending = false;
#ifdef __linux__
        int32 paused_fd = -1;
#endif
        bool discard = false;
    };
    CommandInput stdin_input;
    CommandInput fifo_input;
    // Only the GUI consumes active->lines between the two successful posts.
    CommandInput* active = nullptr;
    ExTimer retry_timer;
    ExTimer stdin_file_timer;
    void read_commands(CommandInput& input, const char* data, size_t len);
    void submit(CommandInput& input);
    uint32 on_retry(ExTimer* timer, ExCbInfo* info);
    uint32 on_complete(ExWatch*, const void*);
    ExCallback completeHandler{this, &WatchApp::on_complete};
    uint32 on_stdin_file(ExTimer* timer, ExCbInfo* info);
#ifdef __linux__
    bool owns_fifo = false;
    bool read_command_input(CommandInput& input, int32 fd);
    uint32 on_cmdline(ExWatch*, const epoll_event* const ev);
    ExCallback commandHandler{this, &WatchApp::on_cmdline};
    void fini_fifo();
    void open_fifo();
    int32 app_fifo = -1;     // -1: not open
#else // WIN32
    HANDLE stdin_handle = INVALID_HANDLE_VALUE;
    HANDLE pipe_handle = INVALID_HANDLE_VALUE;
    OVERLAPPED pipe_io{};
    DWORD pipe_error = ERROR_SUCCESS;
    DWORD pipe_count = 0UL;
    bool pipe_connecting = true;
    bool pipe_pending = false;
    char pipe_chunk[512];
    void open_pipe();
    void close_pipe();
    void arm_pipe();
    uint32 on_pipe(ExWatch*, const epoll_event* ev);
    ExCallback pipeHandler{this, &WatchApp::on_pipe};
#endif // __linux__
public:
    int32 runApp();
    bool startup();
    void cleanup();
    WatchApp() : ExWatch("Main") {}
    [[nodiscard]] ExAutoLock guard() const noexcept { return ExAutoLock(mutex); }

    // Timer callback on the GUI thread.
    uint32 on_pending_command(ExTimer* timer, ExCbInfo* info);
};

extern WatchApp gWatchApp;

} // namespace demo2

#endif//__watch_h__
