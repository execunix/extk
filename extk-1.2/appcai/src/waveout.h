/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __waveout_h__
#define __waveout_h__

#ifdef WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <deque>
#include <vector>

namespace cai {

// WinMM retains both the header and PCM bytes until playback completes.
// Appending to the deque keeps all outstanding headers at stable addresses.
class WaveOutput {
    struct Buffer {
        WAVEHDR header {};
        std::vector<char> data;

        Buffer(const unsigned char* samples, DWORD bytes) : data(samples, samples + bytes)
        {
            header.lpData = data.data();
            header.dwBufferLength = bytes;
        }
    };

    HWAVEOUT device = nullptr;
    std::deque<Buffer> pending;
    DWORD queued = 0;
    DWORD capacity = 0;

    void collect() noexcept
    {
        while (!pending.empty()) {
            auto& header = pending.front().header;
            if (waveOutUnprepareHeader(device, &header, sizeof(header)) != MMSYSERR_NOERROR)
                break;
            queued -= header.dwBufferLength;
            pending.pop_front();
        }
    }

public:
    WaveOutput() = default;
    WaveOutput(const WaveOutput&) = delete;
    WaveOutput& operator=(const WaveOutput&) = delete;
    ~WaveOutput() { close(); }

    bool open(DWORD sampleRate) noexcept
    {
        WAVEFORMATEX format {};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = 2;
        format.nSamplesPerSec = sampleRate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = 4;
        format.nAvgBytesPerSec = sampleRate * format.nBlockAlign;
        capacity = format.nAvgBytesPerSec;
        return waveOutOpen(&device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR;
    }

    void queue(const unsigned char* samples, DWORD bytes)
    {
        collect();
        if (!bytes || bytes > capacity - queued)
            return;

        auto& header = pending.emplace_back(samples, bytes).header;
        if (waveOutPrepareHeader(device, &header, sizeof(header)) != MMSYSERR_NOERROR) {
            pending.pop_back();
            return;
        }
        if (waveOutWrite(device, &header, sizeof(header)) != MMSYSERR_NOERROR) {
            waveOutUnprepareHeader(device, &header, sizeof(header));
            pending.pop_back();
            return;
        }
        queued += bytes;
    }

    void clear() noexcept
    {
        if (device) {
            waveOutReset(device);
            collect();
        }
    }

    void close() noexcept
    {
        if (device) {
            clear();
            waveOutClose(device);
            device = nullptr;
        }
    }
};

}//namespace cai
#endif//WIN32

#endif//__waveout_h__
