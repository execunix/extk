/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <extk2.h>
#include <algorithm>
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <string>
#include <vector>

#ifdef __linux__
#include <fcntl.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

// Drive the real iomux without a watch thread.
struct TestWatch final : ExWatch {
    TestWatch() : ExWatch("stream-test") {
        iomuxmap.init(32);
        const bool ready = evWake.init(); // starting a timer wakes the watch
        assert(ready);
        (void)ready;
    }
    void poll() {
        enter();
        iomuxmap.invoke(1000); // at most 1 ms
        tickCount = ExGetTickCount();
        (void)timerset.invoke(tickCount);
        leave();
    }
    template <typename Done>
    bool until(Done done, int rounds = 500) {
        for (int i = 0; i < rounds && !done(); ++i) {
            poll();
        }
        return done();
    }
};

struct Recorder {
    ExLife life;
    std::vector<uint32> events;
    std::vector<int32> errors;
    std::string data;
    bool readOnEvent = true;
    uint32 result = Ex_Continue;

    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onStream(ExStream* stream, ExIoEvent* event) {
        events.push_back(event->type);
        errors.push_back(event->error);
        if (event->type == ExIoEvent::Readable && readOnEvent) {
            data += stream->readAll();
        }
        return result;
    }
    int count(uint32 type) const {
        return static_cast<int>(std::count(events.begin(), events.end(), type));
    }
    bool saw(uint32 type) const { return count(type) != 0; }
    bool sawWith(uint32 type, int32 error) const {
        for (size_t i = 0; i < events.size(); ++i) {
            if (events[i] == type && errors[i] == error) {
                return true;
            }
        }
        return false;
    }
    bool failedWith(int32 error) const { return sawWith(ExIoEvent::Failed, error); }
};

void makePipe(TestWatch& watch, ExStream& reader, ExStream& writer) {
    int fds[2];
    assert(pipe2(fds, O_CLOEXEC) == 0);
    assert(reader.adopt(&watch, fds[0], ExStream::ReadOnly));
    assert(writer.adopt(&watch, fds[1], ExStream::WriteOnly));
}

void testPipe() {
    TestWatch watch;
    ExStream reader, writer;
    makePipe(watch, reader, writer);
    Recorder recorder;
    const ExLink link = reader.link(&recorder, &Recorder::onStream);
    assert(link.linked() && reader.getState() == ExStream::Open);

    assert(writer.write("hello") && writer.pending() == 0U);
    assert(watch.until([&] { return recorder.data == "hello"; }));
    assert(!reader.write("x") && reader.getError() == EBADF);

    // The writer's EOF closes the reader and keeps unread input.
    recorder.readOnEvent = false;
    assert(writer.write("tail"));
    writer.close();
    assert(!writer.write("x") && writer.getError() == ENOTCONN);
    assert(watch.until([&] { return recorder.saw(ExIoEvent::Closed); }));
    assert(!reader.isOpen() && reader.getState() == ExStream::Idle);
    assert(reader.readAll() == "tail");

    // A receiver returning Ex_Remove unlinks itself.
    ExStream r2, w2;
    makePipe(watch, r2, w2);
    Recorder once;
    once.result = Ex_Remove;
    const ExLink onceLink = r2.link(&once, &Recorder::onStream);
    assert(w2.write("a"));
    assert(watch.until([&] { return once.count(ExIoEvent::Readable) == 1; }));
    assert(!onceLink.linked());
    assert(w2.write("b"));
    watch.poll();
    assert(once.count(ExIoEvent::Readable) == 1 && r2.readAll() == "b");
}

void testReceiverLifetime() {
    TestWatch watch;
    ExStream reader, writer;
    makePipe(watch, reader, writer);
    ExLink link;
    {
        Recorder temporary;
        link = reader.link(&temporary, &Recorder::onStream);
        assert(link.linked());
    }
    assert(!link.linked());
    assert(writer.write("x"));
    assert(watch.until([&] { return reader.available() == 1U; }));

    // A new link replaces the previous one; unlink() detaches it.
    Recorder first, second;
    const ExLink a = reader.link(&first, &Recorder::onStream);
    const ExLink b = reader.link(&second, &Recorder::onStream);
    assert(!a.linked() && b.linked());
    assert(b.unlink() && !b.linked());
}

struct Destroyer {
    ExLife life;
    bool destroyed = false;
    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onStream(ExStream* stream, ExIoEvent*) {
        delete stream;
        destroyed = true;
        return Ex_Continue;
    }
};

void testDestroyInCallback() {
    TestWatch watch;
    auto* reader = new ExStream;
    ExStream writer;
    makePipe(watch, *reader, writer);
    Destroyer destroyer;
    reader->link(&destroyer, &Destroyer::onStream);
    Recorder writerEvents;
    writer.link(&writerEvents, &Recorder::onStream);
    assert(writer.write("x"));
    assert(watch.until([&] { return destroyer.destroyed; }));
    // The descriptor left the watch with the stream, and the idle writer
    // learns that its reader went away.
    assert(watch.until([&] { return writerEvents.failedWith(EPIPE); }));
    assert(!writer.isOpen());
}

void testReopenOnEof() {
    struct Receiver {
        int next;
        int calls = 0;
        uint32 receive(ExStream* stream, ExIoEvent* event) {
            assert(event->type == ExIoEvent::Readable);
            if (++calls == 1) {
                assert(stream->readAll() == "old");
                const int fd = stream->getHandle();
                stream->close();
                // Force reuse of the descriptor while the old EOF is pending.
                assert(dup2(next, fd) == fd && close(next) == 0);
                assert(stream->adopt(stream->getWatch(), fd, ExStream::ReadOnly));
            } else {
                assert(stream->readAll() == "new");
            }
            return Ex_Continue;
        }
    };
    TestWatch watch;
    ExStream reader, writer;
    makePipe(watch, reader, writer);
    int next[2];
    assert(pipe(next) == 0);
    Receiver receiver{next[0]};
    assert(reader.linkDirect(&receiver, &Receiver::receive));
    assert(writer.write("old"));
    writer.close();
    assert(watch.until([&] { return receiver.calls == 1; }));
    assert(reader.isOpen() && write(next[1], "new", 3) == 3);
    assert(watch.until([&] { return receiver.calls == 2; }));
    close(next[1]);
}

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
void testPacketExceptions() {
    struct Interrupted {};
    struct Receiver {
        bool failFramer;
        uint32 frame(ExStream* stream, ExIoPacket* packet) {
            if (failFramer) {
                stream->close();
                throw Interrupted{};
            }
            packet->length = 2;
            return Ex_Continue;
        }
        uint32 receive(ExStream* stream, ExIoEvent*) {
            assert(stream->skip(1) == 1);
            throw Interrupted{};
        }
    };
    struct Reader : ExStream {
        using ExStream::onReady;
    };
    TestWatch watch;
    for (bool failFramer : {false, true}) {
        Reader reader;
        ExStream writer;
        makePipe(watch, reader, writer);
        Receiver receiver{failFramer};
        assert(reader.linkFramerDirect(&receiver, &Receiver::frame));
        assert(reader.linkDirect(&receiver, &Receiver::receive));
        assert(writer.write("abc"));
        try {
            reader.onReady(EPOLLIN);
            assert(false);
        } catch (const Interrupted&) {
            assert(reader.isOpen() != failFramer);
            reader.close();
            assert(reader.readAll() == (failFramer ? "abc" : "c"));
            assert(reader.prepareBuffers(16, 16));
        }
    }
}
#endif

void testBackpressure() {
    TestWatch watch;
    int sv[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sv) == 0);
    const int small = 4096;
    assert(setsockopt(sv[0], SOL_SOCKET, SO_SNDBUF, &small, sizeof(small)) == 0);
    assert(setsockopt(sv[1], SOL_SOCKET, SO_RCVBUF, &small, sizeof(small)) == 0);
    ExSocket sender, receiver;
    assert(sender.adopt(&watch, sv[0]) && receiver.adopt(&watch, sv[1]));
    sender.setBufferLimits(4096U, 256U * 1024U);
    receiver.setBufferLimits(16U * 1024U, 4096U);
    Recorder out, in;
    sender.link(&out, &Recorder::onStream);
    receiver.link(&in, &Recorder::onStream);

    std::string blob(200U * 1024U, '\0');
    for (size_t i = 0; i < blob.size(); ++i) {
        blob[i] = static_cast<char>('a' + i % 26U);
    }
    in.readOnEvent = false;
    assert(sender.write(blob) && sender.pending() != 0U);
    assert(!sender.write(std::string(100U * 1024U, 'x')) && sender.getError() == ENOBUFS);
    // A full input buffer stops reading, so the sender keeps its queue.
    for (int i = 0; i < 20; ++i) {
        watch.poll();
    }
    assert(receiver.available() == 16U * 1024U && sender.pending() != 0U);
    assert(!out.saw(ExIoEvent::Drained));

    in.readOnEvent = true;
    in.data = receiver.readAll();
    assert(watch.until([&] {
        return in.data.size() == blob.size() && out.saw(ExIoEvent::Drained);
    }, 5000));
    assert(in.data == blob && sender.pending() == 0U);

    // flushAndClose() writes the queue first, then reports Closed.
    in.readOnEvent = false;
    in.data.clear();
    (void)receiver.readAll();
    assert(sender.write(std::string(64U * 1024U, 'z')) && sender.pending() != 0U);
    sender.flushAndClose();
    assert(sender.getState() == ExStream::Closing && !sender.write("late"));
    in.readOnEvent = true;
    assert(watch.until([&] {
        return out.saw(ExIoEvent::Closed) && in.saw(ExIoEvent::Closed);
    }, 5000));
    assert(in.data == std::string(64U * 1024U, 'z'));
}

struct Acceptor {
    ExLife life;
    ExSocket* peer = nullptr;
    Recorder* recorder = nullptr;
    int accepted = 0;
    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onServer(ExServer* server, ExIoEvent* event) {
        if (event->type == ExIoEvent::Readable && server->accept(*peer)) {
            peer->link(recorder, &Recorder::onStream);
            ++accepted;
        }
        return Ex_Continue;
    }
};

struct Ignorer {
    ExLife life;
    int calls = 0;
    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onServer(ExServer*, ExIoEvent*) {
        ++calls;
        return Ex_Continue;
    }
};

void testTcp() {
    TestWatch watch;
    ExServer server;
    assert(server.listen(&watch, ExSockAddr::loopback(0)));
    const ExSockAddr where = server.localAddress();
    assert(where.getFamily() == ExSockAddr::IPv4 && where.getPort() != 0U);

    ExSocket client, peer;
    Recorder clientEvents, peerEvents;
    Acceptor acceptor;
    acceptor.peer = &peer;
    acceptor.recorder = &peerEvents;
    server.link(&acceptor, &Acceptor::onServer);
    client.link(&clientEvents, &Recorder::onStream);

    assert(client.connect(&watch, where) && client.getState() == ExStream::Opening);
    assert(client.write("ping")); // queued until Opened
    assert(watch.until([&] {
        return clientEvents.saw(ExIoEvent::Opened) && peerEvents.data == "ping";
    }));
    assert(acceptor.accepted == 1 && client.getState() == ExStream::Open);
    assert(client.peerAddress().getPort() == where.getPort());
    assert(client.localAddress().toString().rfind("127.0.0.1:", 0) == 0);
    assert(client.setNoDelay(true) && client.setKeepAlive(true));

    assert(peer.write("pong"));
    assert(watch.until([&] { return clientEvents.data == "pong"; }));

    peer.close();
    assert(watch.until([&] { return clientEvents.saw(ExIoEvent::Closed); }));
    assert(!client.isOpen());

    // An unclaimed connection is rejected instead of waking the watch forever.
    Ignorer ignorer;
    server.link(&ignorer, &Ignorer::onServer);
    ExSocket orphan;
    Recorder orphanEvents;
    orphan.link(&orphanEvents, &Recorder::onStream);
    assert(orphan.connect(&watch, where));
    assert(watch.until([&] {
        return orphanEvents.saw(ExIoEvent::Closed) || orphanEvents.saw(ExIoEvent::Failed);
    }));
    assert(ignorer.calls >= 1);
}

void testConnectRefused() {
    TestWatch watch;
    ExServer probe;
    assert(probe.listen(&watch, ExSockAddr::loopback(0)));
    const uint16 port = probe.localAddress().getPort();
    probe.close();

    ExSocket socket;
    Recorder events;
    socket.link(&events, &Recorder::onStream);
    if (socket.connect(&watch, ExSockAddr::loopback(port))) {
        assert(watch.until([&] { return events.failedWith(ECONNREFUSED); }));
        assert(socket.getError() == ECONNREFUSED);
    } else {
        assert(socket.getError() == ECONNREFUSED);
    }
    assert(!socket.isOpen() && !events.saw(ExIoEvent::Opened));
}

// Frames of 0x02, a length byte, the payload and 0x03. Bytes before 0x02
// are noise and skipped.
struct Framer {
    ExLife life;
    int calls = 0;
    bool whole = false; // one packet per datagram
    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onFrame(ExStream* stream, ExIoPacket* packet) {
        ++calls;
        if (whole) {
            packet->length = packet->available;
            return Ex_Continue;
        }
        uint8 head[2];
        size_t skip = 0;
        while (stream->peek(head, 1U, skip) == 1U && head[0] != 0x02U) {
            ++skip;
        }
        packet->skip = skip;
        if (stream->peek(head, 2U, skip) == 2U) {
            packet->length = head[1] + 3U;
        }
        return Ex_Continue;
    }
};

std::string frame(const std::string& payload) {
    return std::string("\x02", 1U) + static_cast<char>(payload.size()) + payload + "\x03";
}

struct PacketLog {
    ExLife life;
    std::vector<std::string> packets;
    std::vector<size_t> sizes;
    std::vector<std::pair<int32, size_t>> drops; // Dropped: reason and size
    size_t take = static_cast<size_t>(-1); // bytes read per packet
    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onStream(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Dropped) {
            drops.emplace_back(event->error, event->size);
        }
        if (event->type == ExIoEvent::Readable) {
            sizes.push_back(event->size);
            assert(stream->available() == event->size);
            std::string data(std::min(take, event->size), '\0');
            if (!data.empty()) {
                assert(stream->read(&data[0], data.size()) == data.size());
            }
            packets.push_back(data);
        }
        return Ex_Continue;
    }
};

// A framer turns a byte stream into packets.
void testFramer() {
    TestWatch watch;
    ExStream reader, writer;
    makePipe(watch, reader, writer);
    Framer framer;
    PacketLog log;
    reader.linkFramer(&framer, &Framer::onFrame);
    reader.link(&log, &PacketLog::onStream);

    // Noise, a packet split over two writes, then two packets at once.
    const std::string a = frame("abc"), b = frame(""), c = frame("xy");
    assert(writer.write("zz" + a.substr(0, 2U)));
    assert(watch.until([&] { return framer.calls != 0; }));
    assert(log.packets.empty() && reader.available() == 2U); // noise skipped
    assert(writer.write(a.substr(2U) + b + c));
    assert(watch.until([&] { return log.packets.size() == 3U; }));
    assert(log.packets[0] == a && log.packets[1] == b && log.packets[2] == c);
    assert(log.sizes[0] == 6U && reader.available() == 0U);

    // What the receiver leaves of a packet is discarded; read() stops at its end.
    log.packets.clear();
    log.take = 2U;
    assert(writer.write(frame("12345") + frame("6")));
    assert(watch.until([&] { return log.packets.size() == 2U; }));
    assert(log.packets[0] == "\x02\x05" && log.packets[1] == std::string("\x02\x01", 2U));
    assert(reader.available() == 0U);
    log.take = static_cast<size_t>(-1);

    // A packet longer than the input limit can never complete: it is dropped
    // and reported with what was buffered. The rest is noise to the framer.
    reader.setBufferLimits(8U, 1024U);
    log.packets.clear();
    assert(writer.write(frame("0123456789")));
    assert(watch.until([&] { return !log.drops.empty(); }));
    assert(reader.getError() == EMSGSIZE && log.drops[0].first == EMSGSIZE);
    assert(log.drops[0].second != 0U && log.drops[0].second <= 8U);
    assert(writer.write(frame("ok")));
    assert(watch.until([&] { return log.packets.size() == 1U; }));
    assert(log.packets[0] == frame("ok") && log.drops.size() == 1U);

    // Unlinking the framer returns to plain byte delivery.
    ExLink none = reader.linkFramer(&framer, &Framer::onFrame);
    assert(none.unlink());
    Recorder bytes;
    reader.link(&bytes, &Recorder::onStream);
    assert(writer.write("raw"));
    assert(watch.until([&] { return bytes.data == "raw"; }));
}

struct DatagramReader {
    ExLife life;
    std::string data;
    ExSockAddr from;
    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onDatagram(ExDatagram* socket, ExIoEvent*) {
        char buffer[64];
        const int64 n = socket->receiveFrom(buffer, sizeof(buffer), &from);
        if (n > 0) {
            data.assign(buffer, static_cast<size_t>(n));
        }
        return Ex_Continue;
    }
};

void testDatagram() {
    TestWatch watch;
    ExDatagram a, b;
    assert(a.open(&watch, ExSockAddr::loopback(0)) && b.open(&watch, ExSockAddr::loopback(0)));
    Framer framer;
    framer.whole = true;
    DatagramReader reader;
    b.linkFramer(&framer, &Framer::onFrame);
    const ExLink link = b.link(&reader, &DatagramReader::onDatagram);
    assert(a.sendTo("hi", 2U, b.localAddress()) == 2);
    assert(watch.until([&] { return reader.data == "hi"; }));
    assert(reader.from.getPort() == a.localAddress().getPort());
    char buffer[8];
    assert(b.receiveFrom(buffer, sizeof(buffer)) == -1 && b.getError() == EAGAIN);

    // Without a receiver the packet is discarded; nothing is kept.
    assert(link.unlink());
    const int before = framer.calls;
    assert(a.sendTo("gone", 4U, b.localAddress()) == 4);
    assert(watch.until([&] { return framer.calls != before; }));
    assert(b.available() == 0U);

    // Without a framer the datagram is dropped as well (with an assertion log).
    ExDatagram c;
    assert(c.open(&watch, ExSockAddr::loopback(0)));
    Recorder events;
    c.link(&events, &Recorder::onStream);
    assert(a.sendTo("drop", 4U, c.localAddress()) == 4);
    for (int i = 0; i < 10; ++i) {
        watch.poll();
    }
    assert(!events.saw(ExIoEvent::Readable) && c.available() == 0U && c.isOpen());
    assert(events.sawWith(ExIoEvent::Dropped, ENOMSG) && events.count(ExIoEvent::Dropped) == 1);
}

// The framer and receiver of a byte stream serve a datagram socket too.
void testDatagramStream() {
    TestWatch watch;
    ExDatagram a, b;
    assert(a.open(&watch, ExSockAddr::loopback(0)) && b.open(&watch, ExSockAddr::loopback(0)));
    assert(a.isPacket() && !ExSocket().isPacket());

    ExStream& sender = a;
    assert(!sender.write("x") && a.getError() == EDESTADDRREQ && a.isOpen());
    a.setPeer(b.localAddress());
    b.setPeer(a.localAddress());
    Framer framer;
    PacketLog log;
    b.linkFramer(&framer, &Framer::onFrame);
    b.link(&log, &PacketLog::onStream);

    // One datagram carrying two packets and noise; one packet per datagram.
    assert(sender.write("#" + frame("ab") + frame("c")) && sender.pending() == 0U);
    assert(sender.write(frame("ping")));
    assert(watch.until([&] { return log.packets.size() == 3U; }));
    assert(log.packets[0] == frame("ab") && log.packets[1] == frame("c"));
    assert(log.packets[2] == frame("ping") && b.getSender().getPort() == a.localAddress().getPort());

    // A packet longer than its datagram is dropped with EMSGSIZE, and the
    // rest the framer cannot frame with EBADMSG.
    log.packets.clear();
    assert(sender.write(frame("ok") + std::string("\x02\x09", 2U)));
    assert(watch.until([&] { return log.packets.size() == 1U && log.drops.size() == 1U; }));
    assert(log.drops[0] == std::make_pair(int32(EMSGSIZE), size_t(2U)));
    assert(sender.write(std::string("\x02\x09xx", 4U)));
    assert(watch.until([&] { return log.drops.size() == 2U; }));
    assert(log.drops[1] == std::make_pair(int32(EMSGSIZE), size_t(4U)));
    assert(sender.write(frame("x") + "\x02"));
    assert(watch.until([&] { return log.drops.size() == 3U; }));
    assert(log.drops[2] == std::make_pair(int32(EBADMSG), size_t(1U)) && log.packets.size() == 2U);
    assert(b.getError() == EBADMSG);
    assert(sender.write(frame("next")));
    assert(watch.until([&] { return log.packets.size() == 3U; }));
    assert(log.packets[2] == frame("next") && b.available() == 0U);

    // The reply goes to the peer of b through the same interface.
    ExStream& replier = b;
    Framer whole;
    whole.whole = true;
    Recorder replies;
    a.linkFramer(&whole, &Framer::onFrame);
    a.link(&replies, &Recorder::onStream);
    assert(replier.write("pong"));
    assert(watch.until([&] { return replies.data == "pong"; }));

    // A datagram the OS refuses is dropped; the socket stays open.
    const std::string huge(70000U, 'x');
    assert(!sender.write(huge) && a.getError() == EMSGSIZE && a.isOpen());
    sender.flushAndClose();
    assert(!a.isOpen());
}

// A queued datagram the OS refuses later is reported with Dropped.
void testDatagramDropped() {
    TestWatch watch;
    const std::string base = "/tmp/extk-dgram-" + std::to_string(getpid());
    const std::string to = base + ".rx", from = base + ".tx";
    (void)unlink(to.c_str());
    (void)unlink(from.c_str());
    auto* receiver = new ExDatagram;
    ExDatagram sender;
    assert(receiver->open(&watch, ExSockAddr::local(to.c_str())));
    assert(sender.open(&watch, ExSockAddr::local(from.c_str())));
    sender.setPeer(ExSockAddr::local(to.c_str()));
    PacketLog log;
    sender.link(&log, &PacketLog::onStream);
    // The receiver never reads, so its queue fills and writes start queuing.
    int sent = 0;
    while (sender.pending() == 0U && sent < 100000) {
        assert(sender.write("d"));
        ++sent;
    }
    if (sender.pending() == 0U) {
        std::puts("stream: datagram queue never filled, drop test skipped");
    } else {
        delete receiver; // later sends find no socket at the path
        receiver = nullptr;
        (void)unlink(to.c_str());
        assert(watch.until([&] { return sender.pending() == 0U; }, 5000));
        assert(!log.drops.empty() && log.drops[0].second == 1U && sender.isOpen());
        assert(log.drops[0].first == ECONNREFUSED || log.drops[0].first == ENOENT);
    }
    delete receiver;
    sender.close();
    (void)unlink(to.c_str());
    (void)unlink(from.c_str());
}

// A framer only peeks: taking input fails with EBUSY, and close() waits
// until the framer returns.
struct RudeFramer {
    ExLife life;
    bool closeIt = false;
    size_t taken = 0U;
    int32 error = 0;
    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onFrame(ExStream* stream, ExIoPacket* packet) {
        char c;
        taken += stream->read(&c, 1U) + stream->skip(1U) + stream->readAll().size();
        error = stream->getError();
        if (closeIt) {
            stream->close();
            assert(stream->isOpen()); // not yet
        }
        packet->length = packet->available;
        return Ex_Continue;
    }
};

void testFramerGuard() {
    TestWatch watch;
    ExStream reader, writer;
    makePipe(watch, reader, writer);
    RudeFramer framer;
    PacketLog log;
    reader.linkFramer(&framer, &RudeFramer::onFrame);
    reader.link(&log, &PacketLog::onStream);
    assert(writer.write("abc"));
    assert(watch.until([&] { return log.packets.size() == 1U; }));
    assert(log.packets[0] == "abc" && framer.taken == 0U && framer.error == EBUSY);

    framer.closeIt = true;
    assert(writer.write("def"));
    assert(watch.until([&] { return !reader.isOpen(); }));
    assert(log.packets.size() == 1U); // nothing delivered after close()
    // The reader can be opened again; the framer guard was reset.
    framer.closeIt = false;
    ExStream writer2;
    makePipe(watch, reader, writer2);
    assert(writer2.write("ghi"));
    assert(watch.until([&] { return log.packets.size() == 2U; }));
    assert(log.packets[1] == "ghi");
}

bool isFifo(const std::string& path) {
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISFIFO(info.st_mode);
}

void testFifo() {
    TestWatch watch;
    const std::string name = "extk-fifo-" + std::to_string(getpid());
    const std::string file = "/tmp/" + name;
    (void)unlink(file.c_str());
    assert(ExIoFifo::path(name.c_str()) == file);
    assert(ExIoFifo::path("/run/x.fifo") == "/run/x.fifo" && ExIoFifo::path("").empty());

    ExIoFifo early;
    assert(!early.open(&watch, name.c_str()) && early.getError() == ENOENT);

    // The server end reads; writers come and go without closing it.
    ExIoFifo server;
    assert(server.create(&watch, name.c_str()) && isFifo(file) && server.getPath() == file);
    Recorder events;
    server.link(&events, &Recorder::onStream);
    {
        ExIoFifo client;
        assert(client.open(&watch, name.c_str()) && client.write("one"));
        assert(watch.until([&] { return events.data == "one"; }));
    }
    for (int i = 0; i < 20; ++i) {
        watch.poll();
    }
    assert(server.isOpen() && !events.saw(ExIoEvent::Closed));
    {
        ExIoFifo client;
        assert(client.open(&watch, name.c_str()) && client.write("two"));
        assert(watch.until([&] { return events.data == "onetwo"; }));
    }
    // Closing the creating end removes the file.
    server.close();
    assert(!isFifo(file) && access(file.c_str(), F_OK) != 0);

    // A writing server end can write before a reader arrives.
    ExIoFifo source;
    assert(source.create(&watch, name.c_str(), ExStream::WriteOnly) && source.write("early"));
    ExIoFifo sink;
    Recorder got;
    assert(sink.open(&watch, name.c_str(), ExStream::ReadOnly));
    sink.link(&got, &Recorder::onStream);
    assert(watch.until([&] { return got.data == "early"; }));
    sink.close();

    // Writing to a FIFO nobody reads fails at once; another file is refused.
    const std::string lone = file + ".lone";
    (void)unlink(lone.c_str());
    assert(mkfifo(lone.c_str(), 0600) == 0);
    ExIoFifo writerOnly;
    assert(!writerOnly.open(&watch, lone.c_str()) && writerOnly.getError() == ENXIO);
    (void)unlink(lone.c_str());
    const int plain = ::open(lone.c_str(), O_CREAT | O_WRONLY | O_CLOEXEC, 0600);
    assert(plain >= 0);
    (void)::close(plain);
    ExIoFifo refused;
    assert(!refused.create(&watch, lone.c_str()) && refused.getError() == EEXIST);
    (void)unlink(lone.c_str());
    source.close();
    assert(access(file.c_str(), F_OK) != 0);
}

void testAddresses() {
    const ExSockAddr v6 = ExSockAddr::parse("::1", 80);
    assert(v6.getFamily() == ExSockAddr::IPv6 && v6.toString() == "[::1]:80");
    assert(ExSockAddr::parse("10.0.0.1", 8080).toString() == "10.0.0.1:8080");
    assert(!ExSockAddr::parse("1.2.3", 1).isValid() && !ExSockAddr::parse(nullptr, 1).isValid());
    assert(ExSockAddr::resolve("127.0.0.1", 7).toString() == "127.0.0.1:7");
    const ExSockAddr path = ExSockAddr::local("/tmp/extk.sock");
    assert(path.getFamily() == ExSockAddr::Local && path.toString() == "unix:/tmp/extk.sock");
    assert(path.getPort() == 0U && !ExSockAddr().isValid());
}

void testSerial() {
    const int master = posix_openpt(O_RDWR | O_NOCTTY);
    if (master < 0 || grantpt(master) != 0 || unlockpt(master) != 0) {
        std::puts("stream: no pty, serial test skipped");
        if (master >= 0) {
            ::close(master);
        }
        return;
    }
    TestWatch watch;
    ExSerial serial;
    ExSerialConfig config;
    config.baud = 9600U;
    assert(serial.open(&watch, ptsname(master), config));
    Recorder events;
    serial.link(&events, &Recorder::onStream);

    assert(write(master, "AT\r", 3) == 3); // raw mode keeps CR
    assert(watch.until([&] { return events.data == "AT\r"; }));
    assert(serial.write("OK"));
    char reply[2];
    assert(read(master, reply, sizeof(reply)) == 2 && reply[0] == 'O' && reply[1] == 'K');

    config.dataBits = 9U;
    assert(!serial.configure(config) && serial.getError() == EINVAL);
    config.dataBits = 7U;
    config.parity = 'e';
    config.stopBits = 2U;
    assert(serial.configure(config));

    ::close(master);
    assert(watch.until([&] { return !serial.isOpen(); }));
    assert(events.saw(ExIoEvent::Closed) || events.saw(ExIoEvent::Failed));
}

} // namespace

// Swaps both procedures and keeps the buffering of ExStream.
struct CountingStream final : ExStream {
    int ioCalls = 0;
    int idleCalls = 0;
    CountingStream() {
        setIoProc(&CountingStream::onCount);
        setWaitProc(&CountingStream::onIdle);
    }
    uint32 onCount(uint32 events) {
        ++ioCalls;
        return onIo(events);
    }
    uint32 onIdle() {
        ++idleCalls; // replaces Timeout
        return Ex_Continue;
    }
};

struct TimeoutKiller {
    ExLife life;
    bool destroyed = false;
    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onStream(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Timeout) {
            delete stream;
            destroyed = true;
        }
        return Ex_Continue;
    }
};

void testWaitTimeout() {
    TestWatch watch;
    ExStream reader, writer;
    reader.setWaitTimeout(60U); // kept until the stream opens
    makePipe(watch, reader, writer);
    assert(reader.getWaitTimeout() == 60U && writer.getWaitTimeout() == 0U);
    Recorder events;
    reader.link(&events, &Recorder::onStream);

    // Idle: Timeout repeats.
    assert(watch.until([&] { return events.count(ExIoEvent::Timeout) >= 2; }, 5000));

    // Data moving restarts the count on both ends: steady input every few
    // milliseconds keeps Timeout away, with a wide margin for slow machines.
    events.events.clear();
    Recorder writerEvents;
    writer.link(&writerEvents, &Recorder::onStream);
    writer.setWaitTimeout(60U);
    const uint64 start = ExGetTickCount();
    int sent = 0;
    while (ExGetTickCount() - start < 400000U) {
        if (writer.write("t")) {
            ++sent;
        }
        for (int i = 0; i < 4; ++i) {
            watch.poll();
        }
    }
    assert(sent > 10 && events.saw(ExIoEvent::Readable));
    assert(!events.saw(ExIoEvent::Timeout) && !writerEvents.saw(ExIoEvent::Timeout));
    assert(watch.until([&] { return events.saw(ExIoEvent::Timeout); }, 5000));
    assert(watch.until([&] { return writerEvents.saw(ExIoEvent::Timeout); }, 5000));
    writer.setWaitTimeout(0U);

    // While idle, Timeout repeats once per period: the deadline timer neither
    // stops nor fires twice.
    reader.setWaitTimeout(30U);
    events.events.clear();
    const uint64 period = ExGetTickCount();
    while (ExGetTickCount() - period < 330000U) {
        watch.poll();
    }
    const int timeouts = events.count(ExIoEvent::Timeout);
    assert(timeouts >= 3 && timeouts <= 12);

    // 0 turns it off.
    reader.setWaitTimeout(0U);
    events.events.clear();
    const uint64 quiet = ExGetTickCount();
    while (ExGetTickCount() - quiet < 120000U) {
        watch.poll();
    }
    assert(!events.saw(ExIoEvent::Timeout));

    // Input the receiver leaves in a full buffer moves nothing: the peer
    // keeps writing, yet Timeout comes.
    ExStream stalled, feeder;
    makePipe(watch, stalled, feeder);
    stalled.setBufferLimits(16U, 1024U);
    Recorder slow;
    slow.readOnEvent = false;
    stalled.link(&slow, &Recorder::onStream);
    stalled.setWaitTimeout(40U);
    assert(watch.until([&] {
        (void)feeder.write(std::string(64U, 's'));
        return slow.saw(ExIoEvent::Timeout);
    }, 5000));
    assert(stalled.available() == 16U && stalled.isOpen());

    // A receiver may destroy the stream on Timeout.
    auto* doomed = new ExStream;
    ExStream peer;
    makePipe(watch, *doomed, peer);
    TimeoutKiller killer;
    doomed->link(&killer, &TimeoutKiller::onStream);
    doomed->setWaitTimeout(10U);
    assert(watch.until([&] { return killer.destroyed; }, 5000));
    for (int i = 0; i < 30; ++i) {
        watch.poll(); // its timer and descriptor are gone
    }
}

void testSwappedProcs() {
    TestWatch watch;
    CountingStream reader;
    ExStream writer;
    makePipe(watch, reader, writer);
    Recorder events;
    reader.link(&events, &Recorder::onStream);
    reader.setWaitTimeout(10U);
    assert(writer.write("swap"));
    assert(watch.until([&] { return events.data == "swap"; }));
    assert(reader.ioCalls >= 1);
    assert(watch.until([&] { return reader.idleCalls >= 1; }, 5000));
    assert(!events.saw(ExIoEvent::Timeout));
    writer.close();
    assert(watch.until([&] { return events.saw(ExIoEvent::Closed); }));
    const int idle = reader.idleCalls;
    for (int i = 0; i < 40; ++i) {
        watch.poll();
    }
    assert(reader.idleCalls == idle); // no wait procedure without a handle
}

void testStream() {
    testPipe();
    testReceiverLifetime();
    testDestroyInCallback();
    testReopenOnEof();
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    testPacketExceptions();
#endif
    testBackpressure();
    testTcp();
    testConnectRefused();
    testFramer();
    testDatagram();
    testDatagramStream();
    testDatagramDropped();
    testFramerGuard();
    testFifo();
    testAddresses();
    testSerial();
    testWaitTimeout();
    testSwappedProcs();
}

#else // WIN32

void testStream() {
    // The I/O tests drive the Linux iomux; here check only that bad paths
    // fail cleanly.
    ExStream stream;
    assert(!stream.open(nullptr, "\\\\.\\extk-no-such-device") && stream.getError() != 0);
    assert(!stream.isOpen() && stream.getModel() == ExIoHandle::Readiness);
}

#endif // __linux__
