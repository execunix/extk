/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "excallback.h"
#include "exlink.h"
#include "exwatch.h"
#include <cstdlib>
#include <charconv>
#include <cstdint>

ExCallbackPoolBase::ExCallbackPoolBase(size_t capacity, const char* name, ExWatch* owner) noexcept
    : usage{capacity, 0, 0, 0, 0}, watch(owner) {
    if (!name) name = "callback";
    for (size_t i = 0; i + 1 < sizeof(label) && name[i]; ++i) label[i] = name[i];
    if (watch) {
        nextPool = watch->callbackPools;
        watch->callbackPools = this;
    }
}

ExCallbackPoolBase::~ExCallbackPoolBase() noexcept {
    flushWarnings();
    if (watch) {
        ExCallbackPoolBase** link = &watch->callbackPools;
        while (*link != this) link = &(*link)->nextPool;
        *link = nextPool;
    }
}

void ExCallbackPoolBase::initialize(Slot* storage) noexcept {
    for (size_t i = 0; i < usage.capacity; ++i) {
        Slot& slot = storage[i];
        slot.pool = this;
        slot.next = freeHead;
        freeHead = &slot;
    }
}

void ExCallbackPoolBase::shutdown(Slot* storage) noexcept {
    for (size_t i = 0; usage.used && i < usage.capacity; ++i) {
        if (storage[i].owner) storage[i].unbind();
    }
    if (usage.used) {
        // A running list still has deferred removals pointing into this pool.
        exassert(!usage.used);
        std::abort();
    }
}

ExCallbackPoolBase::Slot* ExCallbackPoolBase::acquire(const ExCallback& source) noexcept {
    auto* const slot = static_cast<Slot*>(freeHead);
    if (!slot || !slot->tryCopyFrom(source)) {
        ++usage.failures;
        return nullptr;
    }
    freeHead = slot->next;
    if (++serial == 0) ++serial; // zero denotes a free or retired slot
    slot->generation = serial;
    ++usage.used;
    usage.peak = std::max(usage.peak, usage.used);
    if (armed && usage.used >= usage.capacity - usage.capacity / 5) {
        armed = false;
        ++usage.warnings;
        pending = usage.used;
        if (watch) watch->callbackWarningPending = true;
        else flushWarnings();
    }
    return slot;
}

void ExCallbackPoolBase::release(ExCallback& node) noexcept {
    auto& slot = static_cast<Slot&>(node);
    ExCallbackPoolBase& pool = *slot.pool;
    slot.generation = 0;
    if (!slot.reset()) std::abort(); // pool nodes cannot be borrowed by a gate
    slot.flags = 0;
    slot.next = pool.freeHead;
    pool.freeHead = &slot;
    if (--pool.usage.used <= pool.usage.capacity * 7 / 10) pool.armed = true;
}

namespace {
// Keep diagnostics independent of stdio buffering and locale setup.
struct CallbackWarning {
    char message[256];
    char* out = message;
    char* const end = message + sizeof(message) - 2;

    void text(const char* s) noexcept {
        while (*s && out < end) *out++ = *s++;
    }
    void number(uint64 value, int base = 10) noexcept {
        out = std::to_chars(out, end, value, base).ptr;
    }
    void writeLine() noexcept {
        *out++ = '\n';
#ifdef WIN32
        *out = '\0';
        OutputDebugStringA(message);
        DWORD written;
        (void)WriteFile(GetStdHandle(STD_ERROR_HANDLE), message, static_cast<DWORD>(out - message),
                        &written, nullptr);
#else
        const auto written = ::write(STDERR_FILENO, message, static_cast<size_t>(out - message));
        (void)written;
#endif
    }
};
} // namespace

void ExCallbackPoolBase::flushWarnings() noexcept {
    if (!pending) return;
    CallbackWarning log;
    log.text("WARN ExCallbackPool ");
    log.text(label);
    log.text(" used="); log.number(pending);
    log.text("/"); log.number(usage.capacity);
    log.text(" peak="); log.number(usage.peak);
    log.text(" failures="); log.number(usage.failures);
    log.text(" warnings="); log.number(usage.warnings);
    pending = 0;
    log.writeLine();
}

void ExCallback::warnReuse(const char* operation, const char* reason) noexcept {
    if (pendingRemoval()) {
        if (flags & ListBase::fWarned) return;
        flags |= ListBase::fWarned;
    }
    CallbackWarning log;
    log.text("WARN ExCallback ");
    log.text(reason);
    log.text(" op="); log.text(operation);
    log.text(" cb=0x"); log.number(reinterpret_cast<std::uintptr_t>(this), 16);
    if (owner) {
        log.text(" owner=0x"); log.number(reinterpret_cast<std::uintptr_t>(owner), 16);
        log.text(" type="); log.number(type);
        log.text(" prio="); log.number(prio);
    }
    log.writeLine();
}

bool ExCallback::canRebind() noexcept {
    if (pendingConflict("rebind")) return false;
    if (busy || gates) {
        warnReuse("rebind", busy ? "busy-capture" : "borrowed-capture");
        return false;
    }
    return bound();
}

bool ExCallback::replaceMethod(const Method& next) noexcept {
    if (!canRebind()) return false;
    if (plain) {
        // The invoker loaded the current receiver and function before entry.
        method = next;
    } else {
        if (!Target::reset()) return false;
        ::new (&method) Method(next);
        plain = true;
    }
    return true;
}

ExCallback::~ExCallback() noexcept {
    if (busy) {
        // The closure itself is still executing or being constructed/destroyed.
        exassert(!busy);
        std::abort();
    }
    if (owner) owner->detach(*this);
    while (gates) gates->releaseCapture();
    (void)reset();
}

bool ExCallback::unbind() noexcept {
    return owner && owner->remove(*this);
}

bool ExCallback::reset() noexcept {
    if (pendingConflict("reset")) return false;
    if (owner || gates || !Target::reset()) return false;
    watchReady = false;
    return true;
}

void ExCallback::ListBase::insert(ExCallback*& head, ExCallback& cb, uint32 type,
                                  uint8 prio, uint8 flags) noexcept {
    ExCallback** link = &head;
    while (*link && (*link)->prio < prio) { // newest first for equal priority
        link = &(*link)->next;
    }
    cb.owner = this;
    cb.type = type;
    cb.prio = prio;
    cb.flags = flags;
    cb.prevLink = link;
    cb.next = *link;
    if (cb.next) cb.next->prevLink = &cb.next;
    *link = &cb;
    ++count;
    if (active) {
        cb.flags |= fHoldOff;
        changed = true;
    }
}

void ExCallback::ListBase::detach(ExCallback& cb) noexcept {
    for (Frame* f = active; f; f = f->outer) {
        if (f->current == &cb) f->current = nullptr;
        if (f->next == &cb) f->next = cb.next;
    }
    *cb.prevLink = cb.next;
    if (cb.next) cb.next->prevLink = cb.prevLink;
    --count;
    cb.owner = nullptr;
    cb.prevLink = nullptr;
    cb.next = nullptr;
    if (cb.flags & fOwned) {
        delete static_cast<Owned*>(&cb);
    } else if (cb.flags & fPooled) {
        ExCallbackPoolBase::release(cb);
    } else {
        cb.flags = 0;
    }
}

bool ExCallback::ListBase::remove(ExCallback& cb) noexcept {
    if (cb.flags & fRemoved) return false;
    if (active) {
        cb.flags |= fRemoved;
        if (cb.flags & fPooled) {
            static_cast<ExCallbackPoolBase::Slot&>(cb).generation = 0;
        }
        changed = true;
        if (cb.flags & fOwned) {
            static_cast<Owned&>(cb).binding.reset();
        }
    } else {
        detach(cb);
    }
    return true;
}

void ExCallback::ListBase::finish(ExCallback* head) noexcept {
    for (ExCallback* cb = head; cb;) {
        ExCallback* const next = cb->next;
        if (cb->flags & fRemoved) {
            detach(*cb);
        } else {
            cb->flags &= ~fHoldOff;
        }
        cb = next;
    }
}

uint32 ExCallback::ListBase::dispatch(Frame& frame, ExWatch* watch, uint32 type,
                                      const void* object, const void* info) {
    uint32 r = Ex_Continue;
    while (frame.next) {
        ExCallback* const cb = frame.next;
        frame.next = cb->next;
        if ((cb->flags & (fRemoved | fHoldOff)) || cb->type != type) continue;

        frame.current = cb;
        r = (*cb)(object, info);
        if (watch) r |= watch->getHalt();
        if (ExIsHalt(r)) {
            return watch ? watch->setHalt(r) : (r | Ex_End);
        }
        if ((r & Ex_Remove) && frame.current) {
            remove(*frame.current);
        }
        if (r & Ex_Break) break;
    }
    return r;
}
