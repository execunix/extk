/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etxmlsurface_h__
#define __etxmlsurface_h__

#include "etwidget.h"
#include "etsurface.h"

// The XML widget paints the empty state. Only the producer crosses threads.
class EtXmlSurface : public EtWidget {
public:
    ET_DECLARE_CLASS(EtXmlSurface);
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    const std::string& getPlaceholder() const noexcept { return placeholder; }
    void setPlaceholder(const std::string& text) { placeholder = text; changed(); }
    EtSurface::Producer producer() const noexcept { return surface.producer(); }
    bool present();

protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;

private:
    std::string placeholder;
    EtSurface surface;
    bool hasFrame = false;
};

#endif//__etxmlsurface_h__
