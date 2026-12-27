/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exsocket_h__
#define __exsocket_h__

#include "exstream.h"
#include <string>

// Socket address for IPv4, IPv6 and local (Unix domain) sockets. The storage
// keeps the OS socket headers out of this header.
class ExSockAddr {
public:
    enum Family : int32 {
        Invalid,
        IPv4,
        IPv6,
        Local,
    };
    static constexpr uint32 Capacity = 128U;

    ExSockAddr() noexcept;
    // Numeric host only, such as "127.0.0.1" or "::1". Invalid on failure.
    static ExSockAddr parse(const char* host, uint16 port);
    // Blocking name lookup that returns the first result. Do not call it on
    // a watch that must stay responsive.
    static ExSockAddr resolve(const char* host, uint16 port);
    static ExSockAddr local(const char* path);
    static ExSockAddr anyIPv4(uint16 port) { return parse("0.0.0.0", port); }
    static ExSockAddr loopback(uint16 port) { return parse("127.0.0.1", port); }

    bool isValid() const noexcept { return length != 0U; }
    Family getFamily() const noexcept;
    uint16 getPort() const noexcept;
    // "127.0.0.1:80", "[::1]:80" or "unix:/path"
    std::string toString() const;

    const void* data() const noexcept { return storage; }
    void* data() noexcept { return storage; }
    uint32 size() const noexcept { return length; }
    void setSize(uint32 size) noexcept { length = (size <= Capacity) ? size : Capacity; }

private:
    alignas(8) uint8 storage[Capacity];
    uint32 length;
};

// Nonblocking stream socket (TCP or local). connect() reports Opened or Failed
// later; output written before Opened is queued. On Windows the watch waits
// on an event that WSAEventSelect() sets, and the stream still uses the
// readiness procedure onReady().
class ExSocket : public ExStream {
public:
    // Preserve the larger queued writes expected by TCP clients.
    static constexpr size_t DefaultSocketOutputCapacity = 256U * 1024U;
    ExSocket() noexcept;
    bool connect(ExWatch* watch, const ExSockAddr& address);
    // Take ownership of a connected socket, such as one from accept(). This
    // hides ExStream::adopt(), which takes overlapped handles on Windows.
    bool adopt(ExWatch* watch, ExIoFd socket);
    ExSockAddr localAddress() const;
    ExSockAddr peerAddress() const;
    bool setNoDelay(bool enable);
    bool setKeepAlive(bool enable);

protected:
    int64 readSome(void* buffer, size_t size) override;
    int64 writeSome(const void* data, size_t size) override;
    int32 completeOpen() override;
};

// Listening stream socket. Readable reports a waiting connection; take it
// with accept() in the receiver, or the server rejects it.
class ExServer : public ExIoHandle {
public:
    ExServer() noexcept;
    // For local sockets, remove a stale socket file first.
    bool listen(ExWatch* watch, const ExSockAddr& address, int32 backlog = 16);
    // Hand one waiting connection to socket, on watch or this server's watch.
    // Returns false with EAGAIN when no connection is waiting.
    bool accept(ExSocket& socket, ExWatch* watch = nullptr);
    ExSockAddr localAddress() const;

protected:
    // Default I/O procedure: report waiting connections.
    uint32 onAccept(uint32 events);

private:
    uint32 accepted;
};

// Datagram socket (UDP or local) used through the ExStream interface. Each
// write() sends one datagram to the peer set with setPeer(). Datagrams are
// framed one at a time as they arrive: the framer splits each into packets,
// every packet is delivered with Readable, and the rest of the datagram is
// discarded. Without a framer the input is dropped. A datagram the OS refuses
// is dropped with its error in getError(); the socket stays open.
class ExDatagram : public ExStream {
public:
    // One owner per open socket. Construct the storage before the socket.
    template <size_t In, size_t Out, size_t Records = DefaultRecordCapacity>
    struct Storage {
        static_assert(In && In <= InputCapacity && Out && Records, "Invalid datagram capacity");
        std::array<uint8, In> input;
        std::array<uint8, Out> output;
        std::array<size_t, Records> lengths;
        std::array<uint8, (Out < InputCapacity ? Out : InputCapacity)> scratch;
        std::array<ExSockAddr, Records> destinations;
        Buffers buffers() & noexcept {
            return {input.data(), In, output.data(), Out, lengths.data(), Records,
                    scratch.data(), scratch.size(), destinations.data(), Records};
        }
    };

    ExDatagram() noexcept;
    ~ExDatagram() noexcept override;
    // Bind to address. Port 0 chooses a free port.
    bool open(ExWatch* watch, const ExSockAddr& address);
    // Destination of write(). Without one, write() needs a connected socket
    // and otherwise fails with EDESTADDRREQ.
    // Changing the peer does not redirect previously queued datagrams.
    void setPeer(const ExSockAddr& address) noexcept { peer = address; }
    const ExSockAddr& getPeer() const noexcept { return peer; }
    // Sender of the datagram being delivered.
    const ExSockAddr& getSender() const noexcept { return sender; }
    // Send at once without the output queue. Return the byte count, or -1
    // with the errno value in getError().
    int64 sendTo(const void* data, size_t size, const ExSockAddr& to);
    // In the receiver: take the packet being delivered and its sender; a
    // longer packet is truncated. Returns the copied size, or -1 with EAGAIN
    // outside a packet event.
    int64 receiveFrom(void* buffer, size_t size, ExSockAddr* from = nullptr);
    ExSockAddr localAddress() const;

protected:
    int64 readSome(void* buffer, size_t size) override;
    int64 writeSome(const void* data, size_t size) override;

private:
    bool prepareRecords(size_t count) noexcept override;
    bool borrowRecords(ExSockAddr* addresses, size_t count) noexcept override;
    void rememberRecord(size_t index) noexcept override;
    std::unique_ptr<ExSockAddr[]> ownedDestinations;
    ExSockAddr* destinations = nullptr;
    ExSockAddr peer;
    ExSockAddr sender;
};

#endif//__exsocket_h__
