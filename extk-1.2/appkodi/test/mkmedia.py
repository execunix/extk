#!/usr/bin/env python3
#
# Copyleft 2026 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
#
# Writes a small sample media library for appkodi (standard library only):
#   Music/<album>/NN <title>.wav   short sine tones (playable, duration readable)
#   Music/<album>/cover.png        cover art
#   Pictures/<set>/*.png           gradient pictures
#   Videos/*.mp4                   empty placeholders (listing only)
# usage: mkmedia.py <dir>

import math
import os
import struct
import sys
import time
import wave
import zlib


def write_wav(path, freq, seconds, rate=22050):
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        frames = bytearray()
        for i in range(int(rate * seconds)):
            fade = min(1.0, i / 2000.0, (rate * seconds - i) / 2000.0)
            frames += struct.pack("<h", int(9000 * fade * math.sin(2 * math.pi * freq * i / rate)))
        w.writeframes(bytes(frames))


def write_png(path, w, h, pixel):
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        for x in range(w):
            raw += bytes(pixel(x, y))

    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 6)))
        f.write(chunk(b"IEND", b""))


def gradient(c0, c1, rings=0):
    def px(x, y, w=1.0, h=1.0):
        return px.at(x, y)
    def at(x, y):
        t = (x + y) / float(px.w + px.h)
        r = 0.0
        if rings:
            dx, dy = x - px.w * 0.65, y - px.h * 0.4
            r = 0.5 + 0.5 * math.sin(math.hypot(dx, dy) / rings)
        return tuple(int((a + (b - a) * t) * (0.75 + 0.25 * r)) for a, b in zip(c0, c1))
    px.at = at
    return px


def picture(path, w, h, c0, c1, rings):
    g = gradient(c0, c1, rings)
    g.w, g.h = w, h
    write_png(path, w, h, g.at)


def main():
    root = sys.argv[1]
    albums = {
        "Night Drive": [("Neon Avenue", 220.0), ("Midnight Signal", 261.6), ("Tunnel Lights", 293.7),
                        ("Rain on Glass", 329.6), ("Last Exit", 392.0)],
        "Seoul Morning": [("한강 산책", 349.2), ("첫차", 440.0), ("골목 커피", 523.3)],
    }
    now = time.time()
    age = 0
    for album, tracks in albums.items():
        d = os.path.join(root, "Music", album)
        os.makedirs(d, exist_ok=True)
        for n, (title, freq) in enumerate(tracks, 1):
            p = os.path.join(d, "%02d %s.wav" % (n, title))
            write_wav(p, freq, 2.0 + n)
            age += 1
            os.utime(p, (now - age * 3600, now - age * 3600))
        hue = (40, 160, 220) if album == "Night Drive" else (230, 150, 60)
        picture(os.path.join(d, "cover.png"), 300, 300, (10, 20, 40), hue, 9)
        if album == "Night Drive":
            p = os.path.join(d, ".hidden.wav")
            write_wav(p, 440.0, 0.1)
            os.utime(p, (now - 24 * 3600, now - 24 * 3600))

    sets = {"Travel 2026": [("Jeju Sunrise", (250, 140, 60), (40, 30, 90)),
                            ("Busan Harbor", (30, 90, 160), (200, 230, 250)),
                            ("Seoraksan", (30, 110, 60), (230, 220, 160))],
            "Home": [("Cat", (90, 70, 60), (240, 210, 180)), ("Garden", (40, 120, 40), (250, 240, 120))]}
    for s, pics in sets.items():
        d = os.path.join(root, "Pictures", s)
        os.makedirs(d, exist_ok=True)
        for i, (name, c0, c1) in enumerate(pics):
            picture(os.path.join(d, name + ".png"), 640, 400 + 40 * i, c0, c1, 14 + 6 * i)

    vd = os.path.join(root, "Videos")
    os.makedirs(os.path.join(vd, "Series S01"), exist_ok=True)
    for name in ["Big Buck Bunny.mp4", "Sintel.mkv", "Tears of Steel.webm",
                 "Series S01/E01 Pilot.mp4", "Series S01/E02 The Road.mp4"]:
        open(os.path.join(vd, name), "wb").close()
    print("sample media: %s" % root)


if __name__ == "__main__":
    main()
