/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exwatch.h"
#include "exapp.h"
#include "exwproc.h"
#include "excanvas.h"

uint32 ExWatch::guiloop(uint32 hook) {
    ExModalCtrl ctrl;
    if (!beginModal(ctrl)) return EXIT_FAILURE;
    const auto result = runModal(ctrl);
    return static_cast<uint32>(reinterpret_cast<uintptr_t>(result.value));
}

void ExWatch::dispatch(const ExModalCtrl& ctrl) {
    if (ctrl.status() != ExModalEnd::Pending) return;
    ExMsg msg(None);
    size_t budget = 64U;
    do {
        if (!budget--) {
            // More messages may be queued even if their wakeups coalesced.
            (void)wakeup();
            break;
        }
#ifdef WIN32
        // Keep the entire ExMsg for internal input, including pt and cancellation
        // flags. TranslateMessage is only needed for native keyboard messages.
        // Give native input and WM_QUIT a turn even if every callback
        // publishes another internal message.
        const bool nativeTurn = (budget % 8U == 0U);
        if (nativeTurn || !exMsgList.getMessage(msg)) {
            MSG native{};
            // PeekMessage can synchronously invoke the window procedure.
            if (!PeekMessageW(&native, nullptr, 0U, 0U, PM_REMOVE)) {
                // Use this turn for internal work when the native queue is empty.
                if (!nativeTurn || ctrl.status() != ExModalEnd::Pending ||
                    ExIsHalt(getHalt()) || !exMsgList.getMessage(msg)) break;
            } else if (native.message != WM_QUIT) {
                (void)TranslateMessage(&native);
                (void)DispatchMessageW(&native);
                continue;
            } else {
                msg.set(None, WM_QUIT, static_cast<int32>(native.wParam), 0);
            }
        }
#else
        if (!ExPeekMessage(msg)) {
            break;
        }
#endif
        if ((msg.message == WM_NULL) || (msg.message == WM_ExEvWake)) {
            dprint("skip message: 0x%04x\n", msg.message);
            continue;
        }
        // message is available
        if (msg.message == WM_QUIT) { // WM_DESTROY => PostQuitMessage
            exassert(msg.wParam == EXIT_SUCCESS);
            dprint("WM_QUIT tick=%lu\n", getTick());
            (void)finishModal(ExModalHandle(this, ctrl.id), ExModalEnd::Halted,
                              reinterpret_cast<void*>(static_cast<uintptr_t>(msg.wParam)));
            (void)setHalt(Ex_Halt); // stop exmsg loop
            break;
        }
        (void)DefWndProc(msg);
    } while (ctrl.status() == ExModalEnd::Pending && !ExIsHalt(getHalt()));
}

ExModalCtrl::~ExModalCtrl() noexcept {
    if (owner) owner->detachModal(*this);
}

bool ExWatch::ownsModalThread() const noexcept {
    // Standalone event pumps may use a locked watch without starting a thread.
    return (self() == this || getState() == State::Idle) && mutex.isowner();
}

ExModalHandle ExWatch::beginModal(ExModalCtrl& ctrl) {
    // Only one loop can consume the process-wide input queue and flush
    // mainWnd. A locked I/O watch must not become a second GUI dispatcher.
    if (exWatchDisp && this != exWatchDisp) return {};
    if (!ownsModalThread() || ctrl.owner || ctrl.id ||
        ctrl.status() != ExModalEnd::Pending) {
        exassert(false && "invalid modal entry");
        return {};
    }
    if (ExIsHalt(getHalt()) || yieldModal()) {
        ctrl.end.store(ExIsHalt(getHalt()) ? ExModalEnd::Halted : ExModalEnd::Invalid);
        return {};
    }
    if (modalDepth() >= depthLimit) {
        ctrl.end.store(ExModalEnd::DepthLimit);
        return {};
    }
    // Unique across watches, including a new watch at a previously used address.
    static std::atomic<uint64> serial{0};
    {
        const std::lock_guard<std::mutex> lock(modalMutex);
        ctrl.owner = this;
        ctrl.id = serial.fetch_add(1, std::memory_order_relaxed) + 1;
        ctrl.previous = modalTop;
        modalTop = &ctrl;
        ++modalCount;
    }
    if (modalDepth() > depthPeak) depthPeak = modalDepth();
    if (!depthWarned && modalDepth() >= depthLimit - depthLimit / 5U) {
        depthWarned = true;
        dprint1("WARN ExWatch(%s) modal depth=%zu/%zu\n", name, modalDepth(), depthLimit);
    }
    return ExModalHandle(this, ctrl.id);
}

void ExWatch::detachModal(ExModalCtrl& ctrl) noexcept {
    exassert(ownsModalThread());
    const std::lock_guard<std::mutex> lock(modalMutex);
    // Only the returning frame removes itself. An abandoned registration
    // (e.g. a failed popup initialization) also comes through this path.
    ExModalCtrl** link = &modalTop;
    exassert(*link == &ctrl && "modal controls must unwind in reverse order");
    while (*link && *link != &ctrl) link = &(*link)->previous;
    if (*link) {
        *link = ctrl.previous;
        --modalCount;
    }
    ctrl.previous = nullptr;
    ctrl.owner = nullptr;
    ctrl.running = false;
}

bool ExWatch::finishModal(ExModalHandle handle, ExModalEnd reason, void* value) {
    if (!handle || handle.owner != this) return false;
    const std::lock_guard<std::mutex> lock(modalMutex);
    if (ExIsHalt(getHalt())) return false;
    for (auto* p = modalTop; p; p = p->previous) {
        if (p->id != handle.id) continue;
        if (p->status() != ExModalEnd::Pending) return false;
        p->result = value;
        // Publish the result without holding the event loop lock. Only the
        // owner dispatches callbacks, unwinds the frame and releases storage.
        p->end.store(reason, std::memory_order_release);
        if (self() != this && p == modalTop) (void)wakeup();
        return true;
    }
    return false;
}

bool ExWatch::endModal(ExModalHandle handle, void* value) {
    return finishModal(handle, ExModalEnd::Answered, value);
}

bool ExWatch::cancelModal(ExModalHandle handle) {
    return finishModal(handle, ExModalEnd::Cancelled, nullptr);
}

ExModalResult ExWatch::runModal(ExModalCtrl& ctrl) {
    if (exWatchDisp && this != exWatchDisp) return {ExModalEnd::Invalid, nullptr};
    if (!ownsModalThread() || ctrl.owner != this || ctrl.running || modalTop != &ctrl) {
        exassert(false && "invalid modal run");
        return {ExModalEnd::Invalid, nullptr};
    }
    ctrl.running = true;
    {
        struct Frame {
            ExWatch& watch;
            ExModalCtrl& ctrl;
            ~Frame() { watch.detachModal(ctrl); }
        } frame{*this, ctrl};
        // Opening a modal from a post may have consumed the only wakeup.
        if (!yieldModal()) drainPosts();
        while (!yieldModal() && !ExIsHalt(getHalt())) {
            dispatch(ctrl);
            if (yieldModal() || ExIsHalt(getHalt())) break;
            tickCount = ExGetTickCount();
            (void)timerset.invoke(tickCount, 64U);
            if (yieldModal() || ExIsHalt(getHalt())) break;
            if (ExApp::mainWnd != nullptr) {
                ExApp::mainWnd->flush();
                ExApp::collect();
            }
            if (yieldModal() || ExIsHalt(getHalt())) break;
            flushCallbackWarnings();
            // A nested loop can consume the only wakeup before it sees
            // the message. Still poll I/O once per dispatch budget.
            int64 wait = exMsgList.needsDispatch() ? 0 : timerset.waitAt(ExGetTickCount());
            // Revisit the main window even without new input. Never postpone a timer.
            if (ExApp::mainWnd) {
                const auto* const canvas = ExApp::mainWnd->canvas;
                if (canvas && canvas->frameFailed() && canvas->retryDelay < wait)
                    wait = canvas->retryDelay;
            }
            (void)iomuxmap.invoke(wait);
        }
        flushCallbackWarnings();
    }
    if (ctrl.status() == ExModalEnd::Pending) ctrl.end.store(ExModalEnd::Halted);
    const ExModalResult result{ctrl.status(), ctrl.result};
    ExApp::collect();
    return result;
}
