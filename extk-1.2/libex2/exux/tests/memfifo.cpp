/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <extk2.h>
#include <cassert>
#include <cstring>

void testMemFifo() {
    tmemfifo<char, 8U> fifo;
    assert(fifo.empty() && fifo.capacity() == 8U && fifo.spare() == 8U);
    assert(fifo.push("abcdef", 6U) == 6U);
    assert(fifo.head() == 'a' && fifo.at(5U) == 'f');
    fifo.tail() = '?'; // a scratch value in the free slot is not stored
    assert(fifo.size() == 6U && fifo.tail() == '?');
    char out[16] = {};
    assert(fifo.pull(out, 4U) == 4U && memcmp(out, "abcd", 4U) == 0);

    // Wrap around: the next push splits at the end of the ring.
    assert(fifo.push("ghijklmn", 8U) == 6U); // what does not fit is dropped
    assert(fifo.is_full() && fifo.at(7U) == 'l' && fifo.at(2U) == 'g');
    assert(fifo.peek_at(1U, out, 16U) == 7U && memcmp(out, "fghijkl", 7U) == 0);
    assert(fifo.truncat2(3U) == 3U && fifo.head() == 'h');
    assert(fifo.peek(out, 16U) == 5U && memcmp(out, "hijkl", 5U) == 0);

    size_t room = 0U;
    char* span = fifo.tail_span(room);
    assert(room == 3U); // contiguous up to the head
    memcpy(span, "xyz", 3U);
    fifo.commit(3U);
    assert(fifo.is_full() && fifo.at(7U) == 'z');

    assert(fifo.truncat2(100U) == 8U && fifo.empty());
    span = fifo.tail_span(room);
    assert(room == 8U); // an empty fifo rewinds
    fifo.tail() = 'p'; // an empty fifo has a free slot too
    assert(fifo.empty() && fifo.tail() == 'p');
    fifo.push_tail() = 'q';
    assert(fifo.pull_head() == 'q' && fifo.empty());
}
