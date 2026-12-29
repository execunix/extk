/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exbutton.h"
#include <memory>

// Only ExXmlButton is registered for the XML <Button> tag.
const ExClass ExButton::klass = {
    "ExButton", "ExButton", &ExLabel::klass, nullptr, 0U, 0U, false,
    [](ExWidget* parent) -> ExBasic* { return ExButton::create(parent); },
    "selectable C++ button"
};

ExButton::ExButton() noexcept
{
    align = ExAlignCenter;
    fontSize = 15;
}

ExButton* ExButton::create(ExWidget* parent)
{
    auto button = std::make_unique<ExButton>();
    if (button->init(parent, "ExButton", "")) return nullptr;
    button->setFlags(Ex_FreeMemory);
    return button.release();
}

uint32 ExButton::init(ExWidget* parent, const char* name, const char* text, int32 id)
{
    const uint32 result = initBasic(parent, name, nullptr);
    if (result != 0U) return result;
    ExBasic::id = getName();
    this->text = text ? text : "";
    this->id = id;
    setFlags(Ex_Selectable | Ex_AutoHighlight | Ex_FocusRender);
    return result;
}

void ExButton::setText(const char* value)
{
    if (text != (value ? value : "")) {
        text = value ? value : "";
        changed();
    }
}

void ExButton::setEnabled(bool enable)
{
    setFlags(Ex_Ghost, enable ? Ex_BitFalse : Ex_BitTrue);
    damage();
}

void ExButton::paint(Exgl& cr, const Exgl::Rect& rc)
{
    const bool active = getFlags(Ex_Set | Ex_ButPressed) != 0;
    cr.fill_rect_rgba(rc, active ? Exgl::Color(.12, .34, .63) : Exgl::Color(.22, .25, .30));
    uint32 color = fg != 0U ? fg : 0xFFFFFFFFU;
    if (!isEnabled()) {
        const uint32 alpha = ((color >> 24) * 45U + 50U) / 100U;
        color = (color & 0x00FFFFFFU) | (alpha << 24);
    }
    paintContent(cr, rc, color);
    if (getFlags(Ex_Focused | Ex_PtrEntered) && rc.w > 0. && rc.h > 0.) {
        const Exgl::Color border(.5, .8, 1.);
        cr.fill_rect_rgba(rc.x, rc.y, rc.w, 1., border);
        cr.fill_rect_rgba(rc.x, rc.y + rc.h - 1, rc.w, 1., border);
        cr.fill_rect_rgba(rc.x, rc.y, 1., rc.h, border);
        cr.fill_rect_rgba(rc.x + rc.w - 1, rc.y, 1., rc.h, border);
    }
}
