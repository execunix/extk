/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exxmldialog.h"
#include <algorithm>
#include <utility>

void ExXmlDialog::paint(ExglCtx& gl, const ExglCtx::Rect& rc)
{
    paintFrame(gl, rc);
    if (!title.empty()) {
        const ExglCtx::Rect caption(rc.x + 10., rc.y, std::max(0., rc.w - 20.), std::min(32., rc.h));
        drawText(gl, title, caption, ExAlignLeft, ExAlignMiddle, textColor());
    }
}

bool ExXmlDialog::open(ExWidget* initialFocus)
{
    ExWidget* const parent = getParent();
    const auto* window = getWindow();
    if (!parent || !window || backdrop || !getEnabled() ||
        (parent != window && !ExFocusScope::available(*window, parent, 0U))) return false;

    // The backdrop shares the original parent's coordinate system. Move the
    // whole dialog so its controls, anchors and input scope stay together.
    const auto alive = lifetime();
    const bool visible = getVisible();
    const auto focusLife = initialFocus ? initialFocus->lifetime() : ExWeakLife{};
    backdrop = ExDialog::createBackdrop(parent);
    if (!backdrop) return false;
    backdropLife = backdrop->lifetime();
    backdrop->attachTail(this);
    if (alive.expired()) return false;
    if (backdropLife.expired() || getParent() != backdrop) {
        detachBackdrop(visible);
        return false;
    }
    ExWidget::setVisible(true);
    if (backdrop->openInline(focusLife.expired() ? nullptr : initialFocus, [this, alive](bool accepted) {
            if (alive.expired()) return;
            detachBackdrop(false);
            if (!alive.expired()) emit(ExEvent::Change, accepted ? 1 : 0);
        })) return true;
    if (!alive.expired()) detachBackdrop(visible);
    return false;
}

void ExXmlDialog::detachBackdrop(bool visible)
{
    ExDialog* const layer = std::exchange(backdrop, nullptr);
    if (!layer || backdropLife.expired()) return;
    ExWidget* const parent = layer->getParent();
    if (parent && getParent() == layer) {
        ExWidget::setVisible(visible);
        parent->attachTail(this);
        setGeometry(getX(), getY(), getW(), getH());
    }
    layer->destroy();
}

bool ExXmlDialog::isActive() const
{
    return backdrop && !backdropLife.expired() && backdrop->isActive();
}

void ExXmlDialog::accept()
{
    if (isActive()) backdrop->accept();
}

void ExXmlDialog::reject()
{
    if (isActive()) backdrop->reject();
}

void ExXmlDialog::setVisible(bool show)
{
    if (!show && backdrop && !backdropLife.expired()) {
        backdrop->setVisible(false);
        return;
    }
    ExWidget::setVisible(show);
}

void ExXmlDialog::onWidgetDestroyed()
{
    if (backdrop && !backdropLife.expired()) backdrop->destroy();
}
