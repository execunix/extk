/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etplat_h__
#define __etplat_h__

#include <ex2.h>

#include <string>

// Shared path adapters and platform services used by libextk and the builder.
// Both platform files can be compiled together. Only the active one defines symbols.
//
//   etplat.cpp         shared ExPath adapters
//   etplat_posix.cpp   Linux (X11 and framebuffer builds)
//   etplat_w32.cpp     Windows (Visual Studio, WIN32 defined)
//
// Paths are UTF-8 on every platform. On Windows both '/' and '\' separate directories.

// ExApp::init with the arguments of the current platform.
void etAppInit(ExWatch* watch, int argc, char* argv[]);

bool etFileExists(const std::string& path);
// Stage and rename one file. Existing symlinks keep pointing at their target.
bool etWriteTextFile(const std::string& file, const std::string& text, std::string& err);
bool etIsAbsolutePath(const std::string& path);
std::string etAbsolutePath(const std::string& path);  // resolved; unchanged if it does not exist
size_t etLastSeparator(const std::string& path);    // last '/' (or '\\' on Windows); npos if none
std::string etDirName(const std::string& path);       // "." when there is no directory part
std::string etBaseName(const std::string& path);
std::string etJoinPath(const std::string& dir, const std::string& file);
std::string etCurrentDir();
std::string etExeDir();                                // directory of the running executable
std::string etFindProgram(const std::string& name);    // search PATH; "" if not found
bool etSetEnv(const std::string& name, const std::string& value, bool overwrite);
int64 etFileStamp(const std::string& path, int64& size); // modification time (ns); size -1 if missing

// Console output of UTF-8 text (Windows: switches the console to UTF-8).
void etConsoleUtf8();

#endif//__etplat_h__
