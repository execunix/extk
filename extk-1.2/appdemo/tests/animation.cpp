/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "view/wndmain.h"
#include <cassert>
#include <cstdio>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

int main() {
    using namespace DemoAnimation;
    const ToyFrame initial;
    assert(sampleToy(0U) == initial && sampleToy(999U) == initial);
    const auto first = sampleToy(1000U);
    assert(first.alpha > initial.alpha && first.delta < initial.delta);
    assert(sampleToy(50999U) == first && sampleToy(51000U).alpha > first.alpha);

    // Sample the hold directly, without processing any earlier steps.
    const auto hold = sampleToy(2451000U);
    assert(hold.delta == 0.f && hold.alpha == 1.f && hold.scale == 1.f && hold.text == 0U);
    assert(hold == sampleToy(1951000U) && hold == sampleToy(3000999U));
    const auto leaving = sampleToy(3001000U);
    assert(leaving.alpha < 1.f && leaving.delta == 0.f && leaving.scale > 1.f);
    const auto last = sampleToy(4951000U);
    assert(last.alpha == 0.f && last.scale == 3.f && last.text == 0U);

    auto next = initial;
    next.text = 1U;
    assert(sampleToy(5001000U) == next && sampleToy(10051000U) == initial);
    assert(sampleToy(10100000ULL * 1000U + 2451000U) == hold);

    assert(sampleMenuOpacity(0U) == 0.);
    assert(sampleMenuOpacity(330000U) == .375);
    assert(sampleMenuOpacity(659999U) < .75);
    assert(sampleMenuOpacity(660000U) == .75 && sampleMenuOpacity(2000000U) == .75);
    assert(motionSteps(0, backDelayMs) == 0 && motionSteps(1, backDelayMs) == 1);
    assert(motionSteps(25, backDelayMs) == 1 && motionSteps(26, backDelayMs) == 2);
    assert(motionSteps(99, panelDelayMs) == 0 && motionSteps(100, panelDelayMs) == 1);
    assert(motionSteps(124, panelDelayMs) == 1 && motionSteps(125, panelDelayMs) == 2);
    assert(sampleBack(20, 161).x == 181 && sampleBack(20, 162).x == 0);
    assert(sampleBack(20, 500).offset == 500 && sampleBack(20, 501).offset == 0);

    // Compare skipping directly to a frame with the original one-step motion.
    for (const bool reverse : {false, true}) {
        const PanelFrame start{16, 82, reverse};
        PanelFrame expected = start;
        for (uint64 steps = 0; steps < 3000; ++steps) {
            const auto panel = advancePanel(start, steps);
            assert(panel.x == expected.x && panel.y == expected.y && panel.reverse == expected.reverse);
            expected.x += expected.reverse ? -2 : 2;
            expected.y += expected.reverse ? -1 : 1;
            if (expected.y > 480 || expected.y < 0) expected.reverse = !expected.reverse;
        }
    }
    std::puts("animation PASS");
}
