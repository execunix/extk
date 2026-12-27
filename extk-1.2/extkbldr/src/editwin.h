/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __editwin_h__
#define __editwin_h__

#include "editor.h"
#include "filedlg.h"
#include "texteditor.h"
#include "workfiles.h"
#include "etproject.h"
#include "ettextfield.h"

#include <array>
#include <map>

class EditorView;
class EditorMenuBar;
class EtProjectView;
class ProjectBuildJob;

// EdField - single line text field of the builder (keys come from EtHost through EditorView).
//
class EdField : public EtTextField {
public:
    static EdField* create(ExWidget* parent, EditorView* view);
    void setSwatch(bool on) { swatch = on; changed(); }
    bool acceptsHostInput() const noexcept override { return false; }
    std::string key; // inspector row key (property or event attribute)

    Ex_DECLARE_TYPEINFO(EdField, EtTextField);

protected:
    EdField() noexcept;
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;

    EditorView* view;
    bool swatch;
};

// DesignOverlay - covers the design area in edit mode: selection, handles and all canvas input.
//
class DesignOverlay : public EtWidget {
public:
    static DesignOverlay* create(ExWidget* parent, EditorView* view);
    void refresh() { changed(); }
    // paint helpers for EditorView::paintOverlay
    void textAt(ExCairo& cr, const std::string& s, const ExCairo::Rect& r, EtHAlign ha, EtVAlign va, uint32 argb) const {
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

enum class SideView { Files, Search, Widgets, Settings, Preview };

// The designer and the text editor retain their own document and undo history.
class EditorView {
public:
    static void windowSizeFor(int32 sw, int32 sh, int32& w, int32& h) noexcept;

    EditorView(UiEditor& editor, EtHost& host, std::unique_ptr<EtProject> initialProject = {});
    ~EditorView();
    void shutdown(); // destroy the design before the window goes away
    // Ends at shutdown(); the host gates linked to the view stop there.
    ExWeakLife lifetime() const { return life.weak(); }

    // host hooks
    [[nodiscard]] bool connectHost();
    void frame();
    bool key(const EtKey& k);
    void pointerDown(int32 x, int32 y);
    bool button(int b, int32 x, int32 y);
    bool closeRequest();
    void resize(int32 w, int32 h);

    // Workspace commands, shared by the activity bar, menus and keyboard.
    void showSide(SideView page);
    void showDesigner();
    void newText();
    void closeText();
    bool openText(const std::string& path, int32 line = 0, int32 column = 1);
    bool browse(const std::string& path);
    void search(const std::string& query);
    bool editingText() const noexcept { return textMode; }
    TextEditor* textView() const noexcept { return textEditor; }
    SideView sideView() const noexcept { return side; }
    EtListBox* sideList() const noexcept;
    EtXmlButton* activityButton(SideView page) const noexcept { return activities[static_cast<size_t>(page)]; }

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
    const UiPath& selection() const noexcept { return sel; }
    const std::vector<UiPath>& selections() const noexcept { return selectedPaths; }
    void arm(const EtClass* k);
    const EtClass* armed() const noexcept { return armedClass; }
    void canvasPress(int32 x, int32 y, bool extend = false);
    void canvasMove(int32 x, int32 y);
    void canvasRelease(int32 x, int32 y);
    void setTab(int t);
    bool selectById(const std::string& id);

    // text fields
    void focusField(EdField* f);
    EdField* focusedField() const noexcept { return focus; }
    bool commitFocused();
    void revertFocused();

    // inspection (tests, snapshot)
    const std::string& statusText() const noexcept { return statusMsg; }
    bool statusIsError() const noexcept { return statusErr; }
    EtDoc& design() noexcept { return doc; }
    const EtDoc& design() const noexcept { return doc; }
    EtWidget* rowEditor(const std::string& key) const;
    EdField* pathField() const noexcept { return fldPath; }
    EtListBox* tree() const noexcept { return lstTree; }
    EtComboBox* previewControl() const noexcept { return cbPreview; }
    EtWidget* menuBar() const noexcept;
    bool menuIsOpen() const noexcept;
    bool inTestMode() const noexcept { return testMode; }
    bool hasProject() const noexcept { return project != nullptr; }
    const std::string& activeModuleId() const noexcept { return activeModule; }
    EtProjectView* projectTestView() const noexcept { return projectPreview.get(); }
    bool isUntitled() const noexcept { return untitled; }
    EtXmlButton* toolButton(const std::string& name) const;
    bool dialogAvailable() const { return fileDlg.available(); }
    bool dialogOpen() const noexcept { return fileDlg.isOpen(); }
    void status(const std::string& msg, bool error = false);
    void paintOverlay(ExCairo& cr, const ExCairo::Rect& rc);

private:
    uint32 onKey(EtHost*, EtHostKey* e);
    uint32 onPointerDown(EtHost*, const EtHostPoint* p);
    uint32 onButton(EtHost*, const EtHostButton* b);
    uint32 onClose(EtHost*, EtHostClose* c);
    uint32 onFrame(EtHost*, EtHostFrame*);
    uint32 onResize(EtHost*, const EtHostSize* s);

    enum DragMode { DragNone, DragMove, DragResize, DragCreate };
    enum class HitMode { Widget, Container, DropParent };

    void buildChrome();
    void buildWorkbench();
    void buildFilePane();
    void buildSettingsPane();
    void buildPreviewPane();
    void layoutWorkbench();
    void layoutTools(int32 width);
    void updateWorkbench();
    void updateSettings();
    int32 contentLeft() const noexcept;
    bool workbenchKey(const EtKey& key);
    void changeFontSize(int32 step);
    void openSideItem(EtListBox* list, int32 index, bool enter = false);
    void activateText();
    bool chooseFile(const std::string& path);
    bool saveText(const std::string& path);
    void saveTextAs();
    bool replaceText(const std::string& next);
    bool ownsDesignPath(const std::string& path) const;
    bool canSaveDesign(const std::string& path);
    void refreshFiles();
    void refreshText();
    void buildMenuBar();
    EtComboBox* openCombo() const;
    EdField* nextField(int dir) const;
    EdField* releaseField();
    void rebuildDesign();
    void rebuildItems();
    void rebuildTree();
    void rebuildInspector();
    void addPropRow(EtWidget* rows, int32 y, const EtProp* p, const EtXmlNode* n,
                    const EtWidget* live, bool mixed = false);
    void addEventRow(EtWidget* rows, int32 y, EtEvent ev, const EtXmlNode* n);
    void addProjectLinkRow(EtWidget* rows, int32& y, const EtXmlNode* n);
    void setProjectLink(const std::string& widget, const std::string& action, const std::string& target);
    bool applyAttr(const std::string& name, const std::string& value);
    void edited();
    void updatePalette(int32 pageDelta = 0);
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
    bool projectBuildBusy() const noexcept;
    void reportProjectBuild();
    uint32 pollProjectBuild(ExTimer*, ExCbInfo*);
    bool buildProjectTest(std::string& err);
    void clearProjectTestWidgets();
    bool openFile(const std::string& file);
    bool saveFile(const std::string& file, bool confirmed = false);
    bool startFileDialog(bool save, const std::string& initial);
    void dialogDone(bool save, bool chosen, std::string file);
    void toggleGrid();
    void setPreviewScale(int32 scale);
    bool toolEnabled(const std::string& name) const;
    void updateToolbar();
    static std::string untitledPath(const std::string& dir);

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
    int32 fontOffset = 0;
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
    EtLabel* lblPalette = nullptr;
    EtXmlButton* btnPalettePrev = nullptr;
    EtXmlButton* btnPaletteNext = nullptr;
    int32 paletteFirst = 0;
    EtLabel* lblTree = nullptr;
    EtListBox* lstTree;
    EtComboBox* cbPreview;
    EtXmlButton* btnTest;
    EdField* fldPath;
    std::vector<std::pair<const EtClass*, EtXmlButton*>> palette;
    std::map<std::string, EtXmlButton*> toolButtons;
    std::vector<EdField*> fields; // inspector fields in tab order
    std::map<std::string, EtWidget*> editors;           // inspector editor per key
    std::vector<UiPath> treePaths;

    // The activity bar and the five adjacent views share one content area.
    SideView side = SideView::Widgets;
    bool sideVisible = true;
    bool textMode = false;
    bool hasText = false;
    std::array<EtXmlButton*, 5> activities{};
    std::array<EtPanel*, 5> panes{};
    TextEditor* textEditor = nullptr;
    EtXmlButton* designTab = nullptr;
    EtXmlButton* textTab = nullptr;
    EtLabel* lblPosition = nullptr;
    EtLabel* folderLabel = nullptr;
    EtLabel* searchScope = nullptr;
    EtLabel* resultLabel = nullptr;
    EdField* queryField = nullptr;
    EdField* titleField = nullptr;
    EdField* widthField = nullptr;
    EdField* heightField = nullptr;
    EtLabel* projectLabel = nullptr;
    EtLabel* startupLabel = nullptr;
    EtListBox* fileList = nullptr;
    EtListBox* hitList = nullptr;
    EtListBox* moduleList = nullptr;
    EtLabel* previewLabel = nullptr;
    EtLabel* previewSize = nullptr;
    EtXmlButton* previewToggle = nullptr;
    std::array<EtXmlButton*, 3> scaleButtons{};
    std::string workDir;
    std::vector<WorkEntry> entries;
    std::vector<SearchHit> matches;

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

    FileDialog fileDlg;
    bool generateAfterSave;
    std::unique_ptr<ProjectBuildJob> projectBuild;
    ExTimer projectBuildTimer;
    ExLife life;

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
    SideView side = SideView::Widgets;
    bool explicitSide = false;
    bool text = false;
};

int cmdEdit(const std::string& file, const EditOptions& opt);

#endif//__editwin_h__
