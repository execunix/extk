/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __watchnet_h__
#define __watchnet_h__

#include "coreclient.h"
#include <optional>

// One worker owns the four client sockets for one Connect 4 session.
class WatchNet : public ExWatch {
public:
    static constexpr size_t Count = 4;
    using Snapshots = std::array<CoreClient::Trace, Count>;

private:
    struct Channel {
        CoreClient client;
        bool ready = false;
    };
    std::optional<std::array<Channel, Count>> channels;
    uint16 port = 0;
    unsigned rate = 0, bytes = 0, window = 0;

    // Under continuous loopback traffic, poll can immediately reacquire
    // the watch lock. Give a waiting GUI reader a turn between callbacks.
    ExMutex readerTurn;
    uint32 yieldToReader(ExWatch*, const void*) {
        exassert2(leave(), "WatchNet unlock failed");
        {
            const ExAutoLock turn(readerTurn);
        }
        exassert2(enter(), "WatchNet lock failed");
        return Ex_Continue;
    }
    ExCallback handoff{this, &WatchNet::yieldToReader};
    class Guard {
        WatchNet& watch;
    public:
        explicit Guard(WatchNet& net) : watch(net) {
            if (watch.mutex.trylock()) return;
            const ExAutoLock turn(watch.readerTurn);
            (void)watch.post(watch.handoff);
            exassert2(watch.enter(), "WatchNet lock failed");
        }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
        ~Guard() { exassert2(watch.leave(), "WatchNet unlock failed"); }
    };

    uint32 applyChannels(ExWatch*, const void*) {
        if (!window) return Ex_Continue; // A newer change has paused the group.
        if (!channels) {
            channels.emplace();
            const auto target = ExSockAddr::loopback(port);
            for (auto& ch : *channels)
                ch.ready = ch.client.init(*this, target, true);
        }
        for (auto& ch : *channels)
            if (ch.ready) ch.client.configure(rate, bytes, window);
        return Ex_Continue;
    }
    ExCallback apply{this, &WatchNet::applyChannels};

    void snapshot(Snapshots& views) const {
        if (!channels) return;
        for (size_t i = 0; i < Count; ++i) {
            const auto& ch = (*channels)[i];
            views[i] = ch.client.snapshot();
            if (!ch.ready) {
                views[i].state = CoreClient::Trace::Failed;
                ++views[i].errors;
            }
        }
    }

    uint32 cleanup(uint32) {
        // Retire every socket on its owner thread before fini() frees IoMux.
        channels.reset();
        port = 0;
        rate = bytes = window = 0;
        return Ex_Continue;
    }

public:
    WatchNet() noexcept : ExWatch("Net", 0) {
        hookCleanup = ExHookProc(this, &WatchNet::cleanup);
    }
    ~WatchNet() noexcept override { (void)fini(); }
    bool init() { return ExWatch::init(64U); }

    // Stop all senders in the same turn. The shared set command must
    // follow the last verified reply on every socket, including slow ones.
    bool pauseChannels(Snapshots& views) {
        const Guard lock(*this);
        window = 0;
        bool drained = true;
        if (channels) {
            for (auto& ch : *channels)
                if (ch.ready && !ch.client.pause()) drained = false;
        }
        snapshot(views);
        return drained;
    }

    bool syncChannels(uint16 target, unsigned pps, unsigned size, unsigned limit, Snapshots& views) {
        const Guard lock(*this);
        if (!target || !limit || (port && port != target) || ExIsHalt(getHalt())) return false;
        if (rate != pps || bytes != size || window != limit) {
            port = target;
            rate = pps;
            bytes = size;
            window = limit;
            if (!post(apply)) return false;
        }
        snapshot(views);
        return true;
    }
};

#endif//__watchnet_h__
