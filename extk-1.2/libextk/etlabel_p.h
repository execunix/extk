/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etlabel_p_h__
#define __etlabel_p_h__

#ifdef EX_RENDER_EXGL
#include <exglfont.h>

inline void etSetLabelFont(ExCairo& cr, double size)
{
    // EXGL faces are borrowed from the immutable pack. No file is opened.
    ExCairo::Face face{};
    face.load("", ExGLFontData::strikes[0].name);
    cr.set_font(face.crf, size);
}
#else
#include "ettextlayout.h"
#include <memory>

// One slot per button or visible row. Retain the scaled font so an address
// recycled after a resource reload cannot match an unrelated glyph layout.
class EtLabelLayout {
    std::unique_ptr<cr_scaled_font_t, decltype(&cr_scaled_font_destroy)> font{nullptr, cr_scaled_font_destroy};
    std::string key;
    EtTextLayout line;
public:
    const EtTextLayout* get(cr_t* cr, std::string_view text, EtTextLayout& scratch) {
        if (!cr || cr_status(cr) != CR_STATUS_SUCCESS) return nullptr;
        // Do not retain arbitrarily large strings or glyph vectors in a row.
        if (text.size() > 256)
            return scratch.shape(cr, text) ? &scratch : nullptr;
        auto* const scaled = cr_get_scaled_font(cr);
        if (!scaled || cr_scaled_font_status(scaled) != CR_STATUS_SUCCESS) return nullptr;
        if (font.get() == scaled && key == text) return &line;
        font.reset();
        if (!line.shape(cr, text)) return nullptr;
        key.assign(text);
        font.reset(cr_scaled_font_reference(scaled));
        return &line;
    }
};
#endif

#endif//__etlabel_p_h__
