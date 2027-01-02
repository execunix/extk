/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "osal/osal.h"
#include "wgtsetup.h"
#include "message.h"
#include "watch.h"
#include "res.h"
#include <algorithm>
#include <cstdio>
#include <iterator>

namespace {
using Color = ExglColor;
using Rect = ExglRect;

enum Field { TargetRate, PacketSize, StressMode, InFlight, TargetFps, BlendLayers };
constexpr unsigned rates[] = {1, 2, 5, 10, 20, 50, 100, 250, 500, 1000, 2000, 5000, 10000, 0};
constexpr unsigned sizes[] = {1, 8, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536};
constexpr unsigned modes[] = {0, 1};
constexpr unsigned depths[] = {1, 2, 4, 8, 16, 32, 64};
constexpr unsigned frames[] = {30, 60, 120};
constexpr unsigned blends[] = {0, 1, 2, 4, 8, 16, 32};

struct Preset {
    const char* label;
    const unsigned* values;
    int last;
    template<size_t N>
    constexpr Preset(const char* text, const unsigned (&options)[N])
        : label(text), values(options), last(static_cast<int>(N) - 1) {}
};
constexpr Preset presets[] = {
    {"Target rate", rates}, {"Packet size", sizes}, {"Stress Test", modes},
    {"In flight per channel", depths}, {"Target FPS", frames}, {"Blend layers", blends}
};

struct Action {
    const char* name;
    Field field;
    int delta;
};
constexpr Action actions[] = {
    {"RateDown", TargetRate, -1}, {"RateUp", TargetRate, 1},
    {"SizeDown", PacketSize, -1}, {"SizeUp", PacketSize, 1},
    {"StressToggle", StressMode, 0},
    {"FlightDown", InFlight, -1}, {"FlightUp", InFlight, 1},
    {"FpsDown", TargetFps, -1}, {"FpsUp", TargetFps, 1},
    {"LayersDown", BlendLayers, -1}, {"LayersUp", BlendLayers, 1}
};
constexpr int tcpPitch = 74, stressPitch = 48;

ExBox rowBox(const ExBox& page, int field) noexcept {
    const bool compact = field >= StressMode;
    const int y = page.t + (compact ? (field - StressMode) * stressPitch : field * tcpPitch);
    return ExBox(page.l, y, page.r, y + (compact ? 44 : 66));
}

ExRect statusRect(const ExBox& setup) noexcept {
    return ExRect(setup.l + 282, setup.t + 52, 142, 36);
}

const Color white(.96, .99, 1.);
const Color muted(.78, .87, .91);
const Color accent(.39, .96, .81);
const Color edge(.59, .83, .89, .34);

void outline(DemoGl& gl, const Rect& r, const Color& color) {
#if CONF_CAIRO
    cairo_set_source_rgba(gl, color.r, color.g, color.b, color.a);
    cairo_rectangle(gl, r.x, r.y, r.w, 1.);
    cairo_rectangle(gl, r.x, r.y + r.h - 1, r.w, 1.);
    cairo_rectangle(gl, r.x, r.y + 1, 1., r.h - 2);
    cairo_rectangle(gl, r.x + r.w - 1, r.y + 1, 1., r.h - 2);
    cairo_fill(gl);
#else
    gl.fill_rect_rgba(r.x, r.y, r.w, 1., color);
    gl.fill_rect_rgba(r.x, r.y + r.h - 1, r.w, 1., color);
    gl.fill_rect_rgba(r.x, r.y + 1, 1., r.h - 2, color);
    gl.fill_rect_rgba(r.x + r.w - 1, r.y + 1, 1., r.h - 2, color);
#endif
}

void stroke(DemoGl& gl, double x, double y, double x2, double y2, const Color& ink) {
#if CONF_CAIRO
    cairo_set_source_rgba(gl, ink.r, ink.g, ink.b, ink.a);
    cairo_set_line_width(gl, 2.);
    cairo_move_to(gl, x, y);
    cairo_line_to(gl, x2, y2);
    cairo_stroke(gl);
#else
    gl.setSourceRgba(ink.r, ink.g, ink.b, ink.a);
    gl.setLineWidth(2.);
    gl.moveTo(x, y);
    gl.lineTo(x2, y2);
    gl.stroke();
#endif
}

void keycap(DemoGl& gl, const Rect& box, const char* text, const Color& ink) {
#if CONF_CAIRO
    cairo_set_source_rgba(gl, .01, .06, .10, .55);
    cairo_rectangle(gl, box.x, box.y, box.w, box.h);
    cairo_fill(gl);
#else
    gl.fill_rect_rgba(box, Color(.01, .06, .10, .55));
#endif
    outline(gl, box, edge);
#if CONF_CAIRO
    cairo_set_font_face(gl, res.f.gothic_B.crf);
    cairo_set_font_size(gl, 12.);
#else
    gl.set_font(res.f.gothic_B.crf, 12.);
#endif
    exDrawText(gl, text, ink, box);
}

} // namespace

bool WgtPage1::stressPage() const noexcept {
    return selected >= StressMode;
}

bool WgtPage1::stress() const noexcept {
    return steps[StressMode] != 0;
}

unsigned WgtPage1::rate() const noexcept {
    return rates[steps[TargetRate]]; // 0 means unlimited.
}

unsigned WgtPage1::packetSize() const noexcept {
    return sizes[steps[PacketSize]];
}

unsigned WgtPage1::inFlight() const noexcept {
    return stress() ? depths[steps[InFlight]] : 1U;
}

unsigned WgtPage1::fps() const noexcept {
    return stress() ? frames[steps[TargetFps]] : 30U;
}

unsigned WgtPage1::layers() const noexcept {
    return stress() ? blends[steps[BlendLayers]] : 0U;
}

int WgtPage1::lastStep(int field) const noexcept {
    // The first ten rate and size presets are the normal TCP range.
    return field < StressMode && !stress() ? 9 : presets[field].last;
}

bool WgtPage1::init(ExWidget* parent, const ExRect& rc) {
    static_assert(sizeof(buttons) / sizeof(buttons[0]) == std::size(actions));
    static_assert(sizeof(steps) / sizeof(steps[0]) == std::size(presets));
    ExWidget::init(parent, "WgtPage1", &rc);
    drawFunc = ExDrawFunc(this, &WgtPage1::onDraw);
    ExCallbackBatch<std::size(actions)> batch;
    for (size_t i = 0; i < std::size(actions); ++i) {
        const auto& action = actions[i];
        const bool compact = action.field >= StressMode;
        const int top = compact ? (action.field - StressMode) * stressPitch + 2 : action.field * tcpPitch + 11;
        const ExRect box(action.delta > 0 ? 366 : 222, top, action.delta ? 44 : 188, compact ? 40 : 44);
        auto& button = buttons[i];
        button.init(this, action.name, &box);
        button.setFlags(Ex_Selectable | Ex_AutoHighlight);
        if (compact) button.setFlags(Ex_Visible, Ex_BitFalse);
        button.drawFunc = ExDrawFunc(this, &WgtPage1::onDraw);
        if (!batch.add(button.tryAddListenerCopy(gWatchGui.cbpool,
                ExCallback(this, &WgtPage1::onAdjust), Ex_CbActivate))) return false;
    }
    return batch.commit();
}

void WgtPage1::selectTab(bool showStress) {
    if (showStress == stressPage()) {
        adjust(showStress ? StressMode : TargetRate, 0);
        return;
    }
    selected = showStress ? StressMode : TargetRate;
    for (size_t i = 0; i < std::size(actions); ++i)
        buttons[i].setVisible((actions[i].field >= StressMode) == showStress);
    if (auto* parent = getParent()) parent->damage();
}

void WgtPage1::adjust(int field, int delta) {
    const int next = std::clamp(steps[field] + delta, 0, lastStep(field));
    const bool changed = steps[field] != next;
    if (selected == field && !changed) return;
    const int previous = selected;
    selected = field;
    steps[field] = next;
    if (changed && field == StressMode) {
        // Keep the normal TCP values intact while the extended ranges are in use.
        if (stress()) {
            savedRate = steps[TargetRate];
            savedSize = steps[PacketSize];
        } else {
            steps[TargetRate] = savedRate;
            steps[PacketSize] = savedSize;
        }
        if (auto* parent = getParent()) parent->damage(statusRect(parent->calcBox()));
    }
    const ExBox page = calcBox();
    damage(rowBox(page, selected));
    if (previous != selected) damage(rowBox(page, previous));
    if (changed && stressTimer && (field == StressMode || field == TargetFps || field == BlendLayers))
        stressTimer->start(1);
}

uint32 WgtPage1::onAdjust(ExWidget* widget, ExCbInfo* cbinfo) {
    if (cbinfo->type != Ex_CbButRepeat && cbinfo->type != Ex_CbActivate) return Ex_Continue;
    for (size_t i = 0; i < std::size(actions); ++i) {
        if (widget != &buttons[i] || !widget->isFlagVisible()) continue;
        const auto& action = actions[i];
        if (action.field == StressMode) {
            if (cbinfo->type == Ex_CbActivate) adjust(StressMode, stress() ? -1 : 1);
        } else if (cbinfo->type == Ex_CbButRepeat || cbinfo->subtype == 0) {
            adjust(action.field, action.delta);
        }
        break;
    }
    return Ex_Continue;
}

void WgtPage1::onKey(unsigned key) {
    const int first = stressPage() ? StressMode : TargetRate;
    const int last = stressPage() ? BlendLayers : PacketSize;
    switch (key) {
    case VK_F1:    selectTab(false); break;
    case VK_F2:    selectTab(true); break;
    case VK_TAB:   adjust(selected == last ? first : selected + 1, 0); break;
    case VK_UP:    adjust(std::max(first, selected - 1), 0); break;
    case VK_DOWN:  adjust(std::min(last, selected + 1), 0); break;
    case VK_LEFT:  adjust(selected, -1); break;
    case VK_RIGHT: adjust(selected, 1); break;
    case VK_HOME:  adjust(selected, -lastStep(selected)); break;
    case VK_END:   adjust(selected, lastStep(selected)); break;
    case VK_SPACE:
    case VK_RETURN:
        if (selected == StressMode) adjust(StressMode, stress() ? -1 : 1);
        break;
    }
}

void WgtPage1::onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage) {
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    const Rect box(widget->calcRect());
    if (widget != this) {
        for (size_t i = 0; i < std::size(actions); ++i) {
            if (widget != &buttons[i]) continue;
            const auto& action = actions[i];
            const bool hover = widget->getFlags(Ex_PtrEntered);
            if (action.field == StressMode) {
                const auto fill = stress() ? Color(.03, .36, .33, .80) : Color(.13, .24, .32, .80);
#if CONF_CAIRO
                cairo_set_source_rgba(gl, fill.r, fill.g, fill.b, fill.a);
                cairo_rectangle(gl, box.x, box.y, box.w, box.h);
                cairo_fill(gl);
#else
                gl.fill_rect_rgba(box, fill);
#endif
                outline(gl, box, hover || stress() ? accent : edge);
#if CONF_CAIRO
                cairo_set_font_face(gl, res.f.gothic_B.crf);
                cairo_set_font_size(gl, 15.);
#else
                gl.set_font(res.f.gothic_B.crf, 15.);
#endif
                exDrawText(gl, stress() ? "On" : "Off", white, Rect(box.x + 24, box.y, 88., box.h));
#if CONF_CAIRO
                cairo_set_source_rgba(gl, .02, .07, .12, .7);
                cairo_rectangle(gl, box.x + 111, box.y + 10, 44., 20.);
                cairo_fill(gl);
#else
                gl.fill_rect_rgba(box.x + 111, box.y + 10, 44., 20., Color(.02, .07, .12, .7));
#endif
                const auto knob = hover ? white : (stress() ? accent : muted);
#if CONF_CAIRO
                cairo_set_source_rgba(gl, knob.r, knob.g, knob.b, knob.a);
                cairo_rectangle(gl, box.x + (stress() ? 134 : 114), box.y + 13, 18., 14.);
                cairo_fill(gl);
#else
                gl.fill_rect_rgba(box.x + (stress() ? 134 : 114), box.y + 13, 18., 14., knob);
#endif
                return gl.restoreDraw();
            }
            const bool plus = action.delta > 0;
            const bool limit = steps[action.field] == (plus ? lastStep(action.field) : 0);
            const bool pressed = !limit && widget->getFlags(Ex_ButPressed);
            const Color ink = limit ? Color(.47, .56, .60) : pressed ? Color(.02, .12, .16) : white;
            const auto fill = pressed ? accent : hover && !limit ? Color(.07, .43, .43, .93) : Color(.13, .26, .34, limit ? .36 : .83);
#if CONF_CAIRO
            cairo_set_source_rgba(gl, fill.r, fill.g, fill.b, fill.a);
            cairo_rectangle(gl, box.x, box.y, box.w, box.h);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(box, fill);
#endif
            outline(gl, box, hover && !limit ? accent : edge);
#if CONF_CAIRO
            cairo_set_source_rgba(gl, ink.r, ink.g, ink.b, ink.a);
            cairo_rectangle(gl, box.x + 13, box.y + box.h / 2 - 1, 18., 2.);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(box.x + 13, box.y + box.h / 2 - 1, 18., 2., ink);
#endif
            if (plus) {
#if CONF_CAIRO
                cairo_set_source_rgba(gl, ink.r, ink.g, ink.b, ink.a);
                cairo_rectangle(gl, box.x + 21, box.y + box.h / 2 - 9, 2., 18.);
                cairo_fill(gl);
#else
                gl.fill_rect_rgba(box.x + 21, box.y + box.h / 2 - 9, 2., 18., ink);
#endif
            }
            return gl.restoreDraw();
        }
        return gl.restoreDraw();
    }

    const double x = box.x;
    const bool compact = stressPage();
    const int first = compact ? StressMode : TargetRate;
    const int last = compact ? BlendLayers : PacketSize;
    const ExBox page = calcBox();
    for (int i = first; i <= last; ++i) {
        const ExBox bounds = rowBox(page, i);
        if (damage->contain(bounds) == Ex_OverlapOut) continue;
        const double y = bounds.t, height = bounds.height();
        const Rect row(x, y, box.w, height);
        const auto fill = i == selected ? Color(.05, .27, .31, .68) : Color(.04, .12, .18, .68);
#if CONF_CAIRO
        cairo_set_source_rgba(gl, fill.r, fill.g, fill.b, fill.a);
        cairo_rectangle(gl, row.x, row.y, row.w, row.h);
        cairo_fill(gl);
#else
        gl.fill_rect_rgba(row, fill);
#endif
        outline(gl, row, i == selected ? Color(.37, .92, .81, .47) : Color(.58, .79, .92, .13));
        if (i == selected) {
#if CONF_CAIRO
            cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, accent.a);
            cairo_rectangle(gl, x, y, 3., height);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(x, y, 3., height, accent);
#endif
        }
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, 16.);
#else
        gl.set_font(res.f.gothic_B.crf, 16.);
#endif
        exDrawText(gl, presets[i].label, white, Rect(x + 16, y + (compact ? 0 : 8), 200., compact ? height : 26),
                     ExglText::Left);
        if (i == StressMode) continue;
        if (!compact) {
#if CONF_CAIRO
            cairo_set_font_face(gl, res.f.gothic.crf);
            cairo_set_font_size(gl, 13.);
#else
            gl.set_font(res.f.gothic.crf, 13.);
#endif
            exDrawText(gl, i == PacketSize ? "payload bytes" : "packets/s per channel", muted,
                         Rect(x + 16, y + 32, 200., 24.), ExglText::Left);
        }
        const unsigned v = presets[i].values[steps[i]];
        char value[16];
        std::snprintf(value, sizeof(value), "%u", v);
        const bool unlimited = i == TargetRate && v == 0;
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, unlimited ? 15. : 20.);
#else
        gl.set_font(res.f.gothic_B.crf, unlimited ? 15. : 20.);
#endif
        exDrawText(gl, unlimited ? "Unlimited" : value, i == selected ? accent : white,
                     Rect(x + 266, y, 100., height));
    }
    if (compact || damage->extent.b <= page.t + 148) return gl.restoreDraw();
    const double y = box.y + 148;
#if CONF_CAIRO
    cairo_set_source_rgba(gl, .035, .095, .15, .87);
    cairo_rectangle(gl, x, y, box.w, 40.);
    cairo_fill(gl);
    cairo_set_source_rgba(gl, edge.r, edge.g, edge.b, edge.a);
    cairo_rectangle(gl, x, y, box.w, 1.);
    cairo_fill(gl);
#else
    gl.fill_rect_rgba(x, y, box.w, 40., Color(.035, .095, .15, .87));
    gl.fill_rect_rgba(x, y, box.w, 1., edge);
#endif
    keycap(gl, Rect(x + 12, y + 10, 38., 22.), "Tab", white);
    keycap(gl, Rect(x + 309, y + 10, 38., 22.), "Esc", white);
    for (int direction : {-1, 1}) {
        const double mid = x + (direction < 0 ? 147 : 177);
        outline(gl, Rect(mid - 13, y + 10, 26., 22.), edge);
#if CONF_CAIRO
        cairo_set_source_rgba(gl, white.r, white.g, white.b, white.a);
        cairo_rectangle(gl, mid - 6, y + 20, 12., 2.);
        cairo_fill(gl);
#else
        gl.fill_rect_rgba(mid - 6, y + 20, 12., 2., white);
#endif
        for (int sign : {-1, 1})
            stroke(gl, mid + direction, y + 21 + sign * 5, mid + direction * 6, y + 21, white);
    }
#if CONF_CAIRO
    cairo_set_font_face(gl, res.f.gothic.crf);
    cairo_set_font_size(gl, 13.);
#else
    gl.set_font(res.f.gothic.crf, 13.);
#endif
    exDrawText(gl, "Select", muted, Rect(x + 58, y, 70., 42.), ExglText::Left);
    exDrawText(gl, "Adjust", muted, Rect(x + 198, y, 84., 42.), ExglText::Left);
    exDrawText(gl, "Close", muted, Rect(x + 355, y, 62., 42.), ExglText::Left);
    gl.restoreDraw();
}

void WgtSetup::onDrawSetup(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    const Rect box(wgtres->calcRect());
    if (wgtres == this) {
#if CONF_CAIRO
        cairo_set_source_rgba(gl, .018, .064, .11, .84);
        cairo_rectangle(gl, box.x, box.y, box.w, box.h);
        cairo_fill(gl);
#else
        gl.fill_rect_rgba(box, Color(.018, .064, .11, .84));
#endif
        if (page1.calcBox().contain(damage->extent)) return gl.restoreDraw();
        const double x = box.x, y = box.y, w = box.w, h = box.h;
#if CONF_CAIRO
        auto* const gradient = cairo_pattern_create_linear(x, y, x + w, y);
        cairo_pattern_add_color_stop_rgba(gradient, 0., .04, .40, .42, .84);
        cairo_pattern_add_color_stop_rgba(gradient, 1., .09, .20, .33, .68);
        cairo_set_source(gl, gradient);
        cairo_pattern_destroy(gradient);
        cairo_move_to(gl, x + 2, y + 2);
        cairo_line_to(gl, x + w - 2, y + 2);
        cairo_line_to(gl, x + w - 2, y + 46);
        cairo_line_to(gl, x + 2, y + 46);
        cairo_close_path(gl);
        cairo_fill_preserve(gl);
        cairo_new_path(gl);
        cairo_set_source_rgba(gl, edge.r, edge.g, edge.b, edge.a);
        cairo_rectangle(gl, x + 2, y + 46, w - 4, 1.);
        cairo_fill(gl);
#else
        ExglPattern gradient(x, y, x + w, y);
        gradient.addColorStop(0., .04, .40, .42, .84);
        gradient.addColorStop(1., .09, .20, .33, .68);
        gl.setSource(gradient);
        gl.moveTo(x + 2, y + 2);
        gl.lineTo(x + w - 2, y + 2);
        gl.lineTo(x + w - 2, y + 46);
        gl.lineTo(x + 2, y + 46);
        gl.closePath();
        gl.fillPreserve();
        gl.newPath();
        gl.fill_rect_rgba(x + 2, y + 46, w - 4, 1., edge);
#endif
        outline(gl, box, Color(.02, .07, .12, .98));
        outline(gl, Rect(x + 1, y + 1, w - 2, h - 2), Color(.46, .89, .89, .79));
        // Highlight the four corners without masking the moving background.
        for (const int side : {0, 1}) {
            const double left = x + 1 + side * (w - 20);
            const double end = left + side * 16;
#if CONF_CAIRO
            cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, accent.a);
            cairo_rectangle(gl, left, y + 1, 18., 2.);
            cairo_fill(gl);
            cairo_rectangle(gl, left, y + h - 3, 18., 2.);
            cairo_fill(gl);
            cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, accent.a);
            cairo_rectangle(gl, end, y + 3, 2., 12.);
            cairo_fill(gl);
            cairo_rectangle(gl, end, y + h - 15, 2., 12.);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(left, y + 1, 18., 2., accent);
            gl.fill_rect_rgba(left, y + h - 3, 18., 2., accent);
            gl.fill_rect_rgba(end, y + 3, 2., 12., accent);
            gl.fill_rect_rgba(end, y + h - 15, 2., 12., accent);
#endif
        }
#if CONF_CAIRO
        cairo_set_source_rgba(gl, .02, .07, .12, .61);
        cairo_rectangle(gl, box.x + 14, box.y + 52, box.w - 28, 36.);
        cairo_fill(gl);
        cairo_set_source_rgba(gl, edge.r, edge.g, edge.b, edge.a);
        cairo_rectangle(gl, box.x + 14, box.y + 87, box.w - 28, 1.);
        cairo_fill(gl);
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, 13.);
#else
        gl.fill_rect_rgba(box.x + 14, box.y + 52, box.w - 28, 36., Color(.02, .07, .12, .61));
        gl.fill_rect_rgba(box.x + 14, box.y + 87, box.w - 28, 1., edge);
        gl.set_font(res.f.gothic_B.crf, 13.);
#endif
        const char* status = page1.stress() ? "Stress active" :
            (page1.stressPage() ? "Edit presets" : "All 4 channels");
        exDrawText(gl, status, page1.stress() ? accent : muted, Rect(statusRect(calcBox())), ExglText::Right);
    } else if (wgtres == &title) {
        // Slider emblem and a two-row grip mark the draggable title.
        for (int i = 0; i < 3; ++i) {
            const double y = box.y + 16 + 7 * i;
#if CONF_CAIRO
            cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, accent.a);
            cairo_rectangle(gl, box.x + 4, y, 20., 2.);
            cairo_fill(gl);
            cairo_set_source_rgba(gl, white.r, white.g, white.b, white.a);
            cairo_rectangle(gl, box.x + (i == 1 ? 16 : 7), y - 2, 5., 6.);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(box.x + 4, y, 20., 2., accent);
            gl.fill_rect_rgba(box.x + (i == 1 ? 16 : 7), y - 2, 5., 6., white);
#endif
        }
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, 19.);
#else
        gl.set_font(res.f.gothic_B.crf, 19.);
#endif
        exDrawText(gl, "Setup", white, Rect(box.x + 36, box.y, 122., box.h), ExglText::Left);
        for (int i = 0; i < 9; ++i) {
            for (int j = 0; j < 2; ++j) {
#if CONF_CAIRO
                cairo_set_source_rgba(gl, .75, .94, 1., .55);
                cairo_rectangle(gl, box.x + 186 + i * 6, box.y + 20 + j * 6, 2., 2.);
                cairo_fill(gl);
#else
                gl.fill_rect_rgba(box.x + 186 + i * 6, box.y + 20 + j * 6, 2., 2., Color(.75, .94, 1., .55));
#endif
            }
        }
    } else if (wgtres == &close) {
        const bool hover = close.getFlags(Ex_PtrEntered);
        const bool pressed = close.getFlags(Ex_ButPressed);
        const double x = box.x + box.w / 2, y = box.y + box.h / 2;
        const auto fill = pressed ? Color(.64, .17, .21) : hover ? Color(.84, .29, .32, .95) : Color(.03, .10, .16, .64);
#if CONF_CAIRO
        cairo_set_source_rgba(gl, fill.r, fill.g, fill.b, fill.a);
        cairo_rectangle(gl, box.x, box.y, box.w, box.h);
        cairo_fill(gl);
#else
        gl.fill_rect_rgba(box, fill);
#endif
        outline(gl, box, hover ? Color(1., .72, .71) : Color(.68, .89, .94, .64));
        stroke(gl, x - 7, y - 7, x + 7, y + 7, white);
        stroke(gl, x - 7, y + 7, x + 7, y - 7, white);
    } else {
        const bool active = page1.stressPage() ? wgtres == &tab2 : wgtres == &tab1;
        if (active) {
#if CONF_CAIRO
            cairo_set_source_rgba(gl, .06, .32, .34, .64);
            cairo_rectangle(gl, box.x, box.y, box.w, box.h);
            cairo_fill(gl);
            cairo_set_source_rgba(gl, accent.r, accent.g, accent.b, accent.a);
            cairo_rectangle(gl, box.x, box.y + box.h - 2, box.w, 2.);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(box, Color(.06, .32, .34, .64));
            gl.fill_rect_rgba(box.x, box.y + box.h - 2, box.w, 2., accent);
#endif
        } else if (wgtres->getFlags(Ex_PtrEntered)) {
#if CONF_CAIRO
            cairo_set_source_rgba(gl, .18, .34, .39, .60);
            cairo_rectangle(gl, box.x, box.y, box.w, box.h);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(box, Color(.18, .34, .39, .60));
#endif
        }
        const bool tcp = wgtres == &tab1;
        keycap(gl, Rect(box.x + 7, box.y + 6, 29., 22.), tcp ? "F1" : "F2", active ? accent : muted);
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic_B.crf);
        cairo_set_font_size(gl, 14.);
#else
        gl.set_font(res.f.gothic_B.crf, 14.);
#endif
        exDrawText(gl, tcp ? "TCP" : "Stress Test", active ? white : muted,
                     Rect(box.x + 43, box.y, box.w - 44, box.h), ExglText::Left);
    }
    gl.restoreDraw();
}

void WgtSetup::moveWithin(const ExWidget& parent, ExPoint pos) {
    pos.x = std::clamp(pos.x, 8, std::max(8, parent.area.w - area.w - 8));
    pos.y = std::clamp(pos.y, 8, std::max(8, parent.area.h - area.h - 8));
    setPos(pos);
    setSelect(ExBox(pos.x, pos.y, std::max(0, parent.area.w - pos.x - area.w),
                    std::max(0, parent.area.h - pos.y - area.h)));
}

uint32 WgtSetup::onTitleMove(ExWidget* widget, ExCbInfo* cbinfo) {
    ExWindow* window = getWindow();
    if (widget == &title && window) {
        const ExPoint point(cbinfo->exmsg->pt);
        if (cbinfo->type == Ex_CbButPress) {
            dragOffset = point - area.u.pt;
            toFront();
            window->setCapture(widget);
        } else if (cbinfo->type == Ex_CbPtrMove && widget->getFlags(Ex_ButPressed)) {
            moveWithin(*window, point - dragOffset);
        }
        return Ex_Continue;
    }
    return Ex_Continue;
}

uint32 WgtSetup::onActivate(ExWidget* widget, ExCbInfo* cbinfo) {
    if (widget == &tab1 || widget == &tab2) {
        if (cbinfo->type == Ex_CbActivate) page1.selectTab(widget == &tab2);
        return Ex_Continue;
    }
    if (widget == &close) {
        if (cbinfo == nullptr ||
            cbinfo->type == Ex_CbActivate) {
            (void)gWatchGui.endModal(modal, reinterpret_cast<void*>(0x3f));
            return Ex_Continue;
        }
    }
    return Ex_Continue;
}

uint32 WgtSetup::onFocused(ExWidget* widget, ExCbInfo* cbinfo) {
    return Ex_Continue;
}

uint32 WgtSetup::onHandler(ExWidget* widget, ExCbInfo* cbinfo) {
    if (!modal) return Ex_Continue;
    if (cbinfo->exmsg->message == WM_COMMAND) {
        dprint("WM_COMMAND: %d\n", cbinfo->exmsg->wParam);
        return Ex_Continue;
    }
    return Ex_Continue;
}

uint32 WgtSetup::onFilter(ExWidget* widget, ExCbInfo* cbinfo) {
    if (!modal) return Ex_Continue;
    if (cbinfo->exmsg->message == WM_KEYDOWN) {
        switch (cbinfo->exmsg->wParam) {
        case VK_SPACE:
        case VK_RETURN: {
            if (page1.stressPage()) page1.onKey(static_cast<unsigned>(cbinfo->exmsg->wParam));
            else (void)PostMessage(getWindow()->getHwnd(), WM_COMMAND, 12345, 0);
            break;
        }
        case VK_ESCAPE: {
            (void)onActivate(&close, nullptr);
            break;
        }
        default:
            if (page1.isFlagVisible()) page1.onKey(static_cast<unsigned>(cbinfo->exmsg->wParam));
            break;
        }
        return Ex_Break;
    }
    return Ex_Continue;
}

uint32 WgtSetup::onLayout(ExWidget* widget, ExCbInfo* /*cbinfo*/) {
    if (getParent() == widget) moveWithin(*widget, area.u.pt);
    return Ex_Continue;
}

void WgtSetup::fini() {
    parentLayout.unbind();
    filter.unbind();
    handler.unbind();
    dprint("WgtSetup::%s\n", _func_);
}

void WgtSetup::onWidgetDestroyed() {
    (void)gWatchGui.cancelModal(modal);
    modal = {};
    fini();
}

bool WgtSetup::isSelectable(const ExPoint& pt) noexcept {
    const auto* parent = getParent();
    if (!parent || !isFlagVisible()) return false;
    // Culling has not updated the extent yet after opening, dragging or resizing.
    if (getFlags(Ex_Exposed) || parent->getFlags(Ex_Exposed) || extent.empty())
        return ExBox(0, 0, parent->area.w, parent->area.h).contain(pt);
    return isSelectContainPoint(pt);
}

void WgtSetup::showModal(ExWindow& window, int x, int y) {
    if (modal || getFlags(Ex_Destroyed)) return;
    ExModalCtrl ctrl;
    const auto handle = gWatchGui.beginModal(ctrl);
    if (!handle) return;

    const auto alive = lifetime();
    modal = handle;
    moveWithin(window, ExPoint(x, y));
    window.attachTail(this);
    setVisible(true);
    exMsgList.filter(WM_MOUSEFIRST, WM_MOUSELAST, window.getHwnd());
    const auto reply = gWatchGui.runModal(ctrl);
    // The window and its children may already have been collected.
    if (!alive.expired()) {
        setVisible(false);
        if (!alive.expired()) detachParent();
        if (!alive.expired()) modal = {};
    }
    dprint("runModal r:%p\n", reply.value);
}

bool WgtSetup::init(ExWindow& window) {
    ExRect rc;
    ExWidget::init(nullptr, "WgtSetup", &rc.set(0, 0, 450, 300));
    setFlags(Ex_Visible, Ex_BitFalse);
    (void)lifetime();
    // Register before entering the main loop. Adding a filter from the
    // keyboard activation callback would defer it until that callback returns.
    ExCallbackBatch<7> batch;
    filter = window.tryAddFilterCopy(gWatchGui.cbpool, ExCallback(this, &WgtSetup::onFilter), 4U);
    if (!batch.add(filter)) return false;
    handler = window.tryAddHandlerCopy(gWatchGui.cbpool, ExCallback(this, &WgtSetup::onHandler));
    if (!batch.add(handler)) return false;
    parentLayout = window.tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WgtSetup::onLayout),
                                             Ex_CbLayout);
    if (!batch.add(parentLayout)) return false;
    drawFunc = ExDrawFunc(this, &WgtSetup::onDrawSetup);
    setFlags(Ex_Selectable);

    title.init(this, "Setup", &rc.set(14, 0, 376, 46));
    title.drawFunc = ExDrawFunc(this, &WgtSetup::onDrawSetup);
    title.setFlags(Ex_Selectable);
    if (!batch.add(title.tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtSetup::onTitleMove), Ex_CbActivate))) return false;
    close.init(this, "close", &rc.set(398, 7, 38, 34));
    close.drawFunc = ExDrawFunc(this, &WgtSetup::onDrawSetup);
    close.setFlags(Ex_Selectable | Ex_AutoHighlight);
    if (!batch.add(close.tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtSetup::onActivate), Ex_CbActivate))) return false;

    tab1.init(this, "tab1", &rc.set(14, 52, 92, 36));
    tab2.init(this, "tab2", &rc.set(112, 52, 146, 36));
    for (auto* tab : {&tab1, &tab2}) {
        tab->drawFunc = ExDrawFunc(this, &WgtSetup::onDrawSetup);
        tab->setFlags(Ex_Selectable | Ex_AutoHighlight);
        if (!batch.add(tab->tryAddListenerCopy(gWatchGui.cbpool,
                ExCallback(this, &WgtSetup::onActivate), Ex_CbActivate))) return false;
    }

    if (!page1.init(this, rc.set(14, 98, 422, 188))) return false;
    return batch.commit();
}
