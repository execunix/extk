/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exsocket.h"
#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>
#ifdef WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#if defined(_MSC_VER) || __has_include(<afunix.h>)
#include <afunix.h>
#else
struct sockaddr_un {
    ADDRESS_FAMILY sun_family;
    char sun_path[108];
};
#endif
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
#else // __linux__
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif // WIN32

static_assert(sizeof(sockaddr_storage) <= ExSockAddr::Capacity, "ExSockAddr storage is too small");

// Socket layer: the few places where Winsock and POSIX sockets differ.
//
#ifdef WIN32
using SocketFd = SOCKET;
static constexpr SocketFd NoSocket = INVALID_SOCKET;
static constexpr int SendFlags = 0;
static SocketFd toSocket(ExIoFd fd) noexcept { return reinterpret_cast<SOCKET>(fd); }
static ExIoFd toHandle(SocketFd fd) noexcept { return reinterpret_cast<ExIoFd>(fd); }
static int32 socketError() noexcept { return exErrnoFromWinsock(WSAGetLastError()); }
static void closeSocket(SocketFd fd) noexcept { (void)closesocket(fd); }
static int ioSize(size_t size) noexcept { return static_cast<int>(std::min<size_t>(size, INT_MAX)); }
#else // __linux__
using SocketFd = int;
static constexpr SocketFd NoSocket = -1;
static constexpr int SendFlags = MSG_NOSIGNAL; // a closed peer reports EPIPE, not SIGPIPE
static SocketFd toSocket(ExIoFd fd) noexcept { return fd; }
static ExIoFd toHandle(SocketFd fd) noexcept { return fd; }
static int32 socketError() noexcept { return errno; }
static void closeSocket(SocketFd fd) noexcept { (void)::close(fd); }
static size_t ioSize(size_t size) noexcept { return size; }
#endif // WIN32

// Returns 0 or the errno value of the failed startup.
static int32 socketStartup() noexcept {
#ifdef WIN32
    return exWinsockStartup();
#else // __linux__
    return 0;
#endif // WIN32
}

// class ExSockAddr
//
ExSockAddr::ExSockAddr() noexcept : storage{}, length(0U) {
}

ExSockAddr ExSockAddr::parse(const char* host, uint16 port) {
    ExSockAddr address;
    if (host == nullptr || socketStartup() != 0) {
        return address;
    }
    auto* v4 = static_cast<sockaddr_in*>(address.data());
    if (inet_pton(AF_INET, host, &v4->sin_addr) == 1) {
        v4->sin_family = AF_INET;
        v4->sin_port = htons(port);
        address.length = sizeof(sockaddr_in);
        return address;
    }
    address = ExSockAddr();
    auto* v6 = static_cast<sockaddr_in6*>(address.data());
    if (inet_pton(AF_INET6, host, &v6->sin6_addr) == 1) {
        v6->sin6_family = AF_INET6;
        v6->sin6_port = htons(port);
        address.length = sizeof(sockaddr_in6);
        return address;
    }
    return ExSockAddr();
}

ExSockAddr ExSockAddr::resolve(const char* host, uint16 port) {
    ExSockAddr address = parse(host, port);
    if (address.isValid() || host == nullptr || socketStartup() != 0) {
        return address;
    }
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* list = nullptr;
    if (getaddrinfo(host, nullptr, &hints, &list) != 0 || list == nullptr) {
        return address;
    }
    if (list->ai_addrlen <= Capacity &&
        (list->ai_family == AF_INET || list->ai_family == AF_INET6)) {
        memcpy(address.storage, list->ai_addr, list->ai_addrlen);
        address.length = static_cast<uint32>(list->ai_addrlen);
        if (list->ai_family == AF_INET) {
            static_cast<sockaddr_in*>(address.data())->sin_port = htons(port);
        } else {
            static_cast<sockaddr_in6*>(address.data())->sin6_port = htons(port);
        }
    }
    freeaddrinfo(list);
    return address;
}

ExSockAddr ExSockAddr::local(const char* path) {
    ExSockAddr address;
    auto* un = static_cast<sockaddr_un*>(address.data());
    if (path == nullptr || path[0] == '\0' || strlen(path) >= sizeof(un->sun_path)) {
        return address;
    }
    const size_t size = strlen(path);
    un->sun_family = AF_UNIX;
    memcpy(un->sun_path, path, size + 1U);
    address.length = static_cast<uint32>(offsetof(sockaddr_un, sun_path) + size + 1U);
    return address;
}

ExSockAddr::Family ExSockAddr::getFamily() const noexcept {
    if (length == 0U) {
        return Invalid;
    }
    switch (static_cast<const sockaddr*>(data())->sa_family) {
    case AF_INET: return IPv4;
    case AF_INET6: return IPv6;
    case AF_UNIX: return Local;
    default: return Invalid;
    }
}

uint16 ExSockAddr::getPort() const noexcept {
    switch (getFamily()) {
    case IPv4: return ntohs(static_cast<const sockaddr_in*>(data())->sin_port);
    case IPv6: return ntohs(static_cast<const sockaddr_in6*>(data())->sin6_port);
    default: return 0U;
    }
}

std::string ExSockAddr::toString() const {
    char host[INET6_ADDRSTRLEN] = "";
    char text[INET6_ADDRSTRLEN + 16];
    switch (getFamily()) {
    case IPv4:
        (void)inet_ntop(AF_INET, &static_cast<const sockaddr_in*>(data())->sin_addr, host, sizeof(host));
        (void)snprintf(text, sizeof(text), "%s:%u", host, getPort());
        return text;
    case IPv6:
        (void)inet_ntop(AF_INET6, &static_cast<const sockaddr_in6*>(data())->sin6_addr, host, sizeof(host));
        (void)snprintf(text, sizeof(text), "[%s]:%u", host, getPort());
        return text;
    case Local: {
        const auto* un = static_cast<const sockaddr_un*>(data());
        const size_t offset = offsetof(sockaddr_un, sun_path);
        const size_t size = (length > offset) ? strnlen(un->sun_path, length - offset) : 0U;
        return "unix:" + std::string(un->sun_path, size);
    }
    default:
        return std::string();
    }
}

// Socket helpers
//
static SocketFd openSocket(const ExSockAddr& address, int type, int32& error) {
    if (!address.isValid()) {
        error = EINVAL;
        return NoSocket;
    }
    error = socketStartup();
    if (error != 0) {
        return NoSocket;
    }
    const int family = static_cast<const sockaddr*>(address.data())->sa_family;
#ifdef WIN32
    // Retain the default socket() overlap capability together with
    // non-inheritance. The watch still uses WSAEventSelect and FIONBIO.
    const SocketFd fd = WSASocketW(family, type, 0, nullptr, 0U,
                                   WSA_FLAG_OVERLAPPED | WSA_FLAG_NO_HANDLE_INHERIT);
    u_long nonblocking = 1U;
    if (fd != NoSocket && ioctlsocket(fd, FIONBIO, &nonblocking) != 0) {
        error = socketError();
        closeSocket(fd);
        return NoSocket;
    }
#else // __linux__
    const SocketFd fd = socket(family, type | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
#endif // WIN32
    if (fd == NoSocket) {
        error = socketError();
    }
    return fd;
}

static ExSockAddr socketName(ExIoFd fd, bool peer) {
    ExSockAddr address;
    if (fd == ExIoFdNone) {
        return address;
    }
    socklen_t size = ExSockAddr::Capacity;
    auto* name = static_cast<sockaddr*>(address.data());
    const int r = peer ? getpeername(toSocket(fd), name, &size)
                       : getsockname(toSocket(fd), name, &size);
    if (r == 0) {
        address.setSize(static_cast<uint32>(size));
    }
    return address;
}

static bool setOption(SocketFd fd, int level, int name, bool enable) {
    const int value = enable ? 1 : 0;
    return fd != NoSocket &&
           setsockopt(fd, level, name, reinterpret_cast<const char*>(&value), sizeof(value)) == 0;
}

#ifdef __linux__
// The pending error of a socket that the watch reported with EPOLLERR.
static int32 pendingError(ExIoFd fd) {
    int error = 0;
    socklen_t size = sizeof(error);
    if (getsockopt(toSocket(fd), SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &size) != 0) {
        return socketError();
    }
    return error;
}
#endif

// class ExSocket
//
ExSocket::ExSocket() noexcept {
    setBufferLimits(InputCapacity, DefaultSocketOutputCapacity);
}

bool ExSocket::connect(ExWatch* target, const ExSockAddr& address) {
    close();
    int32 error = 0;
    const SocketFd fd = openSocket(address, SOCK_STREAM, error);
    if (fd == NoSocket) {
        setError(error);
        return false;
    }
#ifdef WIN32
    // Select the events first, so that FD_CONNECT cannot be missed. Winsock
    // reports a nonblocking connect in progress as WSAEWOULDBLOCK.
    if (!begin(target, toHandle(fd), ReadWrite, true, Readiness)) {
        return false;
    }
    if (::connect(fd, static_cast<const sockaddr*>(address.data()), address.size()) != 0) {
        error = socketError();
        if (error != EAGAIN && error != EINPROGRESS) {
            close();
            setError(error);
            return false;
        }
    }
    return true;
#else // __linux__
    if (::connect(fd, static_cast<const sockaddr*>(address.data()), address.size()) != 0 &&
        errno != EINPROGRESS) {
        error = errno;
        closeSocket(fd);
        setError(error);
        return false;
    }
    // Even an immediate connect reports Opened from the watch.
    return begin(target, toHandle(fd), ReadWrite, true, Readiness);
#endif // WIN32
}

bool ExSocket::adopt(ExWatch* target, ExIoFd fd) {
#ifdef WIN32
    if (fd == ExIoFdNone || toSocket(fd) == NoSocket) {
        close();
        setError(EBADF);
        return false;
    }
    return begin(target, fd, ReadWrite, false, Readiness); // WSAEventSelect() sets nonblocking
#else // __linux__
    return ExStream::adopt(target, fd, ReadWrite);
#endif // WIN32
}

ExSockAddr ExSocket::localAddress() const {
    return socketName(getHandle(), false);
}

ExSockAddr ExSocket::peerAddress() const {
    return socketName(getHandle(), true);
}

bool ExSocket::setNoDelay(bool enable) {
    if (isOpen() && setOption(toSocket(getHandle()), IPPROTO_TCP, TCP_NODELAY, enable)) {
        return true;
    }
    setError(isOpen() ? socketError() : EBADF);
    return false;
}

bool ExSocket::setKeepAlive(bool enable) {
    if (isOpen() && setOption(toSocket(getHandle()), SOL_SOCKET, SO_KEEPALIVE, enable)) {
        return true;
    }
    setError(isOpen() ? socketError() : EBADF);
    return false;
}

int64 ExSocket::readSome(void* buffer, size_t size) {
    const auto n = recv(toSocket(getHandle()), static_cast<char*>(buffer), ioSize(size), 0);
    return (n >= 0) ? static_cast<int64>(n) : -static_cast<int64>(socketError());
}

int64 ExSocket::writeSome(const void* data, size_t size) {
    const auto n = send(toSocket(getHandle()), static_cast<const char*>(data), ioSize(size), SendFlags);
    return (n >= 0) ? static_cast<int64>(n) : -static_cast<int64>(socketError());
}

int32 ExSocket::completeOpen() {
#ifdef WIN32
    return getEventError(); // from FD_CONNECT
#else // __linux__
    return pendingError(getHandle());
#endif // WIN32
}

// class ExServer
//
ExServer::ExServer() noexcept : ExIoHandle(), accepted(0U) {
    setIoProc(&ExServer::onAccept);
}

bool ExServer::listen(ExWatch* target, const ExSockAddr& address, int32 backlog) {
    close();
    int32 error = 0;
    const SocketFd fd = openSocket(address, SOCK_STREAM, error);
    if (fd == NoSocket) {
        setError(error);
        return false;
    }
#ifndef WIN32
    // On Windows SO_REUSEADDR would let another socket take the port.
    if (address.getFamily() != ExSockAddr::Local) {
        (void)setOption(fd, SOL_SOCKET, SO_REUSEADDR, true);
    }
#endif // WIN32
    if (bind(fd, static_cast<const sockaddr*>(address.data()), address.size()) != 0 ||
        ::listen(fd, backlog) != 0) {
        error = socketError();
        closeSocket(fd);
        setError(error);
        return false;
    }
    return attach(target, toHandle(fd), EPOLLIN, Readiness);
}

// Take one waiting connection, or NoSocket with the errno value in error.
static SocketFd acceptSocket(ExIoFd listener, int32& error) {
#ifdef WIN32
    const SocketFd fd = ::accept(toSocket(listener), nullptr, nullptr);
#else // __linux__
    const SocketFd fd = accept4(listener, nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC);
#endif // WIN32
    error = (fd == NoSocket) ? socketError() : 0;
    return fd;
}

bool ExServer::accept(ExSocket& socket, ExWatch* target) {
    if (!isOpen()) {
        setError(EBADF);
        return false;
    }
    int32 error = 0;
    const SocketFd fd = acceptSocket(getHandle(), error);
    if (fd == NoSocket) {
        setError(error);
        return false;
    }
    ++accepted;
    if (!socket.adopt(target ? target : getWatch(), toHandle(fd))) {
        setError(socket.getError());
        return false;
    }
    return true;
}

ExSockAddr ExServer::localAddress() const {
    return socketName(getHandle(), false);
}

uint32 ExServer::onAccept(uint32 events) {
    if ((events & EPOLLERR) != 0U) {
#ifdef WIN32
        const int32 error = getEventError();
#else // __linux__
        const int32 error = pendingError(getHandle());
#endif // WIN32
        (void)fail(error != 0 ? error : EIO);
        return Ex_Continue;
    }
    if ((events & EPOLLIN) == 0U) {
        return Ex_Continue;
    }
    touch(); // a waiting connection counts as activity
    const uint32 before = accepted;
    if (!emit(ExIoEvent::Readable) || !isOpen()) {
        return Ex_Continue;
    }
    if (accepted == before) {
        // Unclaimed connections would wake the watch forever.
        int32 error = 0;
        const SocketFd fd = acceptSocket(getHandle(), error);
        if (fd != NoSocket) {
            closeSocket(fd);
        }
    }
    return Ex_Continue;
}

// class ExDatagram
//
ExDatagram::ExDatagram() noexcept : ExStream(true), peer(), sender() {
}

ExDatagram::~ExDatagram() noexcept {
}

bool ExDatagram::prepareRecords(size_t count) noexcept {
    if (count > static_cast<size_t>(PTRDIFF_MAX) / sizeof(ExSockAddr)) return false;
    ExSockAddr* const slots = count ? new (std::nothrow) ExSockAddr[count] : nullptr;
    if (count && !slots) return false;
    ownedDestinations.reset(slots);
    destinations = slots;
    return true;
}

bool ExDatagram::borrowRecords(ExSockAddr* addresses, size_t count) noexcept {
    if (count && !addresses) return false;
    ownedDestinations.reset();
    destinations = addresses;
    return true;
}

void ExDatagram::rememberRecord(size_t index) noexcept {
    destinations[index] = peer;
}

bool ExDatagram::open(ExWatch* target, const ExSockAddr& address) {
    close();
    int32 error = 0;
    const SocketFd fd = openSocket(address, SOCK_DGRAM, error);
    if (fd == NoSocket) {
        setError(error);
        return false;
    }
    if (bind(fd, static_cast<const sockaddr*>(address.data()), address.size()) != 0) {
        error = socketError();
        closeSocket(fd);
        setError(error);
        return false;
    }
    return begin(target, toHandle(fd), ReadWrite, false, Readiness);
}

int64 ExDatagram::sendTo(const void* data, size_t size, const ExSockAddr& to) {
    if (!isOpen() || !to.isValid()) {
        setError(isOpen() ? EINVAL : EBADF);
        return -1;
    }
    const auto n = sendto(toSocket(getHandle()), static_cast<const char*>(data), ioSize(size),
                          SendFlags, static_cast<const sockaddr*>(to.data()), to.size());
    if (n < 0) {
        setError(socketError());
        return -1;
    }
    touch();
    return static_cast<int64>(n);
}

int64 ExDatagram::receiveFrom(void* buffer, size_t size, ExSockAddr* from) {
    const size_t left = available();
    if (left == 0U || !isPacketEvent()) {
        setError(isOpen() ? EAGAIN : EBADF);
        return -1;
    }
    const size_t copied = read(buffer, std::min(size, left));
    (void)skip(available()); // a packet is taken whole
    if (from != nullptr) {
        *from = sender;
    }
    return static_cast<int64>(copied);
}

ExSockAddr ExDatagram::localAddress() const {
    return socketName(getHandle(), false);
}

int64 ExDatagram::readSome(void* buffer, size_t size) {
    ExSockAddr from;
    socklen_t length = ExSockAddr::Capacity;
#ifdef WIN32
    const int flags = 0;
#else
    // Ask Linux for the original length so a truncated prefix is never parsed.
    const int flags = MSG_TRUNC;
#endif
    const auto n = recvfrom(toSocket(getHandle()), static_cast<char*>(buffer), ioSize(size), flags,
                      static_cast<sockaddr*>(from.data()), &length);
    if (n < 0) {
        const int32 error = socketError();
        if (error == ECONNREFUSED || error == ECONNRESET ||
            error == EHOSTUNREACH || error == ENETUNREACH) {
            // An ICMP error from an earlier send; Winsock reports ECONNRESET.
            // Report it and keep the socket.
            setError(error);
            return -EAGAIN;
        } else {
            return -static_cast<int64>(error);
        }
    }
    from.setSize(static_cast<uint32>(length));
    sender = from;
    return static_cast<int64>(n);
}

int64 ExDatagram::writeSome(const void* data, size_t size) {
    // Without a peer, a socket that is not connected fails with EDESTADDRREQ.
    const SocketFd fd = toSocket(getHandle());
    const char* const bytes = static_cast<const char*>(data);
    const auto& address = pendingRecords() ? destinations[frontRecord()] : peer;
    const auto n = address.isValid()
        ? sendto(fd, bytes, ioSize(size), SendFlags,
                 static_cast<const sockaddr*>(address.data()), address.size())
        : send(fd, bytes, ioSize(size), SendFlags);
    return (n >= 0) ? static_cast<int64>(n) : -static_cast<int64>(socketError());
}
