/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "watchnet.h"
#include "corereport.h"
#include "coretest.h"
#include <cassert>
#include <cstdlib>
#include <iterator>
#include <string_view>
#include <thread>

#ifdef NDEBUG
#error Tests require assertions
#endif

static void environment(const char* name, const char* value) {
#ifdef WIN32
    assert(_putenv_s(name, value) == 0);
#else
    assert(setenv(name, value, 1) == 0);
#endif
}

static CoreReport run(CoreTest& test) {
    assert(test.start());
    assert(!test.start() && !test.startServer() && !test.port());
    while (test.poll()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
    assert(!test.running() && test.error().empty());
    CoreReport report;
    report.read(test.output(), test.exitCode());
    assert(report.complete);
    return report;
}

static unsigned short ready(CoreTest& test) {
    assert(test.running() && !test.port());
    while (!test.port()) {
        assert(test.poll());
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    assert(test.poll() && test.error().empty());
    assert(test.output().find("READY tcp " + std::to_string(test.port())) != std::string::npos);
    return test.port();
}

static void configure(CoreTest& test, unsigned rate, unsigned bytes, unsigned window = 0) {
    assert(test.configure(rate, bytes, window) && test.configuring());
    while (test.configuring()) {
        assert(test.poll());
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    assert(test.rate() == rate && test.packetSize() == bytes);
    assert(test.window() == window);
    assert(test.configure(rate, bytes, window) && !test.configuring());
}

static void channels(const char* name) {
    static_assert(WatchNet::Count == 4);
    ExWatch mainWatch("Main");
    assert(ExInitProcess(&mainWatch, name));
    assert(mainWatch.init(16, 0));
    WatchNet net;
    CoreTest server;
    assert(server.startServer() && net.init());
    const auto port = ready(server);
    assert(!server.start() && !server.startServer() && server.port() == port);
    assert(!server.rate() && !server.packetSize());

    struct Stage {
        unsigned rate, bytes, window, minimum;
    };
    static constexpr Stage stages[] = {
        {1, 1, 0, 1},
        {1000, core::MaxPayload, 0, 100},
        {10000, 256, 32, 200},
        {0, core::StressMaxPayload, 64, 128},
        {0, 1, 1, 64},
        {10, 256, 0, 2},
    };
    const uint64 deadline = core::measurementTick() + 30000000U;
    uint64 counts[WatchNet::Count]{}, sizes[WatchNet::Count]{};
    WatchNet::Snapshots views{};
    for (const auto& stage : stages) {
        // One SET on the shared control pipe starts all four senders.
        configure(server, stage.rate, stage.bytes, stage.window);
        bool draining = false;
        for (;;) {
            assert(core::measurementTick() < deadline && server.poll() && server.port() == port);
            if (draining) {
                if (net.pauseChannels(views)) break;
            } else {
                assert(net.syncChannels(port, server.rate(), server.packetSize(),
                                        stage.window ? stage.window : 1, views));
                draining = true;
                for (size_t i = 0; i < views.size(); ++i) {
                    assert(!views[i].errors);
                    if (views[i].received - counts[i] < stage.minimum) draining = false;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        // Check every retained reply after all four request windows drained.
        for (size_t i = 0; i < views.size(); ++i) {
            const auto& log = views[i];
            assert(!log.errors && log.state == CoreClient::Trace::Online);
            assert(log.receivedBytes - sizes[i] == (log.received - counts[i]) * stage.bytes);
            assert(log.totalUs > 0);
            const uint64 first = log.received > log.replies.size() ? log.received - log.replies.size() : 0;
            for (uint64 n = first < counts[i] ? counts[i] : first; n < log.received; ++n) {
                const auto& reply = log.replies[n % log.replies.size()];
                assert(reply.seq == n + 1 && reply.bytes == stage.bytes);
            }
            counts[i] = log.received;
            sizes[i] = log.receivedBytes;
        }
    }
    assert(net.fini());
    server.requestStop();
    server.stop();
    assert(!server.running() && !server.port() && !server.poll() && server.exitCode() == 0);

    // The same WatchNet can start another session, then stop under load.
    assert(server.startServer() && net.init());
    const auto next = ready(server);
    configure(server, 0, core::StressMaxPayload, 64);
    views = {};
    for (;;) {
        assert(core::measurementTick() < deadline && server.poll());
        assert(net.syncChannels(next, server.rate(), server.packetSize(), server.window(), views));
        size_t online = 0;
        for (const auto& log : views) {
            assert(!log.errors);
            if (log.received && log.receivedBytes == log.received * core::StressMaxPayload) ++online;
        }
        if (online == views.size()) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    assert(net.fini());
    server.stop();
    assert(server.exitCode() == 0);
    assert(mainWatch.fini());
    ExFiniProcess();
}

static bool command(std::string_view expected) {
    char line[128];
    return std::fgets(line, sizeof(line), stdin) && std::string_view(line) == expected;
}

static int fakeServer(const std::string_view mode) {
    // The executable doubles as a child to verify the command channel.
    if (mode == "selftest") {
        if (!command("selftest\n")) return 2;
        for (int i = 0; i < 5000; ++i) std::puts("diagnostic line");
        for (int i = 0; i < 10; ++i) std::printf("PASS test%d elapsed_us=1500\n", i);
        std::puts("FAIL tcp errors=1\nSKIP local\nSUMMARY pass=10 fail=1 skip=1");
        return 1;
    }
    if (!command("tcp listen 0\n")) return 2;
    if (mode == "exit") return 1;
    std::puts("diagnostic READY tcp 123\nREADY udp 5555");
    std::fputs("READY tcp 43", stdout);
    std::fflush(stdout);
    std::this_thread::sleep_for(std::chrono::milliseconds(40));
    std::puts(mode == "bad-port" ? "2100" : "210");
    std::fflush(stdout);
    if (mode == "bad-window") {
        if (!command("set 0 65536 64\n")) return 2;
        std::puts("SET tcp 0 65536 63");
        std::fflush(stdout);
        return command("halt\n") ? 0 : 2;
    }
    if (!command("set 10 256\n")) return 2;
    if (mode == "rejected") std::puts("ERROR set");
    else {
        std::fputs("SET tcp 10 25", stdout);
        std::fflush(stdout);
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        std::puts(mode == "bad-ack" ? "5" : "6");
    }
    std::fflush(stdout);
    return command("halt\n") ? 0 : 2;
}

int main(int argc, char** argv) {
    if (const auto* mode = std::getenv("APPDEMO_TEST_SERVER"))
        return argc == 1 ? fakeServer(mode) : 2;
    CoreTest test;
    environment("APPDEMO_APPCORE", "");
    channels(argv[0]);
    const auto actual = run(test);
    assert(test.exitCode() == 0 && actual.counts[CoreReport::Fail] == 0);
    assert(actual.counts[CoreReport::Pass] + actual.counts[CoreReport::Skip] == 12);
    assert(test.start());
    test.stop();
    assert(!test.running() && !test.poll());

    environment("APPDEMO_APPCORE", "missing-appcore-test-file");
    assert(!test.start() && !test.error().empty() && test.output().empty());
    assert(!test.startServer() && !test.error().empty() && !test.port());
    environment("APPDEMO_APPCORE", argv[0]);
    environment("APPDEMO_TEST_SERVER", "split");
    assert(test.startServer() && ready(test) == 43210);
    configure(test, 10, 256);
    test.stop();
    assert(test.exitCode() == 0);
    for (const char* mode : {"bad-ack", "rejected", "bad-window"}) {
        environment("APPDEMO_TEST_SERVER", mode);
        assert(test.startServer() && ready(test) == 43210);
        if (std::string_view(mode) == "bad-window") assert(test.configure(0, 65536, 64));
        else assert(test.configure(10, 256));
        while (test.poll()) {
            assert(!test.packetSize());
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        assert(!test.running() && !test.error().empty());
    }
    for (const char* mode : {"bad-port", "exit"}) {
        environment("APPDEMO_TEST_SERVER", mode);
        assert(test.startServer());
        while (test.poll()) {
            assert(!test.port());
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        assert(!test.port() && !test.running() && !test.error().empty());
    }
    environment("APPDEMO_TEST_SERVER", "selftest");
    auto failed = run(test);
    assert(test.exitCode() == 1 && test.output().size() <= 64U * 1024U);
    assert(failed.counts[CoreReport::Pass] == 10 && failed.counts[CoreReport::Fail] == 1);
    assert(failed.rows[10].verdict == CoreReport::Fail && failed.rows[11].verdict == CoreReport::Skip);
    assert(std::string_view(failed.rows[0].duration) == "1.5 ms");
    failed.read(test.output(), 0);
    assert(!failed.complete);
    failed.read("PASS watch\r\nSUMMARY pass=12 fail=0 skip=0\r\n", 0);
    assert(!failed.complete && failed.used == 1);
    std::puts("appdemo external appcore tests passed");
}
