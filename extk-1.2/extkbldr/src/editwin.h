//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _editwin_h_
#define _editwin_h_

#include "editor.h"
#include "filedlg.h"
#include "etproject.h"

#include <map>

class EditorView;
class EditorMenuBar;
class EtProjectView;
class ProjectBuildJob;

// EdField - single line text field of the builder (keys come from EtHost through EditorView).
//
class EdField : public EtWidget {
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

    Ex_DECLARE_TYPEINFO(EdField, EtWidget);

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
class DesignOverlay : public EtWidget {
public:
    static DesignOverlay* create(ExWidget* parent, EditorView* view);
    void refresh() { changed(); }
    // paint helpers for EditorView::paintOverlay
    void textAt(ExCairo& cr, const std::string& s, const ExCairo::Rect& r, EtHAlign ha, EtVAlign va, uint32 argb) {
        drawText(cr, s, r, ha, va, argb);
    }
    void fill(cr_t* c, const ExCairo::Rect& r, float64 rad, uint32 argb) const { fillRoundRect(c, r, rad, argb); }
    Ex_DECLARE_TYPEINFO(DesignOverlay, EtWidget);

protected:
    DesignOverlay() noexcept;
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    EditorView* view;
};

// A widget of the design as laid out on the canvas (screen coordinates).
struct EditorItem {
    UiPath path;
    const EtClass* klass;
    ExRect rc;      // widget rectangle
    ExRect clip;    // visible part (clipped by its ancestors)
    EtWidget* live;
    int depth;
};

// EditorView - the GUI builder: toolbar, widget palette, widget tree, design canvas,
// property and callback inspector, status line. Works with or without a display.
//
class EditorView {
public:
    static void windowSizeFor(int32 sw, int32 sh, int32& w, int32& h);

    EditorView(UiEditor& editor, EtHost& host, std::unique_ptr<EtProject> initialProject = {});
    ~EditorView();
    void shutdown(); // destroy the design before the window goes away

    // host hooks
    void frame();
    bool key(const EtKey& k);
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
    void cmdAlign(int mode);
    void cmdDistribute(bool horizontal);
    void cmdMatchSize(bool width);
    void cmdGenerate();
    void cmdBuildRun();
    void cmdTest(bool on);
    void cmdSwitchModule(const std::string& id);
    void cmdAddResource(bool font);
    void cmdSetDefaultFont(const std::string& id);
    void cmdRemoveResource(bool font, const std::string& id);

    // selection and canvas (screen coordinates)
    void select(const UiPath& p, bool extend = false);
    const UiPath& selection() const { return sel; }
    const std::vector<UiPath>& selections() const { return selectedPaths; }
    void arm(const EtClass* k);
    const EtClass* armed() const { return armedClass; }
    void canvasPress(int32 x, int32 y, bool extend = false);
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
    EtDoc& design() { return doc; }
    EtWidget* rowEditor(const std::string& key) const;
    EdField* pathField() const { return fldPath; }
    EtListBox* tree() const { return lstTree; }
    EtComboBox* previewControl() const { return cbPreview; }
    EtWidget* menuBar() const;
    bool menuIsOpen() const;
    bool inTestMode() const { return testMode; }
    bool hasProject() const { return project != nullptr; }
    const std::string& activeModuleId() const { return activeModule; }
    EtProjectView* projectTestView() const { return projectPreview.get(); }
    bool isUntitled() const { return untitled; }
    EtButton* toolButton(const std::string& name) const;
    bool dialogAvailable() const { return fileDlg.available(); }
    bool dialogOpen() const { return fileDlg.isOpen(); }
    void status(const std::string& msg, bool error = false);
    void paintOverlay(ExCairo& cr, const ExCairo::Rect& rc);

private:
    enum DragMode { DragNone, DragMove, DragResize, DragCreate };
    enum class HitMode { Widget, Container, DropParent };

    void buildChrome();
    void buildMenuBar();
    void destroyChrome(bool keepProjectTest);
    void rebuildDesign();
    void rebuildItems();
    void rebuildTree();
    void rebuildInspector();
    void addPropRow(EtWidget* rows, int32 y, const EtProp* p, EtXmlNode* n, EtWidget* live, bool mixed = false);
    void addEventRow(EtWidget* rows, int32 y, EtEvent ev, EtXmlNode* n);
    void addProjectLinkRow(EtWidget* rows, int32& y, const EtXmlNode* n);
    void setProjectLink(const std::string& widget, const std::string& action, const std::string& target);
    bool applyAttr(const std::string& name, const std::string& value);
    void edited();
    void updatePalette();
    void updateTitle();
    void layoutInspector();
    int itemIndex(const UiPath& p) const;
    int hitTest(int32 x, int32 y, HitMode mode) const;
    int handleAt(int32 x, int32 y) const;
    bool isSelected(const UiPath& p) const;
    ExRect displayLocalRect(const UiPath& p) const; // live preview geometry relative to the live parent
    ExRect selectionRect() const; // local geometry bounds for the current selection
    ExRect parentOrigin(const UiPath& p) const; // absolute position of p's parent
    ExRect localRect(const UiPath& p) const;    // x, y, w, h from the document
    bool confirmDiscard(const char* what);
    bool isDirty() const;
    void setProject(std::unique_ptr<EtProject> loaded, const std::string& module = {});
    bool snapshotProject(EtProject& out, std::string& err) const;
    bool saveProject();
    bool projectBuildBusy() const;
    void reportProjectBuild();
    uint32 pollProjectBuild(ExTimer*, ExCbInfo*);
    bool buildProjectTest(std::string& err);
    void clearProjectTestWidgets();
    bool openFile(const std::string& file);
    bool saveFile(const std::string& file);
    bool startFileDialog(bool save, const std::string& initial);
    void dialogDone(bool save, bool chosen, std::string file);
    void toggleGrid();
    void setPreviewScale(int32 scale);
    bool toolEnabled(const std::string& name) const;
    void updateToolbar();
    static std::string untitledPath(const std::string& dir);
    void writeMakefile(const std::string& dir, const std::string& base, std::vector<std::string>& written);

    UiEditor& ed;
    EtHost& host;
    EtDoc doc;
    std::unique_ptr<EtProject> project;
    std::string activeModule;
    std::string savedManifest;
    std::string manifestOnDisk;
    std::string moduleOnDisk;
    std::unique_ptr<EtProject> testProject;
    std::unique_ptr<EtProjectView> projectPreview;
    EtPanel* projectTestHost = nullptr;
    int32 winW;
    int32 winH;
    int32 screenW;
    int32 screenH;
    int32 documentW;
    int32 documentH;
    int previewScale;
    bool gridEnabled;

    // chrome
    EtPanel* chromeRoot;
    EditorMenuBar* menus;
    EtPanel* pnlTool;
    EtPanel* pnlLeft;
    EtPanel* pnlDesign;
    EtPanel* pnlRight;
    EtPanel* designHost;
    DesignOverlay* overlay;
    EtLabel* lblStatus;
    EtLabel* lblHeader;
    EtTabBar* tabInspector;
    EtPanel* inspClip;
    EtPanel* inspRows;
    EtListBox* lstTree;
    EtComboBox* cbPreview;
    EtButton* btnTest;
    EdField* fldPath;
    std::vector<std::pair<const EtClass*, EtButton*>> palette;
    std::map<std::string, EtButton*> toolButtons;
    std::vector<std::pair<std::string, EdField*>> fields; // inspector fields in tab order
    std::map<std::string, EtWidget*> editors;           // inspector editor per key
    std::vector<UiPath> treePaths;

    // state
    std::vector<EditorItem> items;
    UiPath sel;
    std::vector<UiPath> selectedPaths;
    const EtClass* armedClass;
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
    std::unique_ptr<ProjectBuildJob> projectBuild;
    ExTimer projectBuildTimer;

    // drag
    DragMode drag;
    ExPoint pressPt;
    bool moved;
    int handle;
    ExRect origLocal;
    ExRect dragLocal;
    std::vector<ExRect> dragRects;
    std::vector<ExRect> previewRects;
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
