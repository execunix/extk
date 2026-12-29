/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extextfield_h__
#define __extextfield_h__

#include "exbasic.h"
#include "extextinput.h"
#include <string_view>

class ExTextLayout;

// Single-line UTF-8 editor. Use insert() for composed text and onKeyDown() for
// editing keys. Enter or losing focus commits the value, Escape restores it.
class ExTextField : public ExBasic, public ExTextInputTarget {
public:
    ExTextField() noexcept;

    void setValue(const std::string& v); // text and the value to revert to
    void setText(const std::string& v) { setValue(v); }
    const std::string& getText() const noexcept { return text; }
    void setPlaceholder(const std::string& v) { placeholder = v; changed(); }
    const std::string& getPlaceholder() const noexcept { return placeholder; }
    bool isFocused() const noexcept { return focused; }
    void setFocused(bool on);
    bool acceptsHostInput() const override { return true; }
    bool textInput(const ExTextInput& input) override;
    ExRect textCursorRect() const override;

    void insert(const std::string& s);
    void backspace();
    void erase();
    void moveCaret(int dir, bool extend = false); // -1 left, +1 right, one grapheme
    void home(bool extend = false);
    void end(bool extend = false);
    void selectAll();
    uint32 onKeyDown(uint32 key, bool extend = false);
    bool commit(); // validate changed text, emit Change on success or revert on rejection
    void revert();
    std::function<bool(const std::string&)> onCommit;

    EX_DECLARE_CLASS(ExTextField);

protected:
    void paint(Exgl& cr, const Exgl::Rect& rc) override;
    virtual float64 textWidth() const;
    void paintText(Exgl& cr, const Exgl::Rect& in, uint32 color, uint32 hintColor) const;
    uint32 onInput(ExCbInfo* cbinfo) override;

private:
    void setCaret(size_t pos, bool extend);
    void updateScroll();
    void replaceSelection(std::string_view replacement);
    bool layoutText(Exgl::Context* cr, ExTextLayout& line) const;
    size_t displayCaret() const noexcept;
    float64 scrollOffset(const ExTextLayout& line, float64 width) const noexcept;
    std::string text;
    std::string original;
    std::string placeholder;
    std::string preedit;
    size_t preeditCursor = 0;
    size_t caret = 0;
    size_t selectionAnchor = 0;
    float64 scroll = 0.;
    bool focusPress = false;
    bool focused = false;
    bool committing = false;
};

#endif//__extextfield_h__
