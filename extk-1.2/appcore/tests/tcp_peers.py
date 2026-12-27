#!/usr/bin/env python3
# Copyleft 2007 C.H Park <execunix@gmail.com>
"""Exercise a single TCP listener on Linux or Windows with real loopback sockets."""

from contextlib import ExitStack, contextmanager
import socket
import struct
import subprocess
import sys
import threading


def frame(session, seq, size):
    stamp = (session << 32) + seq
    header = struct.pack("!2sBBIIIQ", b"EX", 1, 1, size, seq, session, stamp)
    body = bytes((session + seq * 31 + i * 17 + (i >> 8)) & 255 for i in range(size))
    return header + body


def reply(peer, request):
    data = bytearray()
    while len(data) < len(request):
        part = peer.recv(len(request) - len(data))
        assert part, "TCP peer closed before sending its complete reply"
        data.extend(part)
    assert data == request[:3] + b"\x02" + request[4:], "wrong TCP session, sequence or data"


def response(proc, command=None):
    if command:
        print(command, file=proc.stdin, flush=True)
    # Linux builds can also write ExInitProcess and watch diagnostics to stdout.
    for line in proc.stdout:
        if line.startswith(("READY ", "SET ", "ERROR ", "PASS ", "FAIL ", "STOP ")):
            return line.strip()
    raise AssertionError("appcore closed stdout before sending a response")


@contextmanager
def server(binary, *args):
    with subprocess.Popen([binary, *args], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          text=True) as proc, ExitStack() as stack:
        # Bound reads of READY, SET and the final verdict even on Windows pipes.
        timer = threading.Timer(20, proc.kill)
        timer.start()
        try:
            line = response(proc, None if args else "tcp listen 0")
            assert line.startswith("READY tcp "), line
            addr = ("127.0.0.1", int(line.split()[2]))

            def connect():
                return stack.enter_context(socket.create_connection(addr, timeout=5))

            yield proc, connect
            assert proc.wait(timeout=5) == 0
        finally:
            timer.cancel()
            if proc.poll() is None:
                proc.kill()


def full_listener(binary):
    # Each peer has an independent session and reply timer. The request
    # limit applies to the aggregate, including replies still being drained.
    with server(binary, "--server", "--test", "tcp", "--port", "0",
                "--delay", "20", "--count", "32") as (proc, connect):
        peers = [connect() for _ in range(16)]
        for seq in (1, 2):
            requests = [frame(i + 1, seq, 257 + i) for i in range(16)]
            for peer, request in zip(peers, requests):
                peer.sendall(request)
            for peer, request in zip(peers, requests):
                reply(peer, request)
        line = response(proc)
        assert line.startswith("PASS tcp tx=32 rx=32 ") and " errors=0 " in line, line
    print("PASS TCP 16 concurrent peers on one listener")


def console_channels(binary):
    with server(binary) as (proc, connect):
        assert response(proc, "set 0 65536 64") == "SET tcp 0 65536 64"
        peers = [connect() for _ in range(4)]
        # Leave three partial bodies pending while the fourth peer completes.
        # Include a second frame in each write to exercise pipelined replies.
        packets = [(frame(i, 1, 65536), frame(i, 2, 65536)) for i in range(1, 5)]
        for peer, (first, _) in zip(peers, packets):
            peer.sendall(first[:40])
        for peer, (first, second) in zip(reversed(peers), reversed(packets)):
            peer.sendall(first[40:] + second)
            reply(peer, first)
            reply(peer, second)

        # A duplicate sequence retires one connection. Its replacement must
        # start at sequence one, while the other three keep their sessions.
        peers[0].sendall(packets[0][1])
        try:
            assert peers[0].recv(1) == b"", "server accepted a duplicate sequence"
        except (ConnectionResetError, ConnectionAbortedError):
            pass
        peers[0].close()
        assert response(proc, "set 10 256") == "SET tcp 10 256"
        peers[0] = connect()
        for i, peer in enumerate(peers):
            request = frame(5, 1, 256) if i == 0 else frame(i + 1, 3, 256)
            peer.sendall(request)
            reply(peer, request)
        line = response(proc, "halt")
        assert line.startswith("STOP tcp tx=12 rx=12 ") and " errors=1 " in line, line
    print("PASS TCP four channels, split frames, peer isolation and reuse")


if __name__ == "__main__":
    if not __debug__:
        sys.exit("TCP peer tests require Python assertions")
    full_listener(sys.argv[1])
    console_channels(sys.argv[1])
