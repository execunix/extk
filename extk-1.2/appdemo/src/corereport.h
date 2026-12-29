/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __corereport_h__
#define __corereport_h__

#include "../../appcore/src/protocol.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdio>
#include <iterator>
#include <string_view>

// Only consume the self-test records. Debug builds also print diagnostic lines.
struct CoreReport {
    enum Verdict { Pass, Fail, Skip };
    struct Row {
        char name[16]{};
        Verdict verdict = Pass;
        char duration[16]{};
    };
    static constexpr size_t TestCount = std::size(core::SelfTests);
    std::array<Row, TestCount> rows{};
    size_t used = 0;
    unsigned counts[3]{};
    bool complete = false;

    void read(std::string_view output, int exitCode) {
        *this = {};
        std::string_view summary;
        std::array<bool, TestCount> seen{};
        while (!output.empty()) {
            const auto end = output.find('\n');
            auto line = output.substr(0, end);
            output.remove_prefix(end == output.npos ? output.size() : end + 1);
            if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
            if (line.substr(0, 8) == "SUMMARY ") {
                if (!summary.empty() || used != rows.size()) return;
                summary = line;
                continue;
            }
            const auto prefix = line.substr(0, 5);
            if (prefix != "PASS " && prefix != "FAIL " && prefix != "SKIP ") continue;
            line.remove_prefix(5);
            const auto name = line.substr(0, line.find(' '));
            const auto found = std::find(std::begin(core::SelfTests), std::end(core::SelfTests), name);
            if (found == std::end(core::SelfTests) || name.size() >= sizeof(Row::name)) return;
            auto& present = seen[found - std::begin(core::SelfTests)];
            if (present) return;
            present = true;
            // Only these tests require facilities absent from the Windows self-test.
            if (prefix == "SKIP ") {
#ifdef WIN32
                if (name != "local" && name != "serial") return;
#else
                return;
#endif
            }
            Row& row = rows[used++];
            name.copy(row.name, name.size());
            row.verdict = prefix == "PASS " ? Pass : prefix == "FAIL " ? Fail : Skip;
            ++counts[row.verdict];
            const auto field = line.find(" elapsed_us=");
            if (field == line.npos || row.verdict == Skip) continue;
            const char* const first = line.data() + field + 12;
            unsigned long long us = 0;
            if (std::from_chars(first, line.data() + line.size(), us).ec == std::errc{}) {
                if (us < 1000000)
                    std::snprintf(row.duration, sizeof(row.duration), "%.1f ms", us / 1000.);
                else
                    std::snprintf(row.duration, sizeof(row.duration), "%.1f s", us / 1000000.);
            }
        }
        char expected[80];
        std::snprintf(expected, sizeof(expected), "SUMMARY pass=%u fail=%u skip=%u",
                      counts[Pass], counts[Fail], counts[Skip]);
        complete = used == rows.size() && summary == expected && exitCode == (counts[Fail] ? 1 : 0);
    }
};

#endif//__corereport_h__
