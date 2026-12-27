/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exim_io_h__
#define __exim_io_h__

#include "extypes.h"
#include "excompat.h"
#include <cerrno>

inline int64 exImagePosition(ExIoFd file)
{
#ifdef WIN32
    LARGE_INTEGER current;
    return SetFilePointerEx(file, {}, &current, FILE_CURRENT) ? current.QuadPart : -1;
#else
    return lseek(file, 0, SEEK_CUR);
#endif
}

inline bool exImageSeek(ExIoFd file, int64 offset)
{
#ifdef WIN32
    LARGE_INTEGER pos;
    pos.QuadPart = offset;
    return SetFilePointerEx(file, pos, nullptr, FILE_BEGIN) != 0;
#else
    return static_cast<off_t>(offset) == offset && lseek(file, offset, SEEK_SET) == offset;
#endif
}

inline size_t exImageReadSome(ExIoFd file, void* buffer, size_t size)
{
#ifdef WIN32
    DWORD n = 0;
    const DWORD chunk = static_cast<DWORD>(std::min<size_t>(size, MAXDWORD));
    return ReadFile(file, buffer, chunk, &n, nullptr) ? n : 0;
#else
    ssize_t n;
    do {
        n = read(file, buffer, size);
    } while (n < 0 && errno == EINTR);
    return n > 0 ? static_cast<size_t>(n) : 0;
#endif
}

inline bool exImageRead(ExIoFd file, void* buffer, size_t size)
{
    auto* p = static_cast<uint8*>(buffer);
    while (size) {
        const size_t n = exImageReadSome(file, p, size);
        if (!n)
            return false;
        p += n;
        size -= n;
    }
    return true;
}

#endif//__exim_io_h__
