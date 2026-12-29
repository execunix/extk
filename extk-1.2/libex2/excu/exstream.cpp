/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exstream.h"
#include "exoverlap.h"
#include "exsocket.h"
#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdint>
#include <cstring>
#include <new>
#include <string_view>
#include <utility>
#ifdef WIN32
#include <winsock2.h>
#include "exiconv.h"
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
#else // __linux__
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif // WIN32

#ifdef WIN32
// Windows helpers
//
int32 exErrnoFromWin32(uint32 error) noexcept {
    switch (error) {
    case ERROR_SUCCESS: return 0;
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_INVALID_NAME:
    case ERROR_BAD_PATHNAME: return ENOENT;
    case ERROR_ACCESS_DENIED: return EACCES;
    case ERROR_SHARING_VIOLATION:
    case ERROR_PIPE_BUSY:
    case ERROR_BUSY: return EBUSY;
    case ERROR_INVALID_HANDLE: return EBADF;
    case ERROR_NOT_ENOUGH_MEMORY:
    case ERROR_OUTOFMEMORY: return ENOMEM;
    case ERROR_INVALID_PARAMETER: return EINVAL;
    case ERROR_BROKEN_PIPE:
    case ERROR_NO_DATA:
    case ERROR_PIPE_NOT_CONNECTED: return EPIPE;
    case ERROR_OPERATION_ABORTED: return ECANCELED;
    case ERROR_IO_PENDING:
    case ERROR_IO_INCOMPLETE: return EAGAIN;
    case ERROR_DEVICE_NOT_CONNECTED:
    case ERROR_DEV_NOT_EXIST:
    case ERROR_FILE_INVALID: return ENODEV;
    case ERROR_SEM_TIMEOUT: return EX_TIMEDOUT;
    case ERROR_NOT_SUPPORTED:
    case ERROR_INVALID_FUNCTION: return ENOTSUP;
    case ERROR_TOO_MANY_OPEN_FILES: return EMFILE;
    default: return EIO;
    }
}

int32 exErrnoFromWinsock(int32 error) noexcept {
    switch (error) {
    case 0: return 0;
    case WSAEINTR: return EINTR;
    case WSAEWOULDBLOCK: return EAGAIN;
    case WSAEINPROGRESS: return EINPROGRESS;
    case WSAEALREADY: return EALREADY;
    case WSAENOTSOCK: return ENOTSOCK;
    case WSAEDESTADDRREQ: return EDESTADDRREQ;
    case WSAEMSGSIZE: return EMSGSIZE;
    case WSAEAFNOSUPPORT: return EAFNOSUPPORT;
    case WSAEADDRINUSE: return EADDRINUSE;
    case WSAEADDRNOTAVAIL: return EADDRNOTAVAIL;
    case WSAENETDOWN: return ENETDOWN;
    case WSAENETUNREACH: return ENETUNREACH;
    case WSAENETRESET: return ENETRESET;
    case WSAECONNABORTED: return ECONNABORTED;
    case WSAECONNRESET: return ECONNRESET;
    case WSAENOBUFS: return ENOBUFS;
    case WSAEISCONN: return EISCONN;
    case WSAENOTCONN: return ENOTCONN;
    case WSAESHUTDOWN: return EPIPE;
    case WSAETIMEDOUT: return EX_TIMEDOUT;
    case WSAECONNREFUSED: return ECONNREFUSED;
    case WSAEHOSTUNREACH: return EHOSTUNREACH;
    case WSAEHOSTDOWN: return EHOSTUNREACH;
    case WSAEMFILE: return EMFILE;
    case WSAEACCES: return EACCES;
    case WSAEINVAL: return EINVAL;
    case WSAEFAULT: return EFAULT;
    case WSAEBADF: return EBADF;
    case WSAEPROTONOSUPPORT:
    case WSAESOCKTNOSUPPORT:
    case WSAEOPNOTSUPP: return ENOTSUP;
    case WSANOTINITIALISED: return ENXIO;
    default: return EIO;
    }
}

// A dynamically initialized local static uses a heap-backed first-use
// guard with some MinGW runtimes. The native once state is static storage.
static BOOL CALLBACK beginWinsock(PINIT_ONCE, PVOID context, PVOID*) noexcept {
    WSADATA data;
    const int r = WSAStartup(MAKEWORD(2, 2), &data);
    *static_cast<int32*>(context) = r ? exErrnoFromWinsock(r) : 0;
    return TRUE; // Remember a failed startup too, as in the original API.
}

int32 exWinsockStartup() noexcept {
    static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
    static int32 result = 0;
    if (!InitOnceExecuteOnce(&once, beginWinsock, &result, nullptr)) {
        return exErrnoFromWin32(GetLastError());
    }
    return result;
}

// Network events for the readiness bits a socket handle watches. FD_CLOSE is
// always on, as EPOLLHUP is with epoll.
static long socketEvents(uint32 events) noexcept {
    long mask = FD_CLOSE;
    if ((events & EPOLLIN) != 0U) {
        mask |= FD_READ | FD_ACCEPT;
    }
    if ((events & EPOLLOUT) != 0U) {
        mask |= FD_WRITE | FD_CONNECT;
    }
    return mask;
}
#endif // WIN32

static bool validHandle(ExIoFd fd) noexcept {
#ifdef WIN32
    return fd != ExIoFdNone && fd != INVALID_HANDLE_VALUE;
#else // __linux__
    return fd >= 0;
#endif // WIN32
}

static void closeHandle(ExIoFd fd, ExIoHandle::Model model) noexcept {
    if (!validHandle(fd)) {
        return;
    }
#ifdef WIN32
    if (model == ExIoHandle::Readiness) {
        (void)closesocket(reinterpret_cast<SOCKET>(fd)); // also ends WSAEventSelect()
    } else {
        (void)CloseHandle(fd);
    }
#else // __linux__
    (void)model;
    (void)::close(fd);
#endif // WIN32
}

// class ExIoHandle
//
ExIoHandle::ExIoHandle() noexcept
    : watch(nullptr), handle(ExIoFdNone), ioEvents(0U), lastError(0), waitMs(0U), waitDeadline(0U)
    , ioProc(nullptr), waitProc(&ExIoHandle::onWait), waitTimer(), handler(), ioLife()
    , model(Readiness)
#ifdef WIN32
    , muxEvent(ExIoFdNone)
#endif // WIN32
{
}

ExIoHandle::~ExIoHandle() noexcept {
    release();
}

void ExIoHandle::close() noexcept {
    release();
}

void ExIoHandle::release() noexcept {
    if (handle == ExIoFdNone) {
        return;
    }
    waitTimer.stop();
#ifdef WIN32
    if (watch != nullptr) {
        (void)watch->ioDel(muxEvent);
    }
    closeHandle(handle, model);
    (void)CloseHandle(muxEvent);
    muxEvent = ExIoFdNone;
    eventError = 0;
    resumeEvents = 0;
#else // __linux__
    if (watch != nullptr) {
        (void)watch->ioDel(handle);
    }
    closeHandle(handle, model);
#endif // WIN32
    handle = ExIoFdNone;
    ioEvents = 0U;
}

bool ExIoHandle::attach(ExWatch* target, ExIoFd fd, uint32 events, Model kind) {
    release();
    if (!validHandle(fd)) {
        lastError = EBADF;
        return false;
    }
    if (target == nullptr) {
        target = exWatchLast;
    }
    if (target == nullptr) {
        closeHandle(fd, kind);
        lastError = EINVAL;
        return false;
    }
#ifdef WIN32
    // The watch waits on an event: Winsock sets it for network events, and
    // the OVERLAPPED structures of the stream share it for completions.
    HANDLE event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (event == nullptr) {
        lastError = exErrnoFromWin32(GetLastError());
        closeHandle(fd, kind);
        return false;
    }
    if (kind == Readiness &&
        WSAEventSelect(reinterpret_cast<SOCKET>(fd), event, socketEvents(events)) != 0) {
        lastError = exErrnoFromWinsock(WSAGetLastError());
        (void)CloseHandle(event);
        closeHandle(fd, kind);
        return false;
    }
    if (!target->ioAdd(inputHandler, event, EPOLLIN)) {
        lastError = EMFILE; // a watch waits on at most MAXIMUM_WAIT_OBJECTS
        (void)CloseHandle(event);
        closeHandle(fd, kind);
        return false;
    }
    muxEvent = event;
    eventError = 0;
    if (kind == Overlapped) {
        (void)SetEvent(event); // the first call starts reading
    }
#else // __linux__
    errno = 0;
    if (!target->ioAdd(inputHandler, fd, events)) {
        lastError = (errno != 0) ? errno : EINVAL;
        closeHandle(fd, kind);
        return false;
    }
#endif // WIN32
    watch = target;
    handle = fd;
    ++attachment;
    ioEvents = events;
    model = kind;
    lastError = 0;
    waitTimer.init(target, this, &ExIoHandle::dispatchWait);
    restartWait(ExIoEvent::Timeout | ExIoEvent::Expired);
    return true;
}

bool ExIoHandle::watchEvents(uint32 events) {
    if (handle == ExIoFdNone) {
        return false;
    }
    if (events == ioEvents) {
        return true;
    }
#ifdef WIN32
    if (model == Readiness) {
        // Selecting again records the events that already hold, such as
        // unread data, so this behaves like a level-triggered epoll_ctl().
        const long mask = socketEvents(events);
        if (mask != socketEvents(ioEvents) &&
            WSAEventSelect(reinterpret_cast<SOCKET>(handle), muxEvent, mask) != 0) {
            lastError = exErrnoFromWinsock(WSAGetLastError());
            return false;
        }
        // Changing the selection can replace pending notifications for
        // either direction. Retry each selected direction once. Opening
        // uses attach(), so only a real FD_CONNECT completes a connect.
        // A write budget alone need not produce FD_WRITE on its own.
        resumeEvents |= events & (EPOLLIN | EPOLLOUT);
        if (resumeEvents) (void)SetEvent(muxEvent);
    } else if ((events & ~ioEvents) != 0U) {
        (void)SetEvent(muxEvent); // let the proc start the operation now wanted
    }
#else // __linux__
    errno = 0;
    if (!watch->ioMod(inputHandler, handle, events)) {
        lastError = (errno != 0) ? errno : EINVAL;
        return false;
    }
#endif // WIN32
    ioEvents = events;
    return true;
}

void ExIoHandle::setWaitTimeout(uint32 ms) {
    waitMs = ms;
    restartWait(ExIoEvent::Timeout);
}

void ExIoHandle::setExpireTime(uint32 ms) {
    expireMs = ms;
    restartWait(ExIoEvent::Expired);
}

// Preserve the original millisecond rounding for the idle timeout only.
static constexpr uint64 waitSlack = 1000U;

void ExIoHandle::restartWait(uint32 reset) {
    if (!isOpen() || (!waitMs && !expireMs)) {
        waitTimer.stop();
        return;
    }
    const uint64 now = ExGetTickCount();
    if (reset & ExIoEvent::Timeout) {
        waitDeadline = now + static_cast<uint64>(waitMs) * 1000U;
    }
    if (reset & ExIoEvent::Expired) {
        expireDeadline = now + static_cast<uint64>(expireMs) * 1000U;
    }
    armWait(now);
}

// Share one timer. Moving either deadline forward needs no timer operation.
void ExIoHandle::armWait(uint64 now) {
    const uint64 deadline = std::min(waitMs ? waitDeadline : UINT64_MAX,
                                     expireMs ? expireDeadline : UINT64_MAX);
    const uint64 left = (deadline > now) ? deadline - now : 0U;
    const uint64 ms = (left + 999U) / 1000U;
    waitTimer.start(static_cast<uint32>(std::min<uint64>(ms, UINT32_MAX)));
}

bool ExIoHandle::emit(uint32 type, int32 error, size_t size) {
    ExIoEvent event{type, error, size};
    const uint32 current = attachment;
    return handler.invoke(this, &event) && current == attachment;
}

bool ExIoHandle::fail(int32 error) {
    close();
    lastError = error;
    return emit(ExIoEvent::Failed, error);
}

uint32 ExIoHandle::onWait() {
    (void)emit(ExIoEvent::Timeout);
    return Ex_Continue;
}

#ifdef WIN32
void ExIoHandle::resumeOutput() noexcept {
    if (model == Readiness) resumeEvents |= EPOLLOUT;
    (void)SetEvent(muxEvent);
}

void ExIoHandle::resumeInput() noexcept {
    resumeEvents |= EPOLLIN;
    (void)SetEvent(muxEvent);
}
#endif // WIN32

uint32 ExIoHandle::dispatchIo(ExWatch*, const epoll_event* event) {
    uint32 events = event->events;
#ifdef WIN32
    if (model == Readiness) {
        WSANETWORKEVENTS network;
        if (WSAEnumNetworkEvents(reinterpret_cast<SOCKET>(handle), muxEvent, &network) != 0) {
            (void)ResetEvent(muxEvent);
            eventError = exErrnoFromWinsock(WSAGetLastError());
            events = EPOLLERR;
        } else {
            events = resumeEvents & ioEvents;
            resumeEvents = 0;
            const auto note = [&](long bit, int index, uint32 flags) {
                if ((network.lNetworkEvents & bit) == 0) {
                    return;
                }
                events |= flags;
                if (network.iErrorCode[index] != 0) {
                    events |= EPOLLERR;
                    eventError = exErrnoFromWinsock(network.iErrorCode[index]);
                }
            };
            note(FD_READ, FD_READ_BIT, EPOLLIN);
            note(FD_ACCEPT, FD_ACCEPT_BIT, EPOLLIN);
            note(FD_WRITE, FD_WRITE_BIT, EPOLLOUT);
            note(FD_CONNECT, FD_CONNECT_BIT, EPOLLOUT);
            note(FD_CLOSE, FD_CLOSE_BIT, EPOLLIN | EPOLLHUP);
            if (events == 0U) {
                return Ex_Continue;
            }
        }
    }
#endif // WIN32
    if (ioProc != nullptr) {
        // The proc may destroy this object. Never touch members afterwards.
        (void)(this->*ioProc)(events);
    }
    return Ex_Continue;
}

// Dispatch one event per invocation. Arm the next deadline before calling
// the receiver, which may destroy the handle, close it or change a timeout.
uint32 ExIoHandle::dispatchWait(ExTimer*, ExCbInfo*) {
    if ((!waitMs && !expireMs) || !isOpen()) {
        return Ex_Continue;
    }
    const uint64 now = ExGetTickCount();
    if (expireMs && expireDeadline <= now && (!waitMs || expireDeadline <= waitDeadline)) {
        expireDeadline = now + static_cast<uint64>(expireMs) * 1000U;
        armWait(now);
        (void)emit(ExIoEvent::Expired);
        return Ex_Continue;
    }
    if (!waitMs || waitDeadline > now + waitSlack) {
        armWait(now);
        return Ex_Continue;
    }
    waitDeadline = now + static_cast<uint64>(waitMs) * 1000U;
    armWait(now);
    if (waitProc != nullptr) {
        (void)(this->*waitProc)();
    }
    return Ex_Continue;
}

// class ExStream
//
// Most datagrams a packet stream takes in one wakeup; the watch calls again.
static constexpr int maxBatch = 64;

uint8* ExStream::ByteRing::tailSpan(size_t& room) noexcept {
    const size_t tail = index(used);
    room = std::min(capacity - used, capacity - tail);
    return data + tail;
}

void ExStream::ByteRing::append(const void* src, size_t size) noexcept {
    if (!size) return;
    size_t room;
    uint8* const to = tailSpan(room);
    const size_t first = std::min(room, size);
    memcpy(to, src, first);
    if (size > first) memcpy(data, static_cast<const uint8*>(src) + first, size - first);
    used += size;
}

size_t ExStream::ByteRing::peek(size_t offset, void* dst, size_t size) const noexcept {
    if (!size) return 0U;
    const size_t from = index(offset);
    const size_t first = std::min(capacity - from, size);
    memcpy(dst, data + from, first);
    if (size > first) memcpy(static_cast<uint8*>(dst) + first, data, size - first);
    return size;
}

size_t ExStream::ByteRing::discard(size_t size) noexcept {
    const size_t n = std::min(size, used);
    used -= n;
    head = used ? index(n) : 0U;
    return n;
}

const uint8* ExStream::ByteRing::packet(size_t size, uint8* scratch) const noexcept {
    // The OS and writeSome() see one packet. Only a split record needs a copy.
    if (size <= capacity - head) return data + head;
    (void)peek(0U, scratch, size);
    return scratch;
}

namespace {
// Validate byte ranges without pointer arithmetic on unrelated arrays.
// Reject inconsistent pairs, size/address overflow and overlapping areas.
struct BufferRanges {
    struct Range { uintptr_t first, last; };
    Range used[6];
    size_t count = 0U;

    template <typename T>
    bool add(T* data, size_t elements) noexcept {
        if (!elements) return !data;
        if (!data || elements > static_cast<size_t>(PTRDIFF_MAX) / sizeof(T)) return false;
        const auto first = reinterpret_cast<uintptr_t>(data);
        const auto size = elements * sizeof(T);
        if (first % alignof(T) || first > UINTPTR_MAX - size) return false;
        const auto last = first + size;
        for (size_t i = 0; i < count; ++i) {
            if (first < used[i].last && used[i].first < last) return false;
        }
        used[count++] = {first, last};
        return true;
    }
};

bool validStorage(const ExStream::Buffers& b, bool packets) noexcept {
    if (b.inputBytes > ExStream::InputCapacity || (!b.inputBytes && !b.outputBytes)) return false;
    if (packets && b.outputBytes) {
        if (!b.recordCount || b.scratchBytes < std::min(b.outputBytes, ExStream::InputCapacity) ||
            (b.destinationCount && b.destinationCount < b.recordCount)) return false;
    } else if (b.recordCount || b.scratchBytes || b.destinationCount) {
        return false;
    }
    BufferRanges ranges;
#ifdef WIN32
    if (b.async && !ranges.add(b.async, 1U)) return false;
#endif
    return ranges.add(b.input, b.inputBytes) && ranges.add(b.output, b.outputBytes) &&
           ranges.add(b.lengths, b.recordCount) && ranges.add(b.scratch, b.scratchBytes) &&
           ranges.add(b.destinations, b.destinationCount);
}
} // namespace

void ExStream::installBuffers(const Buffers& b) noexcept {
    input = {b.input, b.inputBytes};
    output = {b.output, b.outputBytes};
    outputRecords = b.lengths;
    packetScratch = b.scratch;
    recordLimit = b.recordCount;
    recordCount = recordHead = peakBytes = peakCount = 0U;
    overflows = 0U;
#ifdef WIN32
    pendingIo = b.async;
#endif
}

bool ExStream::allocateBuffers(size_t inputBytes, size_t outputBytes, size_t records) noexcept {
    const size_t scratch = records ? std::min(outputBytes, InputCapacity) : 0U;
    const size_t max = static_cast<size_t>(PTRDIFF_MAX);
    if (records > max / sizeof(size_t) || outputBytes > max - inputBytes - scratch) {
        setError(EINVAL);
        return false;
    }
    const size_t total = inputBytes + outputBytes + scratch;
    std::unique_ptr<uint8[]> bytes(new (std::nothrow) uint8[total]);
    std::unique_ptr<size_t[]> lengths;
    if (records) lengths.reset(new (std::nothrow) size_t[records]);
    // Commit only after the last fallible step, including the address array.
    if (!bytes || (records && !lengths) || (packets && !prepareRecords(records))) {
        setError(ENOMEM);
        return false;
    }
    ownedBytes = std::move(bytes);
    ownedLengths = std::move(lengths);
    auto* const base = ownedBytes.get();
    Buffers b{inputBytes ? base : nullptr, inputBytes,
              outputBytes ? base + inputBytes : nullptr, outputBytes,
              ownedLengths.get(), records, scratch ? base + inputBytes + outputBytes : nullptr, scratch};
#ifdef WIN32
    b.async = ownedIo.get();
#endif
    installBuffers(b);
    return true;
}

bool ExStream::canPrepare() noexcept {
    if (state == Idle && !buffered() && !delivering && !framing) return true;
    setError(EBUSY);
    return false;
}

bool ExStream::prepareBuffers(size_t inputBytes, size_t outputBytes, size_t records) noexcept {
    if (!canPrepare()) return false;
    if (inputBytes > InputCapacity || (!inputBytes && !outputBytes) ||
        (packets && outputBytes && !records)) {
        setError(EINVAL);
        return false;
    }
    if (!allocateBuffers(inputBytes, outputBytes, packets && outputBytes ? records : 0U)) {
        return false;
    }
    inputLimit = inputBytes;
    outputLimit = outputBytes;
    prepared = true;
    implicitPacketLimit = false;
    return true;
}

bool ExStream::prepareBuffers(const Buffers& b) noexcept {
    if (!canPrepare()) return false;
    if (!validStorage(b, packets) || (packets && !borrowRecords(b.destinations, b.recordCount))) {
        setError(EINVAL);
        return false;
    }
    ownedBytes.reset();
    ownedLengths.reset();
#ifdef WIN32
    ownedIo.reset();
#endif
    installBuffers(b);
    inputLimit = b.inputBytes;
    outputLimit = b.outputBytes;
    prepared = true;
    implicitPacketLimit = false;
    return true;
}

ExStream::ExStream() noexcept : ExStream(false) {
}

ExStream::ExStream(bool packet) noexcept
    : ExIoHandle(), input(), output(), implicitPacketLimit(packet), framer(), packetLeft(0U)
    , inputLimit(InputCapacity), outputLimit(packet ? DefaultPacketOutputCapacity : DefaultOutputCapacity)
    , mode(0U), state(Idle)
    , delivering(false), framing(false), closeLater(false), zeroReadEof(true)
    , packets(packet) {
    setIoProc(&ExStream::onIo);
}

ExStream::~ExStream() noexcept {
#ifdef WIN32
    cancelAsync(); // the OS must let go of the buffers before the handle closes
#endif // WIN32
}

bool ExStream::begin(ExWatch* target, ExIoFd fd, uint32 access, bool connecting, Model kind) {
    if (framing) {
        closeHandle(fd, kind);
        setError(EBUSY);
        return false;
    }
    close();
    mode = access & ReadWrite;
    const bool needInput = (mode & ReadOnly) && !input.capacity;
    const bool needOutput = (mode & WriteOnly) && !output.capacity;
    if (!mode || (prepared && (needInput || needOutput))) {
        closeHandle(fd, kind);
        setError(EINVAL);
        return false;
    }
    // Reopening the same access mode reuses both rings. A legacy caller
    // opening a new direction for the first time prepares it here.
    if (needInput || needOutput) {
        const size_t in = needInput ? inputLimit : input.capacity;
        const size_t out = needOutput ? std::max<size_t>(1U, outputLimit) : output.capacity;
        if (!allocateBuffers(in, out, packets && out ? DefaultRecordCapacity : 0U)) {
            closeHandle(fd, kind);
            return false;
        }
    }
#ifdef WIN32
    if (kind == Overlapped && async() == nullptr) {
        closeHandle(fd, kind);
        setError(usesExternalBuffers() ? EINVAL : ENOMEM);
        return false;
    }
#endif // WIN32
    input.clear();
    delivering = false;
    packetLeft = 0;
    state = connecting ? Opening : Open;
    if (!attach(target, fd, wantedEvents(), kind)) {
        state = Idle;
        return false;
    }
#ifdef __linux__
    outputRetry.init(getWatch(), this, &ExStream::onRetry);
#endif
#ifdef WIN32
    if (kind == Overlapped) {
        pendingIo->port.bind(getHandle(), getEvent());
        pendingIo->engine.setZeroReadEof(zeroReadEof);
    }
#endif // WIN32
    return true;
}

bool ExStream::adopt(ExWatch* target, ExIoFd fd, uint32 access) {
#ifdef WIN32
    if (!validHandle(fd)) {
        setError(EBADF);
        return false;
    }
    return begin(target, fd, access, false, Overlapped);
#else // __linux__
    if (fd < 0) {
        setError(EBADF);
        return false;
    }
    const int flags = fcntl(fd, F_GETFL);
    if (flags == -1 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        setError(errno);
        (void)::close(fd);
        return false;
    }
    return begin(target, fd, access, false, Readiness);
#endif // WIN32
}

#ifdef WIN32
namespace {
// Reopening a COM port or named pipe should not need a temporary string.
// Preserve support for longer device paths during initialization.
struct DevicePath {
    wchar_t name[MAX_PATH];
    std::wstring extended;
    const wchar_t* convert(const char* path) {
        if (!path) return nullptr;
        if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, name, MAX_PATH)) {
            return name;
        }
        return GetLastError() == ERROR_INSUFFICIENT_BUFFER && exUtf8ToWide(path, extended)
            ? extended.c_str() : nullptr;
    }
};
}
#endif

bool ExStream::open(ExWatch* target, const char* path, uint32 access) {
#ifdef WIN32
    DWORD desired = 0U;
    if ((access & ReadOnly) != 0U) {
        desired |= GENERIC_READ;
    }
    if ((access & WriteOnly) != 0U) {
        desired |= GENERIC_WRITE;
    }
    DevicePath device;
    const auto* const name = device.convert(path);
    if (desired == 0U || !name) {
        setError(EINVAL);
        return false;
    }
    const HANDLE fd = CreateFileW(name, desired, 0U, nullptr, OPEN_EXISTING,
                                  FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED, nullptr);
    if (fd == INVALID_HANDLE_VALUE) {
        setError(exErrnoFromWin32(GetLastError()));
        return false;
    }
    return begin(target, fd, access, false, Overlapped);
#else // __linux__
    int flags = O_NONBLOCK | O_CLOEXEC | O_NOCTTY;
    switch (access & ReadWrite) {
    case ReadOnly: flags |= O_RDONLY; break;
    case WriteOnly: flags |= O_WRONLY; break;
    case ReadWrite: flags |= O_RDWR; break;
    default:
        setError(EINVAL);
        return false;
    }
    if (path == nullptr) {
        setError(EINVAL);
        return false;
    }
    const int fd = ::open(path, flags);
    if (fd < 0) {
        setError(errno);
        return false;
    }
    return begin(target, fd, access, false, Readiness);
#endif // WIN32
}

void ExStream::close() noexcept {
    if (framing) {
        closeLater = true; // deliverInput() closes once the framer returns
        return;
    }
#ifdef WIN32
    cancelAsync();
#else
    outputRetry.fini();
#endif // WIN32
    release();
    output.clear();
    recordHead = recordCount = 0U;
    peerEof = false;
    state = Idle;
}

void ExStream::flushAndClose() {
    if (state == Closing) {
        return; // A peer EOF or an earlier request already started the flush.
    }
    if (state != Open || !hasOutput()) {
        close();
        return;
    }
    state = Closing;
    updateEvents();
}

size_t ExStream::available() const noexcept {
    return delivering ? packetLeft : buffered();
}

// The framer must leave the input to deliverInput(), which discards what the
// framer skips right after it returns.
bool ExStream::refuseInFramer() {
    if (!framing) {
        return false;
    }
    exassert(!"a framer must not take input; use peek()");
    setError(EBUSY);
    return true;
}

size_t ExStream::read(void* buffer, size_t size) {
    if (refuseInFramer()) {
        return 0U;
    }
    const size_t n = std::min(size, available());
    if (n == 0U) {
        return 0U;
    }
    (void)input.peek(0U, buffer, n);
    (void)input.discard(n);
    if (delivering) {
        packetLeft -= n;
    }
    updateEvents(); // resume reading if the buffer was full
    return n;
}

std::string ExStream::readAll() {
    if (refuseInFramer()) {
        return std::string();
    }
    std::string data(available(), '\0');
    if (!data.empty()) {
        (void)read(&data[0], data.size());
    }
    return data;
}

size_t ExStream::skip(size_t size) {
    if (refuseInFramer()) {
        return 0U;
    }
    const size_t n = std::min(size, available());
    if (n == 0U) {
        return 0U;
    }
    (void)input.discard(n);
    if (delivering) {
        packetLeft -= n;
    }
    updateEvents();
    return n;
}

size_t ExStream::peek(void* buffer, size_t size, size_t offset) const {
    const size_t limit = available();
    if (offset >= limit) {
        return 0U;
    }
    return input.peek(offset, buffer, std::min(size, limit - offset));
}

bool ExStream::write(const void* data, size_t size) {
    if (state != Open && state != Opening) {
        setError(state == Idle ? ENOTCONN : EPIPE);
        return false;
    }
    if ((mode & WriteOnly) == 0U) {
        setError(EBADF);
        return false;
    }
    if (size == 0U && !packets) {
        return true;
    }
    if (size > outputLimit || pending() > outputLimit - size ||
        (packets && recordCount == recordLimit)) {
        // A large datagram can bypass the compact default queue if it
        // succeeds immediately. Never bypass an explicit limit or backlog.
        if (!implicitPacketLimit || state != Open || hasOutput()) {
            ++overflows;
            setError(ENOBUFS);
            return false;
        }
        if (size > InputCapacity) {
            setError(EMSGSIZE);
            return false;
        }
    }
    if (size && !data) {
        setError(EINVAL);
        return false;
    }
    const char* const bytes = size ? static_cast<const char*>(data) : "";
    if (packets) {
        return writeRecord(bytes, size);
    }
    size_t done = 0U;
    if (state == Open && pending() == 0U) {
        const size_t limit = std::min(size, FlushBytes);
        for (size_t i = 0U; done < limit && i < FlushRecords; ++i) {
            const int64 n = writeSome(bytes + done, limit - done);
            if (n > 0) {
                done += static_cast<size_t>(n);
                touch();
            } else if (n == -EINTR) {
                continue;
            } else if (n == 0 || n == -EAGAIN || n == -EWOULDBLOCK) {
                queueBytes(bytes + done, size - done);
                return true;
            } else {
                close();
                setError(static_cast<int32>(-n));
                return false;
            }
        }
#ifdef __linux__
        if (done < size) outputRetry.start(1);
#endif
    }
    if (done < size) {
        queueBytes(bytes + done, size - done);
    }
    return true;
}

// A datagram is sent whole or not at all. One the OS refuses is dropped and
// its error reported, but the stream stays open.
bool ExStream::writeRecord(const char* bytes, size_t size) {
    if (state == Open && !hasOutput() && size <= FlushBytes) {
        size_t i = 0U;
        for (; i < FlushRecords; ++i) {
            const int64 n = writeSome(bytes, size);
            if (n >= 0) {
                touch();
                return true;
            }
            if (n == -EINTR) {
                continue;
            }
            if (n == -EAGAIN || n == -EWOULDBLOCK) {
                break;
            }
            setError(static_cast<int32>(-n));
            return false;
        }
#ifdef __linux__
        if (i == FlushRecords && size <= outputLimit) outputRetry.start(1);
#endif
    }
    if (size > outputLimit) {
        ++overflows;
        setError(ENOBUFS);
        return false;
    }
    if (size > InputCapacity) {
        setError(EMSGSIZE);
        return false;
    }
    size_t slot = recordHead + recordCount;
    if (slot >= recordLimit) slot -= recordLimit;
    outputRecords[slot] = size;
    rememberRecord(slot);
    ++recordCount;
    peakCount = std::max(peakCount, recordCount);
    queueBytes(bytes, size);
    return true;
}

void ExStream::queueBytes(const void* data, size_t size) {
    output.append(data, size);
    peakBytes = std::max(peakBytes, pending());
    updateEvents();
}

void ExStream::setBufferLimits(size_t inputBytes, size_t outputBytes) {
    implicitPacketLimit = false;
    const size_t maxInput = input.capacity || prepared ? input.capacity : InputCapacity;
    inputLimit = std::min(std::max<size_t>(inputBytes, 1U), maxInput);
    outputLimit = output.capacity || prepared ? std::min(outputBytes, output.capacity) : outputBytes;
    updateEvents();
}

void ExStream::setZeroReadEof(bool eof) noexcept {
    zeroReadEof = eof;
#ifdef WIN32
    if (pendingIo) {
        pendingIo->engine.setZeroReadEof(eof);
    }
#endif // WIN32
}

bool ExStream::hasOutput() const noexcept {
#ifdef WIN32
    if (pendingIo && pendingIo->engine.hasOutput()) {
        return true; // Drained and flushAndClose() wait for the OS
    }
#endif // WIN32
    return pending() != 0U || recordCount != 0U;
}

int64 ExStream::readSome(void* buffer, size_t size) {
#ifdef WIN32
    if (getModel() == Overlapped) {
        Async* const io = async();
        return io ? io->engine.read(buffer, size) : -ENOMEM;
    }
    // A Readiness handle on Windows is a socket.
    const int n = recv(reinterpret_cast<SOCKET>(getHandle()), static_cast<char*>(buffer),
                       static_cast<int>(std::min<size_t>(size, INT_MAX)), 0);
    return (n != SOCKET_ERROR) ? n : -exErrnoFromWinsock(WSAGetLastError());
#else // __linux__
    const ssize_t n = ::read(getHandle(), buffer, size);
    return (n >= 0) ? static_cast<int64>(n) : -static_cast<int64>(errno);
#endif // WIN32
}

int64 ExStream::writeSome(const void* data, size_t size) {
#ifdef WIN32
    if (getModel() == Overlapped) {
        Async* const io = async();
        return io ? io->engine.write(data, size) : -ENOMEM;
    }
    const int n = send(reinterpret_cast<SOCKET>(getHandle()), static_cast<const char*>(data),
                       static_cast<int>(std::min<size_t>(size, INT_MAX)), 0);
    return (n != SOCKET_ERROR) ? n : -exErrnoFromWinsock(WSAGetLastError());
#else // __linux__
    const ssize_t n = ::write(getHandle(), data, size);
    return (n >= 0) ? static_cast<int64>(n) : -static_cast<int64>(errno);
#endif // WIN32
}

int32 ExStream::completeOpen() {
    return 0;
}

// begin() calls this before the handle is attached.
uint32 ExStream::wantedEvents() const noexcept {
    if (state == Opening) {
        return EPOLLOUT;
    }
    uint32 events = 0U;
    if (state == Open && (mode & ReadOnly) != 0U && (packets || buffered() < inputLimit)) {
        events |= EPOLLIN;
    }
    if (hasOutput()) {
        events |= EPOLLOUT;
    }
    return events;
}

void ExStream::updateEvents() {
    if (isOpen() && !delivering) {
        (void)watchEvents(wantedEvents());
    }
}

bool ExStream::finishClose() {
    close();
    return emit(ExIoEvent::Closed);
}

#ifdef __linux__
uint32 ExStream::onRetry(ExTimer*, ExCbInfo*) {
    if (isOpen() && hasOutput()) (void)flushOutput(true);
    return Ex_Continue;
}
#endif

// Returns false once the stream is closed or destroyed.
bool ExStream::flushOutput(bool notify) {
#ifdef __linux__
    if (outputRetry.isActive()) outputRetry.stop();
#endif
    size_t bytes = FlushBytes;
    size_t calls = FlushRecords;
    bool yield = false;
    if (packets) {
        while (recordCount) {
            const size_t size = outputRecords[recordHead];
            // Never split a record. The packet limit fits the byte budget.
            if (!calls || size > bytes) {
                yield = true;
                break;
            }
            --calls;
            const int64 n = writeSome(output.packet(size, packetScratch), size);
            if (n == -EINTR) continue;
            if (n == -EAGAIN || n == -EWOULDBLOCK) break;
            bytes -= std::min(bytes, size);
            (void)output.discard(size);
            if (++recordHead == recordLimit) recordHead = 0U;
            --recordCount;
            if (n >= 0) {
                touch();
            } else if (!drop(static_cast<int32>(-n), size)) {
                return false; // the receiver closed or destroyed the stream
            }
        }
    } else {
        while (pending()) {
            if (!bytes || !calls) {
                yield = true;
                break;
            }
            --calls;
            const size_t span = std::min(pending(), output.capacity - output.head);
            const int64 n = writeSome(output.data + output.head, std::min(bytes, span));
            if (n > 0) {
                bytes -= output.discard(static_cast<size_t>(n));
                touch();
            } else if (n == -EINTR) {
                continue;
            } else if (n == 0 || n == -EAGAIN || n == -EWOULDBLOCK) {
                break;
            } else {
                (void)fail(static_cast<int32>(-n));
                return false;
            }
        }
    }
    if (hasOutput()) {
        updateEvents();
#ifdef WIN32
        if (yield) resumeOutput();
#else
        if (yield) outputRetry.start(1);
#endif
        return true;
    }
    if (state == Closing) {
        // A read EOF can arrive while a bounded flush still has work.
        // Preserve Drained before Closed, unless the receiver closes us.
        if (peerEof && notify) {
            peerEof = false;
            if (!emit(ExIoEvent::Drained) || state != Closing || !isOpen()) return false;
        }
        (void)finishClose();
        return false;
    }
    updateEvents();
    if (!notify) {
        return true;
    }
    return emit(ExIoEvent::Drained) && isOpen();
}

// Report data the stream discarded. Returns false if the receiver closed or
// destroyed the stream.
bool ExStream::drop(int32 reason, size_t size) {
    setError(reason);
    return emit(ExIoEvent::Dropped, reason, size) && isOpen();
}

// Hand the buffered input to the receiver: all of it without a framer, or one
// event per complete packet. A packet the receiver leaves is discarded. With
// recordEnd, the input is one datagram, whose unframed rest is discarded.
// Returns false if the stream was destroyed or closed.
bool ExStream::deliverInput(bool recordEnd) {
    if (!framer.linked()) {
        if (packets) {
            exassert(!"a datagram stream needs a framer; input dropped");
            const size_t lost = buffered();
            input.clear();
            return lost == 0U || drop(ENOMSG, lost);
        }
        return buffered() == 0U || (emit(ExIoEvent::Readable, 0, buffered()) && isOpen());
    }
    // A callback can throw or destroy the stream. Observe its gate even
    // during unwinding, without allocating a lifetime token for direct links.
    struct EndCallback {
        ExStream& stream;
        ExGate::Guard guard{&stream.framer};
        ~EndCallback() noexcept {
            if (guard.destroyed) return;
            if (stream.framing) {
                stream.framing = false;
                if (stream.closeLater) {
                    stream.closeLater = false;
                    stream.close();
                }
            } else if (stream.delivering) {
                stream.delivering = false;
                (void)stream.input.discard(stream.packetLeft);
                stream.packetLeft = 0U;
                if (!stream.isOpen() && stream.packets) stream.input.clear();
            }
        }
    };
    while (buffered() != 0U) {
        ExIoPacket packet{buffered(), 0U, 0U};
        {
            EndCallback done{*this};
            framing = true;
            if (!framer.invoke(this, &packet)) return false;
        }
        if (!isOpen()) return false;
        const size_t skipped = input.discard(packet.skip);
        if (packet.length == 0U || packet.length > buffered()) {
            const size_t limit = packets ? buffered() : inputLimit;
            if (packet.length > limit || (recordEnd && packet.length != 0U)) {
                // It can never complete: drop the input and start over.
                const size_t lost = buffered();
                input.clear();
                if (!drop(EMSGSIZE, lost)) {
                    return false;
                }
                break;
            }
            if (skipped == 0U) {
                break; // wait for more input
            }
            continue;
        }
        {
            EndCallback done{*this};
            delivering = true;
            packetLeft = packet.length;
            if (!emit(ExIoEvent::Readable, 0, packet.length)) return false;
        }
        if (!isOpen()) return false;
    }
    if (recordEnd && buffered() != 0U) {
        const size_t lost = buffered(); // the framer waits for more, but none follows
        input.clear();
        if (!drop(EBADMSG, lost)) {
            return false;
        }
    }
    updateEvents();
    return true;
}

// After a hangup the peer can send nothing more, so the rest of its data is
// read even past the input limit, giving the receiver a chance to make room.
bool ExStream::fillInput(bool drain) {
    bool received = false;
    for (int batch = 0; !packets || batch < maxBatch; ++batch) {
        size_t room = 0U;
        uint8* const span = input.tailSpan(room);
        if (packets) {
            room = std::min(room, inputLimit);
        } else if (!drain) {
            room = (buffered() < inputLimit) ? std::min(room, inputLimit - buffered()) : 0U;
        }
        if (room == 0U) {
            if (!drain) {
#ifdef WIN32
                if (received && getModel() == Overlapped) {
                    // No read is in flight. Clear EPOLLIN while full so
                    // even a deferred read() or skip() rearms the event.
                    updateEvents();
                    if (!deliverInput(false)) return false;
                    // A write in the callback can reset the shared event.
                    if (state == Open && buffered() < inputLimit) {
                        (void)SetEvent(getEvent());
                    }
                    return true;
                }
#endif
                break; // reading resumes when the receiver takes input
            }
            const size_t before = buffered();
            if (received && !deliverInput(false)) {
                return false;
            }
            received = false;
            if (buffered() == before) {
                (void)fail(ENOBUFS); // the receiver left a full buffer
                return false;
            }
            continue;
        }
        const int64 n = readSome(span, room);
        if (n == -EINTR) {
            continue;
        }
        if (n == -EAGAIN || n == -EWOULDBLOCK) {
            break;
        }
        if (packets && (n == -EMSGSIZE || (n > 0 && static_cast<size_t>(n) > room))) {
            // Winsock knows only that the datagram was too long. Linux
            // reports the full length via MSG_TRUNC.
            touch(); // The OS consumed this datagram even though we drop it.
            if (!drop(EMSGSIZE, n < 0 ? room : static_cast<size_t>(n))) return false;
            continue;
        }
        if (n < 0 || (n == 0 && !packets)) {
            if (received && !deliverInput(false)) {
                return false;
            }
            if (n == 0 && hasOutput()) {
                // A peer may shut down its write side and keep reading.
                // Stop accepting writes but finish those already admitted.
                if (state == Open) {
                    peerEof = true;
                    state = Closing;
                    updateEvents();
                }
                return true;
            }
            if (n == 0) {
                (void)finishClose();
            } else {
                (void)fail(static_cast<int32>(-n));
            }
            return false;
        }
        input.used += static_cast<size_t>(n);
        touch(); // a datagram counts even when it is empty
        if (packets) {
            if (!deliverInput(true)) {
                return false;
            }
        } else {
            received = true;
        }
    }
    if (received) {
#ifdef WIN32
        // A full TCP ring ends the turn without receiving WSAEWOULDBLOCK.
        // After the framer consumes data, continue on the next turn even
        // when no further FD_READ transition occurs. Never spin on EAGAIN.
        const bool full = !packets && getModel() == Readiness && buffered() == inputLimit;
        if (!deliverInput(false)) return false;
        if (full && state == Open && buffered() < inputLimit) resumeInput();
        return true;
#else
        return deliverInput(false);
#endif
    }
    updateEvents();
    return true;
}

uint32 ExStream::onIo(uint32 events) {
    return (getModel() == Overlapped) ? onOverlapped(events) : onReady(events);
}

uint32 ExStream::onReady(uint32 events) {
    const bool hangup = (events & (EPOLLERR | EPOLLHUP)) != 0U;
    if (state == Opening) {
        if ((events & EPOLLOUT) == 0U && !hangup) {
            return Ex_Continue;
        }
        const int32 error = completeOpen();
        if (error != 0) {
            (void)fail(error);
            return Ex_Continue;
        }
        state = Open;
        touch();
        updateEvents();
        if (!emit(ExIoEvent::Opened) || state != Open || !isOpen()) {
            return Ex_Continue;
        }
        if (hasOutput()) {
            (void)flushOutput(true); // output queued while connecting
        }
        return Ex_Continue;
    }
    if (hasOutput() && ((events & EPOLLOUT) != 0U || hangup)) {
        if (!flushOutput(true)) {
            return Ex_Continue;
        }
    }
    if (!isOpen() || state != Open) {
        return Ex_Continue;
    }
    if ((mode & ReadOnly) != 0U) {
        if ((events & EPOLLIN) != 0U || hangup) {
            (void)fillInput(hangup);
        }
    } else if (hangup) {
        // A write-only end with nothing queued: the reader went away.
        if ((events & EPOLLERR) != 0U) {
            (void)fail(EPIPE);
        } else {
            (void)finishClose();
        }
    }
    return Ex_Continue;
}

uint32 ExStream::onOverlapped(uint32 events) {
#ifdef WIN32
    (void)events; // only says that the shared event was set
    Async* const io = async();
    if (io == nullptr) {
        (void)fail(ENOMEM);
        return Ex_Continue;
    }
    const int32 error = io->engine.wake();
    if (error != 0) {
        // The rest of the output cannot be written in order. Give up.
        (void)fail(error);
        return Ex_Continue;
    }
    // Without a read in flight, input, the end of the stream or an error
    // waits, or the next read is still to be posted.
    uint32 ready = 0U;
    if (!io->engine.isReading()) {
        ready |= EPOLLIN;
    }
    if (!io->engine.isWriting()) {
        ready |= EPOLLOUT;
    }
    ready &= watchedEvents();
    return (ready != 0U) ? onReady(ready) : Ex_Continue;
#else // __linux__
    return onReady(events);
#endif // WIN32
}

#ifdef WIN32
ExStream::Async* ExStream::async() noexcept {
    if (!pendingIo && !usesExternalBuffers()) {
        ownedIo.reset(new (std::nothrow) Async());
        pendingIo = ownedIo.get();
    }
    return pendingIo;
}

// Stop the operations in flight and wait until the OS lets go of the buffers.
void ExStream::cancelAsync() noexcept {
    if (!pendingIo) {
        return;
    }
    if (isOpen()) {
        pendingIo->engine.cancel();
    } else {
        pendingIo->engine.reset();
    }
}
#endif // WIN32

// class ExIoFifo
//
ExIoFifo::ExIoFifo() noexcept : ExStream(), fifoPath(), created(false) {
    setIoProc(&ExIoFifo::onFifo);
}

ExIoFifo::~ExIoFifo() noexcept {
    close();
    removeFile();
}

std::string ExIoFifo::path(const char* name) {
    if (name == nullptr || name[0] == '\0') {
        return std::string();
    }
    const std::string text(name);
    if (text.find_first_of("/\\") != std::string::npos) {
        return text;
    }
#ifdef WIN32
    return "\\\\.\\pipe\\" + text;
#else // __linux__
    return "/tmp/" + text;
#endif // WIN32
}

// Reuse the stored path when a client reconnects under the same name.
static const std::string& fifoName(const char* name, const std::string& stored, std::string& temp) {
    if (name && *name) {
        const std::string_view file(stored);
        if (file == name) return stored;
#ifdef WIN32
        constexpr std::string_view prefix = "\\\\.\\pipe\\";
#else
        constexpr std::string_view prefix = "/tmp/";
#endif
        if (!strpbrk(name, "/\\") && file.substr(0, prefix.size()) == prefix &&
            file.substr(prefix.size()) == name) return stored;
    }
    temp = ExIoFifo::path(name);
    return temp;
}

bool ExIoFifo::create(ExWatch* target, const char* name, uint32 access) {
    close();
    std::string temp;
    const auto& file = fifoName(name, fifoPath, temp);
    if (file.empty() || (access & ReadWrite) == 0U) {
        setError(EINVAL);
        return false;
    }
#ifdef WIN32
    DevicePath device;
    const auto* const wide = device.convert(file.c_str());
    if (!wide) {
        setError(EINVAL);
        return false;
    }
    const DWORD direction = ((access & ReadWrite) == ReadWrite) ? PIPE_ACCESS_DUPLEX
                          : ((access & ReadOnly) != 0U) ? PIPE_ACCESS_INBOUND : PIPE_ACCESS_OUTBOUND;
    const HANDLE fd = CreateNamedPipeW(wide,
        direction | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
        1U, 64U * 1024U, 64U * 1024U, 0U, nullptr);
    if (fd == INVALID_HANDLE_VALUE) {
        setError(exErrnoFromWin32(GetLastError()));
        return false;
    }
    if (&file != &fifoPath) fifoPath = std::move(temp);
    // Opening until a client connects; completeOpen() reports the result.
    if (!begin(target, fd, access, true, Overlapped)) {
        return false;
    }
    Connect* const c = &connecting;
    memset(&c->ov, 0, sizeof(c->ov));
    c->ov.hEvent = getEvent();
    c->error = 0;
    c->pending = true;
    if (!ConnectNamedPipe(fd, &c->ov)) {
        const DWORD error = GetLastError();
        if (error == ERROR_PIPE_CONNECTED) {
            c->pending = false; // a client came first
            (void)SetEvent(getEvent());
        } else if (error != ERROR_IO_PENDING) {
            c->pending = false;
            const int32 code = exErrnoFromWin32(error);
            close();
            setError(code);
            return false;
        }
    }
    return true;
#else // __linux__
    bool made = false;
    if (mkfifo(file.c_str(), 0600) == 0) {
        made = true;
    } else if (errno != EEXIST) {
        setError(errno);
        return false;
    } else {
        struct stat info;
        if (stat(file.c_str(), &info) != 0 || !S_ISFIFO(info.st_mode)) {
            setError(EEXIST); // some other file has the name
            return false;
        }
    }
    // Holding both ends keeps the FIFO open while writers come and go, and
    // lets a writing end write before any reader arrives.
    const int fd = ::open(file.c_str(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0 || !begin(target, fd, access, false, Readiness)) {
        const int32 error = (fd < 0) ? errno : getError();
        if (made) {
            (void)::unlink(file.c_str());
        }
        setError(error);
        return false;
    }
    if (&file != &fifoPath) fifoPath = std::move(temp);
    created = true;
    return true;
#endif // WIN32
}

bool ExIoFifo::open(ExWatch* target, const char* name, uint32 access) {
    close();
    std::string temp;
    const auto& file = fifoName(name, fifoPath, temp);
    if (file.empty()) {
        setError(EINVAL);
        return false;
    }
    if (&file != &fifoPath) fifoPath = std::move(temp);
    return ExStream::open(target, fifoPath.c_str(), access);
}

void ExIoFifo::close() noexcept {
#ifdef WIN32
    cancelConnect();
#endif // WIN32
    ExStream::close();
    if (!isOpen()) { // a framer that calls close() closes later
        removeFile();
    }
}

void ExIoFifo::removeFile() noexcept {
#ifndef WIN32
    if (created) {
        (void)::unlink(fifoPath.c_str());
    }
#endif // WIN32
    created = false;
}

int32 ExIoFifo::completeOpen() {
#ifdef WIN32
    return connecting.error;
#else // __linux__
    return 0; // never Opening
#endif // WIN32
}

// The I/O procedure. On Windows the stream waits for ConnectNamedPipe()
// first; the buffering of ExStream::onIo() then reports Opened and the data.
uint32 ExIoFifo::onFifo(uint32 events) {
#ifdef WIN32
    Connect* const c = &connecting;
    if (c->pending) {
        // Reset before looking, so that a connect finishing meanwhile sets
        // the event again.
        (void)ResetEvent(getEvent());
        if (!HasOverlappedIoCompleted(&c->ov)) {
            return Ex_Continue;
        }
        DWORD n = 0U;
        c->pending = false;
        c->error = GetOverlappedResult(getHandle(), &c->ov, &n, FALSE)
                 ? 0 : exErrnoFromWin32(GetLastError());
    }
#endif // WIN32
    return onIo(events);
}

#ifdef WIN32
void ExIoFifo::cancelConnect() noexcept {
    Connect* const c = &connecting;
    if (!c->pending) {
        return;
    }
    if (isOpen()) {
        (void)CancelIoEx(getHandle(), &c->ov);
        for (;;) {
            (void)ResetEvent(getEvent());
            if (HasOverlappedIoCompleted(&c->ov)) {
                break;
            }
            (void)WaitForSingleObject(getEvent(), 100U);
        }
    }
    c->pending = false;
}
#endif // WIN32
