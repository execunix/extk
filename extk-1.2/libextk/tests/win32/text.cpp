/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <exevent.h>
#include <cstdio>
#include <cstdlib>
#include <thread>

void testUtf8();
void testHangulInput();
void testTextLayout();

static void checkEvent(bool ok)
{
    if (!ok) {
        std::fputs("Win32 event signal check failed\n", stderr);
        std::abort();
    }
}

static void testEventSignals()
{
    ExEvent event;
    checkEvent(event.init());
    constexpr int iterations = 1024;
    const auto produce = [&event] {
        for (int i = 0; i < iterations; ++i) {
            checkEvent(event.signal());
        }
    };
    std::thread first(produce), second(produce);
    uint64 received = 0;
    while (received < 2 * iterations) {
        checkEvent(WaitForSingleObject(event, 5000U) == WAIT_OBJECT_0);
        uint64 count = 0;
        checkEvent(event.getEvent(&count) && count > 0);
        received += count;
    }
    first.join();
    second.join();
    checkEvent(received == 2 * iterations && !event.isSignaled());

    // Reopening a handle must discard the previous event's unread count.
    checkEvent(event.setEvent(7));
    event.fini();
    checkEvent(event.init() && event.signal());
    uint64 count = 0;
    checkEvent(event.getEvent(&count) && count == 1);
}

int main()
{
    testEventSignals();
    testUtf8();
    testHangulInput();
    testTextLayout();
    std::puts("Win32 event, UTF-8, Korean input and text layout tests passed");
}
