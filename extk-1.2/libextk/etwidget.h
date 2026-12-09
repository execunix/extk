/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etwidget_h__
#define __etwidget_h__

#include "etcore.h"

#include <functional>

enum EtHAlign : int32 { EtAlignLeft = 0, EtAlignCenter, EtAlignRight };
enum EtVAlign : int32 { EtAlignTop = 0, EtAlignMiddle, EtAlignBottom };
enum EtFit : int32 { EtFitNone = 0, EtFitStretch, EtFitContain, EtFitCenter };
// Parent edges to preserve when the parent container changes size.
enum EtAnchor : uint32 {
    EtAnchorNone   = 0U,
    EtAnchorLeft   = 1U << 0,
    EtAnchorRight  = 1U << 1,
    EtAnchorTop    = 1U << 2,
    EtAnchorBottom = 1U << 3,
};

// EtWidget - base of the standard widgets.
//
// A widget is an ExWidget with reflected properties (see uiClass()), a paint() method that
// draws through ExCairo, and named events. Setters repaint the widget; geometry setters
// rebuild the layout through ExRender.
//
class EtWidget : public ExWidget {
public:
    typedef std::function<void(EtWidget& sender, int32 value)> Handler;
    typedef std::function<void(EtWidget& sender, EtEvent ev, int32 value)> Hook;

    static const EtClass klass;
    static Hook globalHook;    // observes every emitted event (builder preview, logging)
    static bool debugOutline;  // draw widget bounds (builder preview)

    explicit EtWidget() noexcept;
    virtual ~EtWidget() noexcept;

    virtual const EtClass* uiClass() const { return &klass; }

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
    uint32 getAnchor() const { return anchor; }
    void setAnchor(uint32 v);
    void setX(int32 v) { setGeometry(v, area.y, area.w, area.h); }
    void setY(int32 v) { setGeometry(area.x, v, area.w, area.h); }
    void setW(int32 v) { setGeometry(area.x, area.y, v, area.h); }
    void setH(int32 v) { setGeometry(area.x, area.y, area.w, v); }
    virtual void setGeometry(int32 x, int32 y, int32 w, int32 h);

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
    void on(EtEvent ev, Handler h) { handlers[static_cast<int>(ev)] = std::move(h); }
    const std::string& getHandlerName(EtEvent ev) const { return handlerNames[static_cast<int>(ev)]; }
    void setHandlerName(EtEvent ev, const std::string& n) { handlerNames[static_cast<int>(ev)] = n; }
    void emit(EtEvent ev, int32 value);

    // tree helpers
    EtWidget* findById(const std::string& wid);

protected:
    void uiInit(ExWidget* parent); // attach, install draw function and input listener
    void changed();                // repaint after a property change
    void updateOpaque();

    virtual void paint(ExCairo& cr, const ExCairo::Rect& rc);
    virtual uint32 onInput(ExCbInfo* cbinfo);

    // paint helpers
    static ExCairo::Color toColor(uint32 argb);
    uint32 textColor() const;
    const EtRes& resources() const;
    bool hasIsolatedResources() const { return static_cast<bool>(resourceScope); }
    cr_font_face_t* fontFace() const;
    float64 fontPx() const;
    void pathRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad) const;
    void fillRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad, uint32 argb) const;
    void strokeRoundRect(cr_t* cr, const ExCairo::Rect& r, float64 rad, float64 lw, uint32 argb) const;
    void paintFrame(ExCairo& cr, const ExCairo::Rect& rc);
    void drawText(ExCairo& cr, const std::string& text, const ExCairo::Rect& rc,
                  EtHAlign ha, EtVAlign va, uint32 argb, float64 px = 0.); // px 0: fontPx()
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
    uint32 anchor;
    int64  anchorLeft;
    int64  anchorRight;
    int64  anchorTop;
    int64  anchorBottom;
    ExRect anchorArea;
    const ExWidget* anchorParent;
    bool   applyingAnchor;
    bool   enabled;
    Handler handlers[static_cast<int>(EtEvent::Max)];
    std::string handlerNames[static_cast<int>(EtEvent::Max)];

private:
    std::shared_ptr<EtRes> resourceScope;
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onActivate(EtWidget* w, ExCbInfo* cbinfo);
    void syncAnchorMargins(int32 parentW, int32 parentH, bool force = false);
    void setGeometryFromAnchor(int32 x, int32 y, int32 w, int32 h);
    void applyAnchorLayout(int32 oldParentW, int32 oldParentH, int32 parentW, int32 parentH);
    friend class EtContainer;
    friend class EtDoc;

public:
    Ex_DECLARE_TYPEINFO(EtWidget, ExWidget);
};

#define ET_DECLARE_CLASS_BASE(Cls, Base)                              \
    static const EtClass klass;                                       \
    const EtClass* uiClass() const override { return &klass; }        \
    static Cls* create(ExWidget* parent);                               \
    Ex_DECLARE_TYPEINFO(Cls, Base)

#define ET_DECLARE_CLASS(Cls) ET_DECLARE_CLASS_BASE(Cls, EtWidget)
#define ET_DECLARE_CONTAINER_CLASS(Cls) ET_DECLARE_CLASS_BASE(Cls, EtContainer)

// EtContainer - common base for widgets that own child widgets. It applies the
// edge-anchor rules whenever its own geometry changes.
//
class EtContainer : public EtWidget {
public:
    static const EtClass klass;
    const EtClass* uiClass() const override { return &klass; }
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    Ex_DECLARE_TYPEINFO(EtContainer, EtWidget);
};

// Panel - a container with an optional background and border.
//
class EtPanel : public EtContainer {
public:
    ET_DECLARE_CONTAINER_CLASS(EtPanel);
};

// Group - a lightweight, generic container for organizing child widgets.
//
class EtGroup : public EtContainer {
public:
    ET_DECLARE_CONTAINER_CLASS(EtGroup);
};

// Screen - the root container of a UI document.
//
class EtScreen : public EtContainer {
public:
    const std::string& getTitle() const { return title; }
    void setTitle(const std::string& v) { title = v; }
    ET_DECLARE_CONTAINER_CLASS(EtScreen);
protected:
    std::string title;
};

// Label - static text.
//
class EtLabel : public EtWidget {
public:
    EtLabel() noexcept : align(EtAlignLeft), valign(EtAlignMiddle) {}
    const std::string& getText() const { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    int32 getAlign() const { return align; }
    void setAlign(int32 v) { align = v; changed(); }
    int32 getVAlign() const { return valign; }
    void setVAlign(int32 v) { valign = v; changed(); }
    ET_DECLARE_CLASS(EtLabel);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    std::string text;
    int32 align;
    int32 valign;
};

// Button - emits Press, Release and Click.
//
class EtButton : public EtWidget {
public:
    EtButton() noexcept;
    const std::string& getText() const { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    ET_DECLARE_CLASS(EtButton);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    std::string text;
};

// Image - draws an <Image> resource.
//
class EtImage : public EtWidget {
public:
    EtImage() noexcept : fit(EtFitContain) {}
    const std::string& getSrc() const { return src; }
    void setSrc(const std::string& v) { src = v; changed(); }
    int32 getFit() const { return fit; }
    void setFit(int32 v) { fit = v; changed(); }
    ET_DECLARE_CLASS(EtImage);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    std::string src;
    int32 fit;
};

// CheckBox - a box with a label; Change carries the new state (0/1).
//
class EtCheckBox : public EtWidget {
public:
    EtCheckBox() noexcept;
    const std::string& getText() const { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    bool getChecked() const { return checked; }
    void setChecked(bool v) { checked = v; changed(); }
    ET_DECLARE_CLASS(EtCheckBox);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    std::string text;
    bool checked;
};

// Switch - an on/off toggle; Change carries the new state (0/1).
//
class EtSwitch : public EtWidget {
public:
    EtSwitch() noexcept;
    bool getChecked() const { return checked; }
    void setChecked(bool v) { checked = v; changed(); }
    ET_DECLARE_CLASS(EtSwitch);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    bool checked;
};

// Slider - horizontal value selector; Change carries the new value.
//
class EtSlider : public EtWidget {
public:
    EtSlider() noexcept;
    int32 getMin() const { return minv; }
    void setMin(int32 v) { minv = v; changed(); }
    int32 getMax() const { return maxv; }
    void setMax(int32 v) { maxv = v; changed(); }
    int32 getValue() const { return value; }
    void setValue(int32 v);
    ET_DECLARE_CLASS(EtSlider);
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
class EtProgressBar : public EtWidget {
public:
    EtProgressBar() noexcept : minv(0), maxv(100), value(0) {}
    int32 getMin() const { return minv; }
    void setMin(int32 v) { minv = v; changed(); }
    int32 getMax() const { return maxv; }
    void setMax(int32 v) { maxv = v; changed(); }
    int32 getValue() const { return value; }
    void setValue(int32 v) { value = v; changed(); }
    ET_DECLARE_CLASS(EtProgressBar);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    int32 minv;
    int32 maxv;
    int32 value;
};

// RadioButton - one choice of a group. Checking one clears the others that share the same
// parent and group name. Change carries 1 for the button that became checked.
//
class EtRadioButton : public EtWidget {
public:
    EtRadioButton() noexcept;
    const std::string& getText() const { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    bool getChecked() const { return checked; }
    void setChecked(bool v);
    const std::string& getGroup() const { return group; }
    void setGroup(const std::string& v);
    EtRadioButton* getCheckedInGroup(); // this or a sibling of the same group, or nullptr
    ET_DECLARE_CLASS(EtRadioButton);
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
class EtSpinBox : public EtWidget {
public:
    EtSpinBox() noexcept;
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
    ET_DECLARE_CLASS(EtSpinBox);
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
class EtListBox : public EtWidget {
public:
    EtListBox() noexcept;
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
    ET_DECLARE_CLASS(EtListBox);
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

class EtComboPopup;

// ComboBox - shows the selected item; a tap opens a drop-down list above the other widgets.
// Change carries the new index.
//
class EtComboBox : public EtWidget {
public:
    EtComboBox() noexcept;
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
    ET_DECLARE_CLASS(EtComboBox);
protected:
    friend class EtComboPopup;
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    void choose(int32 index);
    uint32 onDestroyed(EtComboBox* w, ExCbInfo* cbinfo);
    std::string items;
    std::vector<std::string> list;
    std::string placeholder;
    int32 selected;
    int32 maxVisible;
    EtComboPopup* popup;
};

// Internal: the full-screen layer that EtComboBox::open() puts on top of the screen.
// A tap outside the list closes it. Not registered: it never appears in a document.
//
class EtComboPopup : public EtWidget {
public:
    explicit EtComboPopup(EtComboBox* owner) noexcept;
    static EtComboPopup* create(EtComboBox* owner, EtWidget* root, int32 x, int32 y);
    EtListBox* getList() const { return list; }
    Ex_DECLARE_TYPEINFO(EtComboPopup, EtWidget);
protected:
    friend class EtComboBox;
    uint32 onInput(ExCbInfo* cbinfo) override;
    uint32 onDestroyed(EtComboPopup* w, ExCbInfo* cbinfo);
    EtComboBox* owner;
    EtListBox* list;
};

// TabBar - a row of equal-width tabs (segmented control). Change carries the new index.
//
class EtTabBar : public EtWidget {
public:
    EtTabBar() noexcept;
    const std::string& getItems() const { return items; }
    void setItems(const std::string& v);
    int32 getSelected() const { return selected; }
    void setSelected(int32 v) { selected = v; changed(); }
    int32 getItemCount() const { return static_cast<int32>(list.size()); }
    std::string getItem(int32 index) const;
    ET_DECLARE_CLASS(EtTabBar);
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
class EtGauge : public EtWidget {
public:
    EtGauge() noexcept : minv(0), maxv(100), value(0), thickness(0) {}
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
    ET_DECLARE_CLASS(EtGauge);
protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    int32 minv;
    int32 maxv;
    int32 value;
    int32 thickness;
    std::string suffix;
};

#endif//__etwidget_h__
