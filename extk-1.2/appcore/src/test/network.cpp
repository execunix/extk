/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "testcase.h"
#include "protocol.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <vector>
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
    ExSocket outgoing;
    ExDatagram responder, initiator;
    ExStream& client;
    ExTimer sendTimer, deadline, reconnectTimer;
    std::vector<uint8_t> frameBytes;

    struct Pending {
        Header header;
        uint64 ready;
    };
    // Only the UDP responder needs an address per queued reply.
    std::vector<ExSockAddr> destinations;
    // Size the pool before measuring. All callbacks run on one watch, so only
    // the scratch frame can be shared; partial input and replies are per peer.
    struct Peer : ExSocket {
        Network* owner = nullptr;
        ExTimer replyTimer;
        Header pendingHeader{};
        std::array<Pending, StressMaxWindow> replies{};
        size_t head = 0, waiting = 0;
        uint32 session = 0, seq = 0;
        bool blocked = false, used = false;

        uint32 onReply(ExTimer*, ExCbInfo*) {
            if (!owner->run.done()) owner->drainReplies(*this);
            return Ex_Continue;
        }

        void resetSession() {
            replyTimer.stop();
            pendingHeader = {};
            head = waiting = 0;
            session = seq = 0;
            blocked = false;
        }
    };
    // Declared before the sockets so the borrowed rings outlive their users.
    std::unique_ptr<uint8[]> peerStorage;
    std::vector<Peer> peers;
    uint64 requests = 0;
    bool clientBlocked = false;

    // link() binds only the client, the UDP responder or a Peer socket.
    Peer* peerFor(ExStream* stream) {
        if (stream == &client) return nullptr;
        return datagram ? &peers.front() : static_cast<Peer*>(stream);
    }

    ExStream& serverStream(Peer& peer) {
        return datagram ? static_cast<ExStream&>(responder) : peer;
    }

    RequestWindow window;
    uint64 expires = 0;
    bool awaitClose = false;
    enum class Split { None, Prefix, Tail };
    Split split = Split::None;
    Header first{};

    bool link(ExStream& stream) {
        return stream.linkFramerDirect(this, &Network::frame) &&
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
        // Normal requests fit in MaxFrame. A console can switch to stress
        // mode at any time and consumes the header before a full-size body.
        const size_t input = opt.consoleTcp ? StressMaxPayload : 2 * MaxFrame;
        const size_t output = opt.consoleTcp ? StressMaxFrame : 2 * MaxFrame;
        if (!datagram) {
            peerStorage.reset(new (std::nothrow) uint8[peers.size() * (input + output)]);
            if (!peerStorage) {
                run.fail("server buffers", ENOMEM);
                return false;
            }
        }
        uint8* next = peerStorage.get();
        for (auto& peer : peers) {
            auto& stream = serverStream(peer);
            const bool prepared = datagram
                ? stream.prepareBuffers(ExStream::InputCapacity, ExStream::DefaultOutputCapacity)
                : stream.prepareBuffers({next, input, next + input, output});
            if (!prepared || !link(stream)) {
                run.fail("server buffers or callbacks", stream.getError());
                return false;
            }
            if (!datagram) next += input + output;
            peer.owner = this;
            peer.replyTimer.init(&run.watch, &peer, &Peer::onReply);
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
        // ExServer closes an unclaimed connection if the pool is full.
        // accept() adopts the socket into the listener's own watch and IoMux.
        if (run.done() || atLimit()) return Ex_Continue;
        for (auto& peer : peers) {
            if (peer.isOpen()) continue;
            if (!listener.accept(peer, &run.watch)) {
                if (listener.getError() != EAGAIN) run.fail("accept", listener.getError());
                break;
            }
            if (!local) (void)peer.setNoDelay(true);
            if (!self && peer.used) ++stats.reconnects;
            peer.used = true;
            peer.resetSession();
            break;
        }
        return Ex_Continue;
    }

    void connect() {
        if (run.cancelled()) return;
        if (!window.begin(opt.timeout)) return run.fail("invalid session transition");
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
        Peer* const peer = peerFor(stream);
        if (peer && peer->pendingHeader.size) {
            packet->length = peer->pendingHeader.size;
            return Ex_Continue;
        }
        if (packet->available < HeaderSize) {
            // Wait for the framer to see a real incomplete header before
            // sending its tail. Two consecutive writes could be coalesced.
            if (peer && split == Split::Prefix) {
                split = Split::Tail;
                sendTimer.start(0);
            }
            return Ex_Continue;
        }
        uint8_t bytes[HeaderSize];
        Header header{};
        const size_t size = stream->peek(bytes, sizeof bytes);
        if (!decode(bytes, size, header, run.trafficWindow ? StressMaxPayload : MaxPayload)) {
            reject(peer, "invalid frame header");
            return Ex_Continue;
        }
        // A 64 KiB body fills the input ring on its own. Consume the header
        // first and retain it across callbacks until the entire body arrives.
        if (peer && run.trafficWindow) {
            peer->pendingHeader = header;
            packet->skip = HeaderSize;
            packet->length = header.size;
            return Ex_Continue;
        }
        packet->length = HeaderSize + header.size;
        if (datagram && packet->length != packet->available) run.fail("invalid datagram length");
        return Ex_Continue;
    }

    // A bad connection must not stop a continuous TCP listener or leave
    // a delayed reply for the next occupant. Finite tests retain their verdict.
    void reject(Peer* peer, const char* why, int error = 0) {
        if (peer && !self && !datagram && !opt.count &&
            (!local || !error || error == ECONNRESET || error == ECONNABORTED ||
             error == EPIPE || error == ENOTCONN || error == EX_TIMEDOUT)) {
            ++stats.errors;
            peer->resetSession();
            peer->close();
        } else {
            run.fail(why, error);
        }
    }

    bool write(ExStream& stream, const uint8_t* data, size_t bytes) {
        // Timers, retries, and a busy send window can all race the deadline.
        if (run.cancelled()) return false;
        if (stream.write(data, bytes)) {
            stats.peakPending = std::max<uint64>(stats.peakPending, stream.pending());
            return true;
        }
        const int error = stream.getError();
        if (error == ENOBUFS && stream.pending()) {
            ++stats.overflows;
            if (&stream == &client) clientBlocked = true;
            else peerFor(&stream)->blocked = true;
            return false; // Drained resumes from the same request or reply.
        }
        reject(peerFor(&stream), "socket write", error);
        return false;
    }

    void sendRequests() {
        if (run.done() || clientBlocked || awaitClose || split == Split::Prefix || sendTimer.isActive()) return;
        while (!run.done() && window.sent() < opt.count && window.occupied() < opt.window) {
            uint8_t bytes[2 * MaxFrame];
            const bool tail = split == Split::Tail;
            const uint64 now = measurementTick();
            if (window.expired(now) || (tail && now >= expires)) return timeout();
            const Header request = tail ? first : Header{Kind::Request, opt.size, window.sent() + 1U,
                                                          window.session(), now};
            const size_t length = encode(bytes, request);
            if (self && !datagram && !window.sent() && !stats.reconnects && !tail) {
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
            const Header second{Kind::Request, opt.size, 2, window.session(), pair ? measurementTick() : 0U};
            const size_t total = length + (pair ? encode(bytes + length, second) : 0);
            if (!write(client, bytes + offset, total - offset)) return;
            if (!window.occupied() && !tail) armDeadline(request.stamp);
            split = Split::None;
            if (!window.record(request) || (pair && !window.record(second)))
                return run.fail("invalid request window");
            stats.tx += pair ? 2 : 1;
            stats.txBytes += total;
            if (opt.interval && window.sent() < opt.count) {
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
        run.fail(reason, EX_TIMEDOUT);
    }

    // The measurement clock and the watch do not have to share an epoch.
    void checkDeadline() {
        const uint64 now = measurementTick();
        if (now >= expires) timeout();
        else if (!deadline.startUs(expires - now)) run.fail("cannot schedule reply deadline");
    }

    void armDeadline(uint64 start) {
        expires = start + uint64(opt.timeout) * 1000U;
        checkDeadline();
    }

    void receiveReply(const Header& reply, size_t bytes) {
        const uint64 now = measurementTick();
        using Reply = RequestWindow::Reply;
        switch (window.acknowledge(reply, now, datagram)) {
            case Reply::Unexpected: return run.fail("unexpected reply");
            case Reply::Duplicate:
                ++stats.duplicates;
                return run.fail("duplicate reply");
            case Reply::Gap:
                ++stats.gaps;
                return run.fail("out-of-order stream reply");
            case Reply::WrongStamp: return run.fail("reply timestamp mismatch");
            case Reply::Expired: return timeout();
            case Reply::Reordered: ++stats.gaps; break;
            case Reply::Accepted: break;
        }
        client.refresh();
        ++stats.rx;
        stats.rxBytes += bytes;
        stats.sample(now - reply.stamp);
        if (window.confirmed() == opt.count) {
            client.close();
            if (self && !datagram) {
                awaitClose = true;
                armDeadline(measurementTick());
            } else {
                nextSession();
            }
            return;
        }
        if (window.occupied()) {
            expires = window.deadline();
            checkDeadline();
        } else deadline.stop();
        sendRequests();
    }

    bool atLimit() const noexcept {
        return !self && opt.count && requests >= opt.count;
    }

    void finishIfDrained() {
        if (!atLimit()) return;
        for (auto& peer : peers)
            if (peer.waiting || serverStream(peer).pending()) return;
        run.pass();
    }

    void drainReplies(Peer& peer, bool reuseBody = false) {
        auto& server = serverStream(peer);
        while (peer.waiting && !run.done()) {
            const Pending& p = peer.replies[peer.head];
            const uint64 now = measurementTick();
            if (p.ready > now) {
                if (!peer.replyTimer.startUs(p.ready - now)) run.fail("cannot schedule delayed reply");
                return;
            }
            const size_t n = HeaderSize + p.header.size;
            if (!datagram && n > server.outputCapacity() - server.pending()) {
                peer.blocked = true; // Keep only the ticket until Drained.
                return;
            }
            uint8_t* const bytes = frameBytes.data();
            if (reuseBody) {
                // The just-verified payload is also the reply's payload.
                encodeHeader(bytes, p.header);
                reuseBody = false;
            } else {
                encode(bytes, p.header, frameBytes.size() - HeaderSize);
            }
            if (datagram) responder.setPeer(destinations[peer.head]);
            // Keep each immediate TCP write within the stream's flush budget.
            const size_t prefix = n > ExStream::FlushBytes ? HeaderSize : 0;
            if (prefix && !write(server, bytes, prefix)) return;
            if (!write(server, bytes + prefix, n - prefix)) return;
            if (!self) {
                ++stats.tx;
                stats.txBytes += n;
            }
            peer.head = (peer.head + 1) % peer.replies.size();
            --peer.waiting;
        }
        finishIfDrained();
    }

    void request(Peer& peer, Header h, size_t bytes) {
        if (atLimit()) return;
        if (run.expectedSize && h.size != run.expectedSize) {
            reject(&peer, "unexpected TCP request size");
            return;
        }
        if (!datagram) {
            if (!peer.seq) peer.session = h.session;
            if (h.session != peer.session || h.seq != peer.seq + 1) {
                if (h.seq <= peer.seq) ++stats.duplicates;
                else ++stats.gaps;
                reject(&peer, "invalid stream request sequence");
                return;
            }
            peer.seq = h.seq;
        }
        ++requests;
        if (!self) {
            ++stats.rx;
            stats.rxBytes += bytes;
        }
        if (opt.disconnect && peer.seq == opt.disconnect) {
            peer.resetSession();
            peer.close();
            finishIfDrained();
            return;
        }
        if (!opt.skipEvery || requests % opt.skipEvery) {
            if (peer.waiting == peer.replies.size()) {
                ++stats.overflows;
                reject(&peer, "reply queue full", ENOBUFS);
                return;
            }
            h.kind = Kind::Reply;
            const size_t index = (peer.head + peer.waiting) % peer.replies.size();
            Pending& p = peer.replies[index];
            p.header = h;
            p.ready = measurementTick() + uint64(opt.delay) * 1000U;
            if (datagram) destinations[index] = responder.getSender();
            ++peer.waiting;
        }
        if (!peer.blocked && !peer.replyTimer.isActive())
            drainReplies(peer, run.trafficWindow && peer.waiting == 1);
    }

    void read(ExStream* stream, Peer* peer, size_t size) {
        const bool reply = !peer;
        if (reply && datagram) {
            const ExSockAddr& from = initiator.getSender();
            if (from.size() != target.size() || std::memcmp(from.data(), target.data(), target.size())) {
                run.fail("unexpected datagram source");
                return;
            }
        }
        uint8_t* const bytes = frameBytes.data();
        Header h{};
        if (peer) {
            h = peer->pendingHeader;
            peer->pendingHeader = {};
        }
        const size_t offset = h.size ? HeaderSize : 0;
        const size_t length = size + offset;
        if (size > frameBytes.size() - offset || stream->read(bytes + offset, size) != size ||
            (!offset && !decode(bytes, size, h)) ||
            !verify(bytes, length, h, run.trafficWindow ? StressMaxPayload : MaxPayload) ||
            h.kind != (reply ? Kind::Reply : Kind::Request)) {
            reject(peer, "invalid frame data");
            return;
        }
        if (reply) receiveReply(h, length);
        else request(*peer, h, length);
    }

    uint32 onIo(ExStream* stream, const ExIoEvent* event) {
        if (run.done()) return Ex_Continue;
        Peer* const peer = peerFor(stream);
        switch (event->type) {
            case ExIoEvent::Opened:
                if (measurementTick() >= expires) {
                    timeout();
                    break;
                }
                if (!local) (void)outgoing.setNoDelay(true);
                if (window.session() > 1) ++stats.reconnects;
                sendRequests();
                break;
            case ExIoEvent::Readable:
                read(stream, peer, event->size);
                break;
            case ExIoEvent::Drained:
                if (peer) {
                    peer->blocked = false;
                    drainReplies(*peer);
                } else {
                    clientBlocked = false;
                    sendRequests();
                }
                break;
            case ExIoEvent::Closed:
                if (!peer || (self && !awaitClose)) run.fail("peer disconnected");
                else if (stream->available() || peer->pendingHeader.size || peer->waiting)
                    reject(peer, "peer left unfinished frames");
                else if (self) nextSession();
                else finishIfDrained();
                break;
            default:
                reject(peer, "socket I/O", event->error);
                break;
        }
        return Ex_Continue;
    }

    uint32 onTimer(ExTimer* timer, ExCbInfo*) {
        if (!run.cancelled()) {
            if (timer == &deadline) checkDeadline();
            else if (timer == &reconnectTimer) connect();
            else sendRequests();
        }
        return Ex_Continue;
    }

public:
    explicit Network(Run& r)
        : run(r), opt(r.opt), stats(r.stats), self(opt.role == Role::Self),
          datagram(opt.test == "udp"), local(opt.test == "local"),
          client(datagram ? static_cast<ExStream&>(initiator) : outgoing),
          frameBytes(opt.consoleTcp ? StressMaxFrame : MaxFrame),
          destinations(datagram && opt.role != Role::Client ? StressMaxWindow : 0),
          peers(opt.role == Role::Client ? 0 :
                opt.role == Role::Server && opt.test == "tcp" ? WatchNet::MaxTcpPeers : 1) {}

    void execute() {
#ifdef WIN32
        if (local) {
            run.skip("local sockets require Linux");
            return;
        }
#endif
        if (opt.size > MaxPayload || !opt.window || opt.window > StressMaxWindow) {
            run.fail("invalid network frame or window size");
            return;
        }
        if (!address()) return;
        for (auto* timer : {&sendTimer, &deadline, &reconnectTimer})
            timer->init(&run.watch, this, &Network::onTimer);
        if (opt.role != Role::Client && !listen()) return;
        if (opt.role != Role::Server) {
            if (!client.prepareBuffers(ExStream::InputCapacity, ExStream::DefaultOutputCapacity) ||
                !link(client)) {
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
