/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exbasic.h"
#include "extextdraw_p.h"
#include "extextfield.h"
#include "extexteditor.h"
#include "exxmllistview.h"
#include "exxmlsurface.h"
#include "exbasic_p.h"
#include "exlist_p.h"
#include <exglctx.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>

#ifndef M_PI // MSVC defines it only with _USE_MATH_DEFINES
#define M_PI 3.14159265358979323846
#endif

// Property table helpers. Each entry binds an XML attribute to a typed getter/setter pair.
//
#define EX_P_INT(C, nm, GET, SET, mn, mx, def, ds) \
    { nm, ExType::Int, def, nullptr, nullptr, mn, mx, #SET, \
      [](ExBasic* w, const ExValue& v) { static_cast<C*>(w)->SET(static_cast<int32>(v.i)); }, \
      [](const ExBasic* w) { return ExValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }
#define EX_P_BOOL(C, nm, GET, SET, def, ds) \
    { nm, ExType::Boolean, def, nullptr, nullptr, 0, 1, #SET, \
      [](ExBasic* w, const ExValue& v) { static_cast<C*>(w)->SET(v.i != 0); }, \
      [](const ExBasic* w) { return ExValue::ofInt(static_cast<const C*>(w)->GET() ? 1 : 0); }, ds }
#define EX_P_COLOR(C, nm, GET, SET, def, ds) \
    { nm, ExType::Color, def, nullptr, nullptr, 0, 0, #SET, \
      [](ExBasic* w, const ExValue& v) { static_cast<C*>(w)->SET(static_cast<uint32>(v.i)); }, \
      [](const ExBasic* w) { return ExValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }
#define EX_P_STR(C, T, nm, GET, SET, def, ds) \
    { nm, T, def, nullptr, nullptr, 0, 0, #SET, \
      [](ExBasic* w, const ExValue& v) { static_cast<C*>(w)->SET(v.s); }, \
      [](const ExBasic* w) { return ExValue::ofStr(static_cast<const C*>(w)->GET()); }, ds }
#define EX_P_ENUM(C, nm, GET, SET, names, cpps, def, ds) \
    { nm, ExType::Enum, def, names, cpps, 0, 0, #SET, \
      [](ExBasic* w, const ExValue& v) { static_cast<C*>(w)->SET(static_cast<int32>(v.i)); }, \
      [](const ExBasic* w) { return ExValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }
#define EX_P_FLAGS(C, nm, GET, SET, names, cpps, def, ds) \
    { nm, ExType::Flags, def, names, cpps, 0, 0, #SET, \
      [](ExBasic* w, const ExValue& v) { static_cast<C*>(w)->SET(static_cast<uint32>(v.i)); }, \
      [](const ExBasic* w) { return ExValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }

#define EX_DEFINE_CREATE(Cls)                 \
    Cls* Cls::create(ExWidget* parent) {        \
        Cls* w = new Cls();                     \
        (void)w->setFlags(Ex_FreeMemory);       \
        w->uiInit(parent);                      \
        return w;                               \
    }

static const char* const kHAlignNames[] = { "left", "center", "right", nullptr };
static const char* const kHAlignCpp[] = { "ExAlignLeft", "ExAlignCenter", "ExAlignRight", nullptr };
static const char* const kVAlignNames[] = { "top", "middle", "bottom", nullptr };
static const char* const kVAlignCpp[] = { "ExAlignTop", "ExAlignMiddle", "ExAlignBottom", nullptr };
static const char* const kFitNames[] = { "none", "stretch", "contain", "center", nullptr };
static const char* const kFitCpp[] = { "ExFitNone", "ExFitStretch", "ExFitContain", "ExFitCenter", nullptr };
static const char* const kAnchorNames[] = { "left", "right", "top", "bottom", nullptr };
static const char* const kAnchorCpp[] = {
    "ExAnchorLeft", "ExAnchorRight", "ExAnchorTop", "ExAnchorBottom", nullptr
};

// ExBasic
//
static const ExProp kWidgetProps[] = {
    EX_P_STR(ExBasic, ExType::String, "id", getId, setId, nullptr,
               "unique name; becomes the member name in generated code"),
    EX_P_INT(ExBasic, "x", getX, setX, -32768, 32767, "0", "left, relative to the parent"),
    EX_P_INT(ExBasic, "y", getY, setY, -32768, 32767, "0", "top, relative to the parent"),
    EX_P_INT(ExBasic, "w", getW, setW, 0, 32767, "0", "width"),
    EX_P_INT(ExBasic, "h", getH, setH, 0, 32767, "0", "height"),
    EX_P_FLAGS(ExBasic, "anchor", getAnchor, setAnchor, kAnchorNames, kAnchorCpp, "left,top",
               "edges pinned to the parent; opposing edges stretch the widget"),
    EX_P_BOOL(ExBasic, "visible", getVisible, setVisible, "true", "shown or hidden"),
    EX_P_BOOL(ExBasic, "enabled", getEnabled, setEnabled, "true", "accepts input"),
    EX_P_COLOR(ExBasic, "bg", getBg, setBg, "transparent",
               "background color (TextField defaults to the theme's surface color)"),
    EX_P_COLOR(ExBasic, "fg", getFg, setFg, "theme", "text/foreground color"),
    EX_P_COLOR(ExBasic, "borderColor", getBorderColor, setBorderColor, "theme", "border color"),
    EX_P_INT(ExBasic, "borderWidth", getBorderWidth, setBorderWidth, 0, 64, "0",
             "border width (TextField defaults to 1)"),
    EX_P_INT(ExBasic, "radius", getRadius, setRadius, 0, 1024, "0",
             "corner radius (TextField defaults to the theme's corner radius)"),
    EX_P_STR(ExBasic, ExType::Font, "font", getFont, setFont, "default", "font resource id"),
    EX_P_INT(ExBasic, "fontSize", getFontSize, setFontSize, 0, 512, "theme", "font size in pixels"),
};

const ExClass ExBasic::klass = {
    "Widget", "ExBasic", nullptr, kWidgetProps, sizeof(kWidgetProps) / sizeof(kWidgetProps[0]),
    0U, false, nullptr, "abstract base of all widgets"
};

ExBasic::Hook ExBasic::globalHook;
bool ExBasic::debugOutline = false;

ExBasic::ExBasic() noexcept
    : ExWidget(), bg(0U), fg(0U), borderColor(0U), borderWidth(0), radius(0)
    , fontSize(0), anchor(ExAnchorLeft | ExAnchorTop), anchorLeft(0), anchorRight(0)
    , anchorTop(0), anchorBottom(0), anchorArea(0, 0, 0, 0), anchorParent(nullptr)
    , applyingAnchor(false) {
}

ExBasic::~ExBasic() noexcept = default;

std::shared_ptr<ExRes> ExBasic::inheritedResources(const ExWidget* parent) {
    // Native controls can sit between a document widget and its children.
    // The nearest ExBasic owns the scope, even when it uses the global registry.
    for (const ExWidget* w = parent; w && !w->isClassDisjoint(); w = w->getParent()) {
        if (ExIsBase<ExBasic>(w)) return static_cast<const ExBasic*>(w)->resourceScope;
    }
    return {};
}

uint32 ExBasic::initBasic(ExWidget* parent, const char* name, const ExRect* rect) {
    const uint32 result = ExWidget::init(parent, name, rect);
    if (result != 0U) return result;
    resourceScope = inheritedResources(parent);
    drawFunc = ExDrawFunc(this, &ExBasic::onDraw);
    return 0U;
}

void ExBasic::uiInit(ExWidget* parent) {
    const ExRect rc(0, 0, 0, 0);
    if (initBasic(parent, uiClass()->tag, &rc) != 0U) return;
    if (getFlags(Ex_Selectable)) {
        setFlags(Ex_FocusRender);
        link(this, &ExBasic::onActivate, Ex_CbKeyPress);
        link(this, &ExBasic::onActivate, Ex_CbKeyRepeat);
    }
    link(this, &ExBasic::onActivate, Ex_CbActivate);
}

bool ExBasic::setId(const std::string& v) {
    if (v.find('\0') != std::string::npos) return false;
    if (!v.empty() && v != id) {
        // A window can host several independent documents at the same time.
        for (const ExWidget* p = this; p; p = p->getParent()) {
            if (ExIsBase<ExScreen>(p)) {
                if (static_cast<const ExScreen*>(p)->findById(v)) return false;
                break;
            }
        }
    }
    std::string next(v);
    if (!setName(next.c_str())) return false;
    id.swap(next);
    return true;
}

bool ExBasic::setProp(const char* name, const std::string& text, std::string& err) {
    const ExProp* prop = uiClass()->findProp(name);
    if (prop == nullptr) {
        err = std::string("unknown property '") + name + "' for " + uiClass()->tag;
        return false;
    }
    ExValue v;
    if (!exParseValue(*prop, text, v, err)) {
        return false;
    }
    if (strcmp(name, "id") == 0) {
        if (setId(v.s)) return true;
        err = "duplicate id or invalid widget name";
        return false;
    }
    prop->set(this, v);
    return true;
}

bool ExBasic::getProp(const char* name, std::string& out) const {
    const ExProp* prop = uiClass()->findProp(name);
    if (prop == nullptr) {
        return false;
    }
    out = exFormatValue(*prop, prop->get(this));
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

void ExBasic::setAnchor(uint32 v) {
    v &= ExAnchorLeft | ExAnchorRight | ExAnchorTop | ExAnchorBottom;
    if (anchor != v) {
        anchor = v;
        if (parent != nullptr) syncAnchorMargins(parent->area.w, parent->area.h, true);
    }
}

void ExBasic::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    if (area.x != x || area.y != y || area.w != w || area.h != h) {
        setArea(ExRect(x, y, w, h));
    }
    if (!applyingAnchor && parent != nullptr) {
        syncAnchorMargins(parent->area.w, parent->area.h);
    }
}

void ExBasic::syncAnchorMargins(int32 parentW, int32 parentH, bool force) {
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

void ExBasic::setGeometryFromAnchor(int32 x, int32 y, int32 w, int32 h) {
    const bool wasApplyingAnchor = applyingAnchor;
    applyingAnchor = true;
    setGeometry(x, y, w, h); // virtual: containers also lay out their own children
    applyingAnchor = wasApplyingAnchor;
    anchorArea = area; // a layout result, even if clamped, is not an authored edit
}

void ExBasic::applyAnchorLayout(int32 oldParentW, int32 oldParentH, int32 parentW, int32 parentH) {
    syncAnchorMargins(oldParentW, oldParentH);
    int32 x = area.x;
    int32 y = area.y;
    int32 w = area.w;
    int32 h = area.h;
    if ((anchor & (ExAnchorLeft | ExAnchorRight)) == (ExAnchorLeft | ExAnchorRight)) {
        x = clampPosition(anchorLeft);
        w = clampSize(static_cast<int64>(parentW) - anchorLeft - anchorRight);
    } else if ((anchor & ExAnchorLeft) != 0U) {
        x = clampPosition(anchorLeft);
    } else if ((anchor & ExAnchorRight) != 0U) {
        x = clampPosition(static_cast<int64>(parentW) - anchorRight - w);
    }
    if ((anchor & (ExAnchorTop | ExAnchorBottom)) == (ExAnchorTop | ExAnchorBottom)) {
        y = clampPosition(anchorTop);
        h = clampSize(static_cast<int64>(parentH) - anchorTop - anchorBottom);
    } else if ((anchor & ExAnchorTop) != 0U) {
        y = clampPosition(anchorTop);
    } else if ((anchor & ExAnchorBottom) != 0U) {
        y = clampPosition(static_cast<int64>(parentH) - anchorBottom - h);
    }
    setGeometryFromAnchor(x, y, w, h);
}

void ExContainer::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    const int32 oldW = getW();
    const int32 oldH = getH();
    ExBasic::setGeometry(x, y, w, h);
    if (oldW == w && oldH == h) {
        return;
    }

    for (ExWidget* raw = getChildHead(); raw != nullptr; raw = raw->getBroNext()) {
        if (auto* child = exDocumentChild(raw)) {
            if (child != raw) raw->setArea(ExRect(0, 0, w, h));
            child->applyAnchorLayout(oldW, oldH, w, h);
        }
    }
}

void ExBasic::setEnabled(bool v) {
    if ((getFlags(Ex_Blocked) == 0U) == v) return;
    setFlags(Ex_Blocked, v ? Ex_BitFalse : Ex_BitTrue);
    changed();
    // Revoke capture, repeat and focus even when an ancestor is disabled mid-gesture.
    if (!v) (void)vanish(getWindow());
}

void ExBasic::changed() {
    updateOpaque();
    (void)damage();
}

void ExBasic::updateOpaque() {
    const bool opaque = ((bg >> 24) == 0xFFU) && (radius == 0) && !ExIsBase<ExXmlButton>(this);
    if (opaque != (getFlags(Ex_Opaque) != 0U)) {
        setOpaque(opaque);
        resetArea(); // the region behind this widget changed: let ExRender recompute visibility
    }
}

void ExBasic::emit(ExEvent ev, int32 value) {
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
    if (root.getFlags(Ex_Destroyed)) return nullptr;
    if (root.getId() == id) {
        return &root;
    }
    for (auto* child = root.getChildHead(); child; child = child->getBroNext()) {
        if (auto* widget = exDocumentChild(child)) {
            if (auto* match = widget->findById(id)) {
                return match;
            }
        }
    }
    return nullptr;
}

ExBasic* ExBasic::findById(const std::string& wid) {
    return findWidgetById(*this, wid);
}

const ExBasic* ExBasic::findById(const std::string& wid) const {
    return findWidgetById(*this, wid);
}

void ExBasic::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    try {
#endif
        const ExglCtx::Rect rc(wgtres->calcRect());
        paint(gl, rc);
        if (getFlags(Ex_FocusRender) && getFlags(Ex_Focused) && getWindow() &&
            getWindow()->getFocused() == this && rc.w > 4. && rc.h > 4.) {
            const ExglCtx::Rect ring(rc.x + 1., rc.y + 1., rc.w - 2., rc.h - 2.);
            strokeRoundRect(&gl, ring, radius > 0 ? radius : ExTheme::get().radius, 1.5, 0xFF80CCFFU);
        }
        if (debugOutline) {
            auto* const gc = &gl;
            gc->setSourceRgba(1., 0., 1., .8);
            gc->setLineWidth(1.);
            gc->rectangle(rc.x + .5, rc.y + .5, rc.w - 1., rc.h - 1.);
            gc->stroke();
        }
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
#endif
    gl.restoreDraw();
}

uint32 ExBasic::onActivate(ExBasic* w, ExCbInfo* cbinfo) {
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

void ExBasic::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    paintFrame(gl, rc);
}

uint32 ExBasic::onInput(ExCbInfo* cbinfo) {
    return Ex_Continue;
}

ExglCtx::Color ExBasic::toColor(uint32 argb) noexcept {
    return ExglCtx::Color(FD8V((argb >> 16) & 0xFFU), FD8V((argb >> 8) & 0xFFU),
                          FD8V(argb & 0xFFU), FD8V(argb >> 24));
}

static void setSource(ExglCtx* gc, uint32 argb) {
    gc->setSourceRgba(FD8V((argb >> 16) & 0xFFU),
            FD8V((argb >> 8) & 0xFFU), FD8V(argb & 0xFFU), FD8V(argb >> 24));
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

uint32 ExBasic::textColor() const noexcept {
    if (!getEnabled()) {
        return ExTheme::get().textDim;
    }
    return (fg != 0U) ? fg : ExTheme::get().text;
}

const ExRes& ExBasic::resources() const {
    return resourceScope ? *resourceScope : ExRes::get();
}

ExglCtx::FontFace* ExBasic::fontFace() const {
    return resources().font(font);
}

float64 ExBasic::fontPx() const noexcept {
    return static_cast<float64>((fontSize > 0) ? fontSize : ExTheme::get().fontSize);
}

void ExBasic::pathRoundRect(ExglCtx* gc, const ExglCtx::Rect& r, float64 rad) const {
    rad = std::min(rad, std::min(r.w, r.h) / 2.);
    if (rad <= 0.) {
        gc->rectangle(r.x, r.y, r.w, r.h);
        return;
    }
    const float64 x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h;
    gc->arc(x1 - rad, y0 + rad, rad, -M_PI / 2., 0.);
    gc->arc(x1 - rad, y1 - rad, rad, 0., M_PI / 2.);
    gc->arc(x0 + rad, y1 - rad, rad, M_PI / 2., M_PI);
    gc->arc(x0 + rad, y0 + rad, rad, M_PI, 3. * M_PI / 2.);
    gc->closePath();
}

void ExBasic::fillRoundRect(ExglCtx* gc, const ExglCtx::Rect& r, float64 rad, uint32 argb) const {
    if ((argb >> 24) == 0U) {
        return;
    }
    gc->newPath();
    pathRoundRect(gc, r, rad);
    setSource(gc, argb);
    gc->fill();
}

void ExBasic::strokeRoundRect(ExglCtx* gc, const ExglCtx::Rect& r, float64 rad, float64 lw, uint32 argb) const {
    if (lw <= 0. || (argb >> 24) == 0U) {
        return;
    }
    const ExglCtx::Rect in(r.x + lw / 2., r.y + lw / 2., r.w - lw, r.h - lw);
    gc->newPath();
    pathRoundRect(gc, in, std::max(0., rad - lw / 2.));
    setSource(gc, argb);
    gc->setLineWidth(lw);
    gc->stroke();
}


void ExBasic::paintFrame(ExglCtx& gl, const ExglCtx::Rect& rc) const {
    fillRoundRect(&gl, rc, radius, bg);
    if (borderWidth > 0) {
        const uint32 bc = (borderColor != 0U) ? borderColor : ExTheme::get().border;
        strokeRoundRect(&gl, rc, radius, borderWidth, bc);
    }
}

// Widget enum values are not ExglText bit flags.
static uint32 textAlignment(ExHAlign ha, ExVAlign va) noexcept {
    const uint32 h = ha == ExAlignLeft ? ExglText::Left : ha == ExAlignRight ? ExglText::Right : ExglText::Center;
    const uint32 v = va == ExAlignTop ? ExglText::Top : va == ExAlignBottom ? ExglText::Bottom : ExglText::VCenter;
    return h | v;
}

void ExBasic::drawText(ExglCtx& gl, std::string_view text, const ExglCtx::Rect& rc,
                        ExHAlign ha, ExVAlign va, uint32 argb, float64 px) const {
    if (text.empty()) return;
    ExglCtx::FontFace* const gff = fontFace();
    if (!gff) return;
    gl.set_font(gff, (px > 0.) ? px : fontPx());
    exDrawText<ExTextLayout>(&gl, text, rc, textAlignment(ha, va), [&] { setSource(&gl, argb); });
}

int32 ExBasic::localX(const ExCbInfo* cbinfo) const noexcept {
    return (cbinfo->exmsg != nullptr) ? (cbinfo->exmsg->pt.x - origin.x) : 0;
}

int32 ExBasic::localY(const ExCbInfo* cbinfo) const noexcept {
    return (cbinfo->exmsg != nullptr) ? (cbinfo->exmsg->pt.y - origin.y) : 0;
}

void ExBasic::captureBegin() {
    ExWindow* win = getWindow();
    if (win != nullptr) {
        win->setCapture(this);
    }
}

void ExBasic::captureEnd() {
    ExWindow* win = getWindow();
    if (win != nullptr && win->getCapture() == this) {
        win->setCapture(nullptr);
    }
}

// ExContainer
//
const ExClass ExContainer::klass = {
    "Container", "ExContainer", &ExBasic::klass, nullptr, 0U, 0U, true, nullptr,
    "abstract base of widgets that contain children"
};

// ExPanel
//
const ExClass ExPanel::klass = {
    "Panel", "ExPanel", &ExContainer::klass, nullptr, 0U, 0U, true,
    [](ExWidget* p) -> ExBasic* { return ExPanel::create(p); },
    "container with optional background and border"
};

EX_DEFINE_CREATE(ExPanel)

ExPanel* ExPanel::createBound(ExWidget* parent, std::shared_ptr<void> controller) {
    struct BoundPanel final : ExPanel {
        std::shared_ptr<void> keepAlive;
    };
    auto* panel = new BoundPanel();
    panel->keepAlive = std::move(controller);
    panel->setFlags(Ex_FreeMemory);
    panel->uiInit(parent);
    return panel;
}

// ExGroup
//
const ExClass ExGroup::klass = {
    "Group", "ExGroup", &ExContainer::klass, nullptr, 0U, 0U, true,
    [](ExWidget* p) -> ExBasic* { return ExGroup::create(p); },
    "lightweight container for organizing child widgets"
};

EX_DEFINE_CREATE(ExGroup)

// ExScreen
//
static const ExProp kScreenProps[] = {
    EX_P_STR(ExScreen, ExType::String, "title", getTitle, setTitle, "", "window title"),
};

const ExClass ExScreen::klass = {
    "Screen", "ExScreen", &ExContainer::klass, kScreenProps, sizeof(kScreenProps) / sizeof(kScreenProps[0]),
    0U, true, [](ExWidget* p) -> ExBasic* { return ExScreen::create(p); },
    "root element of a UI document"
};

EX_DEFINE_CREATE(ExScreen)

ExScreen* ExScreen::createIsolated(ExWidget* parent, const std::shared_ptr<ExRes>& scope) {
    ExScreen* screen = create(parent);
    if (screen) screen->resourceScope = scope;
    return screen;
}

// ExLabel
//
static const ExProp kImageProps[] = {
    EX_P_STR(ExLabel, ExType::Image, "src", getSrc, setSrc, "", "image resource id"),
    EX_P_ENUM(ExLabel, "fit", getFit, setFit, kFitNames, kFitCpp, "contain", "scaling mode"),
};

const ExClass ExLabel::imageClass = {
    "Image", "ExLabel", &ExBasic::klass, kImageProps, sizeof(kImageProps) / sizeof(kImageProps[0]),
    0U, false, [](ExWidget* p) -> ExBasic* { return ExLabel::createImage(p); },
    "bitmap image", "createImage"
};

ExLabel* ExLabel::createImage(ExWidget* parent) {
    auto* label = new ExLabel();
    label->imageOnly = true;
    label->setFlags(Ex_FreeMemory);
    label->uiInit(parent);
    return label;
}

void ExLabel::paintImage(ExglCtx& gl, const ExglCtx::Rect& rc) const {
    auto* const gc = &gl;
    ExImage* img = resources().image(src);
    if (img == nullptr || img->width <= 0 || img->height <= 0) { // placeholder
        setSource(gc, ExTheme::get().border);
        gc->setLineWidth(1.);
        gc->newPath();
        gc->rectangle(rc.x + .5, rc.y + .5, rc.w - 1., rc.h - 1.);
        gc->stroke();
        gc->moveTo(rc.x, rc.y);
        gc->lineTo(rc.x + rc.w, rc.y + rc.h);
        gc->stroke();
        gc->moveTo(rc.x + rc.w, rc.y);
        gc->lineTo(rc.x, rc.y + rc.h);
        gc->stroke();
        return;
    }
    const float64 iw = img->width;
    const float64 ih = img->height;
    float64 sx = 1., sy = 1., ox = rc.x, oy = rc.y;
    switch (fit) {
        case ExFitStretch:
            sx = rc.w / iw;
            sy = rc.h / ih;
            break;
        case ExFitContain:
            sx = sy = std::min(rc.w / iw, rc.h / ih);
            ox = rc.x + (rc.w - iw * sx) / 2.;
            oy = rc.y + (rc.h - ih * sy) / 2.;
            break;
        case ExFitCenter:
            ox = rc.x + (rc.w - iw) / 2.;
            oy = rc.y + (rc.h - ih) / 2.;
            break;
        default:
            break;
    }
    ExglClip clip(gc, rc);
    gc->drawImage(*img, ox, oy, sx*iw, sy*ih);
    clip.restore();
}

static const ExProp kLabelProps[] = {
    kImageProps[0], kImageProps[1],
    EX_P_STR(ExLabel, ExType::String, "text", getText, setText, "", "text"),
    EX_P_ENUM(ExLabel, "align", getAlign, setAlign, kHAlignNames, kHAlignCpp, "left", "horizontal alignment"),
    EX_P_ENUM(ExLabel, "valign", getVAlign, setVAlign, kVAlignNames, kVAlignCpp, "middle", "vertical alignment"),
    EX_P_BOOL(ExLabel, "wrap", getWrap, setWrap, "false", "wrap text inside the label"),
};

const ExClass ExLabel::klass = {
    "Label", "ExLabel", &ExBasic::klass, kLabelProps, sizeof(kLabelProps) / sizeof(kLabelProps[0]),
    0U, false, [](ExWidget* p) -> ExBasic* { return ExLabel::create(p); },
    "static text over an optional image"
};

EX_DEFINE_CREATE(ExLabel)

struct ExLabel::LineCache : ExTextLineCache<ExTextLayout> {};

bool ExLabel::assignText(std::string_view value) {
    if (text == value) return false;
    text = value;
    if (text.empty()) line.reset();
    return true;
}

void ExLabel::setText(std::string_view v) {
    if (assignText(v)) changed();
}

void ExLabel::setWrap(bool v) {
    if (v == getWrap()) return;
    if (v) {
        paragraph = std::make_unique<ExTextLayout::Block>();
        line.reset();
    } else {
        paragraph.reset();
    }
    changed();
}

void ExLabel::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    paintFrame(gl, rc);
    paintContent(gl, rc, textColor());
}

void ExLabel::paintContent(ExglCtx& gl, const ExglCtx::Rect& rc, uint32 color) const {
    if (imageOnly || !src.empty()) paintImage(gl, rc);
    if (imageOnly || text.empty()) return;
    const float64 pad = static_cast<float64>(borderWidth) + ((align == ExAlignCenter) ? 0. : 4.);
    const ExglCtx::Rect in(rc.x + pad, rc.y, rc.w - 2. * pad, rc.h);
    const auto ha = static_cast<ExHAlign>(align);
    const auto va = static_cast<ExVAlign>(valign);
    auto* const gff = fontFace();
    if (!gff) return;
    const double pixels = fontPx();
    gl.set_font(gff, pixels);
    if (!paragraph) {
        // A custom draw callback may use its own layout and never paint here.
        if (!line) line = std::make_shared<LineCache>();
        exDrawText<ExTextLayout>(&gl, text, in, textAlignment(ha, va), [&] { setSource(&gl, color); },
                                 line.get(), gff, pixels);
        return;
    }
    if (in.w <= 0. || in.h <= 0.) return;
    ExTextLayout::Block::Options options;
    options.wrap = ExTextLayout::Block::Wrap::PreferSpaces;
    options.align = textAlignment(ha, va);
    // The cached paragraph is independent of the widget's position and color.
    if (!paragraph->layout(&gl, text, {0., 0., in.w, in.h}, options)) return;
    ExglClip clip(&gl, in);
    setSource(&gl, color);
    paragraph->draw(&gl, in.x, in.y);
    clip.restore();
}

// ExXmlButton
//
static const ExProp kButtonProps[] = {
    EX_P_STR(ExXmlButton, ExType::String, "text", getText, setText, "", "caption"),
};

const ExClass ExXmlButton::klass = {
    "Button", "ExXmlButton", &ExBasic::klass, kButtonProps, sizeof(kButtonProps) / sizeof(kButtonProps[0]),
    ExEventBit(ExEvent::Click) | ExEventBit(ExEvent::Press) | ExEventBit(ExEvent::Release),
    false, [](ExWidget* p) -> ExBasic* { return ExXmlButton::create(p); },
    "push button"
};

EX_DEFINE_CREATE(ExXmlButton)

ExXmlButton::ExXmlButton() noexcept {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExXmlButton::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    uint32 face = (bg != 0U) ? bg : th.accent;
    if (!getEnabled()) {
        face = th.surface;
    } else if (getFlags(Ex_ButPressed | Ex_PtrEntered) == (Ex_ButPressed | Ex_PtrEntered)) {
        face = shade(face, -.25);
    } else if (getFlags(Ex_PtrEntered) != 0U) {
        face = shade(face, .12);
    }
    const float64 rad = (radius > 0) ? radius : th.radius;
    fillRoundRect(&gl, rc, rad, face);
    if (borderWidth > 0) {
        strokeRoundRect(&gl, rc, rad, borderWidth, (borderColor != 0U) ? borderColor : th.border);
    }
    const uint32 tc = !getEnabled() ? th.textDim : (fg != 0U) ? fg : th.accentText;
    drawText(gl, text, rc, ExAlignCenter, ExAlignMiddle, tc);
}

uint32 ExXmlButton::onInput(ExCbInfo* cbinfo) {
    switch (cbinfo->type) {
        case Ex_CbButPress: emit(ExEvent::Press, 0); break;
        case Ex_CbButRelease: emit(ExEvent::Release, 0); break;
        case Ex_CbActivate: emit(ExEvent::Click, 0); break;
        default: break;
    }
    return Ex_Continue;
}

// ExCheckBox
//
static const ExProp kCheckBoxProps[] = {
    EX_P_STR(ExCheckBox, ExType::String, "text", getText, setText, "", "label"),
    EX_P_BOOL(ExCheckBox, "checked", getChecked, setChecked, "false", "state"),
};

const ExClass ExCheckBox::klass = {
    "CheckBox", "ExCheckBox", &ExBasic::klass, kCheckBoxProps,
    sizeof(kCheckBoxProps) / sizeof(kCheckBoxProps[0]),
    ExEventBit(ExEvent::Change) | ExEventBit(ExEvent::Click),
    false, [](ExWidget* p) -> ExBasic* { return ExCheckBox::create(p); },
    "check box with label; onChange value is 0 or 1"
};

EX_DEFINE_CREATE(ExCheckBox)

ExCheckBox::ExCheckBox() noexcept : checked(false) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExCheckBox::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    paintFrame(gl, rc);
    auto* const gc = &gl;
    const float64 box = std::min(rc.h - 4., std::round(fontPx() * 1.25));
    const ExglCtx::Rect br(rc.x + 2., rc.y + (rc.h - box) / 2., box, box);
    uint32 face = (checked && getEnabled()) ? th.accent : th.surface;
    if (getEnabled() && getFlags(Ex_PtrEntered) != 0U) {
        face = shade(face, .12);
    }
    fillRoundRect(gc, br, 3., face);
    if (!checked) {
        strokeRoundRect(gc, br, 3., 1.5, th.border);
    } else {
        setSource(gc, getEnabled() ? th.accentText : th.textDim);
        gc->setLineWidth(std::max(2., box / 8.));
        gc->newPath();
        gc->moveTo(br.x + box * .22, br.y + box * .52);
        gc->lineTo(br.x + box * .42, br.y + box * .72);
        gc->lineTo(br.x + box * .78, br.y + box * .30);
        gc->stroke();
    }
    const ExglCtx::Rect tr(br.x + box + 8., rc.y, rc.w - box - 10., rc.h);
    drawText(gl, text, tr, ExAlignLeft, ExAlignMiddle, textColor());
}

uint32 ExCheckBox::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        const auto alive = lifetime();
        setChecked(!checked);
        emit(ExEvent::Change, checked ? 1 : 0);
        if (!alive.expired()) emit(ExEvent::Click, 0);
    }
    return Ex_Continue;
}

// ExSwitch
//
static const ExProp kSwitchProps[] = {
    EX_P_BOOL(ExSwitch, "checked", getChecked, setChecked, "false", "state"),
};

const ExClass ExSwitch::klass = {
    "Switch", "ExSwitch", &ExBasic::klass, kSwitchProps, sizeof(kSwitchProps) / sizeof(kSwitchProps[0]),
    ExEventBit(ExEvent::Change), false,
    [](ExWidget* p) -> ExBasic* { return ExSwitch::create(p); },
    "on/off toggle; onChange value is 0 or 1"
};

EX_DEFINE_CREATE(ExSwitch)

ExSwitch::ExSwitch() noexcept : checked(false) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExSwitch::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    paintFrame(gl, rc);
    auto* const gc = &gl;
    const float64 th_h = std::min(rc.h, rc.w / 1.8);
    const float64 th_w = th_h * 1.8;
    const ExglCtx::Rect tr(rc.x, rc.y + (rc.h - th_h) / 2., th_w, th_h);
    uint32 track = (checked && getEnabled()) ? th.accent : th.surface;
    if (getEnabled() && getFlags(Ex_PtrEntered) != 0U) {
        track = shade(track, .12);
    }
    fillRoundRect(gc, tr, th_h / 2., track);
    const float64 kr = th_h / 2. - 3.;
    const float64 kx = checked ? (tr.x + th_w - th_h / 2.) : (tr.x + th_h / 2.);
    setSource(gc, getEnabled() ? 0xFFFFFFFFU : th.textDim);
    gc->newPath();
    gc->arc(kx, tr.y + th_h / 2., std::max(1., kr), 0., 2. * M_PI);
    gc->fill();
}

uint32 ExSwitch::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        setChecked(!checked);
        emit(ExEvent::Change, checked ? 1 : 0);
    }
    return Ex_Continue;
}

// ExSlider
//
static const ExProp kSliderProps[] = {
    EX_P_INT(ExSlider, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    EX_P_INT(ExSlider, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    EX_P_INT(ExSlider, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
};

const ExClass ExSlider::klass = {
    "Slider", "ExSlider", &ExBasic::klass, kSliderProps, sizeof(kSliderProps) / sizeof(kSliderProps[0]),
    ExEventBit(ExEvent::Change), false,
    [](ExWidget* p) -> ExBasic* { return ExSlider::create(p); },
    "horizontal slider; onChange value is the new value"
};

EX_DEFINE_CREATE(ExSlider)

ExSlider::ExSlider() noexcept : minv(0), maxv(100), value(0) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExSlider::setValue(int32 v) {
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

void ExSlider::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    paintFrame(gl, rc);
    auto* const gc = &gl;
    const float64 kr = std::max(4., std::min(rc.h / 2. - 1., 10.));
    const float64 x0 = rc.x + kr;
    const float64 x1 = rc.x + rc.w - kr;
    const float64 cy = rc.y + rc.h / 2.;
    const float64 kx = x0 + (x1 - x0) * ratioOf(value, minv, maxv);
    const ExglCtx::Rect track(x0, cy - 3., x1 - x0, 6.);
    fillRoundRect(gc, track, 3., th.surface);
    fillRoundRect(gc, ExglCtx::Rect(x0, cy - 3., kx - x0, 6.), 3., getEnabled() ? th.accent : th.border);
    uint32 knob = getEnabled() ? 0xFFFFFFFFU : th.textDim;
    if (getEnabled() && getFlags(Ex_ButPressed) != 0U) {
        knob = shade(knob, -.15);
    }
    setSource(gc, knob);
    gc->newPath();
    gc->arc(kx, cy, kr, 0., 2. * M_PI);
    gc->fill();
}

void ExSlider::trackTo(int32 x) {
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
        emit(ExEvent::Change, v);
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

uint32 ExSlider::onInput(ExCbInfo* cbinfo) {
    int32 next;
    if (rangeKey(cbinfo, value, minv, maxv, 1, next)) {
        if (value != next) {
            setValue(next);
            emit(ExEvent::Change, next);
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

// ExProgressBar
//
static const ExProp kProgressProps[] = {
    EX_P_INT(ExProgressBar, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    EX_P_INT(ExProgressBar, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    EX_P_INT(ExProgressBar, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
};

const ExClass ExProgressBar::klass = {
    "ProgressBar", "ExProgressBar", &ExBasic::klass, kProgressProps,
    sizeof(kProgressProps) / sizeof(kProgressProps[0]), 0U, false,
    [](ExWidget* p) -> ExBasic* { return ExProgressBar::create(p); },
    "read-only progress bar"
};

EX_DEFINE_CREATE(ExProgressBar)

void ExProgressBar::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    paintFrame(gl, rc);
    auto* const gc = &gl;
    const float64 rad = (radius > 0) ? radius : rc.h / 2.;
    fillRoundRect(gc, rc, rad, th.surface);
    const float64 w = rc.w * ratioOf(value, minv, maxv);
    if (w > 0.) {
        ExglClip clip(gc, {rc.x, rc.y, w, rc.h});
        fillRoundRect(gc, rc, rad, getEnabled() ? ((fg != 0U) ? fg : th.accent) : th.border);
        clip.restore();
    }
}

static std::string itemAt(const std::vector<std::string>& list, int32 index) {
    return (index >= 0 && index < static_cast<int32>(list.size())) ? list[static_cast<size_t>(index)] : std::string();
}

static uint32 withAlpha(uint32 argb, uint32 alpha) {
    return (argb & 0x00FFFFFFU) | (alpha << 24);
}

// ExRadioButton
//
static const ExProp kRadioProps[] = {
    EX_P_STR(ExRadioButton, ExType::String, "text", getText, setText, "", "label"),
    EX_P_BOOL(ExRadioButton, "checked", getChecked, setChecked, "false",
                "state; checking one clears the others of its group"),
    EX_P_STR(ExRadioButton, ExType::String, "group", getGroup, setGroup, "",
               "group name; buttons with the same parent and group are exclusive"),
};

const ExClass ExRadioButton::klass = {
    "RadioButton", "ExRadioButton", &ExBasic::klass, kRadioProps,
    sizeof(kRadioProps) / sizeof(kRadioProps[0]),
    ExEventBit(ExEvent::Change) | ExEventBit(ExEvent::Click),
    false, [](ExWidget* p) -> ExBasic* { return ExRadioButton::create(p); },
    "one choice of a group; onChange value is 1 for the newly checked button"
};

EX_DEFINE_CREATE(ExRadioButton)

ExRadioButton::ExRadioButton() noexcept : checked(false) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExRadioButton::setChecked(bool v) {
    checked = v;
    if (v) {
        clearOthers();
    }
    changed();
}

void ExRadioButton::setGroup(const std::string& v) {
    group = v;
    if (checked) {
        clearOthers();
    }
}

void ExRadioButton::clearOthers() {
    ExWidget* p = getParent();
    if (p == nullptr) {
        return;
    }
    for (ExWidget* c = p->getChildHead(); c != nullptr; c = c->getBroNext()) {
        if (c != this && ExIsBase<ExRadioButton>(c)) {
            ExRadioButton* r = static_cast<ExRadioButton*>(c);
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
        if (ExIsBase<ExRadioButton>(child)) {
            auto* const candidate = static_cast<Button*>(child);
            if (candidate->getChecked() && candidate->getGroup() == button.getGroup()) {
                return candidate;
            }
        }
    }
    return nullptr;
}

ExRadioButton* ExRadioButton::getCheckedInGroup() {
    return checkedRadioButton(*this);
}

const ExRadioButton* ExRadioButton::getCheckedInGroup() const {
    return checkedRadioButton(*this);
}

void ExRadioButton::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    paintFrame(gl, rc);
    auto* const gc = &gl;
    const float64 d = std::max(4., std::min(rc.h - 4., std::round(fontPx() * 1.25)));
    const float64 r = d / 2.;
    const float64 cx = rc.x + 2. + r;
    const float64 cy = rc.y + rc.h / 2.;
    uint32 face = (checked && getEnabled()) ? th.accent : th.surface;
    if (getEnabled() && getFlags(Ex_PtrEntered) != 0U) {
        face = shade(face, .12);
    }
    setSource(gc, face);
    gc->newPath();
    gc->arc(cx, cy, r, 0., 2. * M_PI);
    gc->fill();
    if (!checked) {
        setSource(gc, th.border);
        gc->setLineWidth(1.5);
        gc->newPath();
        gc->arc(cx, cy, r - .75, 0., 2. * M_PI);
        gc->stroke();
    } else {
        setSource(gc, getEnabled() ? th.accentText : th.textDim);
        gc->newPath();
        gc->arc(cx, cy, r * .4, 0., 2. * M_PI);
        gc->fill();
    }
    const ExglCtx::Rect tr(rc.x + 2. + d + 8., rc.y, rc.w - d - 10., rc.h);
    drawText(gl, text, tr, ExAlignLeft, ExAlignMiddle, textColor());
}

uint32 ExRadioButton::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        if (!checked) {
            const auto alive = lifetime();
            setChecked(true);
            emit(ExEvent::Change, 1);
            if (alive.expired()) return Ex_Continue;
        }
        emit(ExEvent::Click, 0);
    }
    return Ex_Continue;
}

// ExSpinBox
//
static const ExProp kSpinProps[] = {
    EX_P_INT(ExSpinBox, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    EX_P_INT(ExSpinBox, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    EX_P_INT(ExSpinBox, "step", getStep, setStep, 1, 1000000, "1", "increment per tap or repeat"),
    EX_P_INT(ExSpinBox, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
    EX_P_STR(ExSpinBox, ExType::String, "suffix", getSuffix, setSuffix, "", "unit shown after the value"),
};

const ExClass ExSpinBox::klass = {
    "SpinBox", "ExSpinBox", &ExBasic::klass, kSpinProps, sizeof(kSpinProps) / sizeof(kSpinProps[0]),
    ExEventBit(ExEvent::Change), false,
    [](ExWidget* p) -> ExBasic* { return ExSpinBox::create(p); },
    "number with -/+ buttons; onChange value is the new value"
};

EX_DEFINE_CREATE(ExSpinBox)

ExSpinBox::ExSpinBox() noexcept : minv(0), maxv(100), step(1), value(0), pressed(0) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

bool ExSpinBox::stepBy(int32 dir) {
    if (maxv < minv || dir == 0) {
        return false;
    }
    int64 nv = static_cast<int64>(value) + static_cast<int64>(dir) * std::max(1, step);
    nv = std::max(static_cast<int64>(minv), std::min(static_cast<int64>(maxv), nv));
    if (nv == value) {
        return false;
    }
    setValue(static_cast<int32>(nv));
    emit(ExEvent::Change, value);
    return true;
}

int32 ExSpinBox::partAt(int32 x) const noexcept {
    const int32 bw = std::min(area.h, area.w / 3);
    if (x < bw) {
        return -1;
    }
    if (x >= area.w - bw) {
        return 1;
    }
    return 0;
}

void ExSpinBox::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    auto* const gc = &gl;
    const float64 rad = (radius > 0) ? radius : th.radius;
    fillRoundRect(gc, rc, rad, (bg != 0U) ? bg : th.surface);
    if (borderWidth > 0) {
        strokeRoundRect(gc, rc, rad, borderWidth, (borderColor != 0U) ? borderColor : th.border);
    }
    const float64 bw = std::min(rc.h, std::floor(rc.w / 3.));
    for (int32 dir = -1; dir <= 1; dir += 2) {
        const bool can = getEnabled() && ((dir < 0) ? (value > minv) : (value < maxv));
        const ExglCtx::Rect br((dir < 0) ? rc.x + 3. : rc.x + rc.w - bw + 3., rc.y + 3., bw - 6., rc.h - 6.);
        uint32 face = can ? th.accent : shade(th.surface, .1);
        if (can && pressed == dir && getFlags(Ex_ButPressed | Ex_PtrEntered) == (Ex_ButPressed | Ex_PtrEntered)) {
            face = shade(face, -.25);
        }
        fillRoundRect(gc, br, std::max(0., rad - 2.), face);
        const float64 g = std::max(4., std::min(br.w, br.h) * .36);
        const float64 gx = br.x + br.w / 2.;
        const float64 gy = br.y + br.h / 2.;
        setSource(gc, can ? th.accentText : th.textDim);
        gc->setLineWidth(std::max(2., g / 6.));
        gc->newPath();
        gc->moveTo(gx - g / 2., gy);
        gc->lineTo(gx + g / 2., gy);
        if (dir > 0) {
            gc->stroke();
            gc->moveTo(gx, gy - g / 2.);
            gc->lineTo(gx, gy + g / 2.);
        }
        gc->stroke();
    }
    const ExglCtx::Rect vr(rc.x + bw, rc.y, rc.w - 2. * bw, rc.h);
    drawText(gl, std::to_string(value) + suffix, vr, ExAlignCenter, ExAlignMiddle, textColor());
}

uint32 ExSpinBox::onInput(ExCbInfo* cbinfo) {
    int32 next;
    if (rangeKey(cbinfo, value, minv, maxv, std::max(1, step), next)) {
        if (value != next) {
            setValue(next);
            emit(ExEvent::Change, next);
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

// ExListBox
//
static const ExProp kListProps[] = {
    EX_P_STR(ExListBox, ExType::String, "items", getItems, setItems, "", "rows separated by '|'"),
    EX_P_INT(ExListBox, "selected", getSelected, setSelected, -1, 32767, "-1", "selected row, -1 for none"),
    EX_P_INT(ExListBox, "itemHeight", getItemHeight, setItemHeight, 0, 1024, "0",
               "row height; 0 derives it from the font size"),
};

const ExClass ExListBox::klass = {
    "ListBox", "ExListBox", &ExBasic::klass, kListProps, sizeof(kListProps) / sizeof(kListProps[0]),
    ExEventBit(ExEvent::Change) | ExEventBit(ExEvent::Click), false,
    [](ExWidget* p) -> ExBasic* { return ExListBox::create(p); },
    "scrollable list; drag to scroll; onClick value is the tapped row, onChange the new selection"
};

EX_DEFINE_CREATE(ExListBox)

ExListBox::ExListBox() noexcept
    : selected(-1), itemHeight(0), scroll(0), pressY(0), pressScroll(0), dragging(false) {
    (void)setFlags(Ex_Selectable);
}

void ExListBox::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    const bool firstLayout = area.h <= 0;
    ExBasic::setGeometry(x, y, w, h);
    scroll = std::min(scroll, maxScroll());
    if (firstLayout) ensureVisible(selected); // XML properties can precede geometry.
}

void ExListBox::setItems(const std::string& v) {
    rowCache.reset();
    if (v.empty()) {
        // A cleared list should not retain a large source string or row table.
        std::string().swap(items);
        std::vector<std::string>().swap(list);
    } else {
        items = v;
        exListSplit(items, list);
    }
    selected = exListSelection(selected, getItemCount());
    scroll = std::min(scroll, maxScroll());
    ensureVisible(selected);
    changed();
}

void ExListBox::setSelected(int32 v) {
    // XML may supply selected before items. Until then getSelected() reports -1.
    selected = list.empty() ? std::max(-1, v) : exListSelection(v, getItemCount());
    ensureVisible(selected);
    changed();
}

void ExListBox::setItemHeight(int32 v) {
    itemHeight = std::max(0, v);
    scroll = std::min(scroll, maxScroll());
    ensureVisible(selected);
    changed();
}

std::string ExListBox::getItem(int32 index) const {
    return itemAt(list, index);
}

int32 ExListBox::rowHeight() const noexcept {
    return (itemHeight > 0) ? itemHeight : std::max(8, static_cast<int32>(std::lround(fontPx() * 2.)));
}

int32 ExListBox::viewHeight() const noexcept {
    return clampSize(static_cast<int64>(area.h) - 2LL * borderWidth);
}

int32 ExListBox::maxScroll() const noexcept {
    return clampSize(static_cast<int64>(getItemCount()) * rowHeight() - viewHeight());
}

int32 ExListBox::getScroll() const noexcept {
    // Font, border and inherited geometry changes can alter the viewport.
    return std::min(scroll, maxScroll());
}

void ExListBox::scrollTo(int32 y) {
    const int32 v = std::max(0, std::min(maxScroll(), y));
    if (v != scroll) {
        scroll = v;
        changed();
    }
}

void ExListBox::ensureVisible(int32 index) {
    if (index < 0 || index >= getItemCount() || area.h <= 0) {
        return;
    }
    scrollTo(clampSize(exListVisibleOffset(getScroll(), index, viewHeight(), rowHeight())));
}

struct ExListBox::RowCache : ExTextRowCache<ExTextLayout> {};

void ExListBox::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    auto* const gc = &gl;
    const float64 rad = radius;
    const float64 bw = borderWidth;
    fillRoundRect(gc, rc, rad, (bg != 0U) ? bg : th.surface);
    const int32 offset = getScroll();
    const ExglCtx::Rect in(rc.x + bw, rc.y + bw, rc.w - 2. * bw, rc.h - 2. * bw);
    const int32 rh = rowHeight();
    const int32 n = getItemCount();
    ExglClip clip(gc, in);
    // One extra slot covers both partial rows while scrolling by pixels.
    const size_t cap = std::min(list.size(), (static_cast<size_t>(viewHeight()) + rh - 1) / rh + 1);
    auto* const gff = cap ? fontFace() : nullptr;
    const auto px = fontPx();
    if (gff) {
        if (!rowCache) rowCache = std::make_shared<RowCache>();
        gl.set_font(gff, px);
    }
    for (int32 i = offset / rh; i < n; ++i) {
        const float64 y = in.y + static_cast<float64>(i) * rh - offset;
        if (y >= in.y + in.h) {
            break;
        }
        const ExglCtx::Rect row(in.x, y, in.w, static_cast<float64>(rh));
        uint32 tc = textColor();
        if (i == selected) {
            fillRoundRect(gc, row, 0., getEnabled() ? th.accent : th.border);
            tc = getEnabled() ? th.accentText : th.textDim;
        } else if (i > 0) {
            setSource(gc, withAlpha(th.border, 0x80U));
            gc->setLineWidth(1.);
            gc->newPath();
            gc->moveTo(row.x + 8., y + .5);
            gc->lineTo(row.x + row.w - 8., y + .5);
            gc->stroke();
        }
        const auto& text = list[static_cast<size_t>(i)];
        if (gff && !text.empty()) {
            exDrawText<ExTextLayout>(gc, text, ExglCtx::Rect(row.x + 10., row.y, row.w - 20., row.h),
                                     ExglText::Left | ExglText::VCenter, [&] { setSource(gc, tc); },
                                     rowCache->slot(i, cap, text), gff, px);
        }
    }
    const int32 ms = maxScroll();
    if (ms > 0) { // scroll indicator
        const float64 content = static_cast<float64>(n) * rh;
        const float64 bar = std::max(16., in.h * in.h / content);
        const float64 by = in.y + (in.h - bar) * static_cast<float64>(offset) / static_cast<float64>(ms);
        fillRoundRect(gc, ExglCtx::Rect(in.x + in.w - 6., by, 4., bar), 2., withAlpha(th.text, 0x60U));
    }
    clip.restore();
    if (borderWidth > 0) {
        strokeRoundRect(gc, rc, rad, borderWidth, (borderColor != 0U) ? borderColor : th.border);
    }
}

uint32 ExListBox::onInput(ExCbInfo* cbinfo) {
    switch (cbinfo->type) {
        case Ex_CbKeyPress:
        case Ex_CbKeyRepeat: {
            if (!cbinfo->exmsg) break;
            const uint32 key = static_cast<uint32>(cbinfo->exmsg->wParam);
            if (key == VK_RETURN || key == VK_SPACE) {
                if (cbinfo->type == Ex_CbKeyPress && getSelected() >= 0) {
                    emit(ExEvent::Click, selected);
                }
                return Ex_Break;
            }
            const int32 rh = rowHeight();
            const auto next = exListNavigate(key, getSelected(), getScroll() / rh, getItemCount(),
                                             std::max(1, viewHeight() / rh));
            if (!next) break;
            if (*next != getSelected()) {
                setSelected(*next);
                emit(ExEvent::Change, *next);
            } else {
                ensureVisible(*next);
            }
            return Ex_Break;
        }
        case Ex_CbActivate:
            // Pointer activation is already handled at release.
            if (cbinfo->exmsg && cbinfo->exmsg->message == WM_KEYDOWN && getSelected() >= 0) {
                emit(ExEvent::Click, selected);
                return Ex_Break;
            }
            break;
        case Ex_CbButPress:
            // A combo can receive the next press before its first paint.
            pressY = cbinfo->exmsg ? cbinfo->exmsg->pt.y - getRect().y : 0;
            pressScroll = getScroll();
            dragging = false;
            captureBegin();
            break;
        case Ex_CbPtrMove:
        case Ex_CbButRelease: {
            if (!getWindow() || getWindow()->getCapture() != this) break;
            const bool cancelled = !cbinfo->exmsg || (cbinfo->exmsg->flag & Ex_PtrCancelled) != 0U;
            const ExRect bounds = getRect();
            if (!cancelled) {
                // A short drag may deliver only a press and release.
                const int64 dy = static_cast<int64>(cbinfo->exmsg->pt.y) - bounds.y - pressY;
                dragging = dragging || std::abs(dy) > 6;
                if (dragging) scrollTo(clampSize(pressScroll - dy));
            }
            if (cbinfo->type == Ex_CbPtrMove) break;
            captureEnd();
            const bool tap = !dragging && !cancelled;
            dragging = false;
            // Capture also delivers releases beyond the visible part of a row.
            if (!tap || !isSelectable(cbinfo->exmsg->pt)) break;
            const int64 lx = static_cast<int64>(cbinfo->exmsg->pt.x) - bounds.x;
            const int64 ly = static_cast<int64>(cbinfo->exmsg->pt.y) - bounds.y - borderWidth;
            if (lx < 0 || lx >= area.w || ly < 0 || ly >= viewHeight()) {
                break;
            }
            const int32 idx = clampSize((ly + getScroll()) / rowHeight());
            if (idx < getItemCount()) {
                if (idx != selected) {
                    selected = idx;
                    changed();
                    const auto alive = lifetime();
                    emit(ExEvent::Change, idx);
                    if (alive.expired()) break;
                }
                emit(ExEvent::Click, idx); // may close a combo popup: nothing after this
            }
            break;
        }
        default:
            break;
    }
    return Ex_Continue;
}

// ExComboBox
//
static const ExProp kComboProps[] = {
    EX_P_STR(ExComboBox, ExType::String, "items", getItems, setItems, "", "choices separated by '|'"),
    EX_P_INT(ExComboBox, "selected", getSelected, setSelected, -1, 32767, "-1", "selected choice, -1 for none"),
    EX_P_STR(ExComboBox, ExType::String, "placeholder", getPlaceholder, setPlaceholder, "",
               "text shown when nothing is selected"),
    EX_P_INT(ExComboBox, "maxVisible", getMaxVisible, setMaxVisible, 1, 50, "6",
               "rows shown in the drop-down before it scrolls"),
};

const ExClass ExComboBox::klass = {
    "ComboBox", "ExComboBox", &ExBasic::klass, kComboProps, sizeof(kComboProps) / sizeof(kComboProps[0]),
    ExEventBit(ExEvent::Change), false,
    [](ExWidget* p) -> ExBasic* { return ExComboBox::create(p); },
    "drop-down selector; onChange value is the new index"
};

EX_DEFINE_CREATE(ExComboBox)

ExComboBox::ExComboBox() : selected(-1), maxVisible(6), popup(nullptr) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
    const bool attached = addListener(destroyedListener, Ex_CbDestroyed);
    exassert(attached);
}

void ExComboBox::setItems(const std::string& v) {
    const auto alive = lifetime();
    close(); // A popup has its own copy of the choices.
    if (alive.expired()) return;
    items = v;
    exListSplit(items, list);
    selected = exListSelection(selected, getItemCount());
    changed();
}

void ExComboBox::setSelected(int32 v) {
    selected = list.empty() ? std::max(-1, v) : exListSelection(v, getItemCount());
    if (popup) popup->getList()->setSelected(selected);
    changed();
}

std::string ExComboBox::getItem(int32 index) const {
    return itemAt(list, index);
}

void ExComboBox::open() {
    if (popup != nullptr || list.empty() || getWindow() == nullptr || getFlags(Ex_Destroyed) != 0U) {
        return;
    }
    // Isolated document popups belong to their own Screen, not application chrome
    // or an enclosing modal layer. Legacy widgets use their topmost ExBasic.
    const bool isolated = hasIsolatedResources();
    ExBasic* root = this;
    int32 x = 0;
    int32 y = 0;
    for (ExWidget* w = this; w != nullptr && ExIsBase<ExBasic>(w); w = w->getParent()) {
        root = static_cast<ExBasic*>(w);
        x += root->getX();
        y += root->getY();
        if (isolated && ExIsBase<ExScreen>(w)) break;
    }
    x -= root->getX();
    y -= root->getY();
    popup = ExComboPopup::create(this, root, x, y);
    changed();
}

void ExComboBox::close() {
    ExComboPopup* p = popup;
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

void ExComboBox::choose(int32 index) {
    const auto alive = lifetime();
    close();
    if (!alive.expired() && index != selected && index >= 0 && index < getItemCount()) {
        setSelected(index);
        emit(ExEvent::Change, index);
    }
}

uint32 ExComboBox::onDestroyed(ExComboBox* w, ExCbInfo* cbinfo) {
    close();
    return Ex_Continue;
}

void ExComboBox::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    auto* const gc = &gl;
    const float64 rad = (radius > 0) ? radius : th.radius;
    uint32 face = (bg != 0U) ? bg : th.surface;
    if (getEnabled() && (popup != nullptr || getFlags(Ex_PtrEntered) != 0U)) {
        face = shade(face, .1);
    }
    fillRoundRect(gc, rc, rad, face);
    const float64 lw = (borderWidth > 0) ? borderWidth : 1.;
    const uint32 bc = (popup != nullptr && getEnabled()) ? th.accent : (borderColor != 0U) ? borderColor : th.border;
    strokeRoundRect(gc, rc, rad, lw, bc);
    const float64 aw = std::min(rc.h, 36.);
    const float64 ax = rc.x + rc.w - aw / 2. - 4.;
    const float64 ay = rc.y + rc.h / 2.;
    const float64 g = std::max(3., aw * .14);
    setSource(gc, getEnabled() ? textColor() : th.textDim);
    gc->setLineWidth(2.);
    gc->newPath();
    if (popup != nullptr) { // chevron up while open
        gc->moveTo(ax - g, ay + g / 2.);
        gc->lineTo(ax, ay - g / 2.);
        gc->lineTo(ax + g, ay + g / 2.);
    } else {
        gc->moveTo(ax - g, ay - g / 2.);
        gc->lineTo(ax, ay + g / 2.);
        gc->lineTo(ax + g, ay - g / 2.);
    }
    gc->stroke();
    const ExglCtx::Rect tr(rc.x + 12., rc.y, rc.w - aw - 16., rc.h);
    if (selected >= 0 && selected < getItemCount()) {
        drawText(gl, list[static_cast<size_t>(selected)], tr, ExAlignLeft, ExAlignMiddle, textColor());
    } else {
        drawText(gl, placeholder, tr, ExAlignLeft, ExAlignMiddle, th.textDim);
    }
}

uint32 ExComboBox::onInput(ExCbInfo* cbinfo) {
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
        const auto next = exListNavigate(key, getSelected(), 0, getItemCount(), std::max(1, maxVisible));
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

// ExComboPopup
//
namespace {

// An isolated screen may itself be clipped by a dialog or a preview. A
// pending resize can invalidate the input extents of the whole subtree.
bool comboLayoutPending(const ExWidget* w) {
    for (; w; w = w->getParent()) {
        if (w->getFlags(Ex_Exposed)) return true;
        if (w->isClassDisjoint()) break;
    }
    return false;
}

bool comboContains(const ExWidget* w, const ExPoint& pt) {
    if (!w) return false;
    ExRect bounds = w->getRect();
    for (;;) {
        if (!w->isFlagVisible() || !bounds.contain(pt)) return false;
        if (w->isClassDisjoint() || !w->getParent()) return true;
        bounds.x -= w->area.x;
        bounds.y -= w->area.y;
        w = w->getParent();
        bounds.w = w->area.w;
        bounds.h = w->area.h;
    }
}

class ExComboList final : public ExListBox {
public:
    explicit ExComboList(ExWidget* popup) {
        (void)setFlags(Ex_FreeMemory);
        uiInit(popup);
    }

    bool isSelectable(const ExPoint& pt) override {
        return comboLayoutPending(this) ? comboContains(this, pt) : isSelectContainPoint(pt);
    }
};

int32 comboListY(int32 y, int32 height, int32 listHeight, int32 rootHeight) noexcept {
    const int64 below = static_cast<int64>(y) + height + 4;
    const int64 above = static_cast<int64>(y) - 4 - listHeight;
    return clampPosition(below + listHeight > rootHeight && above >= 0 ? above : below);
}

} // namespace

ExComboPopup::ExComboPopup(ExComboBox* owner) : owner(owner), list(nullptr) {
    (void)setFlags(Ex_Selectable);
    const bool attached = addListener(destroyedListener, Ex_CbDestroyed);
    exassert(attached);
}

void ExComboPopup::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    if (applyingAnchor && owner && parent && list) {
        // The owning control has already followed its anchors.
        const ExRect field = owner->getRect();
        const ExRect root = parent->getRect();
        x = field.x - root.x;
        y = comboListY(field.y - root.y, field.h, h, root.h);
        w = field.w;
        list->setGeometry(0, 0, w, h);
    }
    ExBasic::setGeometry(x, y, w, h);
    updateSelect();
}

void ExComboPopup::updateSelect() noexcept {
    if (!parent) return;
    setSelect(ExBox(std::max(0, area.x), std::max(0, area.y),
                    clampSize(static_cast<int64>(parent->area.w) - area.x - area.w),
                    clampSize(static_cast<int64>(parent->area.h) - area.y - area.h)));
}

bool ExComboPopup::isSelectable(const ExPoint& pt) {
    // The list receives taps first. Bound the expanded margins to the visible
    // root, even before the first paint or when the entire list is clipped out.
    if (comboLayoutPending(this)) return comboContains(parent, pt);
    if (!parent || !parent->isExtentContainPoint(pt)) return false;
    if (extent.empty() || isSelectContainPoint(pt)) return true;
    // ExWidget::setSize() and setArea() can grow the root without applying anchors.
    updateSelect();
    return isSelectContainPoint(pt);
}

ExComboPopup* ExComboPopup::create(ExComboBox* owner, ExBasic* root, int32 x, int32 y) {
    ExComboPopup* p = new ExComboPopup(owner);
    (void)p->setFlags(Ex_FreeMemory);
    p->uiInit(root); // last child: drawn above everything else in the screen

    const ExTheme& th = ExTheme::get();
    const int32 rh = std::max(24, owner->getH());
    const int32 rows = std::min(owner->getItemCount(), std::max(1, owner->getMaxVisible()));
    const int32 lh = clampSize(static_cast<int64>(rows) * rh + 2);
    p->setGeometry(x, comboListY(y, owner->getH(), lh, root->getH()), owner->getW(), lh);
    ExListBox* l = new ExComboList(p);
    l->setFont(owner->getFont());
    l->setFontSize(owner->getFontSize());
    l->setFg(owner->getFg());
    l->setBg(shade(th.surface, .06));
    l->setBorderColor(th.accent);
    l->setBorderWidth(1);
    l->setRadius(std::min(owner->getRadius() > 0 ? owner->getRadius() : th.radius, 8));
    l->setItemHeight(rh);
    l->setItems(owner->getItems());
    l->setGeometry(0, 0, owner->getW(), lh);
    l->setSelected(owner->getSelected());
    l->on(ExEvent::Click, [p](ExBasic&, int32 v) {
        if (p->owner != nullptr) {
            p->owner->choose(v);
        }
    });
    p->list = l;
    p->link(p, &ExComboPopup::onRelease, Ex_CbActivate);
    l->link(p, &ExComboPopup::onRelease, Ex_CbActivate);
    return p;
}

uint32 ExComboPopup::onRelease(ExBasic* w, ExCbInfo* cbinfo) {
    // After a drag or cancellation, Tab should still move from the combo in document order.
    ExWindow* win = getWindow();
    if (cbinfo->type == Ex_CbButRelease && owner && win && win->getFocused() == w) {
        win->giveFocus(owner);
    }
    return Ex_Continue;
}

uint32 ExComboPopup::onInput(ExCbInfo* cbinfo) {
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

uint32 ExComboPopup::onDestroyed(ExComboPopup* w, ExCbInfo* cbinfo) {
    ExComboBox* o = owner;
    owner = nullptr;
    if (o != nullptr && o->popup == this) {
        o->popup = nullptr;
        if (o->getFlags(Ex_Destroyed) == 0U) {
            o->changed();
        }
    }
    return Ex_Continue;
}

// ExTabBar
//
static const ExProp kTabProps[] = {
    EX_P_STR(ExTabBar, ExType::String, "items", getItems, setItems, "", "tab captions separated by '|'"),
    EX_P_INT(ExTabBar, "selected", getSelected, setSelected, -1, 32767, "0", "selected tab, -1 for none"),
};

const ExClass ExTabBar::klass = {
    "TabBar", "ExTabBar", &ExBasic::klass, kTabProps, sizeof(kTabProps) / sizeof(kTabProps[0]),
    ExEventBit(ExEvent::Change), false,
    [](ExWidget* p) -> ExBasic* { return ExTabBar::create(p); },
    "row of equal-width tabs (segmented control); onChange value is the new index"
};

EX_DEFINE_CREATE(ExTabBar)

ExTabBar::ExTabBar() noexcept : selected(0) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExTabBar::setItems(const std::string& v) {
    items = v;
    exListSplit(items, list);
    selected = exListSelection(selected, getItemCount());
    changed();
}

std::string ExTabBar::getItem(int32 index) const {
    return itemAt(list, index);
}

int32 ExTabBar::tabAt(int32 x) const noexcept {
    const int32 n = getItemCount();
    if (n == 0 || area.w <= 0 || x < 0 || x >= area.w) {
        return -1;
    }
    return static_cast<int32>(static_cast<int64>(x) * n / area.w);
}

void ExTabBar::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    auto* const gc = &gl;
    const float64 rad = (radius > 0) ? radius : th.radius;
    fillRoundRect(gc, rc, rad, (bg != 0U) ? bg : th.surface);
    if (borderWidth > 0) {
        strokeRoundRect(gc, rc, rad, borderWidth, (borderColor != 0U) ? borderColor : th.border);
    }
    const int32 n = getItemCount();
    if (n == 0) {
        return;
    }
    const float64 tw = rc.w / n;
    for (int32 i = 0; i < n; ++i) {
        const ExglCtx::Rect tr(rc.x + tw * i, rc.y, tw, rc.h);
        uint32 tc = textColor();
        if (i == selected) {
            const ExglCtx::Rect sr(tr.x + 3., tr.y + 3., tr.w - 6., tr.h - 6.);
            fillRoundRect(gc, sr, std::max(0., rad - 2.), getEnabled() ? th.accent : th.border);
            tc = getEnabled() ? th.accentText : th.textDim;
        } else if (i > 0 && i - 1 != selected) {
            setSource(gc, withAlpha(th.border, 0xC0U));
            gc->setLineWidth(1.);
            gc->newPath();
            gc->moveTo(std::round(tr.x) + .5, tr.y + tr.h * .25);
            gc->lineTo(std::round(tr.x) + .5, tr.y + tr.h * .75);
            gc->stroke();
        }
        drawText(gl, list[static_cast<size_t>(i)], tr, ExAlignCenter, ExAlignMiddle, tc);
    }
}

uint32 ExTabBar::onInput(ExCbInfo* cbinfo) {
    int32 index;
    const bool key = rangeKey(cbinfo, selected, 0, getItemCount() - 1, 1, index);
    if (!key) {
        if (cbinfo->type != Ex_CbActivate || !cbinfo->exmsg ||
            cbinfo->exmsg->message == WM_KEYDOWN) return Ex_Continue;
        index = tabAt(localX(cbinfo));
    }
    if (index >= 0 && index != selected) {
        setSelected(index);
        emit(ExEvent::Change, index);
    }
    return key ? Ex_Break : Ex_Continue;
}

// ExGauge
//
static const ExProp kGaugeProps[] = {
    EX_P_INT(ExGauge, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    EX_P_INT(ExGauge, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    EX_P_INT(ExGauge, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
    EX_P_INT(ExGauge, "thickness", getThickness, setThickness, 0, 512, "0",
               "arc width; 0 derives it from the size"),
    EX_P_STR(ExGauge, ExType::String, "suffix", getSuffix, setSuffix, "", "unit shown after the value"),
};

const ExClass ExGauge::klass = {
    "Gauge", "ExGauge", &ExBasic::klass, kGaugeProps, sizeof(kGaugeProps) / sizeof(kGaugeProps[0]),
    0U, false, [](ExWidget* p) -> ExBasic* { return ExGauge::create(p); },
    "read-only arc gauge with the value in the center; fg colors the arc"
};

EX_DEFINE_CREATE(ExGauge)

void ExGauge::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    const ExTheme& th = ExTheme::get();
    paintFrame(gl, rc);
    auto* const gc = &gl;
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
    // Limit chord error to about 1/8 pixel without growing the EXGL path.
    // Adjacent batches share an endpoint, including on a partial gauge.
    const auto arc = [&](double fraction, uint32 color) {
        const double sweep = (a1 - a0) * fraction;
        const int steps = std::max(1, int(std::ceil(sweep * std::sqrt(r))));
        setSource(gc, color);
        gc->newPath();
        for (int i = 0; i <= steps; ++i) {
            const double angle = a0 + sweep * i / steps;
            const double x = cx + r * std::cos(angle);
            const double y = cy + r * std::sin(angle);
            gc->lineTo(x, y);
            if (i < steps && gc->count == ExglCtx::PathCapacity) {
                gc->stroke();
                gc->moveTo(x, y);
            }
        }
        gc->stroke();
    };
    gc->setLineWidth(lw);
    arc(1., th.surface);
    const double ratio = ratioOf(value, minv, maxv);
    if (ratio > 0.)
        arc(ratio, getEnabled() ? ((fg != 0U) ? fg : th.accent) : th.border);
    const float64 px = (fontSize > 0) ? fontSize : std::max(8., std::round(size * .22));
    const ExglCtx::Rect tr(cx - r, cy - r, 2. * r, 2. * r);
    drawText(gl, std::to_string(value) + suffix, tr, ExAlignCenter, ExAlignMiddle,
             getEnabled() ? th.text : th.textDim, px);
}

// ExTextEditor
static const ExProp kEditorProps[] = {
    EX_P_STR(ExTextEditor, ExType::String, "text", text, setText, "", "initial text"),
    EX_P_BOOL(ExTextEditor, "wrap", getWrap, setWrap, "false", "wrap long lines"),
    EX_P_BOOL(ExTextEditor, "readOnly", isReadOnly, setReadOnly, "false", "disable editing"),
    EX_P_BOOL(ExTextEditor, "lineNumbers", getLineNumbers, setLineNumbers, "true", "show line numbers"),
    EX_P_BOOL(ExTextEditor, "highlight", getHighlight, setHighlight, "false", "highlight source code"),
    EX_P_BOOL(ExTextEditor, "whitespace", getWhitespace, setWhitespace, "false", "mark spaces and tabs"),
    EX_P_INT(ExTextEditor, "tabWidth", getTabWidth, setTabWidth, 1, 32, "4", "tab width in cells"),
};
const ExClass ExTextEditor::klass = {
    "TextEditor", "ExTextEditor", &ExBasic::klass, kEditorProps,
    sizeof(kEditorProps) / sizeof(kEditorProps[0]), ExEventBit(ExEvent::Change), false,
    [](ExWidget* p) -> ExBasic* { return ExTextEditor::create(p); },
    "UTF-8 document editor with selection and undo"
};

// ExTextField
//
static const ExProp kTextFieldProps[] = {
    EX_P_BOOL(ExTextField, "multiline", isMultiline, setMultiline, "false", "wrap text and accept line breaks"),
    EX_P_STR(ExTextField, ExType::String, "text", getText, setText, "", "initial text"),
    EX_P_STR(ExTextField, ExType::String, "placeholder", getPlaceholder, setPlaceholder, "",
             "hint displayed when the field is empty"),
};

const ExClass ExTextField::klass = {
    "TextField", "ExTextField", &ExBasic::klass, kTextFieldProps,
    sizeof(kTextFieldProps) / sizeof(kTextFieldProps[0]), ExEventBit(ExEvent::Change), false,
    [](ExWidget* p) -> ExBasic* { return ExTextField::create(p); },
    "UTF-8 editor; onChange fires on commit, read the text with getText()"
};

// XML adapters for widgets that expose their own C++ input or rendering API.
//
static const ExProp kListViewProps[] = {
    EX_P_STR(ExXmlListView, ExType::String, "items", getItems, setItems, "", "items separated by |"),
    EX_P_INT(ExXmlListView, "selected", getSelected, setSelected, -1, 2147483647, "-1",
             "zero-based selection, -1 for no selection"),
};

const ExClass ExXmlListView::klass = {
    "ListView", "ExXmlListView", &ExBasic::klass, kListViewProps,
    sizeof(kListViewProps) / sizeof(kListViewProps[0]), ExEventBit(ExEvent::Change), false,
    [](ExWidget* p) -> ExBasic* { return ExXmlListView::create(p); },
    "scrollable ExListView with seven reusable rows. onChange receives the selected index"
};

static const ExProp kSurfaceProps[] = {
    EX_P_STR(ExXmlSurface, ExType::String, "placeholder", getPlaceholder, setPlaceholder, "",
             "caption displayed until present() accepts the first frame"),
};

const ExClass ExXmlSurface::klass = {
    "Surface", "ExXmlSurface", &ExBasic::klass, kSurfaceProps,
    sizeof(kSurfaceProps) / sizeof(kSurfaceProps[0]), 0U, false,
    [](ExWidget* p) -> ExBasic* { return ExXmlSurface::create(p); },
    "ExSurface frame display. Publish through producer() and call present() on the GUI thread"
};

static const ExProp kDialogProps[] = {
    EX_P_STR(ExXmlDialog, ExType::String, "title", getTitle, setTitle, "", "caption in the top 32 pixels"),
};

const ExClass ExXmlDialog::klass = {
    "Dialog", "ExXmlDialog", &ExContainer::klass, kDialogProps,
    sizeof(kDialogProps) / sizeof(kDialogProps[0]), ExEventBit(ExEvent::Change), true,
    [](ExWidget* p) -> ExBasic* { return ExXmlDialog::create(p); },
    "editable dialog content. open() starts a modal session. onChange receives 1 for accept and 0 for cancel"
};

EX_DEFINE_CREATE(ExXmlDialog)

// registration
//
void exRegisterBuiltins() {
    ExRegistry::add(&ExScreen::klass);
    ExRegistry::add(&ExPanel::klass);
    ExRegistry::add(&ExGroup::klass);
    ExRegistry::add(&ExLabel::klass);
    ExRegistry::add(&ExXmlButton::klass);
    ExRegistry::add(&ExLabel::imageClass);
    ExRegistry::add(&ExCheckBox::klass);
    ExRegistry::add(&ExSwitch::klass);
    ExRegistry::add(&ExSlider::klass);
    ExRegistry::add(&ExProgressBar::klass);
    ExRegistry::add(&ExRadioButton::klass);
    ExRegistry::add(&ExSpinBox::klass);
    ExRegistry::add(&ExListBox::klass);
    ExRegistry::add(&ExComboBox::klass);
    ExRegistry::add(&ExTabBar::klass);
    ExRegistry::add(&ExGauge::klass);
    ExRegistry::add(&ExTextField::klass);
    ExRegistry::add(&ExTextEditor::klass);
    ExRegistry::add(&ExXmlListView::klass);
    ExRegistry::add(&ExXmlSurface::klass);
    ExRegistry::add(&ExXmlDialog::klass);
}
