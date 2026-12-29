/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __excbfunc_h__
#define __excbfunc_h__

#include "excallback.h"

// Widget drawing and window output callbacks share the core binding machinery.
struct ExDrawFunc : private ExPolyFunc<void(ExCanvas*, const ExWgtRes*, const ExRegion*), 4 * sizeof(void*)> {
private:
    using Target = ExPolyFunc<void(ExCanvas*, const ExWgtRes*, const ExRegion*), 4 * sizeof(void*)>;
    template <typename B, typename C, typename D>
    static constexpr void check() noexcept {
        static_assert(std::is_base_of_v<ExCanvas, B>, "Expected a canvas");
        static_assert(std::is_same_v<C, const ExWgtRes>, "Expected const widget resources");
        static_assert(std::is_base_of_v<ExRegion, D> && std::is_const_v<D>, "Expected a const region");
    }
public:
    using Target::capacity;
    using Target::bound;
    using Target::reset;
    using Target::operator bool;
    using Target::operator();
    ExDrawFunc() noexcept = default;
    template <typename A, typename B, typename C, typename D>
    ExDrawFunc(A* d, void (A::*f)(B*, C*, D*)) noexcept : Target(d, f) { check<B, C, D>(); }
    template <typename A, typename B, typename C, typename D>
    ExDrawFunc(void (*f)(A*, B*, C*, D*), A* d) noexcept : Target(f, d) { check<B, C, D>(); }
    ExDrawFunc(ExDrawFunc&& src) noexcept { moveFrom(src); }
    ExDrawFunc& operator=(ExDrawFunc&& src) noexcept {
        moveFrom(src);
        return *this;
    }
    [[nodiscard]] bool tryCopyFrom(const ExDrawFunc& src) noexcept {
        return Target::tryCopyFrom(src);
    }
    bool operator==(const ExDrawFunc& other) const noexcept {
        return Target::operator==(other);
    }
    template <typename F>
    static constexpr bool fits() noexcept {
        return std::is_nothrow_move_constructible_v<std::decay_t<F>> && Target::fits<F>();
    }
    template <typename F>
    [[nodiscard]] bool bind(F&& next) & {
        static_assert(fits<F>(), "Drawing captures must support nothrow movement");
        return Target::bind(std::forward<F>(next));
    }
};

struct ExFlushFunc : public ExPolyFunc<void(ExWindow*, const ExRegion*)> {
    ExFlushFunc() noexcept = default;
    template <typename A, typename W>
    ExFlushFunc(A* d, void (A::*f)(W*, const ExRegion*)) noexcept : ExPolyFunc(d, f) {}
    template <typename A, typename W>
    ExFlushFunc(void (*f)(A*, W*, const ExRegion*), A* d) noexcept : ExPolyFunc(f, d) {}
};

#endif//__excbfunc_h__
