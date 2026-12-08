//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _editwin_h_
#define _editwin_h_

#include "editor.h"
#include "filedlg.h"

#include <map>

class EditorView;

// EdField - single line text field of the builder (keys come from ExUiHost through EditorView).
//
class EdField : public ExUiWidget {
public:
    static EdField* create(ExWidget* parent, EditorView* view);

    void setValue(const std::string& v);           // text and the value to revert to
    const std::string& getText() const { return text; }
    void setPlaceholder(const std::string& v) { placeholder = v; changed(); }
    void setSwatch(bool on) { swatch = on; changed(); }
    bool isFocused() const { return focused; }
    void setFocused(bool on);

    void insert(const std::string& s);
    void backspace();
    void erase();
    void moveCaret(int dir);    // -1 left, +1 right
    void home();
    void end();
    bool commit();              // calls onCommit when the text changed; reverts if it fails
    void revert();

    std::function<bool(const std::string&)> onCommit;
    std::string key;            // inspector row key (property or event attribute)

    Ex_DECLARE_TYPEINFO(EdField, ExUiWidget);

protected:
    EdField() noexcept;
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;

    EditorView* view;
    std::string text;
    std::string original;
    std::string placeholder;
    size_t caret;
    bool focused;
    bool swatch;
};

// DesignOverlay - covers the design area in edit mode: selection, handles and all canvas input.
//
class DesignOverlay : public ExUiWidget {
public:
    static DesignOverlay* create(ExWidget* parent, EditorView* view);
    void refresh() { changed(); }
    // paint helpers for EditorView::paintOverlay
    void textAt(ExCairo& cr, const std::string& s, const ExCairo::Rect& r, ExUiHAlign ha, ExUiVAlign va, uint32 argb) {
        drawText(cr, s, r, ha, va, argb);
    }
    void fill(cr_t* c, const ExCairo::Rect& r, float64 rad, uint32 argb) const { fillRoundRect(c, r, rad, argb); }
    Ex_DECLARE_TYPEINFO(DesignOverlay, ExUiWidget);

protected:
    DesignOverlay() noexcept;
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    EditorView* view;
};

// A widget of the design as laid out on the canvas (screen coordinates).
struct EditorItem {
    UiPath path;
    const ExUiClass* klass;
    ExRect rc;      // widget rectangle
    ExRect clip;    // visible part (clipped by its ancestors)
    ExUiWidget* live;
    int depth;
};

// EditorView - the GUI builder: toolbar, widget palette, widget tree, design canvas,
// property and callback inspector, status line. Works with or without a display.
//
class EditorView {
public:
    static void windowSizeFor(int32 sw, int32 sh, int32& w, int32& h);

    EditorView(UiEditor& editor, ExUiHost& host);
    ~EditorView();
    void shutdown(); // destroy the design before the window goes away

    // host hooks
    void frame();
    bool key(const ExUiKey& k);
    void pointerDown(int32 x, int32 y);
    bool button(int b, int32 x, int32 y);
    bool closeRequest();
    void resize(int32 w, int32 h);

    // commands (toolbar / shortcuts)
    void cmdNew();
    void cmdOpen();
    void cmdSave();
    void cmdSaveAs();
    void cmdUndo();
    void cmdRedo();
    void cmdDelete();
    void cmdDuplicate();
    void cmdRaise(int delta);
    void cmdGenerate();
    void cmdTest(bool on);

    // selection and canvas (screen coordinates)
    void select(const UiPath& p);
    const UiPath& selection() const { return sel; }
    void arm(const ExUiClass* k);
    const ExUiClass* armed() const { return armedClass; }
    void canvasPress(int32 x, int32 y);
    void canvasMove(int32 x, int32 y);
    void canvasRelease(int32 x, int32 y);
    void setTab(int t);
    bool selectById(const std::string& id);

    // text fields
    void focusField(EdField* f);
    EdField* focusedField() const { return focus; }
    bool commitFocused();
    void revertFocused();

    // inspection (tests, snapshot)
    const std::string& statusText() const { return statusMsg; }
    bool statusIsError() const { return statusErr; }
    ExUiDoc& design() { return doc; }
    ExUiWidget* rowEditor(const std::string& key) const;
    EdField* pathField() const { return fldPath; }
    ExUiListBox* tree() const { return lstTree; }
    bool inTestMode() const { return testMode; }
    bool isUntitled() const { return untitled; }
    ExUiButton* toolButton(const std::string& name) const;
    bool dialogAvailable() const { return fileDlg.available(); }
    bool dialogOpen() const { return fileDlg.isOpen(); }
    void status(const std::string& msg, bool error = false);
    void paintOverlay(ExCairo& cr, const ExCairo::Rect& rc);

private:
    enum DragMode { DragNone, DragMove, DragResize, DragCreate };

    void buildChrome();
    void destroyChrome();
    void rebuildDesign();
    void rebuildItems();
    void rebuildTree();
    void rebuildInspector();
    void addPropRow(ExUiWidget* rows, int32 y, const ExUiProp* p, ExUiXmlNode* n, ExUiWidget* live);
    void addEventRow(ExUiWidget* rows, int32 y, ExUiEvent ev, ExUiXmlNode* n);
    bool applyAttr(const std::string& name, const std::string& value);
    void edited();
    void updatePalette();
    void updateTitle();
    void layoutInspector();
    int itemIndex(const UiPath& p) const;
    int hitTest(int32 x, int32 y, bool containersOnly) const;
    int handleAt(int32 x, int32 y) const;
    ExRect parentOrigin(const UiPath& p) const; // absolute position of p's parent
    ExRect localRect(const UiPath& p) const;    // x, y, w, h from the document
    bool confirmDiscard(const char* what);
    bool openFile(const std::string& file);
    bool saveFile(const std::string& file);
    bool startFileDialog(bool save, const std::string& initial);
    void dialogDone(bool save, bool chosen, std::string file);
    void updateToolbar();
    static std::string untitledPath(const std::string& dir);
    void writeMakefile(const std::string& dir, const std::string& base, std::vector<std::string>& written);

    UiEditor& ed;
    ExUiHost& host;
    ExUiDoc doc;
    int32 winW;
    int32 winH;
    int32 screenW;
    int32 screenH;

    // chrome
    ExUiPanel* pnlTool;
    ExUiPanel* pnlLeft;
    ExUiPanel* pnlDesign;
    ExUiPanel* pnlRight;
    ExUiPanel* designHost;
    DesignOverlay* overlay;
    ExUiLabel* lblStatus;
    ExUiLabel* lblHeader;
    ExUiTabBar* tabInspector;
    ExUiPanel* inspClip;
    ExUiPanel* inspRows;
    ExUiListBox* lstTree;
    ExUiButton* btnTest;
    EdField* fldPath;
    std::vector<std::pair<const ExUiClass*, ExUiButton*>> palette;
    std::map<std::string, ExUiButton*> toolButtons;
    std::vector<std::pair<std::string, EdField*>> fields; // inspector fields in tab order
    std::map<std::string, ExUiWidget*> editors;           // inspector editor per key
    std::vector<UiPath> treePaths;

    // state
    std::vector<EditorItem> items;
    UiPath sel;
    const ExUiClass* armedClass;
    EdField* focus;
    std::string refocusKey;
    int tab;
    int32 inspScroll;
    int32 inspHeight;
    bool testMode;
    bool needDesign;
    bool needPanels;
    bool needOverlay;
    std::string statusMsg;
    bool statusErr;
    std::string confirmPending;
    std::string lastTitle;
    bool untitled;          // never saved: Save asks for a name (file dialog)

    FileDialog fileDlg;     // desktop open/save dialog (filedlg_posix.cpp / filedlg_w32.cpp)
    bool generateAfterSave;

    // drag
    DragMode drag;
    ExPoint pressPt;
    bool moved;
    int handle;
    ExRect origLocal;
    ExRect dragLocal;
    ExRect rubber;
};

struct EditOptions {
    std::string snapshot;   // render the editor to this PNG and exit (no display needed)
    std::string selectId;
    std::string arm;
    int tab = 0;
};

int cmdEdit(const std::string& file, const EditOptions& opt);

#endif // _editwin_h_
