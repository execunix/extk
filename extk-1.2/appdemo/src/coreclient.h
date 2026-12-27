/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __coreclient_h__
#define __coreclient_h__

#include <exsocket.h>
#include "../../appcore/src/protocol.h"
#include <charconv>
#include <cstdio>
#include <cstring>
#include <string>

// Optional TCP peer. The Main Watch owns the socket and timer. The GUI
// copies the latest title while holding the same lock as animation frames.
class CoreClient {
    ExWatch* owner = nullptr;
    ExSocket socket;
    ExSockAddr address;
    ExTimer timer;
    core::Header request{core::Kind::Request, 256, 0, 0, 0};
    static constexpr uint32 timeoutMs = 3000;
    uint64 deadline = 0;
    bool waiting = false;
    uint64 sent = 0, received = 0, errors = 0, elapsed = 0;
    char title[192]{};

    void describe(const char* state) {
        std::snprintf(title, sizeof(title), "appcore %s  TX %llu  RX %llu  RTT %.2f ms  ERR %llu",
                      state, static_cast<unsigned long long>(sent),
                      static_cast<unsigned long long>(received), elapsed / 1000.,
                      static_cast<unsigned long long>(errors));
    }

    void retry() {
        timer.stop();
        socket.close();
        (void)socket.skip(socket.available());
        waiting = false;
        ++errors;
        describe("retry");
        timer.start(1000);
    }

    uint32 tick(ExTimer*, ExCbInfo*) {
        if (waiting || socket.getState() == ExStream::Opening) {
            const uint32 left = core::remainingMs(deadline, core::measurementTick());
            if (left) timer.start(left);
            else retry();
        } else if (!socket.isOpen()) {
            describe("connecting");
            deadline = core::measurementTick() + timeoutMs * 1000U;
            if (!socket.connect(owner, address)) retry();
            else timer.start(timeoutMs);
        } else {
            uint8_t data[core::MaxFrame];
            ++request.seq;
            request.stamp = core::measurementTick();
            deadline = request.stamp + timeoutMs * 1000U;
            const size_t length = core::encode(data, request);
            if (!socket.write(data, length)) retry();
            else {
                ++sent;
                waiting = true;
                timer.start(timeoutMs);
            }
        }
        return Ex_Continue;
    }

    uint32 frame(ExStream* stream, ExIoPacket* packet) {
        if (packet->available < core::HeaderSize) return Ex_Continue;
        uint8_t bytes[core::HeaderSize];
        core::Header h{};
        // Deliver malformed headers to onIo(), which can close the connection.
        packet->length = core::decode(bytes, stream->peek(bytes, sizeof(bytes)), h)
            ? core::HeaderSize + h.size : core::HeaderSize;
        return Ex_Continue;
    }

    uint32 onIo(ExSocket*, ExIoEvent* event) {
        const uint64 now = core::measurementTick();
        if ((event->type == ExIoEvent::Opened || event->type == ExIoEvent::Readable) &&
            now >= deadline) {
            retry();
            return Ex_Continue;
        }
        if (event->type == ExIoEvent::Opened) {
            ++request.session;
            request.seq = 0;
            timer.start(1);
        } else if (event->type == ExIoEvent::Readable) {
            core::Header h{};
            uint8_t data[core::MaxFrame];
            const size_t n = socket.read(data, event->size);
            if (!waiting || !core::decode(data, n, h) || !core::verify(data, n, h) ||
                h.kind != core::Kind::Reply || h.size != request.size || h.seq != request.seq ||
                h.session != request.session || h.stamp != request.stamp) {
                retry();
            } else {
                waiting = false;
                ++received;
                elapsed = now - h.stamp;
                describe("TCP");
                timer.start(100);
            }
        } else if (event->type != ExIoEvent::Drained) {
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
        address = ExSockAddr::parse(host.c_str(), port);
        if (!address.isValid() || !socket.prepareBuffers(8192, 8192) ||
            !socket.linkFramerDirect(this, &CoreClient::frame) ||
            !socket.linkDirect(this, &CoreClient::onIo)) return false;
        owner = &watch;
        timer.init(owner, this, &CoreClient::tick);
        timer.start(1);
        return timer.isActive();
    }

    const char* status() const noexcept { return title; }
    ~CoreClient() {
        timer.fini();
        socket.close();
        socket.unlinkFramer();
        socket.unlinkReceiver();
    }
};

#endif//__coreclient_h__
