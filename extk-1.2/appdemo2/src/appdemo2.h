//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _appdemo2_h_
#define _appdemo2_h_

#ifdef WIN32
#include "resource.h"
#endif // WIN32

#include <extypes.h>

// Application identity.
// APP_NAME is used for the window name, the ini file and the command fifo,
// so keep it a plain lower case word without a path separator.
#define APP_NAME    "appdemo2"
#define APP_TITLE   "libex2 widget demo"
#define APP_VERSION "1.0"

#define APP_FIFO    "/tmp/" APP_NAME ".fifo"
#define APP_INIFILE "./" APP_NAME ".ini"

// Where the running application listens for commands. Windows has no FIFO in
// the file system; a named pipe is its counterpart and a client reaches it
// with the ordinary file APIs, so `echo page 1 > \\.\pipe\appdemo2` works.
#ifdef WIN32
#define APP_PIPE    "\\\\.\\pipe\\" APP_NAME
#define APP_CMDPATH APP_PIPE
#else // WIN32
#define APP_CMDPATH APP_FIFO
#endif // WIN32

namespace demo2 {

#ifdef __linux__
int32 app_main_proc(const char* record_path, const char* replay_path);
#else
int32 app_main_proc();
#endif

} // namespace demo2

#endif // _appdemo2_h_
