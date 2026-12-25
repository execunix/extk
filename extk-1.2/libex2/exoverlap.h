/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exoverlap_h__
#define __exoverlap_h__

#include "extypes.h"

// Nonblocking reads and writes over completion-based I/O, as ExStream uses
// for Windows files, pipes and serial ports. One read and one write are in
// flight at most, each with its own staging buffer: the caller's buffers may
// move while the OS still owns these. File offsets advance by what each
// operation moved; pipes and devices ignore them.
//
// The engine holds no OS objects. A Port starts the operations and reports
// how they ended, so the same logic runs over Win32 OVERLAPPED I/O
// (ExIoOverlapWin32) and over a fake port in tests on any platform. The two
// operations share one event, which the port sets when either finishes.
//
// Use it on one thread: the owner's wakeup calls wake(), and read() and
// write() take and post data as readSome() and writeSome() would.
class ExIoOverlap {
public:
    enum Op : uint8 { Read = 0, Write = 1 };
    // Bytes one operation moves at most.
    static constexpr size_t Chunk = 16U * 1024U;
    // Port result for the end of the stream: a closed pipe or end of file.
    static constexpr int32 EndOfStream = -1;

    // The OS side. Results are 0, EndOfStream, or an errno value.
    class Port {
    public:
        virtual ~Port() noexcept;
        // Start op on buffer. Returns 0 if it is in flight or already done,
        // as finished() then tells, or the result of an immediate failure.
        virtual int32 start(Op op, void* buffer, size_t size, uint64 offset) noexcept = 0;
        // True once a started op has finished.
        virtual bool finished(Op op) noexcept = 0;
        // Result of a finished op, with the bytes it moved in count.
        virtual int32 result(Op op, size_t& count) noexcept = 0;
        // Ask the OS to stop every operation in flight.
        virtual void cancel() noexcept = 0;
        // Set or reset the shared event the owner's watch waits on.
        virtual void signal() noexcept = 0;
        virtual void unsignal() noexcept = 0;
        // Block until the event is set or a short while passes.
        virtual void wait() noexcept = 0;
    };

    explicit ExIoOverlap(Port& port) noexcept;
    ~ExIoOverlap() noexcept;
    ExIoOverlap(const ExIoOverlap&) = delete;
    ExIoOverlap& operator=(const ExIoOverlap&) = delete;

    Port& getPort() const noexcept { return port; }
    // A completed read of 0 bytes means end of stream, unless turned off for
    // a device whose reads time out, such as a Windows serial port.
    void setZeroReadEof(bool on) noexcept { zeroReadEof = on; }

    // The shared event fired: reset it, take the results of what finished,
    // and post the rest of a short write. The owner then acts on everything
    // ready. Returns 0, or the errno value of a failed write, after which the
    // output cannot continue in order.
    int32 wake() noexcept;
    // Take the results of the operations that finished, without waiting.
    // Results taken outside wake() set the event again when the next
    // operation starts, so the owner still learns of them.
    void collect() noexcept;
    // Hand out what the last read brought and post the next read once that
    // is taken. Returns the byte count, 0 at the end of the stream, -EAGAIN
    // while a read is in flight, or -errno.
    int64 read(void* buffer, size_t size) noexcept;
    // Copy up to Chunk bytes and post them. Returns the count taken, -EAGAIN
    // while a write is in flight, or -errno of an earlier or immediate failure.
    int64 write(const void* data, size_t size) noexcept;
    // Stop the operations in flight, wait until the OS lets go of the
    // buffers, and forget all state. Call it before closing the handle.
    void cancel() noexcept;
    // Forget all state without asking the OS. Only for a handle already
    // closed or never used.
    void reset() noexcept;

    bool isReading() const noexcept { return reading; }
    bool isWriting() const noexcept { return writing; }
    // A write is in flight or the rest of a short one waits.
    bool hasOutput() const noexcept { return writing || writeLength != 0U; }

private:
    bool issueRead() noexcept;
    bool issueWrite() noexcept;
    void signalDone() noexcept;
    int32 takeWriteError() noexcept;

    Port& port;
    uint64 readOffset;
    uint64 writeOffset;
    size_t readPos;
    size_t readLength;
    size_t writeLength;
    int32 readError;
    int32 writeError;
    bool reading;
    bool writing;
    bool eof;
    bool unseen;                        // results taken since the last wake()
    bool zeroReadEof;
    uint8 readBuffer[Chunk];
    uint8 writeBuffer[Chunk];
};

#ifdef WIN32
// Port over a handle opened with FILE_FLAG_OVERLAPPED. Both OVERLAPPED
// structures signal the given manual-reset event.
class ExIoOverlapWin32 final : public ExIoOverlap::Port {
public:
    ExIoOverlapWin32() noexcept;
    // Use this handle and event from now on. No operation may be in flight.
    void bind(ExIoFd handle, ExIoFd event) noexcept;

    int32 start(ExIoOverlap::Op op, void* buffer, size_t size, uint64 offset) noexcept override;
    bool finished(ExIoOverlap::Op op) noexcept override;
    int32 result(ExIoOverlap::Op op, size_t& count) noexcept override;
    void cancel() noexcept override;
    void signal() noexcept override;
    void unsignal() noexcept override;
    void wait() noexcept override;

private:
    HANDLE handle;
    HANDLE event;
    OVERLAPPED ov[2];
};
#endif // WIN32

#endif//__exoverlap_h__
