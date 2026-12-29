/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exstream_h__
#define __exstream_h__

#include "exlink.h"
#include "exmemory.h"
#include "extimer.h"
#include "exwatch.h"
#ifdef WIN32
#include "exoverlap.h"
#endif
#include <array>
#include <memory>
#include <string>
#include <system_error>
#include <type_traits>

class ExSockAddr;

// Native errno for a timed-out operation, distinct from the idle event type.
inline constexpr int32 EX_TIMEDOUT = static_cast<int32>(std::errc::timed_out);

// Events delivered to the receiver linked to an ExIoHandle.
struct ExIoEvent {
    enum : uint32 {
        Opened   = 0x01U, // a pending open or connect completed
        Readable = 0x02U, // input or a packet is ready; size holds its byte count
        Drained  = 0x04U, // queued output has been written
        Closed   = 0x08U, // the peer closed the stream, or flushAndClose() finished
        Failed   = 0x10U, // an I/O error closed the handle; error holds the errno value
        Timeout  = 0x20U, // no I/O for the wait timeout; repeats while idle
        Dropped  = 0x40U, // data was discarded; size holds the bytes, error the reason
        Expired  = 0x80U, // the application did not call refresh() within the interval
    };
    uint32 type;
    int32 error;
    size_t size;
};

// Passed to the framer of an ExStream, which finds where packets end. Inspect
// the buffered input with ExStream::peek() and set skip and length.
struct ExIoPacket {
    size_t available;   // buffered bytes, oldest first
    size_t skip;        // out: bytes to discard first, such as noise before a start mark
    size_t length;      // out: size of the complete packet after skip; 0 waits for more
};

#ifdef WIN32
// errno value for a Win32 error code from GetLastError().
int32 exErrnoFromWin32(uint32 error) noexcept;
// errno value for a Winsock error code from WSAGetLastError().
int32 exErrnoFromWinsock(int32 error) noexcept;
// Call WSAStartup() once for the process. Returns 0 or an errno value.
int32 exWinsockStartup() noexcept;
#endif // WIN32

// Base of the hardware and network handles. A handle belongs to one ExWatch:
// open, use, close and destroy it on that watch's thread, where its callbacks
// are also called. Destroy every handle before its watch. Events are reported
// only for work that completes later; a call that fails returns false and
// leaves the errno value in getError().
//
// The watch calls the I/O procedure of the handle, a member function a
// derived class installs with setIoProc() and may swap at any time. One
// timer tracks two independent deadlines. Each transfer calls touch() to
// postpone Timeout. The application calls refresh() after validating input
// to postpone Expired. Both calls only record a new deadline.
class ExIoHandle {
public:
    // How the watch reports the handle.
    enum Model : uint8 {
        Readiness,  // ready to read or write: POSIX descriptors and Windows sockets
        Overlapped, // an operation completed: Windows files, pipes and serial ports
    };

    virtual ~ExIoHandle() noexcept;
    ExIoHandle(const ExIoHandle&) = delete;
    ExIoHandle& operator=(const ExIoHandle&) = delete;

    ExWatch* getWatch() const noexcept { return watch; }
    ExIoFd getHandle() const noexcept { return handle; }
    Model getModel() const noexcept { return model; }
    bool isOpen() const noexcept { return handle != ExIoFdNone; }
    int32 getError() const noexcept { return lastError; }
    // Release the handle at once. No event is reported.
    virtual void close() noexcept;
    ExWeakLife lifetime() const { return ioLife.weak(); }

    // One receiver per handle. A new link replaces the previous one, and a
    // receiver returning Ex_Remove unlinks itself.
    template <typename A, typename W, typename C>
    ExLink link(A* receiver, uint32 (A::*method)(W*, C*)) {
        return receiver ? link(receiver->lifetime(), receiver, method) : ExLink{};
    }
    template <typename A, typename W, typename C>
    ExLink link(const ExWeakLife& life, A* receiver, uint32 (A::*method)(W*, C*)) {
        static_assert(std::is_base_of<ExIoHandle, W>::value, "W must be derived from ExIoHandle");
        static_assert(std::is_same<ExIoEvent, typename std::remove_const<C>::type>::value,
                      "The receiver must take an ExIoEvent");
        return handler.link(life, receiver, method);
    }

    // Owner-managed alternative. Copy only the member-function binding.
    // Keep the receiver alive through the last invocation and unlink before
    // releasing it. No ExLife token, ExLink node or allocation is involved.
    template <typename A, typename W, typename C>
    bool linkDirect(A* receiver, uint32 (A::*method)(W*, C*)) {
        static_assert(std::is_base_of<ExIoHandle, W>::value, "Expected an I/O handle");
        static_assert(std::is_same_v<std::remove_const_t<C>, ExIoEvent>, "Wrong event type");
        return receiver && method && handler.linkUnbound(ExCallback(receiver, method), nullptr);
    }
    void unlinkReceiver() noexcept { handler.unlink(); }

    // Run the wait procedure after ms milliseconds in which no data moved,
    // and again every ms while it stays idle. Data read from or written to
    // the OS, a completed connect and an incoming connection restart the
    // count; wakeups that move nothing do not. 0 turns it off. The setting
    // survives close and reopen.
    void setWaitTimeout(uint32 ms);
    uint32 getWaitTimeout() const noexcept { return waitMs; }

    // Report Expired every ms milliseconds without a refresh(), even while
    // data is moving. Zero disables expiration. The interval survives close
    // and starts anew on open or when set on an open handle.
    void setExpireTime(uint32 ms);
    uint32 getExpireTime() const noexcept { return expireMs; }
    // Call after validating input. Restart the expiration interval without
    // changing the idle deadline. Has no effect when closed or disabled.
    void refresh() noexcept {
        if (expireMs && isOpen()) {
            expireDeadline = ExGetTickCount() + static_cast<uint64>(expireMs) * 1000U;
        }
    }

protected:
    // events holds EPOLLIN, EPOLLOUT, EPOLLERR and EPOLLHUP bits for the
    // Readiness model. Under Overlapped the proc must find out itself what
    // completed, and the bits only say the handle was signaled.
    using IoProc = uint32 (ExIoHandle::*)(uint32 events);
    using WaitProc = uint32 (ExIoHandle::*)();

    ExIoHandle() noexcept;
    template <typename D>
    void setIoProc(uint32 (D::*proc)(uint32)) noexcept {
        static_assert(std::is_base_of<ExIoHandle, D>::value, "D must be derived from ExIoHandle");
        ioProc = static_cast<IoProc>(proc);
    }
    template <typename D>
    void setWaitProc(uint32 (D::*proc)()) noexcept {
        static_assert(std::is_base_of<ExIoHandle, D>::value, "D must be derived from ExIoHandle");
        waitProc = static_cast<WaitProc>(proc);
    }
    // The default wait procedure: report Timeout.
    uint32 onWait();
    // Record that data moved: the wait timeout counts again from now. Costs
    // one clock read while a timeout is set, and nothing otherwise.
    void touch() noexcept {
        if (waitMs != 0U) {
            waitDeadline = ExGetTickCount() + static_cast<uint64>(waitMs) * 1000U;
        }
    }
    // Take ownership of an open handle and watch it for the given events.
    // On failure the handle is closed.
    bool attach(ExWatch* watch, ExIoFd handle, uint32 events, Model model);
    bool watchEvents(uint32 events);
    uint32 watchedEvents() const noexcept { return ioEvents; }
    void setError(int32 error) noexcept { lastError = error; }
    // Close the OS handle without touching derived state.
    void release() noexcept;
    // Close and report Failed. Returns false if the receiver destroyed or reopened this object.
    bool fail(int32 error);
    // Call the receiver. Returns false if it destroyed or reopened this object.
    bool emit(uint32 type, int32 error = 0, size_t size = 0U);
#ifdef WIN32
    // The event the watch waits on, which the OVERLAPPED structures share.
    ExIoFd getEvent() const noexcept { return muxEvent; }
    // Winsock error of the last FD_CONNECT, FD_ACCEPT or FD_CLOSE, as errno.
    int32 getEventError() const noexcept { return eventError; }
    // Winsock need not signal FD_WRITE again when a flush voluntarily yields.
    void resumeOutput() noexcept;
    void resumeInput() noexcept;
#endif // WIN32

private:
    uint32 dispatchIo(ExWatch*, const epoll_event* event);
    ExCallback inputHandler{this, &ExIoHandle::dispatchIo};
    uint32 dispatchWait(ExTimer* timer, ExCbInfo* info);
    void restartWait(uint32 reset);
    void armWait(uint64 now);

    ExWatch* watch;
    ExIoFd handle;
    uint32 ioEvents;
    int32 lastError;
    uint32 waitMs;
#ifdef WIN32
    int32 eventError = 0;
#endif
    uint64 waitDeadline;                // microseconds, ExGetTickCount() time
    IoProc ioProc;
    WaitProc waitProc;
    ExTimer waitTimer;
    ExGate handler;
    ExLife ioLife;
    Model model;
#ifdef WIN32
    uint8 resumeEvents = 0;
#endif
    uint32 expireMs = 0U;
    uint32 attachment = 0U; // changes even when the OS reuses the same handle
#ifdef WIN32
    ExIoFd muxEvent;
#endif // WIN32
    uint64 expireDeadline = 0U;
};

// Nonblocking stream over a device node, FIFO, pipe or socket. Input is kept
// in a fixed ring buffer (64 KiB by default) and reported with Readable; take it with
// read(), readAll() or skip(). write() queues what the OS does not accept at
// once, up to the output limit; beyond it write() fails with ENOBUFS until
// Drained. A full input buffer stops reading from the OS. Writing to a pipe or
// FIFO whose reader closed raises SIGPIPE unless the application ignores it.
//
// The default I/O procedure onIo() does the buffering for both models.
// Readiness handles go to onReady(). On Windows, files, pipes and serial
// ports are opened for overlapped I/O: onOverlapped() collects the finished
// read and write, keeps one of each in flight through ExIoOverlap
// (exoverlap.h), and passes on what is ready to onReady(). A derived stream may install its own procedure with
// setIoProc() and call these to keep the buffering.
//
// A framer linked with linkFramer() turns the input into packets: it reports
// how long the packet at the front is, and each complete packet is delivered
// as one Readable whose size is the packet size. During that event read()
// stops at the packet's end, and what the receiver leaves of the packet is
// discarded. Without a framer, Readable reports all buffered input.
//
// Input or output the stream itself has to discard is reported with Dropped:
// EMSGSIZE for a packet that can never complete, EBADMSG for the unframed
// rest of a datagram, ENOMSG for a datagram stream without a framer, and the
// errno value of a queued datagram the OS refused. Bytes a framer skips and
// the rest of a packet the receiver leaves are not reported.
//
// ExSerial (exserial.h), ExSocket and ExDatagram (exsocket.h) derive from this
// class, so one receiver and one framer can serve any of them. A datagram
// stream frames each datagram on its own and discards the rest of it, so it
// needs a framer: without one its input is dropped.
//
// A usage example for ExSerial, ExDatagram and ExSocket is at the end of
// exserial.h.
//
// Open, use and destroy a stream on its watch's thread, and before the watch.
class ExStream : public ExIoHandle {
public:
    enum State : uint8 {
        Idle,       // no handle
        Opening,    // waiting for a connect to complete
        Open,
        Closing,    // flushAndClose() is writing the remaining output
    };
    enum : uint32 {
        ReadOnly  = 0x1U,
        WriteOnly = 0x2U,
        ReadWrite = ReadOnly | WriteOnly,
    };
    static constexpr size_t InputCapacity = 64U * 1024U;
    static constexpr size_t DefaultOutputCapacity = 64U * 1024U;
    static constexpr size_t DefaultPacketOutputCapacity = 8U * 1024U;
    static constexpr size_t DefaultRecordCapacity = 64U;
    static constexpr size_t FlushBytes = 64U * 1024U;
    static constexpr size_t FlushRecords = 64U;

#ifdef WIN32
    // Supply one per file, pipe or serial handle. Sockets do not need it.
    struct Async {
        ExIoOverlapWin32 port;
        ExIoOverlap engine;
        Async() noexcept : port(), engine(port) {}
    };
#endif
    // Borrowed writable arrays. Only the first four fields are needed for
    // byte streams. Lengths and destinations are measured in elements.
    struct Buffers {
        uint8* input = nullptr;
        size_t inputBytes = 0U;
        uint8* output = nullptr;
        size_t outputBytes = 0U;
        size_t* lengths = nullptr;
        size_t recordCount = 0U;
        uint8* scratch = nullptr;
        size_t scratchBytes = 0U;
        ExSockAddr* destinations = nullptr;
        size_t destinationCount = 0U;
#ifdef WIN32
        Async* async = nullptr;
#endif
    };
    template <size_t In, size_t Out>
    struct Storage {
        static_assert(In <= InputCapacity && (In || Out), "Invalid stream capacity");
        std::array<uint8, In> input;
        std::array<uint8, Out> output;
        Buffers buffers() & noexcept {
            return {In ? input.data() : nullptr, In, Out ? output.data() : nullptr, Out};
        }
    };

    ExStream() noexcept;
    ~ExStream() noexcept override;

    // Take ownership of an open descriptor such as a pipe or FIFO end. The
    // descriptor is switched to nonblocking mode and closed on failure. On
    // Windows, pass a file, pipe or device handle opened with
    // FILE_FLAG_OVERLAPPED; use ExSocket::adopt() for a socket.
    bool adopt(ExWatch* watch, ExIoFd handle, uint32 mode = ReadWrite);
    // Open a device node or FIFO, or on Windows a device or named pipe such
    // as \\.\pipe\name, given in UTF-8. Regular files cannot be watched.
    bool open(ExWatch* watch, const char* path, uint32 mode = ReadWrite);
    // Drop pending output and close at once. Buffered input stays readable.
    void close() noexcept override;
    // Stop reading, write the pending output, then close and report Closed.
    // Without pending output this closes at once and reports nothing.
    void flushAndClose();

    // One framer per stream; a new link replaces the previous one. The framer
    // runs whenever input arrives and only inspects it with peek(): read(),
    // readAll() and skip() fail there with EBUSY, and close() takes effect
    // once the framer returns.
    template <typename A, typename W, typename C>
    ExLink linkFramer(A* receiver, uint32 (A::*method)(W*, C*)) {
        return receiver ? linkFramer(receiver->lifetime(), receiver, method) : ExLink{};
    }
    template <typename A, typename W, typename C>
    ExLink linkFramer(const ExWeakLife& life, A* receiver, uint32 (A::*method)(W*, C*)) {
        static_assert(std::is_base_of<ExIoHandle, W>::value, "W must be derived from ExIoHandle");
        static_assert(std::is_same<ExIoPacket, typename std::remove_const<C>::type>::value,
                      "The framer must take an ExIoPacket");
        return framer.link(life, receiver, method);
    }

    // Owner-managed alternative. Copy only the member-function binding.
    // Keep the receiver alive through the last invocation and unlink before
    // releasing it. No ExLife token, ExLink node or allocation is involved.
    template <typename A, typename W, typename C>
    bool linkFramerDirect(A* receiver, uint32 (A::*method)(W*, C*)) {
        static_assert(std::is_base_of<ExIoHandle, W>::value, "Expected an I/O handle");
        static_assert(std::is_same_v<std::remove_const_t<C>, ExIoPacket>, "Wrong event type");
        return receiver && method && framer.linkUnbound(ExCallback(receiver, method), nullptr);
    }
    void unlinkFramer() noexcept { framer.unlink(); }

    State getState() const noexcept { return state; }
    // True for a datagram stream, which frames each datagram on its own.
    bool isPacket() const noexcept { return packets; }
    // Bytes read() can return now: the rest of the packet during its event.
    size_t available() const noexcept;
    // Prepare both byte rings and, for datagrams, length and peer slots
    // plus min(outputBytes, InputCapacity) bytes for one split datagram.
    // Queued datagrams cannot exceed InputCapacity. sendTo() skips this queue.
    // Only while idle, with no unread input. A zero size disables that direction.
    // Without this call the first open of each direction prepares it instead.
    bool prepareBuffers(size_t inputBytes, size_t outputBytes,
                        size_t recordCount = DefaultRecordCapacity) noexcept;
    // No allocation or ownership transfer. The exclusive storage must stay
    // valid across close/reopen, until replaced or the stream is destroyed.
    // Failed validation leaves all previous buffers and counters intact.
    bool prepareBuffers(const Buffers& buffers) noexcept;
    bool usesExternalBuffers() const noexcept { return prepared && !ownedBytes; }
    size_t inputCapacity() const noexcept { return input.capacity; }
    size_t outputCapacity() const noexcept { return output.capacity; }
    size_t recordCapacity() const noexcept { return recordLimit; }
    size_t pending() const noexcept { return output.used; }
    // Every queued datagram occupies a record, even if pending() is zero.
    size_t pendingRecords() const noexcept { return recordCount; }
    // High water marks and rejected writes since preparation, across reopen.
    size_t peakPending() const noexcept { return peakBytes; }
    size_t peakRecords() const noexcept { return peakCount; }
    uint64 outputOverflows() const noexcept { return overflows; }
    size_t read(void* buffer, size_t size);
    std::string readAll();
    // Discard up to size readable bytes. Returns the count discarded.
    size_t skip(size_t size);
    // Copy readable bytes from offset on without taking them.
    size_t peek(void* buffer, size_t size, size_t offset = 0U) const;
    bool write(const void* data, size_t size);
    bool write(const std::string& data) { return write(data.data(), data.size()); }
    // Logical limits cannot grow an already prepared ring. Before first
    // open, input is clamped to 1 .. InputCapacity. Use prepareBuffers()
    // before opening to explicitly select the physical storage sizes.
    void setBufferLimits(size_t inputLimit, size_t outputLimit);

protected:
    // A packet stream treats every readSome() and writeSome() call as one
    // datagram. readSome() may then return 0 for an empty datagram.
    explicit ExStream(bool packets) noexcept;
    // OS hooks for derived streams. Return the byte count, or -errno.
    virtual int64 readSome(void* buffer, size_t size);
    virtual int64 writeSome(const void* data, size_t size);
    // Called when an Opening stream becomes writable. Return 0 or an errno value.
    virtual int32 completeOpen();
    // Packet transports may associate e.g. a destination with each slot.
    virtual bool prepareRecords(size_t) noexcept { return true; }
    // Called only after all other validation has succeeded.
    virtual bool borrowRecords(ExSockAddr* addresses, size_t) noexcept { return !addresses; }
    virtual void rememberRecord(size_t) noexcept {}
    size_t frontRecord() const noexcept { return recordHead; }
    bool begin(ExWatch* watch, ExIoFd handle, uint32 mode, bool pending, Model model);
    // True while a framed packet is delivered with Readable.
    bool isPacketEvent() const noexcept { return delivering; }
    // A completed read of 0 bytes means end of stream, unless turned off for
    // a device whose reads time out, such as a Windows serial port.
    void setZeroReadEof(bool eof) noexcept;

    // Default I/O procedure, installed by the constructor: onOverlapped() for
    // the Overlapped model, onReady() otherwise.
    uint32 onIo(uint32 events);
    // Buffering on readiness: flush output on EPOLLOUT, fill the input on
    // EPOLLIN, and close on EPOLLHUP or EPOLLERR.
    uint32 onReady(uint32 events);
    // Collect finished overlapped operations through the ExIoOverlap engine
    // (exoverlap.h), then call onReady() with EPOLLIN when no read is in
    // flight and EPOLLOUT when no write is. Same as onReady() outside Windows.
    uint32 onOverlapped(uint32 events);

private:
    // A runtime-sized ring. Storage is replaced only during preparation.
    struct ByteRing {
        uint8* data = nullptr;
        size_t capacity = 0U;
        size_t used = 0U;
        size_t head = 0U;
        void clear() noexcept { used = head = 0U; }
        size_t index(size_t offset) const noexcept {
            const size_t left = capacity - head;
            return offset < left ? head + offset : offset - left;
        }
        uint8* tailSpan(size_t& room) noexcept;
        void append(const void* src, size_t size) noexcept;
        size_t peek(size_t offset, void* dst, size_t size) const noexcept;
        size_t discard(size_t size) noexcept;
        const uint8* packet(size_t size, uint8* scratch) const noexcept;
    };

    size_t buffered() const noexcept { return input.used; }
    bool hasOutput() const noexcept;
    bool refuseInFramer();
    bool drop(int32 reason, size_t size);
    bool writeRecord(const char* bytes, size_t size);
    bool allocateBuffers(size_t inputBytes, size_t outputBytes, size_t records) noexcept;
    void installBuffers(const Buffers& buffers) noexcept;
    bool canPrepare() noexcept;
    void queueBytes(const void* data, size_t size);
    uint32 wantedEvents() const noexcept;
    void updateEvents();
    bool deliverInput(bool recordEnd);
    bool flushOutput(bool notify);
    bool fillInput(bool drain);
    bool finishClose();
#ifdef WIN32
    Async* async() noexcept;
    void cancelAsync() noexcept;
    std::unique_ptr<Async> ownedIo;
    Async* pendingIo = nullptr;
#endif // WIN32

#ifdef __linux__
    // A socket may stay below the readiness threshold after a partial flush
    // even though a nonblocking write can still make progress.
    ExTimer outputRetry;
    uint32 onRetry(ExTimer*, ExCbInfo*);
#endif
    ByteRing input;
    ByteRing output;
    // Byte rings and packet scratch share one allocation in managed mode.
    std::unique_ptr<uint8[]> ownedBytes;
    std::unique_ptr<size_t[]> ownedLengths;
    size_t* outputRecords = nullptr;
    uint8* packetScratch = nullptr;
    size_t recordLimit = 0U;
    size_t recordHead = 0U;
    size_t recordCount = 0U;
    size_t peakBytes = 0U;
    size_t peakCount = 0U;
    uint64 overflows = 0U;
    bool prepared = false;
    bool implicitPacketLimit = false;
    ExGate framer;
    size_t packetLeft;                  // readable rest of the packet being delivered
    size_t inputLimit;
    size_t outputLimit;
    uint32 mode;
    State state;
    bool delivering;                    // a packet event is running
    bool framing;                       // the framer is running
    bool closeLater;                    // the framer called close()
    bool zeroReadEof;
    bool peerEof = false;              // finish queued writes after read EOF
    const bool packets;
};

// Named FIFO between processes: a POSIX FIFO on Linux and a named pipe on
// Windows. One side create()s the FIFO and the other open()s it by the same
// name. It is also a small reference for a derived stream: it opens the
// handle itself and passes it to begin(), overrides close() and
// completeOpen(), and on Windows swaps in its own I/O procedure while it
// waits for a client.
//
// Linux: create() makes the FIFO file if needed and opens it for reading and
// writing, so the stream stays open while writers come and go and never
// reports Closed for a writer that leaves. Closing the creating stream
// removes the file. open() with WriteOnly fails with ENXIO while no reader
// has the FIFO open.
//
// Windows: create() makes one pipe instance and waits for one client. The
// stream is Opening until a client connects, then reports Opened; output
// written before is queued. When the client disconnects the stream reports
// Closed: call create() again for the next client. open() fails with EBUSY
// while the instance serves another client.
//
// Usage:
//
//     ExIoFifo server, client;                 // the two ends, in two processes
//     server.create(watch, "extk-demo");       // /tmp/extk-demo, \\.\pipe\extk-demo
//     server.link(&receiver, &Receiver::onIo); // Readable for each write
//     client.open(watch, "extk-demo");         // WriteOnly
//     client.write("hello\n");
class ExIoFifo : public ExStream {
public:
    ExIoFifo() noexcept;
    ~ExIoFifo() noexcept override;
    // Server end. ReadOnly receives what clients write; WriteOnly sends.
    bool create(ExWatch* watch, const char* name, uint32 mode = ReadOnly);
    // Client end of a FIFO that create() made. Hides ExStream::open().
    bool open(ExWatch* watch, const char* name, uint32 mode = WriteOnly);
    // Also removes the FIFO file that create() made on Linux.
    void close() noexcept override;
    // OS path of name: a name without '/' or '\' maps to /tmp/<name> on
    // Linux and \\.\pipe\<name> on Windows. Other names are used as given.
    static std::string path(const char* name);
    const std::string& getPath() const noexcept { return fifoPath; }

protected:
    int32 completeOpen() override;

private:
    uint32 onFifo(uint32 events);
    void removeFile() noexcept;

    std::string fifoPath;
    bool created;                       // remove the file on close (Linux)
#ifdef WIN32
    struct Connect {
        OVERLAPPED ov{};
        int32 error = 0;
        bool pending = false;
    } connecting;
    void cancelConnect() noexcept;
#endif // WIN32
};

#endif//__exstream_h__
