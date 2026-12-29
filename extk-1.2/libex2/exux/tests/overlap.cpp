/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <extk2.h>
#include <algorithm>
#include <cassert>
#include <cerrno>
#include <cstring>
#include <string>

namespace {

// Port that completes operations when the test says so. It behaves as
// Windows does where the engine depends on it: starting an operation resets
// the shared event, and a completion sets it.
struct FakePort final : ExIoOverlap::Port {
    struct Op {
        void* buffer = nullptr;
        size_t size = 0U;
        uint64 offset = 0U;
        size_t count = 0U;
        int32 result = 0;
        int32 failStart = 0;    // the next start() fails at once with this
        bool now = false;       // the next start() completes at once with count 0
        bool busy = false;
        bool done = false;
        int starts = 0;
    };
    Op ops[2];
    std::string written;
    bool event = false;
    bool lazyCancel = false;    // cancel() completes only once wait() runs
    int cancels = 0;
    int waits = 0;

    int32 start(ExIoOverlap::Op op, void* buffer, size_t size, uint64 offset) noexcept override {
        Op& o = ops[op];
        ++o.starts;
        event = false;
        if (o.failStart != 0) {
            const int32 r = o.failStart;
            o.failStart = 0;
            return r;
        }
        o.buffer = buffer;
        o.size = size;
        o.offset = offset;
        o.busy = true;
        o.done = false;
        if (o.now) {
            o.now = false;
            finish(op, 0U, 0);
        }
        return 0;
    }
    bool finished(ExIoOverlap::Op op) noexcept override { return ops[op].done; }
    int32 result(ExIoOverlap::Op op, size_t& count) noexcept override {
        Op& o = ops[op];
        assert(o.done && o.busy);
        o.busy = false;
        count = o.count;
        return o.result;
    }
    void cancel() noexcept override {
        ++cancels;
        if (!lazyCancel) {
            abort();
        }
    }
    void signal() noexcept override { event = true; }
    void unsignal() noexcept override { event = false; }
    void wait() noexcept override {
        ++waits;
        abort();
    }

    void abort() {
        for (int op = 0; op < 2; ++op) {
            if (ops[op].busy && !ops[op].done) {
                finish(static_cast<ExIoOverlap::Op>(op), 0U, ECANCELED);
            }
        }
    }
    void finish(ExIoOverlap::Op op, size_t count, int32 result) {
        Op& o = ops[op];
        assert(o.busy && !o.done);
        o.count = count;
        o.result = result;
        o.done = true;
        event = true;
    }
    void deliver(const std::string& data) {
        Op& o = ops[ExIoOverlap::Read];
        assert(data.size() <= o.size);
        memcpy(o.buffer, data.data(), data.size());
        finish(ExIoOverlap::Read, data.size(), 0);
    }
    void accept(size_t count, int32 result = 0) {
        Op& o = ops[ExIoOverlap::Write];
        written.append(static_cast<const char*>(o.buffer), std::min(count, o.size));
        finish(ExIoOverlap::Write, count, result);
    }
};

std::string take(ExIoOverlap& io, size_t size) {
    char buffer[64];
    const int64 n = io.read(buffer, std::min<size_t>(size, sizeof(buffer)));
    assert(n >= 0);
    return std::string(buffer, static_cast<size_t>(n));
}

void testRead() {
    FakePort port;
    ExIoOverlap io(port);
    char buffer[8];
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN); // posts the first read
    assert(io.isReading() && port.ops[ExIoOverlap::Read].starts == 1);
    assert(port.ops[ExIoOverlap::Read].size == ExIoOverlap::Chunk);
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN); // still in flight
    assert(port.ops[ExIoOverlap::Read].starts == 1);

    port.deliver("hello");
    assert(port.event);
    assert(io.wake() == 0 && !port.event && !io.isReading());
    assert(take(io, 3) == "hel");
    assert(take(io, 8) == "lo");
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN); // the next read, past the first
    assert(port.ops[ExIoOverlap::Read].offset == 5U);

    port.finish(ExIoOverlap::Read, 0U, EIO);
    assert(io.read(buffer, sizeof(buffer)) == -EIO);
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN); // reading goes on

    port.deliver("");
    assert(io.read(buffer, sizeof(buffer)) == 0); // zero read: end of stream
    assert(io.read(buffer, sizeof(buffer)) == 0);
}

void testEndOfStream() {
    FakePort port;
    ExIoOverlap io(port);
    char buffer[8];
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN);
    port.finish(ExIoOverlap::Read, 0U, ExIoOverlap::EndOfStream);
    assert(io.read(buffer, sizeof(buffer)) == 0);

    FakePort refused;
    ExIoOverlap other(refused);
    refused.ops[ExIoOverlap::Read].failStart = ExIoOverlap::EndOfStream;
    assert(other.read(buffer, sizeof(buffer)) == 0); // a closed pipe at once
}

// A device whose reads time out completes reads of 0 bytes: post again a few
// times, then set the event so the watch calls back.
void testZeroReadRetry() {
    FakePort port;
    ExIoOverlap io(port);
    io.setZeroReadEof(false);
    char buffer[8];
    port.ops[ExIoOverlap::Read].now = true; // the first read times out at once
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN);
    assert(port.ops[ExIoOverlap::Read].starts == 2 && io.isReading());
    port.deliver("late");
    assert(take(io, 8) == "late");

    // Every start completes at once with nothing.
    struct TimingOut final : ExIoOverlap::Port {
        int starts = 0;
        bool event = false;
        int32 start(ExIoOverlap::Op, void*, size_t, uint64) noexcept override {
            ++starts;
            event = false;
            return 0;
        }
        bool finished(ExIoOverlap::Op) noexcept override { return true; }
        int32 result(ExIoOverlap::Op, size_t& count) noexcept override {
            count = 0U;
            return 0;
        }
        void cancel() noexcept override {}
        void signal() noexcept override { event = true; }
        void unsignal() noexcept override { event = false; }
        void wait() noexcept override {}
    } timingOut;
    ExIoOverlap idle(timingOut);
    idle.setZeroReadEof(false);
    assert(idle.read(buffer, sizeof(buffer)) == -EAGAIN);
    assert(timingOut.starts == 4 && timingOut.event);
    idle.setZeroReadEof(true);
    assert(idle.read(buffer, sizeof(buffer)) == 0);
}

void testWrite() {
    FakePort port;
    ExIoOverlap io(port);
    assert(io.write("abcdef", 6U) == 6);
    assert(io.isWriting() && io.hasOutput());
    assert(io.write("x", 1U) == -EAGAIN);
    assert(port.ops[ExIoOverlap::Write].starts == 1);

    port.accept(4U); // a short write: the rest goes next
    assert(io.wake() == 0);
    assert(io.isWriting() && port.ops[ExIoOverlap::Write].starts == 2);
    assert(port.ops[ExIoOverlap::Write].size == 2U && port.ops[ExIoOverlap::Write].offset == 4U);
    port.accept(2U);
    assert(io.wake() == 0 && !io.hasOutput());
    assert(port.written == "abcdef");

    std::string big(ExIoOverlap::Chunk + 10U, 'z');
    assert(io.write(big.data(), big.size()) == static_cast<int64>(ExIoOverlap::Chunk));
    port.accept(ExIoOverlap::Chunk);
    assert(io.write(big.data(), 10U) == 10);
    assert(port.ops[ExIoOverlap::Write].offset == 6U + ExIoOverlap::Chunk);
    port.accept(10U);
    assert(io.wake() == 0 && !io.hasOutput());
    assert(io.write("", 0U) == 0);
}

void testWriteErrors() {
    FakePort port;
    ExIoOverlap io(port);
    assert(io.write("abc", 3U) == 3);
    port.accept(0U, EPIPE);
    assert(io.wake() == EPIPE && !io.hasOutput());
    assert(io.wake() == 0); // reported once

    assert(io.write("abc", 3U) == 3);
    port.accept(0U); // took nothing: would spin
    assert(io.wake() == EIO);

    assert(io.write("abc", 3U) == 3);
    port.accept(0U, ExIoOverlap::EndOfStream);
    assert(io.write("d", 1U) == -EPIPE); // the next write reports it

    port.ops[ExIoOverlap::Write].failStart = EBADF;
    assert(io.write("abc", 3U) == -EBADF && !io.hasOutput());

    // The rest of a short write fails to start: wake() reports it.
    assert(io.write("abcdef", 6U) == 6);
    port.ops[ExIoOverlap::Write].failStart = ENODEV;
    port.accept(2U);
    assert(io.wake() == ENODEV && !io.hasOutput());
}

// Starting one operation resets the shared event. If the other one already
// finished, the engine sets it again, or its completion would be lost.
void testSharedEvent() {
    FakePort port;
    ExIoOverlap io(port);
    char buffer[8];
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN);
    port.deliver("in");
    assert(port.event);
    assert(io.write("out", 3U) == 3); // collects the read, then starts the write
    assert(port.event);              // the finished read is not lost
    assert(take(io, 8) == "in");

    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN);
    port.accept(3U);
    assert(port.event);
    assert(io.wake() == 0 && !port.event);
    assert(io.isReading() && !io.isWriting());

    // A write that read() collects makes room for more output: the read it
    // then posts must not swallow that.
    port.deliver("x");
    assert(io.wake() == 0);
    assert(io.write("ab", 2U) == 2);
    port.accept(2U);
    assert(take(io, 8) == "x");
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN); // collects the write, posts a read
    assert(port.event && !io.hasOutput());
    assert(io.wake() == 0 && !port.event);
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN); // nothing new: no extra wakeup
    assert(!port.event);
}

void testCancel() {
    FakePort port;
    ExIoOverlap io(port);
    char buffer[8];
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN);
    assert(io.write("abc", 3U) == 3);
    io.cancel();
    assert(port.cancels == 1 && port.waits == 0);
    assert(!io.isReading() && !io.hasOutput());

    // The OS lets go only later: cancel() waits for it.
    port.lazyCancel = true;
    assert(io.read(buffer, sizeof(buffer)) == -EAGAIN);
    assert(port.ops[ExIoOverlap::Read].offset == 0U); // cancel() forgot the offsets
    io.cancel();
    assert(port.cancels == 2 && port.waits == 1 && !io.isReading());

    io.cancel(); // nothing in flight: the OS is not asked
    assert(port.cancels == 2);
}

} // namespace

void testOverlap() {
    testRead();
    testEndOfStream();
    testZeroReadRetry();
    testWrite();
    testWriteErrors();
    testSharedEvent();
    testCancel();
}
