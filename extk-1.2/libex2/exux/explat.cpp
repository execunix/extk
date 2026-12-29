/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "explat.h"

bool exIsAbsolutePath(const std::string& path) {
    return ExPath::isAbsolute(path);
}

size_t exLastSeparator(const std::string& path) {
    return ExPath::lastSeparator(path);
}

std::string exDirName(const std::string& path) {
    return std::string(ExPath::dirName(path));
}

std::string exBaseName(const std::string& path) {
    return std::string(ExPath::baseName(path));
}

std::string exJoinPath(const std::string& dir, const std::string& file) {
    return ExPath::join(dir, file);
}

std::string exCurrentDir() {
    std::string path;
    if (!ExPath::currentDirectory(path)) return ".";
    return path;
}

std::string exExeDir() {
    std::string path;
    return ExPath::executablePath(path) ? exDirName(path) : ".";
}
