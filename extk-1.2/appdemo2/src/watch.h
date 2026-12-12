//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _watch_h_
#define _watch_h_

#include <exdebug.h>
#include <exevent.h>
#include <exwproc.h>
#include <extimer.h>
#include <exwatch.h>
#include <deque>
#include <string>
#include "message.h"

namespace demo2 {

// WatchApp - the gui watch, it runs in the main thread.
//
// ExWatch::init() is called with stacksize 0 so that no thread is created;
// ExMainLoop() drives it. It owns the display, pointer and command sources.
/** @brief 메인 스레드에서 화면, 포인터, 명령 입력을 감시하는 GUI watch. */
class WatchApp : public ExWatch {
private:
    bool fini() = delete;
    bool init(size_t, size_t) = delete;

// Command input. The line assembler, the pending queue and the callback list
// are shared; only the transport that feeds them is per platform. Linux reads
// a FIFO and stdin through epoll, Windows a named pipe through overlapped I/O
// and redirected stdin through a timer.
private:
    /** @brief 입력원 하나의 줄 조립과 대기 명령 실행 상태. */
    struct CommandInput {
        char line[512];
        size_t length = 0;
        size_t pending_count = 0;
        bool discard = false;
#ifdef __linux__
        int32 paused_fd = -1;
#else // __linux__
        bool paused = false;
#endif // __linux__
    };
    /** @brief 입력원과 함께 보관하는 실행 대기 중인 명령 한 줄. */
    struct PendingCommand {
        CommandInput* input;
        std::string line;
    };
    CommandInput stdin_input;
    CommandInput fifo_input;
    std::deque<PendingCommand> pending_commands;
    ExTimer command_timer;
    ExTimer stdin_file_timer;
    void read_commands(CommandInput& input, const char* data, size_t len);
    uint32 on_pending_command(ExTimer* timer, ExCbInfo* info);
    uint32 on_stdin_file(ExTimer* timer, ExCbInfo* info);
    void resume_command_input(CommandInput& input);
    void init_command_input();
    void fini_command_input();
#ifdef __linux__
private:
    bool owns_fifo = false;
    bool read_command_input(CommandInput& input, int32 fd);
#ifdef CONF_X11
    uint32 on_x11(const epoll_event* ev);
    bool x11_window_configured = false;
    ExSize x11_min_size_request{0};
public:
    uint32 configureX11Window(ExWindow* window, ExCbInfo* cbinfo);
    bool startX11Events();
    void drainBufferedX11Events();
private:
#endif // CONF_X11
    uint32 on_ev2dev(const epoll_event* const ev);
    void cancel_touch();
    uint32 on_cmdline(const epoll_event* const ev);
    void fini_fifo();
    void open_fifo();
    int32 app_fifo;     // -1: not open
    int32 fb0dev_fd;    // -1: not open
    int32 ev2dev_fd;    // -1: not open
    int32 ev_serial;    // counts the handled io events, for a trace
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
    int32 get_ev2dev_fd() const { return ev2dev_fd; }
#endif // __linux__
#ifdef WIN32
private:
    // A pipe handle is not a synchronization object: waiting on it never
    // reports "data arrived". The reads are therefore overlapped and the
    // event of the OVERLAPPED is what the gui watch waits on.
    enum class PipeState { Idle, Connecting, Reading };
    HANDLE      pipe_handle = INVALID_HANDLE_VALUE;
    HANDLE      pipe_event = nullptr;
    OVERLAPPED  pipe_ovl{};
    PipeState   pipe_state = PipeState::Idle;
    char        pipe_chunk[512];
    HANDLE      stdin_handle = INVALID_HANDLE_VALUE;
    void open_pipe();
    void close_pipe();
    bool arm_pipe();            // ConnectNamedPipe or ReadFile, whichever is due
    uint32 on_pipe(const epoll_event* ev);
    bool read_command_input(CommandInput& input, HANDLE handle);
    void flush_partial_line(CommandInput& input);
#endif // WIN32
public:
    bool startup();
    bool cleanup();
#ifdef __linux__
    WatchApp() noexcept : ExWatch("Gui")
        , app_fifo(-1), fb0dev_fd(-1), ev2dev_fd(-1), ev_serial(0) {}
#else // __linux__
    WatchApp() noexcept : ExWatch("Gui") {}
#endif // __linux__
};

extern WatchApp gWatchApp;

// The command line callbacks, invoked for every line read from stdin or from
// the application fifo. A callback returns Ex_Break when it took the line.
extern ExCallbackList cmdline_callback_list;

} // namespace demo2

#endif // _watch_h_
