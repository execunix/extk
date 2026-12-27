/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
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
#include <string>

// WatchNet owns the four terminal clients. The optional APPDEMO_CORE
// client stays on the Main Watch. The GUI copies data under the owner lock.
class CoreClient {
public:
    struct Reply {
        uint32 seq, bytes, us;
    };
    struct Trace {
        enum State { Connecting, Online, Retrying, Failed } state = Connecting;
        uint64 received = 0, errors = 0, receivedBytes = 0, totalUs = 0;
        std::array<Reply, 64> replies{};
    };
private:
    Trace trace;
    bool terminal = false;
    unsigned payload = 256, periodUs = 100000, window = 1;
    uint64 nextSend = 0;
    ExWatch* owner = nullptr;
    ExSocket socket;
    ExSockAddr address;
    ExTimer timer;
    // Only the headers must survive until the replies arrive. The watch
    // reuses a single scratch buffer for encoding and payload validation.
    std::array<core::Header, core::StressMaxWindow> requests{};
    std::unique_ptr<uint8_t[]> data;
    core::Header reply{};
    uint32 session = 0, seq = 0;
    size_t head = 0, waiting = 0;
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

    void retry() {
        timer.stop();
        socket.close();
        (void)socket.skip(socket.available());
        head = waiting = 0;
        reply = {};
        ++trace.errors;
        trace.state = Trace::Retrying;
        describe("retry");
        timer.start(1000);
    }

    bool canSend() const noexcept {
        return !paused && waiting < window &&
               core::HeaderSize + payload <= socket.outputCapacity() - socket.pending();
    }

    uint64 deadline() const noexcept {
        return requests[head].stamp + timeoutMs * 1000U;
    }

    // The oldest request keeps its deadline even while sending a burst,
    // waiting for Drained or pausing for the next configuration.
    void schedule() {
        const bool send = canSend();
        if (!send && !waiting) {
            timer.stop();
            return;
        }
        const uint64 due = send && (!waiting || nextSend < deadline()) ? nextSend : deadline();
        timer.start(core::remainingMs(due, core::measurementTick()));
    }

    bool sendRequest(uint64 now) {
        auto& request = requests[(head + waiting) % requests.size()];
        request = {core::Kind::Request, payload, ++seq, session, now};
        const size_t length = core::encode(data.get(), request, core::StressMaxPayload);
        // The largest frame exceeds one direct write by its header. Reserve
        // space for both parts before starting either, even on a slow peer.
        if (length > ExStream::FlushBytes) {
            if (!socket.write(data.get(), core::HeaderSize) ||
                !socket.write(data.get() + core::HeaderSize, payload)) return false;
        } else if (!socket.write(data.get(), length)) return false;
        ++sent;
        ++waiting;
        if (periodUs) {
            if (!nextSend || now > nextSend + 50000U) nextSend = now;
            nextSend += periodUs;
        }
        return true;
    }

    uint32 tick(ExTimer*, ExCbInfo*) {
        const uint64 now = core::measurementTick();
        if (socket.getState() == ExStream::Opening) {
            const uint32 left = core::remainingMs(openDeadline, now);
            if (left) timer.start(left);
            else retry();
        } else if (!socket.isOpen()) {
            trace.state = Trace::Connecting;
            describe("connecting");
            openDeadline = now + timeoutMs * 1000U;
            if (!socket.connect(owner, address)) retry();
            else timer.start(timeoutMs);
        } else if (waiting && now >= deadline()) {
            retry();
        } else {
            // Catch up across coarse timer ticks, but bound each turn on the
            // owning watch even at unlimited rate with a full request window.
            size_t bytes = 0;
            for (unsigned i = 0; i < 16 && bytes < ExStream::FlushBytes && canSend(); ++i) {
                const uint64 stamp = core::measurementTick();
                if (stamp < nextSend) break;
                if (!sendRequest(stamp)) {
                    retry();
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
            ++session;
            seq = 0;
            if (!paused) timer.start(1);
        } else if (event->type == ExIoEvent::Readable) {
            const auto& request = requests[head];
            const auto h = reply;
            reply = {};
            if (!waiting || now >= deadline() ||
                h.kind != core::Kind::Reply || h.size != request.size || h.seq != request.seq ||
                h.session != request.session || h.stamp != request.stamp ||
                socket.read(data.get(), event->size) != h.size ||
                !core::verifyPayload(data.get(), h.size, h, core::StressMaxPayload)) {
                retry();
            } else {
                head = (head + 1) % requests.size();
                --waiting;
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

public:
    bool init(ExWatch& watch, const char* endpoint) {
        const char* const colon = std::strrchr(endpoint, ':');
        if (!colon || endpoint == colon) return false;
        const char* const end = endpoint + std::strlen(endpoint);
        uint16 port = 0;
        const auto parsed = std::from_chars(colon + 1, end, port);
        if (parsed.ec != std::errc() || parsed.ptr != end || !port) return false;
        std::string host(endpoint, colon);
        if (host.size() > 2 && host.front() == '[' && host.back() == ']')
            host = host.substr(1, host.size() - 2);
        return init(watch, ExSockAddr::parse(host.c_str(), port));
    }

    bool init(ExWatch& watch, const ExSockAddr& target, bool monitor = false) {
        terminal = monitor;
        paused = monitor; // Wait for the first confirmed terminal settings.
        address = target;
        data.reset(new (std::nothrow) uint8_t[monitor ? core::StressMaxFrame : core::MaxFrame]);
        if (!address.isValid() || !data ||
            !socket.prepareBuffers(monitor ? core::StressMaxPayload : 8192,
                                   monitor ? 2 * core::StressMaxFrame : 8192) ||
            !socket.linkFramerDirect(this, &CoreClient::frame) ||
            !socket.linkDirect(this, &CoreClient::onIo)) return false;
        owner = &watch;
        timer.init(owner, this, &CoreClient::tick);
        timer.start(1);
        return timer.isActive();
    }

    // Do not let a new command overtake an old request on the TCP socket.
    // Each in-flight request still needs validation under the old settings.
    bool pause() noexcept {
        paused = true;
        return !waiting;
    }

    void configure(unsigned rate, unsigned bytes, unsigned limit = 1) {
        if (!terminal || rate > core::StressMaxRate || !bytes || bytes > core::StressMaxPayload ||
            !limit || limit > requests.size()) return;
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
