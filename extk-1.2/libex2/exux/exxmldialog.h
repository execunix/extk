/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exxmldialog_h__
#define __exxmldialog_h__

#include "exdialog.h"
#include "exbasic.h"

// Editable in place. Only open() starts a modal session.
class ExXmlDialog : public ExContainer {
public:
    EX_DECLARE_CONTAINER_CLASS(ExXmlDialog);
    const std::string& getTitle() const noexcept { return title; }
    void setTitle(const std::string& text) { title = text; changed(); }
    bool open(ExWidget* initialFocus = nullptr);
    bool isActive() const;
    void accept();
    void reject();
    void setVisible(bool show) override;

protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    void onWidgetDestroyed() override;

private:
    std::string title;
    ExDialog* backdrop = nullptr;
    ExWeakLife backdropLife;
    void detachBackdrop(bool visible);
};

#endif//__exxmldialog_h__
