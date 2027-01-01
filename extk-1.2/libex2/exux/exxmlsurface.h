/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exxmlsurface_h__
#define __exxmlsurface_h__

#include "exbasic.h"
#include "exsurface.h"

// The XML widget paints the empty state. Only the producer crosses threads.
class ExXmlSurface : public ExBasic {
public:
    EX_DECLARE_CLASS(ExXmlSurface);
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    const std::string& getPlaceholder() const noexcept { return placeholder; }
    void setPlaceholder(const std::string& text) { placeholder = text; changed(); }
    ExSurface::Producer producer() const noexcept { return surface.producer(); }
    bool present();

protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;

private:
    std::string placeholder;
    ExSurface surface;
    bool hasFrame = false;
};

#endif//__exxmlsurface_h__
