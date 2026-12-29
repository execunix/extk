/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// ExGate size, allocation, and call-cost probe.
// Build and run with run.sh in this directory.
#include <exlink.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <new>
#include <thread>

namespace {

size_t allocCount = 0;
size_t allocBytes = 0;

} // namespace

void* operator new(size_t size) {
    ++allocCount;
    allocBytes += size;
    if (void* p = std::malloc(size)) {
        return p;
    }
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

namespace {

struct Sender {
    ExGateOf<Sender, int> gate;
};

struct Receiver {
    ExLife life;
    int sum = 0;
    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onValue(Sender*, int* v) {
        sum += *v;
        return Ex_Continue;
    }
};

// The call path of the three holders the lambda link has used: take a
// count that keeps the function object alive, then call.
struct Thunk {
    uint32 refs = 1;
    virtual ~Thunk() = default;
    virtual uint32 call(const void* s, const void* a) = 0;
};
template <typename Fn>
struct Hold final : Thunk {
    Fn fn;
    explicit Hold(Fn f) : fn(std::move(f)) {}
    uint32 call(const void* s, const void* a) override { return fn(s, a); }
};
// Current: a plain count in the Thunk.
struct CountPath {
    Thunk* fn;
    uint32 invoke(const void* s, const void* a) {
        Thunk* const call = fn;
        ++call->refs;
        const uint32 r = call->call(s, a);
        if (--call->refs == 0U) {
            delete call;
        }
        return r;
    }
};
// Previous: the Thunk in a shared pointer.
struct SharedPath {
    std::shared_ptr<Thunk> fn;
    uint32 invoke(const void* s, const void* a) {
        const auto call = fn;
        return call->call(s, a);
    }
};
// First: a shared std::function, copied on every call.
struct OldGate {
    std::shared_ptr<const std::function<uint32(const void*, const void*)>> fn;
    uint32 invoke(const void* s, const void* a) {
        const auto call = fn;
        return (*call)(s, a);
    }
};

volatile int sink;

template <typename F>
double best(F&& body) {
    constexpr int kCalls = 10000000;
    double bestNs = 1e9;
    for (int round = 0; round < 7; ++round) {
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < kCalls; ++i) {
            body();
        }
        const auto t1 = std::chrono::steady_clock::now();
        const double ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / kCalls;
        if (ns < bestNs) {
            bestNs = ns;
        }
    }
    return bestNs;
}

template <typename F>
void countAlloc(const char* name, F&& body) {
    const size_t c0 = allocCount;
    const size_t b0 = allocBytes;
    body();
    std::printf("  %-44s %zu allocations, %zu B\n", name, allocCount - c0, allocBytes - b0);
}

} // namespace

int main() {
    std::printf("sizes (bytes)\n");
    std::printf("  ExCallback %zu, ExLink %zu, ExWeakLife %zu, ExLife %zu\n", sizeof(ExCallback),
                sizeof(ExLink), sizeof(ExWeakLife), sizeof(ExLife));
    std::printf("  ExGate %zu, ExGateOf<Sender,int> %zu\n", sizeof(ExGate), sizeof(Sender::gate));
    std::printf("  std::function<uint32(const void*,const void*)> %zu\n",
                sizeof(std::function<uint32(const void*, const void*)>));

    std::printf("allocations per link (receiver token already taken)\n");
    Sender sender;
    Receiver receiver;
    (void)receiver.lifetime();
    int value = 1;
    int* ref = &value;
    countAlloc("member function", [&] { (void)sender.gate.link(&receiver, &Receiver::onValue); });
    countAlloc("lambda, one reference captured", [&] {
        (void)sender.gate.link(receiver.life, [ref](Sender*, int* v) { *ref += *v; });
    });
    countAlloc("lambda, 24 B captured", [&] {
        const long a = 1, b = 2, c = 3;
        (void)sender.gate.link(receiver.life, [a, b, c](Sender*, int*) { sink = int(a + b + c); });
    });
    OldGate old;
    std::printf("  (the two lines below count the function storage only, without the link)\n");
    countAlloc("old: shared std::function, one reference", [&] {
        old.fn = std::make_shared<const std::function<uint32(const void*, const void*)>>(
            [ref](const void*, const void* v) -> uint32 { *ref += *static_cast<const int*>(v); return 0; });
    });
    countAlloc("old: shared std::function, 24 B captured", [&] {
        const long a = 1, b = 2, c = 3;
        old.fn = std::make_shared<const std::function<uint32(const void*, const void*)>>(
            [a, b, c](const void*, const void*) -> uint32 { sink = int(a + b + c); return 0; });
    });

    // libstdc++ counts shared pointers without atomics while the process has
    // a single thread. EXTK apps run watch threads, so measure both cases.
    auto body = [ref](const void*, const void* v) -> uint32 { *ref += *static_cast<const int*>(v); return 0; };
    CountPath counted{new Hold<decltype(body)>(body)};
    SharedPath shared{std::make_shared<Hold<decltype(body)>>(body)};
    old.fn = std::make_shared<const std::function<uint32(const void*, const void*)>>(body);
    std::function<bool(int)> plain = [ref](int v) { *ref += v; return false; };
    auto measure = [&](const char* title) {
        std::printf("call cost, %s (ns per invoke, best of 7 x 10M)\n", title);
        sender.gate.unlink();
        std::printf("  empty gate                     %6.2f\n", best([&] { sink = sender.gate.invoke(&sender, &value); }));
        (void)sender.gate.link(&receiver, &Receiver::onValue);
        std::printf("  member function                %6.2f\n", best([&] { sink = sender.gate.invoke(&sender, &value); }));
        sender.gate.block();
        std::printf("  blocked gate                   %6.2f\n", best([&] { sink = sender.gate.invoke(&sender, &value); }));
        sender.gate.unblock();
        (void)sender.gate.link(receiver.life, [ref](Sender*, int* v) { *ref += *v; });
        std::printf("  lambda                         %6.2f\n", best([&] { sink = sender.gate.invoke(&sender, &value); }));
        std::printf("  call path only: plain count    %6.2f\n", best([&] { sink = int(counted.invoke(&sender, &value)); }));
        std::printf("  call path only: shared Thunk   %6.2f\n", best([&] { sink = int(shared.invoke(&sender, &value)); }));
        std::printf("  call path only: std::function  %6.2f\n", best([&] { sink = int(old.invoke(&sender, &value)); }));
        std::printf("  plain std::function (old host) %6.2f\n", best([&] { sink = plain(value); }));
    };
    measure("single thread");
    (void)sender.gate.link(receiver.life, [ref](Sender*, int* v) { *ref += *v; });
    countAlloc("1000 lambda invokes", [&] {
        for (int i = 0; i < 1000; ++i) {
            sink = sender.gate.invoke(&sender, &value);
        }
    });
    std::thread([] {}).join();
    measure("after a second thread has run");
    return 0;
}
