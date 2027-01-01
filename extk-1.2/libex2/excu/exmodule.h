/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exmodule_h__
#define __exmodule_h__

#include "exconfig.h"
#include <string_view>

class ExWatch;

class ExModule final {
public:
    explicit ExModule() = delete;

    // Executable path capacity in bytes, including the terminating NUL.
    static constexpr size_t max_path = 512;

    // Register the calling thread as Main Watch. A Linux pathname only affects logging.
    // An empty view selects the actual executable. Linux copies a supplied alias.
    static bool init(ExWatch* self, std::string_view pathname = {});
    static void fini();

    // Cache the first successful OS lookup across threads and init/fini cycles.
    // On failure, including overflow, return an empty view and retry on the next call.
    // The views borrow immutable storage. The directory need not be NUL-terminated.
    static std::string_view getName(); // filename including its extension
    static std::string_view getPath(); // directory containing the executable
    static std::string_view getFullPath(); // full path including the filename
};

#endif//__exmodule_h__
