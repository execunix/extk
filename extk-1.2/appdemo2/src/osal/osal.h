/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __osal_h__
#define __osal_h__

#include <extypes.h>
#include <cerrno>
#include <cstdio>
#include <string>

#ifdef WIN32
#include <exiconv.h>
#include <direct.h>
#include <io.h>
#include <time.h>

inline struct tm* localtime_r(const time_t* const timep, struct tm* const result) noexcept
{
    return localtime_s(result, timep) == 0 ? result : nullptr;
}
#endif // WIN32

namespace demo2 {

#ifdef WIN32
using NativePath = std::wstring;

inline NativePath nativePath(const char* const path)
{
    if (path == nullptr) {
        return {};
    }
    NativePath result;
    if (!exWin32Path(path, result)) {
        errno = EILSEQ;
        return {};
    }
    return result;
}
#else
using NativePath = std::string;
inline NativePath nativePath(const char* const path) { return path != nullptr ? path : ""; }
#endif

inline void removeFile(const NativePath& path)
{
#ifdef WIN32
    (void)_wunlink(path.c_str());
#else
    (void)unlink(path.c_str());
#endif
}

/** @brief PNG와 녹화 파일을 덮어쓰지 않고 바이너리 스트림으로 생성한다. */
inline std::FILE* createNewFile(const NativePath& path)
{
    if (path.empty()) {
        errno = EINVAL;
        return nullptr;
    }
#ifdef WIN32
    const int fd = _wopen(path.c_str(), _O_WRONLY | _O_CREAT | _O_EXCL | _O_NOINHERIT | _O_BINARY,
                          _S_IREAD | _S_IWRITE);
    if (fd < 0) {
        return nullptr;
    }
    std::FILE* const output = _fdopen(fd, "wb");
#else
    const int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    if (fd < 0) {
        return nullptr;
    }
    std::FILE* const output = fdopen(fd, "wb");
#endif
    if (output == nullptr) {
        const int error = errno;
#ifdef WIN32
        (void)_close(fd);
#else
        (void)close(fd);
#endif
        removeFile(path);
        errno = error;
    }
    return output;
}

} // namespace demo2

#endif//__osal_h__
