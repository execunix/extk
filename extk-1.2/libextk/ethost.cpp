/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// EtHost: the platform independent part. The backend (window system) is in
// ethost_x11.cpp, ethost_w32.cpp or ethost_none.cpp; exactly one of them is compiled.

#include "ethost_p.h"
#include "etplat.h"
#include "etdialog.h"
#include "ettextfield.h"

#include <clocale>
#include <cstdio>
#include <cstdlib>

namespace {

ExWatch gHostWatch("UiHost");

} // namespace

EtHost::EtHost(int argc, char* argv[])
    : ownsApp(true), finished(false), flags(0U), backdrop(0xFF101010U), exitCode(0), win(nullptr), plat(nullptr) {
    (void)setlocale(LC_ALL, "");
    etConsoleUtf8();
    dprint_verbose = 0;
    etAppInit(&gHostWatch, argc, argv);
    if (!gHostWatch.init(16UL, 0UL)) {
        std::fprintf(stderr, "EtHost: cannot initialize the main event loop\n");
        (void)finish(EXIT_FAILURE);
    }
}

EtHost::EtHost()
    : ownsApp(false), finished(false), flags(0U), backdrop(0xFF101010U), exitCode(0), win(nullptr), plat(nullptr) {
}

EtHost::~EtHost() {
    if (ownsApp && !finished) {
        (void)finish(EXIT_FAILURE); // returning from main() without run(): shut down cleanly
    }
    close();
}

ExWindow* EtHost::window() const noexcept {
    return win;
}

bool EtHost::hasDisplay() const noexcept {
    return plat != nullptr;
}

std::string EtHost::displayName() const {
    return hasDisplay() ? platDisplayName() : std::string();
}

void EtHost::setTitle(const std::string& title) {
    if (win != nullptr && hasDisplay()) {
        (void)win->setTitle(title);
    }
}

bool EtHost::open(const std::string& title, int32 w, int32 h, uint32 fl) {
    if (win != nullptr || w <= 0 || h <= 0 || !exValidUtf8(title) || title.find('\0') != std::string::npos) {
        return false;
    }
    flags = fl;
    exitCode = EXIT_SUCCESS;
    inputMethod.target = [this]() { return textTarget ? textTarget() : nullptr; };
    win = new EtHostWindow(this);
    if (!win->initCanvas(title.c_str(), w, h) ||
        ((flags & Headless) == 0U && !platOpen())) {
        close();
        return false;
    }
    return true;
}

bool EtHost::resizeTo(int32 w, int32 h) {
    if (!win || w <= 0 || h <= 0) return false;
    if (w == win->width() && h == win->height()) return true;
    if (!win->resizeCanvas(w, h)) return false;
    EtHostSize size{w, h};
    (void)onResize.invoke(this, &size); // nothing follows that touches the host
    return true;
}

bool EtHost::resizeHeadless(int32 w, int32 h) {
    return (flags & Headless) && resizeTo(w, h);
}

bool EtHost::renderPng(const std::string& path) {
    if (!win || !(flags & Headless) || path.empty() || path.find('\0') != std::string::npos ||
        !exValidUtf8(path)) return false;
    (void)win->render();
    cr_t* cr = win->canvas->cr;
    if (cr_status(cr) != CR_STATUS_SUCCESS) return false;
    cr_surface_t* viewport = cr_surface_create_for_rectangle(cr_get_target(cr), 0, 0,
                                                              win->width(), win->height());
    const auto status = cr_surface_write_to_png(viewport, path.c_str());
    cr_surface_destroy(viewport);
    return status == CR_STATUS_SUCCESS;
}

bool EtHost::dispatchKey(const EtKey& key) {
    if (!win || closing) return false;
    const auto alive = win->lifetime();
    EtHostKey offer{key, false};
    if (!onKey.invoke(this, &offer) || offer.consumed) return true; // destroyed or consumed
    if (alive.expired()) return false;
    if (key.code == EtKeyCode::Char && !key.text.empty() && textTarget) {
        auto* const target = textTarget();
        if (alive.expired()) return false;
        if (target) return target->textInput({EtTextInput::Commit, key.text});
    }
    return dispatchKeyTo(*win, key);
}

bool EtHost::dispatchTextInput(const EtTextInput& input) {
    if (!win || closing) return false;
    if (textTarget) {
        const auto alive = win->lifetime();
        auto* const target = textTarget();
        if (alive.expired()) return false;
        if (target) return target->textInput(input);
    }
    return dispatchTextInputTo(*win, input);
}

bool EtHost::dispatchTextInputTo(ExWidget& boundary, const EtTextInput& input) {
    auto* target = EtTextInputTarget::focused(boundary);
    return target && target->textInput(input);
}

bool EtHost::dispatchKeyTo(ExWidget& boundary, const EtKey& key) {
    auto* win = boundary.getWindow();
    if (!win) return false;
    EtDialog* dialog = EtDialog::active(*win);
    ExWidget& root = dialog ? static_cast<ExWidget&>(*dialog) : boundary;
    ExFocusScope scope(root);
    if (key.code == EtKeyCode::Char && !key.text.empty() &&
        dispatchTextInputTo(root, {EtTextInput::Commit, key.text})) return true;
    if (key.code == EtKeyCode::Char && key.mods == EtModCtrl && key.ch == U'a') {
        if (auto* field = dynamic_cast<EtTextField*>(EtTextInputTarget::focused(root))) {
            field->selectAll();
            return true;
        }
    }
    if (key.mods & (EtModCtrl | EtModAlt)) return false;
    uint32 vk;
    switch (key.code) {
        case EtKeyCode::Left: vk = VK_LEFT; break;
        case EtKeyCode::Right: vk = VK_RIGHT; break;
        case EtKeyCode::Up: vk = VK_UP; break;
        case EtKeyCode::Down: vk = VK_DOWN; break;
        case EtKeyCode::Home: vk = VK_HOME; break;
        case EtKeyCode::End: vk = VK_END; break;
        case EtKeyCode::PageUp: vk = VK_PRIOR; break;
        case EtKeyCode::PageDown: vk = VK_NEXT; break;
        case EtKeyCode::BackSpace: vk = VK_BACK; break;
        case EtKeyCode::Delete: vk = VK_DELETE; break;
        case EtKeyCode::Return: vk = VK_RETURN; break;
        case EtKeyCode::Escape: vk = VK_ESCAPE; break;
        case EtKeyCode::Tab: vk = VK_TAB; break;
        case EtKeyCode::Char:
            if (key.ch != U' ' && key.text != " ") return false;
            vk = VK_SPACE;
            break;
        default: return false;
    }
    ExMsg message(win->getHwnd(), WM_KEYDOWN, vk);
    const bool shift = (key.mods & EtModShift) != 0U;
    if (shift) message.flag |= Ex_PtrModShift;
    if (scope.dispatchKey(message)) return true;
    if (dialog) return (dialog->onKeyDown(message, shift) & Ex_Break) != 0U;
    if (vk == VK_TAB) return scope.move(shift ? -1 : 1) != nullptr;
    return (vk == VK_RETURN || vk == VK_SPACE) && scope.activate(message);
}

void EtHost::quit(int rc) {
    exitCode = rc;
    ExQuitMainLoop();
    if (exWatchMain && exWatchDisp == exWatchMain) {
        (void)exWatchMain->setHalt();
    }
}

int EtHost::runGui(std::function<int()> entry) {
    if (!entry) return EXIT_FAILURE;
    ExWatch gui("GuiHost");
    return ExApp::runGui(gui, [](void* data) -> int32 {
        struct ClearResources {
            ~ClearResources() { EtRes::get().clear(); }
        } cleanup;
        return (*static_cast<std::function<int()>*>(data))();
    }, &entry);
}

int EtHost::mainLoop() {
    ExWatch* const watch = exWatchDisp;
    if (watch && watch->isOwner()) return ExMainLoop();
    if (watch == nullptr || !watch->enter()) {
        std::fprintf(stderr, "EtHost: cannot lock the GUI event loop\n");
        return EXIT_FAILURE;
    }
    struct Unlock {
        ExWatch* watch;
        ~Unlock() { (void)watch->leave(); }
    } unlock{watch};
    return ExMainLoop();
}

int EtHost::run() {
    const int rc = win != nullptr && hasDisplay() ? mainLoop() : EXIT_FAILURE;
    return finish(rc == EXIT_SUCCESS ? exitCode : rc);
}

int EtHost::finish(int rc) {
    close();
    if (ownsApp && !finished) {
        finished = true;
        fflush(stdout);
        fflush(stderr);
        EtRes::get().clear();
        (void)gHostWatch.fini();
        ExApp::fini(rc); // does not return
    }
    return rc;
}

void EtHost::close() {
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
