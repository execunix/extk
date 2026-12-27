/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Caller-owned storage, including construction, direct binding and reopen.
#include <excore.h>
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
using Buffers = ExStream::Buffers;

// Adjacent, disjoint byte ranges must work. Use non-power-of-two capacities
// and a guard on each side of the arrays supplied to the transport.
struct Storage {
    uint8 bytes[23]{};
    size_t lengths[5]{};
    ExSockAddr destinations[5];

    Storage() {
        bytes[0] = bytes[22] = 0xDA;
        lengths[0] = lengths[4] = SIZE_MAX;
        destinations[0].setSize(1);
        destinations[4].setSize(1);
    }
    Buffers buffers() {
        return {bytes + 1, 7, bytes + 8, 7, lengths + 1, 3, bytes + 15, 7, destinations + 1, 3};
    }
    void check() const {
        assert(bytes[0] == 0xDA && bytes[22] == 0xDA);
        assert(lengths[0] == SIZE_MAX && lengths[4] == SIZE_MAX);
        assert(destinations[0].size() == 1 && destinations[4].size() == 1);
    }
};

struct Datagram final : ExDatagram {
    size_t quota = 0;
    size_t attempts = 0;
    int64 writeSome(const void* data, size_t size) override {
        ++attempts;
        if (!quota) return -EAGAIN;
        --quota;
        return ExDatagram::writeSome(data, size);
    }
    void flush(size_t count) {
        quota = count;
        (void)onReady(EPOLLOUT);
        assert(!quota);
    }
    void receive() { (void)onReady(EPOLLIN); }
};

struct Receiver {
    char data[9 * 1024]{};
    size_t bytes = 0;
    size_t packets = 0;
    uint32 frame(ExStream*, ExIoPacket* packet) {
        packet->length = packet->available;
        return Ex_Continue;
    }
    uint32 take(ExStream* in, ExIoEvent* ev) {
        assert(ev->type == ExIoEvent::Readable && ev->size <= sizeof data - bytes);
        assert(in->read(data + bytes, ev->size) == ev->size);
        bytes += ev->size;
        ++packets;
        return Ex_Continue;
    }
    void expect(Datagram& in, const char* expected, size_t n) const {
        const uint64 start = ExGetTickCount();
        while (packets < n) {
            assert(ExGetTickCount() - start < 2000000ULL);
            in.receive();
        }
        assert(packets == n && bytes == strlen(expected) && !memcmp(data, expected, bytes));
    }
};

void testInvalid(ExDatagram& stream) {
    Storage other;
    const auto invalid = [&](const Buffers& b) {
        assert(!stream.prepareBuffers(b) && stream.getError() == EINVAL);
        assert(stream.usesExternalBuffers());
        assert(stream.inputCapacity() == 7 && stream.outputCapacity() == 7);
        assert(stream.recordCapacity() == 3);
    };
    invalid(Buffers{});
    auto b = other.buffers();
    b.input = nullptr;
    invalid(b);
    b = other.buffers();
    b.output = nullptr;
    invalid(b);
    b = other.buffers();
    b.lengths = nullptr;
    invalid(b);
    b = other.buffers();
    b.scratch = nullptr;
    invalid(b);
    b = other.buffers();
    b.destinations = nullptr;
    invalid(b);
    b = other.buffers();
    b.recordCount = 0;
    invalid(b);
    b = other.buffers();
    --b.scratchBytes;
    invalid(b);
    b = other.buffers();
    --b.destinationCount;
    invalid(b);
    b = other.buffers();
    b.destinations = nullptr;
    b.destinationCount = 0;
    invalid(b);
    b = other.buffers();
    --b.output; // last input byte
    invalid(b);
    b = other.buffers();
    --b.scratch; // last output byte
    invalid(b);
    b = other.buffers();
    b.scratch = b.input;
    invalid(b);
    b = other.buffers();
    b.input = reinterpret_cast<uint8*>(b.lengths);
    invalid(b);
    b = other.buffers();
    b.scratch = reinterpret_cast<uint8*>(b.destinations + 1);
    invalid(b);
    b = other.buffers();
    b.recordCount = b.destinationCount = SIZE_MAX;
    invalid(b);
    other.check();
}

void testStorage() {
    ExStream::Storage<16, 0> readOnly;
    ExStream::Storage<0, 32> writeOnly;
    ExStream bytes;
    assert(bytes.prepareBuffers(readOnly.buffers()) && bytes.usesExternalBuffers());
    assert(bytes.inputCapacity() == 16 && bytes.outputCapacity() == 0);
    assert(bytes.prepareBuffers(writeOnly.buffers()) && bytes.usesExternalBuffers());
    assert(bytes.inputCapacity() == 0 && bytes.outputCapacity() == 32);

    ExDatagram::Storage<4096, 8192, 64> storage;
    ExDatagram udp;
    const auto b = storage.buffers();
    assert(b.inputBytes == 4096 && b.outputBytes == 8192 && b.scratchBytes == 8192);
    assert(b.recordCount == 64 && b.destinationCount == 64);
    assert(sizeof storage == 4096 + 8192 + 8192 + 64 * (sizeof(size_t) + sizeof(ExSockAddr)));
    assert(!bytes.prepareBuffers(b) && bytes.getError() == EINVAL);
    assert(!udp.usesExternalBuffers());
    assert(udp.prepareBuffers(storage.buffers()) && udp.usesExternalBuffers());
    assert(udp.inputCapacity() == 4096 && udp.outputCapacity() == 8192 && udp.recordCapacity() == 64);
}

void testDatagrams(ExWatch& watch) {
    Storage source, left, right;
    Receiver first, second;
    Datagram out, a, b;
    assert(out.prepareBuffers(source.buffers()));
    testInvalid(out); // failures must leave all original pointers usable
    assert(a.prepareBuffers(left.buffers()) && b.prepareBuffers(right.buffers()));
    assert(a.linkFramerDirect(&first, &Receiver::frame) && a.linkDirect(&first, &Receiver::take));
    assert(b.linkFramerDirect(&second, &Receiver::frame) && b.linkDirect(&second, &Receiver::take));
    const auto any = ExSockAddr::loopback(0);
    assert(a.open(&watch, any) && b.open(&watch, any));
    const auto one = a.localAddress(), two = b.localAddress();
    assert(out.open(&watch, any));
    out.setPeer(one);
    assert(out.write("ABC", 3));
    out.setPeer(two);
    assert(out.write("de", 2));
    assert(!out.prepareBuffers(left.buffers()) && out.getError() == EBUSY);
    assert(!out.prepareBuffers(32, 32) && out.getError() == EBUSY);
    assert(!out.write("xyz", 3) && out.getError() == ENOBUFS);
    assert(out.pending() == 5 && out.pendingRecords() == 2);
    assert(!memcmp(source.buffers().output, "ABCde", 5));
    assert(source.lengths[1] == 3 && source.lengths[2] == 2);
    assert(source.destinations[1].getPort() == one.getPort());
    assert(source.destinations[2].getPort() == two.getPort());

    out.flush(1); // consume ABC, keep de at the front
    out.setPeer(one);
    assert(out.write("FGHI", 4)); // byte ring wraps
    out.setPeer(two);
    assert(out.write("j", 1)); // record and address rings wrap
    assert(!out.write(nullptr, 0) && out.getError() == ENOBUFS);
    assert(out.pending() == 7 && out.pendingRecords() == 3 && out.outputOverflows() == 2);
    out.flush(3);
    assert(!out.pending() && !out.pendingRecords());
    assert(!memcmp(source.buffers().scratch, "FGHI", 4));
    first.expect(a, "ABCFGHI", 2);
    second.expect(b, "dej", 2);
    assert(out.write(nullptr, 0) && out.pendingRecords() == 1);
    out.close();
    testInvalid(out);
    assert(!out.pendingRecords() && out.outputOverflows() == 2 && out.open(&watch, any));
    assert(out.peakPending() == 7 && out.peakRecords() == 3);
    out.setPeer(one);
    assert(out.write("K", 1) && source.lengths[1] == 1);
    out.flush(1);
    first.expect(a, "ABCFGHIK", 3);
    a.unlinkReceiver();
    a.unlinkFramer();
    b.unlinkReceiver();
    b.unlinkFramer();
    source.check();
    left.check();
    right.check();
}

#ifdef __linux__
struct Bytes final : ExStream {
    size_t quota = 0;
    int64 writeSome(const void* data, size_t size) override {
        if (!quota) return -EAGAIN;
        const auto n = ExStream::writeSome(data, std::min(size, quota));
        if (n > 0) quota -= static_cast<size_t>(n);
        return n;
    }
    void pump(uint32 events) { (void)onReady(events); }
};

void testBytes(ExWatch& watch) {
    uint8 storage[16]{};
    Bytes stream;
    const Buffers buffers{storage + 1, 7, storage + 8, 7};
    assert(stream.prepareBuffers(buffers));
    assert(stream.recordCapacity() == 0);
    for (int cycle = 0; cycle < 2; ++cycle) {
        int fd[2];
        assert(socketpair(AF_UNIX, SOCK_STREAM, 0, fd) == 0);
        assert(stream.adopt(&watch, fd[0]));
        stream.quota = 1;
        assert(stream.write("ABCDEF", 6) && stream.pending() == 5);
        assert(!memcmp(buffers.output, "BCDEF", 5));
        stream.quota = 3;
        stream.pump(EPOLLOUT);
        assert(stream.pending() == 2 && stream.write("GHIJK", 5));
        assert(!stream.write("L", 1) && stream.getError() == ENOBUFS);
        stream.quota = 7;
        stream.pump(EPOLLOUT);
        char copy[11];
        assert(!stream.pending());
        assert(recv(fd[1], copy, sizeof copy, MSG_WAITALL | MSG_DONTWAIT) == sizeof copy);
        assert(!memcmp(copy, "ABCDEFGHIJK", sizeof copy));

        assert(::write(fd[1], "ABCDEF", 6) == 6);
        stream.pump(EPOLLIN);
        assert(!memcmp(buffers.input, "ABCDEF", 6) && stream.skip(4) == 4);
        assert(::write(fd[1], "GHIJK", 5) == 5);
        stream.pump(EPOLLIN);
        stream.close();
        assert(!stream.prepareBuffers(buffers) && stream.getError() == EBUSY);
        assert(stream.read(copy, sizeof copy) == 7 && !memcmp(copy, "EFGHIJK", 7));
        assert(::close(fd[1]) == 0);
    }
    assert(!storage[0] && !storage[15]);
}
#endif

// Deliberate managed allocations are kept outside the no-allocation interval.
// After every successful rebind the old owner may release or reuse its memory.
void testRebind(ExWatch& watch) {
    const auto any = ExSockAddr::loopback(0);
    Datagram out;
    out.setPeer(ExSockAddr::loopback(1)); // all sends are deferred and cancelled
    assert(out.prepareBuffers(9, 9, 2));
    assert(!out.usesExternalBuffers());
    {
        Storage temp;
        auto bad = temp.buffers();
        --bad.destinationCount;
        assert(!out.prepareBuffers(bad) && out.getError() == EINVAL);
        assert(!out.usesExternalBuffers());
        assert(out.inputCapacity() == 9 && out.outputCapacity() == 9 && out.recordCapacity() == 2);
        assert(out.open(&watch, any) && out.write("123456789", 9));
        out.close();
        assert(out.prepareBuffers(temp.buffers()));
        assert(out.usesExternalBuffers());
        assert(out.open(&watch, any) && out.write("q", 1));
        assert(temp.lengths[1] == 1 && *temp.buffers().output == 'q');
        out.close();
        assert(out.prepareBuffers(8, 8, 2));
        assert(!out.usesExternalBuffers());
    }
    assert(out.open(&watch, any) && out.write("managed", 7));
    out.close();
    Storage finalStore;
    assert(out.prepareBuffers(finalStore.buffers()));
    assert(out.open(&watch, any) && out.write("last", 4));
    assert(finalStore.lengths[1] == 4 && !memcmp(finalStore.buffers().output, "last", 4));
    out.close();
    assert(out.prepareBuffers(2, 2, 1));
}

// Only the implicit queue limit allows a larger datagram to bypass an
// empty queue. Test the actual loopback delivery and simulate backpressure.
void testDefaultQueue(ExWatch& watch) {
    const auto any = ExSockAddr::loopback(0);
    char large[9 * 1024 + 1]{};
    constexpr size_t size = sizeof large - 1;
    memset(large, 'x', size);
    ExDatagram::Storage<4096, 8192, 64> storage;
    Receiver receiver;
    Datagram out, in;
    assert(in.linkFramerDirect(&receiver, &Receiver::frame) && in.linkDirect(&receiver, &Receiver::take));
    assert(in.open(&watch, any) && out.open(&watch, any));
    assert(!out.usesExternalBuffers());
    assert(out.inputCapacity() == 65536 && out.outputCapacity() == 8192 && out.recordCapacity() == 64);
    out.setPeer(in.localAddress());
    out.quota = 1;
    assert(out.write(large, size) && out.attempts == 1 && !out.pending() && !out.pendingRecords());
    receiver.expect(in, large, 1);

    assert(!out.write(large, size) && out.getError() == ENOBUFS);
    assert(out.attempts == 2 && !out.pending() && !out.pendingRecords() && out.outputOverflows() == 1);
    assert(out.write("q", 1) && out.attempts == 3);
    assert(!out.write(large, size) && out.getError() == ENOBUFS);
    assert(out.attempts == 3 && out.pending() == 1 && out.pendingRecords() == 1);
    out.flush(1);
    receiver = {};
    receiver.expect(in, "q", 1);

    const auto rejectLarge = [&] {
        out.quota = 1;
        const auto attempts = out.attempts;
        assert(!out.write(large, size) && out.getError() == ENOBUFS);
        assert(out.attempts == attempts && !out.pending() && !out.pendingRecords());
        out.close();
    };
    out.setBufferLimits(65536, 8192);
    rejectLarge();
    assert(out.prepareBuffers(4096, 8192, 64) && !out.usesExternalBuffers());
    assert(out.open(&watch, any));
    rejectLarge();
    assert(out.prepareBuffers(storage.buffers()) && out.usesExternalBuffers());
    assert(out.open(&watch, any));
    rejectLarge();
    in.unlinkFramer();
    in.unlinkReceiver();
}
} // namespace

int main(int, char** argv) {
    ExWatch watch("stream-storage");
    assert(ExInitProcess(&watch, argv[0]));
    assert(watch.init(16, 0) && watch.enter());
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    testStorage();
    testDatagrams(watch);
#ifdef __linux__
    testBytes(watch);
#endif
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
    testRebind(watch);
    testDefaultQueue(watch);
    assert(watch.leave() && watch.fini());
    ExFiniProcess();
    std::puts("Caller-owned stream storage, rollback, reopen and peer routing passed");
}
