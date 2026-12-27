/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <exwidget.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <new>

// Single-threaded probe. Record ordinary operator new requests without allocating.
static bool recording = false;
static std::array<std::size_t, 24> sizes;
static std::size_t calls, bytes;

void* operator new(std::size_t n) {
    if (recording) {
        if (calls < sizes.size()) sizes[calls] = n;
        ++calls;
        bytes += n;
    }
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc();
}

void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

template <typename F>
void allocations(const char* operation, F f) {
    calls = bytes = 0;
    recording = true;
    f();
    recording = false;
    std::printf("%s new %zu bytes %zu [", operation, calls, bytes);
    for (std::size_t i = 0; i < calls && i < sizes.size(); ++i) {
        std::printf(" %zu", sizes[i]);
    }
    std::printf(" ]\n");
}

struct Receiver : ExWidget {
    std::size_t count = 0;

    uint32 handle(ExWidget*, ExCbInfo* info) {
        if (info->type == Ex_CbActivate) ++count;
        return Ex_Continue;
    }

    static void sizesOf() {
        std::printf("ExCallback %zu Listener %zu ExConnection %zu\n",
                    sizeof(ExCallback), sizeof(Listener), sizeof(ExConnection));
    }
};

static void testSizes() {
    Receiver rx;
    ExWidget source;
    source.init(nullptr);
    rx.init(nullptr);
    Receiver::sizesOf();
    const auto dispatch = [&] {
        for (int i = 0; i < 10000; ++i) source.invokeListener(Ex_CbActivate);
    };
    allocations("addListener", [&] { source.addListener(&rx, &Receiver::handle, Ex_CbActivate); });
    allocations("unmanaged dispatch 10000 times", dispatch);
    assert(rx.count == 10000);
    source.removeListener(Ex_CbActivate);

    ExConnection a, b;
    allocations("connect cold", [&] { a = source.connect(&rx, &Receiver::handle, Ex_CbActivate); });
    allocations("connect warm", [&] { b = source.connect(&rx, &Receiver::handle, Ex_CbActivate); });
    assert(a.connected() && b.connected());
    allocations("disconnect", [&] { a.disconnect(); });
    assert(!a.connected() && b.connected());
    allocations("managed dispatch 10000 times", dispatch);
    assert(rx.count == 20000);
    rx.destroy();
    assert(!b.connected());
    source.destroy();
}

int main() {
    testSizes();
    using Clock = std::chrono::steady_clock;
    for (const int n : {1, 8}) {
        ExWidget senders[2];
        Receiver r[2];
        for (int i = 0; i < 2; ++i) {
            senders[i].init(nullptr);
            r[i].init(nullptr);
        }
        for (int i = 0; i < n; ++i) {
            senders[0].addListener(&r[0], &Receiver::handle, Ex_CbActivate);
            senders[1].connect(&r[1], &Receiver::handle, Ex_CbActivate);
        }
        constexpr int runs = 21;
        constexpr int iters = 500000;
        std::array<double, runs> times[2];
        // Alternate the order for every pair, including the first two warmups.
        for (int k = -2; k < runs; ++k) {
            for (int j = 0; j < 2; ++j) {
                const int id = (j + k + 2) % 2;
                auto& s = senders[id];
                const auto t0 = Clock::now();
                for (int i = 0; i < iters; ++i) s.invokeListener(Ex_CbActivate);
                const auto t1 = Clock::now();
                if (k >= 0) {
                    times[id][k] = std::chrono::duration<double, std::nano>(t1 - t0).count() / iters;
                }
            }
        }
        for (int i = 0; i < 2; ++i) {
            assert(r[i].count == static_cast<std::size_t>(runs + 2) * iters * n);
            auto& t = times[i];
            std::sort(t.begin(), t.end());
            std::printf("n=%d managed=%d min %.2f median %.2f max %.2f ns/dispatch\n",
                        n, i, t.front(), t[runs / 2], t.back());
            senders[i].destroy();
            r[i].destroy();
        }
    }
}
