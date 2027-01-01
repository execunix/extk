/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extextlayout_p_h__
#define __extextlayout_p_h__

#include "extextlayout.h"
#include <algorithm>
#include <functional>

bool exTextNeedsBidi(std::string_view text) noexcept;
uint64 exTextFontRevision() noexcept;

// Every shaped line or run has at least one boundary at byte zero.
// Carets round down, while the end of a preedit range rounds up.
inline size_t exTextBoundaryIndex(const std::vector<size_t>& offsets, size_t byte, bool roundUp) noexcept {
    if (byte == 0) return 0;
    if (byte >= offsets.back()) return offsets.size() - 1;
    const auto next = std::lower_bound(offsets.begin(), offsets.end(), byte);
    const size_t i = static_cast<size_t>(next - offsets.begin());
    return !roundUp && *next != byte ? i - 1 : i;
}

inline size_t exTextNearestIndex(const std::vector<double>& positions, double x) noexcept {
    if (x <= 0.) return 0;
    const auto next = std::lower_bound(positions.begin(), positions.end(), x);
    if (next == positions.end()) return positions.size() - 1;
    const size_t i = static_cast<size_t>(next - positions.begin());
    return i && x - positions[i - 1] < positions[i] - x ? i - 1 : i;
}

inline double exTextBoundaryX(const std::vector<size_t>& offsets, const std::vector<double>& positions,
                              size_t byte, bool roundUp) noexcept {
    return positions.empty() ? 0. : positions[exTextBoundaryIndex(offsets, byte, roundUp)];
}

inline size_t exTextNearestByte(const std::vector<size_t>& offsets, const std::vector<double>& positions,
                                double x) noexcept {
    return positions.empty() ? 0 : offsets[exTextNearestIndex(positions, x)];
}

// The renderer receives logical runs in visual order. Local byte offsets are
// supplied by the planner. Return the increasing logical advances at them.
// Only retain glyphs for final runs (keep), in the same order as runs.
struct ExTextPlan {
    using Block = ExTextLayout::Block;
    struct Run {
        size_t start = 0, end = 0, slot = 0;
        bool rtl = false;
        double tabWidth = 0., x = 0., baseline = 0., width = 0., height = 0., descent = 0.;
        std::vector<size_t> offsets;
        std::vector<double> positions;
    };
    using Shape = std::function<bool(Run&, std::string_view, bool keep)>;
    std::vector<Run> runs;
    std::vector<Block::Line> lines;
    double width = 0., height = 0.;
    bool layout(std::string_view text, const ExglRect& box, const Block::Options& options,
                double fontHeight, double descent, const Shape& shape,
                const std::vector<size_t>* starts = nullptr, double tabOrigin = 0.);
};

struct ExTextLayout::Paint {
    const ExTextPlan::Run& run;
    const std::vector<Block::Style>& styles;
    double left, right; // logical advances, including the overhang margin
};

#endif//__extextlayout_p_h__
