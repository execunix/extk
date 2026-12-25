/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "excallback.h"
#include "exwindow.h"
#include "exwatch.h"

enum CallbackFlags {
    fRemoved = 1 << 0,
    fHoldOff = 1 << 1,
};

// Equal priorities retain the existing newest-first order. A registration
// made during dispatch becomes eligible after the outermost call returns.
template <typename List, typename Entry>
static void insertCallback(List& callbacks, const Entry& cb, uint16 influx, uint16& change) {
    auto pos = callbacks.begin();
    while (pos != callbacks.end() && pos->prio < cb.prio) {
        ++pos;
    }
    const auto inserted = callbacks.insert(pos, cb);
    if (influx != 0U) {
        inserted->flag |= fHoldOff;
        change = 1U;
    }
}

template <typename List>
static void finishInvocation(List& callbacks, uint16& influx, uint16& change) {
    if (--influx != 0U || !change) {
        return;
    }
    for (auto it = callbacks.begin(); it != callbacks.end();) {
        if (it->flag & fRemoved) {
            it = callbacks.erase(it);
        } else {
            it->flag &= ~fHoldOff;
            ++it;
        }
    }
    change = 0U;
}

// Restore deferred registrations and removals even if a callback throws.
template <typename List>
class InvocationGuard {
    List& callbacks;
    uint16& influx;
    uint16& change;
public:
    InvocationGuard(List& callbacks, uint16& influx, uint16& change) noexcept
        : callbacks(callbacks), influx(influx), change(change) {
        ++influx;
    }
    ~InvocationGuard() noexcept {
        finishInvocation(callbacks, influx, change);
    }
    InvocationGuard(const InvocationGuard&) = delete;
    InvocationGuard& operator=(const InvocationGuard&) = delete;
};

// class ExCallbackList
//
bool ExCallbackList::CallbackList::remove2(const ExCallback& cb) {
    for (iterator i = begin(); i != end(); ++i) {
        // Be careful not to remove items from this list within the callback.
        if ((i->flag & fRemoved) == 0U && (*i).func == cb.func &&
            (*i).data == cb.data) {
            if (influx > 0U) {
                change = 1U;
                (*i).flag |= fRemoved;
            } else {
                erase(i);
            }
            return true; // tbd - all ?
        }
    }
    return false;
}

void ExCallbackList::CallbackList::push(const Callback& cb) {
    insertCallback(*this, cb, influx, change);
}

uint32 ExCallbackList::CallbackList::invoke(const void* object, const void* cbinfo) {
    uint32 r = Ex_Continue;
    InvocationGuard guard(*this, influx, change);
    for (iterator i = begin(); i != end();) {
        iterator it = i++;
        Callback& cb = *it;
        if (cb.flag & (fRemoved | fHoldOff)) {
            continue;
        }

        r = cb(object, cbinfo);

        if (ExIsHalt(r)) {
            r |= Ex_End;
            break;
        }
        // should remove by invoker ?
        if ((r & Ex_Remove) != 0U) {
            change = 1U;
            cb.flag |= fRemoved;
        }
        // should skip remain callbacks ?
        if ((r & Ex_Break) != 0U) {
            break;
        }
    }
    return r;
}

// class ExListenerList
//
// Compare the receiver/context and the matching callable representation.
static bool sameListenerCallback(const ExCallback& a, const ExCallback& b) noexcept {
    if (a.data != b.data) return false;
#if EX2CONF_DISABLE_STDCALL
    if (a.invoker != b.invoker) return false;
    if (a.invoker == &ExCallback::funcptr) return a.vfunc == b.vfunc;
#endif
    return a.func == b.func;
}

template <typename Match>
size_t ExListenerList::ListenerList::removeMatching(Match matches, bool all) {
    size_t count = 0;
    for (auto it = begin(); it != end();) {
        if ((it->flag & fRemoved) || !matches(*it)) {
            ++it;
            continue;
        }
        if (influx != 0U) {
            it->flag |= fRemoved;
            change = 1U;
            ++it;
        } else {
            it = erase(it);
        }
        ++count;
        if (!all) break;
    }
    return count;
}

bool ExListenerList::ListenerList::remove2(uint32 type, uint8 prio) {
    return removeMatching([type, prio](const Listener& item) {
        return item.type == type && item.prio == prio;
    }, false) != 0U;
}

bool ExListenerList::ListenerList::removeCallback(uint32 type, const ExCallback& cb) {
    return removeMatching([type, &cb](const Listener& item) {
        return item.type == type && sameListenerCallback(item, cb);
    }, false) != 0U;
}

size_t ExListenerList::ListenerList::removeAll() {
    return removeMatching([](const Listener&) { return true; }, true);
}

size_t ExListenerList::ListenerList::removeAll(uint32 type) {
    return removeMatching([type](const Listener& item) { return item.type == type; }, true);
}

void ExListenerList::ListenerList::push(const Listener& cb) {
    insertCallback(*this, cb, influx, change);
}

uint32 ExListenerList::ListenerList::invoke(uint32 type, const void* object, const void* cbinfo) {
    uint32 r = Ex_Continue;
    InvocationGuard guard(*this, influx, change);
    for (iterator i = begin(); i != end();) {
        iterator it = i++;
        Listener& cb = *it;
        if (cb.flag & (fRemoved | fHoldOff)) {
            continue;
        }
        if (cb.type != type) {
            continue;
        }
        r = cb(object, cbinfo);

        if (ExIsHalt(r)) {
            r |= Ex_End;
            break;
        }
        // should remove by invoker ?
        if ((r & Ex_Remove) != 0U) {
            change = 1U;
            cb.flag |= fRemoved;
        }
        // should skip remain callbacks ?
        if ((r & Ex_Break) != 0U) {
            break;
        }
    }
    return r;
}

// class ExWidget::ListenerList
//
void ExWidget::ListenerList::unlink(const ExLink::Node* node) noexcept {
    // A null node unlinks every managed listener when the sender dies.
    // Invocation saves an iterator to the next element, so defer erasure
    // until the outermost dispatch has finished.
    for (auto i = begin(); i != end();) {
        if (!i->binding || (node && i->binding.get() != node)) {
            ++i;
            continue;
        }
        if (influx != 0U) {
            i->binding.reset();
            i->flag |= fRemoved;
            change = 1U;
            ++i;
        } else {
            i = erase(i);
        }
        if (node) {
            break;
        }
    }
}

bool ExWidget::ListenerList::remove(const uint32 type, const uint8 prio) {
    for (iterator i = begin(); i != end(); ++i) {
        // Be careful not to remove items from this list within the callback.
        if ((i->flag & fRemoved) == 0U && (*i).type == type &&
            (*i).prio == prio) {
            if (influx > 0U) {
                i->binding.reset();
                change = 1U;
                (*i).flag |= fRemoved;
            } else {
                erase(i);
            }
            return true; // tbd - all ?
        }
    }
    return false;
}

void ExWidget::ListenerList::push(const Listener& cb) {
    insertCallback(*this, cb, influx, change);
}

uint32 ExWidget::ListenerList::invoke(ExWatch* watch, const uint32 type, const ExObject* object, const ExCbInfo* cbinfo) {
    uint32 r = Ex_Continue;
    InvocationGuard guard(*this, influx, change);
    for (iterator i = begin(); i != end();) {
        iterator it = i++;
        Listener& cb = *it;
        if (cb.flag & (fRemoved | fHoldOff)) {
            continue;
        }
        if (cb.type != type) {
            continue;
        }
        r = cb(object, cbinfo);

        if (watch != nullptr) {
            r |= watch->getHalt();
            if (ExIsHalt(r)) {
                r = watch->setHalt(r);
                break;
            }
        } else {
            if (ExIsHalt(r)) {
                r |= Ex_End;
                break;
            }
        }
        // should remove by invoker ?
        if ((r & Ex_Remove) != 0U) {
            cb.binding.reset();
            change = 1U;
            cb.flag |= fRemoved;
        }
        // should skip remain callbacks ?
        if ((r & Ex_Break) != 0U) {
            break;
        }
    }
    return r;
}

// class ExWindow::CallbackList
//
bool ExWindow::CallbackList::remove2(const ExCallback& cb) {
    for (iterator i = begin(); i != end(); ++i) {
        // Be careful not to remove items from this list within the callback.
        if ((i->flag & fRemoved) == 0U && (*i).func == cb.func &&
            (*i).data == cb.data) {
            if (influx > 0U) {
                change = 1U;
                (*i).flag |= fRemoved;
            } else {
                erase(i);
            }
            return true; // tbd - all ?
        }
    }
    return false;
}

void ExWindow::CallbackList::push(const Callback& cb) {
    insertCallback(*this, cb, influx, change);
}

uint32 ExWindow::CallbackList::invoke(ExWatch* watch, const ExObject* object, const ExCbInfo* cbinfo) {
    uint32 r = Ex_Continue;
    InvocationGuard guard(*this, influx, change);
    for (iterator i = begin(); i != end();) {
        iterator it = i++;
        Callback& cb = *it;
        if (cb.flag & (fRemoved | fHoldOff)) {
            continue;
        }

        r = cb(object, cbinfo);

        if (watch != nullptr) {
            r |= watch->getHalt();
            if (ExIsHalt(r)) {
                r = watch->setHalt(r);
                break;
            }
        } else {
            if (ExIsHalt(r)) {
                r |= Ex_End;
                break;
            }
        }
        // should remove by invoker ?
        if ((r & Ex_Remove) != 0U) {
            change = 1U;
            cb.flag |= fRemoved;
        }
        // should skip remain callbacks ?
        if ((r & Ex_Break) != 0U) {
            break;
        }
    }
    return r;
}
