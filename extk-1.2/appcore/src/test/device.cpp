/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "testcase.h"
#include "protocol.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#ifndef WIN32
#include <cstdlib>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace core {
namespace {

uint32 processId() noexcept {
#ifdef WIN32
    return GetCurrentProcessId();
#else
    return static_cast<uint32>(getpid());
#endif
}

// The stream must be destroyed before the buffers it borrows.
template<class T, size_t In = MaxFrame, size_t Out = MaxFrame>
struct Port {
    ExStream::Storage<In, Out> storage;
#ifdef WIN32
    ExStream::Async async;
#endif
    T stream;

    bool prepare(Run& r) {
        auto buffers = storage.buffers();
#ifdef WIN32
        buffers.async = &async;
#endif
        if (stream.prepareBuffers(buffers)) return true;
        r.fail("prepare device buffers", stream.getError());
        return false;
    }

    ~Port() {
        stream.close();
        stream.unlinkFramer();
        stream.unlinkReceiver();
    }
};

struct Pipes {
    Port<ExIoFifo, MaxFrame, 0> input;
    Port<ExIoFifo, 0, MaxFrame> output;

    static bool create(Run& r, ExIoFifo& pipe, const std::string& path, uint32 mode) {
#ifndef WIN32
        // ExIoFifo adopts and unlinks even a pre-existing FIFO. Reserve our own.
        if (mkfifo(path.c_str(), 0600) != 0) {
            r.fail("reserve FIFO", errno);
            return false;
        }
#endif
        if (pipe.create(&r.watch, path.c_str(), mode)) return true;
#ifndef WIN32
        (void)unlink(path.c_str());
#endif
        r.fail("create FIFO", pipe.getError());
        return false;
    }

    bool listen(Run& r, const std::string& req, const std::string& rsp) {
        return create(r, output.stream, rsp, ExStream::WriteOnly) &&
               create(r, input.stream, req, ExStream::ReadOnly);
    }

    bool connect(Run& r, const std::string& req, const std::string& rsp) {
        if (!input.stream.open(&r.watch, rsp.c_str(), ExStream::ReadOnly)) {
            r.fail("open reply FIFO", input.stream.getError());
            return false;
        }
        if (!output.stream.open(&r.watch, req.c_str(), ExStream::WriteOnly)) {
            r.fail("open request FIFO", output.stream.getError());
            return false;
        }
        // Explicit paths can also name ordinary files. Check before sending.
        for (const auto fd : {input.stream.getHandle(), output.stream.getHandle()}) {
#ifdef WIN32
            const bool pipe = GetFileType(fd) == FILE_TYPE_PIPE;
#else
            struct stat info{};
            const bool pipe = fstat(fd, &info) == 0 && S_ISFIFO(info.st_mode);
#endif
            if (!pipe) {
                r.fail("expected FIFO endpoint", EINVAL);
                return false;
            }
        }
        return true;
    }
};

// One outstanding request. A self-test counts traffic on the client side only.
struct Exchange {
    Run& r;
    ExStream* serverIn = nullptr;
    ExStream* serverOut = nullptr;
    ExStream* clientOut = nullptr;
#ifdef WIN32
    Pipes* listener = nullptr;
    ExStream::Async* serverIo = nullptr;
#endif
    ExTimer next, limit;
    uint64 expires = 0;
    Header request{};
    uint32 session = 0, expected = 0;
    bool waiting = false, finishing = false;
    uint8 bytes[MaxFrame];

    explicit Exchange(Run& run) : r(run) {
        next.init(&r.watch, this, &Exchange::advance);
        limit.init(&r.watch, this, &Exchange::timeout);
    }

    bool attach(ExStream& in, ExStream& out, bool server) {
        if (!in.linkFramerDirect(this, &Exchange::frame) ||
            !in.linkDirect(this, &Exchange::onIo) ||
            (&in != &out && !out.linkDirect(this, &Exchange::onIo))) {
            r.fail("link device callbacks");
            return false;
        }
        if (server) {
            serverIn = &in;
            serverOut = &out;
        } else {
            clientOut = &out;
        }
        return true;
    }

    void start() {
        if (clientOut) {
            request = {Kind::Request, r.opt.size, 0, processId() ^ static_cast<uint32>(measurementTick()), 0};
            next.start(0);
        } else {
            std::printf("READY %s %s\n", r.opt.test.c_str(), r.opt.path.c_str());
            std::fflush(stdout);
        }
        r.process();
        limit.stop();
        next.stop();
    }

    uint32 frame(ExStream* stream, ExIoPacket* packet) {
        if (packet->available < HeaderSize) return Ex_Continue;
        Header h;
        const size_t n = stream->peek(bytes, HeaderSize);
        // Deliver an invalid header immediately so the receiver reports it.
        packet->length = HeaderSize + (decode(bytes, n, h) ? h.size : 0);
        return Ex_Continue;
    }

    bool send(ExStream& stream, const Header& h) {
        const size_t n = encode(bytes, h);
        if (r.cancelled()) return false;
        if (!n || !stream.write(bytes, n)) {
            r.stats.overflows += stream.outputOverflows();
            r.fail("write device", stream.getError());
            return false;
        }
        r.stats.peakPending = std::max<uint64>(r.stats.peakPending, stream.peakPending());
        if (h.kind == Kind::Request || r.opt.role == Role::Server) {
            ++r.stats.tx;
            r.stats.txBytes += n;
        }
        return true;
    }

    // A Win32 overlapped write can still be in flight with an empty output ring.
    // Serial drivers can also hold bytes after the stream hands them off.
    void finishReply() {
        if (measurementTick() >= expires) return timedOut();
        bool busy = serverOut->pending() != 0;
#ifdef WIN32
        busy = busy || serverIo->engine.hasOutput();
        if (!listener) {
            COMSTAT status{};
            DWORD errors = 0;
            if (!ClearCommError(serverOut->getHandle(), &errors, &status) || errors) {
                r.fail("serial transmit status", errors ? EIO : exErrnoFromWin32(GetLastError()));
                return;
            }
            busy = busy || status.cbOutQue != 0;
        }
#else
        if (serverIn == serverOut) {
            int pending = 0;
            if (ioctl(serverOut->getHandle(), TIOCOUTQ, &pending) < 0) {
                r.fail("serial transmit status", errno);
                return;
            }
            busy = busy || pending != 0;
        }
#endif
        if (busy) next.start(1);
        else r.pass();
    }

    uint32 advance(ExTimer*, ExCbInfo*) {
        if (finishing) {
            finishReply();
        } else {
            ++request.seq;
            request.stamp = measurementTick();
            expires = request.stamp + 1000ULL * r.opt.timeout;
            waiting = send(*clientOut, request);
            if (waiting) limit.start(r.opt.timeout);
        }
        return Ex_Continue;
    }

    void timedOut() {
        ++r.stats.timeouts;
        r.fail(finishing ? "device transmit timeout" : "device reply timeout", EX_TIMEDOUT);
    }

    uint32 timeout(ExTimer*, ExCbInfo*) {
        const uint32 left = remainingMs(expires, measurementTick());
        if (left) limit.start(left);
        else timedOut();
        return Ex_Continue;
    }

    void receive(ExStream* stream, size_t n) {
        Header h;
        const bool server = stream == serverIn;
        const uint64 now = measurementTick();
        if (!server && waiting && now >= expires) return timedOut();
        if (n > sizeof(bytes) || stream->read(bytes, n) != n || !decode(bytes, n, h) ||
            !verify(bytes, n, h) || h.kind != (server ? Kind::Request : Kind::Reply)) {
            r.fail("invalid device frame");
            return;
        }
        if (server) {
            if (!expected || h.session != session) {
                if (expected) ++r.stats.reconnects;
                session = h.session;
                expected = 1;
            }
        } else if (h.session != request.session || h.size != request.size) {
            r.fail("unexpected device reply");
            return;
        }
        const uint32 seq = server ? expected : request.seq;
        if (h.seq != seq || (!server && !waiting)) {
            if (h.seq <= seq) ++r.stats.duplicates;
            else r.stats.gaps += h.seq - seq;
            r.fail("device sequence mismatch");
            return;
        }
        if (!server && h.stamp != request.stamp) {
            r.fail("device reply timestamp mismatch");
            return;
        }
        if (!server || r.opt.role == Role::Server) {
            ++r.stats.rx;
            r.stats.rxBytes += n;
        }
        const bool last = r.opt.count && r.stats.rx == r.opt.count;
        if (server) {
            ++expected;
            h.kind = Kind::Reply;
            if (send(*serverOut, h) && last && r.opt.role == Role::Server) {
                finishing = true;
                expires = measurementTick() + 1000ULL * r.opt.timeout;
                limit.start(r.opt.timeout);
                finishReply();
            }
        } else {
            limit.stop();
            waiting = false;
            r.stats.sample(now - h.stamp);
            if (last) r.pass();
            else if (r.opt.interval) next.start(r.opt.interval);
            else advance(nullptr, nullptr);
        }
    }

    uint32 onIo(ExStream* stream, const ExIoEvent* event) {
        if (r.cancelled()) return Ex_Continue;
        if (event->type == ExIoEvent::Readable) {
            if (!finishing) receive(stream, event->size);
        } else if (event->type == ExIoEvent::Closed || event->type == ExIoEvent::Failed ||
                   event->type == ExIoEvent::Dropped) {
#ifdef WIN32
            // A named pipe serves one connection. The POSIX creator keeps
            // both ends open, so it can accept the next client as-is.
            if (listener && stream == serverIn && event->type == ExIoEvent::Closed) {
                if (!finishing) {
                    serverOut->close();
                    listener->listen(r, listener->input.stream.getPath(), listener->output.stream.getPath());
                }
                return Ex_Continue;
            }
#else
            // At the end of a finite run the request FIFO can hang up before
            // the watch delivers the last buffered frame from the reply FIFO.
            if (stream == clientOut && r.opt.test == "fifo" && waiting && event->error == EPIPE)
                return Ex_Continue;
#endif
            r.fail("device closed or I/O failed", event->error);
        }
        return Ex_Continue;
    }
};

void fifo(Run& r) {
    Exchange test(r);
    Pipes server, client;
    const std::string name = r.opt.role == Role::Self
        ? "appcore-" + std::to_string(processId()) : r.opt.path;
    const auto base = ExIoFifo::path(name.c_str());
    const auto req = base + ".req";
    const auto rsp = base + ".rsp";
    if (r.opt.role != Role::Client) {
        if (!server.input.prepare(r) || !server.output.prepare(r) ||
            !server.listen(r, req, rsp) || !test.attach(server.input.stream, server.output.stream, true))
            return;
#ifdef WIN32
        test.listener = &server;
        test.serverIo = &server.output.async;
#endif
    }
    if (r.opt.role != Role::Server) {
        if (!client.input.prepare(r) || !client.output.prepare(r) ||
            !client.connect(r, req, rsp) || !test.attach(client.input.stream, client.output.stream, false))
            return;
    }
    test.start();
#ifdef WIN32
    // Let the server recreate both named pipes when the request side closes.
    if (r.opt.role == Role::Client) client.input.stream.close();
#endif
}

void serial(Run& r) {
    Exchange test(r);
    Port<ExSerial> port;
    const char* path = r.opt.path.c_str();
#ifdef WIN32
    if (r.opt.role == Role::Self) {
        r.skip("serial requires a COM pair in server/client mode");
        return;
    }
    test.serverIo = &port.async;
#else
    Port<ExStream> master;
    char slave[128];
    if (r.opt.role == Role::Self) {
        if (!master.prepare(r)) return;
        const int fd = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0 || !master.stream.adopt(&r.watch, fd)) {
            r.fail("open PTY master", fd < 0 ? errno : master.stream.getError());
            return;
        }
        if (grantpt(fd) || unlockpt(fd)) {
            r.fail("unlock PTY", errno);
            return;
        }
        const int error = ptsname_r(fd, slave, sizeof(slave));
        if (error) {
            r.fail("resolve PTY slave", error);
            return;
        }
        path = slave;
        if (!test.attach(master.stream, master.stream, true)) return;
    }
#endif
    ExSerialConfig config;
    config.baud = r.opt.baud;
    if (!port.prepare(r)) return;
    if (!port.stream.open(&r.watch, path, config)) {
        r.fail("open serial port", port.stream.getError());
        return;
    }
    if (test.attach(port.stream, port.stream, r.opt.role == Role::Server)) test.start();
}

} // namespace

void runDevice(Run& r) {
    if (r.opt.test == "fifo") fifo(r);
    else serial(r);
}

} // namespace core
