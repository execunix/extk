/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exproject_p_h__
#define __exproject_p_h__

#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

// Shared by project saves and code generation. Stage all files before replacing any.
struct ExTextFile {
    std::string path;
    std::string text;
};

bool exReadTextFile(const std::string& file, std::string& text);
// Stage binary output in the same directory. Reject destination symlinks and
// never overwrite a file that first appeared while the writer was running.
bool exWriteStagedFile(const std::string& file, bool overwrite,
                       const std::function<bool(std::ostream&)>& writer, std::string& err);
// Publish a staged document only if the destination is still absent.
bool exCreateTextFile(const std::string& file, const std::string& text, std::string& err);
bool exSameFile(const std::string& a, const std::string& b);
bool exWriteTextFiles(const std::vector<ExTextFile>& files, std::string& err);

#endif//__exproject_p_h__
