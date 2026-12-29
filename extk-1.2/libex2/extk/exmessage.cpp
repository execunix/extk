/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exwatch.h"
#include "exmessage.h"
#include "exwindow.h"
#include "exwproc.h"
#include "exapp.h"
#include <cerrno>

ExMsgFifo exMsgList;

size_t ExMsgFifo::size() const
{
    const ExAutoLock lock(mutex);
    size_t live = Base::size();
    if (guarded) {
        for (size_t i = 0; i < Base::size(); ++i) {
            if (slots[seek(head_index, i)].expired()) --live;
        }
    }
    return live;
}

void ExMsgFifo::releaseSlot(size_t i) noexcept
{
    Slot& slot = slots[i];
    if (slot.mode == Slot::Mode::Guarded) {
        slot.context = ExWeakLife{};
        --guarded;
    }
    slot.mode = Slot::Mode::Normal;
}

void ExMsgFifo::clear()
{
    const ExAutoLock lock(mutex);
    for (size_t i = 0; i < Base::size(); ++i) releaseSlot(seek(head_index, i));
    Base::clear();
    wakePending = false;
}

bool ExMsgFifo::getMessage(ExMsg& em)
{
    const ExAutoLock lock(mutex);
    while (!Base::empty()) {
        const bool expired = slots[head_index].expired();
        releaseSlot(head_index);
        const ExMsg& next = pull_head();
        if (Base::empty()) wakePending = false;
        if (!expired) {
            em = next;
            return true;
        }
    }
    return false;
}

bool ExMsgFifo::seekMessage(ExMsg& em, size_t index) const
{
    const ExAutoLock lock(mutex);
    if (index >= Base::size()) return false;
    if (!guarded) {
        em = at(index);
        return true;
    }
    for (size_t offset = 0; offset < Base::size(); ++offset) {
        const size_t i = seek(head_index, offset);
        if (slots[i].expired()) continue;
        if (!index) {
            em = repository[i];
            return true;
        }
        --index;
    }
    return false;
}

// Move survivors towards the head in logical order, even across a wrap.
// A reversed range only reclaims expired receivers on a full queue.
uint32 ExMsgFifo::compact(int32 low, int32 high, HWND hwnd, bool isMain)
{
    uint32 removed = 0;
    size_t kept = 0;
    bool droppedTail = false;
    for (size_t offset = 0; offset < Base::size(); ++offset) {
        const size_t src = seek(head_index, offset);
        const ExMsg& em = repository[src];
        const bool expired = slots[src].expired();
        const bool match = low <= em.message && em.message <= high &&
                           (hwnd == None || em.hwnd == hwnd || (isMain && em.hwnd == None));
        if (expired || match) {
            if (!expired) ++removed;
            releaseSlot(src);
            droppedTail = true;
            continue;
        }
        if (kept != offset) {
            const size_t dst = seek(head_index, kept);
            repository[dst] = em;
            slots[dst] = std::move(slots[src]);
            slots[src].mode = Slot::Mode::Normal;
        }
        ++kept;
        droppedTail = false;
    }
    data_count = kept;
    if (!kept) {
        wakePending = false;
    } else if (droppedTail) {
        // A removed press, release or replay sample still separates moves.
        Slot& last = slots[seek(head_index, kept - 1)];
        if (last.mode == Slot::Mode::MergeMove) last.mode = Slot::Mode::Normal;
    }
    return removed;
}

bool ExMsgFifo::enqueue(const ExMsg& em, bool mergeMoves, const ExWeakLife* context, ExWatch* watch)
{
    const bool merge = mergeMoves && !context && em.message == WM_MOUSEMOVE &&
                       !em.data && !em.collector;
    const ExAutoLock lock(mutex);
    if (context && context->expired()) return false;
    bool merged = false;
    if (merge && !Base::empty()) {
        const size_t i = seek(head_index, Base::size() - 1);
        ExMsg& prev = repository[i];
        if (slots[i].mode == Slot::Mode::MergeMove && prev.hwnd == em.hwnd &&
            prev.emitter == em.emitter && prev.wParam == em.wParam && prev.flag == em.flag) {
            prev = em;
            merged = true;
        }
    }
    if (!merged) {
        if (Base::is_full() && guarded) compact(1, 0, None, false);
        if (Base::is_full()) return false;
        Slot& slot = slots[tail_index()];
        if (context) {
            slot.context = *context;
            slot.mode = Slot::Mode::Guarded;
            ++guarded;
        } else {
            slot.mode = merge ? Slot::Mode::MergeMove : Slot::Mode::Normal;
        }
        push_tail() = em;
    }

    // Publish and signal under the same lock as the last pop. A producer
    // cannot suppress another producer's wake before the signal succeeds.
    // ExWatch::dispatch re-signals when it exhausts its message budget.
    if (watch && !wakePending) {
        wakePending = watch->wakeup();
#ifdef __linux__
        if (!wakePending && errno == EAGAIN) wakePending = true;
#endif
        // The message is committed. Never let a producer post it twice.
        if (!wakePending) (void)watch->setHalt();
    }
    return true;
}

bool ExMsgFifo::post(const ExMsg& em, bool mergeMoves)
{
    return enqueue(em, mergeMoves, nullptr, nullptr);
}

bool ExMsgFifo::post(const ExMsg& em, const ExWeakLife& receiver)
{
    return enqueue(em, false, &receiver, nullptr);
}

uint32 ExMsgFifo::filter(const int32 msg_min, const int32 msg_max)
{
    return filterImpl(msg_min, msg_max, None);
}

uint32 ExMsgFifo::filter(int32 msg_min, int32 msg_max, HWND hwnd)
{
    return hwnd == None ? 0U : filterImpl(msg_min, msg_max, hwnd);
}

uint32 ExMsgFifo::filterImpl(int32 msg_min, int32 msg_max, HWND hwnd)
{
    uint32 count = 0;
    const bool isMain = hwnd != None && ExApp::mainWnd && ExApp::mainWnd->getHwnd() == hwnd;
    {
        const ExAutoLock lock(mutex);
        count = compact(msg_min, msg_max, hwnd, isMain);
    }
    #ifdef WIN32
    MSG msg;
    // PeekMessageW may dispatch sent messages. Keep the GUI watch locked
    // after releasing the FIFO mutex above.
    while (PeekMessageW(&msg, hwnd, (UINT)msg_min, (UINT)msg_max, PM_REMOVE)) {
        // PeekMessage also returns WM_QUIT outside the requested range.
        if (msg.message == WM_QUIT && (WM_QUIT < msg_min || WM_QUIT > msg_max)) {
            PostQuitMessage(static_cast<int>(msg.wParam));
            break;
        }
        dprint("filter msg[%u]: 0x%04x\n", count, msg.message);
        ++count;
    }
    #endif
    return count;
}

bool ExPostMessage(const ExMsg& em, bool mergeMoves)
{
    return exWatchDisp && exMsgList.enqueue(em, mergeMoves, nullptr, exWatchDisp);
}

bool ExPostMessage(const ExMsg& em, const ExWeakLife& receiver)
{
    return exWatchDisp && exMsgList.enqueue(em, false, &receiver, exWatchDisp);
}

bool ExEmitMessage(const ExMsg& em)
{
    return ExPostMessage(em);
}

bool ExEmitMessage(int32 message, uint32 wParam, int64 lParam)
{
    const ExMsg em(None, message, wParam, lParam);
    return ExPostMessage(em);
}

bool ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y)
{
    return ExEmitPtrMsg(message, pt_x, pt_y, 0U);
}

bool ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y, uint32 pointerModifiers)
{
    ExMsg em(None, message, pointerModifiers, MAKELPARAM(pt_x, pt_y));
    em.pt.set(pt_x, pt_y);
    em.time = static_cast<uint32>(ExGetTickCount() / 1000U);
    return ExPostMessage(em);
}

#ifdef __linux__
bool PostMessage(HWND hwnd, int32 message, uint32 wparam, int64 lparam)
{
    return ExPostMessage(ExMsg(hwnd, message, wparam, lparam));
}
#endif // __linux__

#ifdef WIN32
bool ExPeekMessage(MSG& msg)
{
    ExMsg em;
    if (!exMsgList.getMessage(em)) {
        return PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE) != FALSE;
    }
    msg = MSG{};
    msg.hwnd = (em.hwnd == None && ExApp::mainWnd) ? ExApp::mainWnd->getHwnd() : em.hwnd;
    msg.message = em.message;
    msg.wParam = em.wParam;
    msg.lParam = em.lParam;
    msg.time = em.time;
    msg.pt.x = em.pt.x;
    msg.pt.y = em.pt.y;
    return true;
}
#else
bool ExPeekMessage(ExMsg& em)
{
    return exMsgList.getMessage(em);
}
#endif
