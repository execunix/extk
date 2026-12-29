/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "bench.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <numeric>
#include <random>
#include <vector>

using Clock = std::chrono::steady_clock;
using WideList = ExCallback::List<8192>;
struct Event {
    ExWidget* sender;
    uint32 type;
    uint32 sub;
};

enum Route { Direct, Bound, Index, Widget, Wide };
const char* const names[] = {"switch", "switch_cb", "index_cb", "widget", "wide"};
struct Plan {
    unsigned step;
    unsigned widgets;
    unsigned blocks;
    const char* pattern;
};

static void check(bool ok) {
    if (!ok) {
        std::fputs("Dispatch check failed\n", stderr);
        std::exit(1);
    }
}

struct Fixture {
    const Plan plan;
    const unsigned per;
    std::unique_ptr<Receiver[]> receivers{new Receiver[Count]};
    std::unique_ptr<ExCallback[]> callbacks{new ExCallback[Count]};
    std::unique_ptr<ExWidget[]> widgets;
    Router router{receivers.get(), callbacks.get()};
    std::unique_ptr<WideList> wide;
    std::vector<Event> events;
    std::array<std::uint64_t, Count> expected{};
    std::array<unsigned, Count> order{};

    explicit Fixture(Plan p) : plan(p), per(Count / p.widgets), widgets(new ExWidget[p.widgets]) {
        for (unsigned w = 0; w < p.widgets; ++w) check(widgets[w].init(nullptr) == 0);
        std::iota(order.begin(), order.end(), 0U);
        for (unsigned i : order) check(callbacks[i].tryCopyFrom(ExCallback(&receivers[i], targets[i])));
        if (p.pattern[0] == 's') {
            std::mt19937 reg(9981);
            std::shuffle(order.begin(), order.end(), reg);
        }
        if (p.widgets == 1 && p.pattern[0] == 'u') wide.reset(new WideList);
        events.reserve(Count * p.blocks);
    }
    void prepare(std::mt19937& rng) {
        events.clear();
        expected.fill(0);
        std::array<unsigned, Count> ids;
        std::iota(ids.begin(), ids.end(), 0U);
        for (unsigned b = 0; b < plan.blocks; ++b) {
            std::shuffle(ids.begin(), ids.end(), rng);
            for (unsigned j : ids) {
                const unsigned i = plan.pattern[0] == 'h'
                    ? (j >= Count / 10 ? 0U : 1U + rng() % (Count - 1)) : j;
                const uint32 sub = rng() & 0xffffU;
                events.push_back({&widgets[i / per], Ex_CbUser + i * plan.step, sub});
                expected[i] += i + 1U + sub;
            }
        }
    }
    template <Route R, unsigned Step>
    __attribute__((noinline)) uint32 loop() {
        uint32 result = 0;
        for (const auto& event : events) {
            ExCbInfo info(event.type, event.sub);
            if constexpr (R == Direct) {
                if constexpr (Step == 1) result |= router.dense(event.sender, &info);
                if constexpr (Step == 4) result |= router.skew(event.sender, &info);
                if constexpr (Step == 257) result |= router.sparse(event.sender, &info);
            } else if constexpr (R == Bound) {
                result |= router.bound(event.sender, &info);
            } else if constexpr (R == Index) {
                const unsigned i = info.type - Ex_CbUser;
                if (i < Count) result |= callBound(callbacks[i], event.sender, &info);
            } else if constexpr (R == Widget) {
                result |= event.sender->invokeListener(info.type, &info);
            } else {
                result |= wide->invoke(exWatchDisp, info.type, event.sender, &info);
            }
        }
        return result;
    }
    template <Route R, unsigned Step = 1>
    void time(int round) {
        const auto setup = Clock::now();
        if constexpr (R == Widget || R == Wide) {
            for (unsigned i : order) {
                const uint32 id = Ex_CbUser + i * plan.step;
                if constexpr (R == Widget) check(widgets[i / per].addListener(callbacks[i], id));
                else check(wide->add(callbacks[i], id, 5));
            }
        }
        const auto ready = Clock::now();
        for (unsigned i = 0; i < Count; ++i) receivers[i].sum = 0;
        const auto start = Clock::now();
        const uint32 result = loop<R, Step>();
        const auto stop = Clock::now();
        check(result == Ex_Continue);
        for (unsigned i = 0; i < Count; ++i) check(receivers[i].sum == expected[i]);
        if constexpr (R == Widget || R == Wide) {
            for (unsigned i : order) check(callbacks[i].unbind());
        }
        if (round >= 0) {
            const double ns = std::chrono::duration<double, std::nano>(stop - start).count();
            const double us = std::chrono::duration<double, std::micro>(ready - setup).count();
            std::printf("%s,%u,%u,%u,%s,%d,%zu,%.5f,%.2f\n", plan.pattern, plan.step,
                        plan.widgets, per, names[R], round, events.size(), ns / events.size(),
                        R == Widget || R == Wide ? us : 0.0);
        }
    }
    void run() {
        std::mt19937 input(417), sequence(702);
        std::vector<Route> routes{Direct, Widget};
        if (plan.step == 1) {
            routes.push_back(Bound);
            routes.push_back(Index);
        }
        if (wide) routes.push_back(Wide);
        for (int r = -1; r < 9; ++r) {
            prepare(input);
            std::shuffle(routes.begin(), routes.end(), sequence);
            for (const Route route : routes) {
                switch (route) {
                case Direct:
                    if (plan.step == 1) time<Direct, 1>(r);
                    if (plan.step == 4) time<Direct, 4>(r);
                    if (plan.step == 257) time<Direct, 257>(r);
                    break;
                case Bound: time<Bound>(r); break;
                case Index: time<Index>(r); break;
                case Widget: time<Widget>(r); break;
                case Wide: time<Wide>(r); break;
                }
            }
            std::fflush(stdout);
        }
    }
};

int main() {
    ExWatch watch("dispatch");
    exWatchDisp = &watch;
    std::fprintf(stderr, "ExCallback=%zu List4=%zu List8192=%zu ExWidget=%zu Receiver=%zu Member=%zu\n",
                 sizeof(ExCallback), sizeof(ExCallback::List<4>), sizeof(WideList),
                 sizeof(ExWidget), sizeof(Receiver), sizeof(Member));
    std::puts("pattern,step,widgets,per_widget,route,round,events,ns_per_event,attach_us");
    const Plan plans[] = {
        {1, 1, 5, "uniform"}, {1, 10, 10, "uniform"}, {1, 50, 20, "uniform"},
        {1, 100, 20, "uniform"}, {1, 250, 20, "uniform"}, {1, 500, 20, "uniform"},
        {1, 1000, 20, "uniform"}, {1, 5000, 20, "uniform"},
        {4, 1, 3, "uniform"}, {257, 1, 5, "uniform"},
        {1, 1, 4, "shuffled"}, {1, 1, 5, "hot"}, {1, 5000, 20, "hot"}
    };
    for (const auto& p : plans) Fixture(p).run();
    exWatchDisp = nullptr;
}
