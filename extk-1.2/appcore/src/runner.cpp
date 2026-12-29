/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "appcore.h"
#include <algorithm>
#include <csignal>
#include <cinttypes>
#include <cstdio>
#include <iomanip>
#include <optional>
#include <sstream>

namespace core {
namespace {

static_assert(std::atomic<bool>::is_always_lock_free);
std::atomic<bool> stop{false};

bool isNetwork(const std::string& name) {
    return name == "tcp" || name == "udp" || name == "local";
}

bool isDevice(const std::string& name) {
    return name == "fifo" || name == "serial";
}

std::string summary(const Run& run, uint64 elapsed) {
    const auto& s = run.stats;
    const char* result = "RUNNING";
    switch (run.result) {
        case Result::Passed: result = "PASS"; break;
        case Result::Failed: result = "FAIL"; break;
        case Result::Skipped: result = "SKIP"; break;
        case Result::Stopped: result = "STOP"; break;
        default: break;
    }
    std::ostringstream out;
    out << result << " " << run.opt.test << " tx=" << s.tx << " rx=" << s.rx
        << " tx_bytes=" << s.txBytes << " rx_bytes=" << s.rxBytes
        << " elapsed_us=" << elapsed << std::fixed << std::setprecision(2);
    if (elapsed) {
        out << " rx_per_s=" << s.rx * 1e6 / elapsed
            << " rx_MiB_s=" << s.rxBytes * (1e6 / 1048576.) / elapsed;
    }
    if (s.samples) {
        out << " samples=" << s.samples << " min_us=" << s.low
            << " avg_us=" << s.total / s.samples << " max_us=" << s.high
            << " p99_upper_us=" << s.p99();
    }
    out << " timeout=" << s.timeouts << " errors=" << s.errors
        << " duplicates=" << s.duplicates << " gaps=" << s.gaps
        << " reconnects=" << s.reconnects << " peak_pending=" << s.peakPending
        << " overflows=" << s.overflows << " post_failures=" << s.postFailures;
    if (s.measured) out << " alloc=" << s.allocations << " free=" << s.frees;
    else out << " alloc=unmeasured";
    if (run.expectedSize) out << " pps=" << run.targetPps << " size=" << run.expectedSize;
    if (run.trafficWindow) out << " window=" << run.trafficWindow;
    if (run.error) out << " errno=" << run.error;
    if (!run.detail.empty()) out << " (" << run.detail << ")";
    return out.str();
}

// The worker owns both ends for a local I/O test. The coordinator does not
// read its statistics or destroy the borrowed context until the worker joins.
struct IoWorker {
    Run& run;
    ExWatch& main;
    uint32 process(uint32) {
        if (isNetwork(run.opt.test)) runNetwork(run);
        else runDevice(run);
        (void)main.setHalt();
        return Ex_Continue;
    }
};

} // namespace

void handleInterrupt(int) {
    stop.store(true, std::memory_order_relaxed);
}

bool interrupted() noexcept {
    return stop.load(std::memory_order_relaxed);
}

void Run::pass() {
    if (cancelled()) return;
    result = Result::Passed;
    (void)watch.setHalt();
}

void Run::fail(const char* why, int code) {
    if (result == Result::Failed || result == Result::Stopped) return;
    result = Result::Failed;
    error = code;
    detail = why;
    ++stats.errors;
    (void)watch.setHalt();
}

void Run::skip(const char* why) {
    result = Result::Skipped;
    detail = why;
    (void)watch.setHalt();
}

// Keep the full test budget in milliseconds. Inferred limits for large
// batches may exceed both the timer's uint32 range and UINT64_MAX / 1000.
uint64 Run::remaining() const noexcept {
    const uint64 elapsed = (measurementTick() - started) / 1000U;
    return elapsed < opt.deadline ? opt.deadline - elapsed : 0;
}

bool Run::cancelled() {
    if (!done() && interrupted()) {
        result = Result::Stopped;
        (void)watch.setHalt();
    }
    if (!done() && opt.deadline && !remaining()) {
        ++stats.timeouts;
        fail("test deadline expired");
    }
    return done();
}

uint32 Run::checkDeadline(ExTimer* timer, ExCbInfo*) {
    // A millisecond-aligned timer can wake early. Always recheck the
    // monotonic clock rather than treating a wakeup as expiration.
    const uint64 left = remaining();
    if (left) timer->start(static_cast<uint32>(std::min<uint64>(left, UINT32_MAX)));
    else (void)cancelled();
    return Ex_Continue;
}

bool Run::checkControl() {
    if (cancelled()) return true;
    checkConsole(*this);
    return cancelled();
}

uint32 Run::poll(ExTimer*, ExCbInfo*) {
    return checkControl() ? Ex_Break : Ex_Continue;
}

void Run::process() {
    if (cancelled()) return;
    ExTimer control, limit;
    control.init(&watch, this, &Run::poll);
    control.start(1, 20);
    if (opt.deadline) {
        limit.init(&watch, this, &Run::checkDeadline);
        checkDeadline(&limit, nullptr);
    }
    const bool measure = isNetwork(opt.test) || isDevice(opt.test);
    if (measure) startAllocations();
    (void)watch.process();
    if (measure) stopAllocations(stats);
    limit.fini();
    control.fini();
}

void reportLive(const Run& run) {
    // Do not allocate formatting buffers inside a measured interval.
    std::printf("RUNNING %s tx=%" PRIu64 " rx=%" PRIu64 " errors=%" PRIu64 " elapsed_us=%" PRIu64,
                run.opt.test.c_str(), uint64_t(run.stats.tx), uint64_t(run.stats.rx),
                uint64_t(run.stats.errors), uint64_t(measurementTick() - run.started));
    if (run.expectedSize) std::printf(" pps=%u size=%u", unsigned(run.targetPps), unsigned(run.expectedSize));
    if (run.trafficWindow) std::printf(" window=%u", unsigned(run.trafficWindow));
    std::putchar('\n');
    std::fflush(stdout);
}

int execute(ExWatch& main, const Options& options, std::string& last) {
    stop.store(false, std::memory_order_relaxed);
    // Main Watch also owns the listener when --workers 0 is selected.
    static ExWatch::Storage<WatchNet::IoCapacity> mainStorage;
    if (!main.init(mainStorage, 0) || !main.enter()) {
        (void)main.fini();
        std::fputs("Cannot initialize Main Watch\n", stderr);
        return 1;
    }
    const bool network = isNetwork(options.test);
    const bool device = isDevice(options.test);
    const bool threaded = (network || device) && options.workers;
    Stats stats;
    // Storage must outlive the worker even when startup fails.
    ExWatch::Storage<WatchNet::IoCapacity> workerStorage;
    std::optional<WatchNet> net;
    std::optional<ExWatch> dev;
    ExWatch* worker = nullptr;
    if (threaded) {
        if (network) worker = &net.emplace();
        else worker = &dev.emplace("Dev");
    }
    Run run(worker ? *worker : main, options, stats);
    if (worker) {
        IoWorker task{run, main};
        worker->hookProcess = ExHookProc(&task, &IoWorker::process);
        if (!worker->init(workerStorage, 4U * 1024U * 1024U)) run.fail("worker startup");
        else {
            (void)main.process();
            if (!worker->fini()) run.fail("worker shutdown");
        }
    } else if (network) runNetwork(run);
    else if (device) runDevice(run);
    else if (options.test == "stream" || options.test == "memory") runStream(run);
    else runWatch(run);
    if (!run.done()) run.fail("test ended without a verdict");
    const uint64 elapsed = measurementTick() - run.started;
    const bool left = main.leave();
    if (!main.fini() || !left) run.fail("Main Watch shutdown");
    last = summary(run, elapsed);
    std::puts(last.c_str());
    std::fflush(stdout);
    if (run.result == Result::Stopped) return 130;
    if (run.result == Result::Skipped) return 77;
    return run.result == Result::Passed ? 0 : 1;
}

} // namespace core
