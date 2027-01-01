/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extextfield_h__
#define __extextfield_h__

#include "exbasic.h"
#include "extextinput.h"
#include <memory>
#include <string_view>

// UTF-8 editor. Enter commits a single line or inserts LF in multiline mode.
// Losing focus commits the value. Escape restores it.
class ExTextField : public ExBasic, public ExTextInputTarget {
public:
    ExTextField() noexcept;

    void setText(const std::string& v); // text and the value to revert to
    const std::string& getText() const noexcept { return text; }
    void setPlaceholder(const std::string& v) { placeholder = v; cached.reset(); changed(); }
    const std::string& getPlaceholder() const noexcept { return placeholder; }
    bool isMultiline() const noexcept { return multiline; }
    void setMultiline(bool on);
    bool isFocused() const noexcept { return focused; }
    void setFocused(bool on);
    bool acceptsHostInput() const override { return true; }
    bool textInput(const ExTextInput& input) override;
    ExRect textCursorRect() const override;

    void insert(const std::string& s);
    void backspace();
    void erase();
    void moveCaret(int dir, bool extend = false); // -1 left, +1 right in visual order
    void home(bool extend = false);
    void end(bool extend = false);
    void selectAll();
    bool clipboard(char32_t command);
    uint32 onKeyDown(uint32 key, bool extend = false);
    bool commit(); // validate changed text, emit Change on success or revert on rejection
    void revert();
    std::function<bool(const std::string&)> onCommit;

    EX_DECLARE_CLASS(ExTextField);

protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    virtual float64 textWidth() const;
    void paintText(ExglCtx& gl, const ExglCtx::Rect& in, uint32 color, uint32 hintColor) const;
    uint32 onInput(ExCbInfo* cbinfo) override;

private:
    struct Layout;
    void setCaret(size_t pos, bool extend, bool trailing = false);
    void moveLine(uint32 key, bool extend);
    void updateScroll();
    void replaceSelection(std::string_view replacement);
    const Layout* layoutText(ExglCtx::Context* gc, float64 width) const;
    ExglRect displayCaret(const Layout& layout) const noexcept;
    ExglPoint scrollOffset(const Layout& layout, const ExglRect& cursor) const noexcept;
    mutable std::shared_ptr<const Layout> cached;
    std::string text;
    std::string original;
    std::string placeholder;
    std::string preedit;
    size_t preeditCursor = 0;
    size_t caret = 0;
    size_t selectionAnchor = 0;
    ExglPoint scroll{0., 0.};
    float64 preferredX = -1.;
    bool multiline = false;
    bool caretTrailing = false;
    bool anchorTrailing = false;
    bool focusPress = false;
    bool focused = false;
    bool committing = false;
};

#endif//__extextfield_h__
