/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __explat_h__
#define __explat_h__

#include <extk2.h>

#include <string>

// Shared path adapters and platform services used by libextk and the builder.
// Both platform files can be compiled together. Only the active one defines symbols.
//
//   explat.cpp         shared ExPath adapters
//   explat_posix.cpp   Linux (X11 and framebuffer builds)
//   explat_w32.cpp     Windows (Visual Studio, WIN32 defined)
//
// Paths are UTF-8 on every platform. On Windows both '/' and '\' separate directories.

// ExApp::init with the arguments of the current platform.
void exAppInit(ExWatch* watch, int argc, char* argv[]);

bool exFileExists(const std::string& path);
// Stage and rename one file. Existing symlinks keep pointing at their target.
bool exWriteTextFile(const std::string& file, const std::string& text, std::string& err);
bool exIsAbsolutePath(const std::string& path);
std::string exAbsolutePath(const std::string& path);  // resolved; unchanged if it does not exist
size_t exLastSeparator(const std::string& path);    // last '/' (or '\\' on Windows); npos if none
std::string exDirName(const std::string& path);       // "." when there is no directory part
std::string exBaseName(const std::string& path);
std::string exJoinPath(const std::string& dir, const std::string& file);
std::string exCurrentDir();
std::string exExeDir();                                // directory of the running executable
std::string exFindProgram(const std::string& name);    // search PATH; "" if not found
bool exSetEnv(const std::string& name, const std::string& value, bool overwrite);
int64 exFileStamp(const std::string& path, int64& size); // modification time (ns); size -1 if missing

// Console output of UTF-8 text (Windows: switches the console to UTF-8).
void exConsoleUtf8();

#endif//__explat_h__
