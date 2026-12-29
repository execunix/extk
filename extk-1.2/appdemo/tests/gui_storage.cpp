/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "exapp.h"
#include "exrender.h"
#include "watch_alloc.h"
#include <cassert>
#include <cstdio>
#include <cstring>

#ifdef NDEBUG
#error Tests require assertions
#endif

namespace {
void populate(ExRegion& r, uint64 bits) {
    r.clear();
    for (int i = 0; i < 64; ++i) {
        if (bits & (uint64{1} << i))
            r.combine(ExBox(i % 8, i / 8, i % 8 + 1, i / 8 + 1));
    }
    assert(!r.overflowed());
}

void check(const ExRegion& r, uint64 bits) {
    assert(!r.overflowed() && r.n_boxes <= r.size);
    for (int i = 0; i < 64; ++i)
        assert(r.contain(i % 8, i / 8) == ((bits >> i) & 1));
}

void regions() {
    ExRegion::Storage<64> left, right, result;
    ExRegion a, b, out;
    assert(a.bindStorage(left) && b.bindStorage(right) && out.bindStorage(result));
    uint64 x = 123, y = 456;
    for (int i = 0; i < 500; ++i) {
        x = x * 6364136223846793005ULL + 1;
        y = y * 1442695040888963407ULL + 1;
        populate(a, x);
        populate(b, y);
        out = a;
        out.combine(b);
        check(out, x | y);
        out.copy(a);
        out.intersect(b);
        check(out, x & y);
        out = a;
        out.subtract(b);
        check(out, x & ~y);
        out = a;
        out.x_or(b);
        check(out, x ^ y);
        out.x_or(out);
        check(out, 0);
        check(a, x);
        check(b, y);
    }
    a.setRect(ExBox(1, 2, 10, 20));
    a.shrink(2, 3);
    assert(a == ExBox(3, 5, 8, 17));
    a.shrink(-2, -3);
    assert(a == ExBox(1, 2, 10, 20));

    ExRegion::Storage<2> pair;
    ExRegion reuse;
    {
        ExRegion small;
        assert(small.bindStorage(pair) && !reuse.bindStorage(pair));
        small.combine(ExBox(0, 0, 1, 1));
        small.combine(ExBox(2, 0, 3, 1));
        check(small, 5);
        ExBox boxes[2] = {ExBox(7), ExBox(8)};
        int32 count;
        assert(!small.getRects(nullptr, 0, count) && count == 2);
        assert(!small.getRects(boxes, 1, count) && count == 2 && boxes[0] == ExBox(7));
        assert(small.getRects(boxes, 2, count) && count == 2 && boxes[1] == small.boxes[1]);
        small.combine(ExBox(4, 0, 5, 1));
        assert(small.overflowed() && small.empty() && small.extent == ExBox(0));
        assert(!small.getRects(boxes, 2, count));
        small.intersect(ExBox(0));
        assert(small.overflowed() && small.empty());
        small.combine(ExBox(0, 0, 1, 1));
        assert(small.overflowed() && small.empty());
        small.clear();
        assert(!small.overflowed() && small.getRects(nullptr, 0, count) && !count);
        populate(b, 21);
        small.copy(b);
        assert(small.overflowed() && small.empty());
        small.setRect(ExBox(0, 0, 1, 1));
        check(small, 1);
        // The input has three intervals. Direct XOR only needs room for
        // the two surviving intervals, then fails on a four-interval result.
        small.x_or(b);
        check(small, 20);
        small.setRect(ExBox(6, 0, 7, 1));
        small.x_or(b);
        assert(small.overflowed() && small.empty());
        check(b, 21);
    }
    assert(reuse.bindStorage(pair));
    populate(reuse, 5);
    reuse.setRect(reuse.boxes[1]);
    check(reuse, 4);
    assert(!ExRegion::poolFailed()); // Caller overflow is local.
}

void redraw() {
    ExRegion::Storage<1> damage, output;
    ExCanvas canvas;
    ExRegion painted;
    ExWindow window;
    char name[16];
    assert(window.bindNameBuffer(name, sizeof(name)) && !window.init("paint", 8, 8));
    assert(canvas.update.bindStorage(damage) && painted.bindStorage(output));
    ExRender::render(&canvas, &window, &painted);
    canvas.update.setRect(ExBox(0, 0, 1, 1));
    canvas.update.combine(ExBox(2, 0, 3, 1));
    assert(canvas.update.overflowed());
    ExRender::render(&canvas, &window, &painted);
    assert(painted == ExBox(0, 0, 8, 8));
    assert(!canvas.update.overflowed() && canvas.update.empty());
    window.destroy();
}

struct Owner {
    int expected = 3, notifications = 0, returned = 0;
    int other = 0;
    static void release(void* ptr, ExWidget* w) noexcept {
        auto& owner = *static_cast<Owner*>(ptr);
        assert(owner.notifications == owner.expected);
        assert(w->id == ++owner.returned);
        ExApp::collect(); // Already collecting.
    }
    uint32 destroyed(ExWidget* w, ExCbInfo*) {
        assert(!w->getParent() && !w->getChildHead());
        assert(w->id == ++notifications);
        ExApp::collect(); // Cannot return a child before its parent's callback.
        assert(!returned);
        return Ex_Continue;
    }
    uint32 collision(ExWidget*, ExCbInfo*) {
        ++other;
        return Ex_Remove;
    }
};

void widgets() {
    Owner owner;
    char names[3][16];
    ExWindow window;
    ExWidget child, leaf;
    assert(window.bindNameBuffer(names[0], sizeof(names[0])));
    assert(child.bindNameBuffer(names[1], sizeof(names[1])));
    assert(leaf.bindNameBuffer(names[2], sizeof(names[2])));
    assert(!leaf.bindNameBuffer(names[2], sizeof(names[2])));
    assert(window.init("window", 8, 8) == 0);
    assert(child.init(&window, "child") == 0);
    assert(leaf.init(&child, "0123456789abcdef") == 1);
    assert(!leaf.getParent() && !child.getChildHead());
    assert(leaf.init(&child, "leaf") == 0);
    assert(!leaf.setName("longer than the buffer"));
    assert(!strcmp(leaf.getName(), "leaf"));
    assert(leaf.setName(leaf.getName() + 1) && !strcmp(leaf.getName(), "eaf"));
    ExCallback first(&owner, &Owner::destroyed), second(&owner, &Owner::destroyed);
    ExCallback third(&owner, &Owner::destroyed), collision(&owner, &Owner::collision);
    leaf.id = 1;
    child.id = 2;
    window.id = 3;
    for (ExWidget* w : {&leaf, &child, static_cast<ExWidget*>(&window)})
        assert(w->setReclaimer(&owner, &Owner::release));
    assert(leaf.addListener(first, Ex_CbDestroyed));
    assert(child.addListener(second, Ex_CbDestroyed));
    assert(window.addListener(third, Ex_CbDestroyed));
    // Full type comparison remains necessary inside a four-head bucket.
    assert(leaf.addListener(collision, Ex_CbDestroyed + 4));
    leaf.invokeListener(Ex_CbDestroyed + 4);
    leaf.invokeListener(Ex_CbDestroyed + 4);
    assert(owner.other == 1 && !owner.notifications);
    assert(leaf.addListener(collision, Ex_CbDestroyed + 4));
    assert(window.destroy() == 0 && window.destroy() == 1);
    assert(!leaf.setReclaimer(nullptr, nullptr));
    ExApp::addCollectWidget(&child);
    assert(owner.notifications == 3 && !owner.returned && owner.other == 1);
    ExApp::collect();
    ExApp::collect();
    assert(owner.returned == 3);

    Owner next;
    next.expected = 1;
    window.id = 1;
    assert(window.init("again", 8, 8) == 0);
    assert(window.setReclaimer(&next, &Owner::release));
    assert(third.unbind());
    ExCallback last(&next, &Owner::destroyed);
    assert(window.addListener(last, Ex_CbDestroyed));
    ExApp::addCollectWindow(&window);
    ExApp::addCollectWindow(&window);
    ExApp::collect();
    assert(next.notifications == 1 && next.returned == 1);
    {
        ExWindow shortLived;
        ExApp::addCollectWindow(&shortLived);
    }
    ExApp::collect(); // An expired native queue entry unlinked itself.
}
} // namespace

int main() {
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    regions();
    redraw();
    widgets();
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
    std::printf("alloc=0 free=0 ");
#endif
    std::puts("GUI storage and collection PASS");
}
