/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __editwin_h__
#define __editwin_h__

#include "editor.h"
#include "filedlg.h"
#include "texteditor.h"
#include "textsession.h"
#include "workfiles.h"
#include "exproject.h"
#include "extextfield.h"

#include <array>
#include <map>
#include <unordered_set>

class EditorView;
class EditorMenuBar;
class ExProjectView;
class ProjectBuildJob;

// EdField - single line text field of the builder (keys come from ExHost through EditorView).
//
class EdField : public ExTextField {
public:
    static EdField* create(ExWidget* parent, EditorView* view);
    void setSwatch(bool on) { swatch = on; changed(); }
    bool acceptsHostInput() const noexcept override { return false; }
    std::string key; // inspector row key (property or event attribute)

    Ex_DECLARE_TYPEINFO(EdField, ExTextField);

protected:
    EdField() noexcept;
    float64 textWidth() const override;
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;

    EditorView* view;
    bool swatch;
};

// DesignOverlay - covers the design area in edit mode: selection, handles and all canvas input.
//
class DesignOverlay : public ExBasic {
public:
    static DesignOverlay* create(ExWidget* parent, EditorView* view);
    void refresh() { changed(); }
    // paint helpers for EditorView::paintOverlay
    void textAt(ExglCtx& gl, const std::string& s, const ExglCtx::Rect& r, ExHAlign ha, ExVAlign va, uint32 argb) const {
        drawText(gl, s, r, ha, va, argb);
    }
    void fill(ExglCtx* gc, const ExglCtx::Rect& r, float64 rad, uint32 argb) const { fillRoundRect(gc, r, rad, argb); }
    Ex_DECLARE_TYPEINFO(DesignOverlay, ExBasic);

protected:
    DesignOverlay() noexcept;
    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override;
    uint32 onInput(ExCbInfo* cbinfo) override;
    EditorView* view;
};

// A widget of the design as laid out on the canvas (screen coordinates).
struct EditorItem {
    UiPath path;
    const ExClass* klass;
    ExRect rc;      // widget rectangle
    ExRect clip;    // visible part (clipped by its ancestors)
    ExBasic* live;
    int depth;

    bool isVisible() const { return live && live->isVisible(); }
};

enum class SideView { Files, Search, Widgets, Settings, Preview };

// The designer and the text editor retain their own document and undo history.
class EditorView {
public:
    static void windowSizeFor(int32 sw, int32 sh, int32& w, int32& h) noexcept;

    EditorView(UiEditor& editor, ExHost& host, std::unique_ptr<ExProject> initialProject = {});
    ~EditorView();
    void shutdown(); // destroy the design before the window goes away
    // Ends at shutdown(); the host gates linked to the view stop there.
    ExWeakLife lifetime() const { return life.weak(); }

    // host hooks
    [[nodiscard]] bool connectHost();
    void frame();
    bool key(const ExKey& k);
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
    ExListBox* sideList() const noexcept;
    ExXmlButton* activityButton(SideView page) const noexcept { return activities[static_cast<size_t>(page)]; }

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
    void arm(const ExClass* k);
    const ExClass* armed() const noexcept { return armedClass; }
    void canvasPress(int32 x, int32 y, bool extend = false);
    void canvasMove(int32 x, int32 y);
    void canvasRelease(int32 x, int32 y);
    void cancelDrag();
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
    ExDoc& design() noexcept { return doc; }
    const ExDoc& design() const noexcept { return doc; }
    ExBasic* rowEditor(const std::string& key) const;
    EdField* pathField() const noexcept { return fldPath; }
    ExListBox* tree() const noexcept { return lstTree; }
    ExComboBox* previewControl() const noexcept { return cbPreview; }
    ExBasic* menuBar() const noexcept;
    bool menuIsOpen() const noexcept;
    bool inTestMode() const noexcept { return testMode; }
    bool hasProject() const noexcept { return project != nullptr; }
    const std::string& activeModuleId() const noexcept { return activeModule; }
    ExProjectView* projectTestView() const noexcept { return projectPreview.get(); }
    bool isUntitled() const noexcept { return untitled; }
    ExXmlButton* toolButton(const std::string& name) const;
    bool dialogAvailable() const { return fileDlg.available(); }
    bool dialogOpen() const noexcept { return fileDlg.isOpen(); }
    void status(const std::string& msg, bool error = false);
    void paintOverlay(ExglCtx& gl, const ExglCtx::Rect& rc);

private:
    uint32 onKey(ExHost*, ExHostKey* e);
    uint32 onPointerDown(ExHost*, const ExHostPoint* p);
    uint32 onButton(ExHost*, const ExHostButton* b);
    uint32 onClose(ExHost*, ExHostClose* c);
    uint32 onFrame(ExHost*, ExHostFrame*);
    uint32 onResize(ExHost*, const ExHostSize* s);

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
    bool workbenchKey(const ExKey& key);
    void changeFontSize(int32 step);
    void openSideItem(ExListBox* list, int32 index, bool enter = false);
    void activateText();
    void addTextTab(TextSession::Tab tab);
    bool selectTextTab(size_t index);
    bool dirtyTabs() const;
    void checkpointText();
    void restoreText();
    void printText();
    void openEncoded();
    void openDictionary();
    void nextUnknownWord();
    void setTextSearch(bool active, bool replace = false);
    void findText(bool previous, bool replace, bool all = false);
    void watchText();
    uint32 pollText(ExTimer*, ExCbInfo*);
    size_t tabFor(const std::string& file) const;
    bool openEncodedText(const std::string& file, int32 line, int32 column, const std::string& encoding);
    bool chooseFile(const std::string& path);
    bool saveText(const std::string& path, bool overwrite = false, const std::string& encoding = "");
    void saveTextAs(const std::string& encoding = "");
    bool replaceText(const std::string& next);
    bool ownsDesignPath(const std::string& path) const;
    bool canSaveDesign(const std::string& path);
    void refreshFiles();
    void refreshText();
    void buildMenuBar();
    ExComboBox* openCombo() const;
    EdField* nextField(int dir) const;
    EdField* releaseField();
    void rebuildDesign();
    void rebuildItems();
    void rebuildTree();
    void rebuildInspector();
    void addPropRow(ExBasic* rows, int32 y, const ExProp* p, const ExXmlNode* n,
                    const ExBasic* live, bool mixed = false);
    void addEventRow(ExBasic* rows, int32 y, ExEvent ev, const ExXmlNode* n);
    void addProjectLinkRow(ExBasic* rows, int32& y, const ExXmlNode* n);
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
    bool allSelectedVisible() const;
    void beginDrag(DragMode mode);
    bool checkDrag();
    ExRect displayLocalRect(const UiPath& p) const; // live preview geometry relative to the live parent
    ExRect selectionRect() const; // local geometry bounds for the current selection
    ExRect parentOrigin(const UiPath& p) const; // absolute position of p's parent
    ExRect localRect(const UiPath& p) const;    // x, y, w, h from the document
    bool confirmDiscard(const char* what);
    bool isDirty() const;
    void setProject(std::unique_ptr<ExProject> loaded, const std::string& module = {});
    bool snapshotProject(ExProject& out, std::string& err) const;
    bool checkManifest();
    bool saveProject();
    bool projectBuildBusy() const noexcept;
    void reportProjectBuild();
    uint32 pollProjectBuild(ExTimer*, ExCbInfo*);
    bool buildProjectTest(std::string& err);
    void clearProjectTestWidgets();
    bool openFile(const std::string& file);
    bool saveFile(const std::string& file, bool confirmed = false);
    bool startFileDialog(bool save, const std::string& initial);
    void dialogDone(bool save, FileDialog::Result result, std::string file);
    void toggleGrid();
    void setPreviewScale(int32 scale);
    bool toolEnabled(const std::string& name) const;
    void updateToolbar();
    static std::string untitledPath(const std::string& dir);

    UiEditor& ed;
    ExHost& host;
    ExDoc doc;
    std::unique_ptr<ExProject> project;
    std::string activeModule;
    std::string savedManifest;
    std::string manifestOnDisk;
    std::string moduleOnDisk;
    std::unique_ptr<ExProject> testProject;
    std::unique_ptr<ExProjectView> projectPreview;
    ExPanel* projectTestHost = nullptr;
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
    ExPanel* chromeRoot;
    EditorMenuBar* menus;
    ExPanel* pnlTool;
    ExPanel* pnlLeft;
    ExPanel* pnlDesign;
    ExPanel* pnlRight;
    ExPanel* designHost;
    DesignOverlay* overlay;
    ExLabel* lblStatus;
    ExLabel* lblHeader;
    ExTabBar* tabInspector;
    ExPanel* inspClip;
    ExPanel* inspRows;
    ExLabel* lblPalette = nullptr;
    ExXmlButton* btnPalettePrev = nullptr;
    ExXmlButton* btnPaletteNext = nullptr;
    int32 paletteFirst = 0;
    ExLabel* lblTree = nullptr;
    ExListBox* lstTree;
    ExComboBox* cbPreview;
    ExXmlButton* btnTest;
    EdField* fldPath;
    std::vector<std::pair<const ExClass*, ExXmlButton*>> palette;
    std::map<std::string, ExXmlButton*> toolButtons;
    std::vector<EdField*> fields; // inspector fields in tab order
    std::map<std::string, ExBasic*> editors;           // inspector editor per key
    std::vector<UiPath> treePaths;

    // The activity bar and the five adjacent views share one content area.
    SideView side = SideView::Widgets;
    bool sideVisible = true;
    bool textMode = false;
    bool hasText = false;
    std::array<ExXmlButton*, 5> activities{};
    std::array<ExPanel*, 5> panes{};
    TextEditor* textEditor = nullptr;
    ExXmlButton* designTab = nullptr;
    ExXmlButton* textTab = nullptr;
    std::vector<TextSession::Tab> tabs;
    size_t currentTab = 0;
    std::vector<ExXmlButton*> tabButtons;
    std::vector<size_t> tabIndices;
    TextSession session;
    bool recentChanged = false;
    std::unordered_set<std::string> dictionary;
    ExTimer textTimer;
    std::map<std::string, std::pair<int64, uint64>> fileStamps;
    bool textSearch = false;
    ExTextDocument::Search searchOptions;
    ExLabel* searchHeading = nullptr;
    ExPanel* replacePanel = nullptr;
    EdField* replacement = nullptr;
    ExLabel* lblPosition = nullptr;
    ExLabel* folderLabel = nullptr;
    ExLabel* searchScope = nullptr;
    ExLabel* resultLabel = nullptr;
    EdField* queryField = nullptr;
    EdField* titleField = nullptr;
    EdField* widthField = nullptr;
    EdField* heightField = nullptr;
    ExLabel* projectLabel = nullptr;
    ExLabel* startupLabel = nullptr;
    ExListBox* fileList = nullptr;
    ExListBox* hitList = nullptr;
    ExListBox* moduleList = nullptr;
    ExLabel* previewLabel = nullptr;
    ExLabel* previewSize = nullptr;
    ExXmlButton* previewToggle = nullptr;
    std::array<ExXmlButton*, 3> scaleButtons{};
    std::string workDir;
    std::vector<WorkEntry> entries;
    std::vector<SearchHit> matches;

    // state
    std::vector<EditorItem> items;
    UiPath sel;
    std::vector<UiPath> selectedPaths;
    const ExClass* armedClass;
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
    std::vector<UiPath> dragPaths;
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
