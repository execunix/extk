/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __watchnet_h__
#define __watchnet_h__

#include "coreclient.h"
#include <memory>
#include <new>
#include <optional>

// One worker owns the four client sockets for one Connect 4 session.
class WatchNet : public ExWatch {
public:
    static constexpr size_t Count = 4;
    using Snapshots = std::array<CoreClient::Trace, Count>;
    using Pause = CoreClient::Pause;
    struct Storage {
        ExWatch::Storage<64> watch;
        std::array<CoreClient::Rings, Count> io;
        // All four clients run serially on this watch. Writes copy any
        // unsent bytes into that channel's own output ring before return.
        CoreClient::Frame scratch;
    };

private:
    struct Channel {
        CoreClient client;
        bool ready = false;
    };
    std::unique_ptr<Storage> owned;
    Storage* storage = nullptr;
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
            for (size_t i = 0; i < Count; ++i) {
                auto& ch = (*channels)[i];
                ch.ready = ch.client.init(*this, target, storage->io[i], storage->scratch);
            }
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
    // Borrow exclusive storage for this watch's lifetime.
    explicit WatchNet(Storage& buffers) noexcept : WatchNet() { storage = &buffers; }
    ~WatchNet() noexcept override { (void)fini(); }
    bool init() {
        // The default constructor also supports stack-local watches. Reserve
        // the buffers before launching the worker and reuse them on restart.
        if (!storage) {
            owned.reset(new (std::nothrow) Storage);
            storage = owned.get();
        }
        return storage && ExWatch::init(storage->watch);
    }

    // Stop all senders in the same turn. The shared set command must
    // follow the last verified reply on every socket, including slow ones.
    Pause pauseStatus(Snapshots& views) {
        const Guard lock(*this);
        if (getState() != State::Joinable || ExIsHalt(getHalt())) return Pause::Aborted;
        window = 0;
        // Before the first SET there are no sockets or requests to drain.
        if (!channels) return Pause::Verified;
        Pause result = Pause::Verified;
        for (auto& ch : *channels) {
            const auto status = ch.ready ? ch.client.pauseStatus() : Pause::Aborted;
            if (status == Pause::Aborted || result == Pause::Verified) result = status;
        }
        snapshot(views);
        return result;
    }

    bool pauseChannels(Snapshots& views) {
        return pauseStatus(views) == Pause::Verified;
    }

    bool syncChannels(uint16 target, unsigned pps, unsigned size, unsigned limit, Snapshots& views) {
        const Guard lock(*this);
        if (!target || !limit || (port && port != target) || ExIsHalt(getHalt())) return false;
        if (rate != pps || bytes != size || window != limit) {
            port = target;
            rate = pps;
            bytes = size;
            window = limit;
            if (!post(apply)) {
                window = 0; // Allow the caller to retry the same configuration.
                return false;
            }
        }
        snapshot(views);
        return true;
    }
};

#endif//__watchnet_h__
