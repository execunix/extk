/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// Screen designer, inspector and commands. See workbench.cpp for the
// activity bar, side views and coordination of design and text documents.

#include "editorstyle.h"
#include "editwin.h"
#include "builder.h"
#include "exprojectview.h"
#include "projectbuild.h"
#include <explat.h>

#include <algorithm>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace EditorStyle;

namespace {

bool isProjectFile(const std::string& path) {
    ExXmlError err;
    const auto root = ExXml::parseFile(path, err);
    return root != nullptr && root->name == "Project";
}

uint32 nodeFlags(const ExXmlNode* node, const ExProp& prop) {
    const std::string value = UiEditor::hasAttr(node, prop.name)
                                  ? UiEditor::attr(node, prop.name)
                                  : (prop.defval != nullptr ? prop.defval : "");
    ExValue parsed;
    std::string err;
    return exParseValue(prop, value, parsed, err) ? static_cast<uint32>(parsed.i) : 0U;
}

int32 snap(int32 v, bool enabled = true) noexcept {
    return enabled ? static_cast<int32>(std::lround(static_cast<double>(v) / kSnap)) * kSnap : v;
}

bool contains(const ExRect& r, int32 x, int32 y) noexcept {
    return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

bool extendsSelection(const ExCbInfo* input) noexcept {
    return input->exmsg != nullptr && (input->exmsg->wParam & (Ex_PtrModShift | Ex_PtrModCtrl)) != 0U;
}

// ListBox emits its row Click on release. Carry this gesture's press modifiers
// only while that synchronous callback runs, never from the latest native event.
class EditorTreeList final : public ExListBox {
public:
    static EditorTreeList* create(ExWidget* parent) {
        auto* tree = new EditorTreeList();
        (void)tree->setFlags(Ex_FreeMemory);
        tree->uiInit(parent);
        return tree;
    }

    bool extendsClick() const noexcept { return extendClick; }

protected:
    uint32 onInput(ExCbInfo* info) override {
        if (info->type == Ex_CbButPress) extendPress = extendsSelection(info);
        if (info->type != Ex_CbButRelease) return ExListBox::onInput(info);
        extendClick = extendPress;
        extendPress = false;
        const uint32 result = ExListBox::onInput(info);
        extendClick = false;
        return result;
    }

private:
    bool extendPress = false;
    bool extendClick = false;
};

ExRect intersect(const ExRect& a, const ExRect& b) {
    const int32 l = std::max(a.x, b.x);
    const int32 t = std::max(a.y, b.y);
    const int32 r = std::min(a.x + a.w, b.x + b.w);
    const int32 btm = std::min(a.y + a.h, b.y + b.h);
    return ExRect(l, t, std::max(0, r - l), std::max(0, btm - t));
}

std::string joinNames(const std::vector<std::string>& v) {
    std::string out;
    for (const std::string& s : v) {
        out += (out.empty() ? "" : ", ") + s;
    }
    return out;
}

} // namespace

// The menu bar owns input across the window while open. Its sibling draws
// below the strip without inheriting the strip's clip or intercepting input.
class EditorMenuBar final : public ExBasic {
    class PopupPainter final : public ExBasic {
        EditorMenuBar& owner;

    public:
        PopupPainter(ExWidget* parent, EditorMenuBar& menu) : owner(menu) {
            (void)setFlags(Ex_FreeMemory);
            uiInit(parent);
            setVisible(false);
        }

        bool isSelectable(const ExPoint&) noexcept override { return false; }
        void paint(ExglCtx& gl, const ExglCtx::Rect&) override { owner.paintPopup(gl); }
    };

public:
    struct Item {
        std::string label; // empty is a separator
        const char* shortcut = "";
        std::function<void()> action;
        std::function<bool()> allowed;
        std::function<bool()> checked;

        Item() = default;
        Item(std::string label, const char* shortcut, std::function<void()> run,
             std::function<bool()> allowed = {}, std::function<bool()> checked = {})
            : label(std::move(label)), shortcut(shortcut), action(std::move(run)), allowed(std::move(allowed)),
              checked(std::move(checked)) {}

        bool enabled() const { return action && (!allowed || allowed()); }
    };

    struct Group {
        const char* label;
        std::vector<Item> items;
    };

    static EditorMenuBar* create(ExWidget* parent, int32 w, int32 h, std::vector<Group> groups,
                                 std::function<void()> beforeOpen) {
        auto* menu = new EditorMenuBar();
        (void)menu->setFlags(Ex_FreeMemory | Ex_Selectable);
        menu->painter = new PopupPainter(parent, *menu);
        menu->uiInit(parent);
        menu->setFontSize(kFontSize);
        menu->windowH = h;
        menu->groups = std::move(groups);
        menu->beforeOpen = std::move(beforeOpen);
        menu->setGeometry(0, 0, w, kMenuH);
        return menu;
    }

    bool isOpen() const noexcept { return active >= 0; }

    void resize(int32 w, int32 h) {
        dismiss();
        windowH = h;
        setW(w);
    }

    bool isSelectable(const ExPoint& pt) noexcept override {
        // The strip starts at the window origin. Its extent can lag a resize
        // until the next render, even when the next pointer event is queued.
        if (getFlags(Ex_Exposed) || extent.empty()) {
            return ExBox(0, 0, getW(), kMenuH + select.b).contain(pt);
        }
        return isSelectContainPoint(pt);
    }

    void redrawPopup() {
        if (isOpen()) (void)painter->damage();
    }

    void dismiss() {
        if (!isOpen()) return;
        damageHeader(active);
        active = focusRow = pressedRow = -1;
        setSelect(ExBox(0));
        painter->setVisible(false);
    }

    void dispose() {
        (void)painter->destroy();
        (void)destroy();
    }

    bool key(const ExKey& key) {
        if (!isOpen()) return false;
        if ((key.mods & ExModCtrl) != 0U && key.code == ExKeyCode::Char) {
            dismiss();
            return false; // keep the builder's existing shortcut handling
        }
        const int count = static_cast<int>(groups.size());
        switch (key.code) {
            case ExKeyCode::Escape: dismiss(); break;
            case ExKeyCode::Left: show((active + count - 1) % count); break;
            case ExKeyCode::Right: show((active + 1) % count); break;
            case ExKeyCode::Up: step(-1); break;
            case ExKeyCode::Down: step(1); break;
            case ExKeyCode::Home: step(1, true); break;
            case ExKeyCode::End: step(-1, true); break;
            case ExKeyCode::Return: activate(focusRow); break;
            case ExKeyCode::Char:
                if (key.ch == ' ' || key.text == " ") activate(focusRow);
                break;
            default: break;
        }
        return true;
    }

protected:
    void textStyleChanged() override {
        ExBasic::textStyleChanged();
        redrawPopup();
    }

    void paint(ExglCtx& gl, const ExglCtx::Rect& rc) override {
        const auto rect = [&rc](const ExRect& r) {
            return ExglCtx::Rect(rc.x + r.x, rc.y + r.y, static_cast<float64>(r.w), static_cast<float64>(r.h));
        };
        fillRoundRect(&gl, rect(ExRect(0, 0, getW(), kMenuH)), 0., cPanel);
        fillRoundRect(&gl, rect(ExRect(0, kMenuH - 1, getW(), 1)), 0., cButton);
        drawLogo(gl, rect(ExRect(6, 5, kRailW - 12, 20)));
        for (int i = 0; i < static_cast<int>(groups.size()); ++i) {
            const auto h = rect(header(i));
            if (i == active || i == hoverHeader) {
                fillRoundRect(&gl, h, 3., i == active ? cAccent : cButton);
            }
            drawText(gl, groups[static_cast<size_t>(i)].label, h, ExAlignCenter, ExAlignMiddle, cText);
        }
        if (getW() > 650) {
            drawText(gl, "extkbldr", rect(ExRect(getW() - 150, 0, 134, kMenuH)), ExAlignRight, ExAlignMiddle, cDim);
        }
    }

    void paintPopup(ExglCtx& gl) {
        if (!isOpen()) return;
        const ExRect& box = popupBox;
        fillRoundRect(&gl, box, 4., cPanel);
        strokeRoundRect(&gl, box, 4., 1., cButton);
        const auto& rows = groups[static_cast<size_t>(active)].items;
        const ExRegion* const clip = gl.damage;
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const ExBox row = rowBox(i);
            if (clip && clip->contain(row) == Ex_OverlapOut) continue;
            const Item& item = rows[static_cast<size_t>(i)];
            const int32 y = row.t, h = row.height();
            if (item.label.empty()) {
                fillRoundRect(&gl, ExglCtx::Rect(box.x + 8, y + h / 2, box.w - 16, 1), 0., cButton);
            } else {
                // A short window can compress a row below the text height.
                auto* const gc = &gl;
                gc->save();
                gc->rectangle(row.l, y, row.width(), h);
                gc->clip();
                const bool enabled = item.enabled();
                if (enabled && i == focusRow) {
                    fillRoundRect(&gl, ExglCtx::Rect(box.x + 3, y, box.w - 6, h), 3., cAccent);
                }
                const int32 shortcutW = *item.shortcut != '\0' ? std::min(120, box.w / 2) : 0;
                const uint32 fg = enabled ? cText : 0xFF818691U;
                if (item.checked && item.checked()) {
                    // The default Korean font does not always include a check mark.
                    const double x = box.x + 14., cy = y + h * .5;
                    source(gc, fg);
                    gc->setLineWidth(1.8);
                    gc->moveTo(x - 5., cy);
                    gc->lineTo(x - 1., cy + 4.);
                    gc->lineTo(x + 6., cy - 4.);
                    gc->stroke();
                }
                drawText(gl, item.label, ExglCtx::Rect(box.x + 26, y, box.w - 34 - shortcutW, h),
                         ExAlignLeft, ExAlignMiddle, fg);
                if (shortcutW > 0) {
                    drawText(gl, item.shortcut, ExglCtx::Rect(box.x + box.w - shortcutW - 8, y, shortcutW, h),
                             ExAlignRight, ExAlignMiddle, enabled && i != focusRow ? cDim : fg);
                }
                gc->restore();
            }
        }
    }

    uint32 onInput(ExCbInfo* cbinfo) override {
        if (cbinfo->type == Ex_CbPtrLeave) {
            setHoverHeader(-1);
            return Ex_Continue;
        }
        if (cbinfo->type != Ex_CbPtrEnter && cbinfo->type != Ex_CbPtrMove &&
            cbinfo->type != Ex_CbButPress && cbinfo->type != Ex_CbButRelease) {
            return Ex_Continue;
        }
        const int32 x = localX(cbinfo), y = localY(cbinfo);
        const int h = headerAt(x, y);
        if (cbinfo->type == Ex_CbButPress) {
            pressedRow = -1;
            if (h >= 0) {
                setHoverHeader(h);
                if (active == h) dismiss();
                else show(h);
            } else if (isOpen()) {
                if (!contains(popupBox, x, y)) dismiss();
                else pressedRow = rowAt(x, y);
            }
        } else if (cbinfo->type == Ex_CbButRelease) {
            const int pressed = pressedRow;
            pressedRow = -1;
            if (pressed >= 0 && cbinfo->exmsg && !(cbinfo->exmsg->flag & Ex_PtrCancelled) &&
                pressed == rowAt(x, y)) activate(pressed);
        } else {
            setHoverHeader(h);
            if (isOpen() && h >= 0 && h != active) show(h);
            if (isOpen()) setFocusRow(rowAt(x, y));
        }
        return Ex_Continue;
    }

private:
    static constexpr int32 headerW = 68;
    static constexpr int32 headerX = kRailW;
    static constexpr int32 popupPad = 4;
    static constexpr int32 separatorH = 7;

    PopupPainter* painter = nullptr;
    ExRect popupBox{0, 0, 0, 0};
    std::vector<int32> rowEdges;
    int32 windowH = 0;
    int active = -1;
    int hoverHeader = -1;
    int focusRow = -1;
    int pressedRow = -1;
    std::vector<Group> groups;
    std::function<void()> beforeOpen;

    int32 headerWidth() const noexcept {
        return std::clamp((getW() - headerX) / static_cast<int32>(groups.size()), 1, headerW);
    }

    ExRect header(int i) const noexcept {
        const int32 w = headerWidth();
        return ExRect(headerX + i * w, 1, w, kMenuH - 2);
    }

    int headerAt(int32 x, int32 y) const noexcept {
        if (x < headerX) return -1;
        const int i = (x - headerX) / headerWidth();
        return i < static_cast<int>(groups.size()) && contains(header(i), x, y) ? i : -1;
    }

    void damageHeader(int i) {
        if (i >= 0) (void)damage(ExBox(header(i)));
    }

    void setHoverHeader(int i) {
        if (hoverHeader == i) return;
        damageHeader(hoverHeader);
        hoverHeader = i;
        damageHeader(hoverHeader);
    }

    // Share the same window coordinates for painting, hit testing and damage.
    void layoutPopup() {
        const auto& rows = groups[static_cast<size_t>(active)].items;
        const int32 count = static_cast<int32>(rows.size());
        const int32 separators = static_cast<int32>(std::count_if(rows.begin(), rows.end(),
            [](const Item& r) { return r.label.empty(); }));
        const int32 available = windowH - kMenuH - 3 * popupPad - separators * separatorH;
        const int32 rowH = std::clamp(available / std::max(1, count - separators), 1, 26);
        const int32 w = std::max(1, std::min(306, getW() - 2 * popupPad));
        const int32 x = std::max(popupPad, std::min(header(active).x, getW() - w - popupPad));
        rowEdges.clear();
        rowEdges.push_back(kMenuH + popupPad);
        for (const Item& item : rows) {
            rowEdges.push_back(rowEdges.back() + (item.label.empty() ? separatorH : rowH));
        }
        popupBox = ExRect(x, kMenuH, w, rowEdges.back() + popupPad - kMenuH);
        painter->setGeometry(x, kMenuH, w, popupBox.h);
    }

    ExBox rowBox(int i) const noexcept {
        const size_t index = static_cast<size_t>(i);
        return ExBox(popupBox.x, rowEdges[index], popupBox.x + popupBox.w, rowEdges[index + 1]);
    }

    int rowAt(int32 x, int32 y) const {
        if (!isOpen() || !contains(popupBox, x, y) || y < rowEdges.front() || y >= rowEdges.back()) return -1;
        const auto edge = std::upper_bound(rowEdges.begin(), rowEdges.end(), y);
        const size_t i = static_cast<size_t>(edge - rowEdges.begin() - 1);
        return groups[static_cast<size_t>(active)].items[i].enabled() ? static_cast<int>(i) : -1;
    }

    void setFocusRow(int i) {
        if (focusRow == i) return;
        if (focusRow >= 0) (void)painter->damage(rowBox(focusRow));
        focusRow = i;
        if (focusRow >= 0) (void)painter->damage(rowBox(focusRow));
    }

    void show(int i) {
        if (!isOpen()) {
            if (beforeOpen) beforeOpen();
            setSelect(ExBox(0, 0, 0, std::max(0, windowH - kMenuH)));
            if (getParent()->getChildTail() != this || getBroPrev() != painter) {
                painter->toFront();
                toFront();
            }
        }
        damageHeader(active);
        active = i;
        focusRow = pressedRow = -1;
        damageHeader(active);
        layoutPopup();
        painter->setVisible(true);
        redrawPopup();
    }

    void step(int delta, bool fromEdge = false) {
        const auto& items = groups[static_cast<size_t>(active)].items;
        const int count = static_cast<int>(items.size());
        int i = !fromEdge && focusRow >= 0 ? focusRow : (delta > 0 ? count - 1 : 0);
        for (int n = 0; n < count; ++n) {
            i = (i + delta + count) % count;
            if (items[static_cast<size_t>(i)].enabled()) {
                setFocusRow(i);
                return;
            }
        }
        setFocusRow(-1);
    }

    void activate(int row) {
        if (!isOpen() || row < 0) return;
        const Item& item = groups[static_cast<size_t>(active)].items[static_cast<size_t>(row)];
        if (!item.enabled()) return;
        const auto action = item.action;
        dismiss();
        action();
    }
};

// EdField
//
EdField::EdField() noexcept : view(nullptr), swatch(false) {
    bg = cField;
    radius = 2;
}

EdField* EdField::create(ExWidget* parent, EditorView* v) {
    EdField* f = new EdField();
    (void)f->setFlags(Ex_FreeMemory);
    f->uiInit(parent);
    // EditorView owns row focus, including tab traversal and validation.
    (void)f->setFlags(Ex_FocusRender, 0U);
    f->view = v;
    f->setFontSize(13);
    return f;
}

static constexpr float64 swatchWidth = 22.;

float64 EdField::textWidth() const {
    uint32 color = 0U;
    const bool show = swatch && exParseColor(getText().empty() ? getPlaceholder() : getText(), color);
    return std::max(1., ExTextField::textWidth() - (show ? swatchWidth : 0.));
}

void EdField::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    ExglCtx* const gc = &gl;
    fillRoundRect(gc, rc, radius, bg);
    strokeRoundRect(gc, rc, radius, 1., isFocused() ? cAccent : bg);
    float64 right = rc.x + rc.w - 6.;
    if (swatch) {
        uint32 col = 0U;
        const std::string& v = getText().empty() ? getPlaceholder() : getText();
        if (exParseColor(v, col)) {
            const ExglCtx::Rect sw(right - 16., rc.y + (rc.h - 16.) / 2., 16., 16.);
            fillRoundRect(gc, sw, 2., 0xFFFFFFFFU);
            fillRoundRect(gc, ExglCtx::Rect(sw.x, sw.y, 8., 8.), 0., 0xFFC0C0C0U);
            fillRoundRect(gc, ExglCtx::Rect(sw.x + 8., sw.y + 8., 8., 8.), 0., 0xFFC0C0C0U);
            fillRoundRect(gc, sw, 2., col);
            strokeRoundRect(gc, sw, 2., 1., 0xFF5A5A5AU);
            right -= swatchWidth;
        }
    }
    const ExglCtx::Rect in(rc.x + 6., rc.y, std::max(1., right - (rc.x + 6.)), rc.h);
    paintText(gl, in, getEnabled() ? cText : cDim, 0xFF929292U);
}

uint32 EdField::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbButPress && view != nullptr) {
        view->focusField(this);
    }
    return ExTextField::onInput(cbinfo);
}

// DesignOverlay
//
DesignOverlay::DesignOverlay() noexcept : view(nullptr) {
    (void)setFlags(Ex_Selectable);
}

DesignOverlay* DesignOverlay::create(ExWidget* parent, EditorView* v) {
    DesignOverlay* o = new DesignOverlay();
    (void)o->setFlags(Ex_FreeMemory);
    o->uiInit(parent);
    o->view = v;
    o->setFontSize(12);
    return o;
}

void DesignOverlay::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    view->paintOverlay(gl, rc);
}

uint32 DesignOverlay::onInput(ExCbInfo* cbinfo) {
    const int32 x = localX(cbinfo) - kPad;
    const int32 y = localY(cbinfo) - kPad;
    switch (cbinfo->type) {
        case Ex_CbButPress:
            captureBegin();
            view->canvasPress(x, y, extendsSelection(cbinfo));
            break;
        case Ex_CbPtrMove:
            if (getFlags(Ex_ButPressed) != 0U) {
                view->canvasMove(x, y);
            }
            break;
        case Ex_CbButRelease:
            captureEnd();
            if (!cbinfo->exmsg || (cbinfo->exmsg->flag & Ex_PtrCancelled) != 0U) {
                view->cancelDrag();
            } else {
                view->canvasRelease(x, y);
            }
            break;
        default:
            break;
    }
    return Ex_Continue;
}

// EditorView
//
void EditorView::windowSizeFor(int32 sw, int32 sh, int32& w, int32& h) noexcept {
    w = kRailW + kLeftW + std::max(sw + 2 * kPad, 848) + kRightW;
    h = kChromeTop + std::max(sh + 2 * kPad, 640) + kStatusH;
}

EditorView::EditorView(UiEditor& editor, ExHost& h, std::unique_ptr<ExProject> initialProject)
    : ed(editor), host(h), winW(0), winH(0), screenW(0), screenH(0)
    , documentW(0), documentH(0), previewScale(100), gridEnabled(true)
    , chromeRoot(nullptr), menus(nullptr), pnlTool(nullptr), pnlLeft(nullptr), pnlDesign(nullptr), pnlRight(nullptr)
    , designHost(nullptr)
    , overlay(nullptr), lblStatus(nullptr), lblHeader(nullptr), tabInspector(nullptr), inspClip(nullptr)
    , inspRows(nullptr), lstTree(nullptr), cbPreview(nullptr), btnTest(nullptr), fldPath(nullptr)
    , armedClass(nullptr), focus(nullptr), tab(0), inspScroll(0), inspHeight(0), testMode(false)
    , needDesign(true), needPanels(true), needOverlay(false), statusErr(false)
    , untitled(false), fileDlg(h), generateAfterSave(false)
    , drag(DragNone), pressPt(0), moved(false), handle(-1) {
    ExWindow* win = host.window();
    const ExRect r = win->getRect();
    winW = r.w;
    winH = r.h;
    host.setBackdrop(cDesign);
    setBuilderIcon(host);
    if (ed.getPath().empty()) {
        ed.setPath(untitledPath("."));
        untitled = true;
    }
    if (initialProject != nullptr) {
        const std::string startup = initialProject->startup;
        setProject(std::move(initialProject), startup);
    }
    selectedPaths.push_back(UiPath());
    // The editor and document use separate registries. Keep an explicit EX_FONT.
    std::string fallback;
    auto& fonts = ExRes::get();
    const auto base = ExPath::join(exBuilderSourceDir(), "appdemo/res");
    if (fonts.ensureDefaultFont(base, &fallback) && !fallback.empty()) {
        (void)exSetEnv("EX_FONT", fallback, false);
    }
    const auto coding = ExPath::join(base, "font/NanumGothicCoding.ttf");
    if (!fonts.hasFont("__editorCode") && exFileExists(coding)) {
        std::string error;
        (void)fonts.loadFont("__editorCode", coding, error);
    }
    workDir = project ? std::string(ExPath::dirName(project->path)) : ed.baseDir();
    buildChrome();
    if (host.hasDisplay()) {
        textTimer.init(exWatchDisp, this, &EditorView::pollText);
        textTimer.start(5000U, 5000U);
    }
    host.textTarget = [this]() -> ExTextInputTarget* {
        if (!dialogOpen() && focus && host.window()->getFocused() == focus) return focus;
        return nullptr;
    };
    status(project != nullptr ? "프로젝트 모듈: " + activeModule + "  |  저장 Ctrl+S  |  프로젝트 테스트 Ctrl+T"
                              : "팔레트에서 위젯을 고른 뒤 캔버스에 드래그해 배치하세요. 저장 Ctrl+S, 실행 취소 Ctrl+Z, 코드 생성 Ctrl+G");
}

EditorView::~EditorView() {
    host.textTarget = nullptr;
}

void EditorView::shutdown() {
    life.invalidate(); // the host gates stop calling this view
    host.textTarget = nullptr;
    textTimer.stop();
    projectBuildTimer.stop();
    projectBuild.reset();
    fileDlg.cancel();
    ExBasic::globalHook = nullptr;
    if (menus != nullptr) menus->dismiss();
    clearProjectTestWidgets();
    testProject.reset();
    doc.unload();
    focus = nullptr;
}

void EditorView::buildChrome() {
    const int32 midW = winW - kRailW - kLeftW - kRightW;
    const int32 midH = winH - kChromeTop - kStatusH;

    // Combo boxes attach their popups to the highest ExBasic ancestor. Give the
    // toolbar combo a full-window ancestor so its list can open below the bar.
    chromeRoot = ExPanel::create(host.window());
    chromeRoot->setGeometry(0, 0, winW, winH);
    chromeRoot->setBg(cDesign);

    // toolbar
    pnlTool = ExPanel::create(chromeRoot);
    pnlTool->setGeometry(0, kMenuH, winW, kToolH);
    pnlTool->setAnchor(ExAnchorLeft | ExAnchorRight | ExAnchorTop);
    pnlTool->setBg(cBar);
    struct Tool {
        const char* text;
        std::function<void()> fn;
    };
    const Tool tools[] = {
        { "새 문서", [this] { cmdNew(); } },
        { "열기", [this] { cmdOpen(); } },
        { "저장", [this] { cmdSave(); } },
        { "다른 이름", [this] { cmdSaveAs(); } },
        { "실행 취소", [this] { cmdUndo(); } },
        { "다시 실행", [this] { cmdRedo(); } },
        { "복제", [this] { cmdDuplicate(); } },
        { "삭제", [this] { cmdDelete(); } },
        { "앞으로", [this] { cmdRaise(1); } },
        { "뒤로", [this] { cmdRaise(-1); } },
        { "좌정렬", [this] { cmdAlign(0); } },
        { "수평분배", [this] { cmdDistribute(true); } },
        { "격자/스냅", [this] { toggleGrid(); } },
        { "코드 생성", [this] { cmdGenerate(); } },
        { "테스트", [this] { cmdTest(!testMode); } },
    };
    for (const Tool& t : tools) {
        if (!t.text) continue;
        auto* b = mkButton(pnlTool, 0, 6, 60, 28, t.text, cBar, 12);
        b->on(ExEvent::Click, [fn = t.fn](ExBasic&, int32) { fn(); });
        toolButtons[t.text] = b;
    }
    btnTest = toolButton("테스트");
    btnTest->setBg(cAccent);
    btnTest->setFg(0xFFFFFFFFU);
    toolButton("격자/스냅")->setBg(0xFF094771U);
    cbPreview = chrome(ExComboBox::create(pnlTool));
    cbPreview->setGeometry(0, 6, 86, 28);
    cbPreview->setBg(cField);
    cbPreview->setRadius(2);
    cbPreview->setItems("100%|75%|50%");
    cbPreview->setSelected(previewScale == 100 ? 0 : (previewScale == 75 ? 1 : 2));
    cbPreview->setMaxVisible(3);
    cbPreview->on(ExEvent::Change, [this](ExBasic&, int32 v) {
        static constexpr int32 scales[] = { 100, 75, 50 };
        if (v >= 0 && v < 3) setPreviewScale(scales[v]);
    });
    fldPath = EdField::create(pnlTool, this);
    fldPath->setGeometry(0, 6, 120, 28);
    fldPath->setBg(cPanel);
    fldPath->setPlaceholder("파일 경로 (예: ui/main.xml)");
    fldPath->setText(ed.getPath());
    fldPath->key = "__path";

    // left: palette and tree
    pnlLeft = ExPanel::create(chromeRoot);
    pnlLeft->setGeometry(kRailW, kMenuH, kLeftW, midH + kToolH);
    pnlLeft->setAnchor(ExAnchorLeft | ExAnchorTop | ExAnchorBottom);
    pnlLeft->setBg(cPanel);
    const int32 bw = (kLeftW - 26) / 2;
    lblPalette = mkLabel(pnlLeft, 10, 6, bw, 24, "");
    btnPalettePrev = mkButton(pnlLeft, 10, 6, 24, 24, "<");
    btnPaletteNext = mkButton(pnlLeft, 10 + bw - 24, 6, 24, 24, ">");
    btnPalettePrev->on(ExEvent::Click, [this](ExBasic&, int32) { updatePalette(-1); });
    btnPaletteNext->on(ExEvent::Click, [this](ExBasic&, int32) { updatePalette(1); });
    // Screen is a document root. Use the same unsaved-change check as File > New.
    auto* newScreen = mkButton(pnlLeft, 16 + bw, 6, bw, 24, "+ Screen", cButton, 12);
    newScreen->on(ExEvent::Click, [this](ExBasic&, int32) { cmdNew(); });
    for (const ExClass* k : ExRegistry::all()) {
        if (!UiEditor::canPlace(k)) continue;
        const int32 column = static_cast<int32>(palette.size() % 2);
        auto* b = mkButton(pnlLeft, 10 + column * (bw + 6), 0, bw, 30, k->tag, cButton, 12);
        b->on(ExEvent::Click, [this, k](ExBasic&, int32) { arm(armedClass == k ? nullptr : k); });
        palette.emplace_back(k, b);
    }
    lblTree = mkLabel(pnlLeft, 10, 0, kLeftW - 20, 24, "위젯 트리");
    lstTree = chrome(EditorTreeList::create(pnlLeft), 12);
    lstTree->setBg(cPanel);
    lstTree->setRadius(0);
    lstTree->setBorderWidth(0);
    lstTree->setBorderColor(0xFF454545U);
    lstTree->setItemHeight(22);
    lstTree->on(ExEvent::Click, [this](ExBasic& sender, int32 v) {
        if (v >= 0 && v < static_cast<int32>(treePaths.size())) {
            select(treePaths[static_cast<size_t>(v)], static_cast<EditorTreeList&>(sender).extendsClick());
        }
    });

    // center: design canvas
    pnlDesign = ExPanel::create(chromeRoot);
    pnlDesign->setGeometry(kRailW + kLeftW, kChromeTop, midW, midH);
    pnlDesign->setAnchor(ExAnchorLeft | ExAnchorRight | ExAnchorTop | ExAnchorBottom);
    pnlDesign->setBg(cDesign);
    designHost = ExPanel::create(pnlDesign);
    designHost->setGeometry(kPad, kPad, 1, 1);
    overlay = DesignOverlay::create(pnlDesign, this);
    overlay->setGeometry(0, 0, midW, midH);
    overlay->setAnchor(pnlDesign->getAnchor());
    overlay->setVisible(!testMode);

    // right: inspector
    pnlRight = ExPanel::create(chromeRoot);
    pnlRight->setGeometry(winW - kRightW, kChromeTop, kRightW, midH);
    pnlRight->setAnchor(ExAnchorRight | ExAnchorTop | ExAnchorBottom);
    pnlRight->setBg(cPanel);
    lblHeader = mkLabel(pnlRight, 12, 6, kRightW - 24, 30, "", cText, 15);
    tabInspector = chrome(ExTabBar::create(pnlRight));
    tabInspector->setGeometry(12, 40, kRightW - 24, 32);
    tabInspector->setItems("속성|콜백|리소스");
    tabInspector->setBg(cDesign);
    tabInspector->setRadius(2);
    tabInspector->setSelected(tab);
    tabInspector->on(ExEvent::Change, [this](ExBasic&, int32 v) { setTab(v); });
    inspClip = ExPanel::create(pnlRight);
    inspClip->setGeometry(0, 80, kRightW, midH - 80);
    inspClip->setAnchor(ExAnchorLeft | ExAnchorTop | ExAnchorBottom);

    buildWorkbench();

    // status
    lblStatus = mkLabel(chromeRoot, 0, winH - kStatusH, winW, kStatusH, statusMsg, statusErr ? cError : cDim, 12);
    lblStatus->setAnchor(ExAnchorLeft | ExAnchorRight | ExAnchorBottom);
    lblStatus->setBg(cAccent);
    lblPosition = mkLabel(chromeRoot, winW - 214, winH - kStatusH, 202, kStatusH, "", 0xFFFFFFFFU, 12);
    lblPosition->setAlign(ExAlignRight);
    lblPosition->setAnchor(ExAnchorRight | ExAnchorBottom);
    layoutWorkbench();
    buildMenuBar();

    updatePalette();
    needDesign = true;
    needPanels = true;
}

void EditorView::buildMenuBar() {
    const auto enabled = [this](const char* tool) {
        return [this, tool] { return toolEnabled(tool); };
    };
    const auto checkedScale = [this](int32 percent) {
        return [this, percent] { return previewScale == percent; };
    };
    const auto checkedTab = [this](int page) {
        return [this, page] { return tab == page; };
    };
    std::vector<EditorMenuBar::Group> groups = {
        { "파일", {
            { "새 문서", "Ctrl+N", [this] { cmdNew(); }, enabled("새 문서") },
            { "새 텍스트 파일", "Ctrl+Shift+N", [this] { newText(); } },
            { "열기", "Ctrl+O", [this] { cmdOpen(); }, enabled("열기") },
            {},
            { "저장", "Ctrl+S", [this] { cmdSave(); }, enabled("저장") },
            { "다른 이름으로 저장", "Ctrl+Shift+S", [this] { cmdSaveAs(); }, enabled("다른 이름") },
            {},
            { "XML 소스 편집", "", [this] { openText(ed.getPath()); }, [this] { return ed.hasDiskCopy(); } },
            { "텍스트 닫기", "Ctrl+W", [this] { closeText(); }, [this] { return hasText; } },
            {},
            { "종료", "", [this] { if (closeRequest()) host.quit(); }, [this] { return !dialogOpen(); } },
        } },
        { "편집", {
            { "실행 취소", "Ctrl+Z", [this] { cmdUndo(); }, enabled("실행 취소") },
            { "다시 실행", "Ctrl+Y", [this] { cmdRedo(); }, enabled("다시 실행") },
            {},
            { "복제", "Ctrl+D", [this] { cmdDuplicate(); }, enabled("복제") },
            { "삭제", "Delete", [this] { cmdDelete(); }, enabled("삭제") },
        } },
        { "보기", {
            { "격자/스냅", "", [this] { toggleGrid(); }, {}, [this] { return gridEnabled; } },
            {},
            { "미리보기 100%", "", [this] { setPreviewScale(100); }, {}, checkedScale(100) },
            { "미리보기 75%", "", [this] { setPreviewScale(75); }, {}, checkedScale(75) },
            { "미리보기 50%", "", [this] { setPreviewScale(50); }, {}, checkedScale(50) },
            {},
            { "속성 탭", "", [this] { setTab(0); }, {}, checkedTab(0) },
            { "콜백 탭", "", [this] { setTab(1); }, {}, checkedTab(1) },
            { "리소스 탭", "", [this] { setTab(2); }, {}, checkedTab(2) },
            {},
            { "파일 탐색기", "", [this] { showSide(SideView::Files); } },
            { "폴더 검색", "Ctrl+Shift+F", [this] { showSide(SideView::Search); } },
            { "위젯 팔레트", "", [this] { showSide(SideView::Widgets); } },
            { "프로젝트 설정", "", [this] { showSide(SideView::Settings); } },
            { "미리보기", "", [this] { showSide(SideView::Preview); } },
            {},
            { "글자 크게", "Ctrl++", [this] { changeFontSize(1); } },
            { "글자 작게", "Ctrl+-", [this] { changeFontSize(-1); } },
            { "기본 글자 크기", "Ctrl+0", [this] { changeFontSize(0); } },
        } },
        { "위젯", {
            { "너비 맞추기", "", [this] { cmdMatchSize(true); }, enabled("너비 맞추기") },
            { "높이 맞추기", "", [this] { cmdMatchSize(false); }, enabled("높이 맞추기") },
            {},
            { "앞으로", "PageUp", [this] { cmdRaise(1); }, enabled("앞으로") },
            { "뒤로", "PageDown", [this] { cmdRaise(-1); }, enabled("뒤로") },
            {},
            { "수평 간격 분배", "Ctrl+Shift+H", [this] { cmdDistribute(true); }, enabled("수평분배") },
            { "수직 간격 분배", "Ctrl+Shift+V", [this] { cmdDistribute(false); }, enabled("수평분배") },
        } },
        { "정렬", {
            { "왼쪽 정렬", "Ctrl+Shift+L", [this] { cmdAlign(0); }, enabled("좌정렬") },
            { "가로 중앙 정렬", "Ctrl+Shift+E", [this] { cmdAlign(1); }, enabled("좌정렬") },
            { "오른쪽 정렬", "Ctrl+Shift+R", [this] { cmdAlign(2); }, enabled("좌정렬") },
            {},
            { "위쪽 정렬", "Ctrl+Shift+T", [this] { cmdAlign(3); }, enabled("좌정렬") },
            { "세로 중앙 정렬", "Ctrl+Shift+M", [this] { cmdAlign(4); }, enabled("좌정렬") },
            { "아래쪽 정렬", "Ctrl+Shift+B", [this] { cmdAlign(5); }, enabled("좌정렬") },
        } },
        { "빌드", {
            { "코드 생성", "Ctrl+G", [this] { cmdGenerate(); }, enabled("코드 생성") },
            { "빌드 및 실행", "", [this] { cmdBuildRun(); }, enabled("빌드 및 실행") },
            { "테스트 모드", "Ctrl+T", [this] { cmdTest(!testMode); }, {}, [this] { return testMode; } },
        } },
    };
    const auto writing = [this] { return textMode; };
    groups.push_back({ "텍스트", {
        { "찾기", "Ctrl+F", [this] { setTextSearch(true); }, writing },
        { "바꾸기", "Ctrl+H", [this] { setTextSearch(true, true); }, writing },
        { "다음 탭", "Ctrl+Tab", [this] { selectTextTab((currentTab + 1) % tabs.size()); }, [this] { return hasText; } },
        { "세션 복원", "", [this] { restoreText(); } },
        {},
        { "자동 줄바꿈", "", [this] { textEditor->setWrap(!textEditor->getWrap()); }, writing,
            [this] { return textEditor->getWrap(); } },
        { "줄 번호", "", [this] { textEditor->setLineNumbers(!textEditor->getLineNumbers()); }, writing,
            [this] { return textEditor->getLineNumbers(); } },
        { "공백 표시", "", [this] { textEditor->setWhitespace(!textEditor->getWhitespace()); }, writing,
            [this] { return textEditor->getWhitespace(); } },
        { "구문 강조", "", [this] { textEditor->setHighlight(!textEditor->getHighlight()); }, writing,
            [this] { return textEditor->getHighlight(); } },
        { "읽기 전용", "", [this] { textEditor->setReadOnly(!textEditor->isReadOnly()); }, writing,
            [this] { return textEditor->isReadOnly(); } },
        { "탭 너비 2칸", "", [this] { textEditor->setTabWidth(textEditor->getTabWidth() == 2 ? 4 : 2); }, writing,
            [this] { return textEditor->getTabWidth() == 2; } },
        { "UTF-8 단어 목록 열기", "", [this] { openDictionary(); }, writing },
        { "다음 미등록 단어", "", [this] { nextUnknownWord(); },
            [this] { return textMode && !dictionary.empty(); } },
        { "PDF로 인쇄", "Ctrl+P", [this] { printText(); }, writing },
    } });
    EditorMenuBar::Group formats{ "인코딩", {
        { "CP949로 열기", "", [this] { openEncoded(); } },
    } };
    for (const std::string codec : {"UTF-8", "UTF-8 BOM", "UTF-16LE", "UTF-16BE", "CP949"})
        formats.items.emplace_back(codec + "로 저장", "", [this, codec] { saveTextAs(codec); }, writing);
    groups.push_back(std::move(formats));
    EditorMenuBar::Group recent{"최근", {}};
    if (host.hasDisplay()) {
        for (const auto& item : session.recent()) {
            recent.items.emplace_back(std::string(ExPath::baseName(item.first)), "", [this, item] {
                const auto& codec = item.second;
                openEncodedText(item.first, 0, 1, codec == "UTF-8" ? "" : codec);
            });
        }
    }
    if (recent.items.empty()) recent.items.emplace_back("최근 파일 없음", "", [] {}, [] { return false; });
    groups.push_back(std::move(recent));
    recentChanged = false;
    if (project != nullptr) {
        EditorMenuBar::Group group{ "프로젝트", {
            { "프로젝트 저장", "Ctrl+S", [this] { saveProject(); }, [this] { return !textMode; } },
            { "프로젝트 테스트", "Ctrl+T", [this] { cmdTest(!testMode); }, {}, [this] { return testMode; } },
            {},
        } };
        for (const ExProjectModule& module : project->modules) {
            const std::string id = module.id;
            const char* kind = module.kind == ExProjectModule::Dialog ? "Dialog" : "Window";
            group.items.emplace_back(id, kind, [this, id] { cmdSwitchModule(id); },
                                     [this] { return !dialogOpen(); }, [this, id] { return activeModule == id; });
        }
        groups.push_back(std::move(group));
    }
    if (menus != nullptr) menus->dispose();
    menus = EditorMenuBar::create(chromeRoot, winW, winH, std::move(groups), [this] { (void)commitFocused(); });
    shiftFonts(menus, fontOffset);
}

ExBasic* EditorView::menuBar() const noexcept {
    return menus;
}

bool EditorView::menuIsOpen() const noexcept {
    return menus != nullptr && menus->isOpen();
}

ExComboBox* EditorView::openCombo() const {
    if (cbPreview->isOpen()) return cbPreview;
    for (const auto& row : editors) {
        if (row.second && ExIsBase<ExComboBox>(row.second)) {
            auto* combo = static_cast<ExComboBox*>(row.second);
            if (combo->isOpen()) return combo;
        }
    }
    return nullptr;
}

void EditorView::resize(int32 w, int32 h) {
    if (w == winW && h == winH) {
        return;
    }
    // Popups use absolute coordinates within the old chrome bounds.
    menus->resize(w, h);
    if (auto* combo = openCombo()) combo->close();
    // Keep pending inspector edits, focus and mounted previews while anchors reflow the panes.
    winW = w;
    winH = h;
    chromeRoot->setGeometry(0, 0, w, h);
    layoutWorkbench();
    fileDlg.resize(w, h);
    updatePalette();
    layoutInspector();
}

void EditorView::status(const std::string& msg, bool error) {
    statusMsg = msg;
    statusErr = error;
    if (lblStatus != nullptr) {
        lblStatus->setText("  " + msg);
        lblStatus->setFg(0xFFFFFFFFU);
        lblStatus->setBg(error ? 0xFFA1260DU : cAccent);
    }
    if (error) {
        fprintf(stderr, "extkbldr: %s\n", msg.c_str());
    }
}

bool EditorView::connectHost() {
    return host.onKey.link(this, &EditorView::onKey).linked() &&
           host.onPointerDown.link(this, &EditorView::onPointerDown).linked() &&
           host.onButton.link(this, &EditorView::onButton).linked() &&
           host.onCloseRequest.link(this, &EditorView::onClose).linked() &&
           host.onFrame.link(this, &EditorView::onFrame).linked() &&
           host.onResize.link(this, &EditorView::onResize).linked();
}

uint32 EditorView::onKey(ExHost*, ExHostKey* e) {
    e->consumed = key(e->key);
    return Ex_Continue;
}

uint32 EditorView::onPointerDown(ExHost*, const ExHostPoint* p) {
    pointerDown(p->x, p->y);
    return Ex_Continue;
}

uint32 EditorView::onButton(ExHost*, const ExHostButton* b) {
    (void)button(b->button, b->x, b->y);
    return Ex_Continue;
}

uint32 EditorView::onClose(ExHost*, ExHostClose* c) {
    c->allow = closeRequest();
    return Ex_Continue;
}

uint32 EditorView::onFrame(ExHost*, ExHostFrame*) {
    frame();
    return Ex_Continue;
}

uint32 EditorView::onResize(ExHost*, const ExHostSize* s) {
    resize(s->width, s->height);
    return Ex_Continue;
}

// frame: deferred rebuilds run here, outside any widget callback
void EditorView::frame() {
    if (recentChanged && !menuIsOpen() && !dialogOpen()) buildMenuBar();
    if (needDesign) {
        needDesign = false;
        if (testProject == nullptr) rebuildDesign();
    }
    if (needPanels) {
        needPanels = false;
        if (side == SideView::Settings) updateSettings();
        rebuildTree();
        rebuildInspector();
    }
    if (needOverlay && overlay != nullptr) {
        needOverlay = false;
        overlay->refresh();
    }
    updateToolbar();
    updateWorkbench();
    updateTitle();
}

ExXmlButton* EditorView::toolButton(const std::string& name) const {
    auto it = toolButtons.find(name);
    return (it != toolButtons.end()) ? it->second : nullptr;
}

void EditorView::toggleGrid() {
    gridEnabled = !gridEnabled;
    if (ExXmlButton* b = toolButton("격자/스냅")) b->setBg(gridEnabled ? 0xFF094771U : cBar);
    if (overlay != nullptr) overlay->refresh();
    status(gridEnabled ? "격자 표시와 스냅 켬" : "격자 표시와 스냅 끔");
}

void EditorView::setPreviewScale(int32 scale) {
    if (previewScale == scale) return;
    cancelDrag();
    previewScale = scale;
    if (cbPreview != nullptr) {
        const int32 i = scale == 100 ? 0 : (scale == 75 ? 1 : 2);
        if (cbPreview->getSelected() != i) cbPreview->setSelected(i);
    }
    if (projectPreview != nullptr && projectTestHost != nullptr) {
        const ExProjectModule* startup = testProject->module(testProject->startup);
        const int32 w = std::max(1, (startup->model.root->intProp("w", 0) * previewScale + 50) / 100);
        const int32 h = std::max(1, (startup->model.root->intProp("h", 0) * previewScale + 50) / 100);
        projectTestHost->setGeometry(kPad, kPad, w, h);
        projectPreview->resize(w, h);
    } else {
        needDesign = true;
    }
    status("반응형 미리보기 " + std::to_string(previewScale) + "%");
}

bool EditorView::toolEnabled(const std::string& name) const {
    if (textMode) {
        if (name == "실행 취소") return textEditor->canUndo();
        if (name == "다시 실행") return textEditor->canRedo();
        return !dialogOpen() && (name == "새 문서" || name == "열기" || name == "저장" || name == "다른 이름");
    }
    if (name == "빌드 및 실행") {
        return project != nullptr && !untitled && !dialogOpen() && !projectBuildBusy() && ProjectBuildJob::supported();
    }
    if (name == "다른 이름" && project != nullptr) return false;
    if (name == "새 문서" || name == "열기" || name == "저장" || name == "다른 이름" || name == "코드 생성") {
        return !dialogOpen();
    }
    if (name == "실행 취소") return !testMode && ed.canUndo();
    if (name == "다시 실행") return !testMode && ed.canRedo();
    if (name == "복제" || name == "삭제") return !testMode && !sel.empty();
    if (name == "좌정렬" || name == "너비 맞추기" || name == "높이 맞추기") {
        return !testMode && selectedPaths.size() >= 2U;
    }
    if (name == "수평분배") return !testMode && selectedPaths.size() >= 3U;
    if (name == "앞으로" || name == "뒤로") {
        if (testMode || sel.empty() || selectedPaths.size() != 1U) return false;
        if (name == "뒤로") return sel.back() > 0;
        const UiPath parent(sel.begin(), sel.end() - 1);
        return sel.back() + 1 < static_cast<int>(ed.children(ed.node(parent)).size());
    }
    return true;
}

// Buttons that cannot do anything right now are shown disabled.
void EditorView::updateToolbar() {
    for (const auto& tool : toolButtons) {
        const bool enabled = toolEnabled(tool.first);
        if (tool.second->getEnabled() != enabled) tool.second->setEnabled(enabled);
    }
}

void EditorView::updateTitle() {
    const std::string name = textMode ? (textEditor->path().empty() ? "새 텍스트 파일" : textEditor->path()) : project != nullptr
        ? (project->title.empty() ? std::string(ExPath::baseName(project->path)) : project->title) + " [" + activeModule + "] — " + ed.getPath()
        : (ed.getPath().empty() ? std::string("새 문서") : ed.getPath() + (ed.hasDiskCopy() ? "" : " (저장 안 됨)"));
    const std::string t = "extkbldr - " + name + (isDirty() || dirtyTabs() ? " *" : "");
    if (t != lastTitle) {
        lastTitle = t;
        host.setTitle(t);
    }
}

void EditorView::edited() {
    // The same child index can now refer to a different widget, e.g. after undo.
    cancelDrag();
    selectedPaths.erase(std::remove_if(selectedPaths.begin(), selectedPaths.end(),
                                       [this](const UiPath& p) { return ed.node(p) == nullptr; }),
                        selectedPaths.end());
    if (ed.node(sel) == nullptr) {
        sel = selectedPaths.empty() ? UiPath() : selectedPaths.back();
    }
    if (selectedPaths.empty()) {
        selectedPaths.push_back(sel);
    }
    needDesign = true;
    needPanels = true;
    confirmPending.clear();
}

void EditorView::rebuildDesign() {
    ExModel m;
    if (!ed.model(m)) {
        for (const ExDiag& d : m.diags) {
            if (d.level == ExDiag::Error) {
                status("문서 오류: " + d.message, true);
                break;
            }
        }
        return;
    }
    documentW = m.root->intProp("w", 0);
    documentH = m.root->intProp("h", 0);
    screenW = std::max(1, (documentW * previewScale + 50) / 100);
    screenH = std::max(1, (documentH * previewScale + 50) / 100);
    designHost->setGeometry(kPad, kPad, screenW, screenH);
    if (!doc.buildIsolated(m, designHost)) {
        status("화면을 만들 수 없습니다: " + doc.report(), true);
    } else if (doc.screen() != nullptr) {
        // Resize only the live preview root; the XML document keeps its authored dimensions.
        doc.screen()->setGeometry(0, 0, screenW, screenH);
    }
    if (overlay != nullptr) {
        overlay->toFront();
        overlay->refresh();
    }
    rebuildItems();
}

void EditorView::rebuildItems() {
    items.clear();
    ExBasic* screen = doc.screen();
    if (screen == nullptr) {
        return;
    }
    std::function<void(const ExXmlNode*, ExBasic*, UiPath&, int32, int32, const ExRect&, int)> rec =
        [&](const ExXmlNode* n, ExBasic* live, UiPath& p, int32 ox, int32 oy, const ExRect& clip, int depth) {
            EditorItem it;
            it.path = p;
            it.klass = UiEditor::classOf(n);
            it.rc = p.empty() ? ExRect(0, 0, screenW, screenH)
                              : (live != nullptr
                                     ? ExRect(ox + live->getX(), oy + live->getY(), live->getW(), live->getH())
                                     : ExRect(ox + UiEditor::intAttr(n, "x"), oy + UiEditor::intAttr(n, "y"),
                                              UiEditor::intAttr(n, "w"), UiEditor::intAttr(n, "h")));
            it.clip = intersect(clip, it.rc);
            it.live = live;
            it.depth = depth;
            items.push_back(it);
            const ExRect rc = it.rc;
            const ExRect cl = it.clip;
            const auto ch = ed.children(n);
            ExWidget* lc = (live != nullptr) ? live->getChildHead() : nullptr;
            for (size_t i = 0; i < ch.size(); ++i) {
                while (lc != nullptr && (!ExIsBase<ExBasic>(lc) || ExIsBase<ExComboPopup>(lc))) {
                    lc = lc->getBroNext();
                }
                p.push_back(static_cast<int>(i));
                rec(ch[i], static_cast<ExBasic*>(lc), p, rc.x, rc.y, cl, depth + 1);
                p.pop_back();
                if (lc != nullptr) {
                    lc = lc->getBroNext();
                }
            }
        };
    UiPath p;
    rec(ed.root(), screen, p, 0, 0, ExRect(0, 0, screenW, screenH), 0);
}

void EditorView::rebuildTree() {
    std::string text;
    treePaths.clear();
    int selIndex = -1;
    ed.walk([&](const UiPath& p, const ExXmlNode* n, int depth) {
        std::string id = UiEditor::attr(n, "id");
        if (id.empty()) {
            const int idx = itemIndex(p);
            id = (idx >= 0 && items[static_cast<size_t>(idx)].live != nullptr)
                     ? "(" + items[static_cast<size_t>(idx)].live->getId() + ")" : std::string("(이름 없음)");
        }
        if (p == sel) {
            selIndex = static_cast<int>(treePaths.size());
        }
        const char* mark = (p == sel) ? "> " : (isSelected(p) ? "+ " : "  ");
        text += (text.empty() ? "" : "|") + std::string(static_cast<size_t>(depth) * 3U, ' ') + mark + n->name + "  " + id;
        treePaths.push_back(p);
    });
    lstTree->setItems(text);
    lstTree->setSelected(selIndex);
}

// Inspector
//
void EditorView::setTab(int t) {
    if (t == tab) {
        return;
    }
    (void)commitFocused();
    tab = t;
    inspScroll = 0;
    if (tabInspector != nullptr && tabInspector->getSelected() != t) {
        tabInspector->setSelected(t);
    }
    needPanels = true;
}

ExBasic* EditorView::rowEditor(const std::string& key) const {
    auto it = editors.find(key);
    return (it != editors.end()) ? it->second : nullptr;
}

void EditorView::layoutInspector() {
    if (inspRows == nullptr) {
        return;
    }
    const int32 view = inspClip->getH();
    inspScroll = std::max(0, std::min(inspScroll, inspHeight - view));
    inspRows->setGeometry(0, -inspScroll, kRightW, std::max(inspHeight, view));
}

void EditorView::rebuildInspector() {
    // keep the focus on the same row across the rebuild (Tab, clicking a field right after an edit)
    std::string keepKey = refocusKey;
    refocusKey.clear();
    if (focus && std::find(fields.begin(), fields.end(), focus) != fields.end()) {
        keepKey = focus->key;
        focus = nullptr;
    }
    if (inspRows != nullptr) {
        (void)inspRows->destroy();
        inspRows = nullptr;
    }
    fields.clear();
    editors.clear();

    const ExXmlNode* n = ed.node(sel);
    if (n == nullptr) {
        sel.clear();
        selectedPaths.assign(1U, sel);
        n = ed.root();
    }
    const ExClass* k = UiEditor::classOf(n);
    const int idx = itemIndex(sel);
    const ExBasic* live = (idx >= 0) ? items[static_cast<size_t>(idx)].live : nullptr;
    std::string id = UiEditor::attr(n, "id");
    if (id.empty() && live != nullptr) {
        id = live->getId() + " (자동)";
    }
    lblHeader->setText((selectedPaths.size() > 1U
                            ? std::to_string(selectedPaths.size()) + "개 선택  "
                            : std::string("<") + n->name + ">  ") + id);

    inspRows = ExPanel::create(inspClip);
    inspRows->setEnabled(!testMode);
    int32 y = 4;
    if (tab == 0) {
        std::vector<const ExProp*> all;
        k->collectProps(all);
        std::vector<const ExProp*> order;
        static const char* const kFirst[] = { "id", "x", "y", "w", "h" };
        for (const char* f : kFirst) {
            const ExProp* p = k->findProp(f);
            if (p != nullptr) {
                order.push_back(p);
            }
        }
        for (size_t i = 0; i < k->nprops; ++i) {
            order.push_back(&k->props[i]);
        }
        for (const ExProp* p : all) {
            if (std::find(order.begin(), order.end(), p) == order.end()) {
                order.push_back(p);
            }
        }
        for (const ExProp* p : order) {
            if (selectedPaths.size() > 1U) {
                if (strcmp(p->name, "id") == 0) {
                    continue;
                }
                bool common = true;
                bool mixed = false;
                const std::string primary = UiEditor::attr(n, p->name);
                for (const UiPath& path : selectedPaths) {
                    const ExXmlNode* member = ed.node(path);
                    const ExClass* other = UiEditor::classOf(member);
                    const ExProp* op = (other != nullptr) ? other->findProp(p->name) : nullptr;
                    if (op == nullptr || op->type != p->type) {
                        common = false;
                        break;
                    }
                    mixed = mixed || UiEditor::attr(member, p->name) != primary;
                }
                if (!common) {
                    continue;
                }
                addPropRow(inspRows, y, p, n, live, mixed);
            } else {
                addPropRow(inspRows, y, p, n, live);
            }
            y += kRowH;
        }
        if (selectedPaths.size() > 1U) {
            (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "공통 속성은 여러 위젯에 한 번에 적용됩니다.", 0xFF929292U, 11);
            y += 24;
        }
        y += 6;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "값을 지우거나 × 를 누르면 기본값으로 돌아갑니다.", 0xFF929292U, 11);
        y += 24;
    } else if (tab == 1) {
        bool any = selectedPaths.size() > 1U;
        const bool single = selectedPaths.size() == 1U;
        const ExProjectLink* projectClick = project != nullptr && single
            ? project->link(activeModule, UiEditor::attr(n, "id")) : nullptr;
        if (project != nullptr && single && k->hasEvent(ExEvent::Click)) {
            addProjectLinkRow(inspRows, y, n);
        }
        if (selectedPaths.size() > 1U) {
            (void)mkLabel(inspRows, 12, y, kRightW - 24, 40, "콜백은 한 위젯씩 편집하세요. 트리에서 Shift+클릭으로 단일 선택할 수 있습니다.", 0xFF929292U, 11);
            y += 44;
        }
        for (int e = 0; single && e < static_cast<int>(ExEvent::Max); ++e) {
            if (k->hasEvent(static_cast<ExEvent>(e))) {
                if (static_cast<ExEvent>(e) == ExEvent::Click && projectClick != nullptr) {
                    (void)mkLabel(inspRows, 12, y, kRightW - 24, 26, "onClick은 프로젝트 링크가 사용합니다.", cDim, 12);
                } else {
                    addEventRow(inspRows, y, static_cast<ExEvent>(e), n);
                }
                y += kRowH;
                any = true;
            }
        }
        if (!any) {
            (void)mkLabel(inspRows, 12, y, kRightW - 24, 26, std::string("<") + k->tag + "> 에는 이벤트가 없습니다.");
            y += kRowH;
        }
        y += 8;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "핸들러 이름을 입력하거나 + 를 누르세요.", 0xFF929292U, 11);
        y += 20;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, project != nullptr
            ? "프로젝트 런타임에서 onModule로 코드 핸들러를 연결합니다."
            : "코드 생성 시 사용자 코드(.cpp)에 함수가 추가됩니다.", 0xFF929292U, 11);
        y += 32;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 22, "문서의 콜백 함수", cText, 13);
        y += 26;
        const std::vector<std::string> hs = ed.handlerNames();
        if (hs.empty()) {
            (void)mkLabel(inspRows, 20, y, kRightW - 32, 22, "(없음)", cDim, 12);
            y += 24;
        }
        for (const std::string& h : hs) {
            (void)mkLabel(inspRows, 20, y, kRightW - 32, 22, "void " + h + "(ExBasic& sender, int32 value)", cDim, 12);
            y += 24;
        }
        y += 10;
        ExXmlButton* gen = mkButton(inspRows, 12, y, 140, 34, "코드 생성", cAccent);
        gen->on(ExEvent::Click, [this](ExBasic&, int32) { cmdGenerate(); });
        y += 44;
        const std::string where = project != nullptr
            ? ExPath::join(ExPath::dirName(project->path), std::string(ExPath::fileStem(project->path)) + "_project.{h,cpp}")
            : (ed.getPath().empty() ? std::string("(먼저 저장하세요)")
                                    : ExPath::join(ed.baseDir(), std::string(ExPath::fileStem(ed.getPath())) + "*.{h,cpp}"));
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "위치: " + where, 0xFF929292U, 11);
        y += 24;
    } else {
        ExXmlButton* addFont = mkButton(inspRows, 12, y, 132, 30, "폰트 추가", cAccent, 12);
        addFont->on(ExEvent::Click, [this](ExBasic&, int32) { cmdAddResource(true); });
        ExXmlButton* addImage = mkButton(inspRows, 150, y, 132, 30, "이미지 추가", cButton, 12);
        addImage->on(ExEvent::Click, [this](ExBasic&, int32) { cmdAddResource(false); });
        y += 40;
        const std::vector<UiResource> resources = ed.resources();
        if (resources.empty()) {
            (void)mkLabel(inspRows, 12, y, kRightW - 24, 30, "등록된 폰트/이미지가 없습니다.", cDim, 12);
            y += 34;
        }
        for (const UiResource& resource : resources) {
            (void)mkLabel(inspRows, 12, y, kRightW - (resource.font && !resource.isDefault ? 132 : 82), 22,
                          std::string(resource.font ? "Font  " : "Image  ") + resource.id +
                              (resource.isDefault ? "  (기본)" : ""), cText, 12);
            if (resource.font && !resource.isDefault) {
                ExXmlButton* makeDefault = mkButton(inspRows, kRightW - 116, y, 48, 22, "기본", cButton, 11);
                makeDefault->on(ExEvent::Click, [this, id = resource.id](ExBasic&, int32) {
                    cmdSetDefaultFont(id);
                });
            }
            ExXmlButton* remove = mkButton(inspRows, kRightW - 62, y, 48, 22, "삭제", cButton, 11);
            remove->on(ExEvent::Click, [this, resource](ExBasic&, int32) {
                cmdRemoveResource(resource.font, resource.id);
            });
            y += 22;
            (void)mkLabel(inspRows, 20, y, kRightW - 32, 20, resource.file, cDim, 10);
            y += 24;
        }
        (void)mkLabel(inspRows, 12, y + 6, kRightW - 24, 36,
                      "리소스 파일 경로는 문서 XML에 저장됩니다. 참조 중인 리소스는 제거할 수 없습니다.",
                      0xFF929292U, 11);
        y += 48;
    }
    inspHeight = y;
    shiftFonts(inspRows, fontOffset);
    layoutInspector();

    if (!keepKey.empty()) {
        for (EdField* f : fields) {
            if (f->key == keepKey) {
                focusField(f);
                break;
            }
        }
    }
}

void EditorView::addPropRow(ExBasic* rows, int32 y, const ExProp* p, const ExXmlNode* n,
                            const ExBasic* live, bool mixed) {
    const std::string name = p->name;
    bool set = UiEditor::hasAttr(n, name);
    if (selectedPaths.size() > 1U) {
        for (const UiPath& path : selectedPaths) {
            set = set || UiEditor::hasAttr(ed.node(path), name);
        }
    }
    const bool fixed = sel.empty() && (name == "w" || name == "h");
    (void)mkLabel(rows, 12, y, 104, 26, mixed ? name + " *" : name, set ? cSet : 0xFFC8CCD4U, 13);
    const int32 ex = 116;
    const int32 ew = kRightW - ex - 40;
    std::string liveVal;
    if (live != nullptr) {
        (void)live->getProp(p->name, liveVal);
    }
    if (name == "x" || name == "y" || name == "w" || name == "h") {
        const std::string authored = UiEditor::attr(n, name);
        if (!authored.empty() || sel.empty()) {
            liveVal = authored;
        }
    }
    ExBasic* editor = nullptr;
    switch (p->type) {
        case ExType::Boolean: {
            ExSwitch* sw = ExSwitch::create(rows);
            sw->setGeometry(ex, y + 3, 44, 22);
            sw->setChecked(!mixed && liveVal == "true");
            sw->on(ExEvent::Change, [this, name](ExBasic&, int32 v) { (void)applyAttr(name, v ? "true" : "false"); });
            editor = sw;
            break;
        }
        case ExType::Enum: {
            ExComboBox* cb = chrome(ExComboBox::create(rows));
            cb->setGeometry(ex, y + 1, ew, 26);
            std::string itemsText;
            int32 selIdx = -1;
            for (int i = 0; p->enumNames[i] != nullptr; ++i) {
                itemsText += (i ? "|" : "") + std::string(p->enumNames[i]);
                if (!mixed && liveVal == p->enumNames[i]) {
                    selIdx = i;
                }
            }
            cb->setItems(itemsText);
            cb->setSelected(selIdx);
            cb->setMaxVisible(8);
            const char* const* names = p->enumNames;
            cb->on(ExEvent::Change, [this, name, names](ExBasic&, int32 v) { (void)applyAttr(name, names[v]); });
            editor = cb;
            break;
        }
        case ExType::Font:
        case ExType::Image: {
            ExComboBox* cb = chrome(ExComboBox::create(rows));
            cb->setGeometry(ex, y + 1, ew, 26);
            const std::vector<std::string> ids = ed.resourceIds(p->type == ExType::Font);
            std::string itemsText = (p->type == ExType::Font) ? "(기본 폰트)" : "(없음)";
            int32 selIdx = mixed ? -1 : 0;
            const std::string cur = mixed ? std::string() : UiEditor::attr(n, name);
            for (size_t i = 0; i < ids.size(); ++i) {
                // The combo splits on '|'. Escape only the display label, never the stored id.
                itemsText += '|';
                for (const char ch : ids[i]) {
                    if (ch == '|') itemsText += "&#124;";
                    else if (ch == '&') itemsText += "&amp;";
                    else itemsText += ch;
                }
                if (ids[i] == cur) {
                    selIdx = static_cast<int32>(i) + 1;
                }
            }
            cb->setItems(itemsText);
            cb->setSelected(selIdx);
            cb->setMaxVisible(8);
            cb->on(ExEvent::Change, [this, name, ids](ExBasic&, int32 v) {
                if (v < 0 || static_cast<size_t>(v) > ids.size()) return;
                (void)applyAttr(name, v == 0 ? std::string() : ids[static_cast<size_t>(v - 1)]);
            });
            editor = cb;
            break;
        }
        case ExType::Flags: {
            uint32 all = ~0U, any = 0U;
            for (const UiPath& path : selectedPaths) {
                const uint32 flags = nodeFlags(ed.node(path), *p);
                all &= flags;
                any |= flags;
            }
            size_t count = 0U;
            while (count < 32U && p->enumNames != nullptr && p->enumNames[count] != nullptr) {
                ++count;
            }
            const int32 gap = 3;
            const int32 chipW = count == 0U ? 0 : std::max(1, (ew - gap * static_cast<int32>(count - 1U)) /
                                                               static_cast<int32>(count));
            for (size_t i = 0; i < count; ++i) {
                const uint32 bit = 1U << i;
                const bool checked = (all & bit) != 0U;
                const std::string flag = p->enumNames[i];
                ExXmlButton* chip = mkButton(rows, ex + static_cast<int32>(i) * (chipW + gap), y + 1,
                                          chipW, 26, flag, checked ? cAccent : cButton, 10);
                if (!checked && (any & bit) != 0U) {
                    chip->setBorderWidth(1);
                    chip->setBorderColor(cSet);
                }
                chip->on(ExEvent::Click, [this, p, name, flag, bit](ExBasic&, int32) {
                    if (testMode) return;
                    const bool enable = !std::all_of(selectedPaths.begin(), selectedPaths.end(),
                        [this, p, bit](const UiPath& path) { return (nodeFlags(ed.node(path), *p) & bit) != 0U; });
                    std::string err;
                    if (!ed.setFlag(selectedPaths, name, flag, enable, err)) {
                        status(err, true);
                        return;
                    }
                    edited();
                    status(name + " " + flag + (enable ? " 켬" : " 끔"));
                });
                if (i == 0U) editor = chip;
            }
            break;
        }
        default: {
            EdField* f = EdField::create(rows, this);
            f->setGeometry(ex, y + 1, ew, 26);
            f->setText(mixed ? std::string() : UiEditor::attr(n, name));
            std::string ph = (p->defval != nullptr && *p->defval != '\0') ? p->defval : liveVal;
            if (mixed) {
                ph = "— 여러 값 —";
            }
            if (name == "id" && !set && live != nullptr) {
                ph = live->getId() + " (자동)";
            }
            f->setPlaceholder(ph);
            f->setSwatch(p->type == ExType::Color);
            f->key = name;
            f->onCommit = [this, name](const std::string& v) { return applyAttr(name, v); };
            fields.push_back(f);
            editor = f;
            break;
        }
    }
    editors[name] = editor;
    if (set && !fixed) {
        ExXmlButton* rb = mkButton(rows, kRightW - 34, y + 2, 24, 24, "×", cButton, 14);
        rb->on(ExEvent::Click, [this, name](ExBasic&, int32) { (void)applyAttr(name, std::string()); });
    }
}

void EditorView::addEventRow(ExBasic* rows, int32 y, ExEvent ev, const ExXmlNode* n) {
    const std::string attrName = exEventAttr(ev);
    const std::string cur = UiEditor::attr(n, attrName);
    (void)mkLabel(rows, 12, y, 104, 26, attrName, cur.empty() ? 0xFFC8CCD4U : cSet, 13);
    EdField* f = EdField::create(rows, this);
    f->setGeometry(116, y + 1, kRightW - 116 - 40, 26);
    f->setText(cur);
    f->setPlaceholder(ed.suggestHandler(sel, ev));
    f->key = attrName;
    f->onCommit = [this, attrName](const std::string& v) { return applyAttr(attrName, v); };
    fields.push_back(f);
    editors[attrName] = f;
    if (cur.empty()) {
        ExXmlButton* add = mkButton(rows, kRightW - 34, y + 2, 24, 24, "+", cAccent, 15);
        const UiPath p = sel;
        add->on(ExEvent::Click, [this, attrName, ev, p](ExBasic&, int32) {
            const std::string h = ed.suggestHandler(p, ev);
            if (applyAttr(attrName, h)) {
                status("콜백 추가: " + attrName + " → " + h + "()  (코드 생성 시 함수가 만들어집니다)");
            }
        });
        editors[attrName + "+"] = add;
    } else {
        ExXmlButton* rb = mkButton(rows, kRightW - 34, y + 2, 24, 24, "×", cButton, 14);
        rb->on(ExEvent::Click, [this, attrName](ExBasic&, int32) { (void)applyAttr(attrName, std::string()); });
    }
}

void EditorView::addProjectLinkRow(ExBasic* rows, int32& y, const ExXmlNode* n) {
    const std::string widget = UiEditor::attr(n, "id");
    if (widget.empty() || !UiEditor::attr(n, "onClick").empty()) {
        const char* help = widget.empty() ? "프로젝트 링크를 쓰려면 위젯의 id를 지정하세요."
                                         : "프로젝트 링크를 쓰려면 onClick 코드 핸들러를 지우세요.";
        (void)mkLabel(rows, 12, y, kRightW - 24, 26, help, cDim, 12);
        y += kRowH;
        return;
    }
    const ExProjectModule* source = project->module(activeModule);
    const ExProjectLink* link = project->link(activeModule, widget);
    const bool isDialog = source->kind == ExProjectModule::Dialog;
    std::string items = "(없음)";
    std::vector<std::string> targets;
    int32 selected = 0;
    if (isDialog) {
        items += "|대화상자 닫기";
        if (link != nullptr && link->action == ExProjectLink::Close) selected = 1;
    } else {
        for (const ExProjectModule& module : project->modules) {
            if (module.kind != ExProjectModule::Dialog) continue;
            targets.push_back(module.id);
            items += "|" + module.id + " 열기";
            if (link != nullptr && link->target == module.id) selected = static_cast<int32>(targets.size());
        }
    }
    (void)mkLabel(rows, 12, y, 104, 26, "프로젝트 링크", cText, 12);
    ExComboBox* pick = chrome(ExComboBox::create(rows));
    pick->setGeometry(116, y + 1, kRightW - 128, 26);
    pick->setItems(items);
    pick->setSelected(selected);
    pick->setMaxVisible(8);
    pick->on(ExEvent::Change, [this, widget, module = activeModule, isDialog, targets](ExBasic&, int32 i) {
        if (project == nullptr || module != activeModule || i < 0) return;
        if (i == 0) setProjectLink(widget, "", "");
        else if (isDialog && i == 1) setProjectLink(widget, "close", "");
        else if (!isDialog && static_cast<size_t>(i) <= targets.size()) {
            setProjectLink(widget, "open", targets[static_cast<size_t>(i) - 1U]);
        }
    });
    editors["projectLink"] = pick;
    y += kRowH;
    (void)mkLabel(rows, 12, y, kRightW - 24, 22, "Ctrl+S로 모듈과 프로젝트 링크를 함께 저장합니다.", cDim, 11);
    y += 26;
}

void EditorView::setProjectLink(const std::string& widget, const std::string& action, const std::string& target) {
    if (testMode || project == nullptr) return;
    ExProject validated;
    std::string err;
    if (!snapshotProject(validated, err) || !validated.setLink(activeModule, widget, action, target, err)) {
        status("프로젝트 링크 변경 실패: " + err, true);
        needPanels = true;
        return;
    }
    project->links = std::move(validated.links);
    needPanels = true;
    confirmPending.clear();
    status("프로젝트 링크 변경: " + activeModule + "." + widget + "  (Ctrl+S로 저장)");
}

bool EditorView::applyAttr(const std::string& name, const std::string& value) {
    if (testMode) {
        status("테스트를 끝낸 뒤 속성을 편집하세요.", true);
        needPanels = true;
        return false;
    }
    if (project != nullptr && (name == "id" || (name == "onClick" && !value.empty()))) {
        const std::string id = UiEditor::attr(ed.node(sel), "id");
        if (project->link(activeModule, id) != nullptr && (name != "id" || value != id)) {
            status("먼저 콜백 탭에서 프로젝트 링크를 제거하세요.", true);
            needPanels = true;
            return false;
        }
    }
    std::string err;
    const bool ok = selectedPaths.size() > 1U ? ed.setAttrs(selectedPaths, name, value, err)
                                               : ed.setAttr(sel, name, value, err);
    if (!ok) {
        status(err, true);
        needPanels = true; // show the document value again
        return false;
    }
    status(value.empty() ? name + " → 기본값" : name + " = " + value);
    edited();
    return true;
}

// Selection, palette, canvas
//
int EditorView::itemIndex(const UiPath& p) const {
    for (size_t i = 0; i < items.size(); ++i) {
        if (items[i].path == p) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool EditorView::selectById(const std::string& id) {
    bool found = false;
    ed.walk([&](const UiPath& p, const ExXmlNode* n, int) {
        if (!found && UiEditor::attr(n, "id") == id) {
            select(p);
            found = true;
        }
    });
    return found;
}

bool EditorView::isSelected(const UiPath& p) const {
    return std::find(selectedPaths.begin(), selectedPaths.end(), p) != selectedPaths.end();
}

void EditorView::select(const UiPath& p, bool extend) {
    cancelDrag();
    if (!extend || p.empty()) {
        if (p == sel && selectedPaths.size() == 1U && selectedPaths.front() == p) {
            return;
        }
        (void)commitFocused();
        sel = p;
        selectedPaths.assign(1U, sel);
    } else {
        // An unfinished inspector edit belongs to the old selection.
        (void)commitFocused();
        const UiPath parent(p.begin(), p.end() - 1);
        if (sel.empty()) {
            selectedPaths.clear();
        } else if (UiPath(sel.begin(), sel.end() - 1) != parent) {
            select(p);
            return;
        }
        const auto it = std::find(selectedPaths.begin(), selectedPaths.end(), p);
        if (it == selectedPaths.end()) {
            selectedPaths.push_back(p);
            sel = p;
        } else if (selectedPaths.size() > 1U) {
            const bool wasPrimary = sel == p;
            selectedPaths.erase(it);
            if (wasPrimary) {
                sel = selectedPaths.back();
            }
        } else {
            select(parent);
            return;
        }
    }
    inspScroll = 0;
    needPanels = true;
    needOverlay = true;
}

ExRect EditorView::selectionRect() const {
    if (selectedPaths.empty()) {
        return displayLocalRect(sel);
    }
    if (selectedPaths.size() == 1U) {
        return displayLocalRect(selectedPaths.front());
    }
    int32 l = INT_MAX, t = INT_MAX, r = INT_MIN, b = INT_MIN;
    for (const UiPath& p : selectedPaths) {
        const ExRect q = displayLocalRect(p);
        l = std::min(l, q.x);
        t = std::min(t, q.y);
        r = std::max(r, q.x + q.w);
        b = std::max(b, q.y + q.h);
    }
    return (l == INT_MAX) ? ExRect(0, 0, 0, 0) : ExRect(l, t, r - l, b - t);
}

ExRect EditorView::displayLocalRect(const UiPath& p) const {
    if (p.empty()) {
        return ExRect(0, 0, screenW, screenH);
    }
    const int idx = itemIndex(p);
    if (idx < 0) {
        return localRect(p);
    }
    const ExRect live = items[static_cast<size_t>(idx)].rc;
    const ExRect parent = parentOrigin(p);
    return ExRect(live.x - parent.x, live.y - parent.y, live.w, live.h);
}

void EditorView::arm(const ExClass* k) {
    if (!UiEditor::canPlace(k) || testMode) k = nullptr;
    cancelDrag();
    armedClass = k;
    updatePalette();
    if (k != nullptr) {
        status(std::string(k->tag) + ": 캔버스에서 드래그해 배치하세요 (클릭하면 기본 크기, Esc 취소)");
    } else {
        status("선택 모드");
    }
}

void EditorView::updatePalette(int32 pageDelta) {
    // Reserve space for the tree and keep its position stable on a short last page.
    const int32 top = 34, step = 36;
    const int32 h = pnlLeft->getH();
    const int32 count = static_cast<int32>(palette.size());
    const int32 rows = std::max(1, std::min((count + 1) / 2, (h - top - 8 - 28 - 60 - 10) / step));
    const int32 perPage = rows * 2;
    const int32 pages = std::max(1, (count + perPage - 1) / perPage);
    if (pageDelta == 0 && armedClass != nullptr) {
        // A resize or --arm should reveal the selected class.
        for (int32 i = 0; i < count; ++i) {
            if (palette[i].first == armedClass) paletteFirst = i;
        }
    }
    const int32 page = std::clamp(paletteFirst / perPage + pageDelta, 0, pages - 1);
    paletteFirst = page * perPage;
    btnPalettePrev->setVisible(pages > 1);
    btnPaletteNext->setVisible(pages > 1);
    btnPalettePrev->setEnabled(page > 0);
    btnPaletteNext->setEnabled(page + 1 < pages);
    lblPalette->setAlign(pages > 1 ? ExAlignCenter : ExAlignLeft);
    lblPalette->setText(pages > 1 ? std::to_string(page + 1) + "/" + std::to_string(pages) : "위젯 팔레트");
    for (int32 i = 0; i < count; ++i) {
        const auto& [klass, button] = palette[i];
        const int32 slot = i - paletteFirst;
        const bool visible = slot >= 0 && slot < perPage;
        button->setVisible(visible);
        if (!visible) continue;
        button->setY(top + (slot / 2) * step);
        button->setEnabled(!testMode);
        button->setBg(klass == armedClass ? cAccent : cButton);
    }
    const int32 treeY = top + rows * step + 8;
    const bool showTitle = h - treeY >= 28 + 60;
    lblTree->setY(treeY);
    lblTree->setVisible(showTitle);
    const int32 listY = treeY + (showTitle ? 28 : 0);
    lstTree->setGeometry(10, listY, kLeftW - 20, std::max(1, h - listY - 10));
}

ExRect EditorView::localRect(const UiPath& p) const {
    const ExXmlNode* n = ed.node(p);
    return ExRect(UiEditor::intAttr(n, "x"), UiEditor::intAttr(n, "y"), UiEditor::intAttr(n, "w"),
                  UiEditor::intAttr(n, "h"));
}

ExRect EditorView::parentOrigin(const UiPath& p) const {
    if (p.empty()) {
        return ExRect(0, 0, 0, 0);
    }
    const UiPath pp(p.begin(), p.end() - 1);
    const int idx = itemIndex(pp);
    return (idx >= 0) ? items[static_cast<size_t>(idx)].rc : ExRect(0, 0, 0, 0);
}

int EditorView::hitTest(int32 x, int32 y, HitMode mode) const {
    for (size_t i = items.size(); i-- > 0;) {
        const EditorItem& it = items[i];
        if (!contains(it.clip, x, y) || !it.isVisible() ||
            (mode != HitMode::Widget && (it.klass == nullptr || !it.klass->container))) {
            continue;
        }
        if (mode == HitMode::DropParent) {
            if (std::any_of(selectedPaths.begin(), selectedPaths.end(), [&it](const UiPath& p) {
                    return it.path.size() >= p.size() && std::equal(p.begin(), p.end(), it.path.begin());
                })) {
                continue;
            }
        }
        return static_cast<int>(i);
    }
    return -1;
}

bool EditorView::allSelectedVisible() const {
    if (selectedPaths.empty()) return false;
    for (const UiPath& p : selectedPaths) {
        const int idx = itemIndex(p);
        if (idx < 0 || !items[static_cast<size_t>(idx)].isVisible()) return false;
    }
    return true;
}

int EditorView::handleAt(int32 x, int32 y) const {
    if (sel.empty() || previewScale != 100 || !allSelectedVisible()) {
        return -1;
    }
    const ExRect local = selectionRect();
    const ExRect parent = parentOrigin(sel);
    const ExRect r(parent.x + local.x, parent.y + local.y, local.w, local.h);
    const int32 xs[3] = { r.x, r.x + r.w / 2, r.x + r.w };
    const int32 ys[3] = { r.y, r.y + r.h / 2, r.y + r.h };
    static const int kPos[8][2] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 2, 1 }, { 2, 2 }, { 1, 2 }, { 0, 2 }, { 0, 1 } };
    for (int h = 0; h < 8; ++h) {
        if (std::abs(x - xs[kPos[h][0]]) <= kHandle / 2 + 2 && std::abs(y - ys[kPos[h][1]]) <= kHandle / 2 + 2) {
            return h;
        }
    }
    return -1;
}

void EditorView::beginDrag(DragMode mode) {
    drag = mode;
    moved = false;
    dragPaths = selectedPaths;
    dragRects.clear();
    previewRects.clear();
    if (mode == DragCreate) return;
    origLocal = dragLocal = selectionRect();
    for (const UiPath& p : dragPaths) {
        dragRects.push_back(localRect(p));
    }
}

void EditorView::cancelDrag() {
    if (drag == DragNone) return;
    // canvasMove previews geometry on live widgets without editing the XML.
    if (moved && drag != DragCreate) needDesign = true;
    drag = DragNone;
    needOverlay = true;
}

bool EditorView::checkDrag() {
    if (drag == DragNone) return false;
    if (testMode || textMode || dialogOpen() || dragPaths != selectedPaths ||
        (drag != DragCreate && (sel.empty() || !allSelectedVisible()))) {
        cancelDrag();
        return false;
    }
    return true;
}

void EditorView::canvasPress(int32 x, int32 y, bool extend) {
    if (testMode) return;
    cancelDrag();
    (void)commitFocused();
    pressPt = ExPoint(x, y);
    if (armedClass != nullptr) {
        if (previewScale != 100) {
            status("배치하려면 미리보기를 100%로 전환하세요.");
            return;
        }
        beginDrag(DragCreate);
        const int32 sx = snap(std::max(0, std::min(screenW, x)), gridEnabled);
        const int32 sy = snap(std::max(0, std::min(screenH, y)), gridEnabled);
        rubber = ExRect(sx, sy, 0, 0);
        pressPt = ExPoint(sx, sy);
        needOverlay = true;
        return;
    }
    const int h = handleAt(x, y);
    if (h >= 0) {
        beginDrag(DragResize);
        handle = h;
        return;
    }
    const int idx = hitTest(x, y, HitMode::Widget);
    const UiPath p = (idx >= 0) ? items[static_cast<size_t>(idx)].path : UiPath();
    if (extend) {
        const bool wasSelected = isSelected(p);
        select(p, true);
        if ((wasSelected && !isSelected(p)) || !allSelectedVisible()) {
            needOverlay = true;
            return;
        }
    } else if (!isSelected(p) || !allSelectedVisible()) {
        // A plain press on a mixed tree selection moves only the visible item under the pointer.
        select(p);
    } else if (sel != p) {
        sel = p;
        needPanels = true;
    }
    if (previewScale != 100) {
        needOverlay = true;
        return;
    }
    if (!sel.empty() && isSelected(p)) {
        beginDrag(DragMove);
    }
    needOverlay = true;
}

void EditorView::canvasMove(int32 x, int32 y) {
    if (!checkDrag()) return;
    const int32 dx = x - pressPt.x;
    const int32 dy = y - pressPt.y;
    if (!moved && std::abs(dx) + std::abs(dy) < 3) {
        return;
    }
    moved = true;
    switch (drag) {
        case DragMove: {
            const int32 nx = snap(origLocal.x + dx, gridEnabled);
            const int32 ny = snap(origLocal.y + dy, gridEnabled);
            dragLocal = ExRect(nx, ny, origLocal.w, origLocal.h);
            break;
        }
        case DragResize: {
            int32 l = origLocal.x, t = origLocal.y, r = origLocal.x + origLocal.w, b = origLocal.y + origLocal.h;
            if (handle == 0 || handle == 6 || handle == 7) l = std::min(r - 1, snap(l + dx, gridEnabled));
            if (handle == 2 || handle == 3 || handle == 4) r = std::max(l + 1, snap(r + dx, gridEnabled));
            if (handle == 0 || handle == 1 || handle == 2) t = std::min(b - 1, snap(t + dy, gridEnabled));
            if (handle == 4 || handle == 5 || handle == 6) b = std::max(t + 1, snap(b + dy, gridEnabled));
            dragLocal = ExRect(l, t, r - l, b - t);
            break;
        }
        case DragCreate: {
            const int32 ex = snap(std::max(0, std::min(screenW, x)), gridEnabled);
            const int32 ey = snap(std::max(0, std::min(screenH, y)), gridEnabled);
            rubber = ExRect(std::min(pressPt.x, ex), std::min(pressPt.y, ey), std::abs(ex - pressPt.x),
                            std::abs(ey - pressPt.y));
            break;
        }
        default:
            return;
    }
    previewRects.clear();
    if (drag == DragMove || drag == DragResize) {
        const float64 sx = (origLocal.w > 0) ? static_cast<float64>(dragLocal.w) / origLocal.w : 1.;
        const float64 sy = (origLocal.h > 0) ? static_cast<float64>(dragLocal.h) / origLocal.h : 1.;
        const int32 dxLocal = dragLocal.x - origLocal.x;
        const int32 dyLocal = dragLocal.y - origLocal.y;
        for (const ExRect& r : dragRects) {
            if (drag == DragMove) {
                previewRects.emplace_back(r.x + dxLocal, r.y + dyLocal, r.w, r.h);
            } else {
                const int32 nx = dragLocal.x + static_cast<int32>(std::lround((r.x - origLocal.x) * sx));
                const int32 ny = dragLocal.y + static_cast<int32>(std::lround((r.y - origLocal.y) * sy));
                const int32 nw = std::max(1, static_cast<int32>(std::lround(r.w * sx)));
                const int32 nh = std::max(1, static_cast<int32>(std::lround(r.h * sy)));
                previewRects.emplace_back(nx, ny, nw, nh);
            }
        }
    }
    if (drag == DragMove || drag == DragResize) {
        for (size_t i = 0; i < selectedPaths.size() && i < previewRects.size(); ++i) {
            const int idx = itemIndex(selectedPaths[i]);
            if (idx >= 0 && items[static_cast<size_t>(idx)].live != nullptr) {
                const ExRect& r = previewRects[i];
                items[static_cast<size_t>(idx)].live->setGeometry(r.x, r.y, r.w, r.h);
            }
        }
        status(std::to_string(dragLocal.x) + ", " + std::to_string(dragLocal.y) + "   " +
               std::to_string(dragLocal.w) + " × " + std::to_string(dragLocal.h));
    }
    if (overlay != nullptr) {
        overlay->refresh();
    }
}

void EditorView::canvasRelease(int32 x, int32 y) {
    if (!checkDrag()) return;
    const DragMode mode = drag;
    drag = DragNone;
    needOverlay = true;
    std::string err;
    if ((mode == DragMove || mode == DragResize) && moved) {
        bool reparented = false;
        if (mode == DragMove && !previewRects.empty()) {
            const int containerIndex = hitTest(x, y, HitMode::DropParent);
            if (containerIndex >= 0) {
                const UiPath destination = items[static_cast<size_t>(containerIndex)].path;
                const UiPath sourceParent(sel.begin(), sel.end() - 1);
                if (destination != sourceParent) {
                    const ExRect sourceOrigin = parentOrigin(sel);
                    const ExRect target = items[static_cast<size_t>(containerIndex)].rc;
                    std::vector<UiGeometry> movedGeometry;
                    for (size_t i = 0; i < selectedPaths.size() && i < previewRects.size(); ++i) {
                        const ExRect& r = previewRects[i];
                        movedGeometry.push_back({ selectedPaths[i], sourceOrigin.x + r.x - target.x,
                                                  sourceOrigin.y + r.y - target.y, r.w, r.h });
                    }
                    std::vector<UiPath> movedPaths;
                    if (ed.moveMany(selectedPaths, destination, movedGeometry, movedPaths, err)) {
                        selectedPaths = movedPaths;
                        if (!selectedPaths.empty()) sel = selectedPaths.back();
                        edited();
                        status("위젯을 새 컨테이너로 이동");
                        reparented = true;
                    } else {
                        status(err, true);
                    }
                }
            }
        }
        std::vector<UiGeometry> geometries;
        if (!reparented) {
            for (size_t i = 0; i < selectedPaths.size() && i < previewRects.size(); ++i) {
                const ExRect& r = previewRects[i];
                geometries.push_back({ selectedPaths[i], r.x, r.y, r.w, r.h });
            }
        }
        if (!reparented && !ed.setGeometries(geometries, err)) {
            status(err, true);
        }
        if (!reparented) edited();
    } else if (mode == DragCreate) {
        const int ci = hitTest(pressPt.x, pressPt.y, HitMode::Container);
        if (ci < 0) return; // A hidden screen cannot serve as a fallback parent.
        const EditorItem& parent = items[static_cast<size_t>(ci)];
        const ExClass* k = armedClass;
        ExRect r = rubber;
        if (r.w < 6 && r.h < 6) {
            int32 w = 0, h = 0;
            UiEditor::defaultSize(k, w, h);
            r = ExRect(pressPt.x, pressPt.y, w, h);
        }
        UiPath created;
        if (ed.addWidget(parent.path, k, r.x - parent.rc.x, r.y - parent.rc.y, r.w, r.h, created, err)) {
            arm(nullptr);
            select(created);
            edited();
            status(std::string(k->tag) + " 추가: " + UiEditor::attr(ed.node(created), "id") +
                   "  (오른쪽에서 속성과 콜백을 편집하세요)");
        } else {
            status(err, true);
        }
    }
}

void EditorView::paintOverlay(ExglCtx& gl, const ExglCtx::Rect& rc) {
    ExglCtx* const gc = &gl;
    const float64 ox = rc.x + kPad;
    const float64 oy = rc.y + kPad;
    if (gridEnabled) {
        source(gc, 0x1CFFFFFFU);
        gc->setLineWidth(1.);
        gc->newPath();
        for (int32 x = 16; x < screenW; x += 16) {
            gc->moveTo(ox + x + .5, oy);
            gc->lineTo(ox + x + .5, oy + screenH);
        }
        for (int32 y = 16; y < screenH; y += 16) {
            gc->moveTo(ox, oy + y + .5);
            gc->lineTo(ox + screenW, oy + y + .5);
        }
        gc->stroke();
    }
    // every widget gets a faint outline so empty panels and labels stay visible
    gc->setLineWidth(1.);
    for (const EditorItem& it : items) {
        if (it.path.empty() || it.clip.w <= 0 || it.clip.h <= 0 || !it.isVisible()) {
            continue;
        }
        source(gc, 0x30FFFFFFU);
        gc->newPath();
        gc->rectangle(ox + it.rc.x + .5, oy + it.rc.y + .5, std::max(0, it.rc.w - 1), std::max(0, it.rc.h - 1));
        gc->stroke();
    }
    // screen size under the screen
    overlay->textAt(gl, std::to_string(screenW) + " × " + std::to_string(screenH),
             ExglCtx::Rect(ox, oy + screenH + 2., 200., 18.), ExAlignLeft, ExAlignTop, 0xFF929292U);

    // Outline visible members even when a hidden sibling prevents group resizing.
    const bool rootSelected = selectedPaths.size() == 1U && selectedPaths.front().empty();
    const bool draggingSelection = (drag == DragMove || drag == DragResize) && moved;
    bool sharedFrame = !selectedPaths.empty();
    for (size_t i = 0; i < selectedPaths.size(); ++i) {
        const int idx = itemIndex(selectedPaths[i]);
        if (idx < 0 || !items[static_cast<size_t>(idx)].isVisible()) {
            sharedFrame = false;
            continue;
        }
        ExRect member = items[static_cast<size_t>(idx)].rc;
        if (draggingSelection && i < previewRects.size()) {
            const ExRect po = parentOrigin(selectedPaths[i]);
            const ExRect& local = previewRects[i];
            member = ExRect(po.x + local.x, po.y + local.y, local.w, local.h);
        }
        source(gc, selectedPaths[i] == sel ? cAccent : cSet);
        gc->setLineWidth(1.5);
        gc->newPath();
        gc->rectangle(ox + member.x - .5, oy + member.y - .5, member.w + 1., member.h + 1.);
        gc->stroke();

        if (!selectedPaths[i].empty()) {
            const ExProp* anchor = ExBasic::klass.findProp("anchor");
            const uint32 anchors = nodeFlags(ed.node(selectedPaths[i]), *anchor);
            UiPath parentPath(selectedPaths[i].begin(), selectedPaths[i].end() - 1);
            const int parentIdx = itemIndex(parentPath);
            if (parentIdx >= 0) {
                const ExRect parent = items[static_cast<size_t>(parentIdx)].rc;
                source(gc, 0xD050E3C2U);
                gc->setLineWidth(1.);
                gc->newPath();
                if ((anchors & ExAnchorLeft) != 0U) {
                    gc->moveTo(ox + parent.x, oy + member.y + member.h / 2.);
                    gc->lineTo(ox + member.x, oy + member.y + member.h / 2.);
                }
                if ((anchors & ExAnchorRight) != 0U) {
                    gc->moveTo(ox + member.x + member.w, oy + member.y + member.h / 2.);
                    gc->lineTo(ox + parent.x + parent.w, oy + member.y + member.h / 2.);
                }
                if ((anchors & ExAnchorTop) != 0U) {
                    gc->moveTo(ox + member.x + member.w / 2., oy + parent.y);
                    gc->lineTo(ox + member.x + member.w / 2., oy + member.y);
                }
                if ((anchors & ExAnchorBottom) != 0U) {
                    gc->moveTo(ox + member.x + member.w / 2., oy + member.y + member.h);
                    gc->lineTo(ox + member.x + member.w / 2., oy + parent.y + parent.h);
                }
                gc->stroke();
            }
        }
    }
    if (sharedFrame) {
        const ExRect po = parentOrigin(sel);
        ExRect localBounds = selectionRect();
        if (draggingSelection) {
            localBounds = dragLocal;
        }
        const ExRect r(po.x + localBounds.x, po.y + localBounds.y, localBounds.w, localBounds.h);
        source(gc, cAccent);
        gc->setLineWidth(rootSelected ? 2. : 1.5);
        gc->newPath();
        gc->rectangle(ox + r.x - .5, oy + r.y - .5, r.w + 1., r.h + 1.);
        gc->stroke();
        if (!rootSelected && previewScale == 100) {
            const float64 xs[3] = { ox + r.x, ox + r.x + r.w / 2., ox + r.x + r.w };
            const float64 ys[3] = { oy + r.y, oy + r.y + r.h / 2., oy + r.y + r.h };
            static const int kPos[8][2] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 2, 1 }, { 2, 2 }, { 1, 2 }, { 0, 2 }, { 0, 1 } };
            const float64 hs = kHandle;
            for (int h = 0; h < 8; ++h) {
                const float64 hx = std::round(xs[kPos[h][0]] - hs / 2.);
                const float64 hy = std::round(ys[kPos[h][1]] - hs / 2.);
                source(gc, 0xFFFFFFFFU);
                gc->newPath();
                gc->rectangle(hx, hy, hs, hs);
                gc->fill();
                source(gc, cAccent);
                gc->setLineWidth(1.);
                gc->newPath();
                gc->rectangle(hx + .5, hy + .5, hs - 1., hs - 1.);
                gc->stroke();
            }
            if (draggingSelection) {
                const std::string tip = std::to_string(dragLocal.x) + ", " + std::to_string(dragLocal.y) + "  " +
                                        std::to_string(dragLocal.w) + "×" + std::to_string(dragLocal.h);
                const ExglCtx::Rect tr(ox + r.x, oy + r.y - 22., 150., 18.);
                overlay->fill(gc, tr, 3., 0xE0000000U);
                overlay->textAt(gl, tip, ExglCtx::Rect(tr.x + 6., tr.y, tr.w - 12., tr.h), ExAlignLeft, ExAlignMiddle, cText);
            }
        }
    }
    // rubber band while placing a new widget
    if (drag == DragCreate && moved) {
        const ExglCtx::Rect rr(ox + rubber.x, oy + rubber.y, static_cast<float64>(rubber.w), static_cast<float64>(rubber.h));
        overlay->fill(gc, rr, 0., 0x303D7EFFU);
        source(gc, cAccent);
        gc->setLineWidth(1.);
        gc->newPath();
        gc->rectangle(rr.x + .5, rr.y + .5, std::max(0., rr.w - 1.), std::max(0., rr.h - 1.));
        gc->stroke();
        if (armedClass != nullptr) {
            overlay->textAt(gl, std::string(armedClass->tag) + "  " + std::to_string(rubber.w) + "×" + std::to_string(rubber.h),
                     ExglCtx::Rect(rr.x, rr.y - 20., 200., 18.), ExAlignLeft, ExAlignMiddle, cText);
        }
    }
}

// Text fields
//
EdField* EditorView::nextField(int dir) const {
    const int count = static_cast<int>(fields.size());
    int i = dir > 0 ? -1 : count;
    if (focus) {
        const auto current = std::find(fields.begin(), fields.end(), focus);
        if (current == fields.end()) return nullptr; // the path field is outside the inspector
        i = static_cast<int>(current - fields.begin());
    }
    for (i += dir; i >= 0 && i < count; i += dir) {
        EdField* field = fields[static_cast<size_t>(i)];
        if (ExFocusScope::available(*inspRows, field)) return field;
    }
    return nullptr;
}

void EditorView::focusField(EdField* f) {
    if (f == focus || (f && !ExFocusScope::available(*chromeRoot, f))) {
        return;
    }
    if (focus != nullptr) {
        (void)commitFocused();
    }
    if (f && host.window()->giveFocus(f) == f) {
        focus = f;
        f->setFocused(true);
    }
}

EdField* EditorView::releaseField() {
    EdField* f = focus;
    if (f) {
        focus = nullptr;
        f->setFocused(false);
        if (host.window()->getFocused() == f) host.window()->giveFocus(nullptr);
    }
    return f;
}

bool EditorView::commitFocused() {
    EdField* f = releaseField();
    return !f || f->commit();
}

void EditorView::revertFocused() {
    if (EdField* f = releaseField()) f->revert();
}

void EditorView::pointerDown(int32 x, int32 y) {
    if (dialogOpen() || !focus) return;
    int32 ax = 0, ay = 0;
    for (ExWidget* w = focus; w != nullptr && ExIsBase<ExBasic>(w); w = w->getParent()) {
        ax += static_cast<ExBasic*>(w)->getX();
        ay += static_cast<ExBasic*>(w)->getY();
    }
    if (!contains(ExRect(ax, ay, focus->getW(), focus->getH()), x, y)) {
        (void)commitFocused();
    }
}

bool EditorView::key(const ExKey& k) {
    if (k.code == ExKeyCode::Char && (k.mods & (ExModCtrl | ExModAlt)) == ExModCtrl) {
        switch (k.ch) {
            case U'+': case U'=': changeFontSize(1); return true;
            case U'-': changeFontSize(-1); return true;
            case U'0': changeFontSize(0); return true;
            default: break;
        }
    }
    if (dialogOpen()) return fileDlg.key(k);
    if (menus != nullptr && menus->key(k)) return true;
    if (k.code == ExKeyCode::Escape && drag != DragNone) {
        arm(nullptr);
        return true;
    }
    const bool ctrl = (k.mods & (ExModCtrl | ExModAlt)) == ExModCtrl && k.text.empty();
    const bool shift = (k.mods & ExModShift) != 0U;
    if (auto* combo = openCombo()) {
        if (!ctrl && k.code != ExKeyCode::Tab) {
            // Let the popup handle navigation and Escape before any canvas shortcuts.
            (void)ExHost::dispatchKeyTo(*chromeRoot, k);
            return true;
        }
        combo->close();
    }
    if (workbenchKey(k)) return true;
    if (focus != nullptr) {
        EdField* f = focus;
        if (ctrl && k.code == ExKeyCode::Char) {
            if (k.ch == 'a') {
                f->selectAll();
            } else if (k.ch == 'x' || k.ch == 'c' || k.ch == 'v') {
                f->clipboard(k.ch);
            } else if (k.ch == 'g') {
                if (commitFocused()) cmdGenerate();

            } else if (k.ch == 'z') {
                f->revert();
            }
            return true;
        }
        switch (k.code) {
            case ExKeyCode::Char: f->textInput({ExTextInput::Commit, k.text}); break;
            case ExKeyCode::BackSpace: f->backspace(); break;
            case ExKeyCode::Delete: f->erase(); break;
            case ExKeyCode::Left: f->moveCaret(-1, shift); break;
            case ExKeyCode::Right: f->moveCaret(1, shift); break;
            case ExKeyCode::Home: f->home(shift); break;
            case ExKeyCode::End: f->end(shift); break;
            case ExKeyCode::Return: (void)commitFocused(); break;
            case ExKeyCode::Escape: revertFocused(); break;
            case ExKeyCode::Tab:
            case ExKeyCode::Down:
            case ExKeyCode::Up: {
                const int dir = (k.code == ExKeyCode::Up || shift) ? -1 : 1;
                EdField* next = nextField(dir);
                const bool ok = commitFocused();
                if (next != nullptr) {
                    if (needPanels) {
                        refocusKey = ok ? next->key : f->key; // the rows are rebuilt before the next frame
                    } else {
                        focusField(next);
                    }
                }
                break;
            }
            default:
                break;
        }
        return true;
    }
    if (ctrl && k.code == ExKeyCode::Char) {
        const char ch = static_cast<char>(std::tolower(static_cast<unsigned char>(k.ch)));
        if (shift) {
            switch (ch) {
                case 'l': cmdAlign(0); return true;
                case 'r': cmdAlign(2); return true;
                case 't': cmdAlign(3); return true;
                case 'b': cmdAlign(5); return true;
                case 'h': cmdDistribute(true); return true;
                case 'v': cmdDistribute(false); return true;
                case 'e': cmdAlign(1); return true;
                case 'm': cmdAlign(4); return true;
                default: break;
            }
        }
        switch (ch) {
            case 'z': shift ? cmdRedo() : cmdUndo(); return true;
            case 'y': cmdRedo(); return true;
            case 'd': cmdDuplicate(); return true;
            case 'g': cmdGenerate(); return true;
            default: return false;
        }
    }
    if (testMode) {
        // Test the mounted screen without allowing Tab or activation to reach the editor.
        ExWidget* root = projectTestHost ? static_cast<ExWidget*>(projectTestHost) : doc.screen();
        if (root) (void)ExHost::dispatchKeyTo(*root, k);
        return true;
    }
    const int32 step = shift ? 10 : 1;
    switch (k.code) {
        case ExKeyCode::Delete:
        case ExKeyCode::BackSpace:
            cmdDelete();
            return true;
        case ExKeyCode::Escape:
            if (armedClass != nullptr) {
                arm(nullptr);
            } else if (!sel.empty()) {
                select(UiPath(sel.begin(), sel.end() - 1));
            }
            return true;
        case ExKeyCode::PageUp: cmdRaise(1); return true;
        case ExKeyCode::PageDown: cmdRaise(-1); return true;
        case ExKeyCode::Left:
        case ExKeyCode::Right:
        case ExKeyCode::Up:
        case ExKeyCode::Down: {
            if (sel.empty()) {
                return true;
            }
            std::vector<UiGeometry> changes;
            for (const UiPath& p : selectedPaths) {
                ExRect r = localRect(p);
                if (k.code == ExKeyCode::Left) r.x -= step;
                if (k.code == ExKeyCode::Right) r.x += step;
                if (k.code == ExKeyCode::Up) r.y -= step;
                if (k.code == ExKeyCode::Down) r.y += step;
                changes.push_back({ p, r.x, r.y, r.w, r.h });
            }
            std::string err;
            if (ed.setGeometries(changes, err)) {
                const ExRect r = localRect(sel);
                status(std::to_string(r.x) + ", " + std::to_string(r.y));
                edited();
            } else {
                status(err, true);
            }
            return true;
        }
        case ExKeyCode::Tab: {
            focusField(nextField(shift ? -1 : 1));
            return true;
        }
        default:
            return false;
    }
}

bool EditorView::button(int b, int32 x, int32 y) {
    if (dialogOpen()) return fileDlg.button(b, x, y);
    if (menuIsOpen()) {
        if (b == 2 || b == 3) menus->dismiss();
        return true;
    }
    if (b != 4 && b != 5) {
        return false;
    }
    const int32 delta = (b == 4) ? -60 : 60;
    if (x >= kRailW && x < contentLeft() && y >= kMenuH) {
        if (side == SideView::Widgets && y < kMenuH + lblTree->getY()) {
            updatePalette(b == 4 ? -1 : 1);
        } else if (auto* list = sideList()) {
            list->scrollTo(list->getScroll() + delta);
        }
        return true;
    }
    if (textMode && x >= contentLeft() && y >= kChromeTop) {
        textEditor->scroll(b == 4 ? -3 : 3);
        return true;
    }
    if (pnlRight->getVisible() && x >= winW - kRightW && y >= kChromeTop + 80) {
        inspScroll += delta;
        layoutInspector();
        return true;
    }
    return false;
}

bool EditorView::closeRequest() {
    if (menus != nullptr) menus->dismiss();
    (void)commitFocused();
    if (dialogOpen()) { fileDlg.cancel(); generateAfterSave = false; return false; }
    if ((isDirty() || dirtyTabs()) && confirmPending != "close") {
        confirmPending = "close";
        status("저장하지 않은 변경 사항이 있습니다. 한 번 더 닫으면 저장하지 않고 종료합니다.", true);
        return false;
    }
    checkpointText();
    session.close();
    return true;
}

// Commands
//
bool EditorView::confirmDiscard(const char* what) {
    if (!isDirty() || confirmPending == what) {
        confirmPending.clear();
        return true;
    }
    confirmPending = what;
    status("저장하지 않은 변경 사항이 있습니다. 한 번 더 누르면 변경 사항을 버립니다.", true);
    return false;
}

bool EditorView::isDirty() const {
    return ed.isModified() || (project != nullptr && project->toXml() != savedManifest);
}

void EditorView::setProject(std::unique_ptr<ExProject> loaded, const std::string& module) {
    project = std::move(loaded);
    activeModule = project != nullptr ? module : std::string();
    savedManifest.clear();
    manifestOnDisk.clear();
    moduleOnDisk.clear();
    if (project != nullptr) {
        savedManifest = project->toXml();
        (void)readDesignFile(project->path, manifestOnDisk);
        const ExProjectModule* current = project->module(activeModule);
        moduleOnDisk = current->xml;
    }
    if (chromeRoot != nullptr) buildMenuBar();
}

bool EditorView::snapshotProject(ExProject& out, std::string& err) const {
    const ExProjectModule* current = project->module(activeModule);
    return ExProject::parse(project->toXml(), project->path, out, err,
        [this, current](const std::string& file, std::string& xml) {
            if (file == current->file) {
                xml = ed.toXml();
                return true;
            }
            for (const ExProjectModule& module : project->modules) {
                if (module.file == file) return readDesignFile(module.path, xml);
            }
            return false;
        });
}

bool EditorView::checkManifest() {
    std::string raw;
    if (!readDesignFile(project->path, raw) || raw != manifestOnDisk) {
        status("프로젝트 파일이 디스크에서 바뀌었습니다. 다시 열어 변경 내용을 확인하세요.", true);
        return false;
    }
    return true;
}

bool EditorView::saveProject() {
    if (!commitFocused() || !canSaveDesign(project->path) || !checkManifest()) return false;
    std::string raw;
    if (!readDesignFile(ed.getPath(), raw) || raw != moduleOnDisk) {
        status("현재 모듈 파일이 디스크에서 바뀌었습니다. 다시 열어 변경 내용을 확인하세요.", true);
        return false;
    }
    ExProject validated;
    std::string err;
    if (!snapshotProject(validated, err)) {
        status("프로젝트 저장 실패: " + err, true);
        return false;
    }
    const bool writeModule = ed.isModified();
    if (writeModule || project->toXml() != savedManifest) {
        if ((writeModule && !validated.replaceScreen(activeModule, ed.toXml(), err)) || !validated.save(err)) {
            status("프로젝트 저장 실패: " + err, true);
            return false;
        }
        if (writeModule) {
            ed.markSaved();
            moduleOnDisk = ed.toXml();
        }
        savedManifest = validated.toXml();
        (void)readDesignFile(project->path, manifestOnDisk);
    }
    fldPath->setText(ed.getPath());
    confirmPending.clear();
    needPanels = true;
    status("프로젝트 저장: " + activeModule + " — " + project->path);
    refreshText();
    return true;
}

void EditorView::cmdSwitchModule(const std::string& id) {
    if (project == nullptr || dialogOpen() || !commitFocused()) return;
    showDesigner();
    if (textMode || id == activeModule) return;
    const std::string next = id;
    if (!confirmDiscard(("module:" + next).c_str())) return;
    std::string err;
    auto fresh = std::make_unique<ExProject>();
    if (!ExProject::load(project->path, *fresh, err)) {
        status("프로젝트를 다시 읽을 수 없습니다: " + err, true);
        return;
    }
    const ExProjectModule* module = fresh->module(next);
    if (module == nullptr) {
        status("프로젝트에서 모듈을 찾을 수 없습니다: " + next, true);
        return;
    }
    if (!ed.load(module->path, err)) {
        status("모듈을 열 수 없습니다: " + err, true);
        return;
    }
    if (testMode) cmdTest(false);
    setProject(std::move(fresh), next);
    fldPath->setText(ed.getPath());
    select(UiPath());
    arm(nullptr);
    edited();
    status("프로젝트 모듈: " + activeModule);
    refreshText();
}

std::string EditorView::untitledPath(const std::string& dir) {
    std::string d = dir.empty() ? std::string(".") : dir;
    if (d == ".") {
        (void)ExPath::currentDirectory(d);
    }
    for (int i = 1;; ++i) {
        const std::string f = ExPath::join(d, "untitled" + (i == 1 ? std::string() : std::to_string(i)) + ".xml");
        if (!exFileExists(f)) {
            return f;
        }
    }
}

void EditorView::cmdNew() {
    if (dialogOpen() || !commitFocused() || !confirmDiscard("new")) {
        return;
    }
    if (testMode) {
        cmdTest(false);
    }
    const std::string dir = untitled ? std::string(".") : ed.baseDir();
    if (project != nullptr) setProject(nullptr);
    ed.newDocument();
    ed.setPath(untitledPath(dir));
    untitled = true;
    showSide(SideView::Widgets);
    fldPath->setText(ed.getPath());
    arm(nullptr);
    select(UiPath());
    selectedPaths.assign(1U, sel);
    edited();
    status("새 문서: 저장을 누르면 파일 이름을 정합니다.");
}

bool EditorView::openFile(const std::string& file) {
    std::unique_ptr<ExProject> loaded;
    std::string moduleId, path = file;
    std::string err;
    if (isProjectFile(file)) {
        loaded = std::make_unique<ExProject>();
        if (!ExProject::load(file, *loaded, err)) {
            status("프로젝트를 열 수 없습니다: " + err, true);
            return false;
        }
        if (dirtyTabs()) {
            for (const auto& module : loaded->modules) {
                if (!canSaveDesign(module.path)) return false;
            }
        }
        moduleId = loaded->startup;
        path = loaded->module(moduleId)->path;
    }
    if (!ed.load(path, err)) {
        status("열 수 없습니다: " + err, true);
        return false;
    }
    if (testMode) cmdTest(false);
    if (project != nullptr || loaded != nullptr) setProject(std::move(loaded), moduleId);
    untitled = false;
    showDesigner();
    arm(nullptr);
    fldPath->setText(ed.getPath());
    select(UiPath());
    selectedPaths.assign(1U, sel);
    edited();
    status(project != nullptr ? "프로젝트를 열었습니다: " + file + " [" + activeModule + "]" : "열었습니다: " + file);
    refreshText();
    return true;
}

bool EditorView::saveFile(const std::string& file, bool confirmed) {
    if (project != nullptr) return saveProject();
    if (!canSaveDesign(file)) return false;
    if (!confirmed && (file != ed.getPath() || !ed.hasDiskCopy()) && exFileExists(file)) {
        if (!startFileDialog(true, file)) status("파일을 덮어쓰려면 다른 이름으로 저장하세요.", true);
        return false;
    }
    std::string err;
    const std::string oldBase = ed.baseDir();
    if (!ed.save(file, err, confirmed)) {
        status("저장 실패: " + err, true);
        return false;
    }
    untitled = false;
    fldPath->setText(ed.getPath());
    if (oldBase != ed.baseDir()) needDesign = true; // relative resources now have a new base
    needPanels = true; // the callback tab shows where code goes
    status("저장했습니다: " + ed.getPath());
    refreshText();
    return true;
}

void EditorView::cmdOpen() {
    if (dialogOpen() || !commitFocused()) return;
    const std::string name = fldPath->getText();
    if (!textMode && !name.empty() && name != ed.getPath()) {
        chooseFile(name);
        return;
    }
    if (!startFileDialog(false, workDir)) status("파일 대화상자를 열 수 없습니다.", true);
}

void EditorView::cmdSave() {
    if (dialogOpen() || !commitFocused()) return;
    if (textMode) {
        if (textEditor->path().empty()) saveTextAs();
        else saveText(textEditor->path());
        return;
    }
    if (project != nullptr) {
        (void)saveProject();
        return;
    }
    const std::string file = fldPath->getText();
    if (file.empty()) {
        if (!startFileDialog(true, untitledPath("."))) {
            status("저장할 파일 경로를 위쪽 입력란에 적으세요 (예: ui/main.xml)", true);
            focusField(fldPath);
        }
        return;
    }
    // a document that was never saved gets its name from the file dialog
    if (untitled && file == ed.getPath() && startFileDialog(true, file)) {
        return;
    }
    (void)saveFile(file);
}

void EditorView::cmdSaveAs() {
    if (dialogOpen() || !commitFocused()) return;
    if (textMode) {
        saveTextAs();
        return;
    }
    if (project != nullptr) {
        status("프로젝트 모듈의 파일은 매니페스트에 지정되어 있습니다. 프로젝트 저장을 사용하세요.", true);
        return;
    }
    if (!startFileDialog(true, ed.getPath())) {
        status("파일 대화상자를 쓸 수 없습니다. 위쪽 입력란에 새 경로를 적고 저장을 누르세요.");
        focusField(fldPath);
    }
}

bool EditorView::startFileDialog(bool save, const std::string& initial) {
    if (!fileDlg.available() || fileDlg.isOpen()) {
        return false;
    }
    (void)commitFocused();
    status(save ? "파일 대화상자에서 저장할 이름을 정하세요..." : "파일 대화상자에서 열 문서를 고르세요...");
    // Windows: the dialog is modal and done runs before start() returns
    return fileDlg.start(save, initial, [this, save](FileDialog::Result result, const std::string& path) {
        dialogDone(save, result, path);
    });
}

void EditorView::dialogDone(bool save, FileDialog::Result result, std::string file) {
    const bool after = generateAfterSave;
    generateAfterSave = false;
    if (result == FileDialog::Result::Cancel) {
        status("취소했습니다");
        return;
    }
    if (!save) {
        if (chooseFile(file)) browse(std::string(ExPath::dirName(file)));
        return;
    }
    if (ExPath::baseName(file).find('.') == std::string_view::npos) {
        file += ".xml";
        result = FileDialog::Result::Select;
    }
    if (saveFile(file, result == FileDialog::Result::Overwrite) && after) {
        cmdGenerate();
    }
}

void EditorView::cmdUndo() {
    if (textMode) { textEditor->undo(); return; }
    if (testMode) return;
    if (!ed.undo()) {
        status("되돌릴 작업이 없습니다");
        return;
    }
    if (project != nullptr) {
        ExProject validated;
        std::string err;
        if (!snapshotProject(validated, err)) {
            (void)ed.redo();
            status("프로젝트 링크를 유지할 수 없어 실행 취소하지 않았습니다: " + err, true);
            return;
        }
    }
    selectedPaths.erase(std::remove_if(selectedPaths.begin(), selectedPaths.end(),
                                       [this](const UiPath& p) { return ed.node(p) == nullptr; }),
                        selectedPaths.end());
    if (ed.node(sel) == nullptr) sel = selectedPaths.empty() ? UiPath() : selectedPaths.back();
    if (selectedPaths.empty()) selectedPaths.push_back(sel);
    edited();
    status("실행 취소");
}

void EditorView::cmdRedo() {
    if (textMode) { textEditor->redo(); return; }
    if (testMode) return;
    if (!ed.redo()) {
        status("다시 실행할 작업이 없습니다");
        return;
    }
    if (project != nullptr) {
        ExProject validated;
        std::string err;
        if (!snapshotProject(validated, err)) {
            (void)ed.undo();
            status("프로젝트 링크를 유지할 수 없어 다시 실행하지 않았습니다: " + err, true);
            return;
        }
    }
    selectedPaths.erase(std::remove_if(selectedPaths.begin(), selectedPaths.end(),
                                       [this](const UiPath& p) { return ed.node(p) == nullptr; }),
                        selectedPaths.end());
    if (ed.node(sel) == nullptr) sel = selectedPaths.empty() ? UiPath() : selectedPaths.back();
    if (selectedPaths.empty()) selectedPaths.push_back(sel);
    edited();
    status("다시 실행");
}

void EditorView::cmdDelete() {
    if (testMode) return;
    if (selectedPaths.empty() || std::any_of(selectedPaths.begin(), selectedPaths.end(),
                                             [](const UiPath& p) { return p.empty(); })) {
        status("화면(Screen)은 삭제할 수 없습니다", true);
        return;
    }
    if (project != nullptr) {
        bool linked = false;
        ed.walk([this, &linked](const UiPath& p, const ExXmlNode* n, int) {
            if (linked || project->link(activeModule, UiEditor::attr(n, "id")) == nullptr) return;
            linked = std::any_of(selectedPaths.begin(), selectedPaths.end(), [&p](const UiPath& selected) {
                return selected.size() <= p.size() && std::equal(selected.begin(), selected.end(), p.begin());
            });
        });
        if (linked) {
            status("먼저 삭제할 위젯 또는 자식 위젯의 프로젝트 링크를 제거하세요.", true);
            return;
        }
    }
    const size_t count = selectedPaths.size();
    UiPath parent(sel.begin(), sel.end() - 1);
    std::string err;
    if (!ed.removeMany(selectedPaths, err)) {
        status(err, true);
        return;
    }
    select(parent);
    edited();
    status(std::to_string(count) + "개 위젯 삭제");
}

void EditorView::cmdDuplicate() {
    if (testMode) return;
    std::vector<UiPath> copies;
    std::string err;
    if (selectedPaths.empty() || std::any_of(selectedPaths.begin(), selectedPaths.end(),
                                             [](const UiPath& p) { return p.empty(); })) {
        status("화면(Screen)은 복제할 수 없습니다", true);
        return;
    }
    if (!ed.duplicateMany(selectedPaths, copies, err)) {
        status(err, true);
        return;
    }
    selectedPaths = copies;
    sel = copies.empty() ? sel : copies.back();
    edited();
    status(std::to_string(copies.size()) + "개 위젯 복제");
}

void EditorView::cmdRaise(int delta) {
    if (testMode) return;
    if (selectedPaths.size() > 1U) {
        status("겹침 순서 변경은 한 위젯씩 하세요", true);
        return;
    }
    UiPath out;
    if (!ed.reorder(sel, delta, out)) {
        status(delta > 0 ? "이미 맨 앞입니다" : "이미 맨 뒤입니다");
        return;
    }
    sel = out;
    selectedPaths.assign(1U, out);
    edited();
    status(delta > 0 ? "앞으로 이동" : "뒤로 이동");
}

void EditorView::cmdAlign(int mode) {
    if (testMode) return;
    if (selectedPaths.size() < 2U) {
        status("정렬하려면 같은 부모의 위젯을 두 개 이상 선택하세요", true);
        return;
    }
    const ExRect ref = localRect(selectedPaths.front());
    std::vector<UiGeometry> changes;
    for (const UiPath& p : selectedPaths) {
        ExRect r = localRect(p);
        switch (mode) {
            case 0: r.x = ref.x; break; // left
            case 1: r.x = ref.x + (ref.w - r.w) / 2; break; // horizontal center
            case 2: r.x = ref.x + ref.w - r.w; break; // right
            case 3: r.y = ref.y; break; // top
            case 4: r.y = ref.y + (ref.h - r.h) / 2; break; // vertical center
            case 5: r.y = ref.y + ref.h - r.h; break; // bottom
            default: return;
        }
        changes.push_back({ p, r.x, r.y, r.w, r.h });
    }
    std::string err;
    if (!ed.setGeometries(changes, err)) {
        status(err, true);
        return;
    }
    edited();
    static const char* const names[] = { "왼쪽", "가로 중앙", "오른쪽", "위쪽", "세로 중앙", "아래쪽" };
    status(std::string(names[mode]) + " 정렬");
}

void EditorView::cmdDistribute(bool horizontal) {
    if (testMode) return;
    if (selectedPaths.size() < 3U) {
        status("간격 분배에는 위젯을 세 개 이상 선택하세요", true);
        return;
    }
    std::vector<UiGeometry> changes;
    for (const UiPath& p : selectedPaths) {
        const ExRect r = localRect(p);
        changes.push_back({ p, r.x, r.y, r.w, r.h });
    }
    std::stable_sort(changes.begin(), changes.end(), [horizontal](const UiGeometry& a, const UiGeometry& b) {
        return horizontal ? (a.x < b.x) : (a.y < b.y);
    });
    int64 totalSize = 0;
    for (const UiGeometry& g : changes) {
        totalSize += horizontal ? g.w : g.h;
    }
    const UiGeometry& first = changes.front();
    const UiGeometry& last = changes.back();
    const int32 start = horizontal ? first.x : first.y;
    const int32 end = horizontal ? last.x + last.w : last.y + last.h;
    const int64 gap = (static_cast<int64>(end) - start - totalSize) /
                      static_cast<int64>(changes.size() - 1U);
    int64 cursor = start;
    for (UiGeometry& g : changes) {
        if (horizontal) {
            g.x = static_cast<int32>(cursor);
            cursor += g.w + gap;
        } else {
            g.y = static_cast<int32>(cursor);
            cursor += g.h + gap;
        }
    }
    std::string err;
    if (!ed.setGeometries(changes, err)) {
        status(err, true);
        return;
    }
    edited();
    status(horizontal ? "수평 간격 분배" : "수직 간격 분배");
}

void EditorView::cmdMatchSize(bool width) {
    if (testMode) return;
    if (selectedPaths.size() < 2U) {
        status("크기를 맞추려면 같은 부모의 위젯을 두 개 이상 선택하세요", true);
        return;
    }
    const char* name = width ? "w" : "h";
    const UiPath& reference = selectedPaths.front();
    std::vector<UiPath> targets(selectedPaths.begin() + 1, selectedPaths.end());
    const std::string value = UiEditor::attr(ed.node(reference), name);
    std::string err;
    if (!ed.setAttrs(targets, name, value, err)) {
        status(err, true);
        return;
    }
    edited();
    status(width ? "첫 선택 위젯에 너비 맞춤" : "첫 선택 위젯에 높이 맞춤");
}

void EditorView::cmdGenerate() {
    if (textMode || dialogOpen() || !commitFocused()) {
        return;
    }
    if (project != nullptr) {
        if (!saveProject()) return;
        ExProject validated;
        ExCodegenResult result;
        ExCodegenOptions options;
        options.outDir = ExPath::dirName(project->path);
        options.mainFile = true;
        std::string err;
        if (!snapshotProject(validated, err) || !generateProject(validated, options, result, err)) {
            status("프로젝트 코드 생성 실패: " + err, true);
            return;
        }
        std::vector<std::string> files;
        for (const auto& path : result.written) files.emplace_back(ExPath::baseName(path));
        status("프로젝트 코드 생성 (" + options.outDir + "): " +
               (files.empty() ? std::string("새 파일 없음") : joinNames(files)));
        return;
    }
    if (fldPath->getText().empty()) {
        status("코드를 만들려면 먼저 문서를 저장하세요 (위쪽에 파일 경로 입력 → 저장)", true);
        focusField(fldPath);
        return;
    }
    if (untitled && fldPath->getText() == ed.getPath()) {
        generateAfterSave = true; // continue after the name was chosen (set first: Windows runs it inside)
        if (startFileDialog(true, ed.getPath())) {
            return;
        }
        generateAfterSave = false;
    }
    if (!ed.hasDiskCopy() || ed.isModified() || ed.getPath() != fldPath->getText()) {
        generateAfterSave = true;
        const bool saved = saveFile(fldPath->getText());
        if (!dialogOpen()) generateAfterSave = false;
        if (!saved) return;
    }
    ExCodegenOptions opt;
    opt.outDir = ed.baseDir();
    opt.mainFile = true;
    ExCodegenResult res;
    std::string err;
    if (!ed.generate(opt, res, err)) {
        status("코드 생성 실패: " + err, true);
        return;
    }
    std::vector<std::string> names;
    for (const std::string& f : res.written) {
        names.emplace_back(ExPath::baseName(f));
    }
    std::string msg = "코드 생성 (" + opt.outDir + "): " + (names.empty() ? std::string("새 파일 없음") : joinNames(names));
    if (!res.added.empty()) {
        msg += " | 핸들러 추가: " + joinNames(res.added);
    }
    if (!res.kept.empty()) {
        msg += " | 사용자 코드 유지 " + std::to_string(res.kept.size()) + "개";
    }
    status(msg);
    needPanels = true;
}

bool EditorView::projectBuildBusy() const noexcept {
    if (projectBuild == nullptr) return false;
    const auto stage = projectBuild->stage();
    return stage == ProjectBuildJob::Stage::Build || stage == ProjectBuildJob::Stage::Run;
}

void EditorView::reportProjectBuild() {
    using Stage = ProjectBuildJob::Stage;
    const auto stage = projectBuild->stage();
    const bool failed = stage == Stage::Failed || stage == Stage::Idle;
    const std::string& detail = projectBuild->message();
    const std::string& log = projectBuild->logPath();
    std::string brief;
    switch (stage) {
        case Stage::Build: brief = "프로젝트 빌드 중"; break;
        case Stage::Run: brief = "빌드한 앱 실행 중"; break;
        case Stage::Done: brief = "빌드한 앱 정상 종료"; break;
        default: brief = "프로젝트 빌드 또는 실행 실패"; break;
    }
    if (failed) {
        size_t start = 0;
        const auto prefix = [&detail, &start](const char* phase) {
            const size_t n = std::strlen(phase);
            if (detail.compare(0, n, phase) != 0) return false;
            start = n;
            return true;
        };
        if (prefix("validation:")) brief = "프로젝트 검증 실패";
        else if (prefix("generation:")) brief = "프로젝트 코드 생성 실패";
        else if (prefix("build:")) brief = "프로젝트 빌드 실패";
        else if (prefix("run:")) brief = "앱 실행 실패";
        if (log.empty() && !detail.empty()) {
            start = detail.find_first_not_of(" \t\r\n", start);
            if (start != std::string::npos) {
                const size_t lineEnd = detail.find_first_of("\r\n", start);
                const size_t diagnostic = detail.find(": error: ", start);
                if (diagnostic != std::string::npos && diagnostic < lineEnd) start = diagnostic + 9;
                const size_t end = std::min(lineEnd, detail.size());
                if (start < end) {
                    size_t limit = std::min(end, start + 100U);
                    while (limit < end && (static_cast<unsigned char>(detail[limit]) & 0xC0U) == 0x80U) --limit;
                    brief += "  |  " + detail.substr(start, limit - start);
                    if (limit < end) brief += "…";
                }
            }
        }
    }
    fprintf(stderr, "extkbldr: %s\n", detail.empty() ? brief.c_str() : detail.c_str());
    if (!log.empty()) {
        fprintf(stderr, "extkbldr: 로그 %s\n", log.c_str());
        brief += "  |  로그 " + ExPath::join(ExPath::baseName(ExPath::dirName(log)), ExPath::baseName(log));
    }
    status(brief, failed);
    if (menus != nullptr) menus->redrawPopup();
}

uint32 EditorView::pollProjectBuild(ExTimer*, ExCbInfo*) {
    if (projectBuild == nullptr) return Ex_Break;
    if (projectBuild->poll()) reportProjectBuild();
    return projectBuildBusy() ? Ex_Continue : Ex_Break;
}

void EditorView::cmdBuildRun() {
    if (!toolEnabled("빌드 및 실행") || !commitFocused()) return;
    if (isDirty() && !saveProject()) return;
    projectBuild = std::make_unique<ProjectBuildJob>();
    const bool started = projectBuild->start(project->path, {}, false);
    reportProjectBuild();
    if (started && projectBuildBusy()) {
        projectBuildTimer.init(exWatchDisp, this, &EditorView::pollProjectBuild);
        projectBuildTimer.start(100U, 100U);
    }
}

bool EditorView::buildProjectTest(std::string& err) {
    const ExProjectModule* startup = testProject->module(testProject->startup);
    const int32 w = std::max(1, (startup->model.root->intProp("w", 0) * previewScale + 50) / 100);
    const int32 h = std::max(1, (startup->model.root->intProp("h", 0) * previewScale + 50) / 100);
    projectTestHost = ExPanel::create(pnlDesign);
    projectTestHost->setGeometry(kPad, kPad, w, h);
    projectPreview = std::make_unique<ExProjectView>();
    projectPreview->onModule = [this](const std::string& module, ExDoc& previewDoc) {
        for (const std::string& handler : previewDoc.handlerNames()) {
            previewDoc.bind(handler, [this, module, handler](ExBasic& widget, int32 value) {
                status("[프로젝트 테스트] " + module + "." + widget.getId() + " → " + handler
                       + "()  value=" + std::to_string(value));
            });
        }
    };
    projectPreview->onLink = [this](const ExProjectLink& link) {
        status("[프로젝트 테스트] " + link.module + "." + link.widget +
               (link.action == ExProjectLink::Open ? " → " + link.target + " 열기" : " → 대화상자 닫기"));
    };
    projectPreview->onError = [this](const std::string& message) {
        status("프로젝트 테스트 실패: " + message, true);
    };
    if (!projectPreview->build(*testProject, projectTestHost, err, w, h)) {
        clearProjectTestWidgets();
        return false;
    }
    designHost->setVisible(false);
    return true;
}

void EditorView::clearProjectTestWidgets() {
    projectPreview.reset();
    if (projectTestHost != nullptr) {
        (void)projectTestHost->destroy();
        projectTestHost = nullptr;
    }
    if (designHost != nullptr) designHost->setVisible(true);
}

void EditorView::cmdTest(bool on) {
    if (textMode) {
        if (on) showSide(SideView::Preview);
        return;
    }
    if (on == testMode) return;
    if (on && side == SideView::Settings) {
        showSide(SideView::Preview);
        return;
    }
    if (!commitFocused()) return;
    if (on && project != nullptr) {
        auto validated = std::make_unique<ExProject>();
        std::string err;
        if (!snapshotProject(*validated, err)) {
            status("프로젝트 테스트 실패: " + err, true);
            return;
        }
        testProject = std::move(validated);
        if (!buildProjectTest(err)) {
            testProject.reset();
            needDesign = true;
            status("프로젝트 테스트 실패: " + err, true);
            return;
        }
    }
    testMode = on;
    needPanels = true;
    if (on) {
        arm(nullptr);
        if (projectPreview == nullptr) ExBasic::globalHook = [this](ExBasic& w, ExEvent ev, int32 v) {
            const ExBasic* screen = doc.screen();
            const ExWidget* part = &w;
            while (part != nullptr && part != screen) part = part->getParent();
            if (part == nullptr) return;
            const std::string& h = w.getHandlerName(ev);
            status("[테스트] " + w.getId() + "." + exEventAttr(ev) + " value=" + std::to_string(v) + " → " +
                   (h.empty() ? std::string("(핸들러 없음)") : h + "()"));
        };
        overlay->setVisible(false);
        btnTest->setText("편집으로");
        btnTest->setBg(0xFFB0602AU);
        status(project != nullptr
            ? "프로젝트 테스트: " + testProject->startup + "에서 시작합니다. Ctrl+T로 편집으로 돌아갑니다."
            : "테스트 모드: 위젯을 직접 눌러 보세요. 이벤트와 호출될 핸들러가 여기 표시됩니다.");
    } else {
        ExBasic::globalHook = nullptr;
        clearProjectTestWidgets();
        testProject.reset();
        overlay->setVisible(true);
        updatePalette();
        btnTest->setText("테스트");
        btnTest->setBg(cAccent);
        needDesign = true; // back to the document state
        status("편집 모드");
    }
}

void EditorView::cmdAddResource(bool font) {
    if (testMode || dialogOpen()) return;
    if (!fileDlg.available()) {
        status("이 환경에서는 파일 대화상자를 사용할 수 없습니다.", true);
        return;
    }
    status(font ? "추가할 폰트 파일을 고르세요..." : "추가할 이미지 파일을 고르세요...");
    if (!fileDlg.start(false, ed.baseDir(), [this, font](FileDialog::Result result, const std::string& file) {
            if (result == FileDialog::Result::Cancel) {
                status("리소스 추가를 취소했습니다");
                return;
            }
            std::string base = std::string(ExPath::fileStem(file));
            for (char& c : base) {
                const unsigned char u = static_cast<unsigned char>(c);
                if (!std::isalnum(u) && c != '_') c = '_';
            }
            if (base.empty()) base = font ? "font" : "image";
            if (std::isdigit(static_cast<unsigned char>(base[0]))) base = "r_" + base;
            std::string id = base;
            const std::vector<std::string> ids = ed.resourceIds(font);
            for (int suffix = 2; std::find(ids.begin(), ids.end(), id) != ids.end(); ++suffix) {
                id = base + std::to_string(suffix);
            }
            std::string err;
            const bool makeDefault = font && ids.empty();
            if (!ed.addResource(font, id, file, makeDefault, err)) {
                status("리소스 추가 실패: " + err, true);
                return;
            }
            edited();
            status(std::string(font ? "폰트 추가: " : "이미지 추가: ") + id);
        })) {
        status("파일 대화상자를 열 수 없습니다.", true);
    }
}

void EditorView::cmdRemoveResource(bool font, const std::string& id) {
    if (testMode) return;
    std::string err;
    if (!ed.removeResource(font, id, err)) {
        status("리소스 제거 실패: " + err, true);
        return;
    }
    edited();
    status("리소스 제거: " + id);
}

void EditorView::cmdSetDefaultFont(const std::string& id) {
    if (testMode) return;
    std::string err;
    if (!ed.setDefaultFont(id, err)) {
        status("기본 폰트 변경 실패: " + err, true);
        return;
    }
    edited();
    status("기본 폰트: " + id);
}

// cmdEdit
//
int cmdEdit(const std::string& file, const EditOptions& opt) {
    const ExClass* armed = opt.arm.empty() ? nullptr : ExRegistry::find(opt.arm.c_str());
    if (!opt.arm.empty() && !UiEditor::canPlace(armed)) {
        fprintf(stderr, "edit: cannot place widget '%s' with --arm\n", opt.arm.c_str());
        return EXIT_FAILURE;
    }
    const bool existing = !file.empty() && exFileExists(file);
    const bool xml = file.size() >= 4 && (file.compare(file.size() - 4, 4, ".xml") == 0 ||
                                         file.compare(file.size() - 4, 4, ".XML") == 0);
    const bool text = opt.text || (!file.empty() && !xml);
    if ((text && (armed || !opt.selectId.empty() || (opt.explicitSide && opt.side >= SideView::Widgets))) ||
        (armed && opt.explicitSide && opt.side != SideView::Widgets)) {
        fprintf(stderr, "edit: incompatible document and view options\n");
        return EXIT_FAILURE;
    }
    UiEditor ed;
    std::unique_ptr<ExProject> project;
    std::string err;
    if (!text && !file.empty()) {
        if (existing) {
            std::string path = file;
            if (isProjectFile(file)) {
                project = std::make_unique<ExProject>();
                if (!ExProject::load(file, *project, err)) {
                    fprintf(stderr, "%s\n", err.c_str());
                    return EXIT_FAILURE;
                }
                path = project->module(project->startup)->path;
            }
            if (!ed.load(path, err)) {
                fprintf(stderr, "%s\n", err.c_str());
                return EXIT_FAILURE;
            }
        } else {
            ed.setPath(file); // created on the first save
        }
    }
    int32 w = 0, h = 0;
    EditorView::windowSizeFor(UiEditor::intAttr(ed.root(), "w", 800), UiEditor::intAttr(ed.root(), "h", 480), w, h);

    const bool snapshot = !opt.snapshot.empty();
    ExHost host;
    if (!host.open("extkbldr", w, h, snapshot ? ExHost::Headless : ExHost::Resizable)) {
        if (!snapshot) {
            fprintf(stderr, "edit: no display. Use --snapshot out.png to render the editor to a file.\n");
        }
        host.close();
        return EXIT_FAILURE;
    }
    int rc = EXIT_SUCCESS;
    {
        EditorView view(ed, host, std::move(project));
        if (!text && !file.empty() && !existing) {
            view.pathField()->setText(file);
        }
        view.frame();
        if (!opt.selectId.empty() && !view.selectById(opt.selectId)) {
            fprintf(stderr, "edit: no widget with id '%s'\n", opt.selectId.c_str());
        }
        view.setTab(opt.tab);
        if (text) {
            if (!file.empty()) view.browse(std::string(ExPath::dirName(file)));
            if (file.empty()) view.newText();
            else if (!view.openText(file)) rc = EXIT_FAILURE;
        }
        if (opt.explicitSide && rc == EXIT_SUCCESS) view.showSide(opt.side);
        if (armed != nullptr) view.arm(armed);
        view.frame();
        if (rc == EXIT_SUCCESS && snapshot) {
            if (!host.renderPng(opt.snapshot)) {
                fprintf(stderr, "edit: cannot write %s\n", opt.snapshot.c_str());
                rc = EXIT_FAILURE;
            } else {
                printf("wrote %s (%dx%d)\n", opt.snapshot.c_str(), w, h);
            }
        } else if (rc == EXIT_SUCCESS) {
            if (!view.connectHost()) {
                rc = EXIT_FAILURE;
            } else {
                printf("[edit] %s\n", file.empty() ? "(new document)" : file.c_str());
                fflush(stdout);
                rc = ExHost::mainLoop();
            }
        }
        view.shutdown(); // unlinks every gate above
    }
    host.close();
    return rc;
}
