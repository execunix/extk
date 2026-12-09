/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etprojectview.h"

#include <algorithm>
#include <utility>

namespace {

class DialogBackdrop final : public EtWidget {
public:
    static DialogBackdrop* create(ExWidget* parent, int32 w, int32 h) {
        auto* backdrop = new DialogBackdrop();
        (void)backdrop->setFlags(Ex_FreeMemory | Ex_Selectable);
        backdrop->uiInit(parent);
        backdrop->setBg(0x99000000U);
        backdrop->setGeometry(0, 0, w, h);
        return backdrop;
    }

    bool isSelectable(const ExPoint& pt) override {
        // Honor ancestor clipping while using current geometry, even before the
        // next render computes the normal input extents.
        int64 x = 0, y = 0;
        for (const ExWidget* w = this; w != nullptr && !w->isClassDisjoint(); w = w->getParent()) {
            x += w->area.x;
            y += w->area.y;
        }
        for (const ExWidget* w = this; w != nullptr; w = w->getParent()) {
            if (!w->isFlagVisible() || pt.x < x || pt.y < y || pt.x - x >= w->area.w || pt.y - y >= w->area.h) {
                return false;
            }
            if (w->isClassDisjoint()) break;
            x -= w->area.x;
            y -= w->area.y;
        }
        return true;
    }
};

void dismissComboPopups(const std::shared_ptr<EtDoc> doc) {
    if (doc == nullptr) return;
    // In an isolated document the popups are direct children of its Screen.
    while (EtScreen* screen = doc->screen()) {
        ExWidget* popup = screen->getChildHead();
        while (popup != nullptr && !ExIsBase<EtComboPopup>(popup)) popup = popup->getBroNext();
        if (popup == nullptr) return;
        // Destruction notifies application listeners. Reacquire the tree instead
        // of walking a sibling list that they may have changed.
        (void)popup->destroy();
    }
}

} // namespace

struct EtProjectView::State {
    explicit State(EtProjectView& owner) : owner(owner) {}

    struct Stage final : EtPanel {
        explicit Stage(const std::shared_ptr<State>& state) : keepAlive(state) {}

        static Stage* create(ExWidget* parent, const std::shared_ptr<State>& state) {
            auto* stage = new Stage(state);
            (void)stage->setFlags(Ex_FreeMemory);
            stage->uiInit(parent);
            return stage;
        }

        // Even when a descendant's destruction callback resets or deletes the
        // view, keep the state and EtDoc listeners alive until the stage is notified.
        std::shared_ptr<State> keepAlive;
    };

    EtProjectView& owner;
    const EtProject* project = nullptr;
    EtPanel* stage = nullptr;
    DialogBackdrop* backdrop = nullptr;
    std::shared_ptr<EtDoc> startup;
    std::shared_ptr<EtDoc> dialog;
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

    uint32 onStageDestroyed(EtPanel* widget, ExCbInfo*) {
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
        // Keep EtDoc alive while the backdrop notifies its descendants.
        const auto doc = std::move(dialog);
        if (old != nullptr) (void)old->destroy();
    }

    void bindLinks(const std::string& module, EtDoc& doc) {
        const std::weak_ptr<int> live = mounted;
        for (const auto& link : project->links) {
            if (link.module != module) continue;
            auto* widget = doc.find(link.widget);
            if (widget == nullptr) continue; // a validated project provides every link source
            widget->on(EtEvent::Click, [this, live, link](EtWidget& sender, int32) {
                if (live.expired() || sender.getFlags(Ex_Destroyed) != 0U ||
                    (activeDialog.empty() ? link.module != project->startup : link.module != activeDialog)) {
                    return;
                }
                std::string err;
                bool ok = true;
                if (link.action == EtProjectLink::Open) ok = owner.openDialog(link.target, err);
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
        backdrop->setGeometry(0, 0, w, h);
        const int32 dw = std::min(dialogW, w), dh = std::min(dialogH, h);
        dialog->screen()->setGeometry((w - dw) / 2, (h - dh) / 2, dw, dh);
    }
};

EtProjectView::EtProjectView() : lifetime(std::make_shared<int>(0)), state(std::make_shared<State>(*this)) {}

EtProjectView::~EtProjectView() {
    lifetime.reset();
    const auto old = state;
    old->unmount();
}

bool EtProjectView::build(const EtProject& project, ExWidget* parent, std::string& err,
                          int32 width, int32 height) {
    err.clear();
    if (parent == nullptr || parent->getWindow() == nullptr || parent->getFlags(Ex_Destroyed) != 0U) {
        err = "project view needs a parent in a live window";
        return false;
    }
    const EtProjectModule* startup = project.module(project.startup);
    if (startup == nullptr || startup->kind != EtProjectModule::Window || !startup->model.ok()) {
        err = "project startup is not a valid Window";
        return false;
    }

    const int32 w = width > 0 ? width : (parent->area.w > 0 ? parent->area.w : startup->model.root->intProp("w", 0));
    const int32 h = height > 0 ? height : (parent->area.h > 0 ? parent->area.h : startup->model.root->intProp("h", 0));
    if (w <= 0 || h <= 0) {
        err = "project view needs positive dimensions";
        return false;
    }

    const std::weak_ptr<int> viewAlive = lifetime;
    const auto current = std::make_shared<State>(*this);
    current->mounted = std::make_shared<int>(0);
    const auto old = std::exchange(state, current);
    old->unmount();
    if (viewAlive.expired() || state != current || current->mounted == nullptr ||
        parent->getFlags(Ex_Destroyed) != 0U) {
        err = "project view was reset while mounting its Window";
        return false;
    }
    current->stage = State::Stage::create(parent, current);
    current->stage->addListener(current.get(), &State::onStageDestroyed, Ex_CbDestroyed, 0U);
    current->stage->setGeometry(0, 0, w, h);
    const auto doc = std::make_shared<EtDoc>();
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

void EtProjectView::reset() {
    const auto old = state;
    old->unmount();
}

void EtProjectView::resize(int32 w, int32 h) {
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

const std::string& EtProjectView::dialogId() const {
    return state->activeDialog;
}

bool EtProjectView::openDialog(const std::string& id, std::string& err) {
    const std::string requested = id; // may alias dialogId() or a widget's callback data
    err.clear();
    const auto current = state;
    if (!current->available() || current->project == nullptr) {
        err = "no project is mounted";
        return false;
    }
    const EtProjectModule* module = current->project->module(requested);
    if (module == nullptr || module->kind != EtProjectModule::Dialog || !module->model.ok()) {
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

    auto* next = DialogBackdrop::create(current->stage, current->stage->getW(), current->stage->getH());
    const auto doc = std::make_shared<EtDoc>();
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

    // Any press or capture began before the new modal layer existed. It must not
    // receive a delayed release or move through the overlay.
    ExWindow* window = next->getWindow();
    if (auto* pressed = window->getPressed()) {
        (void)pressed->setFlags(Ex_ButPressed, 0U);
        (void)pressed->damage();
        window->setPressed(nullptr);
    }
    window->setCapture(nullptr);
    window->giveFocus(next);
    if (!stillOpening()) return false;

    const auto notify = onModule;
    if (notify) notify(requested, *doc);
    return true;
}

void EtProjectView::closeDialog() {
    const auto current = state;
    ++current->dialogRevision;
    current->closeMountedDialog();
}

EtWidget* EtProjectView::find(const std::string& module, const std::string& widget) const {
    if (!state->available() || state->project == nullptr) return nullptr;
    if (module == state->project->startup && state->startup) return state->startup->find(widget);
    if (module == state->activeDialog && state->dialog) return state->dialog->find(widget);
    return nullptr;
}
