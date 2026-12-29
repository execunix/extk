/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exthread.h>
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
    ExEvCnt evcnt;
    checkEvent(evcnt.init());
    constexpr int iterations = 1024;
    const auto produce = [&evcnt] {
        for (int i = 0; i < iterations; ++i) {
            checkEvent(evcnt.signal());
        }
    };
    std::thread first(produce), second(produce);
    uint64 received = 0;
    while (received < 2 * iterations) {
        checkEvent(WaitForSingleObject(evcnt, 5000U) == WAIT_OBJECT_0);
        uint64 count = 0;
        checkEvent(evcnt.getEvent(&count) && count > 0);
        received += count;
    }
    first.join();
    second.join();
    checkEvent(received == 2 * iterations && !evcnt.isSignaled());

    // Reopening a handle must discard the previous event's unread count.
    checkEvent(evcnt.setEvent(7));
    evcnt.fini();
    checkEvent(evcnt.init() && evcnt.signal());
    uint64 count = 0;
    checkEvent(evcnt.getEvent(&count) && count == 1);
}

int main()
{
    testEventSignals();
    testUtf8();
    testHangulInput();
    testTextLayout();
    std::puts("Win32 event, UTF-8, Korean input and text layout tests passed");
}
