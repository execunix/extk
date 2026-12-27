/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etwidget.h"
#include "ettextfield.h"
#include "ettextlayout.h"
#include "etxmllistview.h"
#include "etxmlsurface.h"
#include "etwidget_p.h"
#include "etlist_p.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

#ifndef M_PI // MSVC defines it only with _USE_MATH_DEFINES
#define M_PI 3.14159265358979323846
#endif

// Property table helpers. Each entry binds an XML attribute to a typed getter/setter pair.
//
#define ET_P_INT(C, nm, GET, SET, mn, mx, def, ds) \
    { nm, EtType::Int, def, nullptr, nullptr, mn, mx, #SET, \
      [](EtWidget* w, const EtValue& v) { static_cast<C*>(w)->SET(static_cast<int32>(v.i)); }, \
      [](const EtWidget* w) { return EtValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }
#define ET_P_BOOL(C, nm, GET, SET, def, ds) \
    { nm, EtType::Boolean, def, nullptr, nullptr, 0, 1, #SET, \
      [](EtWidget* w, const EtValue& v) { static_cast<C*>(w)->SET(v.i != 0); }, \
      [](const EtWidget* w) { return EtValue::ofInt(static_cast<const C*>(w)->GET() ? 1 : 0); }, ds }
#define ET_P_COLOR(C, nm, GET, SET, def, ds) \
    { nm, EtType::Color, def, nullptr, nullptr, 0, 0, #SET, \
      [](EtWidget* w, const EtValue& v) { static_cast<C*>(w)->SET(static_cast<uint32>(v.i)); }, \
      [](const EtWidget* w) { return EtValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }
#define ET_P_STR(C, T, nm, GET, SET, def, ds) \
    { nm, T, def, nullptr, nullptr, 0, 0, #SET, \
      [](EtWidget* w, const EtValue& v) { static_cast<C*>(w)->SET(v.s); }, \
      [](const EtWidget* w) { return EtValue::ofStr(static_cast<const C*>(w)->GET()); }, ds }
#define ET_P_ENUM(C, nm, GET, SET, names, cpps, def, ds) \
    { nm, EtType::Enum, def, names, cpps, 0, 0, #SET, \
      [](EtWidget* w, const EtValue& v) { static_cast<C*>(w)->SET(static_cast<int32>(v.i)); }, \
      [](const EtWidget* w) { return EtValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }
#define ET_P_FLAGS(C, nm, GET, SET, names, cpps, def, ds) \
    { nm, EtType::Flags, def, names, cpps, 0, 0, #SET, \
      [](EtWidget* w, const EtValue& v) { static_cast<C*>(w)->SET(static_cast<uint32>(v.i)); }, \
      [](const EtWidget* w) { return EtValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }

#define ET_DEFINE_CREATE(Cls)                 \
    Cls* Cls::create(ExWidget* parent) {        \
        Cls* w = new Cls();                     \
        (void)w->setFlags(Ex_FreeMemory);       \
        w->uiInit(parent);                      \
        return w;                               \
    }

static const char* const kHAlignNames[] = { "left", "center", "right", nullptr };
static const char* const kHAlignCpp[] = { "EtAlignLeft", "EtAlignCenter", "EtAlignRight", nullptr };
static const char* const kVAlignNames[] = { "top", "middle", "bottom", nullptr };
static const char* const kVAlignCpp[] = { "EtAlignTop", "EtAlignMiddle", "EtAlignBottom", nullptr };
static const char* const kFitNames[] = { "none", "stretch", "contain", "center", nullptr };
static const char* const kFitCpp[] = { "EtFitNone", "EtFitStretch", "EtFitContain", "EtFitCenter", nullptr };
static const char* const kAnchorNames[] = { "left", "right", "top", "bottom", nullptr };
static const char* const kAnchorCpp[] = {
    "EtAnchorLeft", "EtAnchorRight", "EtAnchorTop", "EtAnchorBottom", nullptr
};

// EtWidget
//
static const EtProp kWidgetProps[] = {
    ET_P_STR(EtWidget, EtType::String, "id", getId, setId, nullptr,
               "unique name; becomes the member name in generated code"),
    ET_P_INT(EtWidget, "x", getX, setX, -32768, 32767, "0", "left, relative to the parent"),
    ET_P_INT(EtWidget, "y", getY, setY, -32768, 32767, "0", "top, relative to the parent"),
    ET_P_INT(EtWidget, "w", getW, setW, 0, 32767, "0", "width"),
    ET_P_INT(EtWidget, "h", getH, setH, 0, 32767, "0", "height"),
    ET_P_FLAGS(EtWidget, "anchor", getAnchor, setAnchor, kAnchorNames, kAnchorCpp, "left,top",
               "edges pinned to the parent; opposing edges stretch the widget"),
    ET_P_BOOL(EtWidget, "visible", getVisible, setVisible, "true", "shown or hidden"),
    ET_P_BOOL(EtWidget, "enabled", getEnabled, setEnabled, "true", "accepts input"),
    ET_P_COLOR(EtWidget, "bg", getBg, setBg, "transparent", "background color"),
    ET_P_COLOR(EtWidget, "fg", getFg, setFg, "theme", "text/foreground color"),
    ET_P_COLOR(EtWidget, "borderColor", getBorderColor, setBorderColor, "theme", "border color"),
    ET_P_INT(EtWidget, "borderWidth", getBorderWidth, setBorderWidth, 0, 64, "0", "border width"),
    ET_P_INT(EtWidget, "radius", getRadius, setRadius, 0, 1024, "0", "corner radius"),
    ET_P_STR(EtWidget, EtType::Font, "font", getFont, setFont, "default", "font resource id"),
    ET_P_INT(EtWidget, "fontSize", getFontSize, setFontSize, 0, 512, "theme", "font size in pixels"),
};

const EtClass EtWidget::klass = {
    "Widget", "EtWidget", nullptr, kWidgetProps, sizeof(kWidgetProps) / sizeof(kWidgetProps[0]),
    0U, false, nullptr, "abstract base of all widgets"
};

EtWidget::Hook EtWidget::globalHook;
bool EtWidget::debugOutline = false;

EtWidget::EtWidget() noexcept
    : ExWidget(), bg(0U), fg(0U), borderColor(0U), borderWidth(0), radius(0)
    , fontSize(0), anchor(EtAnchorLeft | EtAnchorTop), anchorLeft(0), anchorRight(0)
    , anchorTop(0), anchorBottom(0), anchorArea(0, 0, 0, 0), anchorParent(nullptr)
    , applyingAnchor(false) {
}

EtWidget::~EtWidget() noexcept = default;

void EtWidget::uiInit(ExWidget* parent) {
    if (parent != nullptr && ExIsBase<EtWidget>(parent)) {
        resourceScope = static_cast<EtWidget*>(parent)->resourceScope;
    }
    ExRect rc(0, 0, 0, 0);
    (void)ExWidget::init(parent, uiClass()->tag, &rc);
    drawFunc = ExDrawFunc(this, &EtWidget::onDraw);
    if (getFlags(Ex_Selectable)) {
        setFlags(Ex_FocusRender);
        link(this, &EtWidget::onActivate, Ex_CbKeyPress);
        link(this, &EtWidget::onActivate, Ex_CbKeyRepeat);
    }
    link(this, &EtWidget::onActivate, Ex_CbActivate);
}

bool EtWidget::setProp(const char* name, const std::string& text, std::string& err) {
    const EtProp* prop = uiClass()->findProp(name);
    if (prop == nullptr) {
        err = std::string("unknown property '") + name + "' for " + uiClass()->tag;
        return false;
    }
    EtValue v;
    if (!etParseValue(*prop, text, v, err)) {
        return false;
    }
    prop->set(this, v);
    return true;
}

bool EtWidget::getProp(const char* name, std::string& out) const {
    const EtProp* prop = uiClass()->findProp(name);
    if (prop == nullptr) {
        return false;
    }
    out = etFormatValue(*prop, prop->get(this));
    return true;
}

namespace {

int32 clampPosition(int64 value) noexcept {
    return static_cast<int32>(std::max<int64>(std::numeric_limits<int32>::min(),
                                               std::min<int64>(std::numeric_limits<int32>::max(), value)));
}

int32 clampSize(int64 value) noexcept {
    return static_cast<int32>(std::max<int64>(0, std::min<int64>(std::numeric_limits<int32>::max(), value)));
}

} // namespace

void EtWidget::setAnchor(uint32 v) {
    v &= EtAnchorLeft | EtAnchorRight | EtAnchorTop | EtAnchorBottom;
    if (anchor != v) {
        anchor = v;
        if (parent != nullptr) syncAnchorMargins(parent->area.w, parent->area.h, true);
    }
}

void EtWidget::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    if (area.x != x || area.y != y || area.w != w || area.h != h) {
        setArea(ExRect(x, y, w, h));
    }
    if (!applyingAnchor && parent != nullptr) {
        syncAnchorMargins(parent->area.w, parent->area.h);
    }
}

void EtWidget::syncAnchorMargins(int32 parentW, int32 parentH, bool force) {
    // ExWidget can change the rectangle without going through setGeometry().
    // Rebase only the edited axes so an untouched axis can recover after clamping to zero.
    const bool newBaseline = force || anchorParent != parent;
    if (newBaseline || anchorArea.x != area.x || anchorArea.w != area.w) {
        anchorLeft = area.x;
        anchorRight = static_cast<int64>(parentW) - area.x - area.w;
    }
    if (newBaseline || anchorArea.y != area.y || anchorArea.h != area.h) {
        anchorTop = area.y;
        anchorBottom = static_cast<int64>(parentH) - area.y - area.h;
    }
    anchorArea = area;
    anchorParent = parent;
}

void EtWidget::setGeometryFromAnchor(int32 x, int32 y, int32 w, int32 h) {
    const bool wasApplyingAnchor = applyingAnchor;
    applyingAnchor = true;
    setGeometry(x, y, w, h); // virtual: containers also lay out their own children
    applyingAnchor = wasApplyingAnchor;
    anchorArea = area; // a layout result, even if clamped, is not an authored edit
}

void EtWidget::applyAnchorLayout(int32 oldParentW, int32 oldParentH, int32 parentW, int32 parentH) {
    syncAnchorMargins(oldParentW, oldParentH);
    int32 x = area.x;
    int32 y = area.y;
    int32 w = area.w;
    int32 h = area.h;
    if ((anchor & (EtAnchorLeft | EtAnchorRight)) == (EtAnchorLeft | EtAnchorRight)) {
        x = clampPosition(anchorLeft);
        w = clampSize(static_cast<int64>(parentW) - anchorLeft - anchorRight);
    } else if ((anchor & EtAnchorLeft) != 0U) {
        x = clampPosition(anchorLeft);
    } else if ((anchor & EtAnchorRight) != 0U) {
        x = clampPosition(static_cast<int64>(parentW) - anchorRight - w);
    }
    if ((anchor & (EtAnchorTop | EtAnchorBottom)) == (EtAnchorTop | EtAnchorBottom)) {
        y = clampPosition(anchorTop);
        h = clampSize(static_cast<int64>(parentH) - anchorTop - anchorBottom);
    } else if ((anchor & EtAnchorTop) != 0U) {
        y = clampPosition(anchorTop);
    } else if ((anchor & EtAnchorBottom) != 0U) {
        y = clampPosition(static_cast<int64>(parentH) - anchorBottom - h);
    }
    setGeometryFromAnchor(x, y, w, h);
}

void EtContainer::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    const int32 oldW = getW();
    const int32 oldH = getH();
    EtWidget::setGeometry(x, y, w, h);
    if (oldW == w && oldH == h) {
        return;
    }

    for (ExWidget* raw = getChildHead(); raw != nullptr; raw = raw->getBroNext()) {
        if (auto* child = etDocumentChild(raw)) {
            if (child != raw) raw->setArea(ExRect(0, 0, w, h));
            child->applyAnchorLayout(oldW, oldH, w, h);
        }
    }
}

void EtWidget::setEnabled(bool v) {
    if ((getFlags(Ex_Blocked) == 0U) == v) return;
    setFlags(Ex_Blocked, v ? Ex_BitFalse : Ex_BitTrue);
    changed();
    // Revoke capture, repeat and focus even when an ancestor is disabled mid-gesture.
    if (!v) (void)vanish(getWindow());
}

void EtWidget::changed() {
    updateOpaque();
    (void)damage();
}

void EtWidget::updateOpaque() {
    const bool opaque = ((bg >> 24) == 0xFFU) && (radius == 0) && !ExIsBase<EtXmlButton>(this);
    if (opaque != (getFlags(Ex_Opaque) != 0U)) {
        setOpaque(opaque);
        resetArea(); // the region behind this widget changed: let ExRender recompute visibility
    }
}

void EtWidget::emit(EtEvent ev, int32 value) {
    if (getFlags(Ex_Destroyed)) return;
    if (globalHook) {
        const auto alive = lifetime();
        const auto hook = globalHook;
        hook(*this, ev, value);
        if (alive.expired()) return;
    }
    // The callback can replace itself or destroy its sender while it runs.
    const auto h = handlers[static_cast<int>(ev)];
    if (h) (*h)(*this, value);
}

// Preserve the caller's const qualification throughout the subtree.
template <typename Widget>
static Widget* findWidgetById(Widget& root, const std::string& id) {
    if (root.getId() == id) {
        return &root;
    }
    for (auto* child = root.getChildHead(); child; child = child->getBroNext()) {
        if (auto* widget = etDocumentChild(child)) {
            if (auto* match = widget->findById(id)) {
                return match;
            }
        }
    }
    return nullptr;
}

EtWidget* EtWidget::findById(const std::string& wid) {
    return findWidgetById(*this, wid);
}

const EtWidget* EtWidget::findById(const std::string& wid) const {
    return findWidgetById(*this, wid);
}

void EtWidget::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    const ExCairo::Rect rc(wgtres->calcRect());
    paint(cr, rc);
    if (getFlags(Ex_FocusRender) && getFlags(Ex_Focused) && getWindow() &&
        getWindow()->getFocused() == this && rc.w > 4. && rc.h > 4.) {
        const ExCairo::Rect ring(rc.x + 1., rc.y + 1., rc.w - 2., rc.h - 2.);
        strokeRoundRect(cr.cr(), ring, radius > 0 ? radius : EtTheme::get().radius, 1.5, 0xFF80CCFFU);
    }
    if (debugOutline) {
        cr_t* c = cr.cr();
        cr_set_source_rgba(c, 1., 0., 1., .8);
        cr_set_line_width(c, 1.);
        cr_rectangle(c, rc.x + .5, rc.y + .5, rc.w - 1., rc.h - 1.);
        cr_stroke(c);
    }
}

uint32 EtWidget::onActivate(EtWidget* w, ExCbInfo* cbinfo) {
    auto* window = getWindow();
    if (!window || !ExFocusScope::available(*window, this, 0U)) return Ex_Continue;
    if (cbinfo->type == Ex_CbButPress && getFlags(Ex_Selectable)) {
        const auto alive = lifetime();
        window->giveFocus(this);
        if (alive.expired() || window->getFocused() != this) return Ex_Continue;
    }
    if (cbinfo->type == Ex_CbActivate && cbinfo->exmsg &&
        (cbinfo->exmsg->flag & Ex_PtrCancelled)) return Ex_Continue;
    return onInput(cbinfo);
}

void EtWidget::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    paintFrame(cr, rc);
}

uint32 EtWidget::onInput(ExCbInfo* cbinfo) {
    return Ex_Continue;
}

ExCairo::Color EtWidget::toColor(uint32 argb) noexcept {
    return ExCairo::Color(FD8V((argb >> 16) & 0xFFU), FD8V((argb >> 8) & 0xFFU),
                          FD8V(argb & 0xFFU), FD8V(argb >> 24));
}

static void setSource(cr_t* cr, uint32 argb) {
    cr_set_source_rgba(cr, FD8V((argb >> 16) & 0xFFU), FD8V((argb >> 8) & 0xFFU),
                       FD8V(argb & 0xFFU), FD8V(argb >> 24));
}

static uint32 shade(uint32 argb, float64 k) { // k < 0 darker, k > 0 lighter
    uint32 out = argb & 0xFF000000U;
    for (int sh = 0; sh <= 16; sh += 8) {
        float64 c = static_cast<float64>((argb >> sh) & 0xFFU);
        c = (k < 0.) ? c * (1. + k) : c + (255. - c) * k;
        out |= (static_cast<uint32>(c + .5) & 0xFFU) << sh;
    }
    return out;
}

uint32 EtWidget::textColor() const noexcept {
    if (!getEnabled()) {
        return EtTheme::get().textDim;
    }
    return (fg != 0U) ? fg : EtTheme::get().text;
}

const EtRes& EtWidget::resources() const {
    return resourceScope ? *resourceScope : EtRes::get();
}

cr_font_face_t* EtWidget::fontFace() const {
    return resources().font(font);
}

float64 EtWidget::fontPx() const noexcept {
    return static_cast<float64>((fontSize > 0) ? fontSize : EtTheme::get().fontSize);
}

void EtWidget::pathRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad) const {
    rad = std::min(rad, std::min(r.w, r.h) / 2.);
    if (rad <= 0.) {
        cr_rectangle(cr, r.x, r.y, r.w, r.h);
        return;
    }
    const float64 x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h;
    cr_new_sub_path(cr);
    cr_arc(cr, x1 - rad, y0 + rad, rad, -M_PI / 2., 0.);
    cr_arc(cr, x1 - rad, y1 - rad, rad, 0., M_PI / 2.);
    cr_arc(cr, x0 + rad, y1 - rad, rad, M_PI / 2., M_PI);
    cr_arc(cr, x0 + rad, y0 + rad, rad, M_PI, 3. * M_PI / 2.);
    cr_close_path(cr);
}

void EtWidget::fillRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad, uint32 argb) const {
    if ((argb >> 24) == 0U) {
        return;
    }
    cr_new_path(cr);
    pathRoundRect(cr, r, rad);
    setSource(cr, argb);
    cr_fill(cr);
}

void EtWidget::strokeRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad, float64 lw, uint32 argb) const {
    if (lw <= 0. || (argb >> 24) == 0U) {
        return;
    }
    const ExCairo::Rect in(r.x + lw / 2., r.y + lw / 2., r.w - lw, r.h - lw);
    cr_new_path(cr);
    pathRoundRect(cr, in, std::max(0., rad - lw / 2.));
    setSource(cr, argb);
    cr_set_line_width(cr, lw);
    cr_stroke(cr);
}

void EtWidget::paintFrame(ExCairo& cr, const ExCairo::Rect& rc) const {
    fillRoundRect(cr.cr(), rc, radius, bg);
    if (borderWidth > 0) {
        const uint32 bc = (borderColor != 0U) ? borderColor : EtTheme::get().border;
        strokeRoundRect(cr.cr(), rc, radius, borderWidth, bc);
    }
}

void EtWidget::drawText(ExCairo& cr, const std::string& text, const ExCairo::Rect& rc,
                        EtHAlign ha, EtVAlign va, uint32 argb, float64 px) const {
    cr_font_face_t* face = fontFace();
    if (text.empty() || face == nullptr) {
        return;
    }
    cr.set_font(face, (px > 0.) ? px : fontPx());
    uint32 align = (ha == EtAlignLeft) ? ExCairo::Left : (ha == EtAlignRight) ? ExCairo::Right : ExCairo::Center;
    align |= (va == EtAlignTop) ? ExCairo::Top : (va == EtAlignBottom) ? ExCairo::Bottom : ExCairo::VCenter;
    cr_t* c = cr.cr();
    EtTextLayout layout;
    if (!layout.shape(c, text)) return;
    const ExCairo::Point pt = layout.align(c, rc, align);
    setSource(c, argb);
    layout.draw(c, pt.x, pt.y);
}

int32 EtWidget::localX(const ExCbInfo* cbinfo) const noexcept {
    return (cbinfo->exmsg != nullptr) ? (cbinfo->exmsg->pt.x - origin.x) : 0;
}

int32 EtWidget::localY(const ExCbInfo* cbinfo) const noexcept {
    return (cbinfo->exmsg != nullptr) ? (cbinfo->exmsg->pt.y - origin.y) : 0;
}

void EtWidget::captureBegin() {
    ExWindow* win = getWindow();
    if (win != nullptr) {
        win->setCapture(this);
    }
}

void EtWidget::captureEnd() {
    ExWindow* win = getWindow();
    if (win != nullptr && win->getCapture() == this) {
        win->setCapture(nullptr);
    }
}

// EtContainer
//
const EtClass EtContainer::klass = {
    "Container", "EtContainer", &EtWidget::klass, nullptr, 0U, 0U, true, nullptr,
    "abstract base of widgets that contain children"
};

// EtPanel
//
const EtClass EtPanel::klass = {
    "Panel", "EtPanel", &EtContainer::klass, nullptr, 0U, 0U, true,
    [](ExWidget* p) -> EtWidget* { return EtPanel::create(p); },
    "container with optional background and border"
};

ET_DEFINE_CREATE(EtPanel)

EtPanel* EtPanel::createBound(ExWidget* parent, std::shared_ptr<void> controller) {
    struct BoundPanel final : EtPanel {
        std::shared_ptr<void> keepAlive;
    };
    auto* panel = new BoundPanel();
    panel->keepAlive = std::move(controller);
    panel->setFlags(Ex_FreeMemory);
    panel->uiInit(parent);
    return panel;
}

// EtGroup
//
const EtClass EtGroup::klass = {
    "Group", "EtGroup", &EtContainer::klass, nullptr, 0U, 0U, true,
    [](ExWidget* p) -> EtWidget* { return EtGroup::create(p); },
    "lightweight container for organizing child widgets"
};

ET_DEFINE_CREATE(EtGroup)

// EtScreen
//
static const EtProp kScreenProps[] = {
    ET_P_STR(EtScreen, EtType::String, "title", getTitle, setTitle, "", "window title"),
};

const EtClass EtScreen::klass = {
    "Screen", "EtScreen", &EtContainer::klass, kScreenProps, sizeof(kScreenProps) / sizeof(kScreenProps[0]),
    0U, true, [](ExWidget* p) -> EtWidget* { return EtScreen::create(p); },
    "root element of a UI document"
};

ET_DEFINE_CREATE(EtScreen)

EtScreen* EtScreen::createIsolated(ExWidget* parent, const std::shared_ptr<EtRes>& scope) {
    EtScreen* screen = create(parent);
    screen->resourceScope = scope;
    return screen;
}

// EtLabel
//
static const EtProp kLabelProps[] = {
    ET_P_STR(EtLabel, EtType::String, "text", getText, setText, "", "text"),
    ET_P_ENUM(EtLabel, "align", getAlign, setAlign, kHAlignNames, kHAlignCpp, "left", "horizontal alignment"),
    ET_P_ENUM(EtLabel, "valign", getVAlign, setVAlign, kVAlignNames, kVAlignCpp, "middle", "vertical alignment"),
};

const EtClass EtLabel::klass = {
    "Label", "EtLabel", &EtWidget::klass, kLabelProps, sizeof(kLabelProps) / sizeof(kLabelProps[0]),
    0U, false, [](ExWidget* p) -> EtWidget* { return EtLabel::create(p); },
    "static text"
};

ET_DEFINE_CREATE(EtLabel)

void EtLabel::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    paintFrame(cr, rc);
    const float64 pad = static_cast<float64>(borderWidth) + ((align == EtAlignCenter) ? 0. : 4.);
    const ExCairo::Rect in(rc.x + pad, rc.y, rc.w - 2. * pad, rc.h);
    drawText(cr, text, in, static_cast<EtHAlign>(align), static_cast<EtVAlign>(valign), textColor());
}

// EtXmlButton
//
static const EtProp kButtonProps[] = {
    ET_P_STR(EtXmlButton, EtType::String, "text", getText, setText, "", "caption"),
};

const EtClass EtXmlButton::klass = {
    "Button", "EtXmlButton", &EtWidget::klass, kButtonProps, sizeof(kButtonProps) / sizeof(kButtonProps[0]),
    EtEventBit(EtEvent::Click) | EtEventBit(EtEvent::Press) | EtEventBit(EtEvent::Release),
    false, [](ExWidget* p) -> EtWidget* { return EtXmlButton::create(p); },
    "push button"
};

ET_DEFINE_CREATE(EtXmlButton)

EtXmlButton::EtXmlButton() noexcept {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void EtXmlButton::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    uint32 face = (bg != 0U) ? bg : th.accent;
    if (!getEnabled()) {
        face = th.surface;
    } else if (getFlags(Ex_ButPressed | Ex_PtrEntered) == (Ex_ButPressed | Ex_PtrEntered)) {
        face = shade(face, -.25);
    } else if (getFlags(Ex_PtrEntered) != 0U) {
        face = shade(face, .12);
    }
    const float64 rad = (radius > 0) ? radius : th.radius;
    fillRoundRect(cr.cr(), rc, rad, face);
    if (borderWidth > 0) {
        strokeRoundRect(cr.cr(), rc, rad, borderWidth, (borderColor != 0U) ? borderColor : th.border);
    }
    const uint32 tc = !getEnabled() ? th.textDim : (fg != 0U) ? fg : th.accentText;
    drawText(cr, text, rc, EtAlignCenter, EtAlignMiddle, tc);
}

uint32 EtXmlButton::onInput(ExCbInfo* cbinfo) {
    switch (cbinfo->type) {
        case Ex_CbButPress: emit(EtEvent::Press, 0); break;
        case Ex_CbButRelease: emit(EtEvent::Release, 0); break;
        case Ex_CbActivate: emit(EtEvent::Click, 0); break;
        default: break;
    }
    return Ex_Continue;
}

// EtImage
//
static const EtProp kImageProps[] = {
    ET_P_STR(EtImage, EtType::Image, "src", getSrc, setSrc, "", "image resource id"),
    ET_P_ENUM(EtImage, "fit", getFit, setFit, kFitNames, kFitCpp, "contain", "scaling mode"),
};

const EtClass EtImage::klass = {
    "Image", "EtImage", &EtWidget::klass, kImageProps, sizeof(kImageProps) / sizeof(kImageProps[0]),
    0U, false, [](ExWidget* p) -> EtWidget* { return EtImage::create(p); },
    "bitmap image"
};

ET_DEFINE_CREATE(EtImage)

void EtImage::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    ExImage* img = resources().image(src);
    if (img == nullptr || img->width <= 0 || img->height <= 0) { // placeholder
        setSource(c, EtTheme::get().border);
        cr_set_line_width(c, 1.);
        cr_new_path(c);
        cr_rectangle(c, rc.x + .5, rc.y + .5, rc.w - 1., rc.h - 1.);
        cr_move_to(c, rc.x, rc.y);
        cr_line_to(c, rc.x + rc.w, rc.y + rc.h);
        cr_move_to(c, rc.x + rc.w, rc.y);
        cr_line_to(c, rc.x, rc.y + rc.h);
        cr_stroke(c);
        return;
    }
    const float64 iw = img->width;
    const float64 ih = img->height;
    float64 sx = 1., sy = 1., ox = rc.x, oy = rc.y;
    switch (fit) {
        case EtFitStretch:
            sx = rc.w / iw;
            sy = rc.h / ih;
            break;
        case EtFitContain:
            sx = sy = std::min(rc.w / iw, rc.h / ih);
            ox = rc.x + (rc.w - iw * sx) / 2.;
            oy = rc.y + (rc.h - ih * sy) / 2.;
            break;
        case EtFitCenter:
            ox = rc.x + (rc.w - iw) / 2.;
            oy = rc.y + (rc.h - ih) / 2.;
            break;
        default:
            break;
    }
    cr_save(c);
    cr_new_path(c);
    cr_rectangle(c, rc.x, rc.y, rc.w, rc.h);
    cr_clip(c);
    cr_translate(c, ox, oy);
    cr_scale(c, sx, sy);
    cr_set_source_surface(c, img->crs, 0., 0.);
    cr_paint(c);
    cr_restore(c);
}

// EtCheckBox
//
static const EtProp kCheckBoxProps[] = {
    ET_P_STR(EtCheckBox, EtType::String, "text", getText, setText, "", "label"),
    ET_P_BOOL(EtCheckBox, "checked", getChecked, setChecked, "false", "state"),
};

const EtClass EtCheckBox::klass = {
    "CheckBox", "EtCheckBox", &EtWidget::klass, kCheckBoxProps,
    sizeof(kCheckBoxProps) / sizeof(kCheckBoxProps[0]),
    EtEventBit(EtEvent::Change) | EtEventBit(EtEvent::Click),
    false, [](ExWidget* p) -> EtWidget* { return EtCheckBox::create(p); },
    "check box with label; onChange value is 0 or 1"
};

ET_DEFINE_CREATE(EtCheckBox)

EtCheckBox::EtCheckBox() noexcept : checked(false) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void EtCheckBox::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    const float64 box = std::min(rc.h - 4., std::round(fontPx() * 1.25));
    const ExCairo::Rect br(rc.x + 2., rc.y + (rc.h - box) / 2., box, box);
    uint32 face = (checked && getEnabled()) ? th.accent : th.surface;
    if (getEnabled() && getFlags(Ex_PtrEntered) != 0U) {
        face = shade(face, .12);
    }
    fillRoundRect(c, br, 3., face);
    if (!checked) {
        strokeRoundRect(c, br, 3., 1.5, th.border);
    } else {
        setSource(c, getEnabled() ? th.accentText : th.textDim);
        cr_set_line_width(c, std::max(2., box / 8.));
        cr_new_path(c);
        cr_move_to(c, br.x + box * .22, br.y + box * .52);
        cr_line_to(c, br.x + box * .42, br.y + box * .72);
        cr_line_to(c, br.x + box * .78, br.y + box * .30);
        cr_stroke(c);
    }
    const ExCairo::Rect tr(br.x + box + 8., rc.y, rc.w - box - 10., rc.h);
    drawText(cr, text, tr, EtAlignLeft, EtAlignMiddle, textColor());
}

uint32 EtCheckBox::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        const auto alive = lifetime();
        setChecked(!checked);
        emit(EtEvent::Change, checked ? 1 : 0);
        if (!alive.expired()) emit(EtEvent::Click, 0);
    }
    return Ex_Continue;
}

// EtSwitch
//
static const EtProp kSwitchProps[] = {
    ET_P_BOOL(EtSwitch, "checked", getChecked, setChecked, "false", "state"),
};

const EtClass EtSwitch::klass = {
    "Switch", "EtSwitch", &EtWidget::klass, kSwitchProps, sizeof(kSwitchProps) / sizeof(kSwitchProps[0]),
    EtEventBit(EtEvent::Change), false,
    [](ExWidget* p) -> EtWidget* { return EtSwitch::create(p); },
    "on/off toggle; onChange value is 0 or 1"
};

ET_DEFINE_CREATE(EtSwitch)

EtSwitch::EtSwitch() noexcept : checked(false) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void EtSwitch::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    const float64 th_h = std::min(rc.h, rc.w / 1.8);
    const float64 th_w = th_h * 1.8;
    const ExCairo::Rect tr(rc.x, rc.y + (rc.h - th_h) / 2., th_w, th_h);
    uint32 track = (checked && getEnabled()) ? th.accent : th.surface;
    if (getEnabled() && getFlags(Ex_PtrEntered) != 0U) {
        track = shade(track, .12);
    }
    fillRoundRect(c, tr, th_h / 2., track);
    const float64 kr = th_h / 2. - 3.;
    const float64 kx = checked ? (tr.x + th_w - th_h / 2.) : (tr.x + th_h / 2.);
    setSource(c, getEnabled() ? 0xFFFFFFFFU : th.textDim);
    cr_new_path(c);
    cr_arc(c, kx, tr.y + th_h / 2., std::max(1., kr), 0., 2. * M_PI);
    cr_fill(c);
}

uint32 EtSwitch::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        setChecked(!checked);
        emit(EtEvent::Change, checked ? 1 : 0);
    }
    return Ex_Continue;
}

// EtSlider
//
static const EtProp kSliderProps[] = {
    ET_P_INT(EtSlider, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    ET_P_INT(EtSlider, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    ET_P_INT(EtSlider, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
};

const EtClass EtSlider::klass = {
    "Slider", "EtSlider", &EtWidget::klass, kSliderProps, sizeof(kSliderProps) / sizeof(kSliderProps[0]),
    EtEventBit(EtEvent::Change), false,
    [](ExWidget* p) -> EtWidget* { return EtSlider::create(p); },
    "horizontal slider; onChange value is the new value"
};

ET_DEFINE_CREATE(EtSlider)

EtSlider::EtSlider() noexcept : minv(0), maxv(100), value(0) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void EtSlider::setValue(int32 v) {
    value = v;
    changed();
}

static float64 ratioOf(int32 v, int32 lo, int32 hi) noexcept {
    if (hi <= lo) {
        return 0.;
    }
    const float64 r = (static_cast<float64>(v) - lo) / (static_cast<float64>(hi) - lo);
    return std::max(0., std::min(1., r));
}

void EtSlider::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    const float64 kr = std::max(4., std::min(rc.h / 2. - 1., 10.));
    const float64 x0 = rc.x + kr;
    const float64 x1 = rc.x + rc.w - kr;
    const float64 cy = rc.y + rc.h / 2.;
    const float64 kx = x0 + (x1 - x0) * ratioOf(value, minv, maxv);
    const ExCairo::Rect track(x0, cy - 3., x1 - x0, 6.);
    fillRoundRect(c, track, 3., th.surface);
    fillRoundRect(c, ExCairo::Rect(x0, cy - 3., kx - x0, 6.), 3., getEnabled() ? th.accent : th.border);
    uint32 knob = getEnabled() ? 0xFFFFFFFFU : th.textDim;
    if (getEnabled() && getFlags(Ex_ButPressed) != 0U) {
        knob = shade(knob, -.15);
    }
    setSource(c, knob);
    cr_new_path(c);
    cr_arc(c, kx, cy, kr, 0., 2. * M_PI);
    cr_fill(c);
}

void EtSlider::trackTo(int32 x) {
    const float64 kr = std::max(4., std::min(area.h / 2. - 1., 10.));
    const float64 span = static_cast<float64>(area.w) - 2. * kr;
    if (span <= 0. || maxv <= minv) {
        return;
    }
    float64 r = (static_cast<float64>(x) - kr) / span;
    r = std::max(0., std::min(1., r));
    const int32 v = static_cast<int32>(std::llround(minv + r * (static_cast<float64>(maxv) - minv)));
    if (v != value) {
        setValue(v);
        emit(EtEvent::Change, v);
    }
}

// Return false for keys that the parent focus scope should handle.
static bool rangeKey(const ExCbInfo* cbinfo, int32 value, int32 lo, int32 hi, int32 step, int32& next) {
    if ((cbinfo->type != Ex_CbKeyPress && cbinfo->type != Ex_CbKeyRepeat) ||
        !cbinfo->exmsg || hi < lo) return false;
    int64 v = value;
    switch (cbinfo->exmsg->wParam) {
        case VK_LEFT: case VK_DOWN: v -= step; break;
        case VK_RIGHT: case VK_UP: v += step; break;
        case VK_HOME: v = lo; break;
        case VK_END: v = hi; break;
        default: return false;
    }
    next = static_cast<int32>(std::clamp<int64>(v, lo, hi));
    return true;
}

uint32 EtSlider::onInput(ExCbInfo* cbinfo) {
    int32 next;
    if (rangeKey(cbinfo, value, minv, maxv, 1, next)) {
        if (value != next) {
            setValue(next);
            emit(EtEvent::Change, next);
        }
        return Ex_Break;
    }
    switch (cbinfo->type) {
        case Ex_CbButPress:
            captureBegin();
            trackTo(localX(cbinfo));
            break;
        case Ex_CbPtrMove:
            if (getFlags(Ex_ButPressed) != 0U) {
                trackTo(localX(cbinfo));
            }
            break;
        case Ex_CbButRelease:
            captureEnd();
            changed();
            break;
        default:
            break;
    }
    return Ex_Continue;
}

// EtProgressBar
//
static const EtProp kProgressProps[] = {
    ET_P_INT(EtProgressBar, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    ET_P_INT(EtProgressBar, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    ET_P_INT(EtProgressBar, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
};

const EtClass EtProgressBar::klass = {
    "ProgressBar", "EtProgressBar", &EtWidget::klass, kProgressProps,
    sizeof(kProgressProps) / sizeof(kProgressProps[0]), 0U, false,
    [](ExWidget* p) -> EtWidget* { return EtProgressBar::create(p); },
    "read-only progress bar"
};

ET_DEFINE_CREATE(EtProgressBar)

void EtProgressBar::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    const float64 rad = (radius > 0) ? radius : rc.h / 2.;
    fillRoundRect(c, rc, rad, th.surface);
    const float64 w = rc.w * ratioOf(value, minv, maxv);
    if (w > 0.) {
        cr_save(c);
        cr_new_path(c);
        cr_rectangle(c, rc.x, rc.y, w, rc.h);
        cr_clip(c);
        fillRoundRect(c, rc, rad, getEnabled() ? ((fg != 0U) ? fg : th.accent) : th.border);
        cr_restore(c);
    }
}

static std::string itemAt(const std::vector<std::string>& list, int32 index) {
    return (index >= 0 && index < static_cast<int32>(list.size())) ? list[static_cast<size_t>(index)] : std::string();
}

static uint32 withAlpha(uint32 argb, uint32 alpha) {
    return (argb & 0x00FFFFFFU) | (alpha << 24);
}

// EtRadioButton
//
static const EtProp kRadioProps[] = {
    ET_P_STR(EtRadioButton, EtType::String, "text", getText, setText, "", "label"),
    ET_P_BOOL(EtRadioButton, "checked", getChecked, setChecked, "false",
                "state; checking one clears the others of its group"),
    ET_P_STR(EtRadioButton, EtType::String, "group", getGroup, setGroup, "",
               "group name; buttons with the same parent and group are exclusive"),
};

const EtClass EtRadioButton::klass = {
    "RadioButton", "EtRadioButton", &EtWidget::klass, kRadioProps,
    sizeof(kRadioProps) / sizeof(kRadioProps[0]),
    EtEventBit(EtEvent::Change) | EtEventBit(EtEvent::Click),
    false, [](ExWidget* p) -> EtWidget* { return EtRadioButton::create(p); },
    "one choice of a group; onChange value is 1 for the newly checked button"
};

ET_DEFINE_CREATE(EtRadioButton)

EtRadioButton::EtRadioButton() noexcept : checked(false) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void EtRadioButton::setChecked(bool v) {
    checked = v;
    if (v) {
        clearOthers();
    }
    changed();
}

void EtRadioButton::setGroup(const std::string& v) {
    group = v;
    if (checked) {
        clearOthers();
    }
}

void EtRadioButton::clearOthers() {
    ExWidget* p = getParent();
    if (p == nullptr) {
        return;
    }
    for (ExWidget* c = p->getChildHead(); c != nullptr; c = c->getBroNext()) {
        if (c != this && ExIsBase<EtRadioButton>(c)) {
            EtRadioButton* r = static_cast<EtRadioButton*>(c);
            if (r->checked && r->group == group) {
                r->checked = false;
                r->changed();
            }
        }
    }
}

template <typename Button>
static Button* checkedRadioButton(Button& button) {
    if (button.getChecked()) {
        return &button;
    }
    auto* const parent = button.getParent();
    if (!parent) {
        return nullptr;
    }
    for (auto* child = parent->getChildHead(); child; child = child->getBroNext()) {
        if (ExIsBase<EtRadioButton>(child)) {
            auto* const candidate = static_cast<Button*>(child);
            if (candidate->getChecked() && candidate->getGroup() == button.getGroup()) {
                return candidate;
            }
        }
    }
    return nullptr;
}

EtRadioButton* EtRadioButton::getCheckedInGroup() {
    return checkedRadioButton(*this);
}

const EtRadioButton* EtRadioButton::getCheckedInGroup() const {
    return checkedRadioButton(*this);
}

void EtRadioButton::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    const float64 d = std::max(4., std::min(rc.h - 4., std::round(fontPx() * 1.25)));
    const float64 r = d / 2.;
    const float64 cx = rc.x + 2. + r;
    const float64 cy = rc.y + rc.h / 2.;
    uint32 face = (checked && getEnabled()) ? th.accent : th.surface;
    if (getEnabled() && getFlags(Ex_PtrEntered) != 0U) {
        face = shade(face, .12);
    }
    setSource(c, face);
    cr_new_path(c);
    cr_arc(c, cx, cy, r, 0., 2. * M_PI);
    cr_fill(c);
    if (!checked) {
        setSource(c, th.border);
        cr_set_line_width(c, 1.5);
        cr_new_path(c);
        cr_arc(c, cx, cy, r - .75, 0., 2. * M_PI);
        cr_stroke(c);
    } else {
        setSource(c, getEnabled() ? th.accentText : th.textDim);
        cr_new_path(c);
        cr_arc(c, cx, cy, r * .4, 0., 2. * M_PI);
        cr_fill(c);
    }
    const ExCairo::Rect tr(rc.x + 2. + d + 8., rc.y, rc.w - d - 10., rc.h);
    drawText(cr, text, tr, EtAlignLeft, EtAlignMiddle, textColor());
}

uint32 EtRadioButton::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        if (!checked) {
            const auto alive = lifetime();
            setChecked(true);
            emit(EtEvent::Change, 1);
            if (alive.expired()) return Ex_Continue;
        }
        emit(EtEvent::Click, 0);
    }
    return Ex_Continue;
}

// EtSpinBox
//
static const EtProp kSpinProps[] = {
    ET_P_INT(EtSpinBox, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    ET_P_INT(EtSpinBox, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    ET_P_INT(EtSpinBox, "step", getStep, setStep, 1, 1000000, "1", "increment per tap or repeat"),
    ET_P_INT(EtSpinBox, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
    ET_P_STR(EtSpinBox, EtType::String, "suffix", getSuffix, setSuffix, "", "unit shown after the value"),
};

const EtClass EtSpinBox::klass = {
    "SpinBox", "EtSpinBox", &EtWidget::klass, kSpinProps, sizeof(kSpinProps) / sizeof(kSpinProps[0]),
    EtEventBit(EtEvent::Change), false,
    [](ExWidget* p) -> EtWidget* { return EtSpinBox::create(p); },
    "number with -/+ buttons; onChange value is the new value"
};

ET_DEFINE_CREATE(EtSpinBox)

EtSpinBox::EtSpinBox() noexcept : minv(0), maxv(100), step(1), value(0), pressed(0) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

bool EtSpinBox::stepBy(int32 dir) {
    if (maxv < minv || dir == 0) {
        return false;
    }
    int64 nv = static_cast<int64>(value) + static_cast<int64>(dir) * std::max(1, step);
    nv = std::max(static_cast<int64>(minv), std::min(static_cast<int64>(maxv), nv));
    if (nv == value) {
        return false;
    }
    setValue(static_cast<int32>(nv));
    emit(EtEvent::Change, value);
    return true;
}

int32 EtSpinBox::partAt(int32 x) const noexcept {
    const int32 bw = std::min(area.h, area.w / 3);
    if (x < bw) {
        return -1;
    }
    if (x >= area.w - bw) {
        return 1;
    }
    return 0;
}

void EtSpinBox::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    cr_t* c = cr.cr();
    const float64 rad = (radius > 0) ? radius : th.radius;
    fillRoundRect(c, rc, rad, (bg != 0U) ? bg : th.surface);
    if (borderWidth > 0) {
        strokeRoundRect(c, rc, rad, borderWidth, (borderColor != 0U) ? borderColor : th.border);
    }
    const float64 bw = std::min(rc.h, std::floor(rc.w / 3.));
    for (int32 dir = -1; dir <= 1; dir += 2) {
        const bool can = getEnabled() && ((dir < 0) ? (value > minv) : (value < maxv));
        const ExCairo::Rect br((dir < 0) ? rc.x + 3. : rc.x + rc.w - bw + 3., rc.y + 3., bw - 6., rc.h - 6.);
        uint32 face = can ? th.accent : shade(th.surface, .1);
        if (can && pressed == dir && getFlags(Ex_ButPressed | Ex_PtrEntered) == (Ex_ButPressed | Ex_PtrEntered)) {
            face = shade(face, -.25);
        }
        fillRoundRect(c, br, std::max(0., rad - 2.), face);
        const float64 g = std::max(4., std::min(br.w, br.h) * .36);
        const float64 gx = br.x + br.w / 2.;
        const float64 gy = br.y + br.h / 2.;
        setSource(c, can ? th.accentText : th.textDim);
        cr_set_line_width(c, std::max(2., g / 6.));
        cr_new_path(c);
        cr_move_to(c, gx - g / 2., gy);
        cr_line_to(c, gx + g / 2., gy);
        if (dir > 0) {
            cr_move_to(c, gx, gy - g / 2.);
            cr_line_to(c, gx, gy + g / 2.);
        }
        cr_stroke(c);
    }
    const ExCairo::Rect vr(rc.x + bw, rc.y, rc.w - 2. * bw, rc.h);
    drawText(cr, std::to_string(value) + suffix, vr, EtAlignCenter, EtAlignMiddle, textColor());
}

uint32 EtSpinBox::onInput(ExCbInfo* cbinfo) {
    int32 next;
    if (rangeKey(cbinfo, value, minv, maxv, std::max(1, step), next)) {
        if (value != next) {
            setValue(next);
            emit(EtEvent::Change, next);
        }
        return Ex_Break;
    }
    switch (cbinfo->type) {
        case Ex_CbButPress:
            pressed = partAt(localX(cbinfo));
            if (!stepBy(pressed)) {
                changed();
            }
            break;
        case Ex_CbButRepeat:
            (void)stepBy(pressed);
            break;
        case Ex_CbButRelease:
            pressed = 0;
            changed();
            break;
        default:
            break;
    }
    return Ex_Continue;
}

// EtListBox
//
static const EtProp kListProps[] = {
    ET_P_STR(EtListBox, EtType::String, "items", getItems, setItems, "", "rows separated by '|'"),
    ET_P_INT(EtListBox, "selected", getSelected, setSelected, -1, 32767, "-1", "selected row, -1 for none"),
    ET_P_INT(EtListBox, "itemHeight", getItemHeight, setItemHeight, 0, 1024, "0",
               "row height; 0 derives it from the font size"),
};

const EtClass EtListBox::klass = {
    "ListBox", "EtListBox", &EtWidget::klass, kListProps, sizeof(kListProps) / sizeof(kListProps[0]),
    EtEventBit(EtEvent::Change) | EtEventBit(EtEvent::Click), false,
    [](ExWidget* p) -> EtWidget* { return EtListBox::create(p); },
    "scrollable list; drag to scroll; onClick value is the tapped row, onChange the new selection"
};

ET_DEFINE_CREATE(EtListBox)

EtListBox::EtListBox() noexcept
    : selected(-1), itemHeight(0), scroll(0), pressY(0), pressScroll(0), dragging(false) {
    (void)setFlags(Ex_Selectable);
}

void EtListBox::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    const bool firstLayout = area.h <= 0;
    EtWidget::setGeometry(x, y, w, h);
    scroll = std::min(scroll, maxScroll());
    if (firstLayout) ensureVisible(selected); // XML properties can precede geometry.
}

void EtListBox::setItems(const std::string& v) {
    items = v;
    etListSplit(items, list);
    selected = etListSelection(selected, getItemCount());
    scroll = std::min(scroll, maxScroll());
    ensureVisible(selected);
    changed();
}

void EtListBox::setSelected(int32 v) {
    // XML may supply selected before items. Until then getSelected() reports -1.
    selected = list.empty() ? std::max(-1, v) : etListSelection(v, getItemCount());
    ensureVisible(selected);
    changed();
}

void EtListBox::setItemHeight(int32 v) {
    itemHeight = std::max(0, v);
    scroll = std::min(scroll, maxScroll());
    ensureVisible(selected);
    changed();
}

std::string EtListBox::getItem(int32 index) const {
    return itemAt(list, index);
}

int32 EtListBox::rowHeight() const noexcept {
    return (itemHeight > 0) ? itemHeight : std::max(8, static_cast<int32>(std::lround(fontPx() * 2.)));
}

int32 EtListBox::viewHeight() const noexcept {
    return clampSize(static_cast<int64>(area.h) - 2LL * borderWidth);
}

int32 EtListBox::maxScroll() const noexcept {
    return clampSize(static_cast<int64>(getItemCount()) * rowHeight() - viewHeight());
}

void EtListBox::scrollTo(int32 y) {
    const int32 v = std::max(0, std::min(maxScroll(), y));
    if (v != scroll) {
        scroll = v;
        changed();
    }
}

void EtListBox::ensureVisible(int32 index) {
    if (index < 0 || index >= getItemCount() || area.h <= 0) {
        return;
    }
    scrollTo(clampSize(etListVisibleOffset(scroll, index, viewHeight(), rowHeight())));
}

void EtListBox::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    cr_t* c = cr.cr();
    const float64 rad = radius;
    const float64 bw = borderWidth;
    fillRoundRect(c, rc, rad, (bg != 0U) ? bg : th.surface);
    scroll = std::max(0, std::min(maxScroll(), scroll)); // geometry may have changed since
    const ExCairo::Rect in(rc.x + bw, rc.y + bw, rc.w - 2. * bw, rc.h - 2. * bw);
    const int32 rh = rowHeight();
    const int32 n = getItemCount();
    cr_save(c);
    cr_new_path(c);
    pathRoundRect(c, in, std::max(0., rad - bw));
    cr_clip(c);
    for (int32 i = scroll / rh; i < n; ++i) {
        const float64 y = in.y + static_cast<float64>(i) * rh - scroll;
        if (y >= in.y + in.h) {
            break;
        }
        const ExCairo::Rect row(in.x, y, in.w, static_cast<float64>(rh));
        uint32 tc = textColor();
        if (i == selected) {
            fillRoundRect(c, row, 0., getEnabled() ? th.accent : th.border);
            tc = getEnabled() ? th.accentText : th.textDim;
        } else if (i > 0) {
            setSource(c, withAlpha(th.border, 0x80U));
            cr_set_line_width(c, 1.);
            cr_new_path(c);
            cr_move_to(c, row.x + 8., y + .5);
            cr_line_to(c, row.x + row.w - 8., y + .5);
            cr_stroke(c);
        }
        drawText(cr, list[static_cast<size_t>(i)], ExCairo::Rect(row.x + 10., row.y, row.w - 20., row.h),
                 EtAlignLeft, EtAlignMiddle, tc);
    }
    const int32 ms = maxScroll();
    if (ms > 0) { // scroll indicator
        const float64 content = static_cast<float64>(n) * rh;
        const float64 bar = std::max(16., in.h * in.h / content);
        const float64 by = in.y + (in.h - bar) * static_cast<float64>(scroll) / static_cast<float64>(ms);
        fillRoundRect(c, ExCairo::Rect(in.x + in.w - 6., by, 4., bar), 2., withAlpha(th.text, 0x60U));
    }
    cr_restore(c);
    if (borderWidth > 0) {
        strokeRoundRect(c, rc, rad, borderWidth, (borderColor != 0U) ? borderColor : th.border);
    }
}

uint32 EtListBox::onInput(ExCbInfo* cbinfo) {
    switch (cbinfo->type) {
        case Ex_CbKeyPress:
        case Ex_CbKeyRepeat: {
            if (!cbinfo->exmsg) break;
            const uint32 key = static_cast<uint32>(cbinfo->exmsg->wParam);
            if (key == VK_RETURN || key == VK_SPACE) {
                if (cbinfo->type == Ex_CbKeyPress && getSelected() >= 0) {
                    emit(EtEvent::Click, selected);
                }
                return Ex_Break;
            }
            const int32 rh = rowHeight();
            const auto next = etListNavigate(key, getSelected(), scroll / rh, getItemCount(),
                                             std::max(1, viewHeight() / rh));
            if (!next) break;
            if (*next != getSelected()) {
                setSelected(*next);
                emit(EtEvent::Change, *next);
            } else {
                ensureVisible(*next);
            }
            return Ex_Break;
        }
        case Ex_CbActivate:
            // Pointer activation is already handled at release.
            if (cbinfo->exmsg && cbinfo->exmsg->message == WM_KEYDOWN && getSelected() >= 0) {
                emit(EtEvent::Click, selected);
                return Ex_Break;
            }
            break;
        case Ex_CbButPress:
            pressY = localY(cbinfo);
            pressScroll = scroll;
            dragging = false;
            captureBegin();
            break;
        case Ex_CbPtrMove:
        case Ex_CbButRelease: {
            if (!getWindow() || getWindow()->getCapture() != this) break;
            const bool cancelled = !cbinfo->exmsg || (cbinfo->exmsg->flag & Ex_PtrCancelled) != 0U;
            if (!cancelled) {
                // A short drag may deliver only a press and release.
                const int64 dy = static_cast<int64>(localY(cbinfo)) - pressY;
                dragging = dragging || std::abs(dy) > 6;
                if (dragging) scrollTo(clampSize(pressScroll - dy));
            }
            if (cbinfo->type == Ex_CbPtrMove) break;
            captureEnd();
            const bool tap = !dragging && !cancelled;
            dragging = false;
            if (!tap) break;
            const int32 lx = localX(cbinfo);
            const int64 ly = static_cast<int64>(localY(cbinfo)) - borderWidth;
            if (lx < 0 || lx >= area.w || ly < 0 || ly >= viewHeight()) {
                break;
            }
            const int32 idx = clampSize((ly + scroll) / rowHeight());
            if (idx < getItemCount()) {
                if (idx != selected) {
                    selected = idx;
                    changed();
                    const auto alive = lifetime();
                    emit(EtEvent::Change, idx);
                    if (alive.expired()) break;
                }
                emit(EtEvent::Click, idx); // may close a combo popup: nothing after this
            }
            break;
        }
        default:
            break;
    }
    return Ex_Continue;
}

// EtComboBox
//
static const EtProp kComboProps[] = {
    ET_P_STR(EtComboBox, EtType::String, "items", getItems, setItems, "", "choices separated by '|'"),
    ET_P_INT(EtComboBox, "selected", getSelected, setSelected, -1, 32767, "-1", "selected choice, -1 for none"),
    ET_P_STR(EtComboBox, EtType::String, "placeholder", getPlaceholder, setPlaceholder, "",
               "text shown when nothing is selected"),
    ET_P_INT(EtComboBox, "maxVisible", getMaxVisible, setMaxVisible, 1, 50, "6",
               "rows shown in the drop-down before it scrolls"),
};

const EtClass EtComboBox::klass = {
    "ComboBox", "EtComboBox", &EtWidget::klass, kComboProps, sizeof(kComboProps) / sizeof(kComboProps[0]),
    EtEventBit(EtEvent::Change), false,
    [](ExWidget* p) -> EtWidget* { return EtComboBox::create(p); },
    "drop-down selector; onChange value is the new index"
};

ET_DEFINE_CREATE(EtComboBox)

EtComboBox::EtComboBox() : selected(-1), maxVisible(6), popup(nullptr) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
    const bool attached = addListener(destroyedListener, Ex_CbDestroyed);
    exassert(attached);
}

void EtComboBox::setItems(const std::string& v) {
    const auto alive = lifetime();
    close(); // A popup has its own copy of the choices.
    if (alive.expired()) return;
    items = v;
    etListSplit(items, list);
    selected = etListSelection(selected, getItemCount());
    changed();
}

void EtComboBox::setSelected(int32 v) {
    selected = list.empty() ? std::max(-1, v) : etListSelection(v, getItemCount());
    if (popup) popup->getList()->setSelected(selected);
    changed();
}

std::string EtComboBox::getItem(int32 index) const {
    return itemAt(list, index);
}

void EtComboBox::open() {
    if (popup != nullptr || list.empty() || getWindow() == nullptr || getFlags(Ex_Destroyed) != 0U) {
        return;
    }
    // Isolated document popups belong to their own Screen, not application chrome
    // or an enclosing modal layer. Legacy widgets use their topmost EtWidget.
    const bool isolated = hasIsolatedResources();
    EtWidget* root = this;
    int32 x = 0;
    int32 y = 0;
    for (ExWidget* w = this; w != nullptr && ExIsBase<EtWidget>(w); w = w->getParent()) {
        root = static_cast<EtWidget*>(w);
        x += root->getX();
        y += root->getY();
        if (isolated && ExIsBase<EtScreen>(w)) break;
    }
    x -= root->getX();
    y -= root->getY();
    popup = EtComboPopup::create(this, root, x, y);
    changed();
}

void EtComboBox::close() {
    EtComboPopup* p = popup;
    if (p == nullptr) {
        return;
    }
    popup = nullptr;
    p->owner = nullptr;
    const bool restoreFocus = p->getFlags(Ex_Focused) != 0U;
    const auto alive = lifetime();
    if (p->getFlags(Ex_Destroyed) == 0U) {
        (void)p->destroy(); // freed by ExApp::collect(), safe inside its own callbacks
    }
    if (!alive.expired()) {
        changed();
        if (restoreFocus && getWindow()) getWindow()->giveFocus(this);
    }
}

void EtComboBox::choose(int32 index) {
    const auto alive = lifetime();
    close();
    if (!alive.expired() && index != selected && index >= 0 && index < getItemCount()) {
        setSelected(index);
        emit(EtEvent::Change, index);
    }
}

uint32 EtComboBox::onDestroyed(EtComboBox* w, ExCbInfo* cbinfo) {
    close();
    return Ex_Continue;
}

void EtComboBox::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    cr_t* c = cr.cr();
    const float64 rad = (radius > 0) ? radius : th.radius;
    uint32 face = (bg != 0U) ? bg : th.surface;
    if (getEnabled() && (popup != nullptr || getFlags(Ex_PtrEntered) != 0U)) {
        face = shade(face, .1);
    }
    fillRoundRect(c, rc, rad, face);
    const float64 lw = (borderWidth > 0) ? borderWidth : 1.;
    const uint32 bc = (popup != nullptr && getEnabled()) ? th.accent : (borderColor != 0U) ? borderColor : th.border;
    strokeRoundRect(c, rc, rad, lw, bc);
    const float64 aw = std::min(rc.h, 36.);
    const float64 ax = rc.x + rc.w - aw / 2. - 4.;
    const float64 ay = rc.y + rc.h / 2.;
    const float64 g = std::max(3., aw * .14);
    setSource(c, getEnabled() ? textColor() : th.textDim);
    cr_set_line_width(c, 2.);
    cr_new_path(c);
    if (popup != nullptr) { // chevron up while open
        cr_move_to(c, ax - g, ay + g / 2.);
        cr_line_to(c, ax, ay - g / 2.);
        cr_line_to(c, ax + g, ay + g / 2.);
    } else {
        cr_move_to(c, ax - g, ay - g / 2.);
        cr_line_to(c, ax, ay + g / 2.);
        cr_line_to(c, ax + g, ay - g / 2.);
    }
    cr_stroke(c);
    const ExCairo::Rect tr(rc.x + 12., rc.y, rc.w - aw - 16., rc.h);
    if (selected >= 0 && selected < getItemCount()) {
        drawText(cr, list[static_cast<size_t>(selected)], tr, EtAlignLeft, EtAlignMiddle, textColor());
    } else {
        drawText(cr, placeholder, tr, EtAlignLeft, EtAlignMiddle, th.textDim);
    }
}

uint32 EtComboBox::onInput(ExCbInfo* cbinfo) {
    if ((cbinfo->type == Ex_CbKeyPress || cbinfo->type == Ex_CbKeyRepeat) && cbinfo->exmsg) {
        const uint32 key = static_cast<uint32>(cbinfo->exmsg->wParam);
        if (popup && (key == VK_ESCAPE || key == VK_TAB)) {
            close();
            return key == VK_TAB ? Ex_Continue : Ex_Break;
        }
        if (key == VK_RETURN || key == VK_SPACE) {
            if (cbinfo->type == Ex_CbKeyPress) {
                if (popup) choose(popup->getList()->getSelected());
                else open();
            }
            return Ex_Break;
        }
        if (popup) {
            // Preview in the drop-down. Only activation commits the choice.
            return popup->getList()->invokeListener(cbinfo->type, cbinfo);
        }
        const auto next = etListNavigate(key, getSelected(), 0, getItemCount(), std::max(1, maxVisible));
        if (!next) return Ex_Continue;
        choose(*next);
        return Ex_Break;
    }
    if (cbinfo->type == Ex_CbActivate) {
        if (popup && cbinfo->exmsg && cbinfo->exmsg->message == WM_KEYDOWN) {
            choose(popup->getList()->getSelected());
        } else if (popup != nullptr) {
            close();
        } else {
            open();
        }
    }
    return Ex_Continue;
}

// EtComboPopup
//
EtComboPopup::EtComboPopup(EtComboBox* owner) : owner(owner), list(nullptr) {
    (void)setFlags(Ex_Selectable);
    const bool attached = addListener(destroyedListener, Ex_CbDestroyed);
    exassert(attached);
}

EtComboPopup* EtComboPopup::create(EtComboBox* owner, EtWidget* root, int32 x, int32 y) {
    EtComboPopup* p = new EtComboPopup(owner);
    (void)p->setFlags(Ex_FreeMemory);
    p->uiInit(root); // last child: drawn above everything else in the screen
    p->setGeometry(0, 0, root->getW(), root->getH());

    const EtTheme& th = EtTheme::get();
    const int32 rh = std::max(24, owner->getH());
    const int32 rows = std::min(owner->getItemCount(), std::max(1, owner->getMaxVisible()));
    const int32 lh = clampSize(static_cast<int64>(rows) * rh + 2);
    int64 ly = static_cast<int64>(y) + owner->getH() + 4;
    if (ly + lh > root->getH() && static_cast<int64>(y) >= 4LL + lh) { // no room below: open upwards
        ly = static_cast<int64>(y) - 4 - lh;
    }
    EtListBox* l = EtListBox::create(p);
    l->setFont(owner->getFont());
    l->setFontSize(owner->getFontSize());
    l->setFg(owner->getFg());
    l->setBg(shade(th.surface, .06));
    l->setBorderColor(th.accent);
    l->setBorderWidth(1);
    l->setRadius(std::min(owner->getRadius() > 0 ? owner->getRadius() : th.radius, 8));
    l->setItemHeight(rh);
    l->setItems(owner->getItems());
    l->setGeometry(x, clampPosition(ly), owner->getW(), lh);
    l->setSelected(owner->getSelected());
    l->on(EtEvent::Click, [p](EtWidget&, int32 v) {
        if (p->owner != nullptr) {
            p->owner->choose(v);
        }
    });
    p->list = l;
    p->link(p, &EtComboPopup::onRelease, Ex_CbActivate);
    l->link(p, &EtComboPopup::onRelease, Ex_CbActivate);
    return p;
}

uint32 EtComboPopup::onRelease(EtWidget* w, ExCbInfo* cbinfo) {
    // After a drag or cancellation, Tab should still move from the combo in document order.
    ExWindow* win = getWindow();
    if (cbinfo->type == Ex_CbButRelease && owner && win && win->getFocused() == w) {
        win->giveFocus(owner);
    }
    return Ex_Continue;
}

uint32 EtComboPopup::onInput(ExCbInfo* cbinfo) {
    if (owner && (cbinfo->type == Ex_CbKeyPress || cbinfo->type == Ex_CbKeyRepeat) && cbinfo->exmsg) {
        // Pointer input can put focus on the overlay or its list instead of the owner.
        if (getWindow()->getFocused() == this || cbinfo->exmsg->wParam == VK_ESCAPE ||
            cbinfo->exmsg->wParam == VK_TAB) {
            return owner->onInput(cbinfo);
        }
    }
    if (cbinfo->type == Ex_CbActivate) { // tap outside the list
        if (owner != nullptr) {
            owner->close();
        } else {
            (void)destroy();
        }
    }
    return Ex_Continue;
}

uint32 EtComboPopup::onDestroyed(EtComboPopup* w, ExCbInfo* cbinfo) {
    EtComboBox* o = owner;
    owner = nullptr;
    if (o != nullptr && o->popup == this) {
        o->popup = nullptr;
        if (o->getFlags(Ex_Destroyed) == 0U) {
            o->changed();
        }
    }
    return Ex_Continue;
}

// EtTabBar
//
static const EtProp kTabProps[] = {
    ET_P_STR(EtTabBar, EtType::String, "items", getItems, setItems, "", "tab captions separated by '|'"),
    ET_P_INT(EtTabBar, "selected", getSelected, setSelected, -1, 32767, "0", "selected tab, -1 for none"),
};

const EtClass EtTabBar::klass = {
    "TabBar", "EtTabBar", &EtWidget::klass, kTabProps, sizeof(kTabProps) / sizeof(kTabProps[0]),
    EtEventBit(EtEvent::Change), false,
    [](ExWidget* p) -> EtWidget* { return EtTabBar::create(p); },
    "row of equal-width tabs (segmented control); onChange value is the new index"
};

ET_DEFINE_CREATE(EtTabBar)

EtTabBar::EtTabBar() noexcept : selected(0) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void EtTabBar::setItems(const std::string& v) {
    items = v;
    etListSplit(items, list);
    selected = etListSelection(selected, getItemCount());
    changed();
}

std::string EtTabBar::getItem(int32 index) const {
    return itemAt(list, index);
}

int32 EtTabBar::tabAt(int32 x) const noexcept {
    const int32 n = getItemCount();
    if (n == 0 || area.w <= 0 || x < 0 || x >= area.w) {
        return -1;
    }
    return static_cast<int32>(static_cast<int64>(x) * n / area.w);
}

void EtTabBar::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    cr_t* c = cr.cr();
    const float64 rad = (radius > 0) ? radius : th.radius;
    fillRoundRect(c, rc, rad, (bg != 0U) ? bg : th.surface);
    if (borderWidth > 0) {
        strokeRoundRect(c, rc, rad, borderWidth, (borderColor != 0U) ? borderColor : th.border);
    }
    const int32 n = getItemCount();
    if (n == 0) {
        return;
    }
    const float64 tw = rc.w / n;
    for (int32 i = 0; i < n; ++i) {
        const ExCairo::Rect tr(rc.x + tw * i, rc.y, tw, rc.h);
        uint32 tc = textColor();
        if (i == selected) {
            const ExCairo::Rect sr(tr.x + 3., tr.y + 3., tr.w - 6., tr.h - 6.);
            fillRoundRect(c, sr, std::max(0., rad - 2.), getEnabled() ? th.accent : th.border);
            tc = getEnabled() ? th.accentText : th.textDim;
        } else if (i > 0 && i - 1 != selected) {
            setSource(c, withAlpha(th.border, 0xC0U));
            cr_set_line_width(c, 1.);
            cr_new_path(c);
            cr_move_to(c, std::round(tr.x) + .5, tr.y + tr.h * .25);
            cr_line_to(c, std::round(tr.x) + .5, tr.y + tr.h * .75);
            cr_stroke(c);
        }
        drawText(cr, list[static_cast<size_t>(i)], tr, EtAlignCenter, EtAlignMiddle, tc);
    }
}

uint32 EtTabBar::onInput(ExCbInfo* cbinfo) {
    int32 index;
    const bool key = rangeKey(cbinfo, selected, 0, getItemCount() - 1, 1, index);
    if (!key) {
        if (cbinfo->type != Ex_CbActivate || !cbinfo->exmsg ||
            cbinfo->exmsg->message == WM_KEYDOWN) return Ex_Continue;
        index = tabAt(localX(cbinfo));
    }
    if (index >= 0 && index != selected) {
        setSelected(index);
        emit(EtEvent::Change, index);
    }
    return key ? Ex_Break : Ex_Continue;
}

// EtGauge
//
static const EtProp kGaugeProps[] = {
    ET_P_INT(EtGauge, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    ET_P_INT(EtGauge, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    ET_P_INT(EtGauge, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
    ET_P_INT(EtGauge, "thickness", getThickness, setThickness, 0, 512, "0",
               "arc width; 0 derives it from the size"),
    ET_P_STR(EtGauge, EtType::String, "suffix", getSuffix, setSuffix, "", "unit shown after the value"),
};

const EtClass EtGauge::klass = {
    "Gauge", "EtGauge", &EtWidget::klass, kGaugeProps, sizeof(kGaugeProps) / sizeof(kGaugeProps[0]),
    0U, false, [](ExWidget* p) -> EtWidget* { return EtGauge::create(p); },
    "read-only arc gauge with the value in the center; fg colors the arc"
};

ET_DEFINE_CREATE(EtGauge)

void EtGauge::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const EtTheme& th = EtTheme::get();
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    const float64 size = std::min(rc.w, rc.h);
    if (size < 8.) {
        return;
    }
    const float64 lw = (thickness > 0) ? thickness : std::max(4., std::round(size * .09));
    const float64 r = std::max(1., size / 2. - lw / 2. - 1.);
    const float64 cx = rc.x + rc.w / 2.;
    const float64 cy = rc.y + rc.h / 2.;
    const float64 a0 = .75 * M_PI;
    const float64 a1 = 2.25 * M_PI;
    cr_set_line_cap(c, CR_LINE_CAP_ROUND);
    cr_set_line_width(c, lw);
    setSource(c, th.surface);
    cr_new_path(c);
    cr_arc(c, cx, cy, r, a0, a1);
    cr_stroke(c);
    const float64 ratio = ratioOf(value, minv, maxv);
    if (ratio > 0.) {
        setSource(c, getEnabled() ? ((fg != 0U) ? fg : th.accent) : th.border);
        cr_new_path(c);
        cr_arc(c, cx, cy, r, a0, a0 + (a1 - a0) * ratio);
        cr_stroke(c);
    }
    cr_set_line_cap(c, CR_LINE_CAP_BUTT);
    const float64 px = (fontSize > 0) ? fontSize : std::max(8., std::round(size * .22));
    const ExCairo::Rect tr(cx - r, cy - r, 2. * r, 2. * r);
    drawText(cr, std::to_string(value) + suffix, tr, EtAlignCenter, EtAlignMiddle,
             getEnabled() ? th.text : th.textDim, px);
}

// EtTextField
//
static const EtProp kTextFieldProps[] = {
    ET_P_STR(EtTextField, EtType::String, "text", getText, setText, "", "initial text"),
    ET_P_STR(EtTextField, EtType::String, "placeholder", getPlaceholder, setPlaceholder, "",
             "hint displayed when the field is empty"),
};

const EtClass EtTextField::klass = {
    "TextField", "EtTextField", &EtWidget::klass, kTextFieldProps,
    sizeof(kTextFieldProps) / sizeof(kTextFieldProps[0]), EtEventBit(EtEvent::Change), false,
    [](ExWidget* p) -> EtWidget* { return EtTextField::create(p); },
    "single-line UTF-8 editor; onChange fires on commit, read the text with getText()"
};

// XML adapters for widgets that expose their own C++ input or rendering API.
//
static const EtProp kListViewProps[] = {
    ET_P_STR(EtXmlListView, EtType::String, "items", getItems, setItems, "", "items separated by |"),
    ET_P_INT(EtXmlListView, "selected", getSelected, setSelected, -1, 2147483647, "-1",
             "zero-based selection, -1 for no selection"),
};

const EtClass EtXmlListView::klass = {
    "ListView", "EtXmlListView", &EtWidget::klass, kListViewProps,
    sizeof(kListViewProps) / sizeof(kListViewProps[0]), EtEventBit(EtEvent::Change), false,
    [](ExWidget* p) -> EtWidget* { return EtXmlListView::create(p); },
    "scrollable EtListView with seven reusable rows. onChange receives the selected index"
};

static const EtProp kSurfaceProps[] = {
    ET_P_STR(EtXmlSurface, EtType::String, "placeholder", getPlaceholder, setPlaceholder, "",
             "caption displayed until present() accepts the first frame"),
};

const EtClass EtXmlSurface::klass = {
    "Surface", "EtXmlSurface", &EtWidget::klass, kSurfaceProps,
    sizeof(kSurfaceProps) / sizeof(kSurfaceProps[0]), 0U, false,
    [](ExWidget* p) -> EtWidget* { return EtXmlSurface::create(p); },
    "EtSurface frame display. Publish through producer() and call present() on the GUI thread"
};

static const EtProp kDialogProps[] = {
    ET_P_STR(EtXmlDialog, EtType::String, "title", getTitle, setTitle, "", "caption in the top 32 pixels"),
};

const EtClass EtXmlDialog::klass = {
    "Dialog", "EtXmlDialog", &EtContainer::klass, kDialogProps,
    sizeof(kDialogProps) / sizeof(kDialogProps[0]), EtEventBit(EtEvent::Change), true,
    [](ExWidget* p) -> EtWidget* { return EtXmlDialog::create(p); },
    "editable dialog content. open() starts a modal session. onChange receives 1 for accept and 0 for cancel"
};

ET_DEFINE_CREATE(EtXmlDialog)

// registration
//
void etRegisterBuiltins() {
    EtRegistry::add(&EtScreen::klass);
    EtRegistry::add(&EtPanel::klass);
    EtRegistry::add(&EtGroup::klass);
    EtRegistry::add(&EtLabel::klass);
    EtRegistry::add(&EtXmlButton::klass);
    EtRegistry::add(&EtImage::klass);
    EtRegistry::add(&EtCheckBox::klass);
    EtRegistry::add(&EtSwitch::klass);
    EtRegistry::add(&EtSlider::klass);
    EtRegistry::add(&EtProgressBar::klass);
    EtRegistry::add(&EtRadioButton::klass);
    EtRegistry::add(&EtSpinBox::klass);
    EtRegistry::add(&EtListBox::klass);
    EtRegistry::add(&EtComboBox::klass);
    EtRegistry::add(&EtTabBar::klass);
    EtRegistry::add(&EtGauge::klass);
    EtRegistry::add(&EtTextField::klass);
    EtRegistry::add(&EtXmlListView::klass);
    EtRegistry::add(&EtXmlSurface::klass);
    EtRegistry::add(&EtXmlDialog::klass);
}
