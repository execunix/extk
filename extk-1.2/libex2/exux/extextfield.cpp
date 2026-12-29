/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "extextfield.h"
#include "exbasic_p.h"
#include "extextlayout.h"

#include <algorithm>
#include <cmath>

ExTextField::ExTextField() noexcept {
    (void)setFlags(Ex_Selectable);
    bg = ExTheme::get().surface;
    radius = ExTheme::get().radius;
    borderWidth = 1;
}

ExTextField* ExTextField::create(ExWidget* parent) {
    // MSVC uses a wider member pointer for the two bases of ExTextField.
    // Keep the callback stateless and bind it to the sending field's lifetime.
    struct FocusHandler {
        uint32 onFocus(ExTextField* field, ExCbInfo* info) {
            field->setFocused(info->type == Ex_CbGotFocus);
            if (!field->isFocused()) {
                (void)field->commit();
            }
            return Ex_Continue;
        }
    };
    static FocusHandler handler;
    ExTextField* field = new ExTextField();
    (void)field->setFlags(Ex_FreeMemory);
    field->uiInit(parent);
    const auto life = field->lifetime();
    field->link(life, &handler, &FocusHandler::onFocus, Ex_CbGotFocus);
    field->link(life, &handler, &FocusHandler::onFocus, Ex_CbLostFocus);
    return field;
}

void ExTextField::setValue(const std::string& v) {
    if (!exValidUtf8(v)) return;
    text = original = v;
    end();
}

void ExTextField::setFocused(bool on) {
    focused = on;
    setCaret(on ? text.size() : caret, false);
    // The press that gave us focus still refers to the unscrolled text.
    focusPress = on && getFlags(Ex_ButPressed);
}

void ExTextField::setCaret(size_t pos, bool extend) {
    preedit.clear();
    caret = pos;
    if (!extend) selectionAnchor = caret;
    updateScroll();
    changed();
}

void ExTextField::replaceSelection(std::string_view replacement) {
    const size_t start = std::min(selectionAnchor, caret);
    const size_t length = std::max(selectionAnchor, caret) - start;
    if (replacement.empty()) text.erase(start, length);
    else text.replace(start, length, replacement.data(), replacement.size());
    // Editing can join the last inserted character to a following combining
    // mark, or bring two parts of a decomposed syllable back together.
    const size_t pos = start + replacement.size();
    setCaret(pos && pos < text.size() ? exNextGrapheme(text, pos - 1) : pos, false);
}

void ExTextField::insert(const std::string& s) {
    const std::string_view line = std::string_view(s).substr(0, s.find_first_of("\r\n\0", 0, 3));
    if (!line.empty() && exValidUtf8(line)) replaceSelection(line);
}

bool ExTextField::textInput(const ExTextInput& input) {
    if (input.type == ExTextInput::Cancel || input.text.empty()) {
        preedit.clear();
        updateScroll();
        changed();
        return true;
    }
    if (!exValidUtf8(input.text)) return false;
    const size_t stop = input.text.find_first_of("\r\n\0", 0, 3);
    if (input.type == ExTextInput::Commit) {
        if (stop == 0) return false;
        replaceSelection(std::string_view(input.text).substr(0, stop));
    } else {
        if (stop != std::string::npos) return false;
        preedit = input.text;
        preeditCursor = std::min(input.cursor, preedit.size());
        updateScroll();
        changed();
    }
    return true;
}

void ExTextField::backspace() {
    if (!preedit.empty()) return; // the input method owns composition
    if (caret == selectionAnchor) selectionAnchor = exPrevGrapheme(text, caret);
    replaceSelection({});
}

void ExTextField::erase() {
    if (!preedit.empty()) return;
    if (caret == selectionAnchor) selectionAnchor = exNextGrapheme(text, caret);
    replaceSelection({});
}

void ExTextField::moveCaret(int dir, bool extend) {
    if (!extend && caret != selectionAnchor) {
        setCaret(dir < 0 ? std::min(selectionAnchor, caret) : std::max(selectionAnchor, caret), false);
    } else {
        setCaret(dir < 0 ? exPrevGrapheme(text, caret) : exNextGrapheme(text, caret), extend);
    }
}

void ExTextField::home(bool extend) {
    setCaret(0, extend);
}

void ExTextField::end(bool extend) {
    setCaret(text.size(), extend);
}

void ExTextField::selectAll() {
    selectionAnchor = 0;
    end(true);
}

bool ExTextField::commit() {
    if (text == original || committing) {
        return true;
    }
    if (onCommit) {
        // Validation may move focus or remove the field.
        const auto alive = lifetime();
        const auto validate = onCommit;
        committing = true;
        const bool accepted = validate(text);
        if (alive.expired()) return accepted;
        committing = false;
        if (!accepted) {
            revert();
            return false;
        }
    }
    original = text;
    emit(ExEvent::Change, 0);
    return true;
}

void ExTextField::revert() {
    setValue(original);
}

uint32 ExTextField::onKeyDown(uint32 key, bool extend) {
    if (!preedit.empty()) {
        if (key == VK_ESCAPE) {
            preedit.clear();
            updateScroll();
            changed();
        } else if (key == VK_TAB) {
            return Ex_Continue;
        }
        return Ex_Break;
    }
    switch (key) {
        case VK_LEFT: moveCaret(-1, extend); break;
        case VK_RIGHT: moveCaret(1, extend); break;
        case VK_HOME: home(extend); break;
        case VK_END: end(extend); break;
        case VK_BACK: backspace(); break;
        case VK_DELETE: erase(); break;
        case VK_RETURN: (void)commit(); break;
        case VK_ESCAPE:
            if (text == original) return Ex_Continue; // let the enclosing dialog handle Escape
            revert();
            break;
        default: return Ex_Continue;
    }
    return Ex_Break;
}

uint32 ExTextField::onInput(ExCbInfo* cbinfo) {
    const auto* message = cbinfo->exmsg;
    if (!message) return Ex_Continue;
    if (cbinfo->type == Ex_CbKeyPress || cbinfo->type == Ex_CbKeyRepeat) {
        return onKeyDown(message->wParam, (message->flag & Ex_PtrModShift) != 0U);
    }
    if (cbinfo->type == Ex_CbButRelease) {
        captureEnd();
    } else if (preedit.empty() && (cbinfo->type == Ex_CbButPress ||
               (cbinfo->type == Ex_CbPtrMove && getFlags(Ex_ButPressed)))) {
        const bool drag = cbinfo->type == Ex_CbPtrMove;
        if (!drag) captureBegin();
        const bool unscrolled = !drag && focusPress;
        focusPress = false;
        ExTextLayout line;
        if (!text.empty() && layoutText(nullptr, line)) {
            // A press may just have focused the field. Hit-test the text
            // the user saw before the new caret position changes scrolling.
            scroll = unscrolled ? 0. : scrollOffset(line, textWidth());
            const float64 x = localX(cbinfo) - 6. + scroll;
            setCaret(line.byteAt(x), drag || (message->wParam & Ex_PtrModShift));
        }
    }
    return Ex_Continue;
}

size_t ExTextField::displayCaret() const noexcept {
    return preedit.empty() ? caret : std::min(selectionAnchor, caret) + preeditCursor;
}

float64 ExTextField::textWidth() const {
    return std::max(1., area.w - 12.);
}

void ExTextField::updateScroll() {
    ExTextLayout line;
    scroll = focused && area.w > 0 && layoutText(nullptr, line) ? scrollOffset(line, textWidth()) : 0.;
}

float64 ExTextField::scrollOffset(const ExTextLayout& line, float64 width) const noexcept {
    if (!focused) return 0.;
    const float64 span = std::max(0., width - 3.);
    const float64 x = line.xAt(displayCaret());
    const float64 offset = std::min(scroll, std::max(0., line.width() - span));
    return std::max(x - span, std::min(offset, x));
}

bool ExTextField::layoutText(Exgl::Context* cr, ExTextLayout& line) const {
    if (!cr) {
        const auto* win = getWindow();
        auto* face = fontFace();
        if (!win || !win->canvas || !win->canvas->cr || !face) return false;
        cr = win->canvas->cr;
        ExglCtx measure;
        measure.font = face;
        measure.fontSize = fontPx();
        return layoutText(&measure, line);
    }
    if (preedit.empty()) return line.shape(cr, text.empty() ? placeholder : text);
    // Keep the original value and selection intact until the IME commits.
    const size_t start = std::min(selectionAnchor, caret);
    std::string shown(text);
    shown.replace(start, std::max(selectionAnchor, caret) - start, preedit);
    return line.shape(cr, shown);
}

ExRect ExTextField::textCursorRect() const {
    ExTextLayout line;
    const auto rect = getRect();
    float64 x = 0.;
    if (layoutText(nullptr, line)) {
        x = line.xAt(displayCaret()) - scrollOffset(line, textWidth());
    }
    return ExRect(rect.x + 6 + static_cast<int32>(std::round(x)), rect.y + 5, 1, std::max(1, area.h - 10));
}

void ExTextField::paint(Exgl& cr, const Exgl::Rect& rc) {
    paintFrame(cr, rc);
    const Exgl::Rect in(rc.x + 6., rc.y, textWidth(), rc.h);
    paintText(cr, in, textColor(), ExTheme::get().textDim);
}

void ExTextField::paintText(Exgl& cr, const Exgl::Rect& in, uint32 color, uint32 hintColor) const {
    Exgl::FontFace* face = fontFace();
    if (face == nullptr) {
        return;
    }
    Exgl::Context* c = cr.cr();
    ExGlClip clip(c, in);
    cr.set_font(face, fontPx());
    ExTextLayout line;
    if (!layoutText(c, line)) {
        return;
    }
    const bool hint = text.empty() && preedit.empty();
    const float64 x = in.x - scrollOffset(line, in.w);
    const auto accent = toColor(ExTheme::get().accent);
    if (focused && preedit.empty() && caret != selectionAnchor) {
        const float64 left = line.xAt(std::min(selectionAnchor, caret));
        const float64 right = line.xAt(std::max(selectionAnchor, caret));
        cr.set_source_rgba(accent.r, accent.g, accent.b, .45);
        cr.rectangle(x + left, in.y + 3., right - left, in.h - 6.);
        cr.fill();
    }
    const auto ink = toColor(hint ? hintColor : color);
    cr.set_source_rgba(ink.r, ink.g, ink.b, ink.a);
    const auto pt = line.align(c, in, Exgl::Left | Exgl::VCenter);
    line.draw(c, x, pt.y);
    if (focused) {
        cr.set_source_rgba(accent.r, accent.g, accent.b, accent.a);
        cr.set_line_width(1.5);
        cr.new_path();
        if (!preedit.empty()) {
            const size_t start = std::min(selectionAnchor, caret);
            cr.move_to(x + line.xAt(start), in.y + in.h - 4.);
            cr.line_to(x + line.xAt(start + preedit.size()), in.y + in.h - 4.);
            cr.stroke();
        }
        const float64 caretX = std::round(x + line.xAt(displayCaret())) + .5;
        cr.move_to(caretX, in.y + 5.);
        cr.line_to(caretX, in.y + in.h - 5.);
        cr.stroke();
    }
}
