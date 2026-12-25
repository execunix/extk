/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etxmldialog_h__
#define __etxmldialog_h__

#include "etdialog.h"
#include "etwidget.h"

// Editable in place. Only open() starts a modal session.
class EtXmlDialog : public EtContainer {
public:
    ET_DECLARE_CONTAINER_CLASS(EtXmlDialog);
    const std::string& getTitle() const noexcept { return title; }
    void setTitle(const std::string& text) { title = text; changed(); }
    bool open(ExWidget* initialFocus = nullptr);
    bool isActive() const;
    void accept();
    void reject();
    void setVisible(bool show) override;

protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    void onWidgetDestroyed() override;

private:
    std::string title;
    EtDialog* backdrop = nullptr;
    ExWeakLife backdropLife;
    void detachBackdrop(bool visible);
};

#endif//__etxmldialog_h__
