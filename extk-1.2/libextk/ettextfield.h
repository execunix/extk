/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __ettextfield_h__
#define __ettextfield_h__

#include "etwidget.h"
#include "ettextinput.h"
#include <string_view>

class EtTextLayout;

// Single-line UTF-8 editor. Use insert() for composed text and onKeyDown() for
// editing keys. Enter or losing focus commits the value, Escape restores it.
class EtTextField : public EtWidget, public EtTextInputTarget {
public:
    EtTextField() noexcept;

    void setValue(const std::string& v); // text and the value to revert to
    void setText(const std::string& v) { setValue(v); }
    const std::string& getText() const noexcept { return text; }
    void setPlaceholder(const std::string& v) { placeholder = v; changed(); }
    const std::string& getPlaceholder() const noexcept { return placeholder; }
    bool isFocused() const noexcept { return focused; }
    void setFocused(bool on);
    bool acceptsHostInput() const override { return true; }
    bool textInput(const EtTextInput& input) override;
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

    ET_DECLARE_CLASS(EtTextField);

protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    void paintText(ExCairo& cr, const ExCairo::Rect& in, uint32 color, uint32 hintColor) const;
    uint32 onInput(ExCbInfo* cbinfo) override;

private:
    void setCaret(size_t pos, bool extend);
    void replaceSelection(std::string_view replacement);
    bool layoutText(cr_t* cr, EtTextLayout& line) const;
    size_t displayCaret() const noexcept;
    float64 scrollOffset(const EtTextLayout& line, float64 width) const noexcept;
    std::string text;
    std::string original;
    std::string placeholder;
    std::string preedit;
    size_t preeditCursor = 0;
    size_t caret = 0;
    size_t selectionAnchor = 0;
    mutable float64 paintedOffset = 0.;
    mutable float64 textInsets = 12.; // derived fields may reserve space for a swatch
    bool focused = false;
    bool committing = false;
};

#endif//__ettextfield_h__
