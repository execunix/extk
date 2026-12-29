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

struct Sample { unsigned i; uint32 sub; };
struct Trial {
    std::unique_ptr<Receiver[]> receivers{new Receiver[Count]};
    std::unique_ptr<ExCallback[]> callbacks{new ExCallback[Count]};
    std::array<std::uint64_t, Count> expected{};
    std::vector<Sample> samples;
    ExWidget sender;
    Trial() {
        if (sender.init(nullptr)) std::exit(1);
        for (unsigned i = 0; i < Count; ++i) {
            if (!callbacks[i].tryCopyFrom(ExCallback(&receivers[i], targets[i]))) std::exit(1);
        }
    }
    void prepare(std::mt19937& rng) {
        samples.clear();
        expected.fill(0);
        std::array<unsigned, Count> ids;
        std::iota(ids.begin(), ids.end(), 0U);
        for (int b = 0; b < 5; ++b) {
            std::shuffle(ids.begin(), ids.end(), rng);
            for (unsigned i : ids) {
                const uint32 sub = rng() & 0xffffU;
                samples.push_back({i, sub});
                expected[i] += i + 1U + sub;
            }
        }
    }
    template <unsigned N>
    void measure(int r) {
        ExCallback::List<N> list;
        for (unsigned i = 0; i < Count; ++i) {
            receivers[i].sum = 0;
            if (!list.add(callbacks[i], Ex_CbUser + i, 5)) std::exit(1);
        }
        uint32 result = 0;
        const auto start = std::chrono::steady_clock::now();
        for (const auto& s : samples) {
            ExCbInfo info(Ex_CbUser + s.i, s.sub);
            result |= list.invoke(exWatchDisp, info.type, &sender, &info);
        }
        const auto stop = std::chrono::steady_clock::now();
        if (result != Ex_Continue) std::exit(1);
        for (unsigned i = 0; i < Count; ++i) {
            if (receivers[i].sum != expected[i]) std::exit(1);
        }
        const double elapsed = std::chrono::duration<double, std::nano>(stop - start).count();
        if (r >= 0) std::printf("%u,%zu,%d,%.5f\n", N, sizeof(list), r, elapsed / samples.size());
    }
};

int main() {
    ExWatch watch("buckets");
    exWatchDisp = &watch;
    Trial t;
    std::mt19937 input(417), order(702);
    std::array<void (Trial::*)(int), 9> runs{
        &Trial::measure<4>, &Trial::measure<16>, &Trial::measure<64>,
        &Trial::measure<256>, &Trial::measure<512>, &Trial::measure<1024>,
        &Trial::measure<2048>, &Trial::measure<4096>, &Trial::measure<8192>
    };
    std::puts("buckets,bytes,round,ns_per_event");
    for (int r = -1; r < 9; ++r) {
        t.prepare(input);
        std::shuffle(runs.begin(), runs.end(), order);
        for (const auto fn : runs) (t.*fn)(r);
    }
    exWatchDisp = nullptr;
}
