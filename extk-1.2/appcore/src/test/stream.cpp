/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "testcase.h"
#include "protocol.h"
#include <algorithm>
#include <cerrno>
#include <cstring>
#ifdef WIN32
#include <winsock2.h>
#endif

namespace core {
namespace {

// Send a prefix on the real socket, then simulate a would-block result
// until the other endpoint has actually inspected that prefix.
struct PartialWriter final : ExSocket {
    size_t quota = 0;

    int64 writeSome(const void* data, size_t size) override {
        if (!quota) return -EAGAIN;
        const int64 n = ExSocket::writeSome(data, std::min(size, quota));
        if (n > 0) quota -= static_cast<size_t>(n);
        return n;
    }

    void resume() {
        quota = pending();
        // The simulated EAGAIN does not guarantee another native FD_WRITE.
        (void)onReady(EPOLLOUT);
    }
};

struct StreamProbe {
    Run& r;
    ExStream::Storage<MaxFrame, 1> input;
    ExStream::Storage<1, MaxFrame> output;
    ExServer server;
    ExSocket reader;
    PartialWriter writer;
    ExTimer next;
    uint8 bytes[MaxFrame];
    size_t prefix = 0;
    uint64 drained = 0, stamp = 0;
    bool measuring = false;

    explicit StreamProbe(Run& run) : r(run) {}

    uint32 accept(ExServer*, ExIoEvent* event) {
        if (event->type != ExIoEvent::Readable || !server.accept(reader)) {
            r.fail("stream accept", server.getError());
        } else if (writer.getState() == ExStream::Open) {
            next.start(0);
        }
        return Ex_Continue;
    }

    uint32 send(ExTimer*, ExCbInfo*) {
        if (!measuring) {
            startAllocations();
            measuring = true;
        }
        stamp = measurementTick();
        const Header h{Kind::Request, r.opt.size, static_cast<uint32>(r.stats.tx + 1), 1, stamp};
        const size_t n = encode(bytes, h);
        // Alternate a split inside the header and one before the last byte.
        writer.quota = prefix = (h.seq & 1U) ? HeaderSize / 2 : n - 1;
        if (r.cancelled()) return Ex_Break;
        if (!writer.write(bytes, n) || writer.pending() != n - prefix ||
            std::memcmp(output.output.data(), bytes + prefix, n - prefix)) {
            r.fail("short write did not preserve the suffix", writer.getError());
        } else {
            ++r.stats.tx;
            r.stats.txBytes += n;
        }
        return Ex_Continue;
    }

    uint32 frame(ExStream* stream, ExIoPacket* packet) {
        if (packet->available >= HeaderSize) {
            Header h{};
            const size_t n = stream->peek(bytes, HeaderSize);
            if (!decode(bytes, n, h)) {
                r.fail("invalid header in stream framer");
                return Ex_Continue;
            }
            packet->length = HeaderSize + h.size;
        }
        if (prefix && packet->available >= prefix) {
            if (packet->available != prefix || !writer.pending()) {
                r.fail("stream did not stop at the requested split");
            } else if (!r.cancelled()) {
                prefix = 0;
                writer.resume();
            }
        }
        return Ex_Continue;
    }

    uint32 onIo(ExStream* stream, ExIoEvent* event) {
        if (stream == &writer && event->type == ExIoEvent::Opened) {
            if (!writer.setNoDelay(true)) r.fail("stream TCP_NODELAY", writer.getError());
            else if (reader.isOpen()) next.start(0);
        } else if (stream == &writer && event->type == ExIoEvent::Drained) {
            if (writer.pending() || ++drained != r.stats.tx) r.fail("unexpected Drained event");
        } else if (stream == &reader && event->type == ExIoEvent::Readable) {
            Header h{};
            const size_t n = reader.read(bytes, sizeof(bytes));
            if (prefix || drained != r.stats.tx || event->size != n || !decode(bytes, n, h) ||
                h.kind != Kind::Request || h.seq != r.stats.rx + 1 || h.size != r.opt.size ||
                h.session != 1 || h.stamp != stamp || !verify(bytes, n, h)) {
                r.fail("fragmented frame mismatch");
                return Ex_Continue;
            }
            r.stats.sample(measurementTick() - stamp);
            r.stats.rxBytes += n;
            if (++r.stats.rx == r.opt.count) (void)r.watch.setHalt();
            else next.start(r.opt.interval);
        } else {
            r.fail("unexpected stream event", event->error);
        }
        return Ex_Continue;
    }

    void run() {
#ifdef WIN32
        if (exErrnoFromWin32(ERROR_SEM_TIMEOUT) != EX_TIMEDOUT ||
            exErrnoFromWinsock(WSAETIMEDOUT) != EX_TIMEDOUT)
            return r.fail("stream timeout error mapping failed");
#endif
        if (!reader.prepareBuffers(input.buffers()) || !writer.prepareBuffers(output.buffers()) ||
            !reader.linkFramerDirect(this, &StreamProbe::frame) ||
            !reader.linkDirect(this, &StreamProbe::onIo) ||
            !writer.linkDirect(this, &StreamProbe::onIo) ||
            !server.linkDirect(this, &StreamProbe::accept))
            return r.fail("stream buffer or callback preparation failed");
        if (!server.listen(&r.watch, ExSockAddr::loopback(0)))
            return r.fail("stream listen", server.getError());
        if (r.cancelled()) return;
        if (!writer.connect(&r.watch, server.localAddress()))
            return r.fail("stream connect", writer.getError());
        next.init(&r.watch, this, &StreamProbe::send);
        r.process();
        if (measuring) stopAllocations(r.stats);
        r.stats.peakPending = writer.peakPending();
        r.stats.overflows = writer.outputOverflows();
        if (r.done()) return;
        if (r.stats.allocations || r.stats.frees) return r.fail("heap activity during stream I/O");
        if (drained != r.opt.count || r.stats.rx != r.opt.count || writer.pending() ||
            reader.available() || r.stats.overflows) return r.fail("incomplete stream transfer");
        r.detail = "TCP loopback, forced short writes and fragmented frames";
        r.pass();
    }
};

struct MemoryProbe {
    Run& r;
    ExStream::Storage<MaxPayload, MaxPayload> first, second;
    ExStream stream;
    tmemfifo<uint8, MaxPayload + 1> ring;
    ExCallbackPool<ExCallback, 2> pool;
    ExCallbackList list;
    ExCallback cb{this, &MemoryProbe::invoke};
    uint32 calls = 0;

    explicit MemoryProbe(Run& run) : r(run), pool(run.watch, "appcore-memory") {}

    uint32 invoke(void*, void*) {
        ++calls;
        return Ex_Continue;
    }

    bool checkPool() {
        const auto a = list.tryAddCopy(pool, cb);
        const auto b = list.tryAddCopy(pool, cb);
        if (!a || !b || pool.available() || list.tryAddCopy(pool, cb) ||
            pool.stats().failures != 1 || !a.unbind()) return false;
        const auto replacement = list.tryAddCopy(pool, cb);
        if (!replacement || a.unbind()) return false;
        (void)list.invoke(static_cast<void*>(nullptr), static_cast<void*>(nullptr));
        return calls == 2 && b.unbind() && replacement.unbind() &&
               !list.size() && pool.available() == 2 && pool.stats().peak == 2;
    }

    bool cycle(uint32 i) {
        auto& store = (i & 1U) ? first : second;
        auto buffers = store.buffers();
        if (!stream.prepareBuffers(buffers) || !stream.usesExternalBuffers()) return false;
        buffers.output = buffers.input;
        if (stream.prepareBuffers(buffers) || stream.getError() != EINVAL ||
            !stream.usesExternalBuffers() || stream.inputCapacity() != MaxPayload ||
            stream.outputCapacity() != MaxPayload) return false;

        // A retained byte moves the head around the ring, forcing split copies.
        const size_t n = r.opt.size;
        auto* const src = store.input.data();
        auto* const dst = store.output.data();
        for (size_t j = 0; j < n; ++j) src[j] = static_cast<uint8>(i + j);
        if (ring.push(src, n) != n || ring.peek_at(1, dst, n) != n ||
            std::memcmp(src, dst, n) || ring.truncat2(1) != 1 || ring.pull(dst, n) != n ||
            std::memcmp(src, dst, n) || !ring.empty()) return false;
        ring.push_tail() = 0;
        return true;
    }

    void run() {
        ring.push_tail() = 0;
        startAllocations();
        const bool poolOk = checkPool();
        for (uint32 i = 0; poolOk && i < r.opt.count; ++i) {
            if ((i % 1024U) == 0 && r.checkControl()) break;
            const uint64 start = measurementTick();
            ++r.stats.tx;
            r.stats.txBytes += r.opt.size;
            if (!cycle(i)) break;
            ++r.stats.rx;
            r.stats.rxBytes += r.opt.size;
            r.stats.sample(measurementTick() - start);
        }
        stopAllocations(r.stats);
        if (r.done()) return;
        if (!poolOk) return r.fail("callback pool exhaustion or slot reuse failed");
        if (r.stats.rx != r.opt.count) return r.fail("external storage or ring mismatch");
        if (r.stats.allocations || r.stats.frees) return r.fail("heap activity in fixed storage test");
        r.detail = "external buffers, ring wrap and callback pool exhaustion";
        r.pass();
    }
};

} // namespace

void runStream(Run& r) {
    if (r.opt.test == "stream") StreamProbe(r).run();
    else if (r.opt.test == "memory") MemoryProbe(r).run();
    else r.fail("unknown stream test");
}

} // namespace core
