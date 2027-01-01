/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// Linux. Compare the same stream work with separate timing and allocation runs.
// The OS loopback cases call onReady directly. They include system calls and
// callbacks, but exclude event-loop wakeup delay. The sink cases simulate the
// write syscall to isolate queue costs, retaining the real epoll changes.
#include "exsocket.h"
#include "watch_binding.h"
#include "watch_alloc.h"
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <optional>
#include <sys/socket.h>
#include <unistd.h>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

namespace {
constexpr size_t bytes = 96U;
constexpr size_t burst = 64U;
constexpr size_t inputBytes = 4096U;
constexpr size_t outputBytes = 8192U;
using Frame = unsigned char[bytes];

// Each fixture owns stable storage until its stream has been destroyed.
// The setup test includes construction of the destination array.
struct Storage {
#ifdef OWNER_BUFFERS
    uint8 input[inputBytes], output[outputBytes], scratch[outputBytes];
    size_t lengths[burst];
#endif

    void prepare(ExStream& stream, [[maybe_unused]] ExSockAddr* peers = nullptr) {
#if defined(BASELINE)
        stream.setBufferLimits(inputBytes, outputBytes);
#elif defined(OWNER_BUFFERS)
        ExStream::Buffers memory{input, inputBytes, output, outputBytes};
        if (stream.isPacket()) {
            memory.lengths = lengths;
            memory.recordCount = burst;
            memory.scratch = scratch;
            memory.scratchBytes = outputBytes;
            memory.destinations = peers;
            memory.destinationCount = peers ? burst : 0;
        }
        assert(stream.prepareBuffers(memory));
#else
        assert(stream.prepareBuffers(inputBytes, outputBytes, burst));
#endif
    }
};

struct DatagramStorage : Storage {
#ifdef OWNER_BUFFERS
    ExSockAddr destinations[burst];
    void prepare(ExStream& stream) { Storage::prepare(stream, destinations); }
#endif
};

struct Sink : Storage, ExStream {
    bool blocked = false;
    const bool defer;
    const bool packets;
    int peer = -1;
    size_t accepted = 0;
    Frame frames[burst]{};

    Sink(ExWatch& watch, bool packet, bool backpressure)
        : ExStream(packet), defer(backpressure), packets(packet) {
        prepare(*this);
        int fds[2];
        assert(socketpair(AF_UNIX, packets ? SOCK_DGRAM : SOCK_STREAM, 0, fds) == 0);
        peer = fds[1];
        assert(adopt(&watch, fds[0], WriteOnly));
        for (size_t i = 0; i < burst; ++i) {
            for (size_t j = 0; j < bytes; ++j) {
                frames[i][j] = static_cast<unsigned char>(bytes * i + j);
            }
        }
    }

    ~Sink() noexcept override {
        close();
        assert(::close(peer) == 0);
    }

    int64 writeSome(const void* data, size_t size) override {
        if (blocked) return -EAGAIN;
        if (packets) assert(size == bytes);
        const size_t n = packets ? size : std::min<size_t>(size, 128U);
        const auto* const ptr = static_cast<const unsigned char*>(data);
        assert(n && ptr[0] == static_cast<unsigned char>(accepted));
        assert(ptr[n - 1U] == static_cast<unsigned char>(accepted + n - 1U));
        accepted += n;
        return static_cast<int64>(n);
    }

    void run(size_t batches) {
        accepted = 0;
        for (size_t round = 0; round < batches; ++round) {
            blocked = defer;
            for (const Frame& frame : frames) {
                assert(write(frame, bytes));
            }
            if (defer) {
                assert(pending() == bytes * burst);
                blocked = false;
                // Allow a bounded flush to yield and run again.
                for (size_t i = 0; i < burst && pending(); ++i) {
                    (void)onReady(EPOLLOUT);
                }
            }
            assert(pending() == 0U);
        }
        assert(accepted == batches * bytes * burst);
    }
};

// Keep 48 records queued while accepting 16 more at a time. As the 8 KiB
// ring wraps partway through a packet, the bytes must remain contiguous.
struct Sliding final : Sink {
    using Sink::Sink;
    size_t quota = 0;

    int64 writeSome(const void* data, size_t size) override {
        if (!quota) return -EAGAIN;
        --quota;
        return Sink::writeSome(data, size);
    }

    void run(size_t batches) {
        static constexpr size_t step = 16U;
        accepted = quota = 0;
        for (size_t i = 0; i < batches * burst; ++i) {
            assert(write(frames[i % burst], bytes));
            if (pending() == burst * bytes) {
                quota = step;
                (void)onReady(EPOLLOUT);
                assert(pending() == (burst - step) * bytes);
            }
        }
        quota = burst;
        (void)onReady(EPOLLOUT);
        assert(!pending() && accepted == batches * bytes * burst);
    }
};

struct Receiver {
    ExLife life;
    size_t received = 0;
    size_t drained = 0;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 frameSize(ExStream*, ExIoPacket* packet) {
        packet->length = bytes;
        return Ex_Continue;
    }

    uint32 take(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Drained) {
            ++drained;
            return Ex_Continue;
        }
        assert(event->type == ExIoEvent::Readable && event->size == bytes);
        Frame copy;
        assert(stream->read(copy, bytes) == bytes);
        Frame expected{};
        std::memcpy(expected, &received, sizeof received);
        assert(std::memcmp(expected, copy, bytes) == 0);
        ++received;
        return Ex_Continue;
    }
};

struct Reader final : ExStream {
    using ExStream::onReady;
};

struct Datagram final : ExDatagram {
    using ExDatagram::onReady;
    bool blocked = false;
    int64 writeSome(const void* data, size_t size) override {
        return blocked ? -EAGAIN : ExDatagram::writeSome(data, size);
    }
};

struct NoStorage {};

template <class Input, bool tuned = true, bool direct = false>
struct Loopback final : Receiver {
    static constexpr bool udp = std::is_same_v<Input, Datagram>;
    using InputStorage = std::conditional_t<udp, DatagramStorage, Storage>;
    std::conditional_t<tuned, InputStorage, NoStorage> receiveBuffers;
    std::conditional_t<udp, NoStorage, Storage> sendBuffers;
    Input in;
    std::optional<ExStream> out;

    const bool defer;
    Loopback(ExWatch& watch, bool, bool backpressure) : defer(backpressure) {
        if constexpr (tuned) receiveBuffers.prepare(in);
        if constexpr (udp) {
            assert(in.open(&watch, ExSockAddr::loopback(0)));
            in.setPeer(in.localAddress());
        } else {
            sendBuffers.prepare(out.emplace());
            int fds[2];
            assert(socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0);
            assert(in.adopt(&watch, fds[0], ExStream::ReadOnly));
            assert(out->adopt(&watch, fds[1], ExStream::WriteOnly));
        }
        auto* const sink = static_cast<Receiver*>(this);
        if constexpr (direct) {
            assert(in.linkFramerDirect(sink, &Receiver::frameSize));
            assert(in.linkDirect(sink, &Receiver::take));
        } else {
            assert(in.linkFramer(sink, &Receiver::frameSize).linked());
            assert(in.link(sink, &Receiver::take).linked());
        }
    }

    ~Loopback() {
        if constexpr (direct) {
            in.unlinkFramer();
            in.unlinkReceiver();
        }
    }

    void run(size_t batches) {
        ExStream& sender = out ? *out : static_cast<ExStream&>(in);
        received = drained = 0;
        Frame frame{};
        for (size_t i = 0; i < batches * burst; ++i) {
            std::memcpy(frame, &i, sizeof i);
            if constexpr (udp) in.blocked = defer;
            assert(sender.write(frame, bytes));
            if constexpr (udp) {
                if (defer) {
                    if ((i + 1U) % burst) continue;
                    assert(sender.pending() == burst * bytes);
                    in.blocked = false;
                    (void)in.onReady(EPOLLOUT);
                    assert(drained == (i + 1U) / burst);
                }
            }
            assert(sender.pending() == 0U);
            (void)in.onReady(EPOLLIN);
            assert(received == i + 1U);
        }
    }
};

#ifdef COUNT_ALLOC
void allocationRow(const char* test, const char* phase, size_t operations) {
    watch_alloc::stop();
    std::printf("%s,%s,%zu,%zu,%zu,%zu\n", test, phase, operations,
                watch_alloc::requests.load(), watch_alloc::releases.load(),
                watch_alloc::requestedBytes.load());
#ifndef BASELINE
    if (operations > 1U) {
        assert(watch_alloc::requests == 0U && watch_alloc::releases == 0U);
    }
#endif
}

#ifndef BASELINE
// Timed traffic always uses managed links. Count the direct alternative
// separately, including setup, a deferred UDP burst, and destruction.
void directLifetime(ExWatch& watch) {
    watch_alloc::start();
    {
        Loopback<Datagram, true, true> session(watch, true, true);
        session.run(1U);
    }
    allocationRow("udp_direct", "lifetime", 1U);
#ifdef OWNER_BUFFERS
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
}
#endif
#else
uint64 now() {
    timespec ts{};
    assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts) == 0);
    return static_cast<uint64>(ts.tv_sec) * 1000000000ULL + ts.tv_nsec;
}
#endif

// One timed operation includes construction, optional buffer preparation,
// open, close, and destruction. No link or network traffic is involved.
template <bool tuned>
void lifecycle(ExWatch& watch, const char* name) {
    const auto address = ExSockAddr::loopback(0);
#ifdef COUNT_ALLOC
    watch_alloc::start();
    {
#else
    constexpr size_t runs = 2048U;
    uint64 t0 = 0;
    for (size_t i = 0; i < 32U + runs; ++i) {
        if (i == 32U) t0 = now();
#endif
        [[maybe_unused]] std::conditional_t<tuned, DatagramStorage, NoStorage> storage;
        ExDatagram socket;
        if constexpr (tuned) storage.prepare(socket);
        assert(socket.open(&watch, address));
#ifdef COUNT_ALLOC
        allocationRow(name, "setup", 1U);
        watch_alloc::start();
        for (size_t i = 0; i < burst; ++i) {
            socket.close();
            assert(socket.open(&watch, address));
        }
        allocationRow(name, "reopen", burst);
        watch_alloc::start();
#endif
        socket.close();
    }
#ifdef COUNT_ALLOC
    allocationRow(name, "teardown", 1U);
#else
    std::printf("%s,%zu,%.4f\n", name, runs, static_cast<double>(now() - t0) / runs);
#endif
}

template <typename T>
void measure(ExWatch& watch, const char* test, bool packets, bool defer, size_t batches) {
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    T subject(watch, packets, defer);
#ifdef COUNT_ALLOC
    allocationRow(test, "setup", 1U);
    watch_alloc::start();
    subject.run(1U);
    allocationRow(test, "first", burst);
    watch_alloc::start();
    subject.run(batches);
    allocationRow(test, "steady", batches * burst);
#else
    subject.run(8U);
    const auto t0 = now();
    subject.run(batches);
    const uint64 elapsed = now() - t0;
    std::printf("%s,%zu,%.4f\n", test, batches * burst,
                static_cast<double>(elapsed) / static_cast<double>(batches * burst));
#endif
}
} // namespace

int main(int, char** argv) {
    dprint_verbose = -1;
    ExWatch watch("streams");
    assert(ExModule::init(&watch, argv[0]));
    assert(watch.init(16U, 0U) && watch.enter());
    lifecycle<false>(watch, "udp_default");
    lifecycle<true>(watch, "udp_tuned");
#if defined(COUNT_ALLOC) && !defined(BASELINE)
    directLifetime(watch);
#endif
    measure<Sink>(watch, "stream_immediate", false, false, 16384U);
    measure<Sink>(watch, "packet_immediate", true, false, 16384U);
    measure<Sink>(watch, "stream_deferred", false, true, 8192U);
    measure<Sink>(watch, "packet_deferred", true, true, 8192U);
    measure<Sliding>(watch, "packet_wrap", true, true, 8192U);
    measure<Loopback<Reader>>(watch, "unix_stream", false, false, 512U);
    measure<Loopback<Datagram, false>>(watch, "udp_untuned", true, false, 512U);
    measure<Loopback<Datagram>>(watch, "udp_loopback", true, false, 512U);
    measure<Loopback<Datagram>>(watch, "udp_deferred", true, true, 512U);
    assert(watch.leave() && watch.fini());
    ExModule::fini();
}
