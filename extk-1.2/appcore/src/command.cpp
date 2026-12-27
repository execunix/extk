/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "appcore.h"
#include "protocol.h"
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace core {
namespace {

constexpr const char* names[] = {
    "watch", "callback", "timer", "post", "batch", "stream", "memory",
    "tcp", "udp", "local", "fifo", "serial"
};

bool number(std::string_view arg, uint32& value, uint32 lo, uint32 hi) {
    const auto end = arg.data() + arg.size();
    const auto parsed = std::from_chars(arg.data(), end, value);
    return parsed.ec == std::errc() && parsed.ptr == end && value >= lo && value <= hi;
}

bool endpoint(const std::string& arg, Options& o) {
    const auto colon = arg.rfind(':');
    if (colon == std::string::npos || !number(arg.substr(colon + 1), o.port, 1, 65535)) return false;
    o.host = arg.substr(0, colon);
    if (o.host.size() > 2 && o.host.front() == '[' && o.host.back() == ']')
        o.host = o.host.substr(1, o.host.size() - 2);
    return !o.host.empty();
}

bool readIni(const std::string& path, Args& args) {
    std::ifstream input(path);
    if (!input) return false;
    std::string line;
    while (std::getline(input, line)) {
        const auto start = line.find_first_not_of(" \t\r");
        if (start == std::string::npos || line[start] == '#') continue;
        const auto equal = line.find('=', start);
        if (equal == std::string::npos || equal == start) return false;
        const auto value = line.find_first_not_of(" \t\r", equal + 1);
        if (value == std::string::npos) return false;
        const auto keyEnd = line.find_last_not_of(" \t", equal - 1);
        const auto valueEnd = line.find_last_not_of(" \t\r");
        args.push_back("--" + line.substr(start, keyEnd - start + 1));
        args.push_back(line.substr(value, valueEnd - value + 1));
    }
    return !input.bad();
}

// Translate console shorthand into the same options used in scripts.
bool shorthand(Args& args) {
    if (args.empty() || args.front().empty()) return false;
    if (args[0].front() == '-') return true;
    if (args[0] == "selftest") {
        args[0] = "--selftest";
        return true;
    }
    const std::string name = args[0];
    const std::string action = args.size() > 1 ? args[1] : "";
    if (action == "listen" && args.size() == 3) {
        args = {"--server", "--test", name, "--port", args[2]};
    } else if (action == "connect" && args.size() == 4) {
        args = {"--client", "--test", name, "--host", args[2], "--port", args[3]};
    } else if (name == "udp" && action == "bind" && args.size() == 3) {
        args = {"--server", "--test", "udp", "--port", args[2]};
    } else if (name == "udp" && action == "send" && args.size() == 6) {
        args = {"--client", "--test", "udp", "--host", args[2], "--port", args[3],
                "--size", args[4], "--count", args[5]};
    } else if (action == "open" && name == "serial" && args.size() == 4) {
        args = {"--client", "--test", "serial", "--path", args[2], "--baud", args[3]};
    } else if (action == "echo" && args.size() == 4) {
        args = {"--selftest", name, "--size", args[2], "--count", args[3]};
    } else if (name == "timer" && action == "start" && args.size() == 4) {
        args = {"--selftest", name, "--interval", args[2], "--count", args[3]};
    } else if (name == "post" && action == "batch" && args.size() == 4) {
        args = {"--selftest", "batch", "--window", args[2], "--count", args[3]};
    } else if (action == "start" && args.size() == 3) {
        args = {"--selftest", name, "--count", args[2]};
    } else {
        args.insert(args.begin(), "--selftest");
    }
    return true;
}

} // namespace

bool setTraffic(Run& run, std::string_view command) {
    if (!run.opt.consoleTcp || command.substr(0, 4) != "set ") return false;
    command.remove_prefix(4);
    const auto split = command.find(' ');
    if (split == command.npos) return false;
    const auto rate = command.substr(0, split);
    command.remove_prefix(split + 1);
    const auto next = command.find(' ');
    const bool stress = next != command.npos;
    uint32 pps, size, window = 0;
    if (!number(rate, pps, stress ? 0 : 1, stress ? StressMaxRate : 1000) ||
        !number(command.substr(0, next), size, 1, stress ? StressMaxPayload : MaxPayload) ||
        (stress && !number(command.substr(next + 1), window, 1, StressMaxWindow))) return false;
    // The client controls the rate and window. Publish all values together
    // before acknowledging the change and accepting the next frame.
    run.targetPps = pps;
    run.expectedSize = size;
    run.trafficWindow = window;
    return true;
}

void help() {
    std::puts(
        "appcore [--selftest [all|TEST] | --server | --client [HOST:PORT]] [OPTIONS]\n"
        "Tests: watch callback timer post batch stream memory tcp udp local fifo serial\n"
        "  --test TEST   --host IP   --port N   --path NAME   --baud N   --config FILE\n"
        "  --count N     --size 1..4096   --window 1..64   --interval MS   --timeout MS\n"
        "  --workers N   --timers N   --reconnect N   --deadline MS (whole test)\n"
        "  --delay MS    --skip-every N   --disconnect N (network server faults)\n"
        "  --batch FILE  run one command per line. Without arguments, read commands.\n"
        "Console: selftest [TEST], timer start MS COUNT, post start COUNT,\n"
        "  post batch SIZE COUNT, tcp listen PORT, tcp connect HOST PORT,\n"
        "  tcp echo SIZE COUNT, udp bind PORT, udp send HOST PORT SIZE COUNT,\n"
        "  serial open DEVICE BAUD, status, stats, stop, halt, help.\n"
        "While running use status, stats, stop or halt. Servers default to loopback.\n"
        "TCP servers use one network worker by default. --workers 0 uses Main Watch.\n"
        "During tcp listen PORT use set PPS BYTES (1..1000, 1..4096) or\n"
        "  set PPS BYTES WINDOW for stress (0..10000, 1..65536, 1..64, 0 PPS = unlimited).");
}

bool parse(Args args, std::vector<Options>& tests) {
    if (!shorthand(args)) return false;
    if (args[0] == "--config") {
        if (args.size() < 3) return false;
        Args defaults;
        if (!readIni(args[1], defaults)) return false;
        args.erase(args.begin(), args.begin() + 2);
        args.insert(args.begin(), defaults.begin(), defaults.end());
    }
    Options o;
    bool haveRole = false, haveCount = false, havePort = false, haveWorkers = false;
    bool haveInterval = false, haveWindow = false, haveDeadline = false;
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& key = args[i];
        if (key == "--selftest" || key == "--client" || key == "--server") {
            if (haveRole) return false;
            haveRole = true;
            o.role = key == "--client" ? Role::Client : key == "--server" ? Role::Server : Role::Self;
            if (i + 1 < args.size() && args[i + 1].find("--") != 0) {
                if (o.role == Role::Self) o.test = args[++i];
                else if (o.role == Role::Client) {
                    if (!endpoint(args[++i], o)) return false;
                    havePort = true;
                } else return false;
            }
            continue;
        }
        if (++i == args.size() || args[i].empty()) return false;
        const std::string& arg = args[i];
        if (key == "--test") o.test = arg;
        else if (key == "--host") o.host = arg;
        else if (key == "--path") o.path = arg;
        else if (key == "--port") {
            if (!number(arg, o.port, 0, 65535)) return false;
            havePort = true;
        } else if (key == "--count") {
            if (!number(arg, o.count, 0, 1000000000)) return false;
            haveCount = true;
        } else if (key == "--window") {
            if (!number(arg, o.window, 1, 64)) return false;
            haveWindow = true;
        } else if (key == "--workers") {
            if (!number(arg, o.workers, 0, 8)) return false;
            haveWorkers = true;
        } else if (key == "--interval") {
            if (!number(arg, o.interval, 0, 3600000)) return false;
            haveInterval = true;
        } else if (key == "--deadline") {
            uint32 ms = 0;
            if (!number(arg, ms, 1, UINT32_MAX)) return false;
            o.deadline = ms;
            haveDeadline = true;
        } else if (key == "--size") {
            if (!number(arg, o.size, 1, MaxPayload)) return false;
        } else if (key == "--baud") {
            if (!number(arg, o.baud, 1, 4000000)) return false;
        } else if (key == "--timeout") {
            if (!number(arg, o.timeout, 1, 3600000)) return false;
        } else if (key == "--timers") {
            if (!number(arg, o.timers, 1, 4096)) return false;
        } else if (key == "--reconnect") {
            if (!number(arg, o.reconnect, 0, 100000)) return false;
        } else if (key == "--skip-every") {
            if (!number(arg, o.skipEvery, 0, UINT32_MAX)) return false;
        } else if (key == "--disconnect") {
            if (!number(arg, o.disconnect, 0, UINT32_MAX)) return false;
        } else if (key == "--delay") {
            if (!number(arg, o.delay, 0, 3600000)) return false;
        } else return false;
    }
    if (!haveRole) return false;
    if (o.test.empty()) o.test = o.role == Role::Self ? "all" : "tcp";
    if (o.test == "all" && (o.role != Role::Self || !o.path.empty())) return false;
    if (o.role != Role::Server && (o.delay || o.skipEvery || o.disconnect)) return false;
    for (const std::string name : names) {
        if (o.test != "all" && o.test != name) continue;
        Options t = o;
        t.test = name;
        const bool network = name == "tcp" || name == "udp" || name == "local";
        const bool device = name == "fifo" || name == "serial";
        const bool posts = name == "post" || name == "batch";
        if (t.role != Role::Self && !network && !device) return false;
        if (!haveCount) t.count = t.role == Role::Server ? 0 : name == "timer" ? 10 : 100;
        if (!havePort && name == "udp") t.port = 5001;
        if (!t.count && t.role != Role::Server) return false;
        if (!t.port && t.role == Role::Client && name != "local" && !device) return false;
        if (t.role != Role::Self && (device || name == "local") && t.path.empty()) return false;
        if (t.role == Role::Self && !t.path.empty()) return false;
        if ((t.delay || t.skipEvery || t.disconnect) && !network) return false;
        if (t.disconnect && name == "udp") return false;
        if (t.reconnect && (t.role == Role::Server || (name != "tcp" && name != "local"))) return false;
        if (name == "timer") {
            if (!haveInterval) t.interval = 10;
            if (!t.interval) return false;
        }
        if (!haveWorkers) {
            const bool tcpServer = name == "tcp" && t.role == Role::Server;
            t.workers = posts ? 2 : tcpServer ? 1 : 0;
        }
        if ((network || device) && t.workers > 1) {
            if (o.test != "all") return false;
            t.workers = 1;
        }
        if (!haveWindow) t.window = name == "batch" ? 64 : 1;
        if (device && t.window != 1 && o.test != "all") return false;
        if (device) t.window = 1;
        if (!haveDeadline && t.role != Role::Server) {
            const uint64 work = uint64(t.count) * (1U + t.reconnect);
            // A slow peer may legitimately take almost one timeout per request.
            const uint64 base = 10000U + uint64(t.timeout) * 2U;
            const uint64 step = t.interval + (network || device ? t.timeout : 10U);
            t.deadline = base + std::min<uint64>(work, (UINT64_MAX - base) / step) * step;
        }
        tests.push_back(t);
    }
    return !tests.empty();
}

} // namespace core
