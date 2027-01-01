/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "extextfield.h"
#include "exclipboard.h"
#include "extextlayout_p.h"
#include <exglctx.h>

#include <algorithm>
#include <cmath>

using Block = ExTextLayout::Block;

struct ExTextField::Layout {
    ExglCtx::FontFace* face;
    float64 size;
    uint64 revision;
    ExglRect box;
    ExTextLayout line;
    Block block;

    bool shape(ExglCtx* gc, std::string_view shown, bool multiline) {
        if (!multiline && !exTextNeedsBidi(shown)) return line.shape(gc, shown);
        Block::Options opt;
        if (!multiline) {
            opt.wrap = Block::Wrap::NoWrap;
            opt.align = ExglText::Left | ExglText::VCenter;
        }
        return block.layout(gc, shown, box, opt);
    }

    bool measure(std::string_view shown, bool multiline) {
        ExglCtx gc;
        gc.font = face;
        gc.fontSize = size;
        return shape(&gc, shown, multiline);
    }
};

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

void ExTextField::setText(const std::string& v) {
    if (!exValidUtf8(v)) return;
    text = original = v;
    cached.reset();
    end();
}

void ExTextField::setMultiline(bool on) {
    if (multiline == on) return;
    multiline = on;
    cached.reset();
    preferredX = -1.;
    scroll = ExglPoint(0.);
    updateScroll();
    changed();
}

void ExTextField::setFocused(bool on) {
    focused = on;
    setCaret(on ? text.size() : caret, false);
    // The press that gave us focus still refers to the unscrolled text.
    focusPress = on && getFlags(Ex_ButPressed);
}

void ExTextField::setCaret(size_t pos, bool extend, bool trailing) {
    if (!preedit.empty()) {
        preedit.clear();
        cached.reset();
    }
    caret = pos;
    caretTrailing = trailing;
    preferredX = -1.;
    if (!extend) {
        selectionAnchor = caret;
        anchorTrailing = trailing;
    }
    updateScroll();
    changed();
}

void ExTextField::replaceSelection(std::string_view replacement) {
    const size_t start = std::min(selectionAnchor, caret);
    const size_t length = std::max(selectionAnchor, caret) - start;
    if (replacement.empty()) text.erase(start, length);
    else text.replace(start, length, replacement.data(), replacement.size());
    cached.reset();
    // Editing can join the last inserted character to a following combining
    // mark, or bring two parts of a decomposed syllable back together.
    const size_t pos = start + replacement.size();
    setCaret(pos && pos < text.size() ? exNextGrapheme(text, pos - 1) : pos, false, !replacement.empty());
}

void ExTextField::insert(const std::string& s) {
    const size_t stop = multiline ? s.find('\0') : s.find_first_of("\r\n\0", 0, 3);
    const auto value = std::string_view(s).substr(0, stop);
    if (!value.empty() && exValidUtf8(value)) replaceSelection(value);
}

bool ExTextField::textInput(const ExTextInput& input) {
    if (input.type == ExTextInput::Cancel || input.text.empty()) {
        preedit.clear();
        cached.reset();
        updateScroll();
        changed();
        return true;
    }
    if (!exValidUtf8(input.text)) return false;
    const size_t stop = multiline ? input.text.find('\0') : input.text.find_first_of("\r\n\0", 0, 3);
    if (input.type == ExTextInput::Commit) {
        if (stop == 0) return false;
        replaceSelection(std::string_view(input.text).substr(0, stop));
    } else {
        if (stop != std::string::npos) return false;
        if (preedit != input.text) {
            preedit = input.text;
            cached.reset();
        }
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
    const auto* layout = text.empty() || !preedit.empty() ? nullptr : layoutText(nullptr, textWidth());
    if (layout && layout->block.lineCount()) {
        const auto& block = layout->block;
        Block::Position pos{caret, caretTrailing};
        if (!extend && caret != selectionAnchor) {
            const Block::Position anchor{selectionAnchor, anchorTrailing};
            const auto a = block.caretRect(anchor);
            const auto b = block.caretRect(pos);
            if ((a.y == b.y ? a.x < b.x : a.y < b.y) == (dir < 0)) pos = anchor;
        } else {
            pos = block.moveVisual(pos, dir);
        }
        setCaret(pos.byte, extend, pos.trailing);
        return;
    }
    if (!extend && caret != selectionAnchor) {
        setCaret(dir < 0 ? std::min(selectionAnchor, caret) : std::max(selectionAnchor, caret), false);
    } else {
        setCaret(dir < 0 ? exPrevGrapheme(text, caret) : exNextGrapheme(text, caret), extend);
    }
}

void ExTextField::moveLine(uint32 key, bool extend) {
    if (text.empty()) return;
    const auto* layout = layoutText(nullptr, textWidth());
    if (!layout || !layout->block.lineCount()) return;
    const auto& block = layout->block;
    const Block::Position here{caret, caretTrailing};
    const size_t index = block.lineAt(here);
    const auto& row = block.line(index);
    const auto middle = [](const auto& line) { return line.y + line.height * .5; };
    if (key == VK_HOME || key == VK_END) {
        const auto pos = block.hitTest(key == VK_HOME ? row.x : row.x + row.width, middle(row));
        setCaret(pos.byte, extend, pos.trailing);
        return;
    }
    const float64 x = preferredX < 0. ? block.caretRect(here).x : preferredX;
    float64 y;
    if (key == VK_UP || key == VK_DOWN) {
        if (key == VK_UP ? index == 0 : index + 1 == block.lineCount()) return;
        y = middle(block.line(key == VK_UP ? index - 1 : index + 1));
    } else {
        const float64 page = std::max(row.height, layout->box.h);
        y = middle(row) + (key == VK_PRIOR ? -page : page);
    }
    const auto pos = block.hitTest(x, y);
    setCaret(pos.byte, extend, pos.trailing);
    preferredX = x;
}

void ExTextField::home(bool extend) {
    setCaret(0, extend);
}

void ExTextField::end(bool extend) {
    setCaret(text.size(), extend, true);
}

void ExTextField::selectAll() {
    selectionAnchor = 0;
    anchorTrailing = false;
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
    setText(original);
}

uint32 ExTextField::onKeyDown(uint32 key, bool extend) {
    if (!preedit.empty()) {
        if (key == VK_ESCAPE) {
            (void)textInput({ExTextInput::Cancel, {}});
        } else if (key == VK_TAB) {
            return Ex_Continue;
        }
        return Ex_Break;
    }
    switch (key) {
        case VK_LEFT: moveCaret(-1, extend); break;
        case VK_RIGHT: moveCaret(1, extend); break;
        case VK_UP:
        case VK_DOWN:
        case VK_PRIOR:
        case VK_NEXT:
            if (!multiline) return Ex_Continue;
            moveLine(key, extend);
            break;
        case VK_HOME:
        case VK_END:
            if (multiline) moveLine(key, extend);
            else if (key == VK_HOME) home(extend);
            else end(extend);
            break;
        case VK_BACK: backspace(); break;
        case VK_DELETE: erase(); break;
        case VK_RETURN:
            if (multiline) replaceSelection("\n");
            else (void)commit();
            break;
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
        const auto* layout = text.empty() ? nullptr : layoutText(nullptr, textWidth());
        if (layout) {
            // Hit-test what was visible before the press gave us focus.
            scroll = unscrolled ? ExglPoint(0.) : scrollOffset(*layout, displayCaret(*layout));
            const float64 x = localX(cbinfo) - 6. + scroll.x;
            const float64 y = localY(cbinfo) - (multiline ? 4. : 0.) + scroll.y;
            const bool extend = drag || (message->wParam & Ex_PtrModShift);
            if (layout->block.lineCount()) {
                const auto pos = layout->block.hitTest(x, y);
                setCaret(pos.byte, extend, pos.trailing);
            } else {
                setCaret(layout->line.byteAt(x), extend);
            }
        }
    }
    return Ex_Continue;
}

float64 ExTextField::textWidth() const {
    return std::max(1., area.w - 12.);
}

// Only derived layout data changes here. Publish a complete layout after shaping succeeds.
const ExTextField::Layout* ExTextField::layoutText(ExglCtx::Context* gc, float64 width) const {
    auto* const gff = gc ? gc->font : fontFace();
    if (!gff) return nullptr;
    const float64 size = gc ? gc->fontSize : fontPx();
    const uint64 revision = exTextFontRevision();
    const float64 w = std::max(1., width - 3.);
    const float64 h = std::max(1., area.h - (multiline ? 8. : 0.));
    if (cached && cached->face == gff && cached->size == size && cached->revision == revision &&
        cached->box.w == w && cached->box.h == h) return cached.get();

    auto next = std::make_shared<Layout>();
    next->face = gff;
    next->size = size;
    next->revision = revision;
    next->box.set(0., 0., w, h);
    std::string composed;
    std::string_view shown = text.empty() ? placeholder : text;
    if (!preedit.empty()) {
        const size_t start = std::min(selectionAnchor, caret);
        composed = text;
        composed.replace(start, std::max(selectionAnchor, caret) - start, preedit);
        shown = composed;
    }
    const bool ok = gc ? next->shape(gc, shown, multiline) : next->measure(shown, multiline);
    if (!ok) return nullptr;
    cached = std::move(next);
    return cached.get();
}

ExglRect ExTextField::displayCaret(const Layout& layout) const noexcept {
    // Inserting preedit may join graphemes across either edge. At its end,
    // use the same following boundary as replaceSelection() after commit.
    const size_t byte = preedit.empty() ? caret : std::min(selectionAnchor, caret) + preeditCursor;
    const bool trailing = preedit.empty() ? caretTrailing : preeditCursor == preedit.size();
    ExglRect cursor;
    if (layout.block.lineCount()) {
        cursor = layout.block.caretRect({byte, trailing});
        if (text.empty() && preedit.empty()) cursor.x = 0.;
        if (multiline) {
            cursor.h = std::min(cursor.h, layout.box.h);
            return cursor;
        }
    } else {
        cursor.x = trailing ? layout.line.xAfter(byte) : layout.line.xAt(byte);
    }
    return ExglRect(cursor.x, 5., 1., std::max(1., layout.box.h - 10.));
}

ExglPoint ExTextField::scrollOffset(const Layout& layout, const ExglRect& cursor) const noexcept {
    if (!focused) return ExglPoint(0.);
    const auto& box = layout.box;
    const float64 width = layout.block.lineCount() ? layout.block.width() : layout.line.width();
    const float64 left = std::min(scroll.x, std::max(0., width - box.w));
    const float64 x = std::max(cursor.x - box.w, std::min(left, cursor.x));
    if (!multiline) return ExglPoint(x, 0.);
    const float64 top = std::min(scroll.y, std::max(0., layout.block.height() - box.h));
    const float64 y = std::max(cursor.y + cursor.h - box.h, std::min(top, cursor.y));
    return ExglPoint(x, y);
}

void ExTextField::updateScroll() {
    const auto* layout = focused && area.w > 0 ? layoutText(nullptr, textWidth()) : nullptr;
    scroll = layout ? scrollOffset(*layout, displayCaret(*layout)) : ExglPoint(0.);
}

ExRect ExTextField::textCursorRect() const {
    const auto rect = getRect();
    const auto* layout = layoutText(nullptr, textWidth());
    if (!layout) return ExRect(rect.x + 6, rect.y + 5, 1, std::max(1, area.h - 10));
    const auto cursor = displayCaret(*layout);
    const auto offset = scrollOffset(*layout, cursor);
    return ExRect(rect.x + 6 + static_cast<int32>(std::round(cursor.x - offset.x)),
                  rect.y + (multiline ? 4 : 0) + static_cast<int32>(std::round(cursor.y - offset.y)),
                  1, std::max(1, static_cast<int32>(std::round(cursor.h))));
}

void ExTextField::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    paintFrame(gl, rc);
    const ExglCtx::Rect in(rc.x + 6., rc.y, textWidth(), rc.h);
    paintText(gl, in, textColor(), ExTheme::get().textDim);
}

void ExTextField::paintText(ExglCtx& gl, const ExglCtx::Rect& in, uint32 color, uint32 hintColor) const {
    auto* const gff = fontFace();
    if (!gff) return;
    gl.set_font(gff, fontPx());
    auto* const gc = &gl;
    const auto* layout = layoutText(gc, in.w);
    if (!layout) return;
    const auto cursor = displayCaret(*layout);
    const auto offset = scrollOffset(*layout, cursor);
    const auto& block = layout->block;
    const ExglRect box(in.x, in.y + (multiline ? 4. : 0.), in.w, layout->box.h);
    ExglClip clip(gc, box);
    const float64 x = box.x - offset.x;
    const float64 y = box.y - offset.y;
    const auto accent = toColor(ExTheme::get().accent);
    const auto mark = [&](size_t first, size_t last, bool underline) {
        const auto decorate = [&](const ExglRect& span) {
            if (underline) {
                gl.fill_rect_rgba(x + span.x, y + span.y + span.h - 2., span.w, 1.5, accent);
            } else {
                gl.fill_rect_rgba(x + span.x, y + span.y, span.w, span.h,
                                  ExglColor(accent.r, accent.g, accent.b, .45));
            }
        };
        if (block.lineCount()) {
            // Select All can cover thousands of rows outside the viewport.
            if (block.height() > box.h) {
                const auto& top = block.line(block.lineAt(block.hitTest(0., offset.y)));
                const auto& bottom = block.line(block.lineAt(block.hitTest(0., offset.y + box.h)));
                first = std::max(first, top.start);
                last = std::min(last, bottom.next);
                if (first >= last) return;
            }
            for (const auto& span : block.selectionRects(first, last)) decorate(span);
        } else {
            const float64 left = layout->line.xAt(first);
            decorate(ExglRect(left, 3., layout->line.xAfter(last) - left, std::max(1., box.h - 6.)));
        }
    };
    const size_t first = std::min(selectionAnchor, caret);
    if (focused && preedit.empty() && caret != selectionAnchor)
        mark(first, std::max(selectionAnchor, caret), false);
    const auto ink = toColor(text.empty() && preedit.empty() ? hintColor : color);
    gl.set_source_rgba(ink.r, ink.g, ink.b, ink.a);
    if (block.lineCount()) {
        block.draw(gc, x, y);
    } else {
        const auto pt = layout->line.align(gc, box, ExglText::Left | ExglText::VCenter);
        layout->line.draw(gc, x, pt.y);
    }
    if (focused) {
        if (!preedit.empty()) mark(first, first + preedit.size(), true);
        gl.fill_rect_rgba(std::round(x + cursor.x), std::round(y + cursor.y), 1.5, cursor.h, accent);
    }
    clip.restore();
}

bool ExTextField::clipboard(char32_t command) {
    auto* win = getWindow();
    if (!win || !preedit.empty()) return false;
    if (command == U'v') {
        const auto life = lifetime();
        return ExClipboard::readText(*win, [this, life, saved = text, pos = caret, anchor = selectionAnchor]
                                    (const std::string& value) {
            if (!life.expired() && getWindow() && getWindow()->getFocused() == this && preedit.empty() &&
                text == saved && caret == pos && selectionAnchor == anchor) insert(value);
        });
    }
    if (command != U'c' && command != U'x') return false;
    const auto from = std::min(selectionAnchor, caret);
    const auto count = std::max(selectionAnchor, caret) - from;
    if (count && ExClipboard::writeText(*win, text.substr(from, count)) && command == U'x') replaceSelection({});
    return true;
}
