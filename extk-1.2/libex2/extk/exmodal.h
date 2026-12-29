/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exmodal_h__
#define __exmodal_h__

#include "extypes.h"
#include <atomic>

enum class ExModalEnd : uint8 {
    Pending, Answered, Cancelled, Halted, Invalid, DepthLimit
};

struct ExModalResult {
    ExModalEnd end;
    void* value;
};

// Copy this token into responders. A nonempty token identifies one registration,
// even if a later call reuses the same stack address. It does not own the watch.
class ExModalHandle {
    friend class ExWatch;
    const ExWatch* owner = nullptr;
    uint64 id = 0;
    ExModalHandle(const ExWatch* watch, uint64 serial) noexcept : owner(watch), id(serial) {}
public:
    ExModalHandle() noexcept = default;
    explicit operator bool() const noexcept { return id != 0; }
};

// Use a fresh local control per call. Keep it on the watch thread and unwind
// in reverse order, including early returns between beginModal and runModal.
struct ExModalCtrl {
private:
    friend class ExWatch;
    std::atomic<ExModalEnd> end{ExModalEnd::Pending};
    bool running = false;
    void* result = nullptr;
    ExModalCtrl* previous = nullptr;
    ExWatch* owner = nullptr;
    uint64 id = 0;
public:
    ExModalCtrl() noexcept = default;
    ~ExModalCtrl() noexcept;
    ExModalCtrl(const ExModalCtrl&) = delete;
    ExModalCtrl& operator=(const ExModalCtrl&) = delete;
    ExModalCtrl(ExModalCtrl&&) = delete;
    ExModalCtrl& operator=(ExModalCtrl&&) = delete;
    ExModalEnd status() const noexcept { return end.load(std::memory_order_acquire); }
};

#endif//__exmodal_h__
