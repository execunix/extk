/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etxmlsurface.h"

EtXmlSurface* EtXmlSurface::create(ExWidget* parent)
{
    auto* widget = new EtXmlSurface();
    widget->setFlags(Ex_FreeMemory);
    widget->uiInit(parent);
    widget->surface.init(widget);
    return widget;
}

void EtXmlSurface::setGeometry(int32 x, int32 y, int32 w, int32 h)
{
    EtWidget::setGeometry(x, y, w, h);
    if (surface.area.w != w || surface.area.h != h) {
        surface.setArea(ExRect(0, 0, w, h));
    }
}

bool EtXmlSurface::present()
{
    if (!surface.present()) return false;
    if (!hasFrame) {
        hasFrame = true;
        changed(); // clear placeholder under a partially transparent first frame
    }
    return true;
}

void EtXmlSurface::paint(ExCairo& cr, const ExCairo::Rect& rc)
{
    paintFrame(cr, rc);
    if (!hasFrame) {
        drawText(cr, placeholder, rc, EtAlignCenter, EtAlignMiddle, textColor());
    }
}
