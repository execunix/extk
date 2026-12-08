/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exuiwidget_h__
#define __exuiwidget_h__

#include "exuicore.h"

#include <functional>

enum ExUiHAlign : int32 { ExUiAlignLeft = 0, ExUiAlignCenter, ExUiAlignRight };
enum ExUiVAlign : int32 { ExUiAlignTop = 0, ExUiAlignMiddle, ExUiAlignBottom };
enum ExUiFit : int32 { ExUiFitNone = 0, ExUiFitStretch, ExUiFitContain, ExUiFitCenter };

// ExUiWidget - base of the standard widgets.
//
// A widget is an ExWidget with reflected properties (see uiClass()), a paint() method that
// draws through ExCairo, and named events. Setters repaint the widget; geometry setters
// rebuild the layout through ExRender.
//
class ExUiWidget : public ExWidget {
public:
    typedef std::function<void(ExUiWidget& sender, int32 value)> Handler;
    typedef std::function<void(ExUiWidget& sender, ExUiEvent ev, int32 value)> Hook;

    static const ExUiClass klass;
    static Hook globalHook;    // observes every emitted event (builder preview, logging)
    static bool debugOutline;  // draw widget bounds (builder preview)

    explicit ExUiWidget() noexcept;
    virtual ~ExUiWidget() noexcept;

    virtual const ExUiClass* uiClass() const { return &klass; }

    // reflection
    bool setProp(const char* name, const std::string& text, std::string& err);
    bool getProp(const char* name, std::string& out) const;

    // identity and geometry
    const std::string& getId() const { return id; }
    void setId(const std::string& v) { id = v; setName(v.c_str()); }
    int32 getX() const { return area.x; }
    int32 getY() const { return area.y; }
    int32 getW() const { return area.w; }
    int32 getH() const { return area.h; }
    void setX(int32 v) { setGeometry(v, area.y, area.w, area.h); }
    void setY(int32 v) { setGeometry(area.x, v, area.w, area.h); }
    void setW(int32 v) { setGeometry(area.x, area.y, v, area.h); }
    void setH(int32 v) { setGeometry(area.x, area.y, area.w, v); }
    void setGeometry(int32 x, int32 y, int32 w, int32 h);

    // common appearance
    bool getVisible() const { return isFlagVisible(); }
    void setVisible(bool show) override;
    bool getEnabled() const { return enabled; }
    void setEnabled(bool v);
    uint32 getBg() const { return bg; }
    void setBg(uint32 v) { bg = v; changed(); }
    uint32 getFg() const { return fg; }
    void setFg(uint32 v) { fg = v; changed(); }
    uint32 getBorderColor() const { return borderColor; }
    void setBorderColor(uint32 v) { borderColor = v; changed(); }
    int32 getBorderWidth() const { return borderWidth; }
    void setBorderWidth(int32 v) { borderWidth = v; changed(); }
    int32 getRadius() const { return radius; }
    void setRadius(int32 v) { radius = v; changed(); }
    const std::string& getFont() const { return font; }
    void setFont(const std::string& v) { font = v; changed(); }
    int32 getFontSize() const { return fontSize; }
    void setFontSize(int32 v) { fontSize = v; changed(); }

    // events
    void on(ExUiEvent ev, Handler h) { handlers[static_cast<int>(ev)] = std::move(h); }
    const std::string& getHandlerName(ExUiEvent ev) const { return handlerNames[static_cast<int>(ev)]; }
    void setHandlerName(ExUiEvent ev, const std::string& n) { handlerNames[static_cast<int>(ev)] = n; }
    void emit(ExUiEvent ev, int32 value);

    // tree helpers
    ExUiWidget* findById(const std::string& wid);

protected:
    void uiInit(ExWidget* parent); // attach, install draw function and input listener
    void changed();                // repaint after a property change
    void updateOpaque();

    virtual void paint(ExCairo& cr, const ExCairo::Rect& rc);
    virtual uint32 onInput(ExCbInfo* cbinfo);

    // paint helpers
    static ExCairo::Color toColor(uint32 argb);
    uint32 textColor() const;
    cr_font_face_t* fontFace() const;
    float64 fontPx() const;
    void pathRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad) const;
    void fillRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad, uint32 argb) const;
    void strokeRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad, float64 lw, uint32 argb) const;
    void paintFrame(ExCairo& cr, const ExCairo::Rect& rc);
    void drawText(ExCairo& cr, const std::string& text, const ExCairo::Rect& rc,
                  ExUiHAlign ha, ExUiVAlign va, uint32 argb, float64 px = 0.); // px 0: fontPx()
    int32 localX(const ExCbInfo* cbinfo) const;
    int32 localY(const ExCbInfo* cbinfo) const;
    void captureBegin();
    void captureEnd();

    std::string id;
    uint32 bg;
    uint32 fg;
    uint32 borderColor;
    int32  borderWidth;
    int32  radius;
    std::string font;
    int32  fontSize;
    bool   enabled;
    Handler handlers[static_cast<int>(ExUiEvent::Max)];
    std::string handlerNames[static_cast<int>(ExUiEvent::Max)];

private:
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onActivate(ExUiWidget* w, ExCbInfo* cbinfo);

public:
    Ex_DECLARE_TYPEINFO(ExUiWidget, ExWidget);
};

#define EXUI_DECLARE_CLASS(Cls)                                         \
    static const ExUiClass klass;                                       \
    const ExUiClass* uiClass() const override { return &klass; }        \
    static Cls* create(ExWidget* parent);                               \
    Ex_DECLARE_TYPEINFO(Cls, ExUiWidget)

// Panel - a container with an optional background and border.
//
class ExUiPanel : public ExUiWidget {
public:
    EXUI_DECLARE_CLASS(ExUiPanel);
};

// Screen - the root container of a UI document.
//
class ExUiScreen : public ExUiWidget {
public:
    const std::string& getTitle() const { return title; }
    void setTitle(const std::string& v) { title = v; }
    EXUI_DECLARE_CLASS(ExUiScreen);
protected:
    std::string title;
};

// Label - static text.
//
class ExUiLabel : public ExUiWidget {
public:
    ExUiLabel() noexcept : align(ExUiAlignLeft), valign(ExUiAlignMiddle) {}
    const std::string& getText() const { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    int32 getAlign() const { return align; }
    void setAlign(int32 v) { align = v; changed(); }
    int32 getVAlign() const { return valign; }
    void setVAlign(int32 v) { valign = v; changed(); }
    EXUI_DECLARE_CLASS(ExUiLabel);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    std::string text;
    int32 align;
    int32 valign;
};

// Button - emits Press, Release and Click.
//
class ExUiButton : public ExUiWidget {
public:
    ExUiButton() noexcept;
    const std::string& getText() const { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    EXUI_DECLARE_CLASS(ExUiButton);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    std::string text;
};

// Image - draws an <Image> resource.
//
class ExUiImage : public ExUiWidget {
public:
    ExUiImage() noexcept : fit(ExUiFitContain) {}
    const std::string& getSrc() const { return src; }
    void setSrc(const std::string& v) { src = v; changed(); }
    int32 getFit() const { return fit; }
    void setFit(int32 v) { fit = v; changed(); }
    EXUI_DECLARE_CLASS(ExUiImage);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    std::string src;
    int32 fit;
};

// CheckBox - a box with a label; Change carries the new state (0/1).
//
class ExUiCheckBox : public ExUiWidget {
public:
    ExUiCheckBox() noexcept;
    const std::string& getText() const { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    bool getChecked() const { return checked; }
    void setChecked(bool v) { checked = v; changed(); }
    EXUI_DECLARE_CLASS(ExUiCheckBox);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    std::string text;
    bool checked;
};

// Switch - an on/off toggle; Change carries the new state (0/1).
//
class ExUiSwitch : public ExUiWidget {
public:
    ExUiSwitch() noexcept;
    bool getChecked() const { return checked; }
    void setChecked(bool v) { checked = v; changed(); }
    EXUI_DECLARE_CLASS(ExUiSwitch);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    bool checked;
};

// Slider - horizontal value selector; Change carries the new value.
//
class ExUiSlider : public ExUiWidget {
public:
    ExUiSlider() noexcept;
    int32 getMin() const { return minv; }
    void setMin(int32 v) { minv = v; changed(); }
    int32 getMax() const { return maxv; }
    void setMax(int32 v) { maxv = v; changed(); }
    int32 getValue() const { return value; }
    void setValue(int32 v);
    EXUI_DECLARE_CLASS(ExUiSlider);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    void trackTo(int32 x);
    int32 minv;
    int32 maxv;
    int32 value;
};

// ProgressBar - read-only bar.
//
class ExUiProgressBar : public ExUiWidget {
public:
    ExUiProgressBar() noexcept : minv(0), maxv(100), value(0) {}
    int32 getMin() const { return minv; }
    void setMin(int32 v) { minv = v; changed(); }
    int32 getMax() const { return maxv; }
    void setMax(int32 v) { maxv = v; changed(); }
    int32 getValue() const { return value; }
    void setValue(int32 v) { value = v; changed(); }
    EXUI_DECLARE_CLASS(ExUiProgressBar);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    int32 minv;
    int32 maxv;
    int32 value;
};

// RadioButton - one choice of a group. Checking one clears the others that share the same
// parent and group name. Change carries 1 for the button that became checked.
//
class ExUiRadioButton : public ExUiWidget {
public:
    ExUiRadioButton() noexcept;
    const std::string& getText() const { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    bool getChecked() const { return checked; }
    void setChecked(bool v);
    const std::string& getGroup() const { return group; }
    void setGroup(const std::string& v);
    ExUiRadioButton* getCheckedInGroup(); // this or a sibling of the same group, or nullptr
    EXUI_DECLARE_CLASS(ExUiRadioButton);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    void clearOthers();
    std::string text;
    std::string group;
    bool checked;
};

// SpinBox - a number with -/+ buttons; holding a button repeats. Change carries the new value.
//
class ExUiSpinBox : public ExUiWidget {
public:
    ExUiSpinBox() noexcept;
    int32 getMin() const { return minv; }
    void setMin(int32 v) { minv = v; changed(); }
    int32 getMax() const { return maxv; }
    void setMax(int32 v) { maxv = v; changed(); }
    int32 getStep() const { return step; }
    void setStep(int32 v) { step = v; }
    int32 getValue() const { return value; }
    void setValue(int32 v) { value = v; changed(); }
    const std::string& getSuffix() const { return suffix; }
    void setSuffix(const std::string& v) { suffix = v; changed(); }
    bool stepBy(int32 dir); // -1 or +1; clamps to [min, max], emits Change; false if unchanged
    EXUI_DECLARE_CLASS(ExUiSpinBox);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    int32 partAt(int32 x) const; // -1 minus, +1 plus, 0 value area
    int32 minv;
    int32 maxv;
    int32 step;
    int32 value;
    int32 pressed; // part being held
    std::string suffix;
};

// ListBox - a scrollable list of text rows. Drag scrolls; a tap selects.
// Click carries the tapped index (also when it was already selected); Change carries the
// index when the selection changed.
//
class ExUiListBox : public ExUiWidget {
public:
    ExUiListBox() noexcept;
    const std::string& getItems() const { return items; }
    void setItems(const std::string& v);
    int32 getSelected() const { return selected; }
    void setSelected(int32 v);
    int32 getItemHeight() const { return itemHeight; }
    void setItemHeight(int32 v) { itemHeight = v; changed(); }
    int32 getItemCount() const { return static_cast<int32>(list.size()); }
    std::string getItem(int32 index) const;
    std::string getSelectedText() const { return getItem(selected); }
    void scrollTo(int32 y);     // content offset in pixels, clamped
    int32 getScroll() const { return scroll; }
    void ensureVisible(int32 index);
    EXUI_DECLARE_CLASS(ExUiListBox);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    int32 rowHeight() const;
    int32 maxScroll() const;
    std::string items;
    std::vector<std::string> list;
    int32 selected;
    int32 itemHeight;
    int32 scroll;
    int32 pressY;
    int32 pressScroll;
    bool  dragging;
};

class ExUiComboPopup;

// ComboBox - shows the selected item; a tap opens a drop-down list above the other widgets.
// Change carries the new index.
//
class ExUiComboBox : public ExUiWidget {
public:
    ExUiComboBox() noexcept;
    const std::string& getItems() const { return items; }
    void setItems(const std::string& v);
    int32 getSelected() const { return selected; }
    void setSelected(int32 v) { selected = v; changed(); }
    const std::string& getPlaceholder() const { return placeholder; }
    void setPlaceholder(const std::string& v) { placeholder = v; changed(); }
    int32 getMaxVisible() const { return maxVisible; }
    void setMaxVisible(int32 v) { maxVisible = v; }
    int32 getItemCount() const { return static_cast<int32>(list.size()); }
    std::string getItem(int32 index) const;
    std::string getSelectedText() const { return getItem(selected); }
    bool isOpen() const { return popup != nullptr; }
    void open();
    void close();
    EXUI_DECLARE_CLASS(ExUiComboBox);
protected:
    friend class ExUiComboPopup;
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    void choose(int32 index);
    uint32 onDestroyed(ExUiComboBox* w, ExCbInfo* cbinfo);
    std::string items;
    std::vector<std::string> list;
    std::string placeholder;
    int32 selected;
    int32 maxVisible;
    ExUiComboPopup* popup;
};

// Internal: the full-screen layer that ExUiComboBox::open() puts on top of the screen.
// A tap outside the list closes it. Not registered: it never appears in a document.
//
class ExUiComboPopup : public ExUiWidget {
public:
    explicit ExUiComboPopup(ExUiComboBox* owner) noexcept;
    static ExUiComboPopup* create(ExUiComboBox* owner, ExUiWidget* root, int32 x, int32 y);
    ExUiListBox* getList() const { return list; }
    Ex_DECLARE_TYPEINFO(ExUiComboPopup, ExUiWidget);
protected:
    friend class ExUiComboBox;
    uint32 onInput(ExCbInfo* cbinfo) override;
    uint32 onDestroyed(ExUiComboPopup* w, ExCbInfo* cbinfo);
    ExUiComboBox* owner;
    ExUiListBox* list;
};

// TabBar - a row of equal-width tabs (segmented control). Change carries the new index.
//
class ExUiTabBar : public ExUiWidget {
public:
    ExUiTabBar() noexcept;
    const std::string& getItems() const { return items; }
    void setItems(const std::string& v);
    int32 getSelected() const { return selected; }
    void setSelected(int32 v) { selected = v; changed(); }
    int32 getItemCount() const { return static_cast<int32>(list.size()); }
    std::string getItem(int32 index) const;
    EXUI_DECLARE_CLASS(ExUiTabBar);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    int32 tabAt(int32 x) const;
    std::string items;
    std::vector<std::string> list;
    int32 selected;
};

// Gauge - read-only 270 degree arc with the value in the center.
//
class ExUiGauge : public ExUiWidget {
public:
    ExUiGauge() noexcept : minv(0), maxv(100), value(0), thickness(0) {}
    int32 getMin() const { return minv; }
    void setMin(int32 v) { minv = v; changed(); }
    int32 getMax() const { return maxv; }
    void setMax(int32 v) { maxv = v; changed(); }
    int32 getValue() const { return value; }
    void setValue(int32 v) { value = v; changed(); }
    int32 getThickness() const { return thickness; }
    void setThickness(int32 v) { thickness = v; changed(); }
    const std::string& getSuffix() const { return suffix; }
    void setSuffix(const std::string& v) { suffix = v; changed(); }
    EXUI_DECLARE_CLASS(ExUiGauge);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    int32 minv;
    int32 maxv;
    int32 value;
    int32 thickness;
    std::string suffix;
};

#endif//__exuiwidget_h__
