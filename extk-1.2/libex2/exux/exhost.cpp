/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// ExHost: the platform independent part. The backend (window system) is in
// exhost_x11.cpp, exhost_w32.cpp or exhost_none.cpp; exactly one of them is compiled.

#include "exhost_p.h"
#include "exiconv.h"
#include "explat.h"
#include "exdialog.h"
#include "extextfield.h"
#include "extexteditor.h"

#include <clocale>
#include <cstdio>
#include <cstdlib>

namespace {

ExWatch gHostWatch("UiHost");

} // namespace

void ExHost::init(ExWatch* watch, int argc, char* argv[]) {
#ifdef WIN32
    (void)argc;
    (void)argv;
    // ExApp retains the UTF-8 command line through shutdown.
    static std::string command;
    if (!exWideToUtf8(GetCommandLineW(), command)) command.clear();
    ExApp::init(watch, GetModuleHandleW(nullptr), nullptr, command.data(), SW_SHOWNORMAL);
#else
    ExApp::init(watch, argc, argv);
#endif
}

ExHost::ExHost(int argc, char* argv[])
    : ownsApp(true), finished(false), flags(0U), backdrop(0xFF101010U), exitCode(0), win(nullptr), plat(nullptr) {
    (void)setlocale(LC_ALL, "");
    exConsoleUtf8();
    dprint_verbose = 0;
    ExHost::init(&gHostWatch, argc, argv);
    if (!gHostWatch.init(16UL, 0UL)) {
        std::fprintf(stderr, "ExHost: cannot initialize the main event loop\n");
        (void)finish(EXIT_FAILURE);
    }
}

ExHost::ExHost()
    : ownsApp(false), finished(false), flags(0U), backdrop(0xFF101010U), exitCode(0), win(nullptr), plat(nullptr) {
}

ExHost::~ExHost() {
    if (ownsApp && !finished) {
        (void)finish(EXIT_FAILURE); // returning from main() without run(): shut down cleanly
    }
    close();
}

ExWindow* ExHost::window() const noexcept {
    return win;
}

bool ExHost::hasDisplay() const noexcept {
    return plat != nullptr;
}

std::string ExHost::displayName() const {
    return hasDisplay() ? platDisplayName() : std::string();
}

void ExHost::setTitle(const std::string& title) {
    if (win != nullptr && hasDisplay()) {
        (void)win->setTitle(title);
    }
}

void ExHost::setBackdrop(uint32 argb) {
    if (backdrop == argb) return;
    backdrop = argb;
    if (win) (void)win->damage();
}

bool ExHost::open(const std::string& title, int32 w, int32 h, uint32 fl) {
    if (win != nullptr || w <= 0 || h <= 0 || !exValidUtf8(title) || title.find('\0') != std::string::npos) {
        return false;
    }
    flags = fl;
    exitCode = EXIT_SUCCESS;
    inputMethod.target = [this]() { return textTarget ? textTarget() : nullptr; };
    win = new ExHostWindow(this);
    if (!win->initCanvas(title.c_str(), w, h) ||
        ((flags & Headless) == 0U && !platOpen())) {
        close();
        return false;
    }
    return true;
}

bool ExHost::resizeTo(int32 w, int32 h) {
    if (!win || w <= 0 || h <= 0) return false;
    if (w == win->width() && h == win->height()) return true;
    if (!win->resizeCanvas(w, h)) return false;
    ExHostSize size{w, h};
    (void)onResize.invoke(this, &size); // nothing follows that touches the host
    return true;
}

bool ExHost::resizeHeadless(int32 w, int32 h) {
    return (flags & Headless) && resizeTo(w, h);
}

bool ExHost::renderPng(const std::string& path) {
    if (!win || !(flags & Headless) || path.empty() || path.find('\0') != std::string::npos ||
        !exValidUtf8(path)) return false;
    if (win->render() != 0U) return false;
    // A smaller viewport can reuse the larger backing store and its stride.
    const auto& fbo = win->canvas->fbo;
    ExImage viewport;
    return viewport.init(win->area.w, win->area.h, Ex_IMAGE_DIRECT_8888,
                         {fbo.bits, fbo.getBitsSize(), fbo.bpl}) && viewport.savePng(path.c_str());
}

bool ExHost::dispatchButton(ExHostButton& event) {
    if (onButton.linked()) return onButton.invoke(this, &event);
    if (!win || closing || (event.button != 4 && event.button != 5)) return true;
    auto* widget = win->getSelectable(ExPoint(event.x, event.y));
    auto* modal = ExDialog::active(*win);
    ExWidget& scope = modal ? static_cast<ExWidget&>(*modal) : *win;
    if (ExFocusScope::available(scope, widget, Ex_Selectable) && ExIsBase<ExTextEditor>(widget))
        static_cast<ExTextEditor*>(widget)->scroll(event.button == 4 ? -3 : 3);
    return true;
}

bool ExHost::dispatchKey(const ExKey& key) {
    if (!win || closing) return false;
    const auto alive = win->lifetime();
    ExHostKey offer{key, false};
    if (!onKey.invoke(this, &offer) || offer.consumed) return true; // destroyed or consumed
    if (alive.expired()) return false;
    if (key.code == ExKeyCode::Char && !key.text.empty() && textTarget) {
        auto* const target = textTarget();
        if (alive.expired()) return false;
        if (target) return target->textInput({ExTextInput::Commit, key.text});
    }
    return dispatchKeyTo(*win, key);
}

bool ExHost::dispatchTextInput(const ExTextInput& input) {
    if (!win || closing) return false;
    if (textTarget) {
        const auto alive = win->lifetime();
        auto* const target = textTarget();
        if (alive.expired()) return false;
        if (target) return target->textInput(input);
    }
    return dispatchTextInputTo(*win, input);
}

bool ExHost::dispatchTextInputTo(ExWidget& boundary, const ExTextInput& input) {
    auto* target = ExTextInputTarget::focused(boundary);
    return target && target->textInput(input);
}

bool ExHost::dispatchKeyTo(ExWidget& boundary, const ExKey& key) {
    auto* win = boundary.getWindow();
    if (!win) return false;
    ExDialog* dialog = ExDialog::active(*win);
    ExWidget& root = dialog ? static_cast<ExWidget&>(*dialog) : boundary;
    ExFocusScope scope(root);
    auto* widget = win->getFocused();
    if (ExFocusScope::available(root, widget, Ex_Selectable | Ex_FocusRender)) {
        if (ExIsBase<ExTextEditor>(widget)) {
            auto* editor = static_cast<ExTextEditor*>(widget);
            if (editor->acceptsHostInput() && editor->key(key)) return true;
        } else if (key.code == ExKeyCode::Char && !key.text.empty()) {
            if (dispatchTextInputTo(root, {ExTextInput::Commit, key.text})) return true;
        } else if (key.code == ExKeyCode::Char && key.mods == ExModCtrl && ExIsBase<ExTextField>(widget)) {
            auto* field = static_cast<ExTextField*>(widget);
            if (field->acceptsHostInput()) {
                if (key.ch == U'a') { field->selectAll(); return true; }
                return field->clipboard(key.ch);
            }
        }
    }
    if (key.mods & (ExModCtrl | ExModAlt)) return false;
    uint32 vk;
    switch (key.code) {
        case ExKeyCode::Left: vk = VK_LEFT; break;
        case ExKeyCode::Right: vk = VK_RIGHT; break;
        case ExKeyCode::Up: vk = VK_UP; break;
        case ExKeyCode::Down: vk = VK_DOWN; break;
        case ExKeyCode::Home: vk = VK_HOME; break;
        case ExKeyCode::End: vk = VK_END; break;
        case ExKeyCode::PageUp: vk = VK_PRIOR; break;
        case ExKeyCode::PageDown: vk = VK_NEXT; break;
        case ExKeyCode::BackSpace: vk = VK_BACK; break;
        case ExKeyCode::Delete: vk = VK_DELETE; break;
        case ExKeyCode::Return: vk = VK_RETURN; break;
        case ExKeyCode::Escape: vk = VK_ESCAPE; break;
        case ExKeyCode::Tab: vk = VK_TAB; break;
        case ExKeyCode::Char:
            if (key.ch != U' ' && key.text != " ") return false;
            vk = VK_SPACE;
            break;
        default: return false;
    }
    ExMsg message(win->getHwnd(), WM_KEYDOWN, vk);
    const bool shift = (key.mods & ExModShift) != 0U;
    if (shift) message.flag |= Ex_PtrModShift;
    if (scope.dispatchKey(message)) return true;
    if (dialog) return (dialog->onKeyDown(message, shift) & Ex_Break) != 0U;
    if (vk == VK_TAB) return scope.move(shift ? -1 : 1) != nullptr;
    return (vk == VK_RETURN || vk == VK_SPACE) && scope.activate(message);
}

void ExHost::quit(int rc) {
    exitCode = rc;
    ExQuitMainLoop();
    if (exWatchMain && exWatchDisp == exWatchMain) {
        (void)exWatchMain->setHalt();
    }
}

int ExHost::runGui(std::function<int()> entry) {
    if (!entry) return EXIT_FAILURE;
    ExWatch gui("GuiHost");
    return ExApp::runGui(gui, [](void* data) -> int32 {
        struct ClearResources {
            ~ClearResources() { ExRes::get().clear(); }
        } cleanup;
        return (*static_cast<std::function<int()>*>(data))();
    }, &entry);
}

int ExHost::mainLoop() {
    ExWatch* const watch = exWatchDisp;
    if (watch && watch->isOwner()) return ExMainLoop();
    if (watch == nullptr || !watch->enter()) {
        std::fprintf(stderr, "ExHost: cannot lock the GUI event loop\n");
        return EXIT_FAILURE;
    }
    struct Unlock {
        ExWatch* watch;
        ~Unlock() { (void)watch->leave(); }
    } unlock{watch};
    return ExMainLoop();
}

int ExHost::run() {
    const int rc = win != nullptr && hasDisplay() ? mainLoop() : EXIT_FAILURE;
    return finish(rc == EXIT_SUCCESS ? exitCode : rc);
}

int ExHost::finish(int rc) {
    close();
    if (ownsApp && !finished) {
        finished = true;
        fflush(stdout);
        fflush(stderr);
        ExRes::get().clear();
        (void)gHostWatch.fini();
        ExApp::fini(rc); // does not return
    }
    return rc;
}

void ExHost::close() {
    if (win == nullptr || closing) {
        return;
    }
    closing = true; // input cancellation and destruction listeners can call close() again
    if (plat != nullptr) {
        inputMethod.close();
        platClose();
    }
    if (ExApp::mainWnd == win) {
        ExApp::mainWnd = nullptr;
    }
    (void)win->destroy();
    ExApp::collect();
    delete win;
    win = nullptr;
    if (plat != nullptr) {
        platFinish();
    }
    closing = false;
}
