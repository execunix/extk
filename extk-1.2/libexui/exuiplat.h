/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exuiplat_h__
#define __exuiplat_h__

#include <ex.h>

#include <string>

// Platform services used by libexui and the builder. One implementation is compiled per
// platform; every file is guarded so all of them can be listed in any build:
//
//   exuiplat_posix.cpp   Linux (X11 and framebuffer builds)
//   exuiplat_w32.cpp     Windows (Visual Studio, WIN32 defined)
//
// Paths are UTF-8 on every platform. On Windows both '/' and '\' separate directories.

// ExApp::init with the arguments of the current platform.
void exuiAppInit(ExWatch* watch, int argc, char* argv[]);

bool exuiFileExists(const std::string& path);
bool exuiIsAbsolutePath(const std::string& path);
std::string exuiAbsolutePath(const std::string& path);  // resolved; unchanged if it does not exist
size_t exuiLastSeparator(const std::string& path);    // last '/' (or '\\' on Windows); npos if none
std::string exuiDirName(const std::string& path);       // "." when there is no directory part
std::string exuiBaseName(const std::string& path);
std::string exuiJoinPath(const std::string& dir, const std::string& file);
std::string exuiCurrentDir();
std::string exuiExeDir();                                // directory of the running executable
std::string exuiFindProgram(const std::string& name);    // search PATH; "" if not found
bool exuiSetEnv(const std::string& name, const std::string& value, bool overwrite);
int64 exuiFileStamp(const std::string& path, int64& size); // modification time (ns); size -1 if missing

// Console output of UTF-8 text (Windows: switches the console to UTF-8).
void exuiConsoleUtf8();

#endif//__exuiplat_h__
