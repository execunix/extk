//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// GUI builder. Modeled on the classic widget-palette application builders:
//
//   +--------------------------------------------------------------------------+
//   | toolbar: new open save | undo redo | duplicate delete front back | ...    |
//   +-----------+--------------------------------------+-----------------------+
//   | palette   |                                      | <Button> btnOk        |
//   | (classes) |     design canvas (the screen)       | [properties|callbacks]|
//   |-----------|     click a class, then drag here    |  text   [OK        ]  |
//   | widget    |     select / move / resize           |  x      [20        ]  |
//   | tree      |                                      |  ...                  |
//   +-----------+--------------------------------------+-----------------------+
//   | status                                                                   |
//   +--------------------------------------------------------------------------+
//

#include "editwin.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>

namespace {

const int32 kToolH = 48;
const int32 kStatusH = 26;
const int32 kLeftW = 210;
const int32 kRightW = 360;
const int32 kPad = 24;
const int32 kRowH = 30;
const int32 kSnap = 4;
const int32 kHandle = 7;

const uint32 cPanel = 0xFF23252BU;
const uint32 cBar = 0xFF2B2D35U;
const uint32 cDesign = 0xFF15161AU;
const uint32 cButton = 0xFF3A3D46U;
const uint32 cAccent = 0xFF3D7EFFU;
const uint32 cText = 0xFFE6E6E6U;
const uint32 cDim = 0xFF9AA0AAU;
const uint32 cError = 0xFFFF8A80U;
const uint32 cSet = 0xFF8AB4FFU;
const uint32 cField = 0xFF1A1B20U;

const char* const kUiFont = "__ui";

void source(cr_t* c, uint32 argb) {
    cr_set_source_rgba(c, FD8V((argb >> 16) & 0xFFU), FD8V((argb >> 8) & 0xFFU), FD8V(argb & 0xFFU),
                       FD8V(argb >> 24));
}

bool fileExists(const std::string& f) {
    return exuiFileExists(f);
}

// extk source tree: the binary lives under <extk>/out/ (Linux) or <extk>/build-vs2026/... (Windows)
std::string extkDir() {
    std::string d = exuiExeDir();
    for (int i = 0; i < 6; ++i) {
        const std::string up = exuiDirName(d);
        if (up == d || up == ".") {
            break;
        }
        d = up;
        if (fileExists(d + "/libexui/exui.h") && fileExists(d + "/libex2/ex.h")) {
            return d;
        }
    }
    return std::string();
}

const std::string& chromeFontFile() {
    static std::string found;
    static bool searched = false;
    if (!searched) {
        searched = true;
        std::vector<std::string> cand;
        const char* env = getenv("EXUI_FONT");
        if (env != nullptr && *env != '\0') {
            cand.push_back(env);
        }
        const std::string ext = extkDir();
        if (!ext.empty()) {
            cand.push_back(ext + "/appdemo/res/font/NanumGothic.ttf");
        }
#ifdef WIN32
        const char* windir = getenv("WINDIR");
        const std::string fonts = std::string((windir != nullptr) ? windir : "C:\\Windows") + "\\Fonts\\";
        cand.push_back(fonts + "malgun.ttf");
        cand.push_back(fonts + "segoeui.ttf");
#endif
        cand.push_back("/usr/share/fonts/truetype/nanum/NanumGothic.ttf");
        cand.push_back("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc");
        cand.push_back("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
        for (const std::string& c : cand) {
            if (fileExists(c)) {
                found = c;
                break;
            }
        }
    }
    return found;
}

void ensureChromeFont() {
    ExUiRes& res = ExUiRes::get();
    if (!res.hasFont(kUiFont) && !chromeFontFile().empty()) {
        std::string err;
        (void)res.loadFont(kUiFont, chromeFontFile(), err);
    }
}

template <typename W>
W* chrome(W* w, int32 size = 13) {
    w->setFont(kUiFont);
    w->setFontSize(size);
    return w;
}

ExUiLabel* mkLabel(ExWidget* parent, int32 x, int32 y, int32 w, int32 h, const std::string& text,
                 uint32 fg = cDim, int32 size = 13) {
    ExUiLabel* l = chrome(ExUiLabel::create(parent), size);
    l->setGeometry(x, y, w, h);
    l->setText(text);
    l->setFg(fg);
    return l;
}

ExUiButton* mkButton(ExWidget* parent, int32 x, int32 y, int32 w, int32 h, const std::string& text,
                   uint32 bg = cButton, int32 size = 13) {
    ExUiButton* b = chrome(ExUiButton::create(parent), size);
    b->setGeometry(x, y, w, h);
    b->setText(text);
    b->setBg(bg);
    b->setRadius(4);
    return b;
}

int32 snap(int32 v) {
    return static_cast<int32>(std::lround(static_cast<double>(v) / kSnap)) * kSnap;
}

bool contains(const ExRect& r, int32 x, int32 y) {
    return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

ExRect intersect(const ExRect& a, const ExRect& b) {
    const int32 l = std::max(a.x, b.x);
    const int32 t = std::max(a.y, b.y);
    const int32 r = std::min(a.x + a.w, b.x + b.w);
    const int32 btm = std::min(a.y + a.h, b.y + b.h);
    return ExRect(l, t, std::max(0, r - l), std::max(0, btm - t));
}

std::string fileStem(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    std::string base = (slash == std::string::npos) ? path : path.substr(slash + 1);
    const size_t dot = base.find_last_of('.');
    return (dot == std::string::npos || dot == 0U) ? base : base.substr(0, dot);
}

std::string baseName(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    return (slash == std::string::npos) ? path : path.substr(slash + 1);
}

std::string joinNames(const std::vector<std::string>& v) {
    std::string out;
    for (const std::string& s : v) {
        out += (out.empty() ? "" : ", ") + s;
    }
    return out;
}

size_t prevChar(const std::string& s, size_t pos) {
    if (pos == 0) {
        return 0;
    }
    --pos;
    while (pos > 0 && (static_cast<unsigned char>(s[pos]) & 0xC0U) == 0x80U) {
        --pos;
    }
    return pos;
}

size_t nextChar(const std::string& s, size_t pos) {
    if (pos >= s.size()) {
        return s.size();
    }
    ++pos;
    while (pos < s.size() && (static_cast<unsigned char>(s[pos]) & 0xC0U) == 0x80U) {
        ++pos;
    }
    return pos;
}

} // namespace

// EdField
//
EdField::EdField() noexcept : view(nullptr), caret(0), focused(false), swatch(false) {
    (void)setFlags(Ex_Selectable);
}

EdField* EdField::create(ExWidget* parent, EditorView* v) {
    EdField* f = new EdField();
    (void)f->setFlags(Ex_FreeMemory);
    f->uiInit(parent);
    f->view = v;
    f->setFont(kUiFont);
    f->setFontSize(13);
    return f;
}

void EdField::setValue(const std::string& v) {
    text = original = v;
    caret = text.size();
    changed();
}

void EdField::setFocused(bool on) {
    focused = on;
    if (on) {
        caret = text.size();
    }
    changed();
}

void EdField::insert(const std::string& s) {
    text.insert(caret, s);
    caret += s.size();
    changed();
}

void EdField::backspace() {
    const size_t p = prevChar(text, caret);
    text.erase(p, caret - p);
    caret = p;
    changed();
}

void EdField::erase() {
    const size_t n = nextChar(text, caret);
    text.erase(caret, n - caret);
    changed();
}

void EdField::moveCaret(int dir) {
    caret = (dir < 0) ? prevChar(text, caret) : nextChar(text, caret);
    changed();
}

void EdField::home() {
    caret = 0;
    changed();
}

void EdField::end() {
    caret = text.size();
    changed();
}

bool EdField::commit() {
    if (text == original) {
        return true;
    }
    if (onCommit && !onCommit(text)) {
        revert();
        return false;
    }
    original = text;
    return true;
}

void EdField::revert() {
    text = original;
    caret = text.size();
    changed();
}

void EdField::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    cr_t* c = cr.cr();
    fillRoundRect(c, rc, 4., cField);
    strokeRoundRect(c, rc, 4., 1., focused ? cAccent : 0xFF3A3D46U);
    float64 right = rc.x + rc.w - 6.;
    if (swatch) {
        uint32 col = 0U;
        const std::string& v = text.empty() ? placeholder : text;
        if (exuiParseColor(v, col)) {
            const ExCairo::Rect sw(right - 16., rc.y + (rc.h - 16.) / 2., 16., 16.);
            fillRoundRect(c, sw, 2., 0xFFFFFFFFU);
            fillRoundRect(c, ExCairo::Rect(sw.x, sw.y, 8., 8.), 0., 0xFFC0C0C0U);
            fillRoundRect(c, ExCairo::Rect(sw.x + 8., sw.y + 8., 8., 8.), 0., 0xFFC0C0C0U);
            fillRoundRect(c, sw, 2., col);
            strokeRoundRect(c, sw, 2., 1., 0xFF5A5A5AU);
            right -= 22.;
        }
    }
    const ExCairo::Rect in(rc.x + 6., rc.y, std::max(1., right - (rc.x + 6.)), rc.h);
    cr_font_face_t* face = fontFace();
    if (face == nullptr) {
        return;
    }
    cr_save(c);
    cr_new_path(c);
    cr_rectangle(c, in.x, in.y, in.w, in.h);
    cr_clip(c);
    cr.set_font(face, fontPx());
    const bool showPh = text.empty();
    const std::string& shown = showPh ? placeholder : text;
    const ExCairo::Point pt = cr.text_align(shown.empty() ? " " : shown.c_str(), in, ExCairo::Left | ExCairo::VCenter);
    float64 caretX = 0.;
    if (!text.empty() && caret > 0) {
        cr_text_extents_t te;
        cr_text_extents(c, text.substr(0, caret).c_str(), &te);
        caretX = te.x_advance;
    }
    const float64 off = focused ? std::max(0., caretX - (in.w - 3.)) : 0.;
    if (!shown.empty()) {
        source(c, showPh ? 0xFF6A6F78U : (enabled ? cText : cDim));
        cr_move_to(c, pt.x - off, pt.y);
        cr_show_text(c, shown.c_str());
    }
    if (focused) {
        source(c, cAccent);
        cr_set_line_width(c, 1.5);
        cr_new_path(c);
        const float64 x = std::round(in.x + caretX - off) + .5;
        cr_move_to(c, x, rc.y + 5.);
        cr_line_to(c, x, rc.y + rc.h - 5.);
        cr_stroke(c);
    }
    cr_restore(c);
}

uint32 EdField::onInput(ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbButPress && view != nullptr) {
        view->focusField(this);
    }
    return Ex_Continue;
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
    o->setFont(kUiFont);
    o->setFontSize(12);
    return o;
}

void DesignOverlay::paint(ExCairo& cr, const ExCairo::Rect& rc) {
    view->paintOverlay(cr, rc);
}

uint32 DesignOverlay::onInput(ExCbInfo* cbinfo) {
    const int32 x = localX(cbinfo) - kPad;
    const int32 y = localY(cbinfo) - kPad;
    switch (cbinfo->type) {
        case Ex_CbButPress:
            captureBegin();
            view->canvasPress(x, y);
            break;
        case Ex_CbPtrMove:
            if (getFlags(Ex_ButPressed) != 0U) {
                view->canvasMove(x, y);
            }
            break;
        case Ex_CbButRelease:
            captureEnd();
            view->canvasRelease(x, y);
            break;
        default:
            break;
    }
    return Ex_Continue;
}

// EditorView
//
void EditorView::windowSizeFor(int32 sw, int32 sh, int32& w, int32& h) {
    w = kLeftW + std::max(sw + 2 * kPad, 720) + kRightW;
    h = kToolH + std::max(sh + 2 * kPad, 640) + kStatusH;
}

EditorView::EditorView(UiEditor& editor, ExUiHost& h)
    : ed(editor), host(h), winW(0), winH(0), screenW(0), screenH(0)
    , pnlTool(nullptr), pnlLeft(nullptr), pnlDesign(nullptr), pnlRight(nullptr), designHost(nullptr)
    , overlay(nullptr), lblStatus(nullptr), lblHeader(nullptr), tabInspector(nullptr), inspClip(nullptr)
    , inspRows(nullptr), lstTree(nullptr), btnTest(nullptr), fldPath(nullptr)
    , armedClass(nullptr), focus(nullptr), tab(0), inspScroll(0), inspHeight(0), testMode(false)
    , needDesign(true), needPanels(true), needOverlay(false), statusErr(false)
    , untitled(false), fileDlg(h), generateAfterSave(false)
    , drag(DragNone), pressPt(0), moved(false), handle(-1) {
    ExWindow* win = host.window();
    const ExRect r = win->getRect();
    winW = r.w;
    winH = r.h;
    host.setBackdrop(cDesign);
    if (ed.getPath().empty()) {
        ed.setPath(untitledPath("."));
        untitled = true;
    }
    ensureChromeFont();
    // documents without a <Font> fall back to EXUI_FONT: give the design the builder's font
    if (getenv("EXUI_FONT") == nullptr && !chromeFontFile().empty()) {
        (void)exuiSetEnv("EXUI_FONT", chromeFontFile(), false);
    }
    buildChrome();
    status("팔레트에서 위젯을 고른 뒤 캔버스에 드래그해 배치하세요. 저장 Ctrl+S, 실행 취소 Ctrl+Z, 코드 생성 Ctrl+G");
}

EditorView::~EditorView() {
}

void EditorView::shutdown() {
    fileDlg.cancel();
    ExUiWidget::globalHook = nullptr;
    doc.unload();
    focus = nullptr;
}

void EditorView::destroyChrome() {
    doc.unload();
    focus = nullptr;
    ExUiPanel* roots[] = { pnlTool, pnlLeft, pnlDesign, pnlRight };
    for (ExUiPanel* p : roots) {
        if (p != nullptr) {
            (void)p->destroy();
        }
    }
    if (lblStatus != nullptr) {
        (void)lblStatus->destroy();
    }
    pnlTool = pnlLeft = pnlDesign = pnlRight = designHost = inspClip = inspRows = nullptr;
    overlay = nullptr;
    lblStatus = lblHeader = nullptr;
    tabInspector = nullptr;
    lstTree = nullptr;
    btnTest = nullptr;
    fldPath = nullptr;
    palette.clear();
    toolButtons.clear();
    fields.clear();
    editors.clear();
}

void EditorView::buildChrome() {
    ExWindow* win = host.window();
    const int32 midW = winW - kLeftW - kRightW;
    const int32 midH = winH - kToolH - kStatusH;

    // toolbar
    pnlTool = ExUiPanel::create(win);
    pnlTool->setGeometry(0, 0, winW, kToolH);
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
        { nullptr, nullptr },
        { "실행 취소", [this] { cmdUndo(); } },
        { "다시 실행", [this] { cmdRedo(); } },
        { nullptr, nullptr },
        { "복제", [this] { cmdDuplicate(); } },
        { "삭제", [this] { cmdDelete(); } },
        { "앞으로", [this] { cmdRaise(1); } },
        { "뒤로", [this] { cmdRaise(-1); } },
        { nullptr, nullptr },
        { "코드 생성", [this] { cmdGenerate(); } },
        { "테스트", [this] { cmdTest(!testMode); } },
    };
    int32 x = 10;
    for (const Tool& t : tools) {
        if (t.text == nullptr) {
            x += 10;
            continue;
        }
        ExUiButton* b = mkButton(pnlTool, x, 8, 70, 32, t.text, cButton, 12);
        std::function<void()> fn = t.fn;
        b->on(ExUiEvent::Click, [fn](ExUiWidget&, int32) { fn(); });
        if (strcmp(t.text, "코드 생성") == 0) {
            b->setBg(cAccent);
        }
        if (strcmp(t.text, "테스트") == 0) {
            btnTest = b;
        }
        toolButtons[t.text] = b;
        x += 74;
    }
    x += 8;
    fldPath = EdField::create(pnlTool, this);
    fldPath->setGeometry(x, 10, std::max(120, winW - x - 10), 28);
    fldPath->setPlaceholder("파일 경로 (예: ui/main.xml)");
    fldPath->setValue(ed.getPath());
    fldPath->key = "__path";

    // left: palette and tree
    pnlLeft = ExUiPanel::create(win);
    pnlLeft->setGeometry(0, kToolH, kLeftW, midH);
    pnlLeft->setBg(cPanel);
    (void)mkLabel(pnlLeft, 10, 6, kLeftW - 20, 24, "위젯 팔레트");
    int i = 0;
    const int32 bw = (kLeftW - 26) / 2;
    for (const ExUiClass* k : ExUiRegistry::all()) {
        if (k->create == nullptr || k == &ExUiScreen::klass) {
            continue;
        }
        ExUiButton* b = mkButton(pnlLeft, 10 + (i % 2) * (bw + 6), 34 + (i / 2) * 36, bw, 30, k->tag, cButton, 12);
        b->on(ExUiEvent::Click, [this, k](ExUiWidget&, int32) { arm(armedClass == k ? nullptr : k); });
        palette.emplace_back(k, b);
        ++i;
    }
    const int32 treeY = 34 + ((i + 1) / 2) * 36 + 8;
    (void)mkLabel(pnlLeft, 10, treeY, kLeftW - 20, 24, "위젯 트리");
    lstTree = chrome(ExUiListBox::create(pnlLeft), 12);
    lstTree->setGeometry(10, treeY + 28, kLeftW - 20, std::max(60, midH - treeY - 38));
    lstTree->setBg(cField);
    lstTree->setRadius(4);
    lstTree->setBorderWidth(1);
    lstTree->setBorderColor(0xFF3A3D46U);
    lstTree->setItemHeight(22);
    lstTree->on(ExUiEvent::Click, [this](ExUiWidget&, int32 v) {
        if (v >= 0 && v < static_cast<int32>(treePaths.size())) {
            select(treePaths[static_cast<size_t>(v)]);
        }
    });

    // center: design canvas
    pnlDesign = ExUiPanel::create(win);
    pnlDesign->setGeometry(kLeftW, kToolH, midW, midH);
    pnlDesign->setBg(cDesign);
    designHost = ExUiPanel::create(pnlDesign);
    designHost->setGeometry(kPad, kPad, 1, 1);
    overlay = DesignOverlay::create(pnlDesign, this);
    overlay->setGeometry(0, 0, midW, midH);
    overlay->setVisible(!testMode);

    // right: inspector
    pnlRight = ExUiPanel::create(win);
    pnlRight->setGeometry(winW - kRightW, kToolH, kRightW, midH);
    pnlRight->setBg(cPanel);
    lblHeader = mkLabel(pnlRight, 12, 6, kRightW - 24, 30, "", cText, 15);
    tabInspector = chrome(ExUiTabBar::create(pnlRight));
    tabInspector->setGeometry(12, 40, kRightW - 24, 32);
    tabInspector->setItems("속성|콜백");
    tabInspector->setSelected(tab);
    tabInspector->on(ExUiEvent::Change, [this](ExUiWidget&, int32 v) { setTab(v); });
    inspClip = ExUiPanel::create(pnlRight);
    inspClip->setGeometry(0, 80, kRightW, midH - 80);

    // status
    lblStatus = mkLabel(win, 0, winH - kStatusH, winW, kStatusH, statusMsg, statusErr ? cError : cDim, 12);
    lblStatus->setBg(cBar);

    updatePalette();
    needDesign = true;
    needPanels = true;
}

void EditorView::resize(int32 w, int32 h) {
    if (w == winW && h == winH) {
        return;
    }
    destroyChrome();
    winW = w;
    winH = h;
    buildChrome();
}

void EditorView::status(const std::string& msg, bool error) {
    statusMsg = msg;
    statusErr = error;
    if (lblStatus != nullptr) {
        lblStatus->setText("  " + msg);
        lblStatus->setFg(error ? cError : cDim);
    }
    if (error) {
        fprintf(stderr, "extkbldr: %s\n", msg.c_str());
    }
}

// frame: deferred rebuilds run here, outside any widget callback
void EditorView::frame() {
    if (needDesign) {
        needDesign = false;
        rebuildDesign();
    }
    if (needPanels) {
        needPanels = false;
        rebuildTree();
        rebuildInspector();
    }
    if (needOverlay && overlay != nullptr) {
        needOverlay = false;
        overlay->refresh();
    }
    updateToolbar();
    updateTitle();
}

ExUiButton* EditorView::toolButton(const std::string& name) const {
    auto it = toolButtons.find(name);
    return (it != toolButtons.end()) ? it->second : nullptr;
}

// Buttons that cannot do anything right now are shown disabled.
void EditorView::updateToolbar() {
    int siblings = 0;
    if (!sel.empty()) {
        siblings = static_cast<int>(ed.children(ed.node(UiPath(sel.begin(), sel.end() - 1))).size());
    }
    const bool editing = !testMode;
    const bool widget = !sel.empty() && editing;
    const bool idle = !dialogOpen();
    const std::pair<const char*, bool> states[] = {
        { "새 문서", idle },
        { "열기", idle },
        { "저장", idle },
        { "다른 이름", idle },
        { "실행 취소", editing && ed.canUndo() },
        { "다시 실행", editing && ed.canRedo() },
        { "복제", widget },
        { "삭제", widget },
        { "앞으로", widget && sel.back() < siblings - 1 },
        { "뒤로", widget && sel.back() > 0 },
        { "코드 생성", idle },
    };
    for (const auto& st : states) {
        ExUiButton* b = toolButton(st.first);
        if (b != nullptr && b->getEnabled() != st.second) {
            b->setEnabled(st.second);
        }
    }
}

void EditorView::updateTitle() {
    const std::string name = ed.getPath().empty() ? std::string("새 문서")
                                                  : ed.getPath() + (untitled ? " (저장 안 됨)" : "");
    const std::string t = "extkbldr - " + name + (ed.isModified() ? " *" : "");
    if (t != lastTitle) {
        lastTitle = t;
        host.setTitle(t);
    }
}

void EditorView::edited() {
    needDesign = true;
    needPanels = true;
    confirmPending.clear();
}

void EditorView::rebuildDesign() {
    ExUiModel m;
    if (!ed.model(m)) {
        for (const ExUiDiag& d : m.diags) {
            if (d.level == ExUiDiag::Error) {
                status("문서 오류: " + d.message, true);
                break;
            }
        }
        return;
    }
    screenW = m.root->intProp("w", 0);
    screenH = m.root->intProp("h", 0);
    designHost->setGeometry(kPad, kPad, screenW, screenH);
    if (!doc.build(m, designHost)) {
        status("화면을 만들 수 없습니다: " + doc.report(), true);
    }
    ensureChromeFont(); // build() reloads the resources: put the builder font back
    if (overlay != nullptr) {
        overlay->toFront();
        overlay->refresh();
    }
    rebuildItems();
}

void EditorView::rebuildItems() {
    items.clear();
    ExUiWidget* screen = doc.screen();
    if (screen == nullptr) {
        return;
    }
    std::function<void(ExUiXmlNode*, ExUiWidget*, UiPath&, int32, int32, const ExRect&, int)> rec =
        [&](ExUiXmlNode* n, ExUiWidget* live, UiPath& p, int32 ox, int32 oy, const ExRect& clip, int depth) {
            EditorItem it;
            it.path = p;
            it.klass = UiEditor::classOf(n);
            it.rc = p.empty() ? ExRect(0, 0, screenW, screenH)
                              : ExRect(ox + UiEditor::intAttr(n, "x"), oy + UiEditor::intAttr(n, "y"),
                                       UiEditor::intAttr(n, "w"), UiEditor::intAttr(n, "h"));
            it.clip = intersect(clip, it.rc);
            it.live = live;
            it.depth = depth;
            items.push_back(it);
            const ExRect rc = it.rc;
            const ExRect cl = it.clip;
            std::vector<ExUiXmlNode*> ch = ed.children(n);
            ExWidget* lc = (live != nullptr) ? live->getChildHead() : nullptr;
            for (size_t i = 0; i < ch.size(); ++i) {
                while (lc != nullptr && (!ExIsBase<ExUiWidget>(lc) || ExIsBase<ExUiComboPopup>(lc))) {
                    lc = lc->getBroNext();
                }
                p.push_back(static_cast<int>(i));
                rec(ch[i], static_cast<ExUiWidget*>(lc), p, rc.x, rc.y, cl, depth + 1);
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
    ed.walk([&](const UiPath& p, ExUiXmlNode* n, int depth) {
        std::string id = UiEditor::attr(n, "id");
        if (id.empty()) {
            const int idx = itemIndex(p);
            id = (idx >= 0 && items[static_cast<size_t>(idx)].live != nullptr)
                     ? "(" + items[static_cast<size_t>(idx)].live->getId() + ")" : std::string("(이름 없음)");
        }
        if (p == sel) {
            selIndex = static_cast<int>(treePaths.size());
        }
        text += (text.empty() ? "" : "|") + std::string(static_cast<size_t>(depth) * 3U, ' ') + n->name + "  " + id;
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

ExUiWidget* EditorView::rowEditor(const std::string& key) const {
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
    if (focus != nullptr && focus != fldPath) {
        keepKey = focus->key;
        focus = nullptr;
    }
    if (inspRows != nullptr) {
        (void)inspRows->destroy();
        inspRows = nullptr;
    }
    fields.clear();
    editors.clear();

    ExUiXmlNode* n = ed.node(sel);
    if (n == nullptr) {
        sel.clear();
        n = ed.root();
    }
    const ExUiClass* k = UiEditor::classOf(n);
    const int idx = itemIndex(sel);
    ExUiWidget* live = (idx >= 0) ? items[static_cast<size_t>(idx)].live : nullptr;
    std::string id = UiEditor::attr(n, "id");
    if (id.empty() && live != nullptr) {
        id = live->getId() + " (자동)";
    }
    lblHeader->setText("<" + n->name + ">  " + id);

    inspRows = ExUiPanel::create(inspClip);
    int32 y = 4;
    if (tab == 0) {
        std::vector<const ExUiProp*> all;
        k->collectProps(all);
        std::vector<const ExUiProp*> order;
        static const char* const kFirst[] = { "id", "x", "y", "w", "h" };
        for (const char* f : kFirst) {
            const ExUiProp* p = k->findProp(f);
            if (p != nullptr) {
                order.push_back(p);
            }
        }
        for (size_t i = 0; i < k->nprops; ++i) {
            order.push_back(&k->props[i]);
        }
        for (const ExUiProp* p : all) {
            if (std::find(order.begin(), order.end(), p) == order.end()) {
                order.push_back(p);
            }
        }
        for (const ExUiProp* p : order) {
            addPropRow(inspRows, y, p, n, live);
            y += kRowH;
        }
        y += 6;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "값을 지우거나 × 를 누르면 기본값으로 돌아갑니다.", 0xFF6A6F78U, 11);
        y += 24;
    } else {
        bool any = false;
        for (int e = 0; e < static_cast<int>(ExUiEvent::Max); ++e) {
            if (k->hasEvent(static_cast<ExUiEvent>(e))) {
                addEventRow(inspRows, y, static_cast<ExUiEvent>(e), n);
                y += kRowH;
                any = true;
            }
        }
        if (!any) {
            (void)mkLabel(inspRows, 12, y, kRightW - 24, 26, std::string("<") + k->tag + "> 에는 이벤트가 없습니다.");
            y += kRowH;
        }
        y += 8;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "핸들러 이름을 입력하거나 + 를 누르세요.", 0xFF6A6F78U, 11);
        y += 20;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "코드 생성 시 사용자 코드(.cpp)에 함수가 추가됩니다.", 0xFF6A6F78U, 11);
        y += 32;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 22, "문서의 콜백 함수", cText, 13);
        y += 26;
        const std::vector<std::string> hs = ed.handlerNames();
        if (hs.empty()) {
            (void)mkLabel(inspRows, 20, y, kRightW - 32, 22, "(없음)", cDim, 12);
            y += 24;
        }
        for (const std::string& h : hs) {
            (void)mkLabel(inspRows, 20, y, kRightW - 32, 22, "void " + h + "(ExUiWidget& sender, int32 value)", cDim, 12);
            y += 24;
        }
        y += 10;
        ExUiButton* gen = mkButton(inspRows, 12, y, 140, 34, "코드 생성", cAccent);
        gen->on(ExUiEvent::Click, [this](ExUiWidget&, int32) { cmdGenerate(); });
        y += 44;
        const std::string where = ed.getPath().empty() ? std::string("(먼저 저장하세요)")
                                                       : ed.baseDir() + "/" + fileStem(ed.getPath()) + "*.{h,cpp}";
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "위치: " + where, 0xFF6A6F78U, 11);
        y += 24;
    }
    inspHeight = y;
    layoutInspector();

    if (!keepKey.empty()) {
        for (auto& f : fields) {
            if (f.first == keepKey) {
                focusField(f.second);
                break;
            }
        }
    }
}

void EditorView::addPropRow(ExUiWidget* rows, int32 y, const ExUiProp* p, ExUiXmlNode* n, ExUiWidget* live) {
    const std::string name = p->name;
    const bool set = UiEditor::hasAttr(n, name);
    const bool fixed = sel.empty() && (name == "w" || name == "h");
    (void)mkLabel(rows, 12, y, 104, 26, name, set ? cSet : 0xFFC8CCD4U, 13);
    const int32 ex = 116;
    const int32 ew = kRightW - ex - 40;
    std::string liveVal;
    if (live != nullptr) {
        (void)live->getProp(p->name, liveVal);
    }
    ExUiWidget* editor = nullptr;
    switch (p->type) {
        case ExUiType::Boolean: {
            ExUiSwitch* sw = ExUiSwitch::create(rows);
            sw->setGeometry(ex, y + 3, 44, 22);
            sw->setChecked(liveVal == "true");
            sw->on(ExUiEvent::Change, [this, name](ExUiWidget&, int32 v) { (void)applyAttr(name, v ? "true" : "false"); });
            editor = sw;
            break;
        }
        case ExUiType::Enum: {
            ExUiComboBox* cb = chrome(ExUiComboBox::create(rows));
            cb->setGeometry(ex, y + 1, ew, 26);
            std::string itemsText;
            int32 selIdx = -1;
            for (int i = 0; p->enumNames[i] != nullptr; ++i) {
                itemsText += (i ? "|" : "") + std::string(p->enumNames[i]);
                if (liveVal == p->enumNames[i]) {
                    selIdx = i;
                }
            }
            cb->setItems(itemsText);
            cb->setSelected(selIdx);
            cb->setMaxVisible(8);
            const char* const* names = p->enumNames;
            cb->on(ExUiEvent::Change, [this, name, names](ExUiWidget&, int32 v) { (void)applyAttr(name, names[v]); });
            editor = cb;
            break;
        }
        case ExUiType::Font:
        case ExUiType::Image: {
            ExUiComboBox* cb = chrome(ExUiComboBox::create(rows));
            cb->setGeometry(ex, y + 1, ew, 26);
            const std::vector<std::string> ids = ed.resourceIds(p->type == ExUiType::Font);
            std::string itemsText = (p->type == ExUiType::Font) ? "(기본 폰트)" : "(없음)";
            int32 selIdx = 0;
            const std::string cur = UiEditor::attr(n, name);
            for (size_t i = 0; i < ids.size(); ++i) {
                itemsText += "|" + ids[i];
                if (ids[i] == cur) {
                    selIdx = static_cast<int32>(i) + 1;
                }
            }
            cb->setItems(itemsText);
            cb->setSelected(selIdx);
            cb->setMaxVisible(8);
            cb->on(ExUiEvent::Change, [this, name, ids](ExUiWidget&, int32 v) {
                (void)applyAttr(name, (v <= 0) ? std::string() : ids[static_cast<size_t>(v - 1)]);
            });
            editor = cb;
            break;
        }
        default: {
            EdField* f = EdField::create(rows, this);
            f->setGeometry(ex, y + 1, ew, 26);
            f->setValue(UiEditor::attr(n, name));
            std::string ph = (p->defval != nullptr && *p->defval != '\0') ? p->defval : liveVal;
            if (name == "id" && !set && live != nullptr) {
                ph = live->getId() + " (자동)";
            }
            f->setPlaceholder(ph);
            f->setSwatch(p->type == ExUiType::Color);
            f->key = name;
            f->onCommit = [this, name](const std::string& v) { return applyAttr(name, v); };
            fields.emplace_back(name, f);
            editor = f;
            break;
        }
    }
    editors[name] = editor;
    if (set && !fixed) {
        ExUiButton* rb = mkButton(rows, kRightW - 34, y + 2, 24, 24, "×", cButton, 14);
        rb->on(ExUiEvent::Click, [this, name](ExUiWidget&, int32) { (void)applyAttr(name, std::string()); });
    }
}

void EditorView::addEventRow(ExUiWidget* rows, int32 y, ExUiEvent ev, ExUiXmlNode* n) {
    const std::string attrName = exuiEventAttr(ev);
    const std::string cur = UiEditor::attr(n, attrName);
    (void)mkLabel(rows, 12, y, 104, 26, attrName, cur.empty() ? 0xFFC8CCD4U : cSet, 13);
    EdField* f = EdField::create(rows, this);
    f->setGeometry(116, y + 1, kRightW - 116 - 40, 26);
    f->setValue(cur);
    f->setPlaceholder(ed.suggestHandler(sel, ev));
    f->key = attrName;
    f->onCommit = [this, attrName](const std::string& v) { return applyAttr(attrName, v); };
    fields.emplace_back(attrName, f);
    editors[attrName] = f;
    if (cur.empty()) {
        ExUiButton* add = mkButton(rows, kRightW - 34, y + 2, 24, 24, "+", cAccent, 15);
        const UiPath p = sel;
        add->on(ExUiEvent::Click, [this, attrName, ev, p](ExUiWidget&, int32) {
            const std::string h = ed.suggestHandler(p, ev);
            if (applyAttr(attrName, h)) {
                status("콜백 추가: " + attrName + " → " + h + "()  (코드 생성 시 함수가 만들어집니다)");
            }
        });
        editors[attrName + "+"] = add;
    } else {
        ExUiButton* rb = mkButton(rows, kRightW - 34, y + 2, 24, 24, "×", cButton, 14);
        rb->on(ExUiEvent::Click, [this, attrName](ExUiWidget&, int32) { (void)applyAttr(attrName, std::string()); });
    }
}

bool EditorView::applyAttr(const std::string& name, const std::string& value) {
    std::string err;
    if (!ed.setAttr(sel, name, value, err)) {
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
    ed.walk([&](const UiPath& p, ExUiXmlNode* n, int) {
        if (!found && UiEditor::attr(n, "id") == id) {
            select(p);
            found = true;
        }
    });
    return found;
}

void EditorView::select(const UiPath& p) {
    if (p == sel) {
        return;
    }
    (void)commitFocused();
    sel = p;
    inspScroll = 0;
    needPanels = true;
    needOverlay = true;
}

void EditorView::arm(const ExUiClass* k) {
    armedClass = k;
    updatePalette();
    if (k != nullptr) {
        status(std::string(k->tag) + ": 캔버스에서 드래그해 배치하세요 (클릭하면 기본 크기, Esc 취소)");
    } else {
        status("선택 모드");
    }
}

void EditorView::updatePalette() {
    for (auto& pb : palette) {
        pb.second->setBg(pb.first == armedClass ? cAccent : cButton);
    }
}

ExRect EditorView::localRect(const UiPath& p) const {
    ExUiXmlNode* n = ed.node(p);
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

int EditorView::hitTest(int32 x, int32 y, bool containersOnly) const {
    for (size_t i = items.size(); i-- > 0;) {
        const EditorItem& it = items[i];
        if (containersOnly && (it.klass == nullptr || !it.klass->container)) {
            continue;
        }
        if (contains(it.clip, x, y)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int EditorView::handleAt(int32 x, int32 y) const {
    if (sel.empty()) {
        return -1;
    }
    const int idx = itemIndex(sel);
    if (idx < 0) {
        return -1;
    }
    const ExRect r = items[static_cast<size_t>(idx)].rc;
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

void EditorView::canvasPress(int32 x, int32 y) {
    (void)commitFocused();
    pressPt = ExPoint(x, y);
    moved = false;
    drag = DragNone;
    if (armedClass != nullptr) {
        drag = DragCreate;
        const int32 sx = snap(std::max(0, std::min(screenW, x)));
        const int32 sy = snap(std::max(0, std::min(screenH, y)));
        rubber = ExRect(sx, sy, 0, 0);
        pressPt = ExPoint(sx, sy);
        needOverlay = true;
        return;
    }
    const int h = handleAt(x, y);
    if (h >= 0) {
        drag = DragResize;
        handle = h;
        origLocal = dragLocal = localRect(sel);
        return;
    }
    const int idx = hitTest(x, y, false);
    const UiPath p = (idx >= 0) ? items[static_cast<size_t>(idx)].path : UiPath();
    select(p);
    if (!p.empty()) {
        drag = DragMove;
        origLocal = dragLocal = localRect(p);
    }
    needOverlay = true;
}

void EditorView::canvasMove(int32 x, int32 y) {
    const int32 dx = x - pressPt.x;
    const int32 dy = y - pressPt.y;
    if (!moved && std::abs(dx) + std::abs(dy) < 3) {
        return;
    }
    moved = true;
    switch (drag) {
        case DragMove:
            dragLocal = ExRect(snap(origLocal.x + dx), snap(origLocal.y + dy), origLocal.w, origLocal.h);
            break;
        case DragResize: {
            int32 l = origLocal.x, t = origLocal.y, r = origLocal.x + origLocal.w, b = origLocal.y + origLocal.h;
            if (handle == 0 || handle == 6 || handle == 7) l = std::min(r - kSnap, snap(l + dx));
            if (handle == 2 || handle == 3 || handle == 4) r = std::max(l + kSnap, snap(r + dx));
            if (handle == 0 || handle == 1 || handle == 2) t = std::min(b - kSnap, snap(t + dy));
            if (handle == 4 || handle == 5 || handle == 6) b = std::max(t + kSnap, snap(b + dy));
            dragLocal = ExRect(l, t, r - l, b - t);
            break;
        }
        case DragCreate: {
            const int32 ex = snap(std::max(0, std::min(screenW, x)));
            const int32 ey = snap(std::max(0, std::min(screenH, y)));
            rubber = ExRect(std::min(pressPt.x, ex), std::min(pressPt.y, ey), std::abs(ex - pressPt.x),
                            std::abs(ey - pressPt.y));
            break;
        }
        default:
            return;
    }
    if (drag == DragMove || drag == DragResize) {
        const int idx = itemIndex(sel);
        if (idx >= 0 && items[static_cast<size_t>(idx)].live != nullptr) {
            items[static_cast<size_t>(idx)].live->setGeometry(dragLocal.x, dragLocal.y, dragLocal.w, dragLocal.h);
        }
        status(std::to_string(dragLocal.x) + ", " + std::to_string(dragLocal.y) + "   " +
               std::to_string(dragLocal.w) + " × " + std::to_string(dragLocal.h));
    }
    if (overlay != nullptr) {
        overlay->refresh();
    }
}

void EditorView::canvasRelease(int32 x, int32 y) {
    const DragMode mode = drag;
    drag = DragNone;
    std::string err;
    if ((mode == DragMove || mode == DragResize) && moved) {
        if (!ed.setGeometry(sel, dragLocal.x, dragLocal.y, dragLocal.w, dragLocal.h, err)) {
            status(err, true);
        }
        edited();
    } else if (mode == DragCreate) {
        const ExUiClass* k = armedClass;
        ExRect r = rubber;
        if (r.w < 6 && r.h < 6) {
            int32 w = 0, h = 0;
            UiEditor::defaultSize(k, w, h);
            r = ExRect(pressPt.x, pressPt.y, w, h);
        }
        const int ci = hitTest(pressPt.x, pressPt.y, true);
        const UiPath parent = (ci >= 0) ? items[static_cast<size_t>(ci)].path : UiPath();
        const ExRect po = (ci >= 0) ? items[static_cast<size_t>(ci)].rc : ExRect(0, 0, 0, 0);
        UiPath created;
        if (ed.addWidget(parent, k, r.x - po.x, r.y - po.y, r.w, r.h, created, err)) {
            arm(nullptr);
            sel = created;
            edited();
            status(std::string(k->tag) + " 추가: " + UiEditor::attr(ed.node(created), "id") +
                   "  (오른쪽에서 속성과 콜백을 편집하세요)");
        } else {
            status(err, true);
        }
    }
    needOverlay = true;
}

void EditorView::paintOverlay(ExCairo& cr, const ExCairo::Rect& rc) {
    cr_t* c = cr.cr();
    const float64 ox = rc.x + kPad;
    const float64 oy = rc.y + kPad;
    // every widget gets a faint outline so empty panels and labels stay visible
    cr_set_line_width(c, 1.);
    for (const EditorItem& it : items) {
        if (it.path.empty() || it.clip.w <= 0 || it.clip.h <= 0) {
            continue;
        }
        source(c, 0x30FFFFFFU);
        cr_new_path(c);
        cr_rectangle(c, ox + it.rc.x + .5, oy + it.rc.y + .5, std::max(0, it.rc.w - 1), std::max(0, it.rc.h - 1));
        cr_stroke(c);
    }
    // screen size under the screen
    overlay->textAt(cr, std::to_string(screenW) + " × " + std::to_string(screenH),
             ExCairo::Rect(ox, oy + screenH + 2., 200., 18.), ExUiAlignLeft, ExUiAlignTop, 0xFF6A6F78U);

    // selection
    const int idx = itemIndex(sel);
    if (idx >= 0) {
        ExRect r = items[static_cast<size_t>(idx)].rc;
        if ((drag == DragMove || drag == DragResize) && moved) {
            const ExRect po = parentOrigin(sel);
            r = ExRect(po.x + dragLocal.x, po.y + dragLocal.y, dragLocal.w, dragLocal.h);
        }
        source(c, cAccent);
        cr_set_line_width(c, sel.empty() ? 2. : 1.5);
        cr_new_path(c);
        cr_rectangle(c, ox + r.x - .5, oy + r.y - .5, r.w + 1., r.h + 1.);
        cr_stroke(c);
        if (!sel.empty()) {
            const float64 xs[3] = { ox + r.x, ox + r.x + r.w / 2., ox + r.x + r.w };
            const float64 ys[3] = { oy + r.y, oy + r.y + r.h / 2., oy + r.y + r.h };
            static const int kPos[8][2] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 2, 1 }, { 2, 2 }, { 1, 2 }, { 0, 2 }, { 0, 1 } };
            const float64 hs = kHandle;
            for (int h = 0; h < 8; ++h) {
                const float64 hx = std::round(xs[kPos[h][0]] - hs / 2.);
                const float64 hy = std::round(ys[kPos[h][1]] - hs / 2.);
                source(c, 0xFFFFFFFFU);
                cr_new_path(c);
                cr_rectangle(c, hx, hy, hs, hs);
                cr_fill(c);
                source(c, cAccent);
                cr_set_line_width(c, 1.);
                cr_new_path(c);
                cr_rectangle(c, hx + .5, hy + .5, hs - 1., hs - 1.);
                cr_stroke(c);
            }
            if ((drag == DragMove || drag == DragResize) && moved) {
                const std::string tip = std::to_string(dragLocal.x) + ", " + std::to_string(dragLocal.y) + "  " +
                                        std::to_string(dragLocal.w) + "×" + std::to_string(dragLocal.h);
                const ExCairo::Rect tr(ox + r.x, oy + r.y - 22., 150., 18.);
                overlay->fill(c, tr, 3., 0xE0000000U);
                overlay->textAt(cr, tip, ExCairo::Rect(tr.x + 6., tr.y, tr.w - 12., tr.h), ExUiAlignLeft, ExUiAlignMiddle, cText);
            }
        }
    }
    // rubber band while placing a new widget
    if (drag == DragCreate && moved) {
        const ExCairo::Rect rr(ox + rubber.x, oy + rubber.y, static_cast<float64>(rubber.w), static_cast<float64>(rubber.h));
        overlay->fill(c, rr, 0., 0x303D7EFFU);
        source(c, cAccent);
        cr_set_line_width(c, 1.);
        cr_new_path(c);
        cr_rectangle(c, rr.x + .5, rr.y + .5, std::max(0., rr.w - 1.), std::max(0., rr.h - 1.));
        cr_stroke(c);
        if (armedClass != nullptr) {
            overlay->textAt(cr, std::string(armedClass->tag) + "  " + std::to_string(rubber.w) + "×" + std::to_string(rubber.h),
                     ExCairo::Rect(rr.x, rr.y - 20., 200., 18.), ExUiAlignLeft, ExUiAlignMiddle, cText);
        }
    }
}

// Text fields
//
void EditorView::focusField(EdField* f) {
    if (f == focus) {
        return;
    }
    if (focus != nullptr) {
        (void)commitFocused();
    }
    focus = f;
    if (f != nullptr) {
        f->setFocused(true);
    }
}

bool EditorView::commitFocused() {
    EdField* f = focus;
    if (f == nullptr) {
        return true;
    }
    focus = nullptr;
    f->setFocused(false);
    return f->commit();
}

void EditorView::revertFocused() {
    EdField* f = focus;
    if (f == nullptr) {
        return;
    }
    focus = nullptr;
    f->revert();
    f->setFocused(false);
}

void EditorView::pointerDown(int32 x, int32 y) {
    if (focus == nullptr) {
        return;
    }
    int32 ax = 0, ay = 0;
    for (ExWidget* w = focus; w != nullptr && ExIsBase<ExUiWidget>(w); w = w->getParent()) {
        ax += static_cast<ExUiWidget*>(w)->getX();
        ay += static_cast<ExUiWidget*>(w)->getY();
    }
    if (!contains(ExRect(ax, ay, focus->getW(), focus->getH()), x, y)) {
        (void)commitFocused();
    }
}

bool EditorView::key(const ExUiKey& k) {
    const bool ctrl = (k.mods & ExUiModCtrl) != 0U;
    if (focus != nullptr) {
        EdField* f = focus;
        if (ctrl && k.code == ExUiKeyCode::Char) {
            if (k.ch == 's') {
                (void)commitFocused();
                cmdSave();
            } else if (k.ch == 'g') {
                (void)commitFocused();
                cmdGenerate();
            } else if (k.ch == 'z') {
                f->revert();
            }
            return true;
        }
        switch (k.code) {
            case ExUiKeyCode::Char: f->insert(k.text); break;
            case ExUiKeyCode::BackSpace: f->backspace(); break;
            case ExUiKeyCode::Delete: f->erase(); break;
            case ExUiKeyCode::Left: f->moveCaret(-1); break;
            case ExUiKeyCode::Right: f->moveCaret(1); break;
            case ExUiKeyCode::Home: f->home(); break;
            case ExUiKeyCode::End: f->end(); break;
            case ExUiKeyCode::Return: (void)commitFocused(); break;
            case ExUiKeyCode::Escape: revertFocused(); break;
            case ExUiKeyCode::Tab:
            case ExUiKeyCode::Down:
            case ExUiKeyCode::Up: {
                const int dir = (k.code == ExUiKeyCode::Up || (k.mods & ExUiModShift) != 0U) ? -1 : 1;
                int at = -1;
                for (size_t i = 0; i < fields.size(); ++i) {
                    if (fields[i].second == f) {
                        at = static_cast<int>(i);
                    }
                }
                const int next = at + dir;
                std::string nextKey = (at >= 0 && next >= 0 && next < static_cast<int>(fields.size()))
                                          ? fields[static_cast<size_t>(next)].first : std::string();
                EdField* nextField = nextKey.empty() ? nullptr : fields[static_cast<size_t>(next)].second;
                const bool ok = commitFocused();
                if (nextField != nullptr) {
                    if (needPanels) {
                        refocusKey = ok ? nextKey : f->key; // the rows are rebuilt before the next frame
                    } else {
                        focusField(nextField);
                    }
                }
                break;
            }
            default:
                break;
        }
        return true;
    }
    if (ctrl && k.code == ExUiKeyCode::Char) {
        switch (k.ch) {
            case 'z': ((k.mods & ExUiModShift) != 0U) ? cmdRedo() : cmdUndo(); return true;
            case 'y': cmdRedo(); return true;
            case 's': ((k.mods & ExUiModShift) != 0U) ? cmdSaveAs() : cmdSave(); return true;
            case 'd': cmdDuplicate(); return true;
            case 'g': cmdGenerate(); return true;
            case 'o': cmdOpen(); return true;
            case 'n': cmdNew(); return true;
            case 't': cmdTest(!testMode); return true;
            default: return false;
        }
    }
    const int32 step = ((k.mods & ExUiModShift) != 0U) ? 10 : 1;
    switch (k.code) {
        case ExUiKeyCode::Delete:
        case ExUiKeyCode::BackSpace:
            cmdDelete();
            return true;
        case ExUiKeyCode::Escape:
            if (armedClass != nullptr) {
                arm(nullptr);
            } else if (!sel.empty()) {
                select(UiPath(sel.begin(), sel.end() - 1));
            }
            return true;
        case ExUiKeyCode::PageUp: cmdRaise(1); return true;
        case ExUiKeyCode::PageDown: cmdRaise(-1); return true;
        case ExUiKeyCode::Left:
        case ExUiKeyCode::Right:
        case ExUiKeyCode::Up:
        case ExUiKeyCode::Down: {
            if (sel.empty() || testMode) {
                return true;
            }
            ExRect r = localRect(sel);
            if (k.code == ExUiKeyCode::Left) r.x -= step;
            if (k.code == ExUiKeyCode::Right) r.x += step;
            if (k.code == ExUiKeyCode::Up) r.y -= step;
            if (k.code == ExUiKeyCode::Down) r.y += step;
            std::string err;
            if (ed.setGeometry(sel, r.x, r.y, r.w, r.h, err)) {
                status(std::to_string(r.x) + ", " + std::to_string(r.y));
                edited();
            }
            return true;
        }
        case ExUiKeyCode::Tab: {
            if (!fields.empty()) {
                focusField(fields.front().second);
            }
            return true;
        }
        default:
            return false;
    }
}

bool EditorView::button(int b, int32 x, int32 y) {
    if (b != 4 && b != 5) {
        return false;
    }
    const int32 delta = (b == 4) ? -60 : 60;
    if (x >= winW - kRightW && y >= kToolH + 80) {
        inspScroll += delta;
        layoutInspector();
        return true;
    }
    if (x < kLeftW && lstTree != nullptr && y >= kToolH + lstTree->getY()) {
        lstTree->scrollTo(lstTree->getScroll() + delta / 2);
        return true;
    }
    return false;
}

bool EditorView::closeRequest() {
    (void)commitFocused();
    if (ed.isModified() && confirmPending != "close") {
        confirmPending = "close";
        status("저장하지 않은 변경 사항이 있습니다. 한 번 더 닫으면 저장하지 않고 종료합니다.", true);
        return false;
    }
    return true;
}

// Commands
//
bool EditorView::confirmDiscard(const char* what) {
    if (!ed.isModified() || confirmPending == what) {
        confirmPending.clear();
        return true;
    }
    confirmPending = what;
    status("저장하지 않은 변경 사항이 있습니다. 한 번 더 누르면 변경 사항을 버립니다.", true);
    return false;
}

std::string EditorView::untitledPath(const std::string& dir) {
    std::string d = dir.empty() ? std::string(".") : dir;
    if (d == ".") {
        d = exuiCurrentDir();
    }
    for (int i = 1;; ++i) {
        const std::string f = d + "/untitled" + (i == 1 ? std::string() : std::to_string(i)) + ".xml";
        if (!fileExists(f)) {
            return f;
        }
    }
}

void EditorView::cmdNew() {
    if (dialogOpen() || !confirmDiscard("new")) {
        return;
    }
    if (testMode) {
        cmdTest(false);
    }
    const std::string dir = untitled ? std::string(".") : ed.baseDir();
    ed.newDocument();
    ed.setPath(untitledPath(dir));
    untitled = true;
    fldPath->setValue(ed.getPath());
    sel.clear();
    edited();
    status("새 문서: 저장을 누르면 파일 이름을 정합니다.");
}

bool EditorView::openFile(const std::string& file) {
    if (testMode) {
        cmdTest(false);
    }
    std::string err;
    if (!ed.load(file, err)) {
        status("열 수 없습니다: " + err, true);
        return false;
    }
    untitled = false;
    fldPath->setValue(ed.getPath());
    sel.clear();
    edited();
    status("열었습니다: " + file);
    return true;
}

bool EditorView::saveFile(const std::string& file) {
    std::string err;
    if (!ed.save(file, err)) {
        status("저장 실패: " + err, true);
        return false;
    }
    untitled = false;
    fldPath->setValue(ed.getPath());
    needPanels = true; // the callback tab shows where code goes
    status("저장했습니다: " + ed.getPath());
    return true;
}

void EditorView::cmdOpen() {
    if (dialogOpen()) {
        return;
    }
    if (!confirmDiscard("open")) {
        return;
    }
    if (dialogAvailable()) {
        (void)startFileDialog(false, ed.baseDir() + "/");
        return;
    }
    const std::string file = fldPath->getText();
    if (file.empty() || file == ed.getPath()) {
        status("열 파일 경로를 위쪽 입력란에 적고 열기를 누르세요", true);
        focusField(fldPath);
        return;
    }
    (void)openFile(file);
}

void EditorView::cmdSave() {
    if (dialogOpen()) {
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
    if (dialogOpen()) {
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
    return fileDlg.start(save, initial, [this, save](bool chosen, const std::string& path) {
        dialogDone(save, chosen, path);
    });
}

void EditorView::dialogDone(bool save, bool chosen, std::string file) {
    const bool after = generateAfterSave;
    generateAfterSave = false;
    if (!chosen) {
        status("취소했습니다");
        return;
    }
    if (!save) {
        (void)openFile(file);
        return;
    }
    if (exuiBaseName(file).find('.') == std::string::npos) {
        file += ".xml";
    }
    if (saveFile(file) && after) {
        cmdGenerate();
    }
}

void EditorView::cmdUndo() {
    if (!ed.undo()) {
        status("되돌릴 작업이 없습니다");
        return;
    }
    if (ed.node(sel) == nullptr) {
        sel.clear();
    }
    edited();
    status("실행 취소");
}

void EditorView::cmdRedo() {
    if (!ed.redo()) {
        status("다시 실행할 작업이 없습니다");
        return;
    }
    if (ed.node(sel) == nullptr) {
        sel.clear();
    }
    edited();
    status("다시 실행");
}

void EditorView::cmdDelete() {
    if (sel.empty()) {
        status("화면(Screen)은 삭제할 수 없습니다", true);
        return;
    }
    const std::string id = UiEditor::attr(ed.node(sel), "id");
    std::string err;
    if (!ed.remove(sel, err)) {
        status(err, true);
        return;
    }
    sel.pop_back();
    edited();
    status("삭제: " + id);
}

void EditorView::cmdDuplicate() {
    UiPath out;
    std::string err;
    if (sel.empty()) {
        status("화면(Screen)은 복제할 수 없습니다", true);
        return;
    }
    if (!ed.duplicate(sel, out, err)) {
        status(err, true);
        return;
    }
    sel = out;
    edited();
    status("복제: " + UiEditor::attr(ed.node(sel), "id"));
}

void EditorView::cmdRaise(int delta) {
    UiPath out;
    if (!ed.reorder(sel, delta, out)) {
        status(delta > 0 ? "이미 맨 앞입니다" : "이미 맨 뒤입니다");
        return;
    }
    sel = out;
    edited();
    status(delta > 0 ? "앞으로 이동" : "뒤로 이동");
}

void EditorView::writeMakefile(const std::string& dir, const std::string& base, std::vector<std::string>& written) {
#ifdef WIN32
    (void)dir;
    (void)base;
    (void)written; // Windows: add the generated files to a Visual Studio project instead
#else
    const std::string file = dir + "/" + base + ".mk";
    const std::string extk = extkDir();
    if (fileExists(file) || extk.empty()) {
        return;
    }
    std::ofstream out(file, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out) {
        return;
    }
    out << "# Build file for " << base << ".xml. Created once by extkbldr; edit freely.\n"
        << "#   make -f " << base << ".mk        build ./" << base << "\n"
        << "#   ./" << base << "                   run (X11)\n\n"
        << "EXTK ?= " << extk << "\n"
        << "CONF ?= _x11\nMACH ?= _x64\n\n"
        << "CXXFLAGS += -std=c++17 -Wall -O0 -g -DCONF_X11 -I$(EXTK)/libexui -I$(EXTK)/libex2 -I/usr/include/X11\n"
        << "LIBS = $(EXTK)/out/libexui$(CONF)$(MACH).a $(EXTK)/out/libex2$(CONF)$(MACH).a \\\n"
        << "       -lX11 -lpthread -lm -lz -lpng16 -ljpeg -lcairo -lpixman-1 -lfreetype -lfontconfig \\\n"
        << "       -lcairo-gobject -lgio-2.0 -lgdk_pixbuf-2.0 -lgobject-2.0 -lglib-2.0 \\\n"
        << "       -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -lharfbuzz -latk-1.0\n\n"
        << "SRCS = " << base << "_main.cpp " << base << ".cpp " << base << "_ui.cpp\n\n"
        << base << ": $(SRCS) " << base << ".h " << base << "_ui.h\n"
        << "\t$(CXX) $(CXXFLAGS) $(SRCS) $(LIBS) -o $@\n\n"
        << "clean:\n\trm -f " << base << "\n\n.PHONY: clean\n";
    if (out) {
        written.push_back(file);
    }
#endif
}

void EditorView::cmdGenerate() {
    (void)commitFocused();
    if (dialogOpen()) {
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
    if (untitled || ed.isModified() || ed.getPath() != fldPath->getText()) {
        if (!saveFile(fldPath->getText())) {
            return;
        }
    }
    ExUiCodegenOptions opt;
    opt.outDir = ed.baseDir();
    opt.mainFile = true;
    ExUiCodegenResult res;
    std::string err;
    if (!ed.generate(opt, res, err)) {
        status("코드 생성 실패: " + err, true);
        return;
    }
    writeMakefile(opt.outDir, fileStem(ed.getPath()), res.written);
    std::vector<std::string> names;
    for (const std::string& f : res.written) {
        names.push_back(baseName(f));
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

void EditorView::cmdTest(bool on) {
    if (on == testMode) {
        return;
    }
    (void)commitFocused();
    testMode = on;
    if (on) {
        arm(nullptr);
        ExUiWidget::globalHook = [this](ExUiWidget& w, ExUiEvent ev, int32 v) {
            const std::string& h = w.getHandlerName(ev);
            status("[테스트] " + w.getId() + "." + exuiEventAttr(ev) + " value=" + std::to_string(v) + " → " +
                   (h.empty() ? std::string("(핸들러 없음)") : h + "()"));
        };
        overlay->setVisible(false);
        btnTest->setText("편집으로");
        btnTest->setBg(0xFFB0602AU);
        status("테스트 모드: 위젯을 직접 눌러 보세요. 이벤트와 호출될 핸들러가 여기 표시됩니다.");
    } else {
        ExUiWidget::globalHook = nullptr;
        overlay->setVisible(true);
        btnTest->setText("테스트");
        btnTest->setBg(cButton);
        needDesign = true; // back to the document state
        needPanels = true;
        status("편집 모드");
    }
}

// cmdEdit
//
int cmdEdit(const std::string& file, const EditOptions& opt) {
    UiEditor ed;
    std::string err;
    if (!file.empty()) {
        if (fileExists(file)) {
            if (!ed.load(file, err)) {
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
    ExUiHost host;
    if (!host.open("extkbldr", w, h, snapshot ? ExUiHost::Headless : ExUiHost::Resizable)) {
        if (!snapshot) {
            fprintf(stderr, "edit: no display. Use --snapshot out.png to render the editor to a file.\n");
        }
        host.close();
        return EXIT_FAILURE;
    }
    int rc = EXIT_SUCCESS;
    {
        EditorView view(ed, host);
        if (!file.empty() && !fileExists(file)) {
            view.pathField()->setValue(file);
        }
        view.frame();
        if (!opt.selectId.empty() && !view.selectById(opt.selectId)) {
            fprintf(stderr, "edit: no widget with id '%s'\n", opt.selectId.c_str());
        }
        view.setTab(opt.tab);
        if (!opt.arm.empty()) {
            view.arm(ExUiRegistry::find(opt.arm.c_str()));
        }
        view.frame();
        if (snapshot) {
            ExWindow* win = host.window();
            (void)win->render();
            if (cr_surface_write_to_png(cr_get_target(win->canvas->cr), opt.snapshot.c_str()) != CR_STATUS_SUCCESS) {
                fprintf(stderr, "edit: cannot write %s\n", opt.snapshot.c_str());
                rc = EXIT_FAILURE;
            } else {
                printf("wrote %s (%dx%d)\n", opt.snapshot.c_str(), w, h);
            }
        } else {
            host.onKey = [&view](const ExUiKey& k) { return view.key(k); };
            host.onPointerDown = [&view](int32 x, int32 y) { view.pointerDown(x, y); };
            host.onButton = [&view](int b, int32 x, int32 y) { return view.button(b, x, y); };
            host.onCloseRequest = [&view]() { return view.closeRequest(); };
            host.onFrame = [&view]() { view.frame(); };
            host.onResize = [&view](int32 nw, int32 nh) { view.resize(nw, nh); };
            printf("[edit] %s\n", file.empty() ? "(new document)" : file.c_str());
            fflush(stdout);
            ExMainLoop();
        }
        host.onFrame = nullptr;
        host.onResize = nullptr;
        view.shutdown();
    }
    host.close();
    return rc;
}
