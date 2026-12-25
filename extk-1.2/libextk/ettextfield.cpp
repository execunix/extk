/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "ettextfield.h"
#include "ettextlayout.h"

#include <algorithm>
#include <cmath>

EtTextField::EtTextField() noexcept {
    (void)setFlags(Ex_Selectable);
    bg = EtTheme::get().surface;
    radius = EtTheme::get().radius;
    borderWidth = 1;
}

EtTextField* EtTextField::create(ExWidget* parent) {
    // MSVC uses a wider member pointer for the two bases of EtTextField.
    // Keep the callback stateless and bind it to the sending field's lifetime.
    struct FocusHandler {
        uint32 onFocus(EtTextField* field, ExCbInfo* info) {
            field->setFocused(info->type == Ex_CbGotFocus);
            if (!field->isFocused()) {
                (void)field->commit();
            }
            return Ex_Continue;
        }
    };
    static FocusHandler handler;
    EtTextField* field = new EtTextField();
    (void)field->setFlags(Ex_FreeMemory);
    field->uiInit(parent);
    const auto life = field->lifetime();
    field->link(life, &handler, &FocusHandler::onFocus, Ex_CbGotFocus);
    field->link(life, &handler, &FocusHandler::onFocus, Ex_CbLostFocus);
    return field;
}

void EtTextField::setValue(const std::string& v) {
    if (!exValidUtf8(v)) return;
    text = original = v;
    end();
}

void EtTextField::setFocused(bool on) {
    focused = on;
    setCaret(on ? text.size() : caret, false);
}

void EtTextField::setCaret(size_t pos, bool extend) {
    preedit.clear();
    caret = pos;
    if (!extend) selectionAnchor = caret;
    changed();
}

void EtTextField::replaceSelection(std::string_view replacement) {
    const size_t start = std::min(selectionAnchor, caret);
    const size_t length = std::max(selectionAnchor, caret) - start;
    if (replacement.empty()) text.erase(start, length);
    else text.replace(start, length, replacement.data(), replacement.size());
    // Editing can join the last inserted character to a following combining
    // mark, or bring two parts of a decomposed syllable back together.
    const size_t pos = start + replacement.size();
    setCaret(pos && pos < text.size() ? etNextGrapheme(text, pos - 1) : pos, false);
}

void EtTextField::insert(const std::string& s) {
    const std::string_view line = std::string_view(s).substr(0, s.find_first_of("\r\n\0", 0, 3));
    if (!line.empty() && exValidUtf8(line)) replaceSelection(line);
}

bool EtTextField::textInput(const EtTextInput& input) {
    if (input.type == EtTextInput::Cancel || input.text.empty()) {
        preedit.clear();
        changed();
        return true;
    }
    if (!exValidUtf8(input.text)) return false;
    const size_t stop = input.text.find_first_of("\r\n\0", 0, 3);
    if (input.type == EtTextInput::Commit) {
        if (stop == 0) return false;
        replaceSelection(std::string_view(input.text).substr(0, stop));
    } else {
        if (stop != std::string::npos) return false;
        preedit = input.text;
        preeditCursor = std::min(input.cursor, preedit.size());
        changed();
    }
    return true;
}

void EtTextField::backspace() {
    if (!preedit.empty()) return; // the input method owns composition
    if (caret == selectionAnchor) selectionAnchor = etPrevGrapheme(text, caret);
    replaceSelection({});
}

void EtTextField::erase() {
    if (!preedit.empty()) return;
    if (caret == selectionAnchor) selectionAnchor = etNextGrapheme(text, caret);
    replaceSelection({});
}

void EtTextField::moveCaret(int dir, bool extend) {
    if (!extend && caret != selectionAnchor) {
        setCaret(dir < 0 ? std::min(selectionAnchor, caret) : std::max(selectionAnchor, caret), false);
    } else {
        setCaret(dir < 0 ? etPrevGrapheme(text, caret) : etNextGrapheme(text, caret), extend);
    }
}

void EtTextField::home(bool extend) {
    setCaret(0, extend);
}

void EtTextField::end(bool extend) {
    setCaret(text.size(), extend);
}

void EtTextField::selectAll() {
    selectionAnchor = 0;
    end(true);
}

bool EtTextField::commit() {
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
    emit(EtEvent::Change, 0);
    return true;
}

void EtTextField::revert() {
    setValue(original);
}

uint32 EtTextField::onKeyDown(uint32 key, bool extend) {
    if (!preedit.empty()) {
        if (key == VK_ESCAPE) {
            preedit.clear();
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

uint32 EtTextField::onInput(ExCbInfo* cbinfo) {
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
        EtTextLayout line;
        if (!text.empty() && layoutText(nullptr, line)) {
            // A press may just have focused the field. Hit-test the text
            // the user saw before the new caret position changes scrolling.
            const float64 x = localX(cbinfo) - 6. + paintedOffset;
            setCaret(line.byteAt(x), drag || (message->wParam & Ex_PtrModShift));
        }
    }
    return Ex_Continue;
}

size_t EtTextField::displayCaret() const noexcept {
    return preedit.empty() ? caret : std::min(selectionAnchor, caret) + preeditCursor;
}

float64 EtTextField::scrollOffset(const EtTextLayout& line, float64 width) const noexcept {
    if (!focused) return 0.;
    const float64 span = std::max(0., width - 3.);
    const float64 x = line.xAt(displayCaret());
    const float64 offset = std::min(paintedOffset, std::max(0., line.width() - span));
    return std::max(x - span, std::min(offset, x));
}

bool EtTextField::layoutText(cr_t* cr, EtTextLayout& line) const {
    if (!cr) {
        const auto* win = getWindow();
        auto* face = fontFace();
        if (!win || !win->canvas || !win->canvas->cr || !face) return false;
        cr = win->canvas->cr;
        cr_save(cr);
        cr_set_font_face(cr, face);
        cr_set_font_size(cr, fontPx());
        const bool ok = layoutText(cr, line);
        cr_restore(cr);
        return ok;
    }
    if (preedit.empty()) return line.shape(cr, text.empty() ? placeholder : text);
    // Keep the original value and selection intact until the IME commits.
    const size_t start = std::min(selectionAnchor, caret);
    std::string shown(text);
    shown.replace(start, std::max(selectionAnchor, caret) - start, preedit);
    return line.shape(cr, shown);
}

ExRect EtTextField::textCursorRect() const {
    EtTextLayout line;
    const auto rect = getRect();
    float64 x = 0.;
    if (layoutText(nullptr, line)) {
        x = line.xAt(displayCaret()) - scrollOffset(line, area.w - textInsets);
    }
    return ExRect(rect.x + 6 + static_cast<int32>(std::round(x)), rect.y + 5, 1, std::max(1, area.h - 10));
}

void EtTextField::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    paintFrame(cr, rc);
    const ExCairo::Rect in(rc.x + 6., rc.y, std::max(1., rc.w - 12.), rc.h);
    paintText(cr, in, textColor(), EtTheme::get().textDim);
}

void EtTextField::paintText(ExCairo& cr, const ExCairo::Rect& in, uint32 color, uint32 hintColor) const {
    cr_font_face_t* face = fontFace();
    if (face == nullptr) {
        return;
    }
    cr_t* c = cr.cr();
    cr_save(c);
    cr_new_path(c);
    cr_rectangle(c, in.x, in.y, in.w, in.h);
    cr_clip(c);
    cr.set_font(face, fontPx());
    EtTextLayout line;
    if (!layoutText(c, line)) {
        cr_restore(c);
        return;
    }
    const bool hint = text.empty() && preedit.empty();
    textInsets = area.w - in.w;
    paintedOffset = scrollOffset(line, in.w);
    const float64 x = in.x - paintedOffset;
    const auto accent = toColor(EtTheme::get().accent);
    if (focused && preedit.empty() && caret != selectionAnchor) {
        const float64 left = line.xAt(std::min(selectionAnchor, caret));
        const float64 right = line.xAt(std::max(selectionAnchor, caret));
        cr_set_source_rgba(c, accent.r, accent.g, accent.b, .45);
        cr_rectangle(c, x + left, in.y + 3., right - left, in.h - 6.);
        cr_fill(c);
    }
    const auto ink = toColor(hint ? hintColor : color);
    cr_set_source_rgba(c, ink.r, ink.g, ink.b, ink.a);
    const auto pt = line.align(c, in, ExCairo::Left | ExCairo::VCenter);
    line.draw(c, x, pt.y);
    if (focused) {
        cr_set_source_rgba(c, accent.r, accent.g, accent.b, accent.a);
        cr_set_line_width(c, 1.5);
        cr_new_path(c);
        if (!preedit.empty()) {
            const size_t start = std::min(selectionAnchor, caret);
            cr_move_to(c, x + line.xAt(start), in.y + in.h - 4.);
            cr_line_to(c, x + line.xAt(start + preedit.size()), in.y + in.h - 4.);
        }
        const float64 caretX = std::round(x + line.xAt(displayCaret())) + .5;
        cr_move_to(c, caretX, in.y + 5.);
        cr_line_to(c, caretX, in.y + in.h - 5.);
        cr_stroke(c);
    }
    cr_restore(c);
}
