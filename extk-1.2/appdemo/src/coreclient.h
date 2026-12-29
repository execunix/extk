/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __coreclient_h__
#define __coreclient_h__

#include <exsocket.h>
#include "../../appcore/src/protocol.h"
#include <array>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>
#include <string_view>

// WatchNet owns the four terminal clients. The optional APPDEMO_CORE
// client stays on the Main Watch. The GUI copies data under the owner lock.
class CoreClient {
public:
    enum class Pause { Verified, Pending, Aborted };
    using Rings = ExStream::Storage<core::StressMaxPayload, 2 * core::StressMaxFrame>;
    using Frame = std::array<uint8_t, core::StressMaxFrame>;
    struct TitleStorage {
        ExStream::Storage<8192, 8192> io;
        std::array<uint8_t, core::MaxFrame> frame;
    };
    struct Reply {
        uint32 seq, bytes, us;
    };
    struct Trace {
        enum State { Connecting, Online, Retrying, Failed } state = Connecting;
        uint64 received = 0, errors = 0, receivedBytes = 0, totalUs = 0;
        // A reconnect cannot prove the outcome of an earlier request.
        uint64 unverified = 0;
        std::array<Reply, 64> replies{};
    };
private:
    Trace trace;
    bool terminal = false;
    unsigned payload = 256, periodUs = 100000, window = 1;
    uint64 nextSend = 0;
    ExWatch* owner = nullptr;
    std::unique_ptr<uint8_t[]> ownedFrame;
    uint8_t* data = nullptr;
    ExSocket socket;
    ExSockAddr address;
    ExTimer timer;
    core::RequestWindow requests;
    core::Header reply{};
    static constexpr uint32 timeoutMs = 3000;
    uint64 openDeadline = 0;
    bool paused = false;
    uint64 sent = 0, elapsed = 0;
    char title[192]{};

    void describe(const char* state) {
        if (terminal) return;
        std::snprintf(title, sizeof(title), "appcore %s  TX %llu  RX %llu  RTT %.2f ms  ERR %llu",
                      state, static_cast<unsigned long long>(sent),
                      static_cast<unsigned long long>(trace.received), elapsed / 1000.,
                      static_cast<unsigned long long>(trace.errors));
    }

    void retry(bool writeFailed = false) {
        timer.stop();
        socket.close();
        (void)socket.skip(socket.available());
        trace.unverified += requests.abandon() + (writeFailed ? 1U : 0U);
        reply = {};
        ++trace.errors;
        trace.state = Trace::Retrying;
        describe("retry");
        timer.start(1000);
    }

    bool canSend() const noexcept {
        return !paused && requests.occupied() < window &&
               core::HeaderSize + payload <= socket.outputCapacity() - socket.pending();
    }

    // The oldest request keeps its deadline even while sending a burst,
    // waiting for Drained or pausing for the next configuration.
    void schedule() {
        const bool send = canSend();
        if (!send && !requests.occupied()) {
            timer.stop();
            return;
        }
        const uint64 deadline = requests.deadline();
        const uint64 due = send && (!deadline || nextSend < deadline) ? nextSend : deadline;
        const uint64 now = core::measurementTick();
        if (!timer.startUs(due > now ? due - now : 0)) retry();
    }

    bool sendRequest(uint64 now) {
        const core::Header request{core::Kind::Request, payload, requests.sent() + 1U, requests.session(), now};
        const size_t length = core::encode(data, request, core::StressMaxPayload);
        // The largest frame exceeds one direct write by its header. Reserve
        // space for both parts before starting either, even on a slow peer.
        if (length > ExStream::FlushBytes) {
            if (!socket.write(data, core::HeaderSize) ||
                !socket.write(data + core::HeaderSize, payload)) return false;
        } else if (!socket.write(data, length)) return false;
        if (!requests.record(request)) return false;
        ++sent;
        if (periodUs) {
            if (!nextSend || now > nextSend + 50000U) nextSend = now;
            nextSend += periodUs;
        }
        return true;
    }

    uint32 tick(ExTimer*, ExCbInfo*) {
        const uint64 now = core::measurementTick();
        if (socket.getState() == ExStream::Opening) {
            if (now >= openDeadline || !timer.startUs(openDeadline - now)) retry();
        } else if (!socket.isOpen()) {
            trace.state = Trace::Connecting;
            describe("connecting");
            openDeadline = now + timeoutMs * 1000U;
            if (!socket.connect(owner, address)) retry();
            else timer.start(timeoutMs);
        } else if (requests.expired(now)) {
            retry();
        } else {
            // Catch up across coarse timer ticks, but bound each turn on the
            // owning watch even at unlimited rate with a full request window.
            size_t bytes = 0;
            for (unsigned i = 0; i < 16 && bytes < ExStream::FlushBytes && canSend(); ++i) {
                const uint64 stamp = core::measurementTick();
                if (stamp < nextSend || requests.expired(stamp)) break;
                if (!sendRequest(stamp)) {
                    retry(true);
                    return Ex_Continue;
                }
                bytes += core::HeaderSize + payload;
            }
            schedule();
        }
        return Ex_Continue;
    }

    uint32 frame(ExStream* stream, ExIoPacket* packet) {
        // A 64 KiB payload occupies the entire input ring. Consume its
        // header first and keep it across partial reads of the body.
        if (!reply.size) {
            if (packet->available < core::HeaderSize) return Ex_Continue;
            uint8_t bytes[core::HeaderSize];
            core::Header h{};
            if (!core::decode(bytes, stream->peek(bytes, sizeof(bytes)), h,
                              terminal ? core::StressMaxPayload : core::MaxPayload)) {
                packet->length = core::HeaderSize; // onIo() rejects the malformed header.
                return Ex_Continue;
            }
            reply = h;
            packet->skip = core::HeaderSize;
        }
        packet->length = reply.size;
        return Ex_Continue;
    }

    uint32 onIo(ExSocket*, ExIoEvent* event) {
        const uint64 now = core::measurementTick();
        if (event->type == ExIoEvent::Opened && now >= openDeadline) {
            retry();
            return Ex_Continue;
        }
        if (event->type == ExIoEvent::Opened) {
            if (terminal) (void)socket.setNoDelay(true);
            nextSend = 0;
            if (!requests.begin(timeoutMs)) retry();
            else if (!paused) timer.start(1);
        } else if (event->type == ExIoEvent::Readable) {
            const auto h = reply;
            reply = {};
            if (event->size != h.size || socket.read(data, event->size) != h.size ||
                !core::verifyPayload(data, h.size, h, terminal ? core::StressMaxPayload : core::MaxPayload) ||
                requests.acknowledge(h, now) != core::RequestWindow::Reply::Accepted) {
                retry();
            } else {
                socket.refresh();
                elapsed = now - h.stamp;
                trace.state = Trace::Online;
                if (terminal) {
                    trace.replies[trace.received % trace.replies.size()] =
                        {h.seq, h.size, static_cast<uint32>(elapsed)};
                } else nextSend = now + 100000U;
                ++trace.received;
                trace.receivedBytes += h.size;
                trace.totalUs += elapsed;
                describe("TCP");
                schedule();
            }
        } else if (event->type == ExIoEvent::Drained) {
            schedule();
        } else {
            retry();
        }
        return Ex_Continue;
    }

    bool start(ExWatch& watch, const ExSockAddr& target, bool monitor, uint8_t* frameBytes) {
        terminal = paused = monitor;
        address = target;
        data = frameBytes;
        if (!address.isValid() || !data ||
            !socket.linkFramerDirect(this, &CoreClient::frame) ||
            !socket.linkDirect(this, &CoreClient::onIo)) return false;
        owner = &watch;
        timer.init(owner, this, &CoreClient::tick);
        timer.start(1);
        return timer.isActive();
    }

public:
    bool init(ExWatch& watch, const char* endpoint) {
        return init(watch, endpoint, nullptr);
    }

    bool init(ExWatch& watch, const char* endpoint, TitleStorage* storage) {
        if (!endpoint) return false;
        const char* const colon = std::strrchr(endpoint, ':');
        if (!colon || endpoint == colon) return false;
        const char* const end = endpoint + std::strlen(endpoint);
        uint16 port = 0;
        const auto parsed = std::from_chars(colon + 1, end, port);
        if (parsed.ec != std::errc() || parsed.ptr != end || !port) return false;
        std::string_view host(endpoint, static_cast<size_t>(colon - endpoint));
        if (host.size() > 2 && host.front() == '[' && host.back() == ']')
            host = host.substr(1, host.size() - 2);
        char numeric[64]{};
        if (host.size() >= sizeof(numeric)) return false;
        std::memcpy(numeric, host.data(), host.size());
        const auto target = ExSockAddr::parse(numeric, port);
        if (!storage) return init(watch, target);
        return socket.prepareBuffers(storage->io.buffers()) &&
               start(watch, target, false, storage->frame.data());
    }

    // Standalone callers without storage allocate only during initialization.
    bool init(ExWatch& watch, const ExSockAddr& target, bool monitor = false) {
        if (!socket.prepareBuffers(monitor ? core::StressMaxPayload : 8192,
                                   monitor ? 2 * core::StressMaxFrame : 8192)) return false;
        ownedFrame.reset(new (std::nothrow) uint8_t[monitor ? core::StressMaxFrame : core::MaxFrame]);
        return start(watch, target, monitor, ownedFrame.get());
    }

    // The owner keeps the rings and the watch-local frame alive across retries.
    bool init(ExWatch& watch, const ExSockAddr& target, Rings& io, Frame& scratch) {
        return socket.prepareBuffers(io.buffers()) && start(watch, target, true, scratch.data());
    }

    // Do not let a new command overtake an old request on the TCP socket.
    // Each in-flight request still needs validation under the old settings.
    Pause pauseStatus() noexcept {
        paused = true;
        if (trace.unverified || trace.state == Trace::Retrying) return Pause::Aborted;
        return requests.occupied() ? Pause::Pending : Pause::Verified;
    }

    bool pause() noexcept { return pauseStatus() == Pause::Verified; }

    void configure(unsigned rate, unsigned bytes, unsigned limit = 1) {
        if (!terminal || rate > core::StressMaxRate || !bytes || bytes > core::StressMaxPayload ||
            !limit || limit > core::StressMaxWindow) return;
        const unsigned period = rate ? 1000000U / rate : 0;
        if (!paused && payload == bytes && periodUs == period && window == limit) return;
        paused = false;
        payload = bytes;
        window = limit;
        periodUs = period;
        nextSend = 0;
        if (socket.getState() == ExStream::Open) schedule();
    }

    const Trace& snapshot() const noexcept { return trace; }
    const char* status() const noexcept { return title; }
    ~CoreClient() {
        timer.fini();
        socket.close();
        socket.unlinkFramer();
        socket.unlinkReceiver();
    }
};

#endif//__coreclient_h__
