/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "appcore.h"
#include <exmodule.h>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#ifdef WIN32
#include <conio.h>
#include <io.h>
#else
#include <poll.h>
#include <unistd.h>
#endif

namespace core {
namespace {

bool console = false;
bool halt = false;
bool tty = false;

// Read at most one command without blocking the owner on an incomplete pipe
// write. Keep the partial line across transitions from running to idle.
struct Console {
    char text[1024]{};
    size_t used = 0;
    bool overflow = false;
    bool eof = false;

    bool readLine(bool wait) {
        eof = false;
        for (;;) {
            int c;
#ifdef WIN32
            if (tty) {
                if (!wait && !_kbhit()) return false;
                c = _getch();
                if (c == '\b' && used) {
                    --used;
                    std::fputs("\b \b", stdout);
                    continue;
                }
                if (c == '\r') c = '\n';
                if (c == 26) c = EOF;
                else if (c != '\n' && (c < 32 || c > 126)) continue;
                else std::putchar(c);
            } else {
                const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
                DWORD size = 0;
                // Redirected files can be read to EOF. Only pipes need a readiness check.
                if (!wait && GetFileType(input) != FILE_TYPE_DISK) {
                    if (PeekNamedPipe(input, nullptr, 0, nullptr, &size, nullptr)) {
                        if (!size) return false;
                    } else if (GetLastError() != ERROR_BROKEN_PIPE) return false;
                }
                char ch;
                c = ReadFile(input, &ch, 1, &size, nullptr) && size ? static_cast<unsigned char>(ch) : EOF;
            }
#else
            pollfd input{STDIN_FILENO, POLLIN, 0};
            if (!wait && (::poll(&input, 1, 0) != 1 || !(input.revents & (POLLIN | POLLHUP)))) return false;
            unsigned char ch;
            c = ::read(STDIN_FILENO, &ch, 1) == 1 ? ch : EOF;
#endif
            if (c == EOF && !used && !overflow) {
                eof = true;
                return false;
            }
            if (c == '\n' || c == EOF) {
                if (used && text[used - 1] == '\r') --used;
                text[used] = 0;
                if (overflow) std::strcpy(text, "command-too-long");
                used = 0;
                overflow = false;
                return true;
            }
            if (!c || used == sizeof(text) - 1) overflow = true;
            else text[used++] = static_cast<char>(c);
            if (overflow && !wait) return false;
        }
    }
} terminal;

int runTests(ExWatch& main, const Args& args, std::string& last) {
    std::vector<Options> tests;
    if (!parse(args, tests)) {
        std::fputs("Invalid appcore command or options. Use --help.\n", stderr);
        return 2;
    }
    if (console && args.size() == 3 && args[0] == "tcp" && args[1] == "listen")
        tests.front().consoleTcp = true;
    size_t failures = 0, skipped = 0;
    for (const auto& options : tests) {
        const int status = execute(main, options, last);
        if (status == 130 || tests.size() == 1) return status;
        if (status == 77) ++skipped;
        else if (status) ++failures;
    }
    std::printf("SUMMARY pass=%zu fail=%zu skip=%zu\n", tests.size() - failures - skipped, failures, skipped);
    return failures ? 1 : 0;
}

int shell(ExWatch& main, std::istream& input, bool batch) {
    int result = 0;
    console = !batch;
    std::string line, last = "Idle";
    while (!halt) {
        if (console && tty) std::cout << "appcore> " << std::flush;
        if (batch) {
            if (!std::getline(input, line)) break;
        } else {
            if (!terminal.readLine(true)) break;
            line = terminal.text;
        }
        std::istringstream words(line);
        Args args;
        std::string arg;
        while (words >> arg && arg[0] != '#') args.push_back(arg);
        if (args.empty()) continue;
        if (args[0] == "halt" || args[0] == "quit") break;
        if (args[0] == "help" || args[0] == "--help") help();
        else if (args[0] == "status" || args[0] == "stats") std::puts(last.c_str());
        else if (args[0] == "stop") std::puts("Idle");
        else {
            const int status = runTests(main, args, last);
            if (status && (batch || status != 130)) result = status;
            if (batch && status == 130) break;
        }
    }
    return input.bad() ? 2 : result;
}

} // namespace

// Only the test owner polls an interactive console. Redirected input remains
// sequential so a queued command cannot interrupt a preceding finite test.
void checkConsole(Run& run) {
    if (!console || (!tty && (run.opt.role != Role::Server || run.opt.count))) return;
    if (!terminal.readLine(false)) {
        // A parent controlling an ephemeral listener can close its pipe
        // without a final halt. Fixed-port servers keep their old lifetime.
        if (terminal.eof && run.opt.consoleTcp && !run.opt.port) {
            halt = true;
            handleInterrupt(0);
        }
        return;
    }
    const std::string_view command(terminal.text);
    if (command == "stats" || command == "status") reportLive(run);
    else if (command == "stop" || command == "halt" || command == "quit") {
        halt = command != "stop";
        handleInterrupt(0);
    } else if (run.opt.consoleTcp || command.substr(0, 3) == "set") {
        if (setTraffic(run, command)) {
            std::printf("SET tcp %u %u", unsigned(run.targetPps), unsigned(run.expectedSize));
            if (run.trafficWindow) std::printf(" %u", unsigned(run.trafficWindow));
            std::putchar('\n');
        } else if (run.opt.consoleTcp) {
            std::puts("ERROR expected set PPS BYTES (1..1000, 1..4096), "
                      "set PPS BYTES WINDOW (0..10000, 1..65536, 1..64), status, stats, stop or halt");
        } else std::puts("ERROR set requires tcp listen");
        std::fflush(stdout);
    } else std::puts("Running: status, stats, stop, halt");
}

} // namespace core

int main(int argc, char** argv) {
    using namespace core;
    if (argc == 2 && std::string(argv[1]) == "--help") {
        help();
        return 0;
    }
#ifdef WIN32
    tty = _isatty(_fileno(stdin)) != 0;
#else
    tty = isatty(STDIN_FILENO) != 0;
    std::signal(SIGPIPE, SIG_IGN);
#endif
    std::signal(SIGINT, handleInterrupt);
    std::signal(SIGTERM, handleInterrupt);
    ExWatch mainWatch("Main");
    const std::string_view pathname = argc > 0 && argv && argv[0] ? argv[0] : "";
    if (!ExModule::init(&mainWatch, pathname)) return 1;
    int result = 1;
    if (exWatchMain != &mainWatch || exWatchDisp) {
        std::fputs("Unexpected core watch configuration\n", stderr);
    } else if (argc == 1) {
        result = shell(mainWatch, std::cin, false);
    } else if (argc == 3 && std::string(argv[1]) == "--batch") {
        std::ifstream file(argv[2]);
        if (!file) std::perror(argv[2]);
        result = file ? shell(mainWatch, file, true) : 2;
    } else {
        std::string last;
        result = runTests(mainWatch, Args(argv + 1, argv + argc), last);
    }
    ExModule::fini();
    return result;
}
