/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extemplatenotice_p_h__
#define __extemplatenotice_p_h__

#include <ostream>

// Ship the grant with each generated file, even when the builder runs
// outside the source tree or the application has its own LICENSE file.
inline void exWriteTemplateNotice(std::ostream& out, const char* prefix = "//") {
    static const char* const lines[] = {
        "ExTk template portions only. User code and input data are excluded.",
        "SPDX-License-Identifier: MIT",
        "MIT License",
        "",
        "Copyright (C) 2007 C.H Park <execunix@gmail.com>",
        "",
        "Permission is hereby granted, free of charge, to any person obtaining a copy",
        "of this software and associated documentation files (the \"Software\"), to deal",
        "in the Software without restriction, including without limitation the rights",
        "to use, copy, modify, merge, publish, distribute, sublicense, and/or sell",
        "copies of the Software, and to permit persons to whom the Software is",
        "furnished to do so, subject to the following conditions:",
        "",
        "The above copyright notice and this permission notice shall be included in all",
        "copies or substantial portions of the Software.",
        "",
        "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR",
        "IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,",
        "FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE",
        "AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER",
        "LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,",
        "OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE",
        "SOFTWARE.",
    };
    for (const char* line : lines) {
        out << prefix << (*line ? " " : "") << line << '\n';
    }
    out << '\n';
}

#endif//__extemplatenotice_p_h__
