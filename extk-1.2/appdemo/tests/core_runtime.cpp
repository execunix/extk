/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// One outstanding sequence number. No GUI, application resources or remote peers.
#include <excu2.h>
#include "watch_alloc.h"
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <string>
#include <thread>

#ifdef NDEBUG
#error Tests require assertions
#endif

namespace {
void platformPaths() {
    std::string cwd;
    assert(ExPath::currentDirectory(cwd) && ExPath::isAbsolute(cwd));
    const std::string executable(ExModule::getFullPath());
    assert(!executable.empty() && exFileExists(executable));
    const auto directory = ExModule::getPath();
    const auto name = ExModule::getName();
    assert(!directory.empty() && ExPath::dirName(executable) == directory);
    assert(!name.empty() && ExPath::baseName(executable) == name);
    assert(ExPath::join(directory, name) == executable);
    int64 size = -1;
    (void)exFileStamp(executable, size);
    assert(size > 0);
    const std::string invalid = executable + std::string("\0extra", 6);
    assert(!exFileExists(invalid) && ExPath::absolute(invalid) == invalid);
    assert(exFileStamp(invalid, size) == 0 && size == -1);
    assert(exFindProgram(invalid).empty());
    assert(!exSetEnv("EXTK_TEST_ENV", invalid, true));
    assert(!exSetEnv(std::string("EXTK_TEST_ENV\0x", 15), "x", true));
}

struct Deferred : ExDatagram {
    bool delayOnce = false;
    int64 writeSome(const void* data, size_t size) override {
        if (delayOnce) { delayOnce = false; return -EAGAIN; }
        return ExDatagram::writeSome(data, size);
    }
};

struct Probe {
    static constexpr unsigned count = 512;
    ExWatch& watch;
    ExWatch worker{"decode"};
    ExCallback processMessage{this, &Probe::onWorker};
    std::atomic<bool> ready{false};
    unsigned sequence[count]{};
    unsigned decoded = 0;
    uint32 onWorker(ExWatch* w, const unsigned* p) {
        assert(w == &worker);
        if (!p) {
            ready.store(true, std::memory_order_release);
            return Ex_Continue;
        }
        assert(*p == decoded && p == &sequence[decoded]);
        ++decoded;
        assert(watch.post(next, p));
        return Ex_Continue;
    }
    Deferred src;
    ExDatagram a, b;
    ExSockAddr addrA, addrB;
    ExTimer limit;
    ExCallback next{this, &Probe::onPost};
    unsigned rx = 0, posted = 0, toA = 0, toB = 0;
    const unsigned marker = 42;
    const bool changePeer;
    bool expired = false;
    Probe(ExWatch& w, bool change) : watch(w), changePeer(change) {}
    uint32 onFrame(ExStream*, ExIoPacket* p) {
        p->length = p->available;
        return Ex_Continue;
    }
    uint32 timeout(ExTimer*, ExCbInfo*) {
        expired = true;
        return Ex_Halt;
    }
    void sendOne() {
        assert(src.sendTo(&rx, sizeof rx, addrA) == (int64)sizeof rx);
    }
    uint32 onPost(ExWatch* w, const unsigned* p) {
        assert(w == &watch && p == &sequence[posted] && *p == posted);
        ++posted;
        if (posted == count) return Ex_Halt;
        sendOne();
        return Ex_Continue;
    }
    uint32 onIo(ExDatagram* s, ExIoEvent* ev) {
        assert(ev->type == ExIoEvent::Readable && ev->size == sizeof(unsigned));
        unsigned n = 0;
        ExSockAddr from;
        assert(s->receiveFrom(&n, sizeof n, &from) == (int64)sizeof n);
        assert(from.getPort() == src.localAddress().getPort());
        if (s == &a) ++toA;
        else { assert(s == &b); ++toB; }
        if (changePeer) {
            assert(n == marker);
            (void)watch.setHalt();
            return Ex_Continue;
        }
        assert(s == &a && n == rx);
        assert(rx < count);
        sequence[rx] = n;
        assert(worker.post(processMessage, &sequence[rx]));
        ++rx;
        return Ex_Continue;
    }
    void run() {
        const auto any = ExSockAddr::loopback(0);
        assert(src.prepareBuffers(256, 256, 4));
        assert(src.open(&watch, any));
        for (auto* udp : {&a, &b}) {
            assert(udp->prepareBuffers(256, 256, 4));
            assert(udp->open(&watch, any));
        }
        addrA = a.localAddress();
        addrB = b.localAddress();
        assert(addrA.getPort() && addrB.getPort() && addrA.getPort() != addrB.getPort());
        limit.init(&watch, this, &Probe::timeout);
        limit.start(2000);
        if (!changePeer) {
            assert(worker.init(8) && worker.post(processMessage));
            while (!ready.load(std::memory_order_acquire)) std::this_thread::yield();
        }
#ifdef COUNT_ALLOC
        watch_alloc::start();
#endif
        for (auto* udp : {&a, &b}) {
            assert(udp->linkFramerDirect(this, &Probe::onFrame));
            assert(udp->linkDirect(this, &Probe::onIo));
        }
        if (changePeer) {
            src.setPeer(addrA);
            src.delayOnce = true;
            assert(src.write(&marker, sizeof marker));
            assert(src.pending() == sizeof marker);
            src.setPeer(addrB);
            watch.process();
            assert(!expired && toA == 1 && toB == 0 && !src.pendingRecords());
        } else {
            sendOne();
            watch.process();
            assert(!expired && rx == count && posted == count && toB == 0);
        }
        for (auto* udp : {&a, &b}) {
            udp->unlinkReceiver();
            udp->unlinkFramer();
        }
#ifdef COUNT_ALLOC
        watch_alloc::stop();
        assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
        if (!changePeer) assert(worker.fini() && decoded == count);
        limit.stop();
        src.close(); a.close(); b.close();
    }
};

void precisionTimer(ExWatch& watch) {
    struct Receiver {
        uint64 due = 0;
        unsigned calls = 0;
        uint32 fire(ExTimer* timer, ExCbInfo* info) {
            assert(timer == info->timer() && static_cast<uint64>(*timer) == due);
            const uint64 now = ExGetTickCount();
            assert(now >= due);
            if (++calls == 1) {
                due = now + 753;
                assert(timer->startAt(due, 350));
                return Ex_Remove; // keep the explicit new schedule
            }
            if (calls == 2) {
                const uint64 tick = timer->tick();
                due += ((tick - due) / 350 + 1) * 350;
                return Ex_Continue;
            }
            return Ex_Halt;
        }
        uint32 timeout(ExTimer*, ExCbInfo*) { return Ex_Halt; }
    } receiver;
    ExTimer timer, limit;
    timer.init(&watch, &receiver, &Receiver::fire);
    limit.init(&watch, &receiver, &Receiver::timeout);
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    limit.start(3000);
    const uint64 begin = ExGetTickCount();
    assert(timer.startUs(1250));
    receiver.due = timer;
    assert(receiver.due >= begin + 1250);
    watch.process();
    assert(receiver.calls == 3 && !timer.isActive());
    limit.stop();
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
}

void reopenFifo(ExWatch& w) {
    char name[64];
#ifdef WIN32
    const auto pid = GetCurrentProcessId();
#else
    const auto pid = getpid();
#endif
    std::snprintf(name, sizeof(name), "extk-core-test-fifo-%lu", static_cast<unsigned long>(pid));
    ExIoFifo server, client;
    assert(server.prepareBuffers(4096, 0));
    assert(client.prepareBuffers(0, 4096));
    auto connect = [&] {
        assert(server.create(&w, name));
        assert(client.open(&w, name));
        client.close();
        server.close();
    };
    connect(); // Prepare the stored names and Windows overlapped state.
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    for (unsigned i = 0; i < 8; ++i) connect();
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
}

// Run on a newly initialized, locked watch. Both messages fill the input ring.
void ownedFifo(ExWatch& w, bool deferred) {
#ifdef WIN32
    const auto pid = GetCurrentProcessId();
#else
    const auto pid = getpid();
#endif
    // Even the prefixed Windows pipe name fits in 15 characters.
    char name[7];
    std::snprintf(name, sizeof(name), "q%05lx", static_cast<unsigned long>(pid) & 0xfffffUL);
    struct Receiver {
        ExWatch& owner;
        const bool defer;
        ExStream* sender = nullptr;
        ExStream* pending = nullptr;
        ExTimer later;
        unsigned received = 0;
        Receiver(ExWatch& w, bool delay) : owner(w), defer(delay) {}
        uint32 frame(ExStream*, ExIoPacket* packet) {
            packet->length = 4;
            return Ex_Continue;
        }
        uint32 onIo(ExStream* stream, ExIoEvent* event) {
            if (event->type == ExIoEvent::Opened) return Ex_Continue;
            assert(event->type == ExIoEvent::Readable && event->size == 4 && received < 2);
            assert(!pending);
            if (!received && defer) {
                pending = stream;
                later.start(10);
            } else {
                take(stream);
            }
            return Ex_Continue;
        }
        uint32 resume(ExTimer*, ExCbInfo*) {
            take(pending);
            pending = nullptr;
            return Ex_Continue;
        }
        void take(ExStream* stream) {
            uint8 bytes[4]{};
            assert(stream->read(bytes, sizeof(bytes)) == sizeof(bytes));
            assert(bytes[0] == received + 1 && bytes[1] == 2 && bytes[2] == 3 && bytes[3] == 4);
            if (++received == 1) {
                // Force another OS read after the receiver has freed the full ring.
                ++bytes[0];
                assert(sender->write(bytes, sizeof(bytes)));
            } else {
                (void)owner.setHalt();
            }
        }
        uint32 timeout(ExTimer*, ExCbInfo*) { return Ex_Halt; }
    } sink{w, deferred};
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    {
        uint8 input[4]{}, output[64]{};
        ExStream::Buffers rx{input, sizeof(input), nullptr, 0};
        ExStream::Buffers tx{nullptr, 0, output, sizeof(output)};
#ifdef WIN32
        ExStream::Async readIo, writeIo;
        rx.async = &readIo;
        tx.async = &writeIo;
#endif
        // Destroy both handles before their borrowed storage.
        ExIoFifo server, client;
#ifdef WIN32
        ExStream::Buffers missing = rx;
        missing.async = nullptr;
        assert(server.prepareBuffers(missing));
        assert(!server.create(&w, name) && server.getError() == EINVAL);
        auto overlap = rx;
        overlap.input = reinterpret_cast<uint8*>(&readIo);
        assert(!server.prepareBuffers(overlap) && server.getError() == EINVAL);
#endif
        assert(server.prepareBuffers(rx) && client.prepareBuffers(tx));
        if (deferred) sink.later.init(&w, &sink, &Receiver::resume);
        else assert(server.linkFramerDirect(&sink, &Receiver::frame));
        assert(server.linkDirect(&sink, &Receiver::onIo));
        assert(server.create(&w, name) && client.open(&w, name));
        sink.sender = &client;
        ExTimer deadline;
        deadline.init(&w, &sink, &Receiver::timeout);
        deadline.start(3000);
        const uint8 data[] = {1, 2, 3, 4};
        assert(client.write(data, sizeof(data)));
        w.process();
        assert(sink.received == 2);
        deadline.stop();
        client.close();
        server.close();
        server.unlinkFramer();
        server.unlinkReceiver();
    }
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
}
} // namespace

int main(int, char** argv) {
    platformPaths();
    ExWatch mainWatch("probe");
    assert(ExModule::init(&mainWatch, argv[0]));
    assert(exWatchMain == &mainWatch && exWatchLast == &mainWatch && !exWatchDisp);
    assert(mainWatch.init(8, 0) && mainWatch.enter());
    precisionTimer(mainWatch);
    assert(mainWatch.leave() && mainWatch.fini());
    for (const bool deferred : {false, true}) {
        assert(mainWatch.init(16, 0) && mainWatch.enter());
        assert(mainWatch.isOwner());
        ownedFifo(mainWatch, deferred);
        assert(mainWatch.leave() && mainWatch.fini());
    }
    for (const bool change : {false, true}) {
        assert(mainWatch.init(16, 0) && mainWatch.enter());
        if (!change) reopenFifo(mainWatch);
        { Probe p(mainWatch, change); p.run(); }
        assert(mainWatch.leave());
        assert(mainWatch.fini());
    }
    ExModule::fini();
    std::puts("Core PASS: owner-supplied FIFO, FIFO reconnect, UDP, 512 cross-watch round trips, queued destination preserved");
}
