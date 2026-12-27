/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __ffctx_h__
#define __ffctx_h__

#include <memory>
#include <string>
#include <vector>

namespace cai {

struct Frame {
    int width, height, stride;
    std::vector<unsigned char> pixels; // Native-endian Cairo RGB24.
};

enum class State { Empty, Opening, Playing, Ended, Error };

class Monitor {
public:
    explicit Monitor(bool audio = true);
    ~Monitor();

    // Start once per slot (0..24) on the UI thread. Opening is asynchronous.
    bool start(int id, const std::string& url);
    void select(int id);
    int selected() const noexcept;
    std::shared_ptr<const Frame> frame(int id) const;
    State state(int id) const noexcept;
    void stop();

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

}//namespace cai

#endif//__ffctx_h__
