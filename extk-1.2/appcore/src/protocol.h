/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __protocol_h__
#define __protocol_h__

#include <cstddef>
#include <cstdint>
#include <extypes.h>
#ifdef WIN32
#include <chrono>
#endif

namespace core {

// Measure round trips with the sender's clock. The Windows watch clock
// alone is too coarse for short exchanges over the loopback interface.
inline uint64_t measurementTick() noexcept {
#ifdef WIN32
    using namespace std::chrono;
    return static_cast<uint64_t>(duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count());
#else
    return ExGetTickCount();
#endif
}

// ExTimer accepts milliseconds and may wake before the microsecond deadline.
inline uint32_t remainingMs(uint64_t deadline, uint64_t now) noexcept {
    return now >= deadline ? 0 : static_cast<uint32_t>((deadline - now + 999) / 1000);
}

constexpr size_t HeaderSize = 24;
constexpr size_t MaxPayload = 4096;
constexpr size_t MaxFrame = HeaderSize + MaxPayload;

enum class Kind : uint8_t { Request = 1, Reply = 2 };

struct Header {
    Kind kind;
    uint32_t size, seq, session;
    uint64_t stamp;
};

// Wire layout: 'E','X',version,kind,size,seq,session,stamp. Big endian.
// encode() needs MaxFrame bytes. decode() only requires the fixed header.
inline void writeNumber(uint8_t* p, uint64_t value, size_t n) noexcept {
    while (n) {
        p[--n] = static_cast<uint8_t>(value);
        value >>= 8;
    }
}

inline uint64_t readNumber(const uint8_t* p, size_t n) noexcept {
    uint64_t value = 0;
    for (size_t i = 0; i < n; ++i)
        value = (value << 8) | p[i];
    return value;
}

inline uint8_t pattern(const Header& h, size_t offset) noexcept {
    return static_cast<uint8_t>(h.session + h.seq * 31U + offset * 17U + (offset >> 8));
}

inline size_t encode(uint8_t* out, const Header& h) noexcept {
    if (!h.size || h.size > MaxPayload) return 0;
    out[0] = 'E';
    out[1] = 'X';
    out[2] = 1;
    out[3] = static_cast<uint8_t>(h.kind);
    writeNumber(out + 4, h.size, 4);
    writeNumber(out + 8, h.seq, 4);
    writeNumber(out + 12, h.session, 4);
    writeNumber(out + 16, h.stamp, 8);
    for (size_t i = 0; i < h.size; ++i)
        out[HeaderSize + i] = pattern(h, i);
    return HeaderSize + h.size;
}

inline bool decode(const uint8_t* data, size_t length, Header& h) noexcept {
    if (length < HeaderSize || data[0] != 'E' || data[1] != 'X' || data[2] != 1 ||
        (data[3] != static_cast<uint8_t>(Kind::Request) && data[3] != static_cast<uint8_t>(Kind::Reply)))
        return false;
    h = {static_cast<Kind>(data[3]), static_cast<uint32_t>(readNumber(data + 4, 4)),
         static_cast<uint32_t>(readNumber(data + 8, 4)),
         static_cast<uint32_t>(readNumber(data + 12, 4)), readNumber(data + 16, 8)};
    return h.size && h.size <= MaxPayload;
}

inline bool verify(const uint8_t* data, size_t length, const Header& h) noexcept {
    if (!h.size || h.size > MaxPayload || length != HeaderSize + h.size) return false;
    for (size_t i = 0; i < h.size; ++i)
        if (data[HeaderSize + i] != pattern(h, i)) return false;
    return true;
}

} // namespace core

#endif//__protocol_h__
