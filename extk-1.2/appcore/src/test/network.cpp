/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "testcase.h"
#include "protocol.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifndef WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace core {
namespace {

#ifndef WIN32
// bind() must fail if the supplied path already exists. Only remove the
// socket we actually bound, never a stale socket or a replacement file.
struct LocalPath {
    char directory[32] = "/tmp/appcore-XXXXXX";
    bool temporary = false;
    std::string name;
    struct stat bound{};

    ~LocalPath() {
        struct stat current{};
        if (S_ISSOCK(bound.st_mode) && lstat(name.c_str(), &current) == 0 &&
            current.st_dev == bound.st_dev && current.st_ino == bound.st_ino)
            (void)unlink(name.c_str());
        if (temporary) (void)rmdir(directory);
    }
};
#endif

// One watch owns every handle and every timer, including both ends in self
// mode. Only the initiating endpoint contributes to the self-test totals.
class Network {
    Run& run;
    const Options& opt;
    Stats& stats;
    const bool self, datagram, local;
#ifndef WIN32
    LocalPath path;
#endif
    ExSockAddr target;
    ExServer listener;
    ExSocket incoming, outgoing;
    ExDatagram responder, initiator;
    ExStream& server;
    ExStream& client;
    ExTimer sendTimer, deadline, replyTimer, reconnectTimer;

    struct Pending {
        Header header;
        ExSockAddr to;
        uint64 ready;
    };
    std::array<Pending, 64> replies{};
    size_t head = 0, waiting = 0;
    uint64 requests = 0;
    uint32 peerSession = 0, peerSeq = 0;
    bool clientBlocked = false, serverBlocked = false;

    struct Ticket {
        uint64 stamp;
        bool received;
    };
    std::array<Ticket, 64> tickets{};
    uint32 session = 0, sent = 0, confirmed = 0;
    uint64 expires = 0;
    bool awaitClose = false;
    enum class Split { None, Prefix, Tail };
    Split split = Split::None;
    Header first{};

    bool prepare(ExStream& stream) {
        return stream.prepareBuffers(ExStream::InputCapacity, ExStream::InputCapacity) &&
               stream.linkFramerDirect(this, &Network::frame) &&
               stream.linkDirect(this, &Network::onIo);
    }

    bool address() {
        if (local) {
#ifndef WIN32
            if (self) {
                path.temporary = mkdtemp(path.directory) != nullptr;
                if (!path.temporary) {
                    run.fail("local socket directory", errno);
                    return false;
                }
                path.name = std::string(path.directory) + "/socket";
            } else {
                path.name = opt.path;
            }
            target = ExSockAddr::local(path.name.c_str());
#endif
        } else {
            target = self ? ExSockAddr::loopback(0)
                          : ExSockAddr::parse(opt.host.c_str(), static_cast<uint16>(opt.port));
        }
        if (!target.isValid()) run.fail("invalid socket address", EINVAL);
        return target.isValid();
    }

    bool listen() {
        if (!prepare(server)) {
            run.fail("server buffers or callbacks", server.getError());
            return false;
        }
        if (datagram) {
            if (!responder.open(&run.watch, target)) {
                run.fail("UDP bind", responder.getError());
                return false;
            }
            target = responder.localAddress();
        } else {
            if (!listener.linkDirect(this, &Network::accept) || !listener.listen(&run.watch, target)) {
                run.fail("listen", listener.getError());
                return false;
            }
#ifndef WIN32
            if (local && (lstat(path.name.c_str(), &path.bound) || !S_ISSOCK(path.bound.st_mode))) {
                run.fail("local socket path changed", errno);
                return false;
            }
#endif
            target = listener.localAddress();
        }
        if (!target.isValid()) {
            run.fail("bound address unavailable");
            return false;
        }
        if (!self) {
            if (local) std::printf("READY local %s\n", opt.path.c_str());
            else std::printf("READY %s %u\n", opt.test.c_str(), unsigned(target.getPort()));
            std::fflush(stdout);
        }
        return true;
    }

    uint32 accept(ExServer*, const ExIoEvent* event) {
        if (event->type == ExIoEvent::Failed) run.fail("listener", event->error);
        // ExServer rejects unclaimed connections. Do not replace a live peer.
        if (run.done() || incoming.isOpen()) return Ex_Continue;
        if (!listener.accept(incoming)) {
            if (listener.getError() != EAGAIN) run.fail("accept", listener.getError());
        } else {
            if (!local) (void)incoming.setNoDelay(true);
            if (!self && requests) ++stats.reconnects;
            serverBlocked = false;
            peerSeq = 0;
        }
        return Ex_Continue;
    }

    void connect() {
        sent = confirmed = 0;
        ++session;
        if (datagram) {
            const auto bind = self ? ExSockAddr::loopback(0) :
                target.getFamily() == ExSockAddr::IPv6 ? ExSockAddr::parse("::", 0) : ExSockAddr::anyIPv4(0);
            if (!initiator.open(&run.watch, bind)) {
                run.fail("UDP client bind", initiator.getError());
                return;
            }
            initiator.setPeer(target);
            sendRequests();
        } else if (!outgoing.connect(&run.watch, target)) {
            run.fail("connect", outgoing.getError());
        } else {
            armDeadline(measurementTick());
        }
    }

    uint32 frame(ExStream* stream, ExIoPacket* packet) {
        if (run.done()) return Ex_Continue;
        if (packet->available < HeaderSize) {
            // Wait for the framer to see a real incomplete header before
            // sending its tail. Two consecutive writes could be coalesced.
            if (stream == &server && split == Split::Prefix) {
                split = Split::Tail;
                sendTimer.start(0);
            }
            return Ex_Continue;
        }
        uint8_t bytes[HeaderSize];
        Header header{};
        const size_t size = stream->peek(bytes, sizeof bytes);
        if (!decode(bytes, size, header)) {
            run.fail("invalid frame header");
            return Ex_Continue;
        }
        packet->length = HeaderSize + header.size;
        if (datagram && packet->length != packet->available) run.fail("invalid datagram length");
        return Ex_Continue;
    }

    void closePeer() {
        replyTimer.stop();
        waiting = 0;
        serverBlocked = false;
        server.close();
    }

    // An unbounded stream server keeps listening when the peer gives up
    // before a delayed reply. Never send that reply on the next connection.
    bool recoverPeer(ExStream& stream, int error) {
        if (self || datagram || opt.count || &stream != &server) return false;
        if (error && error != ECONNRESET && error != ECONNABORTED &&
            error != EPIPE && error != ENOTCONN && error != ETIMEDOUT) return false;
        ++stats.errors;
        closePeer();
        return true;
    }

    bool write(ExStream& stream, const uint8_t* data, size_t bytes) {
        if (stream.write(data, bytes)) {
            stats.peakPending = std::max<uint64>(stats.peakPending, stream.pending());
            return true;
        }
        const int error = stream.getError();
        if (error == ENOBUFS && stream.pending()) {
            ++stats.overflows;
            if (&stream == &client) clientBlocked = true;
            else serverBlocked = true;
            return false; // Drained resumes from the same request or reply.
        }
        if (!recoverPeer(stream, error)) run.fail("socket write", error);
        return false;
    }

    void sendRequests() {
        if (run.done() || clientBlocked || awaitClose || split == Split::Prefix || sendTimer.isActive()) return;
        while (!run.done() && sent < opt.count && sent - confirmed < opt.window) {
            uint8_t bytes[2 * MaxFrame];
            const bool tail = split == Split::Tail;
            const Header request = tail ? first : Header{Kind::Request, opt.size, sent + 1, session, measurementTick()};
            const size_t length = encode(bytes, request);
            if (self && !datagram && !sent && !stats.reconnects && !tail) {
                first = request;
                if (!write(client, bytes, HeaderSize / 2)) return;
                split = Split::Prefix;
                armDeadline(request.stamp);
                return;
            }
            // With a window of two or more, finish the split request and
            // append another frame in the same write to exercise both cases.
            const bool pair = tail && !opt.interval && opt.window >= 2 && opt.count >= 2;
            const size_t offset = tail ? HeaderSize / 2 : 0;
            const Header second{Kind::Request, opt.size, 2, session, pair ? measurementTick() : 0U};
            const size_t total = length + (pair ? encode(bytes + length, second) : 0);
            if (!write(client, bytes + offset, total - offset)) return;
            if (sent == confirmed && !tail) armDeadline(request.stamp);
            split = Split::None;
            tickets[sent++ % tickets.size()] = {request.stamp, false};
            if (pair) tickets[sent++ % tickets.size()] = {second.stamp, false};
            stats.tx += pair ? 2 : 1;
            stats.txBytes += total;
            if (opt.interval && sent < opt.count) {
                sendTimer.start(opt.interval);
                return;
            }
        }
    }

    void nextSession() {
        deadline.stop();
        awaitClose = false;
        if (stats.reconnects == opt.reconnect) {
            run.pass();
        } else {
            // Reopen only after the current I/O callback has unwound.
            reconnectTimer.start(1);
        }
    }

    void timeout() {
        ++stats.timeouts;
        const char* reason = awaitClose ? "peer close timeout" :
            client.getState() == ExStream::Opening ? "connect timeout" : "reply timeout";
        run.fail(reason, ETIMEDOUT);
    }

    // ExTimer aligns to millisecond boundaries and can fire early.
    void checkDeadline() {
        const uint32 left = remainingMs(expires, measurementTick());
        if (left) deadline.start(left);
        else timeout();
    }

    void armDeadline(uint64 start) {
        expires = start + uint64(opt.timeout) * 1000U;
        checkDeadline();
    }

    void receiveReply(const Header& reply, size_t bytes) {
        if (reply.session != session || reply.size != opt.size || !reply.seq || reply.seq > sent) {
            run.fail("unexpected reply");
            return;
        }
        Ticket& t = tickets[(reply.seq - 1) % tickets.size()];
        if (reply.seq <= confirmed || t.received) {
            ++stats.duplicates;
            run.fail("duplicate reply");
            return;
        }
        if (reply.seq != confirmed + 1) {
            ++stats.gaps;
            if (!datagram) {
                run.fail("out-of-order stream reply");
                return;
            }
        }
        if (reply.stamp != t.stamp) {
            run.fail("reply timestamp mismatch");
            return;
        }
        const uint64 now = measurementTick();
        const uint64 budget = uint64(opt.timeout) * 1000U;
        if (now - t.stamp >= budget) {
            timeout();
            return;
        }
        ++stats.rx;
        stats.rxBytes += bytes;
        stats.sample(now - t.stamp);
        t.received = true;
        while (confirmed < sent && tickets[confirmed % tickets.size()].received) ++confirmed;
        if (confirmed == opt.count) {
            client.close();
            if (self && !datagram) {
                awaitClose = true;
                armDeadline(measurementTick());
            } else {
                nextSession();
            }
            return;
        }
        if (confirmed < sent) armDeadline(tickets[confirmed % tickets.size()].stamp);
        else deadline.stop();
        sendRequests();
    }

    bool atLimit() const noexcept {
        return !self && opt.count && requests >= opt.count;
    }

    void drainReplies() {
        while (waiting && !run.done()) {
            const Pending& p = replies[head];
            const uint64 now = measurementTick();
            if (p.ready > now) {
                replyTimer.start(remainingMs(p.ready, now));
                return;
            }
            uint8_t bytes[MaxFrame];
            const size_t n = encode(bytes, p.header);
            if (datagram) responder.setPeer(p.to);
            if (!write(server, bytes, n)) return;
            if (!self) {
                ++stats.tx;
                stats.txBytes += n;
            }
            head = (head + 1) % replies.size();
            --waiting;
        }
        if (atLimit() && !server.pending()) run.pass();
    }

    void request(Header h, size_t bytes) {
        if (atLimit()) return;
        if (!datagram) {
            if (!peerSeq) peerSession = h.session;
            if (h.session != peerSession || h.seq != peerSeq + 1) {
                if (h.seq <= peerSeq) ++stats.duplicates;
                else ++stats.gaps;
                run.fail("invalid stream request sequence");
                return;
            }
            peerSeq = h.seq;
        }
        ++requests;
        if (!self) {
            ++stats.rx;
            stats.rxBytes += bytes;
        }
        if (opt.disconnect && peerSeq == opt.disconnect) {
            closePeer();
            if (atLimit()) run.pass();
            return;
        }
        if (!opt.skipEvery || requests % opt.skipEvery) {
            if (waiting == replies.size()) {
                ++stats.overflows;
                run.fail("reply queue full", ENOBUFS);
                return;
            }
            h.kind = Kind::Reply;
            Pending& p = replies[(head + waiting) % replies.size()];
            p.header = h;
            p.ready = measurementTick() + uint64(opt.delay) * 1000U;
            if (datagram) p.to = responder.getSender();
            ++waiting;
        }
        if (!serverBlocked && !replyTimer.isActive()) drainReplies();
    }

    void read(ExStream* stream, size_t size) {
        const bool reply = stream == &client;
        if (reply && datagram) {
            const ExSockAddr& from = initiator.getSender();
            if (from.size() != target.size() || std::memcmp(from.data(), target.data(), target.size())) {
                run.fail("unexpected datagram source");
                return;
            }
        }
        uint8_t bytes[MaxFrame];
        Header h{};
        if (size > sizeof bytes || stream->read(bytes, size) != size || !decode(bytes, size, h) ||
            !verify(bytes, size, h) || h.kind != (reply ? Kind::Reply : Kind::Request)) {
            run.fail("invalid frame data");
            return;
        }
        if (reply) receiveReply(h, size);
        else request(h, size);
    }

    uint32 onIo(ExStream* stream, const ExIoEvent* event) {
        if (run.done()) return Ex_Continue;
        switch (event->type) {
            case ExIoEvent::Opened:
                if (measurementTick() >= expires) {
                    timeout();
                    break;
                }
                if (!local) (void)outgoing.setNoDelay(true);
                if (session > 1) ++stats.reconnects;
                sendRequests();
                break;
            case ExIoEvent::Readable:
                read(stream, event->size);
                break;
            case ExIoEvent::Drained:
                if (stream == &server) {
                    serverBlocked = false;
                    drainReplies();
                } else {
                    clientBlocked = false;
                    sendRequests();
                }
                break;
            case ExIoEvent::Closed:
                if (stream == &client || (self && !awaitClose)) run.fail("peer disconnected");
                else if (stream->available() || waiting) {
                    if (!recoverPeer(*stream, 0)) run.fail("peer left unfinished frames");
                } else if (self) nextSession();
                else if (atLimit()) run.pass();
                break;
            default:
                if (event->type == ExIoEvent::Failed && recoverPeer(*stream, event->error)) break;
                run.fail("socket I/O", event->error);
                break;
        }
        return Ex_Continue;
    }

    uint32 onTimer(ExTimer* timer, ExCbInfo*) {
        if (!run.done()) {
            if (timer == &deadline) checkDeadline();
            else if (timer == &replyTimer) drainReplies();
            else if (timer == &reconnectTimer) connect();
            else sendRequests();
        }
        return Ex_Continue;
    }

public:
    explicit Network(Run& r)
        : run(r), opt(r.opt), stats(r.stats), self(opt.role == Role::Self),
          datagram(opt.test == "udp"), local(opt.test == "local"),
          server(datagram ? static_cast<ExStream&>(responder) : incoming),
          client(datagram ? static_cast<ExStream&>(initiator) : outgoing) {}

    void execute() {
#ifdef WIN32
        if (local) {
            run.skip("local sockets require Linux");
            return;
        }
#endif
        if (opt.size > MaxPayload || !opt.window || opt.window > tickets.size()) {
            run.fail("invalid network frame or window size");
            return;
        }
        if (!address()) return;
        for (auto* timer : {&sendTimer, &deadline, &replyTimer, &reconnectTimer})
            timer->init(&run.watch, this, &Network::onTimer);
        if (opt.role != Role::Client && !listen()) return;
        if (opt.role != Role::Server) {
            if (!prepare(client)) {
                run.fail("client buffers or callbacks", client.getError());
                return;
            }
            connect();
        }
        if (!run.done()) run.process();
    }
};

} // namespace

void runNetwork(Run& r) {
    Network network(r);
    network.execute();
}

} // namespace core
