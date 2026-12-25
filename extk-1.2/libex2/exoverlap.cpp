/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exoverlap.h"
#include <algorithm>
#include <cerrno>
#include <cstring>
#ifdef WIN32
#include "exstream.h" // exErrnoFromWin32()
#endif // WIN32

// class ExIoOverlap
//
ExIoOverlap::Port::~Port() noexcept {
}

ExIoOverlap::ExIoOverlap(Port& owner) noexcept : port(owner), zeroReadEof(true) {
    reset();
}

ExIoOverlap::~ExIoOverlap() noexcept {
}

void ExIoOverlap::reset() noexcept {
    readOffset = writeOffset = 0U;
    readPos = readLength = writeLength = 0U;
    readError = writeError = 0;
    reading = writing = eof = unseen = false;
}

int32 ExIoOverlap::takeWriteError() noexcept {
    const int32 error = writeError;
    writeError = 0;
    return error;
}

// Starting an operation resets the shared event, which may hide the end of
// the other one, or a result collect() took outside wake(): input the owner
// has not read, or a write that finished and makes room for more output. Set
// it again if so.
void ExIoOverlap::signalDone() noexcept {
    if (unseen || (reading && port.finished(Read)) || (writing && port.finished(Write))) {
        port.signal();
    }
}

void ExIoOverlap::collect() noexcept {
    size_t n = 0U;
    if (reading && port.finished(Read)) {
        reading = false;
        unseen = true;
        readPos = readLength = 0U;
        const int32 result = port.result(Read, n);
        if (result == 0) {
            readLength = std::min(n, Chunk);
            readOffset += readLength;
            if (readLength == 0U && zeroReadEof) {
                eof = true;
            }
        } else if (result == EndOfStream) {
            eof = true;
        } else {
            readError = result;
        }
    }
    if (writing && port.finished(Write)) {
        writing = false;
        unseen = true;
        const int32 result = port.result(Write, n);
        if (result != 0) {
            writeError = (result == EndOfStream) ? EPIPE : result;
            writeLength = 0U;
        } else if (n == 0U && writeLength != 0U) {
            writeError = EIO; // a device that takes nothing would spin
            writeLength = 0U;
        } else {
            // A short write keeps the rest for the next one.
            n = std::min(n, writeLength);
            memmove(writeBuffer, writeBuffer + n, writeLength - n);
            writeLength -= n;
            writeOffset += n;
        }
    }
}

bool ExIoOverlap::issueRead() noexcept {
    readPos = readLength = 0U;
    reading = true;
    const int32 result = port.start(Read, readBuffer, Chunk, readOffset);
    if (result != 0) {
        reading = false;
        if (result == EndOfStream) {
            eof = true;
        } else {
            readError = result;
        }
        return false;
    }
    signalDone();
    return true;
}

bool ExIoOverlap::issueWrite() noexcept {
    writing = true;
    const int32 result = port.start(Write, writeBuffer, writeLength, writeOffset);
    if (result != 0) {
        writing = false;
        writeLength = 0U;
        writeError = (result == EndOfStream) ? EPIPE : result;
        return false;
    }
    signalDone();
    return true;
}

int32 ExIoOverlap::wake() noexcept {
    // Reset before looking, so that an operation finishing meanwhile sets
    // the event again and the watch calls back.
    port.unsignal();
    collect();
    unseen = false; // the owner acts on all of it now
    if (writeError != 0) {
        return takeWriteError();
    }
    if (!writing && writeLength != 0U && !issueWrite()) {
        return takeWriteError();
    }
    return 0;
}

int64 ExIoOverlap::read(void* buffer, size_t size) noexcept {
    // A read of 0 bytes that is not the end, such as a serial read timing
    // out, is posted again. Give up after a few and let the watch call back.
    for (int attempt = 0; attempt < 4; ++attempt) {
        collect();
        if (readPos < readLength) {
            const size_t n = std::min(size, readLength - readPos);
            memcpy(buffer, readBuffer + readPos, n);
            readPos += n;
            return static_cast<int64>(n);
        }
        if (readError != 0) {
            const int32 error = readError;
            readError = 0;
            return -error;
        }
        if (eof) {
            return 0;
        }
        if (reading) {
            return -EAGAIN;
        }
        (void)issueRead();
    }
    port.signal();
    return -EAGAIN;
}

// The count returned is what the engine took; a later failure is reported by
// the next wake() or write().
int64 ExIoOverlap::write(const void* data, size_t size) noexcept {
    collect();
    if (writeError == 0 && !writing && writeLength != 0U) {
        (void)issueWrite(); // the rest of a short write goes first
    }
    if (writeError != 0) {
        return -takeWriteError();
    }
    if (hasOutput()) {
        return -EAGAIN;
    }
    if (size == 0U) {
        return 0;
    }
    const size_t n = std::min(size, Chunk);
    memcpy(writeBuffer, data, n);
    writeLength = n;
    if (!issueWrite()) {
        return -takeWriteError();
    }
    return static_cast<int64>(n);
}

void ExIoOverlap::cancel() noexcept {
    if (reading || writing) {
        port.cancel();
        for (;;) {
            port.unsignal();
            const bool busy = (reading && !port.finished(Read)) ||
                              (writing && !port.finished(Write));
            if (!busy) {
                break;
            }
            port.wait();
        }
    }
    reset();
}

#ifdef WIN32
// class ExIoOverlapWin32
//
ExIoOverlapWin32::ExIoOverlapWin32() noexcept : handle(nullptr), event(nullptr) {
    memset(ov, 0, sizeof(ov));
}

void ExIoOverlapWin32::bind(ExIoFd fd, ExIoFd signaled) noexcept {
    handle = fd;
    event = signaled;
    memset(ov, 0, sizeof(ov));
}

static int32 overlapError(ExIoOverlap::Op op, DWORD error) noexcept {
    if (op == ExIoOverlap::Read && (error == ERROR_HANDLE_EOF || error == ERROR_BROKEN_PIPE)) {
        return ExIoOverlap::EndOfStream;
    }
    return exErrnoFromWin32(error);
}

int32 ExIoOverlapWin32::start(ExIoOverlap::Op op, void* buffer, size_t size, uint64 offset) noexcept {
    OVERLAPPED& o = ov[op];
    memset(&o, 0, sizeof(o));
    o.Offset = static_cast<DWORD>(offset);
    o.OffsetHigh = static_cast<DWORD>(offset >> 32);
    o.hEvent = event;
    const DWORD n = static_cast<DWORD>(std::min<size_t>(size, MAXDWORD));
    const BOOL done = (op == ExIoOverlap::Read) ? ReadFile(handle, buffer, n, nullptr, &o)
                                                : WriteFile(handle, buffer, n, nullptr, &o);
    if (done) {
        return 0;
    }
    const DWORD error = GetLastError();
    return (error == ERROR_IO_PENDING) ? 0 : overlapError(op, error);
}

bool ExIoOverlapWin32::finished(ExIoOverlap::Op op) noexcept {
    return HasOverlappedIoCompleted(&ov[op]);
}

int32 ExIoOverlapWin32::result(ExIoOverlap::Op op, size_t& count) noexcept {
    DWORD n = 0U;
    if (GetOverlappedResult(handle, &ov[op], &n, FALSE)) {
        count = n;
        return 0;
    }
    count = 0U;
    return overlapError(op, GetLastError());
}

// Only the two operations of this port: a named pipe may have a connect of
// its own pending on the handle.
void ExIoOverlapWin32::cancel() noexcept {
    (void)CancelIoEx(handle, &ov[ExIoOverlap::Read]);
    (void)CancelIoEx(handle, &ov[ExIoOverlap::Write]);
}

void ExIoOverlapWin32::signal() noexcept {
    (void)SetEvent(event);
}

void ExIoOverlapWin32::unsignal() noexcept {
    (void)ResetEvent(event);
}

void ExIoOverlapWin32::wait() noexcept {
    (void)WaitForSingleObject(event, 100U);
}
#endif // WIN32
