/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "editwin.h"
#include "textprint.h"
#include <explat.h>
#include <extextdraw_p.h>
#include "editorstyle.h"
#include "worklist.h"

#include <algorithm>
#include <cmath>
#include <filesystem>

using namespace EditorStyle;

namespace {

constexpr uint32 railColor = 0xFF333333U;
constexpr uint32 activeColor = 0xFF42A5F5U;
constexpr uint32 white = 0xFFFFFFFFU;
constexpr int32 margin = 12;
constexpr int32 inner = kLeftW - 2 * margin;
constexpr int32 scales[] = {100, 75, 50};

size_t indexOf(SideView side) noexcept {
    return static_cast<size_t>(side);
}

template<class T>
void label(T* control, const std::string& text) {
    if (control->getText() != text) control->setText(text);
}

std::string displayName(const std::string& path) {
    const auto name = ExPath::baseName(path);
    return name.empty() ? path : std::string(name);
}

// Use line art so the icons do not depend on a particular symbol font.
class ActivityButton final : public ExXmlButton {
public:
    static ActivityButton* create(ExWidget* parent, SideView page, const char* title) {
        auto* b = new ActivityButton;
        b->setFlags(Ex_FreeMemory);
        b->uiInit(parent);
        b->page = page;
        b->setText(title);
        b->setFontSize(11);
        return b;
    }

private:
    SideView page = SideView::Files;

    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override {
        auto* const gc = &gl;
        const bool active = bg == activeColor;
        const bool hover = getFlags(Ex_PtrEntered) != 0U;
        const uint32 ink = active || hover ? white : 0xFFB3B3B3U;
        fillRoundRect(gc, rc, 0., hover ? 0xFF424242U : railColor);
        if (active) fillRoundRect(gc, {rc.x, rc.y, 3., rc.h}, 0., activeColor);
        const bool caption = rc.h >= 47.;
        const double cy = rc.y + (rc.h - (caption ? 15. : 0.)) * .5;
        gc->save();
        gc->translate(rc.x + rc.w * .5 - 12., std::floor(cy) - 12.);
        gc->setLineWidth(1.65);
        gc->setLineCap(ExglLineCap::Round);
        gc->setLineJoin(ExglLineJoin::Round);
        source(gc, ink);
        switch (page) {
            case SideView::Files:
                gc->moveTo(5., 18.); gc->lineTo(2., 18.); gc->lineTo(2., 2.);
                gc->lineTo(14., 2.); gc->lineTo(14., 4.);
                gc->moveTo(7., 6.); gc->lineTo(16., 6.); gc->lineTo(22., 12.);
                gc->lineTo(22., 22.); gc->lineTo(7., 22.); gc->closePath();
                gc->moveTo(16., 6.); gc->lineTo(16., 12.); gc->lineTo(22., 12.);
                break;
            case SideView::Search:
                gc->arc(14., 10., 8., 0., 6.2831853);
                gc->moveTo(8., 16.); gc->lineTo(2., 22.);
                break;
            case SideView::Widgets:
                gc->rectangle(2., 3., 8., 8.); gc->rectangle(2., 14., 8., 8.);
                gc->rectangle(13., 14., 8., 8.);
                gc->moveTo(17.5, 1.); gc->lineTo(23., 6.5);
                gc->lineTo(17.5, 12.); gc->lineTo(12., 6.5); gc->closePath();
                break;
            case SideView::Settings:
                for (int i = 0; i < 3; ++i) {
                    const double x = i == 1 ? 16. : 8., y = 5. + i * 7.;
                    gc->moveTo(2., y); gc->lineTo(x - 2.5, y);
                    gc->moveTo(x + 2.5, y); gc->lineTo(22., y);
                    gc->moveTo(x + 2.5, y); gc->arc(x, y, 2.5, 0., 6.2831853);
                }
                break;
            case SideView::Preview:
                gc->rectangle(1., 3., 22., 15.);
                gc->moveTo(12., 18.); gc->lineTo(12., 22.);
                gc->moveTo(7., 22.); gc->lineTo(17., 22.);
                gc->moveTo(10., 7.); gc->lineTo(15., 10.5); gc->lineTo(10., 14.); gc->closePath();
                break;
        }
        gc->stroke();
        gc->restore();
        if (caption) drawText(gl, text, {rc.x, rc.y + rc.h - 21., rc.w, 16.}, ExAlignCenter, ExAlignMiddle, ink);
    }
};

class DocumentTab final : public ExXmlButton {
public:
    static DocumentTab* create(ExBasic* parent, bool source) {
        auto* tab = new DocumentTab;
        tab->setFlags(Ex_FreeMemory);
        tab->uiInit(parent);
        tab->isSource = source;
        tab->setFontSize(13);
        tab->setBg(source ? cBar : cDesign);
        return tab;
    }

private:
    bool isSource = false;

    void drawTitle(ExglCtx& gl, const ExglCtx::Rect& box, uint32 color) const {
        if (text.empty() || box.w <= 0.) return;
        auto* const gff = fontFace();
        if (!gff) return;
        gl.set_font(gff, fontPx());
        ExTextLayout line;
        if (!line.shape(&gl, text)) return;
        if (line.width() > box.w && exEllipsizeText(&gl, line, text, box.w, "...").empty()) return;
        exDrawText(&gl, line, box, ExglText::Left | ExglText::VCenter, [&] { source(&gl, color); });
    }

    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override {
        const bool active = bg == cDesign;
        const bool hover = getFlags(Ex_PtrEntered) != 0;
        fillRoundRect(&gl, rc, 0., active || !hover ? bg : cButton);
        if (active) fillRoundRect(&gl, {rc.x, rc.y, rc.w, 2.}, 0., activeColor);
        drawText(gl, isSource ? "</>" : "UI", {rc.x + 6., rc.y, 24., rc.h}, ExAlignCenter, ExAlignMiddle,
                 isSource ? 0xFF4EC9B0U : cSet, 12.);
        const ExglCtx::Rect title{rc.x + 35., rc.y, rc.w - (isSource ? 61. : 40.), rc.h};
        gl.save();
        gl.rectangle(title.x, title.y, title.w, title.h);
        gl.clip();
        drawTitle(gl, title, active || hover ? white : cDim);
        gl.restore();
        if (isSource) drawText(gl, "×", {rc.x + rc.w - 24., rc.y, 24., rc.h},
                               ExAlignCenter, ExAlignMiddle, cText, 16.);
    }

    uint32 onInput(ExCbInfo* info) override {
        if (isSource && info->type == Ex_CbActivate && info->exmsg &&
            info->exmsg->message == WM_LBUTTONUP && localX(info) >= getW() - 24) {
            emit(ExEvent::Click, 1);
            return Ex_Break;
        }
        return ExXmlButton::onInput(info);
    }
};

} // namespace

void EditorView::buildWorkbench() {
    const int32 height = winH - kMenuH - kStatusH;
    auto* rail = ExPanel::create(chromeRoot);
    rail->setGeometry(0, kMenuH, kRailW, height);
    rail->setAnchor(ExAnchorLeft | ExAnchorTop | ExAnchorBottom);
    rail->setBg(railColor);
    const char* names[] = {"파일", "검색", "위젯", "설정", "미리보기"};
    for (size_t i = 0; i < activities.size(); ++i) {
        const auto page = static_cast<SideView>(i);
        auto* button = ActivityButton::create(rail, page, names[i]);
        activities[i] = button;
        button->on(ExEvent::Click, [this, page](ExBasic&, int32) {
            if (side == page && sideVisible && !(textMode && page >= SideView::Widgets)) {
                if (!commitFocused()) return;
                sideVisible = false;
                layoutWorkbench();
            } else {
                showSide(page);
            }
        });
        if (page == SideView::Widgets) {
            panes[i] = pnlLeft;
            continue;
        }
        auto* pane = ExPanel::create(chromeRoot);
        panes[i] = pane;
        pane->setBg(cPanel);
        pane->setGeometry(kRailW, kMenuH, kLeftW, height);
        pane->setAnchor(ExAnchorLeft | ExAnchorTop | ExAnchorBottom);
        pane->setVisible(false);
    }
    buildFilePane();
    buildSettingsPane();
    buildPreviewPane();
    for (auto* list : {fileList, hitList, moduleList}) {
        list->on(ExEvent::Click, [this, list](ExBasic&, int32 i) { openSideItem(list, i); });
    }
    designTab = DocumentTab::create(pnlTool, false);
    designTab->on(ExEvent::Click, [this](ExBasic&, int32) { showDesigner(); });
    textTab = DocumentTab::create(pnlTool, true);
    textTab->on(ExEvent::Click, [this](ExBasic&, int32 close) {
        if (close) closeText();
        else if (!textEditor->path().empty()) openText(textEditor->path());
        else if (commitFocused()) activateText();
    });
    textEditor = TextEditor::create(chromeRoot);
    textEditor->setVisible(false);
    textEditor->onEdit = [this]() { confirmPending.clear(); };
    textEditor->onError = [this](const std::string& error) { status(error, true); };
}

void EditorView::buildFilePane() {
    auto* pane = panes[indexOf(SideView::Files)];
    mkLabel(pane, margin, 6, inner, 24, "파일 탐색기", cText);
    const auto action = [&](int x, int w, const char* text, auto run) {
        auto* b = mkButton(pane, x, 39, w, 26, text, cButton, 12);
        b->on(ExEvent::Click, [run](ExBasic&, int32) { run(); });
    };
    action(12, 44, "상위", [this] { browse(ExPath::join(workDir, "..")); });
    action(60, 62, "새로고침", [this] { refreshFiles(); });
    action(126, 44, "열기", [this] { cmdOpen(); });
    action(174, 58, "새 파일", [this] { newText(); });
    folderLabel = mkLabel(pane, margin, 72, inner, 26, "", cSet);
    fileList = WorkList::create(pane, 102, 26);

    pane = panes[indexOf(SideView::Search)];
    searchHeading = mkLabel(pane, margin, 6, inner, 24, "폴더 검색", cText);
    queryField = EdField::create(pane, this);
    queryField->setGeometry(margin, 39, inner - 57, 28);
    queryField->setPlaceholder("검색어 입력");
    auto* find = mkButton(pane, 181, 39, 51, 28, "검색", cAccent);
    find->on(ExEvent::Click, [this](ExBasic&, int32) {
        if (textSearch) findText(false, false);
        else search(queryField->getText());
    });
    searchScope = mkLabel(pane, margin, 74, inner, 20, "", cDim, 12);
    resultLabel = mkLabel(pane, margin, 96, inner, 25, "하위 폴더를 포함합니다.", cSet, 12);
    hitList = WorkList::create(pane, 124, 48);
    replacePanel = ExPanel::create(pane);
    replacePanel->setGeometry(margin, 74, inner, 164);
    replacePanel->setBg(cPanel);
    replacement = EdField::create(replacePanel, this);
    replacement->setGeometry(0, 0, inner, 28);
    replacement->setPlaceholder("바꿀 내용");
    const auto command = [&](int x, int y, int w, const char* name, auto run) {
        auto* button = mkButton(replacePanel, x, y, w, 27, name, cButton, 12);
        button->on(ExEvent::Click, [button, run](ExBasic&, int32) { run(button); });
    };
    command(0, 36, 106, "이전", [this](auto*) { findText(true, false); });
    command(112, 36, 106, "다음", [this](auto*) { findText(false, false); });
    command(0, 69, 106, "바꾸기", [this](auto*) { findText(false, true); });
    command(112, 69, 106, "모두 바꾸기", [this](auto*) { findText(false, true, true); });
    const auto option = [&](int x, const char* name, bool& active) {
        command(x, 102, 70, name, [&active](auto* button) {
            active = !active;
            button->setBg(active ? cAccent : cButton);
        });
    };
    option(0, "대소문자", searchOptions.matchCase);
    option(74, "단어", searchOptions.wholeWord);
    option(148, "정규식", searchOptions.regex);
    command(0, 135, inner, "폴더 검색으로 전환", [this](auto*) { showSide(SideView::Search); });
    replacePanel->setVisible(false);
}

void EditorView::buildSettingsPane() {
    auto* pane = panes[indexOf(SideView::Settings)];
    mkLabel(pane, margin, 6, inner, 24, "프로젝트 설정", cText);
    projectLabel = mkLabel(pane, margin, 38, inner, 23, "", cSet);
    mkLabel(pane, margin, 70, inner, 20, "제목", cDim, 12);
    titleField = EdField::create(pane, this);
    titleField->setGeometry(margin, 94, inner, 27);
    titleField->onCommit = [this](const std::string& value) {
        if (project) {
            project->title = value;
            confirmPending.clear();
        } else {
            std::string error;
            if (!ed.setAttr({}, "title", value, error)) {
                status(error, true);
                return false;
            }
            edited();
        }
        status("제목을 변경했습니다. Ctrl+S로 저장하세요.");
        return true;
    };
    const auto dimension = [this, pane](int32 x, const char* title, const char* attr) {
        mkLabel(pane, x, 131, 102, 20, title, cDim, 12);
        auto* f = EdField::create(pane, this);
        f->setGeometry(x, 155, 105, 27);
        f->onCommit = [this, attr](const std::string& value) {
            std::string error;
            if (value.empty() || !ed.setAttr({}, attr, value, error)) {
                status("화면 크기는 1~32767의 정수로 입력하세요.", true);
                return false;
            }
            edited();
            status("화면 크기를 변경했습니다. Ctrl+S로 저장하세요.");
            return true;
        };
        return f;
    };
    widthField = dimension(margin, "화면 너비", "w");
    heightField = dimension(127, "화면 높이", "h");
    auto* save = mkButton(pane, margin, 195, 105, 28, "저장", cAccent);
    save->on(ExEvent::Click, [this](ExBasic&, int32) { cmdSave(); });
    auto* load = mkButton(pane, 127, 195, 105, 28, "프로젝트 열기");
    load->on(ExEvent::Click, [this](ExBasic&, int32) { cmdOpen(); });
    startupLabel = mkLabel(pane, margin, 235, inner, 26, "", cDim, 12);
    moduleList = WorkList::create(pane, 268, 28);
}

void EditorView::openSideItem(ExListBox* list, int32 index, bool enter) {
    if (index < 0 || index >= list->getItemCount()) return;
    // A double click must never count as confirmation to discard edits.
    if (!enter) confirmPending.clear();
    const auto i = static_cast<size_t>(index);
    if (list == fileList && i < entries.size()) {
        const auto entry = entries[i];
        if (entry.directory) browse(entry.path);
        else chooseFile(entry.path);
    } else if (list == hitList && i < matches.size()) {
        const auto& hit = matches[i];
        if (!enter && textEditor->isDirty() && !sameWorkFile(hit.path, textEditor->path())) {
            confirmPending = "search";
            host.window()->giveFocus(list);
            status("현재 편집 내용을 유지하고 검색 결과를 열려면 Enter를 눌러주세요.", true);
            return;
        }
        openText(hit.path, hit.line, hit.column);
    } else if (list == moduleList && project && i < project->modules.size()) {
        cmdSwitchModule(project->modules[i].id);
    }
    if (!confirmPending.empty()) {
        host.window()->giveFocus(list);
        status("저장하지 않은 변경 사항이 있습니다. 버리고 열려면 Enter, 취소하려면 Esc를 누르세요.", true);
    }
}

void EditorView::updateSettings() {
    label(projectLabel, project ? displayName(project->path) : displayName(ed.getPath()));
    const auto update = [this](EdField* field, const std::string& value) {
        if (focus != field && field->getText() != value) field->setText(value);
    };
    update(titleField, project ? project->title : UiEditor::attr(ed.root(), "title"));
    update(widthField, UiEditor::attr(ed.root(), "w"));
    update(heightField, UiEditor::attr(ed.root(), "h"));
    label(startupLabel, project ? "시작 윈도우   " + project->startup : "단일 화면 문서");
    std::vector<std::string> modules;
    int32 active = -1;
    if (project) {
        for (const auto& module : project->modules) {
            if (module.id == activeModule) active = static_cast<int32>(modules.size());
            modules.push_back(module.id + (module.kind == ExProjectModule::Window ? "   ·   Window" : "   ·   Dialog"));
        }
    }
    static_cast<WorkList*>(moduleList)->populate(std::move(modules));
    moduleList->setSelected(active);
}

void EditorView::buildPreviewPane() {
    auto* pane = panes[indexOf(SideView::Preview)];
    mkLabel(pane, margin, 6, inner, 24, "미리보기", cText);
    previewLabel = mkLabel(pane, margin, 40, inner, 25, "", cSet);
    previewSize = mkLabel(pane, margin, 66, inner, 24, "", cDim);
    mkLabel(pane, margin, 104, inner, 20, "화면 크기", cDim, 12);
    for (size_t i = 0; i < scaleButtons.size(); ++i) {
        auto* b = mkButton(pane, margin + int32(i) * 75, 130, 70, 28, std::to_string(scales[i]) + "%");
        b->on(ExEvent::Click, [this, i](ExBasic&, int32) { setPreviewScale(scales[i]); });
        scaleButtons[i] = b;
    }
    previewToggle = mkButton(pane, margin, 176, inner, 30, "", cAccent);
    previewToggle->on(ExEvent::Click, [this](ExBasic&, int32) { cmdTest(!testMode); });
    mkLabel(pane, margin, 218, inner, 20, "화면을 조작하면 아래 상태 표시줄에", cDim, 12);
    mkLabel(pane, margin, 238, inner, 20, "이벤트와 연결된 함수가 표시됩니다.", cDim, 12);
}

int32 EditorView::contentLeft() const noexcept {
    return kRailW + (sideVisible ? kLeftW : 0);
}

ExListBox* EditorView::sideList() const noexcept {
    if (!sideVisible) return nullptr;
    switch (side) {
        case SideView::Files: return fileList;
        case SideView::Search: return hitList;
        case SideView::Widgets: return lstTree;
        case SideView::Settings: return moduleList;
        case SideView::Preview: return nullptr;
    }
    return nullptr;
}

void EditorView::layoutTools(int32 width) {
    // Keep the document tabs and most used commands when the window narrows.
    const int32 tabW = std::clamp(width / (hasText ? 5 : 3), 72, 156);
    designTab->setGeometry(0, 0, tabW, kToolH);
    textTab->setGeometry(tabW + 1, 0, tabW, kToolH);
    textTab->setVisible(hasText);
    int32 left = (hasText ? 2 : 1) * (tabW + 1);
    tabIndices.clear();
    for (size_t i = 1; i < tabs.size() && left + tabW + 150 < width; ++i) {
        const auto index = (currentTab + i) % tabs.size();
        const auto slot = tabIndices.size();
        if (slot == tabButtons.size()) {
            auto* button = DocumentTab::create(pnlTool, true);
            tabButtons.push_back(button);
            button->on(ExEvent::Click, [this, slot](ExBasic&, int32 close) {
                if (slot < tabIndices.size() && selectTextTab(tabIndices[slot]) && close) closeText();
            });
        }
        tabIndices.push_back(index);
        auto* button = tabButtons[slot];
        const auto& doc = *tabs[index].doc;
        label(button, (doc.isDirty() ? "●  " : "") + (doc.path().empty() ? std::string("새 파일") : displayName(doc.path())));
        button->setGeometry(left, 0, tabW, kToolH);
        button->setVisible(true);
        left += tabW + 1;
    }
    for (size_t i = tabIndices.size(); i < tabButtons.size(); ++i) tabButtons[i]->setVisible(false);
    for (auto& pair : toolButtons) pair.second->setVisible(false);
    int32 right = width - 8;
    const auto place = [&](const char* name, int32 w, int32 room = 0) {
        if (right - left < w + room) return;
        right -= w;
        auto* b = toolButton(name);
        b->setGeometry(right, 6, w, 28);
        b->setVisible(true);
        right -= 3;
    };
    if (!textMode) {
        place("테스트", 72);
        place("코드 생성", 68, 145);
    }
    place("저장", 46);
    place("열기", 46, 16);
    place("다른 이름", 72, 630);
    if (!textMode && right - left > 185) {
        right -= 92;
        cbPreview->setGeometry(right, 6, 86, 28);
        cbPreview->setVisible(true);
        right -= 6;
        place("격자/스냅", 70, 230);
    } else cbPreview->setVisible(false);
    place("다시 실행", 68, 216);
    place("실행 취소", 68, 148);
    if (!textMode && right - left >= 560) {
        place("수평분배", 62);
        place("좌정렬", 54);
        place("뒤로", 44);
        place("앞으로", 52);
        place("삭제", 46);
        place("복제", 46);
    }
    fldPath->setGeometry(left + 10, 6, std::max(1, right - left - 20), 28);
    fldPath->setVisible(right - left > 96);
    fldPath->setEnabled(!textMode && !project);
}

void EditorView::layoutWorkbench() {
    const int32 h = std::max(1, winH - kMenuH - kStatusH);
    const int32 step = std::min(66, h / int32(activities.size()));
    const int32 left = contentLeft();
    for (size_t i = 0; i < activities.size(); ++i) {
        const bool selected = sideVisible && indexOf(side) == i;
        activities[i]->setGeometry(0, step * int32(i), kRailW, step);
        activities[i]->setBg(selected ? activeColor : railColor);
        panes[i]->setVisible(selected);
    }
    const int32 width = std::max(1, winW - left);
    const int32 height = std::max(1, h - kToolH);
    const bool inspector = !textMode && width >= kRightW + 300;
    pnlTool->setGeometry(left, kMenuH, width, kToolH);
    layoutTools(width);
    pnlRight->setVisible(inspector);
    pnlDesign->setGeometry(left, kChromeTop, inspector ? width - kRightW : width, height);
    pnlDesign->setVisible(!textMode);
    textEditor->setGeometry(left, kChromeTop, width, height);
    textEditor->setVisible(textMode);
    lblPosition->setVisible(winW >= 530);
    if (focus && !ExFocusScope::available(*chromeRoot, focus)) (void)commitFocused();
}

void EditorView::updateWorkbench() {
    label(designTab, (isDirty() ? "●  " : "") + displayName(ed.getPath()));
    if (hasText) {
        const std::string file = textEditor->path().empty() ? "새 텍스트 파일" : displayName(textEditor->path());
        const auto index = tabs.size() > 1 ? std::to_string(currentTab + 1) + "/" + std::to_string(tabs.size()) + " " : "";
        label(textTab, index + (textEditor->isDirty() ? "●  " : "") + file);
    }
    if (side == SideView::Preview) {
        label(previewLabel, testProject ? testProject->startup : displayName(ed.getPath()));
        const ExWidget* root = projectTestHost ? projectTestHost : designHost;
        label(previewSize, std::to_string(root->area.w) + " × " + std::to_string(root->area.h) + " px");
        label(previewToggle, testMode ? "편집으로 돌아가기   Ctrl+T" : "테스트 시작   Ctrl+T");
        for (size_t i = 0; i < scaleButtons.size(); ++i) {
            const auto color = previewScale == scales[i] ? cAccent : cButton;
            if (scaleButtons[i]->getBg() != color) scaleButtons[i]->setBg(color);
        }
    }
    const std::string info = textMode
        ? "Ln " + std::to_string(textEditor->line()) + ", Col " + std::to_string(textEditor->column()) + "      " + textEditor->document()->encoding()
        : std::to_string(screenW) + " × " + std::to_string(screenH) + "      " + std::to_string(previewScale) + "%      XML";
    label(lblPosition, info);
    const uint32 bg = statusErr ? 0xFFA1260DU : cAccent;
    if (lblPosition->getBg() != bg) lblPosition->setBg(bg);
}

void EditorView::showSide(SideView page) {
    if (dialogOpen() || !commitFocused()) return;
    if (auto* combo = openCombo()) combo->close();
    if (page >= SideView::Widgets) {
        showDesigner();
        if (textMode) return;
    }
    if (testMode && page != SideView::Preview) cmdTest(false);
    if (armedClass && page != SideView::Widgets) arm(nullptr);
    side = page;
    sideVisible = true;
    layoutWorkbench();
    switch (side) {
        case SideView::Files:
            refreshFiles();
            if (textMode && !textEditor->path().empty()) status(textEditor->path());
            break;
        case SideView::Search:
            setTextSearch(false);
            label(searchScope, workDir);
            focusField(queryField);
            break;
        case SideView::Settings: updateSettings(); break;
        case SideView::Preview: cmdTest(true); break;
        case SideView::Widgets: updatePalette(); break;
    }
}

void EditorView::refreshFiles() {
    (void)browse(workDir);
}

bool EditorView::browse(const std::string& path) {
    std::string error;
    std::vector<WorkEntry> files;
    if (!listWorkFiles(path, files, error)) {
        status(error, true);
        return false;
    }
    std::error_code ec;
    const auto dir = std::filesystem::canonical(std::filesystem::u8path(path), ec);
    const auto next = ec ? path : dir.generic_u8string();
    if (workDir != next) {
        matches.clear();
        static_cast<WorkList*>(hitList)->populate({});
        label(resultLabel, "하위 폴더를 포함합니다.");
    }
    workDir = next;
    entries = std::move(files);
    label(searchScope, workDir);
    label(folderLabel, displayName(workDir) + "    " + std::to_string(entries.size()));
    static_cast<WorkList*>(fileList)->populateFiles(entries);
    const auto& current = textMode ? textEditor->path() : ed.getPath();
    const auto name = ExPath::baseName(current);
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].name == name && sameWorkFile(entries[i].path, current)) {
            fileList->setSelected(static_cast<int32>(i));
            break;
        }
    }
    status(error.empty() ? workDir : error, !error.empty());
    return true;
}

void EditorView::search(const std::string& query) {
    std::string error;
    matches.clear();
    const bool ok = searchWorkFiles(workDir, query, matches, error);
    std::vector<std::string> rows, details;
    for (const auto& hit : matches) {
        rows.push_back(displayName(hit.path) + "   " + std::to_string(hit.line) + ":" + std::to_string(hit.column));
        details.push_back(hit.preview);
    }
    static_cast<WorkList*>(hitList)->populate(std::move(rows), std::move(details));
    label(resultLabel, "검색 결과   " + std::to_string(matches.size()) + "개");
    status(error.empty() ? workDir + "   ·   " + resultLabel->getText() : error, !ok);
}

bool EditorView::ownsDesignPath(const std::string& path) const {
    if (path.empty() || untitled) return false;
    if (sameWorkFile(path, ed.getPath())) return true;
    if (!project) return false;
    if (sameWorkFile(path, project->path)) return true;
    for (const auto& module : project->modules) {
        if (sameWorkFile(module.path, path)) return true;
    }
    return false;
}

bool EditorView::canSaveDesign(const std::string& path) {
    for (const auto& tab : tabs) {
        if (!tab.doc->isDirty() || (!sameWorkFile(path, tab.doc->path()) &&
            !(project && ownsDesignPath(tab.doc->path())))) continue;
        status("같은 파일의 텍스트 변경 사항을 먼저 저장하거나 닫으세요.", true);
        return false;
    }
    return true;
}

void EditorView::showDesigner() {
    if (!textMode || dialogOpen() || !commitFocused()) return;
    for (const auto& tab : tabs) {
        if (!tab.doc->isDirty() || !ownsDesignPath(tab.doc->path())) continue;
        status("같은 화면을 설계하려면 텍스트 변경 사항을 먼저 저장하거나 닫으세요.", true);
        return;
    }
    textMode = false;
    if (textSearch) setTextSearch(false);
    fldPath->setText(ed.getPath());
    designTab->setBg(cDesign);
    textTab->setBg(cBar);
    layoutWorkbench();
    status(ed.getPath());
}

void EditorView::refreshText() {
    for (const auto& tab : tabs) {
        if (tab.doc->isDirty() || !ownsDesignPath(tab.doc->path())) continue;
        std::string err;
        const auto& path = tab.doc->path();
        if (!(tab.doc == textEditor->document() ? textEditor->loadFile(path, err) : tab.doc->loadFile(path, err)))
            status(err, true);
    }
}

void EditorView::activateText() {
    if (ownsDesignPath(textEditor->path()) && isDirty()) {
        status("같은 파일을 텍스트로 편집하려면 화면 설계를 먼저 저장하세요.", true);
        return;
    }
    if (testMode) cmdTest(false);
    if (armedClass) arm(nullptr);
    if (side >= SideView::Widgets) showSide(SideView::Files);
    hasText = true;
    textMode = true;
    designTab->setBg(cBar);
    textTab->setBg(cDesign);
    fldPath->setText(textEditor->path());
    layoutWorkbench();
    host.window()->giveFocus(textEditor);
    status(textEditor->path().empty() ? "새 텍스트 파일    Ctrl+S로 저장하세요." : textEditor->path());
}

bool EditorView::replaceText(const std::string& next) {
    if (dialogOpen() || !commitFocused()) return false;
    const auto action = "text:" + next;
    if (textEditor->isDirty() && confirmPending != action) {
        confirmPending = action;
        status("저장하지 않은 텍스트가 있습니다. 같은 명령을 한 번 더 실행하면 버립니다.", true);
        return false;
    }
    confirmPending.clear();
    return true;
}

void EditorView::newText() {
    if (dialogOpen() || !commitFocused()) return;
    auto doc = std::make_shared<ExTextDocument>();
    doc->setByteLimit(textFileLimit);
    addTextTab({doc, {}});
}

void EditorView::closeText() {
    if (!hasText || !replaceText("close")) return;
    tabs.erase(tabs.begin() + currentTab);
    hasText = !tabs.empty();
    if (hasText) {
        currentTab = std::min(currentTab, tabs.size() - 1);
        textEditor->setDocument(tabs[currentTab].doc);
        textEditor->restoreView(tabs[currentTab].view);
        if (textMode) activateText();
    } else {
        currentTab = 0;
        textEditor->setDocument({});
    }
    if (textMode && !dirtyTabs()) showDesigner();
    layoutWorkbench();
    checkpointText();
}

bool EditorView::openText(const std::string& path, int32 line, int32 column) {
    return openEncodedText(path, line, column, "");
}

bool EditorView::openEncodedText(const std::string& path, int32 line, int32 column, const std::string& encoding) {
    if (dialogOpen() || !commitFocused()) return false;
    if (ownsDesignPath(path) && (isDirty() || !encoding.empty())) {
        status("설계 문서는 저장한 뒤 UTF-8로 열어주세요.", true);
        return false;
    }
    const size_t index = tabFor(path);
    if (index != tabs.size()) {
        if (!encoding.empty() && tabs[index].doc->encoding() != encoding) {
            status("인코딩을 변경하려면 열려 있는 탭을 먼저 닫아주세요.", true);
            return false;
        }
        if (!selectTextTab(index)) return false;
    } else {
        auto doc = std::make_shared<ExTextDocument>();
        doc->setByteLimit(textFileLimit);
        std::string err;
        if (!doc->loadFile(path, err, encoding)) {
            status(err, true);
            return false;
        }
        addTextTab({doc, {}});
    }
    if (line > 0) textEditor->goTo(line, column);
    return true;
}

bool EditorView::chooseFile(const std::string& path) {
    if (dialogOpen() || !commitFocused()) return false;
    const auto extension = ExPath::extension(path);
    if (extension != "xml" && extension != "XML") return openText(path);
    ExXmlError parseError;
    auto root = ExXml::parseFile(path, parseError);
    if (!root || (root->name != "Screen" && root->name != "Project")) return openText(path);
    if (!canSaveDesign(path) || !confirmDiscard(("open:" + path).c_str())) return false;
    return openFile(path);
}

void EditorView::saveTextAs(const std::string& encoding) {
    const auto initial = textEditor->path().empty() ? ExPath::join(workDir, "untitled.txt") : textEditor->path();
    if (!fileDlg.start(true, initial, [this, encoding](FileDialog::Result result, const std::string& name) {
        if (result != FileDialog::Result::Cancel) saveText(name, result == FileDialog::Result::Overwrite, encoding);
        else status("저장을 취소했습니다.");
    }, "")) status("저장 대화상자를 열 수 없습니다.", true);
}

bool EditorView::saveText(const std::string& path, bool overwrite, const std::string& encoding) {
    const auto tab = tabFor(path);
    if (tab != tabs.size() && tab != currentTab) {
        status("다른 탭에 열린 파일입니다.", true);
        return false;
    }
    std::string error;
    const bool reload = ownsDesignPath(path);
    if (reload) {
        if ((encoding.empty() ? textEditor->document()->encoding() : encoding).find("UTF-8") != 0) {
            status("설계 문서는 UTF-8로 저장해주세요.", true);
            return false;
        }
        if (isDirty()) {
            status("같은 문서의 설계가 변경되었습니다. 텍스트를 다른 이름으로 저장하세요.", true);
            return false;
        }
        // Never invalidate the mounted document. Check links against the edited
        // source before committing either a manifest or one of its screens.
        if (project) {
            if (!checkManifest()) return false;
            ExProject checked;
            const auto& xml = sameWorkFile(path, project->path) ? textEditor->text() : manifestOnDisk;
            const std::string baseDir(ExPath::dirName(project->path));
            if (!ExProject::parse(xml, project->path, checked, error, [&](const std::string& file, std::string& data) {
                    const auto resolved = ExModel::resolve(baseDir, file);
                    if (!sameWorkFile(path, resolved)) return readDesignFile(resolved, data);
                    data = textEditor->text();
                    return true;
                })) {
                status(error, true);
                return false;
            }
        } else {
            ExModel checked;
            if (!ExModel::parseString(textEditor->text(), ed.baseDir(), checked)) {
                status(checked.report(), true);
                return false;
            }
        }
    }
    if (!textEditor->saveFile(path, error, overwrite, encoding)) {
        status(error, true);
        return false;
    }
    confirmPending.clear();
    watchText();
    checkpointText();
    if (reload) {
        const auto manifest = project ? project->path : ed.getPath();
        const auto module = activeModule;
        if (!openFile(manifest)) return false;
        if (project && project->module(module)) cmdSwitchModule(module);
        activateText();
    }
    fldPath->setText(textEditor->path());
    if (side == SideView::Files) refreshFiles();
    status("저장했습니다.  " + textEditor->path());
    return true;
}

void EditorView::changeFontSize(int32 step) {
    if (textMode && !dialogOpen()) {
        textEditor->setEditorFontSize(step ? textEditor->getFontSize() + step : TextEditor::defaultFontSize);
        status("텍스트 글자 크기 " + std::to_string(textEditor->getFontSize()) + " px   ·   기본값 Ctrl+0");
        return;
    }
    const int32 next = step ? std::clamp(fontOffset + step, -3, 3) : 0;
    if (next != fontOffset) {
        if (auto* combo = openCombo()) combo->close();
        // The preview and its widgets use the sizes specified by the document.
        for (auto* child = chromeRoot->getChildHead(); child; child = child->getBroNext()) {
            if (child == pnlDesign || child == textEditor || !ExIsBase<ExBasic>(child)) continue;
            // Batch the labels in each pane before individual font updates
            // fragment the frame's region into hundreds of small rectangles.
            if (child->getChildHead() && child->isFlagVisible()) (void)child->damage(child->getBox());
            shiftFonts(static_cast<ExBasic*>(child), next - fontOffset);
        }
        fontOffset = next;
        fileDlg.setFontOffset(next);
    }
    status("빌더 글자 크기 " + std::to_string(kFontSize + fontOffset) + " px   ·   기본값 Ctrl+0");
}

bool EditorView::workbenchKey(const ExKey& k) {
    const bool ctrl = (k.mods & (ExModCtrl | ExModAlt)) == ExModCtrl && k.text.empty();
    const bool shift = (k.mods & ExModShift) != 0U;
    if (ctrl && k.code == ExKeyCode::Tab && !tabs.empty()) {
        selectTextTab((currentTab + (shift ? tabs.size() - 1 : 1)) % tabs.size());
        return true;
    }
    if (ctrl && k.code == ExKeyCode::Char) {
        switch (k.ch) {
            case U'f':
                if (textMode && !shift) setTextSearch(true);
                else showSide(SideView::Search);
                return true;
            case U'h': if (textMode) { setTextSearch(true, true); return true; } break;
            case U'p': if (textMode) { printText(); return true; } break;
            case U'g': if (textMode) { findText(shift, false); return true; } break;
            case U'o': cmdOpen(); return true;
            case U'n': shift ? newText() : cmdNew(); return true;
            case U'w': closeText(); return true;
            case U's':
                if (commitFocused()) shift ? cmdSaveAs() : cmdSave();
                return true;
            case U't':
                if (shift) break; // Ctrl+Shift+T aligns the selection
                if (textMode || (!testMode && side == SideView::Settings)) showSide(SideView::Preview);
                else cmdTest(!testMode);
                return true;
        }
    }
    if (focus && ctrl && k.code == ExKeyCode::Char && k.ch == U'u') {
        focus->selectAll();
        focus->backspace();
        return true;
    }
    if (textSearch && (focus == queryField || focus == replacement)) {
        if (k.code == ExKeyCode::Escape) {
            commitFocused();
            host.window()->giveFocus(textEditor);
            return true;
        }
        if (k.code == ExKeyCode::Tab) {
            focusField(focus == queryField ? replacement : queryField);
            return true;
        }
        if (k.code == ExKeyCode::Return) {
            findText(shift, focus == replacement, ctrl && focus == replacement);
            return true;
        }
    }
    if (focus == queryField && k.code == ExKeyCode::Return) {
        if (commitFocused()) {
            search(queryField->getText());
            if (!matches.empty()) {
                hitList->setSelected(0);
                host.window()->giveFocus(hitList);
            }
        }
        return true;
    }
    if (focus) return false;
    if (auto* list = sideList(); list && list != lstTree && host.window()->getFocused() == list && !ctrl) {
        if (k.code == ExKeyCode::Return) {
            openSideItem(list, list->getSelected(), true);
            return true;
        }
        if (!confirmPending.empty()) {
            confirmPending.clear();
            status("열기를 취소했습니다.");
        }
        if (k.code == ExKeyCode::Escape) {
            if (textMode) host.window()->giveFocus(textEditor);
            else host.window()->giveFocus(nullptr);
            return true;
        }
        (void)ExHost::dispatchKeyTo(*panes[indexOf(side)], k);
        return true;
    }
    if (!textMode) return false;
    if (host.window()->getFocused() != textEditor) host.window()->giveFocus(textEditor);
    if (textEditor->key(k)) confirmPending.clear();
    return true;
}

void EditorView::setTextSearch(bool active, bool replace) {
    if (active) {
        if (!textMode || dialogOpen() || !commitFocused()) return;
        showSide(SideView::Search);
    }
    textSearch = active;
    searchHeading->setText(active ? "현재 문서 찾기 · 바꾸기" : "폴더 검색");
    searchScope->setVisible(!active);
    resultLabel->setVisible(!active);
    hitList->setVisible(!active);
    replacePanel->setVisible(active);
    if (active) {
        const auto selection = textEditor->selection();
        const size_t lo = std::min(selection.anchor, selection.caret), hi = std::max(selection.anchor, selection.caret);
        if (lo < hi && hi - lo <= 4096 && textEditor->text().find_first_of("\r\n", lo) >= hi)
            queryField->setText(textEditor->text().substr(lo, hi - lo));
        auto* field = replace && !queryField->getText().empty() ? replacement : queryField;
        focusField(field);
        field->selectAll();
    }
}

void EditorView::findText(bool previous, bool replace, bool all) {
    if (!textMode || dialogOpen()) return;
    const auto& query = queryField->getText();
    if (query.empty()) { setTextSearch(true); return; }
    std::string err;
    searchOptions.backward = previous;
    const auto& value = replacement->getText();
    if (all) {
        const auto count = textEditor->replaceAll(query, value, searchOptions, err);
        status(err.empty() ? "바꾼 항목 " + std::to_string(count) + "개" : err, !err.empty());
        return;
    }
    const bool changed = replace && textEditor->replaceMatch(query, value, searchOptions, err);
    if (!err.empty()) { status(err, true); return; }
    if (textEditor->find(query, searchOptions, err)) {
        status("검색 결과 " + std::to_string(textEditor->line()) + "행");
    } else if (changed && err.empty()) status("모든 항목을 바꿨습니다.");
    else status(err.empty() ? "일치하는 항목이 없습니다." : err, true);
}

void EditorView::openEncoded() {
    if (dialogOpen() || !commitFocused()) return;
    if (!fileDlg.start(false, workDir, [this](FileDialog::Result result, const std::string& path) {
        if (result != FileDialog::Result::Cancel) openEncodedText(path, 0, 1, "CP949");
    }, "")) status("파일 대화상자를 열 수 없습니다.", true);
}

void EditorView::printText() {
    if (!textMode || dialogOpen() || !commitFocused()) return;
    const auto initial = (textEditor->path().empty() ? ExPath::join(workDir, "untitled") : textEditor->path()) + ".pdf";
    if (!fileDlg.start(true, initial, [this](FileDialog::Result result, const std::string& path) {
        if (result == FileDialog::Result::Cancel) return;
        if ((ExPath::extension(path) != "pdf" && ExPath::extension(path) != "PDF") ||
            ownsDesignPath(path) || tabFor(path) != tabs.size()) {
            status("열려 있는 문서와 다른 PDF 파일 이름을 지정해주세요.", true);
            return;
        }
        std::string err;
        if (printTextPdf(textEditor->text(), ExRes::get().font(""), path,
                         result == FileDialog::Result::Overwrite, err)) status(path);
        else status(err, true);
    }, "pdf")) status("인쇄 대화상자를 열 수 없습니다.", true);
}
