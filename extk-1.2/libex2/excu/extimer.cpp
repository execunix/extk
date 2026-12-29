/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "extimer.h"
#include "exwatch.h"

// A callback may destroy, stop, or restart its own timer, even inside a
// nested event loop. Keep the old invocation's repeat decision on the stack.
struct ExTimer::Invocation {
    ExTimer* timer;
    explicit Invocation(ExTimer* timer) noexcept : timer(timer) {
        timer->invocation = this;
    }
    ~Invocation() noexcept {
        if (timer) {
            timer->invocation = nullptr;
        }
    }
};

void ExTimer::cancelInvocation() noexcept {
    if (invocation) {
        invocation->timer = nullptr;
        invocation = nullptr;
    }
}

// Compare the sign of the unsigned difference, including across wrap.
// All live deadlines and the observation time must span less than 2^63 us.
static bool exTimerBefore(uint64 a, uint64 b) noexcept {
    constexpr uint64 sign = uint64{1} << 63;
    const uint64 delta = a - b;
    exassert(delta != sign);
    return (delta & sign) != 0;
}

// ExWatch::TimerSet
//
void ExWatch::TimerSet::fini() noexcept {
    while (head) {
        remove(head);
    }
}

bool ExWatch::TimerSet::isRed(const ExTimer* node) noexcept {
    return node && node->dueState == ExTimer::Red;
}

// Change the incoming link only. The caller takes care of the children.
void ExWatch::TimerSet::replace(ExTimer* node, ExTimer* replacement) noexcept {
    ExTimer* const parent = node->dueParent;
    if (parent) {
        parent->dueChild[parent->dueChild[1] == node] = replacement;
    } else {
        root = replacement;
    }
    if (replacement) {
        replacement->dueParent = parent;
    }
}

void ExWatch::TimerSet::rotate(ExTimer* node, bool raiseRight) noexcept {
    ExTimer* const pivot = node->dueChild[raiseRight];
    replace(node, pivot);
    ExTimer* const middle = pivot->dueChild[!raiseRight];
    node->dueChild[raiseRight] = middle;
    if (middle) {
        middle->dueParent = node;
    }
    pivot->dueChild[!raiseRight] = node;
    node->dueParent = pivot;
}

void ExWatch::TimerSet::insert(ExTimer* timer) noexcept {
    exassert(!timer->isActive() && timer->watch && &timer->watch->timerset == this);
    if (!root) {
        root = head = tail = timer;
        timer->dueState = ExTimer::Black;
        return;
    }

    // Find the upper bound: a new timer follows all equal deadlines.
    // Rotations preserve that order, including after an explicit restart.
    ExTimer* parent = root;
    bool right;
    if (!exTimerBefore(timer->value, tail->value)) {
        parent = tail;
        tail = timer;
        right = true;
    } else if (exTimerBefore(timer->value, head->value)) {
        parent = head;
        head = timer;
        right = false;
    } else {
        for (;;) {
            right = !exTimerBefore(timer->value, parent->value);
            if (!parent->dueChild[right]) break;
            parent = parent->dueChild[right];
        }
    }
    parent->dueChild[right] = timer;
    timer->dueParent = parent;
    timer->dueState = ExTimer::Red;

    // Move a red-red conflict up, or finish with one or two rotations.
    while (isRed(parent)) {
        ExTimer* const grand = parent->dueParent;
        const bool parentRight = grand->dueChild[1] == parent;
        ExTimer* const uncle = grand->dueChild[!parentRight];
        if (isRed(uncle)) {
            parent->dueState = uncle->dueState = ExTimer::Black;
            grand->dueState = ExTimer::Red;
            timer = grand;
            parent = timer->dueParent;
            continue;
        }
        if (timer == parent->dueChild[!parentRight]) {
            rotate(parent, !parentRight);
            parent = timer;
        }
        parent->dueState = ExTimer::Black;
        grand->dueState = ExTimer::Red;
        rotate(grand, parentRight);
        break;
    }
    root->dueState = ExTimer::Black;
}

// The subtree at node lost one black level. Null leaves have no parent link.
void ExWatch::TimerSet::fixRemoval(ExTimer* node, ExTimer* parent) noexcept {
    while (parent && !isRed(node)) {
        const bool siblingRight = parent->dueChild[0] == node;
        ExTimer* sibling = parent->dueChild[siblingRight];
        exassert(sibling);
        if (isRed(sibling)) {
            sibling->dueState = ExTimer::Black;
            parent->dueState = ExTimer::Red;
            rotate(parent, siblingRight);
            sibling = parent->dueChild[siblingRight];
        }
        if (!isRed(sibling->dueChild[siblingRight])) {
            if (!isRed(sibling->dueChild[!siblingRight])) {
                // No red child to borrow from; propagate the deficit.
                sibling->dueState = ExTimer::Red;
                node = parent;
                parent = node->dueParent;
                continue;
            }
            // Turn the near red child into a far red child.
            sibling->dueChild[!siblingRight]->dueState = ExTimer::Black;
            sibling->dueState = ExTimer::Red;
            rotate(sibling, !siblingRight);
            sibling = parent->dueChild[siblingRight];
        }
        sibling->dueState = parent->dueState;
        parent->dueState = ExTimer::Black;
        sibling->dueChild[siblingRight]->dueState = ExTimer::Black;
        rotate(parent, siblingRight);
        return;
    }
    if (node) {
        node->dueState = ExTimer::Black;
    }
}

void ExWatch::TimerSet::remove(ExTimer* timer) noexcept {
    if (!timer->isActive() || &timer->watch->timerset != this) {
        return;
    }
    // An extreme node's only possible child is a red leaf.
    ExTimer* parent = timer->dueParent;
    ExTimer* const left = timer->dueChild[0];
    ExTimer* const right = timer->dueChild[1];
    if (timer == head) head = right ? right : parent;
    if (timer == tail) tail = left ? left : parent;

    ExTimer* child;
    bool lostBlack = !isRed(timer);
    if (!left || !right) {
        child = left ? left : right;
        replace(timer, child);
    } else {
        // Move the successor itself. Deadlines and bindings belong to the
        // original timer objects and must never be exchanged.
        ExTimer* next = right;
        while (next->dueChild[0]) {
            next = next->dueChild[0];
        }
        lostBlack = !isRed(next);
        child = next->dueChild[1];
        if (next == right) {
            parent = next;
        } else {
            parent = next->dueParent;
            replace(next, child);
            next->dueChild[1] = right;
            right->dueParent = next;
        }
        replace(timer, next);
        next->dueChild[0] = left;
        left->dueParent = next;
        next->dueState = timer->dueState;
    }
    timer->dueState = ExTimer::Detached;
    timer->dueChild[0] = timer->dueChild[1] = timer->dueParent = nullptr;
    if (lostBlack) {
        fixRemoval(child, parent);
    }
}

void ExWatch::TimerSet::active(ExTimer* timer) {
    insert(timer);
    if (timer == head) {
#ifdef __linux__
        // The owner rechecks the first deadline immediately before polling.
        if (ExThread::self() == timer->watch) {
            return;
        }
#endif
        (void)timer->watch->wakeup();
    }
}

int64 ExWatch::TimerSet::waitAt(uint64 now) const noexcept {
    constexpr int64 limit = 60000000L;
    if (!head) {
        return limit;
    }
    if (!exTimerBefore(now, head->value)) {
        return 0L;
    }
    const uint64 delay = head->value - now;
    return delay < static_cast<uint64>(limit) ? static_cast<int64>(delay) : limit;
}

int64 ExWatch::TimerSet::invoke(uint64 tick_count, size_t budget) {
    while (budget && head && !exTimerBefore(tick_count, head->value)) {
        if (head->watch->yieldModal()) break;
        --budget;
        ExTimer* const timer = head;
        remove(timer);
        exassert(timer->gate.linked());
        ExTimer::Invocation call(timer);
        ExWatch* const owner = timer->watch;
        const void* object = timer->object ? timer->object : timer;
        ExCbInfo cbinfo(Ex_CbTimer, 0, nullptr, timer);
        uint32 r;
        const bool alive = timer->dispatch(object, &cbinfo, r);
        r |= owner->getHalt();
        if (ExIsHalt(r)) {
            owner->setHalt(r);
            return 1L;
        }
        // The callback may have destroyed, stopped, or restarted the timer.
        if (!alive || !call.timer || (r & (Ex_Break | Ex_Remove)) != 0U) {
            continue;
        }
        if (timer->repeat == 0UL) { // The timer does not work repeatedly.
            continue;
        }
        if (timer->isActive()) { // is restarted in callback ?
            continue;
        }
        timer->value += timer->repeat;
        if (!exTimerBefore(tick_count, timer->value)) {
            // Skip missed periods in one step. Microsecond schedules retain
            // their phase. Legacy start() still retries on the next tick.
            const uint64 step = timer->keepPhase
                ? timer->repeat - (tick_count - timer->value) % timer->repeat
                : 1U;
            timer->value = tick_count + step;
        }
        insert(timer);
    }
    return waitAt(tick_count);
}

#if 0 // win32 test - poor performance
static HANDLE hTimer = INVALID_HANDLE_VALUE;

static VOID CALLBACK cbTimer(PVOID lpParameter, BOOLEAN timeout) {
    exassert(lpParameter == &exTimerList);
    exassert(timeout);
    exWatchMain->enter();
    uint64 waittick = ExGetTickCount(); // update tick
    exTimerList.invoke(waittick);
    if (ExApp::mainWnd != nullptr) {
        ExApp::mainWnd->flush();
    }
    exWatchMain->leave();
}

bool ExFiniTimer() {
    exassert(hTimer != INVALID_HANDLE_VALUE);
    DeleteTimerQueueTimer(nullptr, hTimer, INVALID_HANDLE_VALUE);
    hTimer = INVALID_HANDLE_VALUE;
    exTimerList.clearList();
    return true;
}

bool ExInitTimer(DWORD duetime, DWORD period) {
    exassert(hTimer == INVALID_HANDLE_VALUE);
    if (!CreateTimerQueueTimer(&hTimer, nullptr, cbTimer, &exTimerList,
                               duetime, period, WT_EXECUTEDEFAULT/*WT_EXECUTEINTIMERTHREAD*/)) {
        return false;
    }
    return true;
}
#endif

// ExTimer
//
ExTimer::~ExTimer() noexcept {
    fini();
}

void ExTimer::fini() {
    if (isActive()) {
        stop();
    } else {
        cancelInvocation();
    }
    gate.unlink();
    watch = nullptr;
    object = nullptr;
}

void ExTimer::bind(ExWatch* owner, const ExWeakLife& life, const ExCallback& next) {
    fini();
    if (!gate.linkWithDrop(life, next, this, &ExTimer::drop).linked()) {
        return; // the receiver has already expired
    }
    watch = (owner != nullptr) ? owner : exWatchLast;
    object = nullptr;
}

// The receiver's lifetime ended: stop the timer, which also unlinks the gate.
void ExTimer::drop(void* context, const ExLink::Node* node) noexcept {
    ExTimer* const timer = static_cast<ExTimer*>(context);
    if (timer->gate.owns(node)) {
        timer->fini();
    }
}

void ExTimer::stop() {
    if (watch != nullptr) {
        (void)watch->enter();
        cancelInvocation();
        if (isActive()) {
            watch->timerset.remove(this);
        }
        (void)watch->leave();
    }
}

void ExTimer::start(uint32 initial, uint32 repeat) {
    (void)schedule(Start::Milliseconds, initial, repeat);
}

bool ExTimer::startUs(uint64 initial, uint64 repeat) {
    return schedule(Start::Microseconds, initial, repeat);
}

bool ExTimer::startAt(uint64 deadline, uint64 repeat) {
    return schedule(Start::Absolute, deadline, repeat);
}

bool ExTimer::schedule(Start mode, uint64 first, uint64 period) {
    // Keep any two live deadlines within the half-range used by exTimerBefore.
    constexpr uint64 span = uint64{1} << 62;
    if (!watch || !gate.linked() || period >= span ||
        (mode == Start::Microseconds && first >= span)) return false;
    if (!watch->enter()) return false;
    // A callback can run before the watch refreshes its cached poll time.
    const uint64 now = ExGetTickCount();
    if (mode == Start::Milliseconds) {
        first = (now / 1000U + first) * 1000U;
        period *= 1000U;
    } else if (mode == Start::Microseconds) {
        first += now;
    } else if (first - now >= span && now - first >= span) {
        (void)watch->leave();
        return false;
    }
    cancelInvocation();
    if (isActive()) watch->timerset.remove(this);
    repeat = period;
    value = first;
    keepPhase = mode != Start::Milliseconds;
    watch->timerset.active(this);
    (void)watch->leave();
    return true;
}
