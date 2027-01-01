/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exxmlsurface.h"

ExXmlSurface* ExXmlSurface::create(ExWidget* parent)
{
    auto* widget = new ExXmlSurface();
    widget->setFlags(Ex_FreeMemory);
    widget->uiInit(parent);
    if (widget->getFlags(Ex_Destroyed)) {
        delete widget;
        return nullptr;
    }
    if (widget->surface.init(widget) != 0U) {
        widget->destroy();
        return nullptr;
    }
    return widget;
}

void ExXmlSurface::setGeometry(int32 x, int32 y, int32 w, int32 h)
{
    ExBasic::setGeometry(x, y, w, h);
    if (surface.area.w != w || surface.area.h != h) {
        surface.setArea(ExRect(0, 0, w, h));
    }
}

bool ExXmlSurface::present()
{
    if (!surface.present()) return false;
    if (!hasFrame) {
        hasFrame = true;
        changed(); // clear placeholder under a partially transparent first frame
    }
    return true;
}

void ExXmlSurface::paint(ExglCtx& gl, const ExglCtx::Rect& rc)
{
    paintFrame(gl, rc);
    if (!hasFrame) {
        drawText(gl, placeholder, rc, ExAlignCenter, ExAlignMiddle, textColor());
    }
}
