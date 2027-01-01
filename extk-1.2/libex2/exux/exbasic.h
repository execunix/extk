/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exbasic_h__
#define __exbasic_h__

#include "excore.h"
#include "extextlayout.h"

#include <functional>
#include <memory>
#include <string_view>
#include <utility>

enum ExHAlign : int32 { ExAlignLeft = 0, ExAlignCenter, ExAlignRight };
enum ExVAlign : int32 { ExAlignTop = 0, ExAlignMiddle, ExAlignBottom };
enum ExFit : int32 { ExFitNone = 0, ExFitStretch, ExFitContain, ExFitCenter };
// Parent edges to preserve when the parent container changes size.
enum ExAnchor : uint32 {
    ExAnchorNone   = 0U,
    ExAnchorLeft   = 1U << 0,
    ExAnchorRight  = 1U << 1,
    ExAnchorTop    = 1U << 2,
    ExAnchorBottom = 1U << 3,
};

// ExBasic - base of the standard widgets.
//
// A widget is an ExWidget with reflected properties (see uiClass()), a paint() method that
// draws through ExglCtx, and named events. Setters repaint the widget; geometry setters
// rebuild the layout through ExRender.
//
class ExBasic : public ExWidget {
public:
    typedef std::function<void(ExBasic& sender, int32 value)> Handler;
    typedef std::function<void(ExBasic& sender, ExEvent ev, int32 value)> Hook;

    static const ExClass klass;
    static Hook globalHook;    // observes every emitted event (builder preview, logging)
    static bool debugOutline;  // draw widget bounds (builder preview)

    explicit ExBasic() noexcept;
    ~ExBasic() noexcept override;

    virtual const ExClass* uiClass() const { return &klass; }

    // reflection
    bool setProp(const char* name, const std::string& text, std::string& err);
    bool getProp(const char* name, std::string& out) const;

    // identity and geometry
    const std::string& getId() const noexcept { return id; }
    // A failed name update leaves both the widget name and its ID unchanged.
    bool setId(const std::string& v);
    int32 getX() const noexcept { return area.x; }
    int32 getY() const noexcept { return area.y; }
    int32 getW() const noexcept { return area.w; }
    int32 getH() const noexcept { return area.h; }
    uint32 getAnchor() const noexcept { return anchor; }
    void setAnchor(uint32 v);
    void setX(int32 v) { setGeometry(v, area.y, area.w, area.h); }
    void setY(int32 v) { setGeometry(area.x, v, area.w, area.h); }
    void setW(int32 v) { setGeometry(area.x, area.y, v, area.h); }
    void setH(int32 v) { setGeometry(area.x, area.y, area.w, v); }
    virtual void setGeometry(int32 x, int32 y, int32 w, int32 h);

    // common appearance
    bool getVisible() const noexcept { return isFlagVisible(); }
    bool getEnabled() const noexcept { return getFlags(Ex_Ghost | Ex_Blocked) == 0U; }
    void setEnabled(bool v);
    uint32 getBg() const noexcept { return bg; }
    void setBg(uint32 v) { bg = v; changed(); }
    uint32 getFg() const noexcept { return fg; }
    void setFg(uint32 v) { fg = v; textStyleChanged(); }
    uint32 getBorderColor() const noexcept { return borderColor; }
    void setBorderColor(uint32 v) { borderColor = v; changed(); }
    int32 getBorderWidth() const noexcept { return borderWidth; }
    void setBorderWidth(int32 v) { borderWidth = v; changed(); }
    int32 getRadius() const noexcept { return radius; }
    void setRadius(int32 v) { radius = v; changed(); }
    const std::string& getFont() const noexcept { return font; }
    void setFont(const std::string& v) { font = v; textStyleChanged(); }
    int32 getFontSize() const noexcept { return fontSize; }
    void setFontSize(int32 v) { fontSize = v; textStyleChanged(); }

    // events
    void on(ExEvent ev, Handler h) {
        handlers[static_cast<int>(ev)] = h ? std::make_shared<Handler>(std::move(h)) : nullptr;
    }
    const std::string& getHandlerName(ExEvent ev) const noexcept { return handlerNames[static_cast<int>(ev)]; }
    void setHandlerName(ExEvent ev, const std::string& n) { handlerNames[static_cast<int>(ev)] = n; }
    void emit(ExEvent ev, int32 value);

    // tree helpers
    ExBasic* findById(const std::string& wid);
    const ExBasic* findById(const std::string& wid) const;

protected:
    uint32 initBasic(ExWidget* parent, const char* name, const ExRect* rect);
    void uiInit(ExWidget* parent); // attach, install draw function and input listener
    void changed();                // repaint after a property change
    void updateOpaque();
    virtual void textStyleChanged() { changed(); }

    virtual void paint(ExglCtx& gl, const ExglCtx::Rect& rc);
    virtual uint32 onInput(ExCbInfo* cbinfo);

    // paint helpers
    static ExglCtx::Color toColor(uint32 argb) noexcept;
    uint32 textColor() const noexcept;
    const ExRes& resources() const;
    bool hasIsolatedResources() const noexcept { return static_cast<bool>(resourceScope); }
    ExglCtx::FontFace* fontFace() const;
    float64 fontPx() const noexcept;
    void pathRoundRect(ExglCtx* gc, const ExglCtx::Rect& r, float64 rad) const;
    void fillRoundRect(ExglCtx* gc, const ExglCtx::Rect& r, float64 rad, uint32 argb) const;
    void strokeRoundRect(ExglCtx* gc, const ExglCtx::Rect& r, float64 rad, float64 lw, uint32 argb) const;
    void paintFrame(ExglCtx& gl, const ExglCtx::Rect& rc) const;
    void drawText(ExglCtx& gl, std::string_view text, const ExglCtx::Rect& rc,
                  ExHAlign ha, ExVAlign va, uint32 argb, float64 px = 0.) const; // px 0: fontPx()
    int32 localX(const ExCbInfo* cbinfo) const noexcept;
    int32 localY(const ExCbInfo* cbinfo) const noexcept;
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
    std::shared_ptr<Handler> handlers[static_cast<int>(ExEvent::Max)];
    std::string handlerNames[static_cast<int>(ExEvent::Max)];

private:
    static std::shared_ptr<ExRes> inheritedResources(const ExWidget* parent);
    std::shared_ptr<ExRes> resourceScope;
    void onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onActivate(ExBasic* w, ExCbInfo* cbinfo);
    void syncAnchorMargins(int32 parentW, int32 parentH, bool force = false);
    void setGeometryFromAnchor(int32 x, int32 y, int32 w, int32 h);
    void applyAnchorLayout(int32 oldParentW, int32 oldParentH, int32 parentW, int32 parentH);
    friend class ExContainer;
    friend class ExDoc;
    friend class ExListView;
    friend class ExScreen;

public:
    Ex_DECLARE_TYPEINFO(ExBasic, ExWidget);
};

#define EX_DECLARE_CLASS_BASE(Cls, Base)                              \
    static const ExClass klass;                                       \
    const ExClass* uiClass() const override { return &klass; }        \
    static Cls* create(ExWidget* parent);                               \
    Ex_DECLARE_TYPEINFO(Cls, Base)

#define EX_DECLARE_CLASS(Cls) EX_DECLARE_CLASS_BASE(Cls, ExBasic)
#define EX_DECLARE_CONTAINER_CLASS(Cls) EX_DECLARE_CLASS_BASE(Cls, ExContainer)

// ExContainer - common base for widgets that own child widgets. It applies the
// edge-anchor rules whenever its own geometry changes.
//
class ExContainer : public ExBasic {
public:
    static const ExClass klass;
    const ExClass* uiClass() const override { return &klass; }
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    Ex_DECLARE_TYPEINFO(ExContainer, ExBasic);
};

// Panel - a container with an optional background and border.
//
class ExPanel : public ExContainer {
public:
    EX_DECLARE_CONTAINER_CLASS(ExPanel);
    // Retain the controller while descendant destruction callbacks are running.
    static ExPanel* createBound(ExWidget* parent, std::shared_ptr<void> controller);
};

// Group - a lightweight, generic container for organizing child widgets.
//
class ExGroup : public ExContainer {
public:
    EX_DECLARE_CONTAINER_CLASS(ExGroup);
};

// Screen - the root container of a UI document.
//
class ExScreen : public ExContainer {
public:
    // Descendants inherit the document's resource scope when they are created.
    static ExScreen* createIsolated(ExWidget* parent, const std::shared_ptr<ExRes>& scope);
    const std::string& getTitle() const noexcept { return title; }
    void setTitle(const std::string& v) { title = v; }
    EX_DECLARE_CONTAINER_CLASS(ExScreen);
protected:
    std::string title;
};

// Label - static text over an optional image. The Image tag uses the image-only form.
//
class ExLabel : public ExBasic {
public:
    ExLabel() noexcept : fit(ExFitContain), align(ExAlignLeft), valign(ExAlignMiddle) {}
    const std::string& getSrc() const noexcept { return src; }
    void setSrc(const std::string& v) { src = v; changed(); }
    int32 getFit() const noexcept { return fit; }
    void setFit(int32 v) { fit = v; changed(); }
    const std::string& getText() const noexcept { return text; }
    void setText(std::string_view v);
    void setText(const char* text) { setText(std::string_view(text ? text : "")); }
    int32 getAlign() const noexcept { return align; }
    void setAlign(int32 v) { align = v; changed(); }
    int32 getVAlign() const noexcept { return valign; }
    void setVAlign(int32 v) { valign = v; changed(); }
    bool getWrap() const noexcept { return paragraph != nullptr; }
    void setWrap(bool v);
    static const ExClass klass;
    static const ExClass imageClass;
    const ExClass* uiClass() const override { return imageOnly ? &imageClass : &klass; }
    static ExLabel* create(ExWidget* parent);
    static ExLabel* createImage(ExWidget* parent);
    Ex_DECLARE_TYPEINFO(ExLabel, ExBasic);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    void paintImage(ExglCtx& gl, const ExglCtx::Rect& rc) const;
    void paintContent(ExglCtx& gl, const ExglCtx::Rect& rc, uint32 color) const;
    bool assignText(std::string_view value);
    std::string src;
    int32 fit;
    std::string text;
    int32 align;
    int32 valign;
private:
    struct LineCache;
    mutable std::shared_ptr<LineCache> line;
    std::unique_ptr<ExTextLayout::Block> paragraph;
    bool imageOnly = false;
};

// Button - emits Press, Release and Click.
//
class ExXmlButton : public ExBasic {
public:
    ExXmlButton() noexcept;
    const std::string& getText() const noexcept { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    EX_DECLARE_CLASS(ExXmlButton);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    std::string text;
};

// CheckBox - a box with a label; Change carries the new state (0/1).
//
class ExCheckBox : public ExBasic {
public:
    ExCheckBox() noexcept;
    const std::string& getText() const noexcept { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    bool getChecked() const noexcept { return checked; }
    void setChecked(bool v) { checked = v; changed(); }
    EX_DECLARE_CLASS(ExCheckBox);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    std::string text;
    bool checked;
};

// Switch - an on/off toggle; Change carries the new state (0/1).
//
class ExSwitch : public ExBasic {
public:
    ExSwitch() noexcept;
    bool getChecked() const noexcept { return checked; }
    void setChecked(bool v) { checked = v; changed(); }
    EX_DECLARE_CLASS(ExSwitch);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    bool checked;
};

// Slider - horizontal value selector; Change carries the new value.
//
class ExSlider : public ExBasic {
public:
    ExSlider() noexcept;
    int32 getMin() const noexcept { return minv; }
    void setMin(int32 v) { minv = v; changed(); }
    int32 getMax() const noexcept { return maxv; }
    void setMax(int32 v) { maxv = v; changed(); }
    int32 getValue() const noexcept { return value; }
    void setValue(int32 v);
    EX_DECLARE_CLASS(ExSlider);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    void trackTo(int32 x);
    int32 minv;
    int32 maxv;
    int32 value;
};

// ProgressBar - read-only bar.
//
class ExProgressBar : public ExBasic {
public:
    ExProgressBar() noexcept : minv(0), maxv(100), value(0) {}
    int32 getMin() const noexcept { return minv; }
    void setMin(int32 v) { minv = v; changed(); }
    int32 getMax() const noexcept { return maxv; }
    void setMax(int32 v) { maxv = v; changed(); }
    int32 getValue() const noexcept { return value; }
    void setValue(int32 v) { value = v; changed(); }
    EX_DECLARE_CLASS(ExProgressBar);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    int32 minv;
    int32 maxv;
    int32 value;
};

// RadioButton - one choice of a group. Checking one clears the others that share the same
// parent and group name. Change carries 1 for the button that became checked.
//
class ExRadioButton : public ExBasic {
public:
    ExRadioButton() noexcept;
    const std::string& getText() const noexcept { return text; }
    void setText(const std::string& v) { text = v; changed(); }
    bool getChecked() const noexcept { return checked; }
    void setChecked(bool v);
    const std::string& getGroup() const noexcept { return group; }
    void setGroup(const std::string& v);
    // This button or a sibling in the same group, or nullptr.
    ExRadioButton* getCheckedInGroup();
    const ExRadioButton* getCheckedInGroup() const;
    EX_DECLARE_CLASS(ExRadioButton);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    void clearOthers();
    std::string text;
    std::string group;
    bool checked;
};

// SpinBox - a number with -/+ buttons; holding a button repeats. Change carries the new value.
//
class ExSpinBox : public ExBasic {
public:
    ExSpinBox() noexcept;
    int32 getMin() const noexcept { return minv; }
    void setMin(int32 v) { minv = v; changed(); }
    int32 getMax() const noexcept { return maxv; }
    void setMax(int32 v) { maxv = v; changed(); }
    int32 getStep() const noexcept { return step; }
    void setStep(int32 v) noexcept { step = v; }
    int32 getValue() const noexcept { return value; }
    void setValue(int32 v) { value = v; changed(); }
    const std::string& getSuffix() const noexcept { return suffix; }
    void setSuffix(const std::string& v) { suffix = v; changed(); }
    bool stepBy(int32 dir); // -1 or +1; clamps to [min, max], emits Change; false if unchanged
    EX_DECLARE_CLASS(ExSpinBox);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    int32 partAt(int32 x) const noexcept; // -1 minus, +1 plus, 0 value area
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
class ExListBox : public ExBasic {
public:
    ExListBox() noexcept;
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    const std::string& getItems() const noexcept { return items; }
    void setItems(const std::string& v);
    int32 getSelected() const noexcept { return list.empty() ? -1 : selected; }
    void setSelected(int32 v);
    int32 getItemHeight() const noexcept { return itemHeight; }
    void setItemHeight(int32 v);
    int32 getItemCount() const noexcept { return static_cast<int32>(list.size()); }
    std::string getItem(int32 index) const;
    std::string getSelectedText() const { return getItem(selected); }
    void scrollTo(int32 y);     // content offset in pixels, clamped
    int32 getScroll() const noexcept;
    void ensureVisible(int32 index);
    EX_DECLARE_CLASS(ExListBox);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    int32 rowHeight() const noexcept;
    int32 viewHeight() const noexcept;
    int32 maxScroll() const noexcept;
    std::string items;
    std::vector<std::string> list;
    int32 selected;
    int32 itemHeight;
    int32 scroll;
    int32 pressY;
    int32 pressScroll;
    bool  dragging;
private:
    struct RowCache;
    std::shared_ptr<RowCache> rowCache;
};

class ExComboPopup;

// ComboBox - shows the selected item; a tap opens a drop-down list above the other widgets.
// Change carries the new index.
//
class ExComboBox : public ExBasic {
public:
    ExComboBox();
    const std::string& getItems() const noexcept { return items; }
    void setItems(const std::string& v);
    int32 getSelected() const noexcept { return list.empty() ? -1 : selected; }
    void setSelected(int32 v);
    const std::string& getPlaceholder() const noexcept { return placeholder; }
    void setPlaceholder(const std::string& v) { placeholder = v; changed(); }
    int32 getMaxVisible() const noexcept { return maxVisible; }
    void setMaxVisible(int32 v) noexcept { maxVisible = v; }
    int32 getItemCount() const noexcept { return static_cast<int32>(list.size()); }
    std::string getItem(int32 index) const;
    std::string getSelectedText() const { return getItem(selected); }
    bool isOpen() const noexcept { return popup != nullptr; }
    void open();
    void close();
    EX_DECLARE_CLASS(ExComboBox);
protected:
    friend class ExComboPopup;
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    void choose(int32 index);
    uint32 onDestroyed(ExComboBox* w, ExCbInfo* cbinfo);
    ExCallback destroyedListener{this, &ExComboBox::onDestroyed};
    std::string items;
    std::vector<std::string> list;
    std::string placeholder;
    int32 selected;
    int32 maxVisible;
    ExComboPopup* popup;
};

// Internal: the list-sized layer that ExComboBox::open() puts on top of the screen.
// A tap outside the list closes it. Not registered: it never appears in a document.
//
class ExComboPopup : public ExBasic {
public:
    explicit ExComboPopup(ExComboBox* owner);
    static ExComboPopup* create(ExComboBox* owner, ExBasic* root, int32 x, int32 y);
    void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
    bool isSelectable(const ExPoint& pt) override;
    ExListBox* getList() const noexcept { return list; }
    Ex_DECLARE_TYPEINFO(ExComboPopup, ExBasic);
protected:
    friend class ExComboBox;
    void updateSelect() noexcept;
    uint32 onInput(ExCbInfo* cbinfo) override;
    uint32 onRelease(ExBasic* w, ExCbInfo* cbinfo);
    uint32 onDestroyed(ExComboPopup* w, ExCbInfo* cbinfo);
    ExCallback destroyedListener{this, &ExComboPopup::onDestroyed};
    ExComboBox* owner;
    ExListBox* list;
};

// TabBar - a row of equal-width tabs (segmented control). Change carries the new index.
//
class ExTabBar : public ExBasic {
public:
    ExTabBar() noexcept;
    const std::string& getItems() const noexcept { return items; }
    void setItems(const std::string& v);
    int32 getSelected() const noexcept { return selected; }
    void setSelected(int32 v) { selected = v; changed(); }
    int32 getItemCount() const noexcept { return static_cast<int32>(list.size()); }
    std::string getItem(int32 index) const;
    EX_DECLARE_CLASS(ExTabBar);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    int32 tabAt(int32 x) const noexcept;
    std::string items;
    std::vector<std::string> list;
    int32 selected;
};

// Gauge - read-only 270 degree arc with the value in the center.
//
class ExGauge : public ExBasic {
public:
    ExGauge() noexcept : minv(0), maxv(100), value(0), thickness(0) {}
    int32 getMin() const noexcept { return minv; }
    void setMin(int32 v) { minv = v; changed(); }
    int32 getMax() const noexcept { return maxv; }
    void setMax(int32 v) { maxv = v; changed(); }
    int32 getValue() const noexcept { return value; }
    void setValue(int32 v) { value = v; changed(); }
    int32 getThickness() const noexcept { return thickness; }
    void setThickness(int32 v) { thickness = v; changed(); }
    const std::string& getSuffix() const noexcept { return suffix; }
    void setSuffix(const std::string& v) { suffix = v; changed(); }
    EX_DECLARE_CLASS(ExGauge);
protected:
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    int32 minv;
    int32 maxv;
    int32 value;
    int32 thickness;
    std::string suffix;
};

#endif//__exbasic_h__
