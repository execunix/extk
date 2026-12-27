/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __env_h__
#define __env_h__

#include <array>
#include <string>

namespace cai {

struct Config {
    int columns = 5;
    int rows = 5;
    int fps = 50;
    std::array<std::string, 25> urls{};

    int count() const noexcept { return columns * rows; }
};

bool loadConfig(const std::string& path, Config& config, std::string& error);

} // namespace cai

#endif//__env_h__
