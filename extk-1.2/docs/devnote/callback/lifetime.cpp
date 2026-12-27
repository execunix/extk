/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <exwidget.h>
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error assertions must be enabled
#endif

struct Sender final : ExWidget {
    ExConnection self;
    ExConnection external;
    int calls = 0;
    bool destroyedHook = false;

    uint32 notifySelf(ExWidget*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }

    void onWidgetDestroyed() override {
        assert(!self.connected());
        assert(external.connected());
        assert(lifetime().expired());
        destroyedHook = true;
    }
};

struct Receiver final : ExWidget {
    Sender* source = nullptr;
    int calls = 0;
    ExConnection slot;
    bool disconnectEarly = false;

    uint32 notifyOther(ExWidget* origin, ExCbInfo* info) {
        assert(source == origin);
        assert(info->type == Ex_CbDestroyed);
        assert(source->destroyedHook);
        assert(!source->self.connected());
        assert(source->external.connected());
        ++calls;
        return Ex_Continue;
    }

    uint32 reenter(ExWidget* origin, ExCbInfo* info) {
        assert(info->type == Ex_CbActivate);
        assert(slot.connected());
        if (++calls == 1) {
            if (disconnectEarly) {
                const bool disconnected = slot.disconnect();
                assert(disconnected && !slot.connected());
            }
            origin->invokeListener(Ex_CbActivate);
            assert(!slot.connected());
        }
        return Ex_Remove;
    }
};

void testDestroy() {
    Sender source;
    Receiver receiver;
    source.init(nullptr, "target");
    receiver.init(nullptr, "observer");
    receiver.source = &source;
    source.self = source.connect(&source, &Sender::notifySelf, Ex_CbDestroyed, 1);
    source.external = source.connect(&receiver, &Receiver::notifyOther, Ex_CbDestroyed, 5);
    assert(source.self.connected() && source.external.connected());
    source.destroy();
    assert(source.destroyedHook);
    assert(source.calls == 0 && receiver.calls == 1);
    assert(!source.self.connected() && !source.external.connected());
    assert(!receiver.lifetime().expired());
    std::printf("destroy: self=%d observer=%d connected_after=%d/%d\n", source.calls, receiver.calls,
        source.self.connected(), source.external.connected());
    receiver.destroy();
}

void testReentry(const bool disconnectEarly) {
    ExWidget source;
    Receiver receiver;
    source.init(nullptr, "sender");
    receiver.init(nullptr, "receiver");
    receiver.disconnectEarly = disconnectEarly;
    receiver.slot = source.connect(&receiver, &Receiver::reenter, Ex_CbActivate);
    assert(receiver.slot.connected());
    source.invokeListener(Ex_CbActivate);
    assert(receiver.calls == (disconnectEarly ? 1 : 2));
    assert(!receiver.slot.connected());
    const int initial = receiver.calls;
    source.invokeListener(Ex_CbActivate);
    assert(receiver.calls == initial);
    std::printf("%s: calls=%d later_calls=%d connected_after=%d\n",
        disconnectEarly ? "disconnect before nested" : "Ex_Remove on return", initial, receiver.calls - initial,
        receiver.slot.connected());
    source.destroy();
    receiver.destroy();
}

int main() {
    testDestroy();
    testReentry(false);
    testReentry(true);
}
