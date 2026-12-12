//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _osal_h_
#define _osal_h_

#ifdef WIN32
#include <stdint.h>
#include "framework.h"
#include <direct.h>
#include <io.h>
#include <sys/types.h>
#include <sys/stat.h>
// The CRT of MSVC declares struct stat and the _S_IF* mode bits, but none of
// the POSIX test macros built on them.
#ifndef S_ISDIR
#define S_ISDIR(m)  (((m) & _S_IFMT) == _S_IFDIR)
#endif
#ifndef S_ISREG
#define S_ISREG(m)  (((m) & _S_IFMT) == _S_IFREG)
#endif
// The CRT of MSVC offers localtime_s, which takes its arguments in the other
// order and reports an errno_t instead of the struct.
#include <time.h>
inline struct tm* localtime_r(const time_t* timep, struct tm* result)
{
    return (localtime_s(result, timep) == 0) ? result : nullptr;
}
#endif // WIN32
#include <extypes.h>

#endif // _osal_h_
