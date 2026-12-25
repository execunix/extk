/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __appdemo2_h__
#define __appdemo2_h__

#include <extypes.h>

// Application identity.
// APP_NAME is used for the window name, the ini file and the command fifo,
// so keep it a plain lower case word without a path separator.
#define APP_NAME    "appdemo2"
#define APP_TITLE   "libex2 widget demo"
#define APP_VERSION "1.0"

#ifdef WIN32
#define APP_PIPE    "\\\\.\\pipe\\" APP_NAME
#define APP_CMDPATH APP_PIPE
#else
#define APP_FIFO    "/tmp/" APP_NAME ".fifo"
#define APP_CMDPATH APP_FIFO
#endif
#define APP_INIFILE "./" APP_NAME ".ini"

namespace demo2 {

int32 app_main_proc(const char* record_path, const char* replay_path);

} // namespace demo2

#endif//__appdemo2_h__
