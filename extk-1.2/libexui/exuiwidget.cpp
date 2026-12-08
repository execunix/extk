/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exuiwidget.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#ifndef M_PI // MSVC defines it only with _USE_MATH_DEFINES
#define M_PI 3.14159265358979323846
#endif

// Property table helpers. Each entry binds an XML attribute to a typed getter/setter pair.
//
#define EXUI_P_INT(C, nm, GET, SET, mn, mx, def, ds) \
    { nm, ExUiType::Int, def, nullptr, nullptr, mn, mx, #SET, \
      [](ExUiWidget* w, const ExUiValue& v) { static_cast<C*>(w)->SET(static_cast<int32>(v.i)); }, \
      [](const ExUiWidget* w) { return ExUiValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }
#define EXUI_P_BOOL(C, nm, GET, SET, def, ds) \
    { nm, ExUiType::Boolean, def, nullptr, nullptr, 0, 1, #SET, \
      [](ExUiWidget* w, const ExUiValue& v) { static_cast<C*>(w)->SET(v.i != 0); }, \
      [](const ExUiWidget* w) { return ExUiValue::ofInt(static_cast<const C*>(w)->GET() ? 1 : 0); }, ds }
#define EXUI_P_COLOR(C, nm, GET, SET, def, ds) \
    { nm, ExUiType::Color, def, nullptr, nullptr, 0, 0, #SET, \
      [](ExUiWidget* w, const ExUiValue& v) { static_cast<C*>(w)->SET(static_cast<uint32>(v.i)); }, \
      [](const ExUiWidget* w) { return ExUiValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }
#define EXUI_P_STR(C, T, nm, GET, SET, def, ds) \
    { nm, T, def, nullptr, nullptr, 0, 0, #SET, \
      [](ExUiWidget* w, const ExUiValue& v) { static_cast<C*>(w)->SET(v.s); }, \
      [](const ExUiWidget* w) { return ExUiValue::ofStr(static_cast<const C*>(w)->GET()); }, ds }
#define EXUI_P_ENUM(C, nm, GET, SET, names, cpps, def, ds) \
    { nm, ExUiType::Enum, def, names, cpps, 0, 0, #SET, \
      [](ExUiWidget* w, const ExUiValue& v) { static_cast<C*>(w)->SET(static_cast<int32>(v.i)); }, \
      [](const ExUiWidget* w) { return ExUiValue::ofInt(static_cast<const C*>(w)->GET()); }, ds }

#define EXUI_DEFINE_CREATE(Cls)                 \
    Cls* Cls::create(ExWidget* parent) {        \
        Cls* w = new Cls();                     \
        (void)w->setFlags(Ex_FreeMemory);       \
        w->uiInit(parent);                      \
        return w;                               \
    }

static const char* const kHAlignNames[] = { "left", "center", "right", nullptr };
static const char* const kHAlignCpp[] = { "ExUiAlignLeft", "ExUiAlignCenter", "ExUiAlignRight", nullptr };
static const char* const kVAlignNames[] = { "top", "middle", "bottom", nullptr };
static const char* const kVAlignCpp[] = { "ExUiAlignTop", "ExUiAlignMiddle", "ExUiAlignBottom", nullptr };
static const char* const kFitNames[] = { "none", "stretch", "contain", "center", nullptr };
static const char* const kFitCpp[] = { "ExUiFitNone", "ExUiFitStretch", "ExUiFitContain", "ExUiFitCenter", nullptr };

// ExUiWidget
//
static const ExUiProp kWidgetProps[] = {
    EXUI_P_STR(ExUiWidget, ExUiType::String, "id", getId, setId, nullptr,
               "unique name; becomes the member name in generated code"),
    EXUI_P_INT(ExUiWidget, "x", getX, setX, -32768, 32767, "0", "left, relative to the parent"),
    EXUI_P_INT(ExUiWidget, "y", getY, setY, -32768, 32767, "0", "top, relative to the parent"),
    EXUI_P_INT(ExUiWidget, "w", getW, setW, 0, 32767, "0", "width"),
    EXUI_P_INT(ExUiWidget, "h", getH, setH, 0, 32767, "0", "height"),
    EXUI_P_BOOL(ExUiWidget, "visible", getVisible, setVisible, "true", "shown or hidden"),
    EXUI_P_BOOL(ExUiWidget, "enabled", getEnabled, setEnabled, "true", "accepts input"),
    EXUI_P_COLOR(ExUiWidget, "bg", getBg, setBg, "transparent", "background color"),
    EXUI_P_COLOR(ExUiWidget, "fg", getFg, setFg, "theme", "text/foreground color"),
    EXUI_P_COLOR(ExUiWidget, "borderColor", getBorderColor, setBorderColor, "theme", "border color"),
    EXUI_P_INT(ExUiWidget, "borderWidth", getBorderWidth, setBorderWidth, 0, 64, "0", "border width"),
    EXUI_P_INT(ExUiWidget, "radius", getRadius, setRadius, 0, 1024, "0", "corner radius"),
    EXUI_P_STR(ExUiWidget, ExUiType::Font, "font", getFont, setFont, "default", "font resource id"),
    EXUI_P_INT(ExUiWidget, "fontSize", getFontSize, setFontSize, 0, 512, "theme", "font size in pixels"),
};

const ExUiClass ExUiWidget::klass = {
    "Widget", "ExUiWidget", nullptr, kWidgetProps, sizeof(kWidgetProps) / sizeof(kWidgetProps[0]),
    0U, false, nullptr, "abstract base of all widgets"
};

ExUiWidget::Hook ExUiWidget::globalHook;
bool ExUiWidget::debugOutline = false;

ExUiWidget::ExUiWidget() noexcept
    : ExWidget(), bg(0U), fg(0U), borderColor(0U), borderWidth(0), radius(0)
    , fontSize(0), enabled(true) {
}

ExUiWidget::~ExUiWidget() noexcept {
}

void ExUiWidget::uiInit(ExWidget* parent) {
    ExRect rc(0, 0, 0, 0);
    (void)ExWidget::init(parent, uiClass()->tag, &rc);
    drawFunc = ExDrawFunc(this, &ExUiWidget::onDraw);
    addListener(this, &ExUiWidget::onActivate, Ex_CbActivate);
}

bool ExUiWidget::setProp(const char* name, const std::string& text, std::string& err) {
    const ExUiProp* prop = uiClass()->findProp(name);
    if (prop == nullptr) {
        err = std::string("unknown property '") + name + "' for " + uiClass()->tag;
        return false;
    }
    ExUiValue v;
    if (!exuiParseValue(*prop, text, v, err)) {
        return false;
    }
    prop->set(this, v);
    return true;
}

bool ExUiWidget::getProp(const char* name, std::string& out) const {
    const ExUiProp* prop = uiClass()->findProp(name);
    if (prop == nullptr) {
        return false;
    }
    out = exuiFormatValue(*prop, prop->get(this));
    return true;
}

void ExUiWidget::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    if (area.x == x && area.y == y && area.w == w && area.h == h) {
        return;
    }
    setArea(ExRect(x, y, w, h));
}

void ExUiWidget::setVisible(bool show) {
    ExWidget::setVisible(show);
}

void ExUiWidget::setEnabled(bool v) {
    enabled = v;
    (void)setFlags(Ex_Blocked, v ? 0U : Ex_Blocked);
    changed();
}

void ExUiWidget::changed() {
    updateOpaque();
    (void)damage();
}

void ExUiWidget::updateOpaque() {
    const bool opaque = ((bg >> 24) == 0xFFU) && (radius == 0) && !ExIsBase<ExUiButton>(this);
    if (opaque != (getFlags(Ex_Opaque) != 0U)) {
        setOpaque(opaque);
        resetArea(); // the region behind this widget changed: let ExRender recompute visibility
    }
}

void ExUiWidget::emit(ExUiEvent ev, int32 value) {
    if (globalHook) {
        globalHook(*this, ev, value);
    }
    Handler& h = handlers[static_cast<int>(ev)];
    if (h) {
        h(*this, value);
    }
}

ExUiWidget* ExUiWidget::findById(const std::string& wid) {
    if (id == wid) {
        return this;
    }
    for (ExWidget* c = getChildHead(); c != nullptr; c = c->getBroNext()) {
        if (ExIsBase<ExUiWidget>(c)) {
            ExUiWidget* r = static_cast<ExUiWidget*>(c)->findById(wid);
            if (r != nullptr) {
                return r;
            }
        }
    }
    return nullptr;
}

void ExUiWidget::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    ExCairo::Rect rc(wgtres->calcRect());
    paint(cr, rc);
    if (debugOutline) {
        cr_t* c = cr.cr();
        cr_set_source_rgba(c, 1., 0., 1., .8);
        cr_set_line_width(c, 1.);
        cr_rectangle(c, rc.x + .5, rc.y + .5, rc.w - 1., rc.h - 1.);
        cr_stroke(c);
    }
}

uint32 ExUiWidget::onActivate(ExUiWidget* w, ExCbInfo* cbinfo) {
    if (!enabled) {
        return Ex_Continue;
    }
    return onInput(cbinfo);
}

void ExUiWidget::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    paintFrame(cr, rc);
}

uint32 ExUiWidget::onInput(ExCbInfo* cbinfo) {
    return Ex_Continue;
}

ExCairo::Color ExUiWidget::toColor(uint32 argb) {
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

uint32 ExUiWidget::textColor() const {
    if (!enabled) {
        return ExUiTheme::get().textDim;
    }
    return (fg != 0U) ? fg : ExUiTheme::get().text;
}

cr_font_face_t* ExUiWidget::fontFace() const {
    return ExUiRes::get().font(font);
}

float64 ExUiWidget::fontPx() const {
    return static_cast<float64>((fontSize > 0) ? fontSize : ExUiTheme::get().fontSize);
}

void ExUiWidget::pathRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad) const {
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

void ExUiWidget::fillRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad, uint32 argb) const {
    if ((argb >> 24) == 0U) {
        return;
    }
    cr_new_path(cr);
    pathRoundRect(cr, r, rad);
    setSource(cr, argb);
    cr_fill(cr);
}

void ExUiWidget::strokeRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad, float64 lw, uint32 argb) const {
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

void ExUiWidget::paintFrame(ExCairo& cr, const ExCairo::Rect& rc) {
    fillRoundRect(cr.cr(), rc, radius, bg);
    if (borderWidth > 0) {
        const uint32 bc = (borderColor != 0U) ? borderColor : ExUiTheme::get().border;
        strokeRoundRect(cr.cr(), rc, radius, borderWidth, bc);
    }
}

void ExUiWidget::drawText(ExCairo& cr, const std::string& text, const ExCairo::Rect& rc,
                          ExUiHAlign ha, ExUiVAlign va, uint32 argb, float64 px) {
    cr_font_face_t* face = fontFace();
    if (text.empty() || face == nullptr) {
        return;
    }
    cr.set_font(face, (px > 0.) ? px : fontPx());
    uint32 align = (ha == ExUiAlignLeft) ? ExCairo::Left : (ha == ExUiAlignRight) ? ExCairo::Right : ExCairo::Center;
    align |= (va == ExUiAlignTop) ? ExCairo::Top : (va == ExUiAlignBottom) ? ExCairo::Bottom : ExCairo::VCenter;
    const ExCairo::Point pt = cr.text_align(text.c_str(), rc, align);
    cr_t* c = cr.cr();
    setSource(c, argb);
    cr_move_to(c, pt.x, pt.y);
    cr_show_text(c, text.c_str());
}

int32 ExUiWidget::localX(const ExCbInfo* cbinfo) const {
    return (cbinfo->exmsg != nullptr) ? (cbinfo->exmsg->pt.x - origin.x) : 0;
}

int32 ExUiWidget::localY(const ExCbInfo* cbinfo) const {
    return (cbinfo->exmsg != nullptr) ? (cbinfo->exmsg->pt.y - origin.y) : 0;
}

void ExUiWidget::captureBegin() {
    ExWindow* win = getWindow();
    if (win != nullptr) {
        win->setCapture(this);
    }
}

void ExUiWidget::captureEnd() {
    ExWindow* win = getWindow();
    if (win != nullptr && win->getCapture() == this) {
        win->setCapture(nullptr);
    }
}

// ExUiPanel
//
const ExUiClass ExUiPanel::klass = {
    "Panel", "ExUiPanel", &ExUiWidget::klass, nullptr, 0U, 0U, true,
    [](ExWidget* p) -> ExUiWidget* { return ExUiPanel::create(p); },
    "container with optional background and border"
};

EXUI_DEFINE_CREATE(ExUiPanel)

// ExUiScreen
//
static const ExUiProp kScreenProps[] = {
    EXUI_P_STR(ExUiScreen, ExUiType::String, "title", getTitle, setTitle, "", "window title"),
};

const ExUiClass ExUiScreen::klass = {
    "Screen", "ExUiScreen", &ExUiWidget::klass, kScreenProps, sizeof(kScreenProps) / sizeof(kScreenProps[0]),
    0U, true, [](ExWidget* p) -> ExUiWidget* { return ExUiScreen::create(p); },
    "root element of a UI document"
};

EXUI_DEFINE_CREATE(ExUiScreen)

// ExUiLabel
//
static const ExUiProp kLabelProps[] = {
    EXUI_P_STR(ExUiLabel, ExUiType::String, "text", getText, setText, "", "text"),
    EXUI_P_ENUM(ExUiLabel, "align", getAlign, setAlign, kHAlignNames, kHAlignCpp, "left", "horizontal alignment"),
    EXUI_P_ENUM(ExUiLabel, "valign", getVAlign, setVAlign, kVAlignNames, kVAlignCpp, "middle", "vertical alignment"),
};

const ExUiClass ExUiLabel::klass = {
    "Label", "ExUiLabel", &ExUiWidget::klass, kLabelProps, sizeof(kLabelProps) / sizeof(kLabelProps[0]),
    0U, false, [](ExWidget* p) -> ExUiWidget* { return ExUiLabel::create(p); },
    "static text"
};

EXUI_DEFINE_CREATE(ExUiLabel)

void ExUiLabel::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    paintFrame(cr, rc);
    const float64 pad = static_cast<float64>(borderWidth) + ((align == ExUiAlignCenter) ? 0. : 4.);
    const ExCairo::Rect in(rc.x + pad, rc.y, rc.w - 2. * pad, rc.h);
    drawText(cr, text, in, static_cast<ExUiHAlign>(align), static_cast<ExUiVAlign>(valign), textColor());
}

// ExUiButton
//
static const ExUiProp kButtonProps[] = {
    EXUI_P_STR(ExUiButton, ExUiType::String, "text", getText, setText, "", "caption"),
};

const ExUiClass ExUiButton::klass = {
    "Button", "ExUiButton", &ExUiWidget::klass, kButtonProps, sizeof(kButtonProps) / sizeof(kButtonProps[0]),
    ExUiEventBit(ExUiEvent::Click) | ExUiEventBit(ExUiEvent::Press) | ExUiEventBit(ExUiEvent::Release),
    false, [](ExWidget* p) -> ExUiWidget* { return ExUiButton::create(p); },
    "push button"
};

EXUI_DEFINE_CREATE(ExUiButton)

ExUiButton::ExUiButton() noexcept {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExUiButton::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
    uint32 face = (bg != 0U) ? bg : th.accent;
    if (!enabled) {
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
    const uint32 tc = !enabled ? th.textDim : (fg != 0U) ? fg : th.accentText;
    drawText(cr, text, rc, ExUiAlignCenter, ExUiAlignMiddle, tc);
}

uint32 ExUiButton::onInput(ExCbInfo* cbinfo) {
    switch (cbinfo->type) {
        case Ex_CbButPress: emit(ExUiEvent::Press, 0); break;
        case Ex_CbButRelease: emit(ExUiEvent::Release, 0); break;
        case Ex_CbActivate: emit(ExUiEvent::Click, 0); break;
        default: break;
    }
    return Ex_Continue;
}

// ExUiImage
//
static const ExUiProp kImageProps[] = {
    EXUI_P_STR(ExUiImage, ExUiType::Image, "src", getSrc, setSrc, "", "image resource id"),
    EXUI_P_ENUM(ExUiImage, "fit", getFit, setFit, kFitNames, kFitCpp, "contain", "scaling mode"),
};

const ExUiClass ExUiImage::klass = {
    "Image", "ExUiImage", &ExUiWidget::klass, kImageProps, sizeof(kImageProps) / sizeof(kImageProps[0]),
    0U, false, [](ExWidget* p) -> ExUiWidget* { return ExUiImage::create(p); },
    "bitmap image"
};

EXUI_DEFINE_CREATE(ExUiImage)

void ExUiImage::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    ExImage* img = ExUiRes::get().image(src);
    if (img == nullptr || img->width <= 0 || img->height <= 0) { // placeholder
        setSource(c, ExUiTheme::get().border);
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
        case ExUiFitStretch:
            sx = rc.w / iw;
            sy = rc.h / ih;
            break;
        case ExUiFitContain:
            sx = sy = std::min(rc.w / iw, rc.h / ih);
            ox = rc.x + (rc.w - iw * sx) / 2.;
            oy = rc.y + (rc.h - ih * sy) / 2.;
            break;
        case ExUiFitCenter:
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

// ExUiCheckBox
//
static const ExUiProp kCheckBoxProps[] = {
    EXUI_P_STR(ExUiCheckBox, ExUiType::String, "text", getText, setText, "", "label"),
    EXUI_P_BOOL(ExUiCheckBox, "checked", getChecked, setChecked, "false", "state"),
};

const ExUiClass ExUiCheckBox::klass = {
    "CheckBox", "ExUiCheckBox", &ExUiWidget::klass, kCheckBoxProps,
    sizeof(kCheckBoxProps) / sizeof(kCheckBoxProps[0]),
    ExUiEventBit(ExUiEvent::Change) | ExUiEventBit(ExUiEvent::Click),
    false, [](ExWidget* p) -> ExUiWidget* { return ExUiCheckBox::create(p); },
    "check box with label; onChange value is 0 or 1"
};

EXUI_DEFINE_CREATE(ExUiCheckBox)

ExUiCheckBox::ExUiCheckBox() noexcept : checked(false) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExUiCheckBox::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    const float64 box = std::min(rc.h - 4., std::round(fontPx() * 1.25));
    const ExCairo::Rect br(rc.x + 2., rc.y + (rc.h - box) / 2., box, box);
    uint32 face = (checked && enabled) ? th.accent : th.surface;
    if (enabled && getFlags(Ex_PtrEntered) != 0U) {
        face = shade(face, .12);
    }
    fillRoundRect(c, br, 3., face);
    if (!checked) {
        strokeRoundRect(c, br, 3., 1.5, th.border);
    } else {
        setSource(c, enabled ? th.accentText : th.textDim);
        cr_set_line_width(c, std::max(2., box / 8.));
        cr_new_path(c);
        cr_move_to(c, br.x + box * .22, br.y + box * .52);
        cr_line_to(c, br.x + box * .42, br.y + box * .72);
        cr_line_to(c, br.x + box * .78, br.y + box * .30);
        cr_stroke(c);
    }
    const ExCairo::Rect tr(br.x + box + 8., rc.y, rc.w - box - 10., rc.h);
    drawText(cr, text, tr, ExUiAlignLeft, ExUiAlignMiddle, textColor());
}

uint32 ExUiCheckBox::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        setChecked(!checked);
        emit(ExUiEvent::Change, checked ? 1 : 0);
        emit(ExUiEvent::Click, 0);
    }
    return Ex_Continue;
}

// ExUiSwitch
//
static const ExUiProp kSwitchProps[] = {
    EXUI_P_BOOL(ExUiSwitch, "checked", getChecked, setChecked, "false", "state"),
};

const ExUiClass ExUiSwitch::klass = {
    "Switch", "ExUiSwitch", &ExUiWidget::klass, kSwitchProps, sizeof(kSwitchProps) / sizeof(kSwitchProps[0]),
    ExUiEventBit(ExUiEvent::Change), false,
    [](ExWidget* p) -> ExUiWidget* { return ExUiSwitch::create(p); },
    "on/off toggle; onChange value is 0 or 1"
};

EXUI_DEFINE_CREATE(ExUiSwitch)

ExUiSwitch::ExUiSwitch() noexcept : checked(false) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExUiSwitch::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    const float64 th_h = std::min(rc.h, rc.w / 1.8);
    const float64 th_w = th_h * 1.8;
    const ExCairo::Rect tr(rc.x, rc.y + (rc.h - th_h) / 2., th_w, th_h);
    uint32 track = (checked && enabled) ? th.accent : th.surface;
    if (enabled && getFlags(Ex_PtrEntered) != 0U) {
        track = shade(track, .12);
    }
    fillRoundRect(c, tr, th_h / 2., track);
    const float64 kr = th_h / 2. - 3.;
    const float64 kx = checked ? (tr.x + th_w - th_h / 2.) : (tr.x + th_h / 2.);
    setSource(c, enabled ? 0xFFFFFFFFU : th.textDim);
    cr_new_path(c);
    cr_arc(c, kx, tr.y + th_h / 2., std::max(1., kr), 0., 2. * M_PI);
    cr_fill(c);
}

uint32 ExUiSwitch::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        setChecked(!checked);
        emit(ExUiEvent::Change, checked ? 1 : 0);
    }
    return Ex_Continue;
}

// ExUiSlider
//
static const ExUiProp kSliderProps[] = {
    EXUI_P_INT(ExUiSlider, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    EXUI_P_INT(ExUiSlider, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    EXUI_P_INT(ExUiSlider, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
};

const ExUiClass ExUiSlider::klass = {
    "Slider", "ExUiSlider", &ExUiWidget::klass, kSliderProps, sizeof(kSliderProps) / sizeof(kSliderProps[0]),
    ExUiEventBit(ExUiEvent::Change), false,
    [](ExWidget* p) -> ExUiWidget* { return ExUiSlider::create(p); },
    "horizontal slider; onChange value is the new value"
};

EXUI_DEFINE_CREATE(ExUiSlider)

ExUiSlider::ExUiSlider() noexcept : minv(0), maxv(100), value(0) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExUiSlider::setValue(int32 v) {
    value = v;
    changed();
}

static float64 ratioOf(int32 v, int32 lo, int32 hi) {
    if (hi <= lo) {
        return 0.;
    }
    const float64 r = static_cast<float64>(v - lo) / static_cast<float64>(hi - lo);
    return std::max(0., std::min(1., r));
}

void ExUiSlider::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    const float64 kr = std::max(4., std::min(rc.h / 2. - 1., 10.));
    const float64 x0 = rc.x + kr;
    const float64 x1 = rc.x + rc.w - kr;
    const float64 cy = rc.y + rc.h / 2.;
    const float64 kx = x0 + (x1 - x0) * ratioOf(value, minv, maxv);
    const ExCairo::Rect track(x0, cy - 3., x1 - x0, 6.);
    fillRoundRect(c, track, 3., th.surface);
    fillRoundRect(c, ExCairo::Rect(x0, cy - 3., kx - x0, 6.), 3., enabled ? th.accent : th.border);
    uint32 knob = enabled ? 0xFFFFFFFFU : th.textDim;
    if (enabled && getFlags(Ex_ButPressed) != 0U) {
        knob = shade(knob, -.15);
    }
    setSource(c, knob);
    cr_new_path(c);
    cr_arc(c, kx, cy, kr, 0., 2. * M_PI);
    cr_fill(c);
}

void ExUiSlider::trackTo(int32 x) {
    const float64 kr = std::max(4., std::min(area.h / 2. - 1., 10.));
    const float64 span = static_cast<float64>(area.w) - 2. * kr;
    if (span <= 0. || maxv <= minv) {
        return;
    }
    float64 r = (static_cast<float64>(x) - kr) / span;
    r = std::max(0., std::min(1., r));
    const int32 v = minv + static_cast<int32>(std::lround(r * (maxv - minv)));
    if (v != value) {
        setValue(v);
        emit(ExUiEvent::Change, v);
    }
}

uint32 ExUiSlider::onInput(ExCbInfo* cbinfo) {
    ExWindow* win = getWindow();
    switch (cbinfo->type) {
        case Ex_CbButPress:
            if (win != nullptr) {
                win->setCapture(this);
            }
            trackTo(localX(cbinfo));
            break;
        case Ex_CbPtrMove:
            if (getFlags(Ex_ButPressed) != 0U) {
                trackTo(localX(cbinfo));
            }
            break;
        case Ex_CbButRelease:
            if (win != nullptr && win->getCapture() == this) {
                win->setCapture(nullptr);
            }
            changed();
            break;
        default:
            break;
    }
    return Ex_Continue;
}

// ExUiProgressBar
//
static const ExUiProp kProgressProps[] = {
    EXUI_P_INT(ExUiProgressBar, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    EXUI_P_INT(ExUiProgressBar, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    EXUI_P_INT(ExUiProgressBar, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
};

const ExUiClass ExUiProgressBar::klass = {
    "ProgressBar", "ExUiProgressBar", &ExUiWidget::klass, kProgressProps,
    sizeof(kProgressProps) / sizeof(kProgressProps[0]), 0U, false,
    [](ExWidget* p) -> ExUiWidget* { return ExUiProgressBar::create(p); },
    "read-only progress bar"
};

EXUI_DEFINE_CREATE(ExUiProgressBar)

void ExUiProgressBar::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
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
        fillRoundRect(c, rc, rad, enabled ? ((fg != 0U) ? fg : th.accent) : th.border);
        cr_restore(c);
    }
}

// Item lists: "One|Two|Three"
//
static void splitItems(const std::string& s, std::vector<std::string>& out) {
    out.clear();
    if (s.empty()) {
        return;
    }
    size_t b = 0;
    for (;;) {
        const size_t e = s.find('|', b);
        out.push_back(s.substr(b, (e == std::string::npos) ? std::string::npos : e - b));
        if (e == std::string::npos) {
            break;
        }
        b = e + 1;
    }
}

static std::string itemAt(const std::vector<std::string>& list, int32 index) {
    return (index >= 0 && index < static_cast<int32>(list.size())) ? list[static_cast<size_t>(index)] : std::string();
}

static uint32 withAlpha(uint32 argb, uint32 alpha) {
    return (argb & 0x00FFFFFFU) | (alpha << 24);
}

// ExUiRadioButton
//
static const ExUiProp kRadioProps[] = {
    EXUI_P_STR(ExUiRadioButton, ExUiType::String, "text", getText, setText, "", "label"),
    EXUI_P_BOOL(ExUiRadioButton, "checked", getChecked, setChecked, "false",
                "state; checking one clears the others of its group"),
    EXUI_P_STR(ExUiRadioButton, ExUiType::String, "group", getGroup, setGroup, "",
               "group name; buttons with the same parent and group are exclusive"),
};

const ExUiClass ExUiRadioButton::klass = {
    "RadioButton", "ExUiRadioButton", &ExUiWidget::klass, kRadioProps,
    sizeof(kRadioProps) / sizeof(kRadioProps[0]),
    ExUiEventBit(ExUiEvent::Change) | ExUiEventBit(ExUiEvent::Click),
    false, [](ExWidget* p) -> ExUiWidget* { return ExUiRadioButton::create(p); },
    "one choice of a group; onChange value is 1 for the newly checked button"
};

EXUI_DEFINE_CREATE(ExUiRadioButton)

ExUiRadioButton::ExUiRadioButton() noexcept : checked(false) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExUiRadioButton::setChecked(bool v) {
    checked = v;
    if (v) {
        clearOthers();
    }
    changed();
}

void ExUiRadioButton::setGroup(const std::string& v) {
    group = v;
    if (checked) {
        clearOthers();
    }
}

void ExUiRadioButton::clearOthers() {
    ExWidget* p = getParent();
    if (p == nullptr) {
        return;
    }
    for (ExWidget* c = p->getChildHead(); c != nullptr; c = c->getBroNext()) {
        if (c != this && ExIsBase<ExUiRadioButton>(c)) {
            ExUiRadioButton* r = static_cast<ExUiRadioButton*>(c);
            if (r->checked && r->group == group) {
                r->checked = false;
                r->changed();
            }
        }
    }
}

ExUiRadioButton* ExUiRadioButton::getCheckedInGroup() {
    if (checked) {
        return this;
    }
    ExWidget* p = getParent();
    if (p == nullptr) {
        return nullptr;
    }
    for (ExWidget* c = p->getChildHead(); c != nullptr; c = c->getBroNext()) {
        if (ExIsBase<ExUiRadioButton>(c)) {
            ExUiRadioButton* r = static_cast<ExUiRadioButton*>(c);
            if (r->checked && r->group == group) {
                return r;
            }
        }
    }
    return nullptr;
}

void ExUiRadioButton::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
    paintFrame(cr, rc);
    cr_t* c = cr.cr();
    const float64 d = std::max(4., std::min(rc.h - 4., std::round(fontPx() * 1.25)));
    const float64 r = d / 2.;
    const float64 cx = rc.x + 2. + r;
    const float64 cy = rc.y + rc.h / 2.;
    uint32 face = (checked && enabled) ? th.accent : th.surface;
    if (enabled && getFlags(Ex_PtrEntered) != 0U) {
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
        setSource(c, enabled ? th.accentText : th.textDim);
        cr_new_path(c);
        cr_arc(c, cx, cy, r * .4, 0., 2. * M_PI);
        cr_fill(c);
    }
    const ExCairo::Rect tr(rc.x + 2. + d + 8., rc.y, rc.w - d - 10., rc.h);
    drawText(cr, text, tr, ExUiAlignLeft, ExUiAlignMiddle, textColor());
}

uint32 ExUiRadioButton::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        if (!checked) {
            setChecked(true);
            emit(ExUiEvent::Change, 1);
        }
        emit(ExUiEvent::Click, 0);
    }
    return Ex_Continue;
}

// ExUiSpinBox
//
static const ExUiProp kSpinProps[] = {
    EXUI_P_INT(ExUiSpinBox, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    EXUI_P_INT(ExUiSpinBox, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    EXUI_P_INT(ExUiSpinBox, "step", getStep, setStep, 1, 1000000, "1", "increment per tap or repeat"),
    EXUI_P_INT(ExUiSpinBox, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
    EXUI_P_STR(ExUiSpinBox, ExUiType::String, "suffix", getSuffix, setSuffix, "", "unit shown after the value"),
};

const ExUiClass ExUiSpinBox::klass = {
    "SpinBox", "ExUiSpinBox", &ExUiWidget::klass, kSpinProps, sizeof(kSpinProps) / sizeof(kSpinProps[0]),
    ExUiEventBit(ExUiEvent::Change), false,
    [](ExWidget* p) -> ExUiWidget* { return ExUiSpinBox::create(p); },
    "number with -/+ buttons; onChange value is the new value"
};

EXUI_DEFINE_CREATE(ExUiSpinBox)

ExUiSpinBox::ExUiSpinBox() noexcept : minv(0), maxv(100), step(1), value(0), pressed(0) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

bool ExUiSpinBox::stepBy(int32 dir) {
    if (maxv < minv || dir == 0) {
        return false;
    }
    int64 nv = static_cast<int64>(value) + static_cast<int64>(dir) * std::max(1, step);
    nv = std::max(static_cast<int64>(minv), std::min(static_cast<int64>(maxv), nv));
    if (nv == value) {
        return false;
    }
    setValue(static_cast<int32>(nv));
    emit(ExUiEvent::Change, value);
    return true;
}

int32 ExUiSpinBox::partAt(int32 x) const {
    const int32 bw = std::min(area.h, area.w / 3);
    if (x < bw) {
        return -1;
    }
    if (x >= area.w - bw) {
        return 1;
    }
    return 0;
}

void ExUiSpinBox::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
    cr_t* c = cr.cr();
    const float64 rad = (radius > 0) ? radius : th.radius;
    fillRoundRect(c, rc, rad, (bg != 0U) ? bg : th.surface);
    if (borderWidth > 0) {
        strokeRoundRect(c, rc, rad, borderWidth, (borderColor != 0U) ? borderColor : th.border);
    }
    const float64 bw = std::min(rc.h, std::floor(rc.w / 3.));
    for (int32 dir = -1; dir <= 1; dir += 2) {
        const bool can = enabled && ((dir < 0) ? (value > minv) : (value < maxv));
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
    drawText(cr, std::to_string(value) + suffix, vr, ExUiAlignCenter, ExUiAlignMiddle, textColor());
}

uint32 ExUiSpinBox::onInput(ExCbInfo* cbinfo) {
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

// ExUiListBox
//
static const ExUiProp kListProps[] = {
    EXUI_P_STR(ExUiListBox, ExUiType::String, "items", getItems, setItems, "", "rows separated by '|'"),
    EXUI_P_INT(ExUiListBox, "selected", getSelected, setSelected, -1, 32767, "-1", "selected row, -1 for none"),
    EXUI_P_INT(ExUiListBox, "itemHeight", getItemHeight, setItemHeight, 0, 1024, "0",
               "row height; 0 derives it from the font size"),
};

const ExUiClass ExUiListBox::klass = {
    "ListBox", "ExUiListBox", &ExUiWidget::klass, kListProps, sizeof(kListProps) / sizeof(kListProps[0]),
    ExUiEventBit(ExUiEvent::Change) | ExUiEventBit(ExUiEvent::Click), false,
    [](ExWidget* p) -> ExUiWidget* { return ExUiListBox::create(p); },
    "scrollable list; drag to scroll; onClick value is the tapped row, onChange the new selection"
};

EXUI_DEFINE_CREATE(ExUiListBox)

ExUiListBox::ExUiListBox() noexcept
    : selected(-1), itemHeight(0), scroll(0), pressY(0), pressScroll(0), dragging(false) {
    (void)setFlags(Ex_Selectable);
}

void ExUiListBox::setItems(const std::string& v) {
    items = v;
    splitItems(items, list);
    scroll = std::min(scroll, maxScroll());
    changed();
}

void ExUiListBox::setSelected(int32 v) {
    selected = v;
    ensureVisible(v);
    changed();
}

std::string ExUiListBox::getItem(int32 index) const {
    return itemAt(list, index);
}

int32 ExUiListBox::rowHeight() const {
    return (itemHeight > 0) ? itemHeight : std::max(8, static_cast<int32>(std::lround(fontPx() * 2.)));
}

int32 ExUiListBox::maxScroll() const {
    const int32 view = area.h - 2 * borderWidth;
    return std::max(0, getItemCount() * rowHeight() - view);
}

void ExUiListBox::scrollTo(int32 y) {
    const int32 v = std::max(0, std::min(maxScroll(), y));
    if (v != scroll) {
        scroll = v;
        changed();
    }
}

void ExUiListBox::ensureVisible(int32 index) {
    if (index < 0 || index >= getItemCount() || area.h <= 0) {
        return;
    }
    const int32 rh = rowHeight();
    const int32 view = area.h - 2 * borderWidth;
    const int32 top = index * rh;
    if (top < scroll) {
        scrollTo(top);
    } else if (top + rh > scroll + view) {
        scrollTo(top + rh - view);
    }
}

void ExUiListBox::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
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
        const float64 y = in.y + static_cast<float64>(i * rh - scroll);
        if (y >= in.y + in.h) {
            break;
        }
        const ExCairo::Rect row(in.x, y, in.w, static_cast<float64>(rh));
        uint32 tc = textColor();
        if (i == selected) {
            fillRoundRect(c, row, 0., enabled ? th.accent : th.border);
            tc = enabled ? th.accentText : th.textDim;
        } else if (i > 0) {
            setSource(c, withAlpha(th.border, 0x80U));
            cr_set_line_width(c, 1.);
            cr_new_path(c);
            cr_move_to(c, row.x + 8., y + .5);
            cr_line_to(c, row.x + row.w - 8., y + .5);
            cr_stroke(c);
        }
        drawText(cr, list[static_cast<size_t>(i)], ExCairo::Rect(row.x + 10., row.y, row.w - 20., row.h),
                 ExUiAlignLeft, ExUiAlignMiddle, tc);
    }
    const int32 ms = maxScroll();
    if (ms > 0) { // scroll indicator
        const float64 content = static_cast<float64>(n * rh);
        const float64 bar = std::max(16., in.h * in.h / content);
        const float64 by = in.y + (in.h - bar) * static_cast<float64>(scroll) / static_cast<float64>(ms);
        fillRoundRect(c, ExCairo::Rect(in.x + in.w - 6., by, 4., bar), 2., withAlpha(th.text, 0x60U));
    }
    cr_restore(c);
    if (borderWidth > 0) {
        strokeRoundRect(c, rc, rad, borderWidth, (borderColor != 0U) ? borderColor : th.border);
    }
}

uint32 ExUiListBox::onInput(ExCbInfo* cbinfo) {
    switch (cbinfo->type) {
        case Ex_CbButPress:
            pressY = localY(cbinfo);
            pressScroll = scroll;
            dragging = false;
            captureBegin();
            break;
        case Ex_CbPtrMove:
            if (getFlags(Ex_ButPressed) != 0U) {
                const int32 dy = localY(cbinfo) - pressY;
                if (!dragging && std::abs(dy) > 6) {
                    dragging = true;
                }
                if (dragging) {
                    scrollTo(pressScroll - dy);
                }
            }
            break;
        case Ex_CbButRelease: {
            captureEnd();
            const bool tap = !dragging;
            dragging = false;
            const int32 lx = localX(cbinfo);
            const int32 ly = localY(cbinfo) - borderWidth;
            if (!tap || lx < 0 || lx >= area.w || ly < 0 || ly >= area.h - 2 * borderWidth) {
                break;
            }
            const int32 idx = (ly + scroll) / rowHeight();
            if (idx < getItemCount()) {
                if (idx != selected) {
                    selected = idx;
                    changed();
                    emit(ExUiEvent::Change, idx);
                }
                emit(ExUiEvent::Click, idx); // may close a combo popup: nothing after this
            }
            break;
        }
        default:
            break;
    }
    return Ex_Continue;
}

// ExUiComboBox
//
static const ExUiProp kComboProps[] = {
    EXUI_P_STR(ExUiComboBox, ExUiType::String, "items", getItems, setItems, "", "choices separated by '|'"),
    EXUI_P_INT(ExUiComboBox, "selected", getSelected, setSelected, -1, 32767, "-1", "selected choice, -1 for none"),
    EXUI_P_STR(ExUiComboBox, ExUiType::String, "placeholder", getPlaceholder, setPlaceholder, "",
               "text shown when nothing is selected"),
    EXUI_P_INT(ExUiComboBox, "maxVisible", getMaxVisible, setMaxVisible, 1, 50, "6",
               "rows shown in the drop-down before it scrolls"),
};

const ExUiClass ExUiComboBox::klass = {
    "ComboBox", "ExUiComboBox", &ExUiWidget::klass, kComboProps, sizeof(kComboProps) / sizeof(kComboProps[0]),
    ExUiEventBit(ExUiEvent::Change), false,
    [](ExWidget* p) -> ExUiWidget* { return ExUiComboBox::create(p); },
    "drop-down selector; onChange value is the new index"
};

EXUI_DEFINE_CREATE(ExUiComboBox)

ExUiComboBox::ExUiComboBox() noexcept : selected(-1), maxVisible(6), popup(nullptr) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
    addListener(this, &ExUiComboBox::onDestroyed, Ex_CbDestroyed);
}

void ExUiComboBox::setItems(const std::string& v) {
    items = v;
    splitItems(items, list);
    changed();
}

std::string ExUiComboBox::getItem(int32 index) const {
    return itemAt(list, index);
}

void ExUiComboBox::open() {
    if (popup != nullptr || list.empty() || getWindow() == nullptr || getFlags(Ex_Destroyed) != 0U) {
        return;
    }
    // the popup covers the topmost ExUiWidget (the screen); find it and our offset in it
    ExUiWidget* root = this;
    int32 x = 0;
    int32 y = 0;
    for (ExWidget* w = this; w != nullptr && ExIsBase<ExUiWidget>(w); w = w->getParent()) {
        root = static_cast<ExUiWidget*>(w);
        x += root->getX();
        y += root->getY();
    }
    x -= root->getX();
    y -= root->getY();
    popup = ExUiComboPopup::create(this, root, x, y);
    changed();
}

void ExUiComboBox::close() {
    ExUiComboPopup* p = popup;
    if (p == nullptr) {
        return;
    }
    popup = nullptr;
    p->owner = nullptr;
    if (p->getFlags(Ex_Destroyed) == 0U) {
        (void)p->destroy(); // freed by ExApp::collect(), safe inside its own callbacks
    }
    if (getFlags(Ex_Destroyed) == 0U) {
        changed();
    }
}

void ExUiComboBox::choose(int32 index) {
    close();
    if (index != selected && index >= 0 && index < getItemCount()) {
        setSelected(index);
        emit(ExUiEvent::Change, index);
    }
}

uint32 ExUiComboBox::onDestroyed(ExUiComboBox* w, ExCbInfo* cbinfo) {
    close();
    return Ex_Continue;
}

void ExUiComboBox::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
    cr_t* c = cr.cr();
    const float64 rad = (radius > 0) ? radius : th.radius;
    uint32 face = (bg != 0U) ? bg : th.surface;
    if (enabled && (popup != nullptr || getFlags(Ex_PtrEntered) != 0U)) {
        face = shade(face, .1);
    }
    fillRoundRect(c, rc, rad, face);
    const float64 lw = (borderWidth > 0) ? borderWidth : 1.;
    const uint32 bc = (popup != nullptr && enabled) ? th.accent : (borderColor != 0U) ? borderColor : th.border;
    strokeRoundRect(c, rc, rad, lw, bc);
    const float64 aw = std::min(rc.h, 36.);
    const float64 ax = rc.x + rc.w - aw / 2. - 4.;
    const float64 ay = rc.y + rc.h / 2.;
    const float64 g = std::max(3., aw * .14);
    setSource(c, enabled ? textColor() : th.textDim);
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
        drawText(cr, list[static_cast<size_t>(selected)], tr, ExUiAlignLeft, ExUiAlignMiddle, textColor());
    } else {
        drawText(cr, placeholder, tr, ExUiAlignLeft, ExUiAlignMiddle, th.textDim);
    }
}

uint32 ExUiComboBox::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        if (popup != nullptr) {
            close();
        } else {
            open();
        }
    }
    return Ex_Continue;
}

// ExUiComboPopup
//
ExUiComboPopup::ExUiComboPopup(ExUiComboBox* owner) noexcept : owner(owner), list(nullptr) {
    (void)setFlags(Ex_Selectable);
    addListener(this, &ExUiComboPopup::onDestroyed, Ex_CbDestroyed);
}

ExUiComboPopup* ExUiComboPopup::create(ExUiComboBox* owner, ExUiWidget* root, int32 x, int32 y) {
    ExUiComboPopup* p = new ExUiComboPopup(owner);
    (void)p->setFlags(Ex_FreeMemory);
    p->uiInit(root); // last child: drawn above everything else in the screen
    p->setGeometry(0, 0, root->getW(), root->getH());

    const ExUiTheme& th = ExUiTheme::get();
    const int32 rh = std::max(24, owner->getH());
    const int32 rows = std::min(owner->getItemCount(), owner->getMaxVisible());
    const int32 lh = rows * rh + 2;
    int32 ly = y + owner->getH() + 4;
    if (ly + lh > root->getH() && y - 4 - lh >= 0) { // no room below: open upwards
        ly = y - 4 - lh;
    }
    ExUiListBox* l = ExUiListBox::create(p);
    l->setFont(owner->getFont());
    l->setFontSize(owner->getFontSize());
    l->setFg(owner->getFg());
    l->setBg(shade(th.surface, .06));
    l->setBorderColor(th.accent);
    l->setBorderWidth(1);
    l->setRadius(std::min(owner->getRadius() > 0 ? owner->getRadius() : th.radius, 8));
    l->setItemHeight(rh);
    l->setItems(owner->getItems());
    l->setGeometry(x, ly, owner->getW(), lh);
    l->setSelected(owner->getSelected());
    l->on(ExUiEvent::Click, [p](ExUiWidget&, int32 v) {
        if (p->owner != nullptr) {
            p->owner->choose(v);
        }
    });
    p->list = l;
    return p;
}

uint32 ExUiComboPopup::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) { // tap outside the list
        if (owner != nullptr) {
            owner->close();
        } else {
            (void)destroy();
        }
    }
    return Ex_Continue;
}

uint32 ExUiComboPopup::onDestroyed(ExUiComboPopup* w, ExCbInfo* cbinfo) {
    ExUiComboBox* o = owner;
    owner = nullptr;
    if (o != nullptr && o->popup == this) {
        o->popup = nullptr;
        if (o->getFlags(Ex_Destroyed) == 0U) {
            o->changed();
        }
    }
    return Ex_Continue;
}

// ExUiTabBar
//
static const ExUiProp kTabProps[] = {
    EXUI_P_STR(ExUiTabBar, ExUiType::String, "items", getItems, setItems, "", "tab captions separated by '|'"),
    EXUI_P_INT(ExUiTabBar, "selected", getSelected, setSelected, -1, 32767, "0", "selected tab, -1 for none"),
};

const ExUiClass ExUiTabBar::klass = {
    "TabBar", "ExUiTabBar", &ExUiWidget::klass, kTabProps, sizeof(kTabProps) / sizeof(kTabProps[0]),
    ExUiEventBit(ExUiEvent::Change), false,
    [](ExWidget* p) -> ExUiWidget* { return ExUiTabBar::create(p); },
    "row of equal-width tabs (segmented control); onChange value is the new index"
};

EXUI_DEFINE_CREATE(ExUiTabBar)

ExUiTabBar::ExUiTabBar() noexcept : selected(0) {
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight);
}

void ExUiTabBar::setItems(const std::string& v) {
    items = v;
    splitItems(items, list);
    changed();
}

std::string ExUiTabBar::getItem(int32 index) const {
    return itemAt(list, index);
}

int32 ExUiTabBar::tabAt(int32 x) const {
    const int32 n = getItemCount();
    if (n == 0 || area.w <= 0 || x < 0 || x >= area.w) {
        return -1;
    }
    return std::min(n - 1, x * n / area.w);
}

void ExUiTabBar::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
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
            fillRoundRect(c, sr, std::max(0., rad - 2.), enabled ? th.accent : th.border);
            tc = enabled ? th.accentText : th.textDim;
        } else if (i > 0 && i - 1 != selected) {
            setSource(c, withAlpha(th.border, 0xC0U));
            cr_set_line_width(c, 1.);
            cr_new_path(c);
            cr_move_to(c, std::round(tr.x) + .5, tr.y + tr.h * .25);
            cr_line_to(c, std::round(tr.x) + .5, tr.y + tr.h * .75);
            cr_stroke(c);
        }
        drawText(cr, list[static_cast<size_t>(i)], tr, ExUiAlignCenter, ExUiAlignMiddle, tc);
    }
}

uint32 ExUiTabBar::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        const int32 i = tabAt(localX(cbinfo));
        if (i >= 0 && i != selected) {
            setSelected(i);
            emit(ExUiEvent::Change, i);
        }
    }
    return Ex_Continue;
}

// ExUiGauge
//
static const ExUiProp kGaugeProps[] = {
    EXUI_P_INT(ExUiGauge, "min", getMin, setMin, -1000000, 1000000, "0", "minimum value"),
    EXUI_P_INT(ExUiGauge, "max", getMax, setMax, -1000000, 1000000, "100", "maximum value"),
    EXUI_P_INT(ExUiGauge, "value", getValue, setValue, -1000000, 1000000, "0", "current value"),
    EXUI_P_INT(ExUiGauge, "thickness", getThickness, setThickness, 0, 512, "0",
               "arc width; 0 derives it from the size"),
    EXUI_P_STR(ExUiGauge, ExUiType::String, "suffix", getSuffix, setSuffix, "", "unit shown after the value"),
};

const ExUiClass ExUiGauge::klass = {
    "Gauge", "ExUiGauge", &ExUiWidget::klass, kGaugeProps, sizeof(kGaugeProps) / sizeof(kGaugeProps[0]),
    0U, false, [](ExWidget* p) -> ExUiWidget* { return ExUiGauge::create(p); },
    "read-only arc gauge with the value in the center; fg colors the arc"
};

EXUI_DEFINE_CREATE(ExUiGauge)

void ExUiGauge::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    const ExUiTheme& th = ExUiTheme::get();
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
        setSource(c, enabled ? ((fg != 0U) ? fg : th.accent) : th.border);
        cr_new_path(c);
        cr_arc(c, cx, cy, r, a0, a0 + (a1 - a0) * ratio);
        cr_stroke(c);
    }
    cr_set_line_cap(c, CR_LINE_CAP_BUTT);
    const float64 px = (fontSize > 0) ? fontSize : std::max(8., std::round(size * .22));
    const ExCairo::Rect tr(cx - r, cy - r, 2. * r, 2. * r);
    drawText(cr, std::to_string(value) + suffix, tr, ExUiAlignCenter, ExUiAlignMiddle,
             enabled ? th.text : th.textDim, px);
}

// registration
//
void exuiRegisterBuiltins() {
    ExUiRegistry::add(&ExUiScreen::klass);
    ExUiRegistry::add(&ExUiPanel::klass);
    ExUiRegistry::add(&ExUiLabel::klass);
    ExUiRegistry::add(&ExUiButton::klass);
    ExUiRegistry::add(&ExUiImage::klass);
    ExUiRegistry::add(&ExUiCheckBox::klass);
    ExUiRegistry::add(&ExUiSwitch::klass);
    ExUiRegistry::add(&ExUiSlider::klass);
    ExUiRegistry::add(&ExUiProgressBar::klass);
    ExUiRegistry::add(&ExUiRadioButton::klass);
    ExUiRegistry::add(&ExUiSpinBox::klass);
    ExUiRegistry::add(&ExUiListBox::klass);
    ExUiRegistry::add(&ExUiComboBox::klass);
    ExUiRegistry::add(&ExUiTabBar::klass);
    ExUiRegistry::add(&ExUiGauge::klass);
}
