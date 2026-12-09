//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// GUI builder. Modeled on the classic widget-palette application builders:
//
//   +--------------------------------------------------------------------------+
//   | menu: file edit view widget align build                                   |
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
#include "builder.h"
#include "etprojectview.h"
#include "projectbuild.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

#if defined(CONF_X11) && !defined(WIN32)
#include <X11/Xlib.h>
#endif

namespace {

// The raw X11 hook complements EtHost's portable key/pointer callbacks. The event loop still
// dispatches unconsumed events normally, so XIM text input and libex2 widget input keep working.
class BuilderHost final : public EtHost {
public:
    struct InputState {
        std::array<bool, 256> keysDown{}; // X keycodes, not keysyms
        uint32 modifiers = 0U;            // native X state mask
        uint32 buttonsDown = 0U;          // bit N-1 represents X button N
        int32 pointerX = 0;
        int32 pointerY = 0;
        bool pointerInside = false;
        bool focused = false;
    };

    const InputState& inputState() const { return state; }

protected:
    bool onX11Event(const void* nativeEvent) override {
#if defined(CONF_X11) && !defined(WIN32)
        if (nativeEvent == nullptr) {
            return false;
        }
        const XEvent& e = *static_cast<const XEvent*>(nativeEvent);
        switch (e.type) {
            case KeyPress:
            case KeyRelease: {
                const unsigned int code = e.xkey.keycode;
                if (code < state.keysDown.size()) {
                    state.keysDown[code] = (e.type == KeyPress);
                }
                state.modifiers = e.xkey.state;
                break;
            }
            case ButtonPress:
            case ButtonRelease: {
                state.pointerX = e.xbutton.x;
                state.pointerY = e.xbutton.y;
                state.modifiers = e.xbutton.state;
                const unsigned int button = e.xbutton.button;
                if (button > 0U && button <= 32U) {
                    const uint32 bit = 1U << (button - 1U);
                    if (e.type == ButtonPress) {
                        state.buttonsDown |= bit;
                    } else {
                        state.buttonsDown &= ~bit;
                    }
                }
                break;
            }
            case MotionNotify: {
                state.pointerX = e.xmotion.x;
                state.pointerY = e.xmotion.y;
                state.modifiers = e.xmotion.state;
                const unsigned int masks[] = { Button1Mask, Button2Mask, Button3Mask, Button4Mask,
                                               Button5Mask };
                for (unsigned int i = 0; i < 5U; ++i) {
                    const uint32 bit = 1U << i;
                    if ((e.xmotion.state & masks[i]) != 0U) {
                        state.buttonsDown |= bit;
                    } else {
                        state.buttonsDown &= ~bit;
                    }
                }
                break;
            }
            case EnterNotify:
            case LeaveNotify:
                state.pointerX = e.xcrossing.x;
                state.pointerY = e.xcrossing.y;
                state.modifiers = e.xcrossing.state;
                state.pointerInside = (e.type == EnterNotify);
                break;
            case FocusIn:
                state.focused = true;
                break;
            case FocusOut:
                state.focused = false;
                state.keysDown.fill(false);
                state.buttonsDown = 0U;
                state.modifiers = 0U;
                break;
            default:
                break;
        }
#else
        (void)nativeEvent;
#endif
        // Observe/track the event but leave it to XIM, EtHost and libex2 by default.
        return false;
    }

private:
    InputState state;
};

const int32 kMenuH = 30;
const int32 kToolH = 48;
const int32 kChromeTop = kMenuH + kToolH;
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
    return etFileExists(f);
}

bool readTextFile(const std::string& path, std::string& text) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return !in.bad();
}

bool isProjectFile(const std::string& path) {
    EtXmlError err;
    const auto root = EtXml::parseFile(path, err);
    return root != nullptr && root->name == "Project";
}

uint32 nodeFlags(const EtXmlNode* node, const EtProp& prop) {
    const std::string value = UiEditor::hasAttr(node, prop.name)
                                  ? UiEditor::attr(node, prop.name)
                                  : (prop.defval != nullptr ? prop.defval : "");
    EtValue parsed;
    std::string err;
    return etParseValue(prop, value, parsed, err) ? static_cast<uint32>(parsed.i) : 0U;
}

// extk source tree: the binary lives under <extk>/out/ (Linux) or <extk>/build-vs2026/... (Windows)
std::string extkDir() {
    std::string d = etExeDir();
    for (int i = 0; i < 6; ++i) {
        const std::string up = etDirName(d);
        if (up == d || up == ".") {
            break;
        }
        d = up;
        if (fileExists(d + "/libextk/et.h") && fileExists(d + "/libex2/ex.h")) {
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
        const char* env = getenv("ET_FONT");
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
    EtRes& res = EtRes::get();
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

EtLabel* mkLabel(ExWidget* parent, int32 x, int32 y, int32 w, int32 h, const std::string& text,
                 uint32 fg = cDim, int32 size = 13) {
    EtLabel* l = chrome(EtLabel::create(parent), size);
    l->setGeometry(x, y, w, h);
    l->setText(text);
    l->setFg(fg);
    return l;
}

EtButton* mkButton(ExWidget* parent, int32 x, int32 y, int32 w, int32 h, const std::string& text,
                   uint32 bg = cButton, int32 size = 13) {
    EtButton* b = chrome(EtButton::create(parent), size);
    b->setGeometry(x, y, w, h);
    b->setText(text);
    b->setBg(bg);
    b->setRadius(4);
    return b;
}

int32 snap(int32 v, bool enabled = true) {
    return enabled ? static_cast<int32>(std::lround(static_cast<double>(v) / kSnap)) * kSnap : v;
}

bool contains(const ExRect& r, int32 x, int32 y) {
    return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

bool extendsSelection(const ExCbInfo* input) {
    return input->exmsg != nullptr && (input->exmsg->wParam & (Ex_PtrModShift | Ex_PtrModCtrl)) != 0U;
}

// ListBox emits its row Click on release. Carry this gesture's press modifiers
// only while that synchronous callback runs, never from the latest native event.
class EditorTreeList final : public EtListBox {
public:
    static EditorTreeList* create(ExWidget* parent) {
        auto* tree = new EditorTreeList();
        (void)tree->setFlags(Ex_FreeMemory);
        tree->uiInit(parent);
        return tree;
    }

    bool extendsClick() const { return extendClick; }

protected:
    uint32 onInput(ExCbInfo* info) override {
        if (info->type == Ex_CbButPress) extendPress = extendsSelection(info);
        if (info->type != Ex_CbButRelease) return EtListBox::onInput(info);
        extendClick = extendPress;
        extendPress = false;
        const uint32 result = EtListBox::onInput(info);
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

// Like appdemo's WgtMenu, keep command data separate from the horizontal headers
// and vertical popup rows. Use one transparent widget over the window chrome
// while open so the popup is not clipped by the menu strip or toolbar.
class EditorMenuBar final : public EtWidget {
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
        menu->uiInit(parent);
        menu->setFont(kUiFont);
        menu->setFontSize(13);
        menu->windowH = h;
        menu->groups = std::move(groups);
        menu->beforeOpen = std::move(beforeOpen);
        menu->setGeometry(0, 0, w, kMenuH);
        return menu;
    }

    bool isOpen() const { return active >= 0; }

    bool isSelectable(const ExPoint& pt) override {
        // The bar and its chrome root share the window origin. Use current bounds so
        // pointer events queued in the same batch as opening/closing see the right layer.
        return contains(area, pt.x, pt.y);
    }

    void dismiss() {
        if (!isOpen()) return;
        active = focusRow = pressedRow = -1;
        setGeometry(0, 0, getW(), kMenuH);
        changed();
    }

    bool key(const EtKey& key) {
        if (!isOpen()) return false;
        if ((key.mods & EtModCtrl) != 0U && key.code == EtKeyCode::Char) {
            dismiss();
            return false; // keep the builder's existing shortcut handling
        }
        const int count = static_cast<int>(groups.size());
        switch (key.code) {
            case EtKeyCode::Escape: dismiss(); break;
            case EtKeyCode::Left: show((active + count - 1) % count); break;
            case EtKeyCode::Right: show((active + 1) % count); break;
            case EtKeyCode::Up: step(-1); break;
            case EtKeyCode::Down: step(1); break;
            case EtKeyCode::Home: focusRow = -1; step(1); break;
            case EtKeyCode::End: focusRow = -1; step(-1); break;
            case EtKeyCode::Return: activate(focusRow); break;
            case EtKeyCode::Char:
                if (key.ch == ' ' || key.text == " ") activate(focusRow);
                break;
            default: break;
        }
        return true;
    }

protected:
    void paint(ExCairo& cr, const ExCairo::Rect& rc) override {
        const auto rect = [&rc](const ExRect& r) {
            return ExCairo::Rect(rc.x + r.x, rc.y + r.y, static_cast<float64>(r.w), static_cast<float64>(r.h));
        };
        fillRoundRect(cr.cr(), rect(ExRect(0, 0, getW(), kMenuH)), 0., cPanel);
        fillRoundRect(cr.cr(), rect(ExRect(0, kMenuH - 1, getW(), 1)), 0., cButton);
        for (int i = 0; i < static_cast<int>(groups.size()); ++i) {
            const auto h = rect(header(i));
            if (i == active || i == hoverHeader) {
                fillRoundRect(cr.cr(), h, 3., i == active ? cAccent : cButton);
            }
            drawText(cr, groups[static_cast<size_t>(i)].label, h, EtAlignCenter, EtAlignMiddle, cText);
        }
        if (!isOpen()) return;
        const ExRect box = popup();
        fillRoundRect(cr.cr(), rect(box), 4., cPanel);
        strokeRoundRect(cr.cr(), rect(box), 4., 1., cButton);
        const auto& rows = groups[static_cast<size_t>(active)].items;
        int32 y = box.y + popupPad;
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const Item& item = rows[static_cast<size_t>(i)];
            const int32 h = rowHeight(item);
            if (item.label.empty()) {
                fillRoundRect(cr.cr(), rect(ExRect(box.x + 8, y + h / 2, box.w - 16, 1)), 0., cButton);
            } else {
                const bool enabled = item.enabled();
                if (enabled && i == focusRow) {
                    fillRoundRect(cr.cr(), rect(ExRect(box.x + 3, y, box.w - 6, h)), 3., cAccent);
                }
                const int32 shortcutW = *item.shortcut != '\0' ? std::min(120, box.w / 2) : 0;
                const uint32 fg = enabled ? cText : 0xFF818691U;
                if (item.checked && item.checked()) {
                    drawText(cr, "✓", rect(ExRect(box.x + 5, y, 19, h)), EtAlignCenter, EtAlignMiddle, fg);
                }
                drawText(cr, item.label, rect(ExRect(box.x + 26, y, box.w - 34 - shortcutW, h)),
                         EtAlignLeft, EtAlignMiddle, fg);
                if (shortcutW > 0) {
                    drawText(cr, item.shortcut, rect(ExRect(box.x + box.w - shortcutW - 8, y, shortcutW, h)),
                             EtAlignRight, EtAlignMiddle, enabled && i != focusRow ? cDim : fg);
                }
            }
            y += h;
        }
    }

    uint32 onInput(ExCbInfo* cbinfo) override {
        if (cbinfo->type == Ex_CbPtrLeave) {
            hoverHeader = -1;
            changed();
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
                hoverHeader = h;
                if (active == h) dismiss();
                else show(h);
            } else if (isOpen()) {
                if (!contains(popup(), x, y)) dismiss();
                else pressedRow = rowAt(x, y);
            }
        } else if (cbinfo->type == Ex_CbButRelease) {
            const int pressed = pressedRow;
            pressedRow = -1;
            if (pressed >= 0 && pressed == rowAt(x, y)) activate(pressed);
        } else {
            const int oldHover = hoverHeader;
            const int oldFocus = focusRow;
            hoverHeader = h;
            if (isOpen() && h >= 0 && h != active) show(h);
            if (isOpen()) focusRow = rowAt(x, y);
            if (hoverHeader != oldHover || focusRow != oldFocus) changed();
        }
        return Ex_Continue;
    }

private:
    static constexpr int32 headerW = 68;
    static constexpr int32 headerX = 8;
    static constexpr int32 popupPad = 4;
    static constexpr int32 separatorH = 7;

    int32 windowH = 0;
    int active = -1;
    int hoverHeader = -1;
    int focusRow = -1;
    int pressedRow = -1;
    std::vector<Group> groups;
    std::function<void()> beforeOpen;

    ExRect header(int i) const { return ExRect(headerX + i * headerW, 1, headerW, kMenuH - 2); }

    int headerAt(int32 x, int32 y) const {
        if (x < headerX) return -1;
        const int i = (x - headerX) / headerW;
        return i < static_cast<int>(groups.size()) && contains(header(i), x, y) ? i : -1;
    }

    int32 rowHeight(const Item& item) const {
        if (item.label.empty()) return separatorH;
        const auto& rows = groups[static_cast<size_t>(active)].items;
        const int32 count = static_cast<int32>(rows.size());
        const int32 separators = static_cast<int32>(std::count_if(rows.begin(), rows.end(),
            [](const Item& r) { return r.label.empty(); }));
        const int32 available = windowH - kMenuH - 3 * popupPad - separators * separatorH;
        return std::max(1, std::min(26, available / std::max(1, count - separators)));
    }

    ExRect popup() const {
        const int32 w = std::max(1, std::min(306, getW() - 2 * popupPad));
        const int32 x = std::max(popupPad, std::min(header(active).x, getW() - w - popupPad));
        int32 h = 2 * popupPad;
        for (const Item& item : groups[static_cast<size_t>(active)].items) h += rowHeight(item);
        return ExRect(x, kMenuH, w, h);
    }

    int rowAt(int32 x, int32 y) const {
        if (!isOpen()) return -1;
        const ExRect box = popup();
        if (!contains(box, x, y)) return -1;
        const auto& rows = groups[static_cast<size_t>(active)].items;
        int32 top = box.y + popupPad;
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const Item& item = rows[static_cast<size_t>(i)];
            const int32 h = rowHeight(item);
            if (y >= top && y < top + h) return item.enabled() ? i : -1;
            top += h;
        }
        return -1;
    }

    void show(int i) {
        if (!isOpen()) {
            if (beforeOpen) beforeOpen();
            setGeometry(0, 0, getW(), windowH);
            toFront();
        }
        active = i;
        focusRow = pressedRow = -1;
        changed();
    }

    void step(int delta) {
        const auto& items = groups[static_cast<size_t>(active)].items;
        const int count = static_cast<int>(items.size());
        int i = focusRow >= 0 ? focusRow : (delta > 0 ? count - 1 : 0);
        for (int n = 0; n < count; ++n) {
            i = (i + delta + count) % count;
            if (items[static_cast<size_t>(i)].enabled()) {
                focusRow = i;
                changed();
                return;
            }
        }
        focusRow = -1;
        changed();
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
        if (etParseColor(v, col)) {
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
            view->canvasPress(x, y, extendsSelection(cbinfo));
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
    w = kLeftW + std::max(sw + 2 * kPad, 880) + kRightW;
    h = kChromeTop + std::max(sh + 2 * kPad, 640) + kStatusH;
}

EditorView::EditorView(UiEditor& editor, EtHost& h, std::unique_ptr<EtProject> initialProject)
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
    if (ed.getPath().empty()) {
        ed.setPath(untitledPath("."));
        untitled = true;
    }
    if (initialProject != nullptr) {
        const std::string startup = initialProject->startup;
        setProject(std::move(initialProject), startup);
    }
    selectedPaths.push_back(UiPath());
    ensureChromeFont();
    // documents without a <Font> fall back to ET_FONT: give the design the builder's font
    if (getenv("ET_FONT") == nullptr && !chromeFontFile().empty()) {
        (void)etSetEnv("ET_FONT", chromeFontFile(), false);
    }
    buildChrome();
    status(project != nullptr ? "프로젝트 모듈: " + activeModule + "  |  저장 Ctrl+S  |  프로젝트 테스트 Ctrl+T"
                              : "팔레트에서 위젯을 고른 뒤 캔버스에 드래그해 배치하세요. 저장 Ctrl+S, 실행 취소 Ctrl+Z, 코드 생성 Ctrl+G");
}

EditorView::~EditorView() {
}

void EditorView::shutdown() {
    projectBuildTimer.stop();
    projectBuild.reset();
    fileDlg.cancel();
    EtWidget::globalHook = nullptr;
    if (menus != nullptr) menus->dismiss();
    clearProjectTestWidgets();
    testProject.reset();
    doc.unload();
    focus = nullptr;
}

void EditorView::destroyChrome(bool keepProjectTest) {
    if (!keepProjectTest) clearProjectTestWidgets();
    items.clear();
    doc.unload();
    focus = nullptr;
    if (chromeRoot != nullptr) {
        (void)chromeRoot->destroy();
    }
    chromeRoot = nullptr;
    menus = nullptr;
    pnlTool = pnlLeft = pnlDesign = pnlRight = designHost = inspClip = inspRows = nullptr;
    overlay = nullptr;
    lblStatus = lblHeader = nullptr;
    tabInspector = nullptr;
    lstTree = nullptr;
    cbPreview = nullptr;
    btnTest = nullptr;
    fldPath = nullptr;
    palette.clear();
    toolButtons.clear();
    fields.clear();
    editors.clear();
}

void EditorView::buildChrome() {
    const int32 midW = winW - kLeftW - kRightW;
    const int32 midH = winH - kChromeTop - kStatusH;

    // Combo boxes attach their popups to the highest EtWidget ancestor. Give the
    // toolbar combo a full-window ancestor so its list can open below the bar.
    chromeRoot = EtPanel::create(host.window());
    chromeRoot->setGeometry(0, 0, winW, winH);

    // toolbar
    pnlTool = EtPanel::create(chromeRoot);
    pnlTool->setGeometry(0, kMenuH, winW, kToolH);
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
        { "좌정렬", [this] { cmdAlign(0); } },
        { "수평분배", [this] { cmdDistribute(true); } },
        { "격자/스냅", [this] { toggleGrid(); } },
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
        EtButton* b = mkButton(pnlTool, x, 8, 70, 32, t.text, cButton, 12);
        std::function<void()> fn = t.fn;
        b->on(EtEvent::Click, [fn](EtWidget&, int32) { fn(); });
        if (strcmp(t.text, "코드 생성") == 0) {
            b->setBg(cAccent);
        }
        if (strcmp(t.text, "격자/스냅") == 0 && gridEnabled) {
            b->setBg(cAccent);
        }
        if (strcmp(t.text, "테스트") == 0) {
            btnTest = b;
            if (testMode) {
                b->setText("편집으로");
                b->setBg(0xFFB0602AU);
            }
        }
        toolButtons[t.text] = b;
        x += 74;
    }
    x += 8;
    cbPreview = chrome(EtComboBox::create(pnlTool));
    cbPreview->setGeometry(x, 9, 100, 30);
    cbPreview->setItems("100%|75%|50%");
    cbPreview->setSelected(previewScale == 100 ? 0 : (previewScale == 75 ? 1 : 2));
    cbPreview->setMaxVisible(3);
    cbPreview->on(EtEvent::Change, [this](EtWidget&, int32 v) {
        static constexpr int32 scales[] = { 100, 75, 50 };
        if (v >= 0 && v < 3) setPreviewScale(scales[v]);
    });
    x += 108;
    fldPath = EdField::create(pnlTool, this);
    fldPath->setGeometry(x, 10, std::max(120, winW - x - 10), 28);
    fldPath->setPlaceholder("파일 경로 (예: ui/main.xml)");
    fldPath->setValue(ed.getPath());
    fldPath->key = "__path";

    // left: palette and tree
    pnlLeft = EtPanel::create(chromeRoot);
    pnlLeft->setGeometry(0, kChromeTop, kLeftW, midH);
    pnlLeft->setBg(cPanel);
    (void)mkLabel(pnlLeft, 10, 6, kLeftW - 20, 24, "위젯 팔레트");
    int i = 0;
    const int32 bw = (kLeftW - 26) / 2;
    for (const EtClass* k : EtRegistry::all()) {
        if (k->create == nullptr || k == &EtScreen::klass) {
            continue;
        }
        EtButton* b = mkButton(pnlLeft, 10 + (i % 2) * (bw + 6), 34 + (i / 2) * 36, bw, 30, k->tag, cButton, 12);
        b->on(EtEvent::Click, [this, k](EtWidget&, int32) { arm(armedClass == k ? nullptr : k); });
        palette.emplace_back(k, b);
        ++i;
    }
    const int32 treeY = 34 + ((i + 1) / 2) * 36 + 8;
    (void)mkLabel(pnlLeft, 10, treeY, kLeftW - 20, 24, "위젯 트리");
    lstTree = chrome(EditorTreeList::create(pnlLeft), 12);
    lstTree->setGeometry(10, treeY + 28, kLeftW - 20, std::max(60, midH - treeY - 38));
    lstTree->setBg(cField);
    lstTree->setRadius(4);
    lstTree->setBorderWidth(1);
    lstTree->setBorderColor(0xFF3A3D46U);
    lstTree->setItemHeight(22);
    lstTree->on(EtEvent::Click, [this](EtWidget& sender, int32 v) {
        if (v >= 0 && v < static_cast<int32>(treePaths.size())) {
            select(treePaths[static_cast<size_t>(v)], static_cast<EditorTreeList&>(sender).extendsClick());
        }
    });

    // center: design canvas
    pnlDesign = EtPanel::create(chromeRoot);
    pnlDesign->setGeometry(kLeftW, kChromeTop, midW, midH);
    pnlDesign->setBg(cDesign);
    designHost = EtPanel::create(pnlDesign);
    designHost->setGeometry(kPad, kPad, 1, 1);
    overlay = DesignOverlay::create(pnlDesign, this);
    overlay->setGeometry(0, 0, midW, midH);
    overlay->setVisible(!testMode);

    // right: inspector
    pnlRight = EtPanel::create(chromeRoot);
    pnlRight->setGeometry(winW - kRightW, kChromeTop, kRightW, midH);
    pnlRight->setBg(cPanel);
    lblHeader = mkLabel(pnlRight, 12, 6, kRightW - 24, 30, "", cText, 15);
    tabInspector = chrome(EtTabBar::create(pnlRight));
    tabInspector->setGeometry(12, 40, kRightW - 24, 32);
    tabInspector->setItems("속성|콜백|리소스");
    tabInspector->setSelected(tab);
    tabInspector->on(EtEvent::Change, [this](EtWidget&, int32 v) { setTab(v); });
    inspClip = EtPanel::create(pnlRight);
    inspClip->setGeometry(0, 80, kRightW, midH - 80);

    // status
    lblStatus = mkLabel(chromeRoot, 0, winH - kStatusH, winW, kStatusH, statusMsg, statusErr ? cError : cDim, 12);
    lblStatus->setBg(cBar);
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
            { "열기", "Ctrl+O", [this] { cmdOpen(); }, enabled("열기") },
            {},
            { "저장", "Ctrl+S", [this] { cmdSave(); }, enabled("저장") },
            { "다른 이름으로 저장", "Ctrl+Shift+S", [this] { cmdSaveAs(); }, enabled("다른 이름") },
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
    if (project != nullptr) {
        EditorMenuBar::Group group{ "프로젝트", {
            { "프로젝트 저장", "Ctrl+S", [this] { cmdSave(); }, enabled("저장") },
            { "프로젝트 테스트", "Ctrl+T", [this] { cmdTest(!testMode); }, {}, [this] { return testMode; } },
            {},
        } };
        for (const EtProjectModule& module : project->modules) {
            const std::string id = module.id;
            const char* kind = module.kind == EtProjectModule::Dialog ? "Dialog" : "Window";
            group.items.emplace_back(id, kind, [this, id] { cmdSwitchModule(id); },
                                     [this] { return !dialogOpen(); }, [this, id] { return activeModule == id; });
        }
        groups.push_back(std::move(group));
    }
    if (menus != nullptr) (void)menus->destroy();
    menus = EditorMenuBar::create(chromeRoot, winW, winH, std::move(groups), [this] { (void)commitFocused(); });
}

EtWidget* EditorView::menuBar() const {
    return menus;
}

bool EditorView::menuIsOpen() const {
    return menus != nullptr && menus->isOpen();
}

void EditorView::resize(int32 w, int32 h) {
    if (w == winW && h == winH) {
        return;
    }
    ExWindow* window = host.window();
    ExWidget* projectFocus = nullptr;
    const bool keepProjectTest = projectTestHost != nullptr;
    if (keepProjectTest) {
        for (ExWidget* p = window->getFocused(); p != nullptr; p = p->getParent()) {
            if (p == projectTestHost) {
                projectFocus = window->getFocused();
                break;
            }
        }
        // Keep the mounted runtime in the same window while rebuilding its chrome.
        window->attachTail(projectTestHost);
    }
    destroyChrome(keepProjectTest);
    winW = w;
    winH = h;
    buildChrome();
    if (keepProjectTest) {
        pnlDesign->attachTail(projectTestHost);
        projectTestHost->setArea(projectTestHost->area); // recompute clipped extents under the new pane
        designHost->setVisible(false);
        if (projectFocus != nullptr) window->giveFocus(projectFocus);
    }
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
        if (testProject == nullptr) rebuildDesign();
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

EtButton* EditorView::toolButton(const std::string& name) const {
    auto it = toolButtons.find(name);
    return (it != toolButtons.end()) ? it->second : nullptr;
}

void EditorView::toggleGrid() {
    gridEnabled = !gridEnabled;
    if (EtButton* b = toolButton("격자/스냅")) b->setBg(gridEnabled ? cAccent : cButton);
    if (overlay != nullptr) overlay->refresh();
    status(gridEnabled ? "격자 표시와 스냅 켬" : "격자 표시와 스냅 끔");
}

void EditorView::setPreviewScale(int32 scale) {
    if (previewScale == scale) return;
    previewScale = scale;
    if (cbPreview != nullptr) {
        const int32 i = scale == 100 ? 0 : (scale == 75 ? 1 : 2);
        if (cbPreview->getSelected() != i) cbPreview->setSelected(i);
    }
    if (projectPreview != nullptr && projectTestHost != nullptr) {
        const EtProjectModule* startup = testProject->module(testProject->startup);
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
    const std::string name = project != nullptr
        ? (project->title.empty() ? baseName(project->path) : project->title) + " [" + activeModule + "] — " + ed.getPath()
        : (ed.getPath().empty() ? std::string("새 문서") : ed.getPath() + (untitled ? " (저장 안 됨)" : ""));
    const std::string t = "extkbldr - " + name + (isDirty() ? " *" : "");
    if (t != lastTitle) {
        lastTitle = t;
        host.setTitle(t);
    }
}

void EditorView::edited() {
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
    EtModel m;
    if (!ed.model(m)) {
        for (const EtDiag& d : m.diags) {
            if (d.level == EtDiag::Error) {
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
    if (!doc.build(m, designHost)) {
        status("화면을 만들 수 없습니다: " + doc.report(), true);
    } else if (doc.screen() != nullptr) {
        // Resize only the live preview root; the XML document keeps its authored dimensions.
        doc.screen()->setGeometry(0, 0, screenW, screenH);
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
    EtWidget* screen = doc.screen();
    if (screen == nullptr) {
        return;
    }
    std::function<void(EtXmlNode*, EtWidget*, UiPath&, int32, int32, const ExRect&, int)> rec =
        [&](EtXmlNode* n, EtWidget* live, UiPath& p, int32 ox, int32 oy, const ExRect& clip, int depth) {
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
            std::vector<EtXmlNode*> ch = ed.children(n);
            ExWidget* lc = (live != nullptr) ? live->getChildHead() : nullptr;
            for (size_t i = 0; i < ch.size(); ++i) {
                while (lc != nullptr && (!ExIsBase<EtWidget>(lc) || ExIsBase<EtComboPopup>(lc))) {
                    lc = lc->getBroNext();
                }
                p.push_back(static_cast<int>(i));
                rec(ch[i], static_cast<EtWidget*>(lc), p, rc.x, rc.y, cl, depth + 1);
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
    ed.walk([&](const UiPath& p, EtXmlNode* n, int depth) {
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

EtWidget* EditorView::rowEditor(const std::string& key) const {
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

    EtXmlNode* n = ed.node(sel);
    if (n == nullptr) {
        sel.clear();
        selectedPaths.assign(1U, sel);
        n = ed.root();
    }
    const EtClass* k = UiEditor::classOf(n);
    const int idx = itemIndex(sel);
    EtWidget* live = (idx >= 0) ? items[static_cast<size_t>(idx)].live : nullptr;
    std::string id = UiEditor::attr(n, "id");
    if (id.empty() && live != nullptr) {
        id = live->getId() + " (자동)";
    }
    lblHeader->setText((selectedPaths.size() > 1U
                            ? std::to_string(selectedPaths.size()) + "개 선택  "
                            : std::string("<") + n->name + ">  ") + id);

    inspRows = EtPanel::create(inspClip);
    inspRows->setEnabled(!testMode);
    int32 y = 4;
    if (tab == 0) {
        std::vector<const EtProp*> all;
        k->collectProps(all);
        std::vector<const EtProp*> order;
        static const char* const kFirst[] = { "id", "x", "y", "w", "h" };
        for (const char* f : kFirst) {
            const EtProp* p = k->findProp(f);
            if (p != nullptr) {
                order.push_back(p);
            }
        }
        for (size_t i = 0; i < k->nprops; ++i) {
            order.push_back(&k->props[i]);
        }
        for (const EtProp* p : all) {
            if (std::find(order.begin(), order.end(), p) == order.end()) {
                order.push_back(p);
            }
        }
        for (const EtProp* p : order) {
            if (selectedPaths.size() > 1U) {
                if (strcmp(p->name, "id") == 0) {
                    continue;
                }
                bool common = true;
                bool mixed = false;
                const std::string first = UiEditor::attr(ed.node(selectedPaths.front()), p->name);
                for (size_t i = 1; i < selectedPaths.size(); ++i) {
                    const EtClass* other = UiEditor::classOf(ed.node(selectedPaths[i]));
                    const EtProp* op = (other != nullptr) ? other->findProp(p->name) : nullptr;
                    if (op == nullptr || op->type != p->type) {
                        common = false;
                        break;
                    }
                    mixed = mixed || UiEditor::attr(ed.node(selectedPaths[i]), p->name) != first;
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
            (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "공통 속성은 여러 위젯에 한 번에 적용됩니다.", 0xFF6A6F78U, 11);
            y += 24;
        }
        y += 6;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "값을 지우거나 × 를 누르면 기본값으로 돌아갑니다.", 0xFF6A6F78U, 11);
        y += 24;
    } else if (tab == 1) {
        bool any = selectedPaths.size() > 1U;
        const bool single = selectedPaths.size() == 1U;
        const EtProjectLink* projectClick = project != nullptr && single
            ? project->link(activeModule, UiEditor::attr(n, "id")) : nullptr;
        if (project != nullptr && single && k->hasEvent(EtEvent::Click)) {
            addProjectLinkRow(inspRows, y, n);
        }
        if (selectedPaths.size() > 1U) {
            (void)mkLabel(inspRows, 12, y, kRightW - 24, 40, "콜백은 한 위젯씩 편집하세요. 트리에서 Shift+클릭으로 단일 선택할 수 있습니다.", 0xFF6A6F78U, 11);
            y += 44;
        }
        for (int e = 0; single && e < static_cast<int>(EtEvent::Max); ++e) {
            if (k->hasEvent(static_cast<EtEvent>(e))) {
                if (static_cast<EtEvent>(e) == EtEvent::Click && projectClick != nullptr) {
                    (void)mkLabel(inspRows, 12, y, kRightW - 24, 26, "onClick은 프로젝트 링크가 사용합니다.", cDim, 12);
                } else {
                    addEventRow(inspRows, y, static_cast<EtEvent>(e), n);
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
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "핸들러 이름을 입력하거나 + 를 누르세요.", 0xFF6A6F78U, 11);
        y += 20;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, project != nullptr
            ? "프로젝트 런타임에서 onModule로 코드 핸들러를 연결합니다."
            : "코드 생성 시 사용자 코드(.cpp)에 함수가 추가됩니다.", 0xFF6A6F78U, 11);
        y += 32;
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 22, "문서의 콜백 함수", cText, 13);
        y += 26;
        const std::vector<std::string> hs = ed.handlerNames();
        if (hs.empty()) {
            (void)mkLabel(inspRows, 20, y, kRightW - 32, 22, "(없음)", cDim, 12);
            y += 24;
        }
        for (const std::string& h : hs) {
            (void)mkLabel(inspRows, 20, y, kRightW - 32, 22, "void " + h + "(EtWidget& sender, int32 value)", cDim, 12);
            y += 24;
        }
        y += 10;
        EtButton* gen = mkButton(inspRows, 12, y, 140, 34, "코드 생성", cAccent);
        gen->on(EtEvent::Click, [this](EtWidget&, int32) { cmdGenerate(); });
        y += 44;
        const std::string where = project != nullptr
            ? etDirName(project->path) + "/" + fileStem(project->path) + "_project.{h,cpp}"
            : (ed.getPath().empty() ? std::string("(먼저 저장하세요)")
                                    : ed.baseDir() + "/" + fileStem(ed.getPath()) + "*.{h,cpp}");
        (void)mkLabel(inspRows, 12, y, kRightW - 24, 20, "위치: " + where, 0xFF6A6F78U, 11);
        y += 24;
    } else {
        EtButton* addFont = mkButton(inspRows, 12, y, 132, 30, "폰트 추가", cAccent, 12);
        addFont->on(EtEvent::Click, [this](EtWidget&, int32) { cmdAddResource(true); });
        EtButton* addImage = mkButton(inspRows, 150, y, 132, 30, "이미지 추가", cButton, 12);
        addImage->on(EtEvent::Click, [this](EtWidget&, int32) { cmdAddResource(false); });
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
                EtButton* makeDefault = mkButton(inspRows, kRightW - 116, y, 48, 22, "기본", cButton, 11);
                makeDefault->on(EtEvent::Click, [this, id = resource.id](EtWidget&, int32) {
                    cmdSetDefaultFont(id);
                });
            }
            EtButton* remove = mkButton(inspRows, kRightW - 62, y, 48, 22, "삭제", cButton, 11);
            remove->on(EtEvent::Click, [this, resource](EtWidget&, int32) {
                cmdRemoveResource(resource.font, resource.id);
            });
            y += 22;
            (void)mkLabel(inspRows, 20, y, kRightW - 32, 20, resource.file, cDim, 10);
            y += 24;
        }
        (void)mkLabel(inspRows, 12, y + 6, kRightW - 24, 36,
                      "리소스 파일 경로는 문서 XML에 저장됩니다. 참조 중인 리소스는 제거할 수 없습니다.",
                      0xFF6A6F78U, 11);
        y += 48;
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

void EditorView::addPropRow(EtWidget* rows, int32 y, const EtProp* p, EtXmlNode* n, EtWidget* live, bool mixed) {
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
    EtWidget* editor = nullptr;
    switch (p->type) {
        case EtType::Boolean: {
            EtSwitch* sw = EtSwitch::create(rows);
            sw->setGeometry(ex, y + 3, 44, 22);
            sw->setChecked(!mixed && liveVal == "true");
            sw->on(EtEvent::Change, [this, name](EtWidget&, int32 v) { (void)applyAttr(name, v ? "true" : "false"); });
            editor = sw;
            break;
        }
        case EtType::Enum: {
            EtComboBox* cb = chrome(EtComboBox::create(rows));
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
            cb->on(EtEvent::Change, [this, name, names](EtWidget&, int32 v) { (void)applyAttr(name, names[v]); });
            editor = cb;
            break;
        }
        case EtType::Font:
        case EtType::Image: {
            EtComboBox* cb = chrome(EtComboBox::create(rows));
            cb->setGeometry(ex, y + 1, ew, 26);
            const std::vector<std::string> ids = ed.resourceIds(p->type == EtType::Font);
            std::string itemsText = (p->type == EtType::Font) ? "(기본 폰트)" : "(없음)";
            int32 selIdx = mixed ? -1 : 0;
            const std::string cur = mixed ? std::string() : UiEditor::attr(n, name);
            for (size_t i = 0; i < ids.size(); ++i) {
                itemsText += "|" + ids[i];
                if (ids[i] == cur) {
                    selIdx = static_cast<int32>(i) + 1;
                }
            }
            cb->setItems(itemsText);
            cb->setSelected(selIdx);
            cb->setMaxVisible(8);
            cb->on(EtEvent::Change, [this, name, ids](EtWidget&, int32 v) {
                (void)applyAttr(name, (v <= 0) ? std::string() : ids[static_cast<size_t>(v - 1)]);
            });
            editor = cb;
            break;
        }
        case EtType::Flags: {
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
                EtButton* chip = mkButton(rows, ex + static_cast<int32>(i) * (chipW + gap), y + 1,
                                          chipW, 26, flag, checked ? cAccent : cButton, 10);
                if (!checked && (any & bit) != 0U) {
                    chip->setBorderWidth(1);
                    chip->setBorderColor(cSet);
                }
                chip->on(EtEvent::Click, [this, p, name, flag, bit](EtWidget&, int32) {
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
            f->setValue(mixed ? std::string() : UiEditor::attr(n, name));
            std::string ph = (p->defval != nullptr && *p->defval != '\0') ? p->defval : liveVal;
            if (mixed) {
                ph = "— 여러 값 —";
            }
            if (name == "id" && !set && live != nullptr) {
                ph = live->getId() + " (자동)";
            }
            f->setPlaceholder(ph);
            f->setSwatch(p->type == EtType::Color);
            f->key = name;
            f->onCommit = [this, name](const std::string& v) { return applyAttr(name, v); };
            fields.emplace_back(name, f);
            editor = f;
            break;
        }
    }
    editors[name] = editor;
    if (set && !fixed) {
        EtButton* rb = mkButton(rows, kRightW - 34, y + 2, 24, 24, "×", cButton, 14);
        rb->on(EtEvent::Click, [this, name](EtWidget&, int32) { (void)applyAttr(name, std::string()); });
    }
}

void EditorView::addEventRow(EtWidget* rows, int32 y, EtEvent ev, EtXmlNode* n) {
    const std::string attrName = etEventAttr(ev);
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
        EtButton* add = mkButton(rows, kRightW - 34, y + 2, 24, 24, "+", cAccent, 15);
        const UiPath p = sel;
        add->on(EtEvent::Click, [this, attrName, ev, p](EtWidget&, int32) {
            const std::string h = ed.suggestHandler(p, ev);
            if (applyAttr(attrName, h)) {
                status("콜백 추가: " + attrName + " → " + h + "()  (코드 생성 시 함수가 만들어집니다)");
            }
        });
        editors[attrName + "+"] = add;
    } else {
        EtButton* rb = mkButton(rows, kRightW - 34, y + 2, 24, 24, "×", cButton, 14);
        rb->on(EtEvent::Click, [this, attrName](EtWidget&, int32) { (void)applyAttr(attrName, std::string()); });
    }
}

void EditorView::addProjectLinkRow(EtWidget* rows, int32& y, const EtXmlNode* n) {
    const std::string widget = UiEditor::attr(n, "id");
    if (widget.empty() || !UiEditor::attr(n, "onClick").empty()) {
        const char* help = widget.empty() ? "프로젝트 링크를 쓰려면 위젯의 id를 지정하세요."
                                         : "프로젝트 링크를 쓰려면 onClick 코드 핸들러를 지우세요.";
        (void)mkLabel(rows, 12, y, kRightW - 24, 26, help, cDim, 12);
        y += kRowH;
        return;
    }
    const EtProjectModule* source = project->module(activeModule);
    const EtProjectLink* link = project->link(activeModule, widget);
    const bool isDialog = source->kind == EtProjectModule::Dialog;
    std::string items = "(없음)";
    std::vector<std::string> targets;
    int32 selected = 0;
    if (isDialog) {
        items += "|대화상자 닫기";
        if (link != nullptr && link->action == EtProjectLink::Close) selected = 1;
    } else {
        for (const EtProjectModule& module : project->modules) {
            if (module.kind != EtProjectModule::Dialog) continue;
            targets.push_back(module.id);
            items += "|" + module.id + " 열기";
            if (link != nullptr && link->target == module.id) selected = static_cast<int32>(targets.size());
        }
    }
    (void)mkLabel(rows, 12, y, 104, 26, "프로젝트 링크", cText, 12);
    EtComboBox* pick = chrome(EtComboBox::create(rows));
    pick->setGeometry(116, y + 1, kRightW - 128, 26);
    pick->setItems(items);
    pick->setSelected(selected);
    pick->setMaxVisible(8);
    pick->on(EtEvent::Change, [this, widget, module = activeModule, isDialog, targets](EtWidget&, int32 i) {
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
    EtProject validated;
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
    ed.walk([&](const UiPath& p, EtXmlNode* n, int) {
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

void EditorView::arm(const EtClass* k) {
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
    EtXmlNode* n = ed.node(p);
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
        if (!contains(it.clip, x, y) ||
            (mode != HitMode::Widget && (it.klass == nullptr || !it.klass->container))) {
            continue;
        }
        if (mode == HitMode::DropParent) {
            if (it.live == nullptr || !it.live->isVisible()) continue;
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

int EditorView::handleAt(int32 x, int32 y) const {
    if (sel.empty() || previewScale != 100) {
        return -1;
    }
    if (selectedPaths.empty()) {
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

void EditorView::canvasPress(int32 x, int32 y, bool extend) {
    if (testMode) return;
    (void)commitFocused();
    pressPt = ExPoint(x, y);
    moved = false;
    drag = DragNone;
    if (armedClass != nullptr) {
        if (previewScale != 100) {
            status("배치하려면 미리보기를 100%로 전환하세요.");
            return;
        }
        drag = DragCreate;
        const int32 sx = snap(std::max(0, std::min(screenW, x)), gridEnabled);
        const int32 sy = snap(std::max(0, std::min(screenH, y)), gridEnabled);
        rubber = ExRect(sx, sy, 0, 0);
        pressPt = ExPoint(sx, sy);
        needOverlay = true;
        return;
    }
    const int h = handleAt(x, y);
    if (h >= 0) {
        drag = DragResize;
        handle = h;
        origLocal = dragLocal = selectionRect();
        dragRects.clear();
        for (const UiPath& p : selectedPaths) {
            dragRects.push_back(localRect(p));
        }
        return;
    }
    const int idx = hitTest(x, y, HitMode::Widget);
    const UiPath p = (idx >= 0) ? items[static_cast<size_t>(idx)].path : UiPath();
    if (extend) {
        const bool wasSelected = isSelected(p);
        select(p, true);
        if (wasSelected && !isSelected(p)) {
            needOverlay = true;
            return;
        }
    } else if (!isSelected(p)) {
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
        drag = DragMove;
        origLocal = dragLocal = selectionRect();
        dragRects.clear();
        for (const UiPath& selected : selectedPaths) {
            dragRects.push_back(localRect(selected));
        }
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
    const DragMode mode = drag;
    drag = DragNone;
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
        const EtClass* k = armedClass;
        ExRect r = rubber;
        if (r.w < 6 && r.h < 6) {
            int32 w = 0, h = 0;
            UiEditor::defaultSize(k, w, h);
            r = ExRect(pressPt.x, pressPt.y, w, h);
        }
        const int ci = hitTest(pressPt.x, pressPt.y, HitMode::Container);
        const UiPath parent = (ci >= 0) ? items[static_cast<size_t>(ci)].path : UiPath();
        const ExRect po = (ci >= 0) ? items[static_cast<size_t>(ci)].rc : ExRect(0, 0, 0, 0);
        UiPath created;
        if (ed.addWidget(parent, k, r.x - po.x, r.y - po.y, r.w, r.h, created, err)) {
            arm(nullptr);
            select(created);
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
    if (gridEnabled) {
        source(c, 0x1CFFFFFFU);
        cr_set_line_width(c, 1.);
        cr_new_path(c);
        for (int32 x = 16; x < screenW; x += 16) {
            cr_move_to(c, ox + x + .5, oy);
            cr_line_to(c, ox + x + .5, oy + screenH);
        }
        for (int32 y = 16; y < screenH; y += 16) {
            cr_move_to(c, ox, oy + y + .5);
            cr_line_to(c, ox + screenW, oy + y + .5);
        }
        cr_stroke(c);
    }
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
             ExCairo::Rect(ox, oy + screenH + 2., 200., 18.), EtAlignLeft, EtAlignTop, 0xFF6A6F78U);

    // Multi-selection outlines and one shared resize frame.
    const bool rootSelected = selectedPaths.size() == 1U && selectedPaths.front().empty();
    const bool draggingSelection = (drag == DragMove || drag == DragResize) && moved;
    if (!selectedPaths.empty()) {
        for (size_t i = 0; i < selectedPaths.size(); ++i) {
            const int idx = itemIndex(selectedPaths[i]);
            if (idx < 0) {
                continue;
            }
            ExRect member = items[static_cast<size_t>(idx)].rc;
            if (draggingSelection && i < previewRects.size()) {
                const ExRect po = parentOrigin(selectedPaths[i]);
                const ExRect& local = previewRects[i];
                member = ExRect(po.x + local.x, po.y + local.y, local.w, local.h);
            }
            source(c, selectedPaths[i] == sel ? cAccent : 0xFF8AB4FFU);
            cr_set_line_width(c, 1.5);
            cr_new_path(c);
            cr_rectangle(c, ox + member.x - .5, oy + member.y - .5, member.w + 1., member.h + 1.);
            cr_stroke(c);

            if (!selectedPaths[i].empty()) {
                const EtProp* anchor = EtWidget::klass.findProp("anchor");
                const uint32 anchors = nodeFlags(ed.node(selectedPaths[i]), *anchor);
                UiPath parentPath(selectedPaths[i].begin(), selectedPaths[i].end() - 1);
                const int parentIdx = itemIndex(parentPath);
                if (parentIdx >= 0) {
                    const ExRect parent = items[static_cast<size_t>(parentIdx)].rc;
                    source(c, 0xD050E3C2U);
                    cr_set_line_width(c, 1.);
                    cr_new_path(c);
                    if ((anchors & EtAnchorLeft) != 0U) {
                        cr_move_to(c, ox + parent.x, oy + member.y + member.h / 2.);
                        cr_line_to(c, ox + member.x, oy + member.y + member.h / 2.);
                    }
                    if ((anchors & EtAnchorRight) != 0U) {
                        cr_move_to(c, ox + member.x + member.w, oy + member.y + member.h / 2.);
                        cr_line_to(c, ox + parent.x + parent.w, oy + member.y + member.h / 2.);
                    }
                    if ((anchors & EtAnchorTop) != 0U) {
                        cr_move_to(c, ox + member.x + member.w / 2., oy + parent.y);
                        cr_line_to(c, ox + member.x + member.w / 2., oy + member.y);
                    }
                    if ((anchors & EtAnchorBottom) != 0U) {
                        cr_move_to(c, ox + member.x + member.w / 2., oy + member.y + member.h);
                        cr_line_to(c, ox + member.x + member.w / 2., oy + parent.y + parent.h);
                    }
                    cr_stroke(c);
                }
            }
        }
        const ExRect po = parentOrigin(sel);
        ExRect localBounds = selectionRect();
        if (draggingSelection) {
            localBounds = dragLocal;
        }
        const ExRect r(po.x + localBounds.x, po.y + localBounds.y, localBounds.w, localBounds.h);
        source(c, cAccent);
        cr_set_line_width(c, rootSelected ? 2. : 1.5);
        cr_new_path(c);
        cr_rectangle(c, ox + r.x - .5, oy + r.y - .5, r.w + 1., r.h + 1.);
        cr_stroke(c);
        if (!rootSelected && previewScale == 100) {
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
            if (draggingSelection) {
                const std::string tip = std::to_string(dragLocal.x) + ", " + std::to_string(dragLocal.y) + "  " +
                                        std::to_string(dragLocal.w) + "×" + std::to_string(dragLocal.h);
                const ExCairo::Rect tr(ox + r.x, oy + r.y - 22., 150., 18.);
                overlay->fill(c, tr, 3., 0xE0000000U);
                overlay->textAt(cr, tip, ExCairo::Rect(tr.x + 6., tr.y, tr.w - 12., tr.h), EtAlignLeft, EtAlignMiddle, cText);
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
                     ExCairo::Rect(rr.x, rr.y - 20., 200., 18.), EtAlignLeft, EtAlignMiddle, cText);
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
    for (ExWidget* w = focus; w != nullptr && ExIsBase<EtWidget>(w); w = w->getParent()) {
        ax += static_cast<EtWidget*>(w)->getX();
        ay += static_cast<EtWidget*>(w)->getY();
    }
    if (!contains(ExRect(ax, ay, focus->getW(), focus->getH()), x, y)) {
        (void)commitFocused();
    }
}

bool EditorView::key(const EtKey& k) {
    if (menus != nullptr && menus->key(k)) return true;
    const bool ctrl = (k.mods & EtModCtrl) != 0U;
    const bool shift = (k.mods & EtModShift) != 0U;
    if (focus != nullptr) {
        EdField* f = focus;
        if (ctrl && k.code == EtKeyCode::Char) {
            if (k.ch == 's') {
                if (commitFocused()) shift ? cmdSaveAs() : cmdSave();
            } else if (k.ch == 'g') {
                if (commitFocused()) cmdGenerate();
            } else if (k.ch == 't') {
                cmdTest(!testMode);
            } else if (k.ch == 'z') {
                f->revert();
            }
            return true;
        }
        switch (k.code) {
            case EtKeyCode::Char: f->insert(k.text); break;
            case EtKeyCode::BackSpace: f->backspace(); break;
            case EtKeyCode::Delete: f->erase(); break;
            case EtKeyCode::Left: f->moveCaret(-1); break;
            case EtKeyCode::Right: f->moveCaret(1); break;
            case EtKeyCode::Home: f->home(); break;
            case EtKeyCode::End: f->end(); break;
            case EtKeyCode::Return: (void)commitFocused(); break;
            case EtKeyCode::Escape: revertFocused(); break;
            case EtKeyCode::Tab:
            case EtKeyCode::Down:
            case EtKeyCode::Up: {
                const int dir = (k.code == EtKeyCode::Up || shift) ? -1 : 1;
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
    if (ctrl && k.code == EtKeyCode::Char) {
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
            case 's': shift ? cmdSaveAs() : cmdSave(); return true;
            case 'd': cmdDuplicate(); return true;
            case 'g': cmdGenerate(); return true;
            case 'o': cmdOpen(); return true;
            case 'n': cmdNew(); return true;
            case 't': cmdTest(!testMode); return true;
            default: return false;
        }
    }
    const int32 step = shift ? 10 : 1;
    switch (k.code) {
        case EtKeyCode::Delete:
        case EtKeyCode::BackSpace:
            cmdDelete();
            return true;
        case EtKeyCode::Escape:
            if (projectPreview != nullptr) {
                projectPreview->closeDialog();
                ensureChromeFont();
            } else if (armedClass != nullptr) {
                arm(nullptr);
            } else if (!sel.empty()) {
                select(UiPath(sel.begin(), sel.end() - 1));
            }
            return true;
        case EtKeyCode::PageUp: cmdRaise(1); return true;
        case EtKeyCode::PageDown: cmdRaise(-1); return true;
        case EtKeyCode::Left:
        case EtKeyCode::Right:
        case EtKeyCode::Up:
        case EtKeyCode::Down: {
            if (sel.empty() || testMode) {
                return true;
            }
            std::vector<UiGeometry> changes;
            for (const UiPath& p : selectedPaths) {
                ExRect r = localRect(p);
                if (k.code == EtKeyCode::Left) r.x -= step;
                if (k.code == EtKeyCode::Right) r.x += step;
                if (k.code == EtKeyCode::Up) r.y -= step;
                if (k.code == EtKeyCode::Down) r.y += step;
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
        case EtKeyCode::Tab: {
            if (!testMode && !fields.empty()) {
                focusField(fields.front().second);
            }
            return true;
        }
        default:
            return false;
    }
}

bool EditorView::button(int b, int32 x, int32 y) {
    if (menuIsOpen()) {
        if (b == 2 || b == 3) menus->dismiss();
        return true;
    }
    if (b != 4 && b != 5) {
        return false;
    }
    const int32 delta = (b == 4) ? -60 : 60;
    if (x >= winW - kRightW && y >= kChromeTop + 80) {
        inspScroll += delta;
        layoutInspector();
        return true;
    }
    if (x < kLeftW && lstTree != nullptr && y >= kChromeTop + lstTree->getY()) {
        lstTree->scrollTo(lstTree->getScroll() + delta / 2);
        return true;
    }
    return false;
}

bool EditorView::closeRequest() {
    if (menus != nullptr) menus->dismiss();
    (void)commitFocused();
    if (isDirty() && confirmPending != "close") {
        confirmPending = "close";
        status("저장하지 않은 변경 사항이 있습니다. 한 번 더 닫으면 저장하지 않고 종료합니다.", true);
        return false;
    }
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

void EditorView::setProject(std::unique_ptr<EtProject> loaded, const std::string& module) {
    project = std::move(loaded);
    activeModule = project != nullptr ? module : std::string();
    savedManifest.clear();
    manifestOnDisk.clear();
    moduleOnDisk.clear();
    if (project != nullptr) {
        savedManifest = project->toXml();
        (void)readTextFile(project->path, manifestOnDisk);
        const EtProjectModule* current = project->module(activeModule);
        moduleOnDisk = current->xml;
    }
    if (chromeRoot != nullptr) buildMenuBar();
}

bool EditorView::snapshotProject(EtProject& out, std::string& err) const {
    const EtProjectModule* current = project->module(activeModule);
    return EtProject::parse(project->toXml(), project->path, out, err,
        [this, current](const std::string& file, std::string& xml) {
            if (file == current->file) {
                xml = ed.toXml();
                return true;
            }
            for (const EtProjectModule& module : project->modules) {
                if (module.file == file) return readTextFile(module.path, xml);
            }
            return false;
        });
}

bool EditorView::saveProject() {
    if (!commitFocused()) return false;
    std::string raw;
    if (!readTextFile(project->path, raw) || raw != manifestOnDisk) {
        status("프로젝트 파일이 디스크에서 바뀌었습니다. 다시 열어 변경 내용을 확인하세요.", true);
        return false;
    }
    if (!readTextFile(ed.getPath(), raw) || raw != moduleOnDisk) {
        status("현재 모듈 파일이 디스크에서 바뀌었습니다. 다시 열어 변경 내용을 확인하세요.", true);
        return false;
    }
    EtProject validated;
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
        (void)readTextFile(project->path, manifestOnDisk);
    }
    fldPath->setValue(ed.getPath());
    confirmPending.clear();
    needPanels = true;
    status("프로젝트 저장: " + activeModule + " — " + project->path);
    return true;
}

void EditorView::cmdSwitchModule(const std::string& id) {
    if (project == nullptr || id == activeModule || dialogOpen() || !commitFocused()) return;
    const std::string next = id;
    if (!confirmDiscard(("module:" + next).c_str())) return;
    std::string err;
    auto fresh = std::make_unique<EtProject>();
    if (!EtProject::load(project->path, *fresh, err)) {
        status("프로젝트를 다시 읽을 수 없습니다: " + err, true);
        return;
    }
    const EtProjectModule* module = fresh->module(next);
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
    fldPath->setValue(ed.getPath());
    select(UiPath());
    arm(nullptr);
    edited();
    status("프로젝트 모듈: " + activeModule);
}

std::string EditorView::untitledPath(const std::string& dir) {
    std::string d = dir.empty() ? std::string(".") : dir;
    if (d == ".") {
        d = etCurrentDir();
    }
    for (int i = 1;; ++i) {
        const std::string f = d + "/untitled" + (i == 1 ? std::string() : std::to_string(i)) + ".xml";
        if (!fileExists(f)) {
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
    fldPath->setValue(ed.getPath());
    select(UiPath());
    selectedPaths.assign(1U, sel);
    edited();
    status("새 문서: 저장을 누르면 파일 이름을 정합니다.");
}

bool EditorView::openFile(const std::string& file) {
    std::unique_ptr<EtProject> loaded;
    std::string moduleId, path = file;
    std::string err;
    if (isProjectFile(file)) {
        loaded = std::make_unique<EtProject>();
        if (!EtProject::load(file, *loaded, err)) {
            status("프로젝트를 열 수 없습니다: " + err, true);
            return false;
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
    fldPath->setValue(ed.getPath());
    select(UiPath());
    selectedPaths.assign(1U, sel);
    edited();
    status(project != nullptr ? "프로젝트를 열었습니다: " + file + " [" + activeModule + "]" : "열었습니다: " + file);
    return true;
}

bool EditorView::saveFile(const std::string& file) {
    if (project != nullptr) return saveProject();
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
    if (!commitFocused() || !confirmDiscard("open")) {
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
    if (dialogOpen()) {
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
    if (etBaseName(file).find('.') == std::string::npos) {
        file += ".xml";
    }
    if (saveFile(file) && after) {
        cmdGenerate();
    }
}

void EditorView::cmdUndo() {
    if (testMode) return;
    if (!ed.undo()) {
        status("되돌릴 작업이 없습니다");
        return;
    }
    if (project != nullptr) {
        EtProject validated;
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
    if (testMode) return;
    if (!ed.redo()) {
        status("다시 실행할 작업이 없습니다");
        return;
    }
    if (project != nullptr) {
        EtProject validated;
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
        ed.walk([this, &linked](const UiPath& p, EtXmlNode* n, int) {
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
        << "CXXFLAGS += -std=c++17 -Wall -O0 -g -DCONF_X11 -I$(EXTK)/libextk -I$(EXTK)/libex2 -I/usr/include/X11\n"
        << "LIBS = $(EXTK)/out/libextk$(CONF)$(MACH).a $(EXTK)/out/libex2$(CONF)$(MACH).a \\\n"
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
    if (dialogOpen() || !commitFocused()) {
        return;
    }
    if (project != nullptr) {
        if (!saveProject()) return;
        EtProject validated;
        EtCodegenResult result;
        EtCodegenOptions options;
        options.outDir = etDirName(project->path);
        options.mainFile = true;
        std::string err;
        if (!snapshotProject(validated, err) || !generateProject(validated, options, result, err)) {
            status("프로젝트 코드 생성 실패: " + err, true);
            return;
        }
        std::vector<std::string> files;
        for (const auto& path : result.written) files.push_back(baseName(path));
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
    if (untitled || ed.isModified() || ed.getPath() != fldPath->getText()) {
        if (!saveFile(fldPath->getText())) {
            return;
        }
    }
    EtCodegenOptions opt;
    opt.outDir = ed.baseDir();
    opt.mainFile = true;
    EtCodegenResult res;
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

bool EditorView::projectBuildBusy() const {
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
        brief += "  |  로그 " + baseName(etDirName(log)) + "/" + baseName(log);
    }
    status(brief, failed);
    if (menus != nullptr && menus->isOpen()) (void)menus->damage();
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
        projectBuildTimer.init(exWatchMain, this, &EditorView::pollProjectBuild);
        projectBuildTimer.start(100U, 100U);
    }
}

bool EditorView::buildProjectTest(std::string& err) {
    const EtProjectModule* startup = testProject->module(testProject->startup);
    const int32 w = std::max(1, (startup->model.root->intProp("w", 0) * previewScale + 50) / 100);
    const int32 h = std::max(1, (startup->model.root->intProp("h", 0) * previewScale + 50) / 100);
    projectTestHost = EtPanel::create(pnlDesign);
    projectTestHost->setGeometry(kPad, kPad, w, h);
    projectPreview = std::make_unique<EtProjectView>();
    projectPreview->onModule = [this](const std::string& module, EtDoc& previewDoc) {
        ensureChromeFont();
        for (const std::string& handler : previewDoc.handlerNames()) {
            previewDoc.bind(handler, [this, module, handler](EtWidget& widget, int32 value) {
                status("[프로젝트 테스트] " + module + "." + widget.getId() + " → " + handler
                       + "()  value=" + std::to_string(value));
            });
        }
    };
    projectPreview->onLink = [this](const EtProjectLink& link) {
        ensureChromeFont();
        status("[프로젝트 테스트] " + link.module + "." + link.widget +
               (link.action == EtProjectLink::Open ? " → " + link.target + " 열기" : " → 대화상자 닫기"));
    };
    projectPreview->onError = [this](const std::string& message) {
        ensureChromeFont();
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
    if (on == testMode) {
        return;
    }
    if (!commitFocused()) return;
    if (on && project != nullptr) {
        auto validated = std::make_unique<EtProject>();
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
        if (projectPreview == nullptr) EtWidget::globalHook = [this](EtWidget& w, EtEvent ev, int32 v) {
            const EtWidget* screen = doc.screen();
            const ExWidget* part = &w;
            while (part != nullptr && part != screen) part = part->getParent();
            if (part == nullptr) return;
            const std::string& h = w.getHandlerName(ev);
            status("[테스트] " + w.getId() + "." + etEventAttr(ev) + " value=" + std::to_string(v) + " → " +
                   (h.empty() ? std::string("(핸들러 없음)") : h + "()"));
        };
        overlay->setVisible(false);
        btnTest->setText("편집으로");
        btnTest->setBg(0xFFB0602AU);
        status(project != nullptr
            ? "프로젝트 테스트: " + testProject->startup + "에서 시작합니다. Ctrl+T로 편집으로 돌아갑니다."
            : "테스트 모드: 위젯을 직접 눌러 보세요. 이벤트와 호출될 핸들러가 여기 표시됩니다.");
    } else {
        EtWidget::globalHook = nullptr;
        clearProjectTestWidgets();
        testProject.reset();
        overlay->setVisible(true);
        btnTest->setText("테스트");
        btnTest->setBg(cButton);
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
    if (!fileDlg.start(false, ed.baseDir(), [this, font](bool chosen, const std::string& file) {
            if (!chosen) {
                status("리소스 추가를 취소했습니다");
                return;
            }
            std::string base = fileStem(baseName(file));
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
    UiEditor ed;
    std::unique_ptr<EtProject> project;
    std::string err;
    if (!file.empty()) {
        if (fileExists(file)) {
            std::string path = file;
            if (isProjectFile(file)) {
                project = std::make_unique<EtProject>();
                if (!EtProject::load(file, *project, err)) {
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
    BuilderHost host;
    if (!host.open("extkbldr", w, h, snapshot ? EtHost::Headless : EtHost::Resizable)) {
        if (!snapshot) {
            fprintf(stderr, "edit: no display. Use --snapshot out.png to render the editor to a file.\n");
        }
        host.close();
        return EXIT_FAILURE;
    }
    int rc = EXIT_SUCCESS;
    {
        EditorView view(ed, host, std::move(project));
        if (!file.empty() && !fileExists(file)) {
            view.pathField()->setValue(file);
        }
        view.frame();
        if (!opt.selectId.empty() && !view.selectById(opt.selectId)) {
            fprintf(stderr, "edit: no widget with id '%s'\n", opt.selectId.c_str());
        }
        view.setTab(opt.tab);
        if (!opt.arm.empty()) {
            view.arm(EtRegistry::find(opt.arm.c_str()));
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
            host.onKey = [&view](const EtKey& k) { return view.key(k); };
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
