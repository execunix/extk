/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __workfiles_h__
#define __workfiles_h__

#include <exconfig.h>

#include <string>
#include <string_view>
#include <vector>

struct WorkEntry {
    std::string path;       // absolute UTF-8 path
    std::string name;       // basename
    bool directory;
};

struct SearchHit {
    std::string path;
    std::string preview;
    int32 line;             // 1-based
    int32 column;           // 1-based grapheme, excluding the BOM
};

inline constexpr size_t workFileLimit = 2U * 1024U * 1024U;
inline constexpr size_t textFileLimit = 8U * 1024U * 1024U;

bool sameWorkFile(const std::string& a, const std::string& b);
// Keep the exact XML bytes for conflict detection, independent of the text editor's size limit.
bool readDesignFile(const std::string& path, std::string& text);

// The editor and search use the same text policy. Reject control characters
// except tab and line endings, overlong encodings, surrogates and invalid UTF-8.
bool isWorkText(std::string_view text) noexcept;

// Reads a regular file without altering the BOM or line endings. Keeps text on failure.
bool readWorkText(const std::string& path, std::string& text, std::string& err);

// Folders first. The caller supplies any parent navigation control.
// A successful but incomplete listing or search returns true with a warning in err.
bool listWorkFiles(const std::string& dir, std::vector<WorkEntry>& out, std::string& err);
bool searchWorkFiles(const std::string& dir, const std::string& query,
                     std::vector<SearchHit>& out, std::string& err);

#endif//__workfiles_h__
