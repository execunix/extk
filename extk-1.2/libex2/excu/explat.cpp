/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "explat.h"
#include <cstring>

namespace {
#ifdef WIN32
bool hasDrive(std::string_view path) noexcept
{
    if (path.size() < 2 || path[1] != ':') return false;
    const char c = path.front();
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

// Keep the drive separator and never climb above a UNC share.
size_t rootLength(std::string_view path) noexcept
{
    if (hasDrive(path)) return path.size() >= 3 && ExPath::isSeparator(path[2]) ? 3 : 2;
    if (path.empty() || !ExPath::isSeparator(path.front())) return 0;
    if (path.size() < 2 || !ExPath::isSeparator(path[1])) return 1;
    size_t server = 2;
    if (path.size() >= 4 && (path[2] == '?' || path[2] == '.') && ExPath::isSeparator(path[3])) {
        if (hasDrive(path.substr(4)) && path.size() >= 7 && ExPath::isSeparator(path[6])) return 7;
        if (path.size() < 8 || !ExPath::isSeparator(path[7]) ||
            (path[4] != 'U' && path[4] != 'u') || (path[5] != 'N' && path[5] != 'n') ||
            (path[6] != 'C' && path[6] != 'c')) return 4;
        server = 8;
    }
    const size_t end = path.find_first_of("/\\", server);
    if (end == path.npos) return path.size();
    const size_t share = path.find_first_of("/\\", end + 1);
    return share == path.npos ? path.size() : share;
}
#endif

bool hasPrefix(std::string_view file) noexcept
{
#ifdef WIN32
    if (hasDrive(file)) return true; // "C:name" is relative to drive C, not dir.
#endif
    return !file.empty() && ExPath::isSeparator(file.front());
}

bool needsSeparator(std::string_view dir) noexcept
{
    if (dir.empty() || ExPath::isSeparator(dir.back())) return false;
#ifdef WIN32
    if (dir.size() == 2 && hasDrive(dir)) return false;
#endif
    return true;
}
} // namespace

size_t ExPath::lastSeparator(std::string_view path) noexcept
{
#ifdef WIN32
    return path.find_last_of("/\\");
#else
    return path.rfind(separator);
#endif
}

std::string_view ExPath::dirName(std::string_view path) noexcept
{
    const size_t pos = lastSeparator(path);
#ifdef WIN32
    const size_t root = rootLength(path);
    if (root && (pos == path.npos || pos < root)) return path.substr(0, root);
#endif
    if (pos == path.npos) return ".";
    return path.substr(0, pos == 0 ? 1 : pos);
}

std::string_view ExPath::baseName(std::string_view path) noexcept
{
    const size_t pos = lastSeparator(path);
#ifdef WIN32
    const size_t root = rootLength(path);
    if (root && (pos == path.npos || pos < root)) return path.substr(root);
#endif
    return pos == path.npos ? path : path.substr(pos + 1);
}

std::string_view ExPath::fileStem(std::string_view path) noexcept
{
    const auto name = baseName(path);
    const size_t dot = name.rfind('.');
    return dot == 0 || name == ".." ? name : name.substr(0, dot);
}

std::string_view ExPath::extension(std::string_view path) noexcept
{
    const auto name = baseName(path);
    const size_t dot = name.rfind('.');
    return dot == name.npos || dot == 0 ? std::string_view{} : name.substr(dot + 1);
}

bool ExPath::isAbsolute(std::string_view path) noexcept
{
#ifdef WIN32
    if (hasDrive(path)) return path.size() >= 3 && isSeparator(path[2]);
    return path.size() >= 2 && isSeparator(path[0]) && isSeparator(path[1]);
#else
    return hasPrefix(path);
#endif
}

bool ExPath::join(char* dst, size_t capacity, std::string_view dir, std::string_view file) noexcept
{
    if (!dst || !capacity) return false;
    dst[0] = '\0';
    if (dir.find('\0') != dir.npos || file.find('\0') != file.npos) return false;
    if (hasPrefix(file)) dir = {};
    const size_t gap = needsSeparator(dir);
    if (dir.size() >= capacity || gap >= capacity - dir.size() ||
        file.size() >= capacity - dir.size() - gap) return false;
    if (!dir.empty()) std::memcpy(dst, dir.data(), dir.size());
    if (gap) dst[dir.size()] = separator;
    const size_t offset = dir.size() + gap;
    if (!file.empty()) std::memcpy(dst + offset, file.data(), file.size());
    dst[offset + file.size()] = '\0';
#ifdef WIN32
    std::replace(dst, dst + offset + file.size(), '/', separator);
#endif
    return true;
}

std::string ExPath::join(std::string_view dir, std::string_view file)
{
    if (dir.find('\0') != dir.npos || file.find('\0') != file.npos) return {};
    if (hasPrefix(file)) dir = {};
    const bool gap = needsSeparator(dir);
    std::string result;
    result.reserve(dir.size() + gap + file.size());
    result += dir;
    if (gap) result += separator;
    result += file;
    normalizeSeparators(result);
    return result;
}
