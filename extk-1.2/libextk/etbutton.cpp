/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etbutton.h"
#include "etlabel_p.h"
#ifndef EX_RENDER_EXGL
#include "etcore.h"
#endif
#include <excanvas.h>

uint32 EtButton::init(ExWidget* parent, const char* name, const char* text, int32 id)
{
    const uint32 result = ExWidget::init(parent, name, nullptr);
    label = text ? text : "";
    this->id = id;
    setFlags(Ex_Selectable | Ex_AutoHighlight | Ex_FocusRender);
    drawFunc = ExDrawFunc(this, &EtButton::draw);
    return result;
}

void EtButton::setText(const char* text)
{
    if (label != (text ? text : "")) {
        label = text ? text : "";
        damage();
    }
}

void EtButton::setEnabled(bool enable)
{
    setFlags(Ex_Ghost, enable ? Ex_BitFalse : Ex_BitTrue);
    damage();
}

void EtButton::draw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    const ExRect rect = widget->calcRect();
    const bool active = getFlags(Ex_Set | Ex_ButPressed) != 0;
    cr.fill_rect_rgba(rect, active ? ExCairo::Color(.12, .34, .63) : ExCairo::Color(.22, .25, .30));
    if (getFlags(Ex_Focused | Ex_PtrEntered)) {
#ifdef EX_RENDER_EXGL
        const ExCairo::Color border(.5, .8, 1.);
        if (!rect.empty()) {
            cr.fill_rect_rgba(rect.x, rect.y, rect.w, 1., border);
            cr.fill_rect_rgba(rect.x, rect.y + rect.h - 1, rect.w, 1., border);
            cr.fill_rect_rgba(rect.x, rect.y, 1., rect.h, border);
            cr.fill_rect_rgba(rect.x + rect.w - 1, rect.y, 1., rect.h, border);
        }
#else
        cr_set_source_rgb(cr, 0.5, 0.8, 1.0);
        cr_set_line_width(cr, 1.);
        cr_rectangle(cr, rect.x + 0.5, rect.y + 0.5, rect.w - 1., rect.h - 1.);
        cr_stroke(cr);
#endif
    }
    if (label.empty()) return;
    cr_set_source_rgba(cr, 1., 1., 1., isEnabled() ? 1. : 0.45);
#ifdef EX_RENDER_EXGL
    etSetLabelFont(cr, 15.);
    const auto point = cr.text_align(getText(), rect);
    exglText(cr, getText(), point.x, point.y);
#else
    if (auto* face = EtRes::get().font("")) cr_set_font_face(cr, face);
    cr_set_font_size(cr, 15.);
    EtTextLayout scratch;
    if (const auto* line = labelLayout.get(cr, getText(), scratch)) {
        const auto point = line->align(cr, rect);
        line->draw(cr, point.x, point.y);
    }
#endif
}
