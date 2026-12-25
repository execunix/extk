/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exwatch.h"
#include "exmessage.h"
#include "exwindow.h"
#include "exwproc.h"
#include "exapp.h"

ExMsgFifo exMsgList;

ExMsg* ExMsgFifo::getMessage(ExMsg* const em)
{
    ExMsg* emref = nullptr;
    (void)enter();
    while (!empty()) {
        Slot& slot = slots[head_index];
        ExMsg& next = pull_head();
        const bool expired = slot.expired();
        slot.context.reset();
        if (expired) {
            continue;
        }
        emref = &next;
        if (em != nullptr) {
            *em = next;
        }
        break;
    }
    (void)leave();
    return emref;
}

ExMsg* ExMsgFifo::seekMessage(const size_t idx)
{
    ExMsg* emref = nullptr;
    (void)enter();
    size_t visible = 0;
    for (size_t offset = 0; offset < size(); ++offset) {
        const size_t i = seek(head_index, offset);
        if (!slots[i].expired() && visible++ == idx) {
            emref = &repository[i];
            break;
        }
    }
    (void)leave();
    return emref;
}

ExMsg* ExMsgFifo::enqueue(const ExMsg* em, bool mergeMoves, const ExWeakLife* context)
{
    ExMsg* result = nullptr;
    const bool merge = mergeMoves && !context && em && em->message == WM_MOUSEMOVE &&
                       !em->data && !em->collector;
    (void)enter();
    // Both producers must opt in. Never cross a press, key, replay sample
    // or a change of window, device, modifiers or button state.
    if (merge && !empty()) {
        const size_t i = seek(head_index, size() - 1);
        ExMsg& prev = repository[i];
        if (slots[i].mergeMove && prev.message == WM_MOUSEMOVE &&
            prev.hwnd == em->hwnd && prev.emitter == em->emitter &&
            prev.wParam == em->wParam && prev.flag == em->flag) {
            result = &prev;
        }
    }
    if (!result && !is_full()) {
        Slot& slot = slots[tail_index()];
        slot.mergeMove = merge;
        if (context) {
            slot.context = *context;
        } else {
            slot.context.reset();
        }
        result = &push_tail();
    }
    if (result) {
        if (em) {
            *result = *em;
        } else {
            // An empty legacy reservation must not replay a previous slot's payload.
            result->clear();
        }
    }
    (void)leave();
    return result;
}

bool ExMsgFifo::post(const ExMsg& em, bool mergeMoves, const ExWeakLife* context)
{
    return (!context || !context->expired()) && enqueue(&em, mergeMoves, context) != nullptr;
}

ExMsg* ExMsgFifo::emitMessage(const ExMsg* const em)
{
    return enqueue(em, false, nullptr);
}

ExMsg* ExMsgFifo::emitMessage(HWND hwnd, int32 message, uint32 wParam, int64 lParam)
{
    ExMsg em(hwnd, message, wParam, lParam);
    return emitMessage(&em);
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
    (void)enter();
    for (size_t i = 0; i < size(); ++i) {
        ExMsg& em = at(i);
        if (hwnd != None && em.hwnd != hwnd && !(isMain && em.hwnd == None)) {
            continue;
        }
        if ((msg_min <= em.message) && (em.message <= msg_max)) {
            dprint("filter em[%u]: 0x%04x\n", count, em.message);
            em.message = WM_NULL;
            ++count;
        }
    }
    (void)leave();
    #ifdef WIN32
    MSG msg;
    (void)exWatchDisp->leave();
    while (PeekMessageW(&msg, hwnd, (UINT)msg_min, (UINT)msg_max, PM_REMOVE)) {
        // PeekMessage also returns WM_QUIT outside the requested range.
        if (msg.message == WM_QUIT && (WM_QUIT < msg_min || WM_QUIT > msg_max)) {
            PostQuitMessage(static_cast<int>(msg.wParam));
            break;
        }
        dprint("filter msg[%u]: 0x%04x\n", count, msg.message);
        ++count;
    }
    (void)exWatchDisp->enter();
    #endif
    return count;
}

static bool postToGui(const ExMsg& em, bool mergeMoves, const ExWeakLife* receiver)
{
    if (!exWatchDisp || !exMsgList.post(em, mergeMoves, receiver)) {
        return false;
    }
    (void)exWatchDisp->wakeup();
    return true;
}

bool ExPostMessage(const ExMsg& em, bool mergeMoves)
{
    return postToGui(em, mergeMoves, nullptr);
}

bool ExPostMessage(const ExMsg& em, const ExWeakLife& receiver)
{
    return postToGui(em, false, &receiver);
}

ExMsg* ExEmitMessage(const ExMsg* const em)
{
    if (!exWatchDisp) {
        return nullptr;
    }
    ExMsg* emref = exMsgList.emitMessage(em);
    if (emref) {
        (void)exWatchDisp->wakeup();
    }
    return emref;
}

ExMsg* ExEmitMessage(int32 message, uint32 wParam, int64 lParam)
{
    const ExMsg em(None, message, wParam, lParam);
    return ExEmitMessage(&em);
}

ExMsg* ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y)
{
    return ExEmitPtrMsg(message, pt_x, pt_y, 0U);
}

ExMsg* ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y, uint32 pointerModifiers)
{
    ExMsg em(None, message, pointerModifiers, MAKELPARAM(pt_x, pt_y));
    em.pt.set(pt_x, pt_y);
    em.time = static_cast<uint32>(ExGetTickCount() / 1000U);
    return ExEmitMessage(&em);
}

#ifdef __linux__
bool PostMessage(HWND hwnd, int32 message, uint32 wparam, int64 lparam)
{
    return ExPostMessage(ExMsg(hwnd, message, wparam, lparam));
}
#endif // __linux__

#ifdef WIN32
MSG* ExPeekMessage(MSG* msg)
{
    static thread_local MSG storage{};
    if (!msg) {
        msg = &storage;
    }
    ExMsg copy(None);
    if (exMsgList.getMessage(&copy) != nullptr) {
        const ExMsg* em = &copy;
        if ((em->hwnd == None) && (ExApp::mainWnd != nullptr)) {
            msg->hwnd = ExApp::mainWnd->getHwnd();
        } else {
            msg->hwnd = em->hwnd;
        }
        msg->message = em->message;
        msg->wParam = em->wParam;
        msg->lParam = em->lParam;
        msg->time = em->time;
        msg->pt.x = em->pt.x;
        msg->pt.y = em->pt.y;
    } else {
        (void)exWatchDisp->leave();
        if (PeekMessageW(msg, nullptr, 0U, 0U, PM_REMOVE) == FALSE) {
            msg = nullptr;
        }
        (void)exWatchDisp->enter();
    }
    return msg;
}
#else
ExMsg* ExPeekMessage(ExMsg* em)
{
    return exMsgList.getMessage(em);
}
#endif
