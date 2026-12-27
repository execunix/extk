/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __appcore_h__
#define __appcore_h__

#include "testcase.h"
#include <string_view>
#include <vector>

namespace core {

using Args = std::vector<std::string>;
bool parse(Args args, std::vector<Options>& tests);
bool setTraffic(Run& run, std::string_view command);
void help();
int execute(ExWatch& main, const Options& options, std::string& last);
void reportLive(const Run& run);
void checkConsole(Run& run);
void handleInterrupt(int);
bool interrupted() noexcept;

} // namespace core

#endif//__appcore_h__
