/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extextdraw_p_h__
#define __extextdraw_p_h__

#include "extextlayout_p.h"
#include <utility>

// One unwrapped line at the selected face and size. The owner keeps its
// font alive. Position, alignment, clipping and color are applied at draw time.
template<class Layout>
class ExTextLineCache {
    Layout line;
    std::string text;
    const void* face = nullptr;
    float64 size = 0.;
    uint64 revision = 0;
public:
    template<class Context>
    const Layout* shape(Context* cr, std::string_view value, const void* font, float64 pixels) {
        const uint64 current = exTextFontRevision();
        if (font && face == font && size == pixels && revision == current && text == value) return &line;
        face = nullptr;
        if (!line.shape(cr, value)) return nullptr;
        text = value;
        size = pixels;
        revision = current;
        face = font;
        return &line;
    }
};

// Retain only the current viewport. A row follows its data index across
// scrolls, even when a different child widget paints it. Very long strings
// still render in full, without keeping their glyph buffers in every slot.
template<class Layout>
class ExTextRowCache {
    std::vector<ExTextLineCache<Layout>> slots;
public:
    static constexpr size_t maxBytes = 4096;

    ExTextLineCache<Layout>* slot(size_t index, size_t count, std::string_view text) {
        if (count != slots.size()) slots.resize(count);
        if (count == 0 || text.empty() || text.size() > maxBytes) return nullptr;
        return &slots[index % count];
    }
};

// The line already contains the full text. On success it holds the exact
// spelling returned to the caller, ready for drawing with the same font.
inline std::string exEllipsizeText(ExglCtx* gc, ExTextLayout& line, std::string_view text,
                                  float64 width, std::string_view suffix) {
    ExTextLayout tail;
    if (!tail.shape(gc, suffix) || tail.width() > width) return {};
    const float64 available = width - tail.width();
    size_t end = line.byteAt(available);
    if (end && line.xAt(end) > available) end = exPrevGrapheme(text, end);

    // Kerning or a ligature at the cut can change the last advance.
    std::string fitted;
    fitted.reserve(end + suffix.size());
    while (end) {
        fitted.assign(text.data(), end);
        fitted.append(suffix);
        if (line.shape(gc, fitted) && line.width() <= width) return fitted;
        const size_t prev = exPrevGrapheme(text, end);
        if (prev >= end) break;
        end = prev;
    }
    line = std::move(tail);
    return std::string(suffix);
}

template<class Layout, class Context, class Source>
inline void exDrawText(Context* cr, const Layout& line, const ExglRect& box, uint32 flags, Source&& source) {
    const auto at = line.align(cr, box, flags);
    source();
    line.draw(cr, at.x, at.y);
}

template<class Layout, class Context, class Draw>
inline void exWithTextLine(Context* cr, std::string_view text, ExTextLineCache<Layout>* cache,
                           const void* face, float64 size, Draw&& draw) {
    if (cache) {
        if (const auto* line = cache->shape(cr, text, face, size)) draw(*line);
        return;
    }
    Layout line;
    if (line.shape(cr, text)) draw(line);
}

template<class Layout, class Context, class Source>
inline void exDrawText(Context* cr, std::string_view text, const ExglRect& box, uint32 flags,
                       Source source, ExTextLineCache<Layout>* cache = nullptr,
                       const void* face = nullptr, float64 size = 0.) {
    exWithTextLine(cr, text, cache, face, size, [&](const Layout& line) {
        exDrawText(cr, line, box, flags, source);
    });
}

#endif//__extextdraw_p_h__
