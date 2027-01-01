/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exmodule.h>
#include "watchnet.h"
#include "corereport.h"
#include "coretest.h"
#include "watch_alloc.h"
#include <atomic>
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

// Accept four requests but drop one socket before replying. The other three
// stay pending, so even one unverified channel must stop a settings change.
static void interrupted(ExWatch& main, WatchNet& net) {
    struct Server {
        ExWatch& main;
        WatchNet& net;
        ExServer server;
        ExSocket peer[WatchNet::Count];
        size_t accepted = 0, received = 0;
        WatchNet::Snapshots views{};
        Server(ExWatch& main, WatchNet& net) : main(main), net(net) {}
        uint32 connect(ExServer* listener, ExIoEvent* event) {
            assert(event->type == ExIoEvent::Readable && accepted < WatchNet::Count);
            assert(listener->accept(peer[accepted++]));
            return Ex_Continue;
        }
        uint32 receive(ExSocket* socket, ExIoEvent* event) {
            if (event->type == ExIoEvent::Opened) return Ex_Continue;
            assert(event->type == ExIoEvent::Readable);
            if (socket->available() < core::HeaderSize + 256) return Ex_Continue;
            assert(socket->skip(core::HeaderSize + 256) == core::HeaderSize + 256);
            if (++received == WatchNet::Count) {
                assert(net.pauseStatus(views) == WatchNet::Pause::Pending);
                socket->close();
                (void)main.setHalt();
            }
            return Ex_Continue;
        }
        uint32 timeout(ExTimer*, ExCbInfo*) { return Ex_Halt; }
    } s(main, net);
    for (auto& socket : s.peer) {
        assert(socket.prepareBuffers(512, 512));
        assert(socket.linkDirect(&s, &Server::receive));
    }
    assert(net.init() && net.pauseChannels(s.views));
    assert(s.server.linkDirect(&s, &Server::connect));
    assert(s.server.listen(&main, ExSockAddr::loopback(0)));
    ExTimer limit;
    limit.init(&main, &s, &Server::timeout);
    limit.start(5000);
    assert(net.syncChannels(s.server.localAddress().getPort(), 10, 256, 1, s.views));
    main.process();
    assert(s.received == WatchNet::Count);
    const uint64 deadline = core::measurementTick() + 2000000U;
    while (net.pauseStatus(s.views) == WatchNet::Pause::Pending) {
        assert(core::measurementTick() < deadline);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    assert(net.pauseStatus(s.views) == WatchNet::Pause::Aborted && !net.pauseChannels(s.views));
    uint64 lost = 0;
    for (const auto& view : s.views) lost += view.unverified;
    assert(lost == 1);
    assert(net.fini());
}

#ifdef COUNT_ALLOC
static void beginMeasurement(WatchNet& net) {
    struct Probe {
        std::atomic<bool> ready{false};
        uint32 entered(ExWatch*, const void*) {
            ready.store(true);
            return Ex_Continue;
        }
    } probe;
    ExCallback signal(&probe, &Probe::entered);
    assert(net.post(signal));
    const uint64 deadline = core::measurementTick() + 2000000U;
    while (!probe.ready.load()) {
        assert(core::measurementTick() < deadline);
        std::this_thread::yield();
    }
    // Synchronize with callback return before destroying the borrowed target.
    assert(net.enter() && net.leave());
    watch_alloc::start();
}

static void endMeasurement() {
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
}
#endif

// The synthetic clock makes exact deadlines and reordered replies repeatable
// on Linux and Windows. No device or sleep is needed for these faults.
static void requestWindow() {
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    using Reply = core::RequestWindow::Reply;
    core::RequestWindow w;
    assert(!w.begin(0) && w.begin(1));
    auto send = [&](uint64_t stamp) {
        core::Header h{core::Kind::Request, 8, w.sent() + 1U, w.session(), stamp};
        assert(w.record(h));
        h.kind = core::Kind::Reply;
        return h;
    };
    const auto first = send(10);
    const auto second = send(20);
    assert(!w.begin(1) && w.occupied() == 2 && w.deadline() == 1010);
    assert(w.acknowledge(second, 30) == Reply::Gap);
    assert(w.acknowledge(second, 30, true) == Reply::Reordered);
    assert(w.acknowledge(second, 30, true) == Reply::Duplicate);
    assert(w.confirmed() == 0 && w.deadline() == 1010);
    assert(w.acknowledge(first, 1009, true) == Reply::Accepted);
    assert(w.confirmed() == 2 && !w.occupied() && !w.deadline());
    assert(w.acknowledge(first, 1009, true) == Reply::Duplicate);

    // A lost UDP request still owns its slot. Later replies cannot move its
    // deadline or release space in a saturated window.
    const auto missing = send(1100);
    for (uint32_t i = 1; i < core::StressMaxWindow; ++i) {
        const auto h = send(1100 + i);
        assert(w.acknowledge(h, 1300, true) == Reply::Reordered);
    }
    assert(!w.record({core::Kind::Request, 8, w.sent() + 1U, w.session(), 1400}));
    assert(!w.expired(2099) && w.expired(2100));
    assert(w.acknowledge(missing, 2100, true) == Reply::Expired);
    assert(w.abandon() == 1 && !w.occupied());
    assert(w.begin(1));
    const auto replacement = send(first.stamp);
    assert(replacement.seq == first.seq && replacement.session != first.session);
    assert(w.acknowledge(first, 80) == Reply::Unexpected);
    auto invalid = replacement;
    ++invalid.stamp;
    assert(w.acknowledge(invalid, 80) == Reply::WrongStamp);
    invalid = replacement;
    ++invalid.size;
    assert(w.acknowledge(invalid, 80) == Reply::Unexpected);
    assert(w.occupied() == 1 && !w.confirmed());
    assert(w.acknowledge(replacement, 81) == Reply::Accepted);
    assert(w.abandon() == 0);
#ifdef COUNT_ALLOC
    endMeasurement();
#endif
}

static void channels(const char* name) {
    static_assert(WatchNet::Count == 4);
    ExWatch mainWatch("Main");
    assert(ExModule::init(&mainWatch, name));
    assert(mainWatch.init(16, 0));
    static WatchNet::Storage storage;
    WatchNet net(storage);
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
#ifdef COUNT_ALLOC
    beginMeasurement(net);
#endif
    for (const auto& stage : stages) {
        // One SET on the shared control pipe starts all four senders.
        configure(server, stage.rate, stage.bytes, stage.window);
        bool draining = false;
        for (;;) {
            assert(core::measurementTick() < deadline && server.poll() && server.port() == port);
            if (draining) {
                const auto state = net.pauseStatus(views);
                assert(state != WatchNet::Pause::Aborted);
                if (state == WatchNet::Pause::Verified) break;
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
#ifdef COUNT_ALLOC
    endMeasurement();
#endif
    assert(net.fini());
    server.requestStop();
    server.stop();
    assert(!server.running() && !server.port() && !server.poll() && server.exitCode() == 0);

    // The same WatchNet can start another session, then stop under load.
    assert(server.startServer() && net.init());
    const auto next = ready(server);
#ifdef COUNT_ALLOC
    beginMeasurement(net);
#endif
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
#ifdef COUNT_ALLOC
    endMeasurement();
#endif
    assert(net.fini());
    server.stop();
    assert(server.exitCode() == 0);
    assert(mainWatch.enter());
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    {
        CoreClient::TitleStorage titleStorage;
        CoreClient title;
        assert(title.init(mainWatch, "[0:0:0:0:0:0:0:1]:5000", &titleStorage));
        // The timer is removed before the loop starts, so no peer is needed.
    }
#ifdef COUNT_ALLOC
    endMeasurement();
#endif
    interrupted(mainWatch, net);
    assert(mainWatch.leave() && mainWatch.fini());
    ExModule::fini();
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
        for (const auto* name : core::SelfTests) {
            if (std::string_view(name) != "tcp") std::printf("PASS %s elapsed_us=1500\n", name);
        }
        std::puts("FAIL tcp errors=1\nSUMMARY pass=11 fail=1 skip=0");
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
    requestWindow();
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
    assert(failed.counts[CoreReport::Pass] == 11 && failed.counts[CoreReport::Fail] == 1);
    assert(failed.rows.back().verdict == CoreReport::Fail);
    assert(std::string_view(failed.rows[0].duration) == "1.5 ms");
    failed.read(test.output(), 0);
    assert(!failed.complete);
    failed.read("PASS watch\r\nSUMMARY pass=12 fail=0 skip=0\r\n", 0);
    assert(!failed.complete && failed.used == 1);
    std::string records;
    for (const auto* name : core::SelfTests) records += std::string("PASS ") + name + "\r\n";
    const std::string summary = "SUMMARY pass=12 fail=0 skip=0\r\n";
    failed.read(records + summary, 0);
    assert(failed.complete);
    failed.read(records + summary + summary, 0);
    assert(!failed.complete);
    for (const auto* bad : {"timer", "unknown"}) {
        std::string invalid = records;
        invalid.replace(invalid.find("watch"), 5, bad);
        failed.read(invalid + summary, 0);
        assert(!failed.complete);
    }
    records.replace(0, 4, "SKIP");
    failed.read(records + "SUMMARY pass=11 fail=0 skip=1\n", 0);
    assert(!failed.complete);
    std::puts("appdemo external appcore tests passed");
}
