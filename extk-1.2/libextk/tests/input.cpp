/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <etbuttongroup.h>
#include <ethost.h>
#include <cassert>

static void testHostClose()
{
    EtHost host;
    assert(host.open("test", 80, 40, EtHost::Headless));
    EtInputMethod input;
    input.open(*host.window());
    input.target = [&]() -> EtTextInputTarget* {
        input.close();
        return nullptr;
    };
    input.update(); // no focused-widget fallback after the lookup closes the input context

    host.window()->addListener([](void* data, ExWidget*, ExCbInfo*) -> uint32 {
        static_cast<EtHost*>(data)->close();
        return Ex_Continue;
    }, &host, Ex_CbDestroyed);
    int lookups = 0;
    host.textTarget = [&]() -> EtTextInputTarget* {
        ++lookups;
        return nullptr;
    };
    (void)host.onKey.link(host.lifetime(), [&](EtHost*, EtHostKey*) { host.close(); });
    assert(!host.dispatchKey({EtKeyCode::Char, 0, 0, "가"}));
    assert(!host.window() && !lookups);
    assert(!host.dispatchTextInput({EtTextInput::Commit, "글"}) && !lookups);
    assert(host.open("next", 80, 40, EtHost::Headless));
}

// The input gates of EtHost: lifetime-bound lambdas and member functions,
// out fields, blocking.
static void testHostGates()
{
    EtHost host;
    assert(host.open("gates", 80, 40, EtHost::Headless));
    int sizes = 0;
    EtHostSize last{0, 0};
    {
        ExLife view; // a receiver that dies before the host
        (void)host.onResize.link(view.weak(), [&](EtHost* sender, const EtHostSize* size) {
            assert(sender == &host);
            ++sizes;
            last = *size;
        });
        assert(host.resizeHeadless(100, 50) && sizes == 1);
        assert(last.width == 100 && last.height == 50);
        assert(host.resizeHeadless(100, 50) && sizes == 1); // same size: no call
    }
    assert(!host.onResize.linked());
    assert(host.resizeHeadless(120, 60) && sizes == 1); // the receiver is gone

    // A consumed key ends the routing; a blocked gate sees no key.
    struct Keys {
        ExLife life;
        int calls = 0;
        ExWeakLife lifetime() const { return life.weak(); }
        uint32 onKey(EtHost*, EtHostKey* offer) {
            ++calls;
            offer->consumed = offer->key.code == EtKeyCode::Tab;
            return Ex_Continue;
        }
    } keys;
    (void)host.onKey.link(&keys, &Keys::onKey);
    assert(host.dispatchKey({EtKeyCode::Tab, 0, 0, ""}) && keys.calls == 1);
    (void)host.dispatchKey({EtKeyCode::Left, 0, 0, ""});
    assert(keys.calls == 2);
    (void)host.onKey.block();
    (void)host.dispatchKey({EtKeyCode::Tab, 0, 0, ""});
    assert(keys.calls == 2 && host.onKey.linked());
    host.onKey.unblock();

    // A lambda may return Ex_Remove to unlink itself.
    int frames = 0;
    (void)host.onKey.link(host.lifetime(), [&](EtHost*, EtHostKey*) -> uint32 {
        ++frames;
        return Ex_Remove;
    });
    (void)host.dispatchKey({EtKeyCode::Left, 0, 0, ""});
    assert(frames == 1 && !host.onKey.linked());
    host.close();
}

static void testButtonLink()
{
    EtButton button;
    button.init(nullptr, "button", "Button");
    struct Group {
        int calls = 0;
        uint32 count(ExWidget*, ExCbInfo*) {
            ++calls;
            return Ex_Continue;
        }
    } group;
    ExLife owner;
    const ExWeakLife first = owner.weak();
    const ExLink handle = button.linkGroup(first, &group, &Group::count);
    assert(handle.linked());
    assert(!button.linkGroup(first, &group, &Group::count).linked());
    button.invokeListener(Ex_CbActivate);
    assert(group.calls == 1);

    owner.invalidate();
    assert(first.expired() && !handle.linked());
    assert(!button.linkGroup(first, &group, &Group::count).linked());
    const auto second = button.linkGroup(owner.weak(), &group, &Group::count);
    assert(second.linked() && second.unlink());
    button.invokeListener(Ex_CbActivate);
    assert(group.calls == 1);

    const auto third = button.linkGroup(owner.weak(), &group, &Group::count);
    assert(third.linked());
    button.destroy();
    assert(!third.linked());
    assert(!button.linkGroup(owner.weak(), &group, &Group::count).linked());
}

void testInput()
{
    testHostClose();
    testHostGates();
    testButtonLink();

    ExWindow window;
    window.init("groups", 320, 200);
    EtButton first, second, shared;
    first.init(&window, "first", "First");
    second.init(&window, "second", "Second");
    shared.init(&window, "shared", "Shared");

    EtButtonGroup right;
    assert(right.addButton(&second, 1));
    assert(right.setCheckedId(1));
    {
        EtButtonGroup left;
        assert(left.addButton(&first, 1));
        assert(left.addButton(&shared, 2));
        assert(left.setCheckedId(2));
        assert(!right.addButton(&shared, 2));
        assert(left.isChecked(2) && right.isChecked(1) && !right.isChecked(2));
        right.setExclusive(false);
        assert(!right.addButton(&shared, 2));
        right.setExclusive(true);
    }

    // The previous group has gone away. Admitting an already checked button
    // must preserve the existing selection in the destination group.
    assert(right.addButton(&shared, 2));
    assert(right.isChecked(1) && !right.isChecked(2));
    shared.invokeListener(Ex_CbActivate);
    assert(!right.isChecked(1) && right.isChecked(2));

    // A new lifetime at the same address can join another group.
    shared.destroy();
    assert(!right.setCheckedId(2));
    shared.init(&window, "reused", "Reused");
    EtButtonGroup next;
    assert(next.addButton(&shared, 1));
    assert(right.addButton(&first, 2));
    assert(right.setCheckedId(2));
    shared.invokeListener(Ex_CbActivate);
    assert(next.isChecked(1) && right.isChecked(2));
    window.destroy();
}
