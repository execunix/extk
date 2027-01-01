/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <new>
#include "exgl.h"
#include "eximage.h"
#include "exapp.h"

#define logdraw dprint0
#define logdra0 dprint0

#ifdef DEBUG
// test sample
static void s_fill(void* data, ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
#if 1
    if (!(canvas && canvas->isReady()))
        return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    ExglCtx::Box bx(wgtres->calcBox());

    //bx.l += 1.F;
    //bx.t += 1.F;
    //bx.r -= 1.F;
    //bx.b -= 1.F;

    gl.new_path();
    gl.move_to(bx.l, bx.t);
    gl.line_to(bx.r, bx.t);
    gl.line_to(bx.r, bx.b);
    gl.line_to(bx.l, bx.b);
    gl.close_path();

    ExglCtx::Color lc; // line color
    uint32 c = ((uint64)wgtres) & 0xffffff;
    lc.setv(ExRValue(c), ExGValue(c), ExBValue(c), 96);

    gl.set_line_width(1.f);
    gl.gc()->setLineJoin(ExglLineJoin::Round);
    gl.gc()->setLineCap(ExglLineCap::Round);
    gl.gc()->setAntialias(ExglAntialias::Gray);
    gl.set_source_rgba(lc.r, lc.g, lc.b, lc.a);
    gl.stroke();
    gl.restoreDraw();
#else // deprecated
    HWND hwnd = wgtres->getWindow()->getHwnd();
    HDC hdc = GetDC(hwnd ? hwnd : GetDesktopWindow());
    COLORREF c = ((uint64)wgtres) & 0xffffff;//RGB(0, 0, 128);
    HBRUSH hbr = CreateSolidBrush(c);
    for (int32 i = 0; i < damage->n_boxes; i++)
        FillRect(hdc, damage->boxes[i], hbr);
    DeleteObject(hbr);
#endif
}
#endif

// class ExWgtRes
//
ExWgtRes::~ExWgtRes() noexcept {
    if (name != nullptr && !nameCapacity) {
        free(name);
    }
    if (canvas != nullptr) {
        delete canvas;
    }
}

ExWgtRes::ExWgtRes() noexcept
    : ExObject()
    , name(nullptr)
    , extent(0)
    , select(0)
    , origin(0)
    , visualRgn()
    , opaqueRgn()
    , flags(Ex_Destroyed)
    , nameCapacity(0)
    , data(nullptr)
    , canvas(nullptr)
    , drawFunc()
    , area(0)
    , id(0)
    , value(0)
    , shape(0)
    , state(0)
    , style(nullptr)
    , userdata {
#if defined(_MSC_VER)
        0ull,
#else
        .u64 = { 0ull, }
#endif
    } {
#ifdef DEBUG // test
    drawFunc = ExDrawFunc(&s_fill, (void*)nullptr); // tbd
#endif
    //flags |= Ex_Opaque; // test
    flags |= Ex_Visible; // default visible
}

bool ExWgtRes::bindNameBuffer(char* buffer, size_t capacity) noexcept {
    if (name || !buffer || !capacity || capacity > UINT32_MAX) return false;
    name = buffer;
    nameCapacity = static_cast<uint32>(capacity);
    name[0] = 0;
    return true;
}

bool ExWgtRes::setName(const char* text) {
    char buf[2 * sizeof(void*) + 4];
    if (!text) {
        snprintf(buf, sizeof(buf), "%p", static_cast<void*>(this));
        text = buf;
    }
    if (nameCapacity) {
        const size_t length = strlen(text);
        if (length >= nameCapacity) return false;
        memmove(name, text, length + 1);
    } else {
        char* const copy = strdup(text);
        if (!copy) return false;
        if (name) free(name);
        name = copy;
    }
    return true;
}

ExBox& ExWgtRes::calcBox(ExBox& bx) const noexcept {
    bx.l = origin.x;
    bx.t = origin.y;
    bx.r = bx.l + area.w;
    bx.b = bx.t + area.h;
    return bx;
}

ExRect& ExWgtRes::calcRect(ExRect& rc) const noexcept {
    rc.x = origin.x;
    rc.y = origin.y;
    rc.w = area.w;
    rc.h = area.h;
    return rc;
}

// class ExWidget
//
ExWidget::~ExWidget() noexcept {
    widgetLife.invalidate();
}

ExWidget::ExWidget() noexcept
    : ExWgtRes()
    , parent(nullptr)
    , broNext(nullptr)
    , broPrev(nullptr)
    , childHead(nullptr)
    , listenerList() {
}

ExWindow* ExWidget::getWindow() const {
    for (const ExWidget* w = this; w != nullptr; w = w->parent) {
        if (w->isClassDisjoint() || ExIsBase<ExWindow>(w)) {
            return static_cast<ExWindow*>(const_cast<ExWidget*>(w));
        }
    }
    return nullptr;
}

void ExWidget::detachAll() {
    vanish(getWindow());
    for (ExWidget* w = last(); w != nullptr; w = last()) {
        dprint1("detach: %s\n", w->name);
        w->detachParent();
        if (w == this) {
            break;
        }
    }
}

void ExWidget::detachParent() {
    unlinkParent(nullptr);
}

bool ExWidget::unlinkParent(ExWidget* nextParent, bool toFront) {
    if (parent == nullptr) {
        return true;
    }
    if (getFlags(Ex_Destroyed) == 0U) {
        if (parent == nextParent) {
            // Reordering siblings changes exposure but keeps the current gesture.
            // These extents still describe the last frame, even after a pending hide.
            ExRegion repair;
            for (auto* w = toFront ? getBroNext() : getBroPrev(); w;
                 w = toFront ? w->getBroNext() : w->getBroPrev()) {
                ExBox overlap(0);
                if (overlap.intersect(extent, w->extent)) {
                    repair.combine(overlap);
                }
            }
            parent->addUpdateRegion(repair);
            parent->setRebuildFlag();
        } else {
            ExWidget* const oldParent = parent;
            vanish(getWindow());
            if (parent != oldParent || getFlags(Ex_Destroyed) != 0U) {
                return false; // a focus callback already moved or destroyed us
            }
        }
    }
    ExWidget* next = nullptr;
    if (broNext != this) {
        broNext->broPrev = broPrev;
        broPrev->broNext = broNext;
        next = broNext;
    }
    if (parent->childHead == this) {
        parent->childHead = next;
    }
    parent = broNext = broPrev = nullptr;
    return true;
}

void ExWidget::attachHead(ExWidget* child) {
    exassert(child != this);
    if (child == nullptr) {
        return;
    }
    if (childHead == child) { // already attached to the head
        return;
    }

    const bool reorder = child->parent == this;
    if (!child->unlinkParent(this, false)) {
        return;
    }

    if (childHead == nullptr) {
        child->broNext = child;
        child->broPrev = child;
    } else {
        child->broNext = childHead;
        child->broPrev = childHead->broPrev;
        childHead->broPrev->broNext = child;
        childHead->broPrev = child;
    }
    childHead = child;
    child->parent = this;
    if (!reorder) {
        child->extent.init0();
        child->flags |= Ex_Exposed;
        child->setRebuildFlag();
    }
}

void ExWidget::attachTail(ExWidget* child) {
    exassert(child != this);
    if (child == nullptr) {
        return;
    }
    if (childTail() == child) { // already attached to the tail
        return;
    }

    const bool reorder = child->parent == this;
    if (!child->unlinkParent(this, true)) {
        return;
    }

    if (childHead == nullptr) {
        childHead = child;
        child->broNext = child;
        child->broPrev = child;
    } else {
        child->broNext = childHead;
        child->broPrev = childHead->broPrev;
        childHead->broPrev->broNext = child;
        childHead->broPrev = child;
    }
    child->parent = this;
    if (!reorder) {
        child->extent.init0();
        child->flags |= Ex_Exposed;
        child->setRebuildFlag();
    }
}

ExWidget* ExWidget::seekNext(ExWidget* seek) noexcept {
    if (seek->childHead != nullptr) {
        return seek->childHead;
    }
    while (seek->parent != nullptr) {
        if (seek->broNext != seek->parent->childHead) {
            return seek->broNext;
        }
        seek = seek->parent;
    }
    return nullptr;
}

ExWidget* ExWidget::seekPrev(ExWidget* seek) noexcept {
    if (seek->parent == nullptr) { // is root ?
        return nullptr;
    }
    if (seek->parent->childHead == seek) {
        return seek->parent;
    }
    seek = seek->broPrev;
    while (seek->childHead != nullptr) {
        seek = seek->childHead->broPrev;
    }
    return seek;
}

ExWidget* ExWidget::seekLast(ExWidget* seek) noexcept { // top-most
    while (seek->childHead != nullptr) {
        seek = seek->childHead->broPrev;
    }
    return seek;
}

void ExWidget::dumpBackToFront(ExWidget* end) {
    ExWidget* w = this;
    for (; (w != nullptr) && (w != end); w = w->next()) {
        dprint1("seek name: %s\n", w->name);
    }
}

void ExWidget::dumpFrontToBack(ExWidget* end) {
    ExWidget* w = this;
    for (; (w != nullptr) && (w != end); w = w->prev()) {
        dprint1("seek name: %s\n", w->name);
    }
}

ExBox& ExWidget::getBox(ExBox& bx) const {
    bx = ExBox(getRect());
    return bx;
}

ExRect& ExWidget::getRect(ExRect& rc) const {
    ExPoint pt = area.u.pt;
    const ExWidget* w = isClassDisjoint() ? nullptr : parent;
    for (; (w != nullptr) && !w->isClassDisjoint(); w = w->parent) {
        pt += w->area.u.pt;
    }
    rc.x = pt.x;
    rc.y = pt.y;
    rc.w = area.w;
    rc.h = area.h;
    return rc;
}

uint32 ExWidget::init(ExWidget* parent, const char* name, const ExRect* area) {
    if (!setName(name)) return 1;
    if (parent) {
        parent->attachTail(this);
    }
    if (area) {
        this->area = *area;
    }
    flags |= (Ex_Exposed | Ex_Damaged);
    flags &= ~Ex_Destroyed;
    setRebuildFlag();
    return 0;
}

ExWidget* // static
ExWidget::create(ExWidget* parent, const char* name, const ExRect* area) {
    ExWidget* widget = new (std::nothrow) ExWidget();
    if (!widget)
        return nullptr;
    widget->flags |= Ex_FreeMemory;
    if (widget->init(parent, name, area)) {
        delete widget;
        return nullptr;
    }
    return widget;
}

uint32 ExWidget::destroy() {
    if (getFlags(Ex_Destroyed) != 0U) {
        return 1;
    }
    ExApp::DestroyScope scope;
    ExWindow* window = getWindow();
    while (window != nullptr) {
        vanish(window);
        if (getFlags(Ex_Destroyed) != 0U) {
            return 1; // destroyed by a focus callback
        }
        ExWindow* const owner = getWindow();
        if (owner == window) {
            break;
        }
        window = owner; // a focus callback moved us to another window
    }
    Pending destroyed;
    for (ExWidget* w = last(); w != nullptr; w = last()) {
        dprint0("destroy: %s\n", w->name);
        w->flags &= ~(Ex_Focused | Ex_PtrEntered | Ex_ButPressed);
        w->flags |= Ex_Destroyed;
        // Subtree destruction also visits windows whose destroy() was not called directly.
        if (w->isClassDisjoint()) {
            auto* owner = static_cast<ExWindow*>(w);
            owner->wgtCapture = owner->wgtEntered = owner->wgtPressed = owner->wgtFocused = nullptr;
            owner->exmsg = nullptr;
        }
        w->widgetLife.invalidate();
        w->detachParent();
        for (int i = 0; i < 2; ++i) {
            if (ExApp::button_widget[i] == w) {
                ExApp::button_widget[i] = nullptr;
            }
            if (ExApp::button_window[i] == w) {
                ExApp::button_window[i] = nullptr;
            }
        }
        destroyed.push(w->destroyNode, w);
        if (w == this) {
            break;
        }
    }
    while (auto* w = destroyed.pop()) {
        auto* owner = w->isClassDisjoint() ? static_cast<ExWindow*>(w) : nullptr;
        const HWND handle = owner ? owner->getHwnd() : None;
        w->onWidgetDestroyed();
        w->invokeListener(Ex_CbDestroyed);
        w->listenerList.unbind(nullptr); // all managed registrations
        if (owner) {
            owner->releaseHandle(handle);
        }
        if (w->getFlags(Ex_FreeMemory) || w->reclaim) {
            ExApp::addCollectWidget(w);
        }
    }
    return 0;
}

uint32 ExWidget::realize() {
    if (getFlags(Ex_Realized) != 0U) {
        return 1;
    }
    ExWidget* end = last();
    for (ExWidget* w = this; w != nullptr; w = w->next()) {
        if ((w->getFlags(Ex_Realized) == 0U) && w->isVisible()) {
            dprint1("realize: %s\n", w->name);
            w->flags |= Ex_Realized;
            w->invokeListener(Ex_CbRealized);
        }
        if (w == end) {
            break;
        }
    }
    return 0;
}

uint32 ExWidget::unrealize() {
    if (getFlags(Ex_Realized) == 0U) {
        return 1;
    }
    ExWidget* end = this;
    for (ExWidget* w = last(); w != nullptr; w = w->prev()) {
        if (w->getFlags(Ex_Realized) != 0U) {
            dprint1("unrealize: %s\n", w->name);
            w->flags &= ~Ex_Realized;
            w->invokeListener(Ex_CbUnrealized);
        }
        if (w == end) {
            break;
        }
    }
    return 0;
}

void ExWidget::addUpdateRegion(const ExRegion& rgn) {
    if (isVisible()) {
        for (ExWidget* w = this; w != nullptr; w = w->parent) {
            if (w->canvas != nullptr) {
                if (!w->canvas->isReady() && !w->isClassDisjoint()) {
                    w->resetArea(); // Retry a failed OwnGC allocation on new damage.
                }
                auto& update = w->canvas->update;
                // combine() already has a fast path for one destination rectangle.
                if (update.n_boxes <= 1 || rgn.n_boxes != 1 ||
                    update.contain(rgn.extent) != Ex_OverlapIn) {
                    update.combine(rgn);
                }
            }
        }
    }
}

void ExWidget::subUpdateRegion(const ExRegion& rgn) {
    if (isVisible()) {
        for (ExWidget* w = this; w != nullptr; w = w->parent) {
            if (w->canvas != nullptr) {
                w->canvas->update.subtract(rgn); // translated to the disjoint
            }
        }
    }
}

void ExWidget::setRebuildFlag() {
    if (isVisible()) {
        for (ExWidget* w = this; w != nullptr; w = w->parent) {
            if (w->canvas != nullptr) {
                w->flags |= Ex_Rebuild;
            }
        }
    }
}

void ExWidget::resetArea() {
    if (isVisible() && ((getFlags(Ex_Exposed) == 0U))) {
        setRebuildFlag(); // for resize
    }
    flags |= Ex_Exposed; // for show, hide, move, resize, rebuild
}

void ExWidget::setPos(const ExPoint& pos) {
    if (parent && area.u.pt == pos && origin == parent->origin + pos) {
        return;
    }
    area.u.pt = pos;
    if ((canvas != nullptr) && (parent != nullptr)) {
        exassert(getFlags(Ex_HasOwnGC) != 0U);
        if (isVisible() && ((getFlags(Ex_Exposed) == 0U))) {
            parent->setRebuildFlag(); // for move
            flags |= Ex_Exposed; // for move
        }
        return;
    }
    resetArea();
}

void ExWidget::setVisible(bool show) {
    if (!isFlagVisible() == !show) {
        return;
    }
    if (!show) {
        releaseInput(getWindow());
        // Keep the old extent until culling can subtract opaque siblings.
        setRebuildFlag();
        flags &= ~Ex_Visible;
        visualRgn.setEmpty();
    } else {
        flags |= Ex_Visible;
        setRebuildFlag();
    }
    flags |= Ex_Exposed; // mark as show or hide
    return;
}

bool ExWidget::isVisible() const {
    const ExWidget* w = this;
    for (; (w != nullptr) && w->isFlagVisible(); w = w->parent) {
        if (w->isClassDisjoint()) {
            return true;
        }
    }
    return false;
}

uint32 ExWidget::vanish(ExWindow* window) {
    if (getFlags(Ex_Destroyed) != 0U) {
        return 1;
    }
    releaseInput(window);
    // A detached widget will not be visited during culling. Repair its old
    // position even if it was hidden just before being detached.
    if (window && window != this && parent && extent.valid()) {
        parent->addUpdateRegion(ExRegion(extent));
        parent->setRebuildFlag();
    }
    return 0;
}

void ExWidget::releaseInput(ExWindow* window) {
    if (window != nullptr) {
        // Check the old window while the whole subtree is still linked.
        const auto contains = [this](const ExWidget* w) {
            for (; w != nullptr; w = w->parent) {
                if (w == this) {
                    return true;
                }
            }
            return false;
        };
        if (contains(window->wgtFocused)) {
            // Lost-focus callbacks still see the old pointer after flags change.
            if (window->wgtFocused->getFlags(Ex_Focused) == 0U) {
                window->wgtFocused = nullptr;
            } else {
                window->giveFocus(window == this ? nullptr : parent);
                if (contains(window->wgtFocused)) {
                    window->giveFocus(nullptr); // the parent refused focus
                }
            }
        }
        if (contains(window->wgtCapture)) {
            window->wgtCapture = nullptr;
        }
        if (contains(window->wgtEntered)) {
            window->wgtEntered->setFlags(Ex_PtrEntered, Ex_BitFalse);
            window->wgtEntered = nullptr;
        }
        if (contains(window->wgtPressed)) {
            window->wgtPressed->setFlags(Ex_ButPressed, Ex_BitFalse);
            window->wgtPressed = nullptr;
            if (ExApp::button_window[1] == window) {
                ExApp::but_timer.stop();
                ExApp::butRepeatCnt() = 0U;
            }
        }
    }
}

uint32 ExWidget::layout(ExRect& ar) {
    // Layout is to determine its own area relative to the parent,
    // regardless of whether it is visible or not.
    area = ar;

    //if (parent != nullptr) {
    //    origin.x = area.x + parent->origin.x;
    //    origin.y = area.y + parent->origin.y;
    //}
    ExCbInfo cbinfo(Ex_CbLayout, Ex_LayoutInit, nullptr, &ar);
    invokeListener(Ex_CbLayout, &cbinfo);

    flags |= Ex_Exposed; // mark as reset visualRgn
    setRebuildFlag();

    return 0;
}

uint32 ExWidget::damage() {
    if (!isFlagVisible()) {
        return -1;
    }
    if (canvas && getFlags(Ex_Exposed)) {
        // A moved OwnGC normally reuses its pixels unless content changed too.
        setRebuildFlag();
    }
    if ((getFlags(Ex_Damaged | Ex_Exposed) != 0U) ||
        visualRgn.empty()) {
        return 1;
    }
    flags |= Ex_Damaged;
    addUpdateRegion(visualRgn);
    return 0;
}

uint32 ExWidget::damage(const ExBox& clip) {
    if (clip.valid()) {
        addUpdateRegion(ExRegion(clip));
    }
    return 0;
}

/**
Extent Method
-------------
Invokes the Extent method of ExWidget via ExSuperClassCalcExtent().
The resulting extent is then adjusted to account for borders and margins.
The Extent method calculates the widget's opaque rectangle and determines whether
the widget's Ex_Opaque flag is set. The opaque rectangle, widget->opaqueRgn,
indicates:
    - the rectangle under which damage needn't occur if this widget is damaged
    - what should be damaged if this widget changes position or dimension
This rectangle is the area capable of obscuring any widgets beneath. Widgets
completely obscured by another widget aren't drawn.
*/
bool ExWidget::calcExtent() {
    const bool isRoot = (parent == nullptr) || isClassDisjoint();
    bool isValid = false;
    if (isRoot) { // Disjoint or HasOwnGC
        origin.x = 0;
        origin.y = 0;
    } else {
        origin.x = area.x + parent->origin.x;
        origin.y = area.y + parent->origin.y;
    }
    extent.l = origin.x;
    extent.t = origin.y;
    extent.r = origin.x + area.w;
    extent.b = origin.y + area.h;
    if (extent.valid()) {
        if (isRoot || extent.intersect(parent->extent)) {
            isValid = true;
        }
    }
    if (isValid) {
        logdraw("extent: %s [%d,%d-%dx%d]\n", getName(),
                extent.l, extent.t, extent.width(), extent.height());
    } else {
        flags &= ~(Ex_Exposed | Ex_Damaged);
        visualRgn.setEmpty();
    }
    return isValid;
}

/**
Calc Opaque Rect Method
-----------------------
Sets or clears the widget's Ex_Opaque flag based on the widget's attribute.
When the Ex_Opaque flag is set for a widget, it means the widget draws over the
entire widget extent area. This allows the widget library to be smart about redrawing
the widget, because it knows that nothing beneath the widget needs to be redrawn.
This flag is essential for creating flicker-free effects. If any part of the widget is
transparent(i.e. any widget beneath can be seen), the Ex_Opaque flag must be cleared.
*/
void
ExWidget::calcOpaque(ExRegion& opaqueAcc) {
    exassert(!extent.empty());
    visualRgn.setRect(extent);
    visualRgn.subtract(opaqueAcc);
    if (!drawFunc) {
        // if no drawFunc then it's transparent
    } else if (getFlags(Ex_Opaque) != 0U) {
        opaqueAcc.combine(extent);
    } else if (!opaqueRgn.empty()) {
        ExRegion clipRgn(extent);
        clipRgn.move(-origin);
        clipRgn.intersect(opaqueRgn);
        clipRgn.move(origin);
        opaqueAcc.combine(clipRgn);
    } else {
        // nop
    }
    logdraw("opaque: %s [%d,%d-%dx%d] visible:%d blind:%d\n", getName(),
            visualRgn.extent.l, visualRgn.extent.t,
            visualRgn.extent.width(), visualRgn.extent.height(),
            visualRgn.n_boxes, opaqueAcc.n_boxes);
}

void ExWidget::dumpImage(ExCanvas* canvas) {
    exassert(isFlagVisible() && !extent.empty());
    if (drawFunc && !visualRgn.empty()) {
        drawFunc(canvas, this, &visualRgn);
#ifdef DEBUG
        if (exDrawFuncTrap)
            exDrawFuncTrap(canvas, this, &visualRgn);
#endif
    }
    for (ExWidget* c = getChildHead(); c != nullptr; c = c->getBroNext()) {
        if (c->isFlagVisible() && !c->extent.empty()) {
            c->dumpImage(canvas);
        }
    }
}

#if 0 // deprecated...
uint32 ExWidget::dumpImage(const ExCanvas* canvas, const ExRegion& updateRgn) { // tbd
    uint32 call_cnt = 0;
    logdraw("%s(%s) enter update:%d\n", _func_, getName(), updateRgn.n_boxes);
    ExWidget* w = this;
    ExWidget* c;
    do { // back to front iterator
proc_enter:
        if (!w->isFlagVisible() || w->extent.empty()) {
            goto proc_leave; // leave to parent and goto next_child
        }
        if (w->drawFunc && !w->visualRgn.empty()) {
            if (w->getFlags(Ex_Damaged) != 0U) {
                w->damageRgn.copy(w->visualRgn);
            } else {
                w->damageRgn.copy(w->visualRgn);
                w->damageRgn.intersect(updateRgn);
            }
            if (!w->damageRgn.empty()) {
                logdraw("render: %s visible:%d damage:%d\n", w->getName(),
                        w->visualRgn.n_boxes, w->damageRgn.n_boxes);
                w->drawFunc(canvas, w, &w->damageRgn);
#ifdef DEBUG
                if (exDrawFuncTrap) {
                    exDrawFuncTrap(canvas, w, &w->damageRgn);
                }
#endif
                call_cnt++;
                if (w->getFlags(Ex_HasOwnGC) != 0U) { // tbd - tbd
                    goto proc_clear;
                }
            }
        }
        // proc done

        // back to front
        c = w->childHead;
        while (c != nullptr) {
            w = c;
            goto proc_enter;
next_child:
            c = c != w->childHead->broPrev ? c->broNext : nullptr;
        }
proc_clear:
        logdra0("render: %s clear damage\n", w->getName());
        w->flags &= ~Ex_Damaged;
        w->damageRgn.setEmpty();
proc_leave:
        if ((w == this) ||
            (w->parent == nullptr)) { // is root ?
            break;
        }
        c = w;
        w = w->parent;
        goto next_child;
    } while (false);
    return call_cnt;
}
#endif

ExWidget* ExWidget::getPointOwner(const ExPoint& pt) {
    ExWidget* w = this;
    ExWidget* c;
    do { // front to back iterator
proc_enter:
        if (!w->isFlagVisible()) {
            goto proc_leave; // leave to parent and goto next_child
        }
        // front to back
        c = w->childHead ? w->childHead->broPrev : nullptr;
        while (c != nullptr) {
            w = c;
            goto proc_enter;
next_child:
            c = c != w->childHead ? c->broPrev : nullptr;
        }
        // w is visible and ...
        if (w->isSelectable(pt)) {
            return w;
        }
        // proc done
proc_leave:
        if ((w == this) ||
            (w->parent == nullptr)) { // is root ?
            break;
        }
        c = w;
        w = w->parent;
        goto next_child;
    } while (false);
    return nullptr;
}

ExWidget* ExWidget::getSelectable(const ExPoint& pt) {
    ExWidget* w = this;
    ExWidget* c;
    do { // front to back iterator
proc_enter:
        if (!w->isFlagVisible()) {
            goto proc_leave; // leave to parent and goto next_child
        }
        // front to back
        c = w->childHead ? w->childHead->broPrev : nullptr;
        while (c != nullptr) {
            w = c;
            goto proc_enter;
next_child:
            c = c != w->childHead ? c->broPrev : nullptr;
        }
        // w is visible and ...
        if ((w->getFlags(Ex_Selectable | Ex_AutoHighlight) != 0U) &&
            w->isSelectable(pt)) {
            for (ExWidget* p = w; ; p = p->parent) {
                if (p->getFlags(Ex_Blocked) != 0U) {
                    return nullptr;
                }
                if ((p == this) ||
                    (p->parent == nullptr)) {
                    break;
                }
            }
            return w;
        }
        // proc done
proc_leave:
        if ((w == this) ||
            (w->parent == nullptr)) { // is root ?
            break;
        }
        c = w;
        w = w->parent;
        goto next_child;
    } while (false);
    return nullptr;
}

void ExWidget::setOpaqueRegion(const ExRegion& op) {
    if (opaqueRgn.equal(op)) {
        return;
    }
    opaqueRgn.copy(op);
    flags |= Ex_Exposed;
    setRebuildFlag();
}

void ExWidget::setOpaque(bool set) {
    if (!getFlags(Ex_Opaque) == !set) {
        return;
    }
    if (set) {
        flags |= Ex_Opaque;
    } else {
        flags &= ~Ex_Opaque;
    }
    flags |= Ex_Exposed;
    setRebuildFlag();
}

ExWidget* // static
ExWidget::enumBackToFront(ExWidget* begin, ExWidget* end, const ExCallback& cb, ExCbInfo* cbinfo) {
    uint32 r;
    ExCbInfo ci(0);
    if (cbinfo == nullptr) {
        cbinfo = &ci;
    }
    ExWidget* w = begin;
    ExWidget* c;
    do { // back to front iterator
proc_enter:
        cbinfo->type = Ex_CbEnumEnter;
        r = cb(w, cbinfo);
        if ((r & Ex_Break) != 0U) {
            return w;
        }
        if ((r & Ex_Discard) != 0U) { // discard proc and skip leave callback
            goto proc_leave; // leave to parent and goto next_child
        }
        // back to front
        c = w->childHead;
        while (c != nullptr) {
            w = c;
            goto proc_enter;
next_child:
            c = c != w->childHead->broPrev ? c->broNext : nullptr;
        }
        cbinfo->type = Ex_CbEnumLeave;
        r = cb(w, cbinfo);
        if ((r & Ex_Break) != 0U) {
            return w;
        }
proc_leave:
        if ((w == end) ||
            (w->parent == nullptr)) { // is root ?
            break;
        }
        c = w;
        w = w->parent;
        goto next_child;
    } while (false);
    return w;
}

ExWidget* // static
ExWidget::enumFrontToBack(ExWidget* begin, ExWidget* end, const ExCallback& cb, ExCbInfo* cbinfo) {
    uint32 r;
    ExCbInfo ci(0);
    if (cbinfo == nullptr) {
        cbinfo = &ci;
    }
    ExWidget* w = begin;
    ExWidget* c;
    do { // front to back iterator
proc_enter:
        cbinfo->type = Ex_CbEnumEnter;
        r = cb(w, cbinfo);
        if ((r & Ex_Break) != 0U) {
            return w;
        }
        if ((r & Ex_Discard) != 0U) { // discard proc and skip leave callback
            goto proc_leave; // leave to parent and goto next_child
        }
        // front to back
        c = w->childHead ? w->childHead->broPrev : nullptr;
        while (c != nullptr) {
            w = c;
            goto proc_enter;
next_child:
            c = c != w->childHead ? c->broPrev : nullptr;
        }
        cbinfo->type = Ex_CbEnumLeave;
        r = cb(w, cbinfo);
        if ((r & Ex_Break) != 0U) {
            return w;
        }
proc_leave:
        if ((w == end) ||
            (w->parent == nullptr)) { // is root ?
            break;
        }
        c = w;
        w = w->parent;
        goto next_child;
    } while (false);
    return w;
}
