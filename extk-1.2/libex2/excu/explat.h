/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __explat_h__
#define __explat_h__

#include "exconfig.h"
#include <algorithm>
#include <string>
#include <string_view>

class ExPath final {
public:
    explicit ExPath() = delete;

#ifdef WIN32
    static constexpr char separator = '\\';
#else
    static constexpr char separator = '/';
#endif

    // The working directory can change independently of the executable directory.
    // On failure currentDirectory preserves result and absolute returns its input.
    static bool currentDirectory(std::string& result);
    static std::string absolute(const std::string& path);

#ifdef WIN32
    // Convert a UTF-8 filename for wide Win32 APIs, including extended paths.
    static bool toWin32(std::string_view src, std::wstring& out);
#endif

    // Windows accepts both separators. On Linux a backslash is part of the name.
    template <typename Char>
    static void normalizeSeparators(std::basic_string<Char>& path) noexcept
    {
#ifdef WIN32
        std::replace(path.begin(), path.end(), Char('/'), Char(separator));
#else
        (void)path;
#endif
    }

    static constexpr bool isSeparator(char ch) noexcept
    {
#ifdef WIN32
        if (ch == '/') return true;
#endif
        return ch == separator;
    }

    static size_t lastSeparator(std::string_view path) noexcept;
    static bool isAbsolute(std::string_view path) noexcept;

    // Views borrow the input. Keep its storage alive and unchanged while in use.
    // A bare filename has directory ".". Windows drive prefixes are preserved.
    // A trailing separator means an empty name.
    static std::string_view dirName(std::string_view path) noexcept;
    static std::string_view baseName(std::string_view path) noexcept;
    static std::string_view fileStem(std::string_view path) noexcept;
    static std::string_view extension(std::string_view path) noexcept; // without the dot

    // A rooted or drive-qualified file replaces dir. Neither overload resolves "." or "..".
    // Only the string overload may allocate.
    // The buffer must be separate from both inputs. Capacity includes the terminator.
    // On failure a writable destination is cleared. Embedded NULs are invalid.
    static bool join(char* dst, size_t capacity, std::string_view dir, std::string_view file) noexcept;
    static std::string join(std::string_view dir, std::string_view file);
};

// File queries reject embedded NULs. Directories also count as existing.
bool exFileExists(const std::string& path);
int64 exFileStamp(const std::string& path, int64& size); // nanoseconds, size -1 on failure
std::string exFindProgram(const std::string& name); // empty if not found
bool exSetEnv(const std::string& name, const std::string& value, bool overwrite);
void exConsoleUtf8();

#endif//__explat_h__
