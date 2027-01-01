/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// Deferred packet delivery, fixed storage and fairness. No display required.
#include <excu2.h>
#include "watch_alloc.h"
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstring>
#ifdef __linux__
#include <sys/socket.h>
#include <unistd.h>
#endif

#ifdef NDEBUG
#error Run with assertions enabled
#endif

namespace {
struct TestWatch final : ExWatch {
    TestWatch() : ExWatch("stream-fixed") {}
    // Run one timer without polling for socket readiness.
    void timersOnly() { (void)timerset.invoke(ExGetTickCount() + 2000U, 1U); }
};

void startCounting() {
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
}

void stopCounting() {
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
}

struct Sink {
    ExLife life;
    ExWeakLife lifetime() const { return life.weak(); }
    size_t drained = 0, dropped = 0, received = 0, timeouts = 0;
    size_t expirations = 0;
    char copy[16]{};
    uint32 whole(ExStream*, ExIoPacket* packet) {
        packet->length = packet->available;
        return Ex_Continue;
    }
    uint32 event(ExStream* stream, ExIoEvent* e) {
        if (e->type == ExIoEvent::Readable) {
            assert(received + e->size <= sizeof copy);
            assert(stream->read(copy + received, e->size) == e->size);
            received += e->size;
        } else if (e->type == ExIoEvent::Drained) {
            ++drained;
        } else if (e->type == ExIoEvent::Timeout) {
            ++timeouts;
        } else if (e->type == ExIoEvent::Expired) {
            ++expirations;
        } else {
            assert(e->type == ExIoEvent::Dropped && e->error == EMSGSIZE);
            ++dropped;
        }
        return Ex_Continue;
    }
};

struct Packets final : ExDatagram {
    size_t quota = 0U;
    bool countOnly = false;
    size_t interrupts = 0;
    int64 writeSome(const void* bytes, size_t size) override {
        if (interrupts) {
            --interrupts;
            return -EINTR;
        }
        if (!quota) return -EAGAIN;
        --quota;
        return countOnly ? static_cast<int64>(size) : ExDatagram::writeSome(bytes, size);
    }
    void pump(uint32 events) { (void)onReady(events); }
    void prepare(ExWatch& watch, Sink& sink, size_t records) {
        assert(prepareBuffers(8, 8, records));
        assert(open(&watch, ExSockAddr::loopback(0)));
        assert(linkFramer(&sink, &Sink::whole).linked());
        assert(link(&sink, &Sink::event).linked());
        assert(!prepareBuffers(1, 1) && getError() == EBUSY);
    }
    void receive(const Sink& sink, size_t bytes, size_t drops) {
        const uint64 start = ExGetTickCount();
        while (sink.received < bytes || sink.dropped < drops) {
            assert(ExGetTickCount() - start < 2000000ULL);
            pump(EPOLLIN);
        }
    }
};

void testPeers(TestWatch& watch) {
    Sink source, first, second;
    Packets out, a, b;
    assert(!out.prepareBuffers(8, 8, 0) && out.getError() == EINVAL);
    out.prepare(watch, source, 3);
    a.prepare(watch, first, 1);
    b.prepare(watch, second, 1);
    const ExSockAddr one = a.localAddress(), two = b.localAddress();
    startCounting();
    out.setPeer(one);
    assert(out.write("123", 3)); // defer the write directed at a
    out.setPeer(two);
    assert(out.write("456", 3));
    assert(!out.write("abc", 3) && out.getError() == ENOBUFS);
    out.quota = 1;
    out.pump(EPOLLOUT);
    assert(out.pending() == 3 && out.pendingRecords() == 1);
    out.setPeer(one);
    assert(out.write("7890", 4)); // wraps the byte ring
    out.setPeer(two);
    assert(out.write("A", 1));    // wraps the record indices
    assert(!out.write("", 0) && out.getError() == ENOBUFS);
    assert(out.peakPending() == 8 && out.peakRecords() == 3);
    assert(out.outputOverflows() == 2 && !source.drained);
    out.quota = 3;
    out.pump(EPOLLOUT);
    assert(!out.pending() && !out.pendingRecords() && source.drained == 1);
    a.receive(first, 7, 0);
    b.receive(second, 4, 0);
    assert(memcmp(first.copy, "1237890", 7) == 0);
    assert(memcmp(second.copy, "456A", 4) == 0);

    // Neither the physical nor the logical limit may allow a truncated
    // prefix to be interpreted as a complete frame.
    // Let the original idle deadline pass without running the timer.
    // Receiving a datagram, even one we drop, must postpone the timeout.
    static constexpr uint32 idleMs = 100U;
    const auto waitIdle = [] {
        const uint64 start = ExGetTickCount();
        while (ExGetTickCount() - start < idleMs * 1000U) (void)exmsleep(5U);
    };
    a.setWaitTimeout(idleMs);
    assert(a.getExpireTime() == 0U);
    a.setExpireTime(idleMs);
    waitIdle();
    assert(out.sendTo("abcdefghi", 9, one) == 9);
    a.receive(first, 7, 1);
    watch.timersOnly();
    watch.timersOnly(); // the idle deadline must have moved
    assert(!first.timeouts && first.expirations == 1);
    waitIdle();
    // refresh() postpones Expired but leaves the idle deadline unchanged.
    a.refresh();
    watch.timersOnly();
    watch.timersOnly(); // the previous expiration deadline no longer applies
    assert(first.timeouts == 1 && first.expirations == 1);
    a.setWaitTimeout(0);
    a.setBufferLimits(3, 8);
    assert(out.sendTo("abcd", 4, one) == 4);
    assert(out.sendTo("OK", 2, one) == 2);
    a.receive(first, 9, 2);
    assert(memcmp(first.copy, "1237890OK", 9) == 0 && a.isOpen());
    waitIdle();
    // Neither a successful send nor an unvalidated Readable moves the deadline.
    assert(a.sendTo("tx", 2, two) == 2);
    assert(out.sendTo("?", 1, one) == 1);
    a.receive(first, 10, 2);
    watch.timersOnly();
    assert(first.expirations == 2);
    a.close();
    waitIdle();
    watch.timersOnly();
    assert(a.getExpireTime() == idleMs && first.expirations == 2);
    assert(a.open(&watch, ExSockAddr::loopback(0)));
    watch.timersOnly();
    assert(first.expirations == 2);
    a.setWaitTimeout(idleMs);
    waitIdle();
    // A shared timer must still deliver both elapsed deadlines.
    watch.timersOnly();
    watch.timersOnly();
    assert(first.expirations == 3 && first.timeouts == 2);
    waitIdle(); // without refresh(), both events repeat
    watch.timersOnly();
    watch.timersOnly();
    assert(first.expirations == 4 && first.timeouts == 3);
    a.setExpireTime(0);
    assert(!a.getExpireTime() && a.getWaitTimeout() == idleMs);
    a.refresh(); // a disabled interval stays disabled
    waitIdle();
    watch.timersOnly();
    watch.timersOnly();
    assert(first.expirations == 4 && first.timeouts == 4);
    a.setWaitTimeout(0);
    stopCounting();
}

void testEmpty(ExWatch& watch) {
    Sink source;
    Packets out;
    out.countOnly = true;
    constexpr size_t slots = ExStream::FlushRecords + 1;
    out.prepare(watch, source, slots);
    startCounting();
    for (size_t i = 0; i < slots; ++i) assert(out.write(nullptr, 0));
    assert(!out.pending() && out.pendingRecords() == slots);
    assert(!out.write(nullptr, 0) && out.getError() == ENOBUFS);
    out.quota = slots;
    out.pump(EPOLLOUT);
    assert(!out.pending() && out.pendingRecords() == 1 && !source.drained);
    out.pump(EPOLLOUT);
    assert(!out.pendingRecords() && source.drained == 1);
    out.interrupts = ExStream::FlushRecords + 1;
    out.quota = 1;
    assert(out.write("x", 1) && out.pendingRecords() == 1 && out.interrupts == 1);
    out.pump(EPOLLOUT);
    assert(!out.pendingRecords() && source.drained == 2);
    assert(out.write("x", 1) && out.pendingRecords() == 1);
    out.close();
    assert(!out.pendingRecords() && !out.pending());
    stopCounting();
}

#ifdef __linux__
struct HalfClosed final : ExSocket {
    unsigned drained = 0U, closed = 0U;
    bool defer = true;
    int64 writeSome(const void* bytes, size_t size) override {
        return defer ? -EAGAIN : ExSocket::writeSome(bytes, size);
    }
    void pump(uint32 events) { (void)onReady(events); }
    uint32 event(ExStream*, ExIoEvent* e) {
        if (e->type == ExIoEvent::Drained) {
            assert(!drained && !closed && !pending());
            ++drained;
        } else {
            assert(e->type == ExIoEvent::Closed && drained == 1 && !closed);
            ++closed;
        }
        return Ex_Continue;
    }
};

void testHalfClose(TestWatch& watch) {
    int fds[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0);
    HalfClosed out;
    char data[2 * ExStream::FlushBytes];
    for (size_t i = 0; i < sizeof data; ++i) data[i] = static_cast<char>(i);
    assert(out.prepareBuffers(8, sizeof data));
    assert(out.adopt(&watch, fds[0]));
    assert(out.linkDirect(&out, &HalfClosed::event));
    startCounting();
    assert(out.write(data, sizeof data) && out.pending() == sizeof data);
    assert(shutdown(fds[1], SHUT_WR) == 0);
    out.defer = false;
    out.pump(EPOLLOUT | EPOLLIN);
    assert(out.getState() == ExStream::Closing && out.pending() >= ExStream::FlushBytes);
    // The peer's EOF already started draining before our first request.
    const size_t pending = out.pending();
    out.flushAndClose();
    assert(out.getState() == ExStream::Closing && out.pending() == pending);
    // Delay the peer's first read until the voluntary retry. Tiny send
    // buffers can still block, so let the peer drain while writes continue.
    watch.timersOnly();
    size_t received = 0;
    for (unsigned i = 0; i < 1024U; ++i) {
        char bytes[4096];
        const auto n = recv(fds[1], bytes, sizeof bytes, MSG_DONTWAIT);
        if (!n) break;
        if (n > 0) {
            const auto size = static_cast<size_t>(n);
            assert(received + size <= sizeof data && !memcmp(data + received, bytes, size));
            received += size;
        } else {
            assert(errno == EAGAIN || errno == EWOULDBLOCK);
        }
        if (out.isOpen()) out.pump(EPOLLOUT);
    }
    assert(received == sizeof data && out.drained == 1 && out.closed == 1);
    out.unlinkReceiver();
    assert(::close(fds[1]) == 0);
    stopCounting();
}

struct CountingStream final : ExStream {
    size_t count = 0, step = 1;
    int64 writeSome(const void*, size_t size) override {
        const size_t n = std::min(size, step);
        count += n;
        return static_cast<int64>(n);
    }
    void pump() { (void)onReady(EPOLLOUT); }
};

void testImmediateBudget(TestWatch& watch) {
    int fds[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0);
    CountingStream stream;
    Sink sink;
    char data[ExStream::FlushBytes + 1]{};
    assert(stream.prepareBuffers(0, sizeof data));
    assert(stream.adopt(&watch, fds[0], ExStream::WriteOnly));
    assert(stream.link(&sink, &Sink::event).linked());
    startCounting();
    assert(stream.write(data, ExStream::FlushRecords + 1));
    assert(stream.count == ExStream::FlushRecords && stream.pending() == 1);
    stream.pump();
    assert(stream.pending() == 0 && sink.drained == 1);
    stream.step = sizeof data;
    stream.count = 0;
    assert(stream.write(data, sizeof data));
    assert(stream.count == ExStream::FlushBytes && stream.pending() == 1);
    watch.timersOnly();
    assert(stream.pending() == 0 && sink.drained == 2);
    assert(stream.write(data, ExStream::FlushBytes) && !stream.pending() && sink.drained == 2);
    stream.close();
    assert(::close(fds[1]) == 0);
    stopCounting();
}

struct Bytes final : ExStream {
    size_t quota = 0U, written = 0U;
    char copy[16]{};
    int64 writeSome(const void* bytes, size_t size) override {
        if (!quota) return -EAGAIN;
        const size_t n = std::min(size, quota);
        assert(written + n <= sizeof copy);
        memcpy(copy + written, bytes, n);
        written += n;
        quota -= n;
        return static_cast<int64>(n);
    }
    void pump(uint32 events) { (void)onReady(events); }
};

void testBytes(ExWatch& watch) {
    int fds[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0);
    Bytes stream;
    assert(stream.prepareBuffers(8, 8));
    assert(stream.adopt(&watch, fds[0]));
    assert(!stream.recordCapacity() && stream.inputCapacity() == 8 && stream.outputCapacity() == 8);
    startCounting();
    stream.quota = 2;
    assert(stream.write("abcdef", 6) && stream.pending() == 4);
    stream.quota = 3;
    stream.pump(EPOLLOUT);
    stream.setBufferLimits(100, 100);
    assert(stream.pending() == 1 && stream.write("ghijklm", 7));
    assert(!stream.write("n", 1) && stream.getError() == ENOBUFS);
    stream.quota = 8;
    stream.pump(EPOLLOUT);
    assert(!stream.pending() && stream.written == 13);
    assert(memcmp(stream.copy, "abcdefghijklm", 13) == 0);

    assert(::write(fds[1], "123456", 6) == 6);
    stream.pump(EPOLLIN);
    assert(stream.skip(4) == 4);
    assert(::write(fds[1], "789ABC", 6) == 6);
    stream.pump(EPOLLIN);
    char copy[8];
    assert(stream.peek(copy, 4, 2) == 4 && memcmp(copy, "789A", 4) == 0);
    stream.close();
    assert(!stream.prepareBuffers(2, 2) && stream.getError() == EBUSY);
    assert(stream.read(copy, 8) == 8 && memcmp(copy, "56789ABC", 8) == 0);
    assert(::close(fds[1]) == 0);
    stopCounting();
}
#endif
} // namespace

int main(int, char** argv) {
    TestWatch watch;
    assert(ExModule::init(&watch, argv[0]));
    assert(watch.init(16, 0) && watch.enter());
    testPeers(watch);
    testEmpty(watch);
#ifdef __linux__
    testBytes(watch);
    testImmediateBudget(watch);
    testHalfClose(watch);
#endif
    assert(watch.leave() && watch.fini());
    ExModule::fini();
    std::puts("Fixed stream queues, limits, peer isolation and reuse passed");
}
