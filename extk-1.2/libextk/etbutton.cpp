/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etbutton.h"
#include "etcore.h"
#include "ettextlayout.h"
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
    if (getFlags(Ex_Set | Ex_ButPressed)) {
        cr_set_source_rgb(cr, 0.12, 0.34, 0.63);
    } else {
        cr_set_source_rgb(cr, 0.22, 0.25, 0.30);
    }
    cr_rectangle(cr, rect.x, rect.y, rect.w, rect.h);
    cr_fill(cr);
    if (getFlags(Ex_Focused | Ex_PtrEntered)) {
        cr_set_source_rgb(cr, 0.5, 0.8, 1.0);
        cr_set_line_width(cr, 1.);
        cr_rectangle(cr, rect.x + 0.5, rect.y + 0.5, rect.w - 1., rect.h - 1.);
        cr_stroke(cr);
    }
    if (auto* face = EtRes::get().font("")) cr_set_font_face(cr, face);
    cr_set_font_size(cr, 15.);
    EtTextLayout line;
    if (!line.shape(cr, getText())) return;
    const auto point = line.align(cr, rect);
    cr_set_source_rgba(cr, 1., 1., 1., isEnabled() ? 1. : 0.45);
    line.draw(cr, point.x, point.y);
}
