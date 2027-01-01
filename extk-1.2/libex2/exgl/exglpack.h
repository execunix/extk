/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglpack_h__
#define __exglpack_h__

#include "eximage.h"
#include <cstdio>

// XGI1: count, then (width, height, payload bytes, checksum, BGRA pixels)
// per image. All words little endian, rows tightly packed and premultiplied.
constexpr uint32 ExglPackMaxBytes = 64U * 1024U * 1024U;
inline uint32 exglPackChecksum(const uint8* bytes, size_t size) noexcept
{
    uint32 value = 2166136261U;
    for (size_t i = 0; i < size; ++i)
        value = (value ^ bytes[i]) * 16777619U;
    return value;
}

inline bool exglPackLittleEndian() noexcept
{
    const uint32 marker = 1;
    return *reinterpret_cast<const unsigned char*>(&marker) == 1;
}

// Initialization only. Each destination must be distinct and empty.
// The caller owns the images and releases them with clear().
bool exglPackLoad(const char* path, ExImage* const* images, size_t count);
FILE* exglPackOpenRead(const char* path);

#endif//__exglpack_h__
