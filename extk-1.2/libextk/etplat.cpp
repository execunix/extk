/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etplat.h"

bool etIsAbsolutePath(const std::string& path) {
    return ExPath::isAbsolute(path);
}

size_t etLastSeparator(const std::string& path) {
    return ExPath::lastSeparator(path);
}

std::string etDirName(const std::string& path) {
    return std::string(ExPath::dirName(path));
}

std::string etBaseName(const std::string& path) {
    return std::string(ExPath::baseName(path));
}

std::string etJoinPath(const std::string& dir, const std::string& file) {
    return ExPath::join(dir, file);
}

std::string etCurrentDir() {
    std::string path;
    if (!ExPath::currentDirectory(path)) return ".";
    return path;
}

std::string etExeDir() {
    std::string path;
    return ExPath::executablePath(path) ? etDirName(path) : ".";
}
