/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef APPDEMO_WATCHPILOT_H
#define APPDEMO_WATCHPILOT_H

#include <extimer.h>
#include <sys/eventfd.h>
#include <unistd.h>

// A single headless run. The caller supplies three idle watches, including
// the Main Watch installed by ExInitProcess. Only the Main Watch owns counts.
class WatchPilot {
    static constexpr uint32 costs[] = {8, 1, 8, 1, 4, 1, 4, 1};
    static constexpr size_t count = sizeof(costs) / sizeof(costs[0]);
    static constexpr uint32 rounds = 64U;
    struct Channel {
        int fd = -1;
        ExWatch* worker = nullptr;
        ExCallback input;
        uint32 replies = 0U;
    };
    ExWatch& mainWatch;
    ExWatchGroup::Worker workers[2];
    ExWatchGroup group;
    Channel channels[count];
    // Each producer owns its staging area. This demo waits for the entire
    // round, so deferring the first replies until the fourth is acceptable.
    struct Replies {
        ExWatch::Post items[count / 2];
        size_t used = 0;
    } staged[2];
    const bool batch;
    ExCallback completion;
    ExTimer timer;
    uint64 started = 0;
    uint32 sent = 0U;
    size_t received = 0U;

    bool submit(Channel& channel) {
        if (!batch) return mainWatch.post(completion, &channel);
        Replies& part = staged[channel.worker == workers[0].watch ? 0 : 1];
        part.items[part.used++] = {completion, &channel};
        if (part.used < count / 2) return true;
        part.used = 0;
        return mainWatch.postBatch(part.items, count / 2);
    }

    uint32 sendRound(ExTimer*, ExCbInfo*) {
        if (ExGetTickCount() - started > 3000000U) return Ex_Halt;
        if (received != sent * count) return Ex_Continue;
        ++sent;
        for (const auto& channel : channels) {
            if (eventfd_write(channel.fd, 1) != 0) return Ex_Halt;
        }
        return Ex_Continue;
    }
public:
    WatchPilot(ExWatch& owner, ExWatch& a, ExWatch& b, bool batch = false)
        : mainWatch(owner), workers{{&a}, {&b}}, group(workers, 2), batch(batch) {}

    ~WatchPilot() {
        // Join both producers before releasing any borrowed address.
        for (auto& worker : workers) (void)worker.watch->fini();
        timer.fini();
        (void)mainWatch.fini();
        for (size_t i = 0; i < count; ++i) {
            auto& channel = channels[i];
            if (channel.worker) (void)group.release(channel.worker, costs[i]);
            if (channel.fd >= 0) (void)close(channel.fd);
        }
    }

    bool init() {
        if (!mainWatch.init(8, 0)) return false;
        for (auto& worker : workers) {
            if (!worker.watch->init(16)) return false;
        }
        if (!completion.bind<ExWatch, Channel>([this](ExWatch* watch, Channel* channel) -> uint32 {
            if (watch != &mainWatch || ExThread::self() != watch || ++channel->replies != sent)
                return Ex_Halt;
            return ++received == rounds * count ? Ex_Halt : Ex_Continue;
        })) return false;
        size_t onFirst = 0;
        for (size_t i = 0; i < count; ++i) {
            auto& channel = channels[i];
            channel.fd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
            if (channel.fd < 0) return false;
            channel.worker = group.acquire(costs[i]);
            if (!channel.worker) return false;
            if (channel.worker == workers[0].watch) ++onFirst;
            if (!channel.input.bind<ExWatch, const epoll_event>([this, i](ExWatch* watch, const epoll_event* ev) -> uint32 {
                auto& source = channels[i];
                eventfd_t value = 0;
                if (watch != source.worker || ExThread::self() != watch || ev->data.fd != source.fd ||
                    eventfd_read(source.fd, &value) != 0 || value != 1 ||
                    !submit(source)) {
                    (void)mainWatch.setHalt();
                    return Ex_Halt;
                }
                return Ex_Continue;
            })) return false;
            if (!channel.worker->ioAdd(channel.input, channel.fd)) return false;
        }
        if (batch && onFirst != count / 2) return false;
        timer.init(&mainWatch, this, &WatchPilot::sendRound);
        return true;
    }

    bool run() {
        (void)mainWatch.enter();
        started = ExGetTickCount();
        timer.start(1, 1);
        (void)mainWatch.process();
        timer.stop();
        (void)mainWatch.leave();
        if (received != rounds * count || workers[0].load != workers[1].load) return false;
        for (const auto& channel : channels) {
            if (channel.replies != rounds) return false;
        }
        return true;
    }
    size_t replies() const { return received; }
    uint64 load(size_t index) const { return workers[index].load; }
};

#endif // APPDEMO_WATCHPILOT_H
