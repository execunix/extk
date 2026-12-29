/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exprojectview.h"
#include "exdialog.h"

#include <algorithm>
#include <utility>

namespace {

void dismissComboPopups(const std::shared_ptr<ExDoc> doc) {
    if (doc == nullptr) return;
    // In an isolated document the popups are direct children of its Screen.
    while (ExScreen* screen = doc->screen()) {
        ExWidget* popup = screen->getChildHead();
        while (popup != nullptr && !ExIsBase<ExComboPopup>(popup)) popup = popup->getBroNext();
        if (popup == nullptr) return;
        // Destruction notifies application listeners. Reacquire the tree instead
        // of walking a sibling list that they may have changed.
        (void)popup->destroy();
    }
}

} // namespace

struct ExProjectView::State {
    explicit State(ExProjectView& owner) : owner(owner) {}

    ExProjectView& owner;
    const ExProject* project = nullptr;
    ExPanel* stage = nullptr;
    ExCallback stageDestroyed{this, &State::onStageDestroyed};
    ExDialog* backdrop = nullptr;
    std::shared_ptr<ExDoc> startup;
    std::shared_ptr<ExDoc> dialog;
    std::shared_ptr<int> mounted;
    std::string activeDialog;
    int32 dialogW = 0;
    int32 dialogH = 0;
    uint64 dialogRevision = 0;

    void clear() {
        mounted.reset();
        project = nullptr;
        stage = nullptr;
        backdrop = nullptr;
        startup.reset();
        dialog.reset();
        activeDialog.clear();
    }

    uint32 onStageDestroyed(ExPanel* widget, ExCbInfo*) {
        if (stage == widget) clear();
        return Ex_Continue;
    }

    bool available() const {
        return mounted != nullptr && stage != nullptr && stage->getFlags(Ex_Destroyed) == 0U;
    }

    void unmount() {
        mounted.reset();
        if (stage != nullptr) {
            // If an ancestor is already destroying the stage, its pending
            // notification still owns the document teardown.
            (void)stage->destroy();
        }
    }

    void closeMountedDialog() {
        auto* old = std::exchange(backdrop, nullptr);
        activeDialog.clear();
        // Keep ExDoc alive while the backdrop notifies its descendants.
        const auto doc = std::move(dialog);
        if (old != nullptr) (void)old->destroy();
    }

    void bindLinks(const std::string& module, ExDoc& doc) {
        const std::weak_ptr<int> live = mounted;
        for (const auto& link : project->links) {
            if (link.module != module) continue;
            auto* widget = doc.find(link.widget);
            if (widget == nullptr) continue; // a validated project provides every link source
            widget->on(ExEvent::Click, [this, live, link](ExBasic& sender, int32) {
                if (live.expired() || sender.getFlags(Ex_Destroyed) != 0U ||
                    (activeDialog.empty() ? link.module != project->startup : link.module != activeDialog)) {
                    return;
                }
                std::string err;
                bool ok = true;
                if (link.action == ExProjectLink::Open) ok = owner.openDialog(link.target, err);
                else owner.closeDialog();
                // A user onModule callback may have reset or even deleted the view.
                if (live.expired()) return;
                if (ok) {
                    const auto notify = owner.onLink;
                    if (notify) notify(link);
                } else {
                    const auto notify = owner.onError;
                    if (notify) notify(err);
                }
            });
        }
    }

    void resizeDialog() {
        if (!available() || backdrop == nullptr || dialog == nullptr || dialog->screen() == nullptr) return;
        const int32 w = stage->getW(), h = stage->getH();
        backdrop->setArea(ExRect(0, 0, w, h));
        const int32 dw = std::min(dialogW, w), dh = std::min(dialogH, h);
        dialog->screen()->setGeometry((w - dw) / 2, (h - dh) / 2, dw, dh);
    }
};

ExProjectView::ExProjectView() : life(), state(std::make_shared<State>(*this)) {}

ExProjectView::~ExProjectView() {
    life.invalidate(); // linked receivers stop before the modules unmount
    const auto old = state;
    old->unmount();
}

bool ExProjectView::build(const ExProject& project, ExWidget* parent, std::string& err,
                          int32 width, int32 height) {
    err.clear();
    if (parent == nullptr || parent->getWindow() == nullptr || parent->getFlags(Ex_Destroyed) != 0U) {
        err = "project view needs a parent in a live window";
        return false;
    }
    const ExProjectModule* startup = project.module(project.startup);
    if (startup == nullptr || startup->kind != ExProjectModule::Window || !startup->model.ok()) {
        err = "project startup is not a valid Window";
        return false;
    }

    const int32 w = width > 0 ? width : (parent->area.w > 0 ? parent->area.w : startup->model.root->intProp("w", 0));
    const int32 h = height > 0 ? height : (parent->area.h > 0 ? parent->area.h : startup->model.root->intProp("h", 0));
    if (w <= 0 || h <= 0) {
        err = "project view needs positive dimensions";
        return false;
    }

    const ExWeakLife viewAlive = life.weak();
    const auto current = std::make_shared<State>(*this);
    current->mounted = std::make_shared<int>(0);
    const auto old = std::exchange(state, current);
    old->unmount();
    if (viewAlive.expired() || state != current || current->mounted == nullptr ||
        parent->getFlags(Ex_Destroyed) != 0U) {
        err = "project view was reset while mounting its Window";
        return false;
    }
    current->stage = ExPanel::createBound(parent, current);
    if (!current->stage->addListener(current->stageDestroyed, Ex_CbDestroyed, 0U)) {
        err = "cannot register the project stage listener";
        current->unmount();
        return false;
    }
    current->stage->setGeometry(0, 0, w, h);
    const auto doc = std::make_shared<ExDoc>();
    if (!doc->buildIsolated(startup->model, current->stage)) {
        err = "cannot build Window '" + startup->id + "': " + doc->report();
        current->unmount();
        return false;
    }
    if (!current->available()) {
        err = "project view was reset while mounting its Window";
        return false;
    }
    current->project = &project;
    current->startup = doc;
    current->bindLinks(startup->id, *doc);
    doc->screen()->setGeometry(0, 0, w, h);
    const auto notify = onModule;
    if (notify) notify(startup->id, *doc);
    return true;
}

void ExProjectView::reset() {
    const auto old = state;
    old->unmount();
}

void ExProjectView::resize(int32 w, int32 h) {
    const auto current = state;
    if (!current->available() || w <= 0 || h <= 0) return;
    if (w == current->stage->getW() && h == current->stage->getH()) return;
    dismissComboPopups(current->startup);
    if (!current->available()) return;
    dismissComboPopups(current->dialog);
    if (!current->available()) return;
    current->stage->setGeometry(0, 0, w, h);
    if (current->startup && current->startup->screen()) current->startup->screen()->setGeometry(0, 0, w, h);
    current->resizeDialog();
}

const std::string& ExProjectView::dialogId() const noexcept {
    return state->activeDialog;
}

bool ExProjectView::openDialog(const std::string& id, std::string& err) {
    const std::string requested = id; // may alias dialogId() or a widget's callback data
    err.clear();
    const auto current = state;
    if (!current->available() || current->project == nullptr) {
        err = "no project is mounted";
        return false;
    }
    const ExProjectModule* module = current->project->module(requested);
    if (module == nullptr || module->kind != ExProjectModule::Dialog || !module->model.ok()) {
        err = "unknown Dialog '" + requested + "'";
        return false;
    }
    if (current->activeDialog == requested) return true;

    const uint64 revision = ++current->dialogRevision;
    const auto stillOpening = [&] {
        if (current->available() && current->dialogRevision == revision) return true;
        err = "Dialog '" + requested + "' was superseded while opening";
        return false;
    };
    dismissComboPopups(current->startup);
    if (!stillOpening()) return false;
    current->closeMountedDialog();
    if (!stillOpening()) return false;

    auto* next = ExDialog::createBackdrop(current->stage);
    if (!next) {
        err = "cannot initialize dialog backdrop";
        return false;
    }
    const auto doc = std::make_shared<ExDoc>();
    const bool built = doc->buildIsolated(module->model, next);
    if (!stillOpening()) {
        if (current->available()) (void)next->destroy();
        return false;
    }
    if (!built) {
        err = "cannot build Dialog '" + requested + "': " + doc->report();
        (void)next->destroy();
        return false;
    }
    current->backdrop = next;
    current->dialog = doc;
    current->activeDialog = requested;
    current->dialogW = doc->screen()->getW();
    current->dialogH = doc->screen()->getH();
    current->resizeDialog();
    current->bindLinks(requested, *doc);

    // Share modal focus, pointer cancellation and focus restoration with native dialogs.
    const std::weak_ptr<State> weak = current;
    if (!next->openInline(nullptr, [weak, next](bool) {
        const auto mounted = weak.lock();
        if (mounted && mounted->backdrop == next) mounted->closeMountedDialog();
    })) {
        if (stillOpening()) {
            current->closeMountedDialog();
            err = "cannot open Dialog '" + requested + "'";
        }
        return false;
    }
    if (!stillOpening() || current->backdrop != next) return false;

    const auto notify = onModule;
    if (notify) notify(requested, *doc);
    return true;
}

void ExProjectView::closeDialog() {
    const auto current = state;
    ++current->dialogRevision;
    current->closeMountedDialog();
}

ExBasic* ExProjectView::find(const std::string& module, const std::string& widget) const {
    if (!state->available() || state->project == nullptr) return nullptr;
    if (module == state->project->startup && state->startup) return state->startup->find(widget);
    if (module == state->activeDialog && state->dialog) return state->dialog->find(widget);
    return nullptr;
}
