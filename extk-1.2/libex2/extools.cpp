/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "extools.h"
#include <cstring>
#ifndef WIN32
#include <cerrno>
#include <unistd.h>
#endif

namespace ExPath {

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
    if (hasDrive(path)) return path.size() >= 3 && isSeparator(path[2]) ? 3 : 2;
    if (path.empty() || !isSeparator(path.front())) return 0;
    if (path.size() < 2 || !isSeparator(path[1])) return 1;
    size_t server = 2;
    if (path.size() >= 4 && (path[2] == '?' || path[2] == '.') && isSeparator(path[3])) {
        if (hasDrive(path.substr(4)) && path.size() >= 7 && isSeparator(path[6])) return 7;
        if (path.size() < 8 || !isSeparator(path[7]) ||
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
    return !file.empty() && isSeparator(file.front());
}
} // namespace

size_t lastSeparator(std::string_view path) noexcept
{
#ifdef WIN32
    return path.find_last_of("/\\");
#else
    return path.rfind(separator);
#endif
}

std::string_view dirName(std::string_view path) noexcept
{
    const size_t pos = lastSeparator(path);
#ifdef WIN32
    const size_t root = rootLength(path);
    if (root && (pos == path.npos || pos < root)) return path.substr(0, root);
#endif
    if (pos == path.npos) return ".";
    return path.substr(0, pos == 0 ? 1 : pos);
}

std::string_view baseName(std::string_view path) noexcept
{
    const size_t pos = lastSeparator(path);
#ifdef WIN32
    const size_t root = rootLength(path);
    if (root && (pos == path.npos || pos < root)) return path.substr(root);
#endif
    return pos == path.npos ? path : path.substr(pos + 1);
}

std::string_view fileStem(std::string_view path) noexcept
{
    const auto name = baseName(path);
    const size_t dot = name.rfind('.');
    return dot == 0 || name == ".." ? name : name.substr(0, dot);
}

std::string_view extension(std::string_view path) noexcept
{
    const auto name = baseName(path);
    const size_t dot = name.rfind('.');
    return dot == name.npos || dot == 0 ? std::string_view{} : name.substr(dot + 1);
}

bool isAbsolute(std::string_view path) noexcept
{
#ifdef WIN32
    if (hasDrive(path)) return path.size() >= 3 && isSeparator(path[2]);
    return path.size() >= 2 && isSeparator(path[0]) && isSeparator(path[1]);
#else
    return hasPrefix(path);
#endif
}

const char* joinSeparator(std::string_view dir) noexcept
{
    static constexpr char join[] = {separator, '\0'};
    if (dir.empty() || isSeparator(dir.back())) return "";
#ifdef WIN32
    if (dir.size() == 2 && hasDrive(dir)) return "";
#endif
    return join;
}

bool join(char* dst, size_t capacity, std::string_view dir, std::string_view file) noexcept
{
    if (!dst || !capacity) return false;
    dst[0] = '\0';
    if (dir.find('\0') != dir.npos || file.find('\0') != file.npos) return false;
    if (hasPrefix(file)) dir = {};
    const size_t gap = *joinSeparator(dir) != '\0';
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

std::string join(std::string_view dir, std::string_view file)
{
    if (dir.find('\0') != dir.npos || file.find('\0') != file.npos) return {};
    if (hasPrefix(file)) dir = {};
    std::string result(dir);
    result += joinSeparator(dir);
    result += file;
    normalizeSeparators(result);
    return result;
}

bool executablePath(std::string& result)
{
#ifdef WIN32
    if (!detail::queryWindowsPath(result, [](wchar_t* data, DWORD cap) {
            return GetModuleFileNameW(nullptr, data, cap);
        })) return false;
    normalizeSeparators(result);
    return true;
#else
    std::string path(256, '\0');
    for (;;) {
        const ssize_t n = readlink("/proc/self/exe", path.data(), path.size());
        if (n <= 0) return false;
        if (static_cast<size_t>(n) < path.size()) {
            path.resize(n);
            result.swap(path);
            return true;
        }
        path.resize(path.size() * 2);
    }
#endif
}

bool currentDirectory(std::string& result)
{
#ifdef WIN32
    return detail::queryWindowsPath(result, [](wchar_t* data, DWORD cap) {
        return GetCurrentDirectoryW(cap, data);
    });
#else
    std::string path(256, '\0');
    while (!getcwd(path.data(), path.size())) {
        if (errno != ERANGE) return false;
        path.resize(path.size() * 2);
    }
    path.resize(std::strlen(path.c_str()));
    result.swap(path);
    return true;
#endif
}
} // namespace ExPath

bool system1(const char* const command)
{
    int32 r;

    r = system(command); // slm-5024 stdlib
    dprint("=> %d: %s\n", r, command);

    return (r == 0);
}
