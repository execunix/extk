/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "ffctx.h"

#include <array>
#include <atomic>

#ifdef APPCAI_MEDIA
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#ifdef APPCAI_WINMM
#include "waveout.h"
#else
#define SDL_MAIN_HANDLED
#include <SDL.h>
#endif

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/common.h>
#include <libavutil/log.h>
#include <libavutil/pixdesc.h>
#include <libavutil/time.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}
#endif

namespace cai {

static constexpr int slotCount = 25;

static bool valid(int id) noexcept
{
    return id >= 0 && id < slotCount;
}

struct Monitor::Impl {
    struct Slot {
        std::shared_ptr<const Frame> latest;
        std::atomic<State> state { State::Empty };
#ifdef APPCAI_MEDIA
        std::thread worker;
#endif
    };

    std::array<Slot, slotCount> slots;
    std::atomic<int> selected { 0 };
    const bool audioEnabled;

    explicit Impl(bool audio) : audioEnabled(audio) {}

#ifdef APPCAI_MEDIA
    struct Player;
    std::atomic<bool> stopping { false };
    std::condition_variable wake;
    std::mutex mutex;

    static constexpr int sampleRate = 48000;
    std::atomic<bool> audioTried { false };
    bool audioReady = false;
#ifdef APPCAI_WINMM
    WaveOutput device;
#else
    SDL_AudioDeviceID device = 0;
#endif

    void queue(int id, const AVFrame& pcm)
    {
        // Opening a device can block. Never hold the selection lock here.
        if (!audioTried.exchange(true)) {
#ifdef APPCAI_WINMM
            const bool opened = device.open(sampleRate);
            std::lock_guard<std::mutex> lock(mutex);
            audioReady = opened;
#else
            SDL_SetMainReady();
            audioReady = SDL_InitSubSystem(SDL_INIT_AUDIO) == 0;
            if (audioReady) {
                SDL_AudioSpec spec {};
                spec.freq = sampleRate;
                spec.format = AUDIO_S16SYS;
                spec.channels = 2;
                spec.samples = 1024;
                const auto output = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
                if (output) {
                    SDL_PauseAudioDevice(output, 0);
                    std::lock_guard<std::mutex> lock(mutex);
                    device = output;
                }
            }
#endif
        }

        std::lock_guard<std::mutex> lock(mutex);
#ifdef APPCAI_WINMM
        if (audioReady && selected == id && !stopping)
            device.queue(pcm.data[0], static_cast<DWORD>(pcm.nb_samples) * 4);
#else
        if (device && selected == id && !stopping) {
            // At most one second of stereo S16, even on a stalled device.
            const Uint32 bytes = pcm.nb_samples * 4;
            if (SDL_GetQueuedAudioSize(device) + bytes <= sampleRate * 4)
                SDL_QueueAudio(device, pcm.data[0], bytes);
        }
#endif
    }
#endif
};

#ifdef APPCAI_MEDIA

// Each worker owns its demuxer and both decoders. No AVFrame storage crosses
// a thread boundary. A slow display only skips intermediate publications.
struct Monitor::Impl::Player {
    struct Decoder {
        int index = -1;
        AVCodecContext* codec = nullptr;

        ~Decoder()
        {
            avcodec_free_context(&codec);
        }

        bool open(AVFormatContext* input, AVMediaType type)
        {
            const AVCodec* decoder = nullptr;
            const int stream = av_find_best_stream(input, type, -1, -1, &decoder, 0);
            if (stream < 0)
                return false;
            codec = avcodec_alloc_context3(decoder);
            const AVStream* source = input->streams[stream];
            if (!codec || avcodec_parameters_to_context(codec, source->codecpar) < 0)
                return false;
            codec->pkt_timebase = source->time_base;
            codec->thread_count = 1;
            if (avcodec_open2(codec, decoder, nullptr) < 0)
                return false;
            index = stream;
            return true;
        }
    };

    Impl& owner;
    const int id;
    Slot& slot;
    AVFormatContext* input = avformat_alloc_context();
    AVPacket* packet = av_packet_alloc();
    AVFrame* decoded = av_frame_alloc();
    AVFrame* pcm = av_frame_alloc();
    Decoder video, audio;
    SwsContext* scaler = nullptr;
    SwrContext* resampler = nullptr;
    std::atomic<int64_t> deadline { 0 };
    int64_t lastPts = AV_NOPTS_VALUE;
    int64_t due = 0;
    int64_t interval = 40000;

    Player(Impl& owner, int id)
        : owner(owner), id(id), slot(owner.slots[id]) {}

    ~Player()
    {
        swr_free(&resampler);
        sws_freeContext(scaler);
        av_frame_free(&pcm);
        av_frame_free(&decoded);
        av_packet_free(&packet);
        avformat_close_input(&input);
#ifndef APPCAI_WINMM
        // std::thread does not run the cleanup provided by SDL_CreateThread.
        SDL_TLSCleanup();
#endif
    }

    static int interrupt(void* opaque)
    {
        const auto& player = *static_cast<Player*>(opaque);
        return player.owner.stopping || av_gettime_relative() >= player.deadline;
    }

    bool wait(int64_t usec)
    {
        std::unique_lock<std::mutex> lock(owner.mutex);
        return !owner.wake.wait_for(lock, std::chrono::microseconds(usec),
                                    [this] { return owner.stopping.load(); });
    }

    bool publish()
    {
        const int w = decoded->width;
        const int h = decoded->height;
        if (w <= 0 || h <= 0)
            return false;

        // Pace files by presentation timestamps. Rebase after a discontinuity
        // or a network stall instead of sleeping or playing a backlog in a burst.
        const int64_t pts = decoded->best_effort_timestamp;
        const int64_t now = av_gettime_relative();
        int64_t step = interval;
        if (lastPts != AV_NOPTS_VALUE && pts > lastPts) {
            const auto base = input->streams[video.index]->time_base;
            step = av_rescale_q(av_sat_sub64(pts, lastPts), base, AVRational { 1, AV_TIME_BASE });
        }
        lastPts = pts;
        due = due ? av_sat_add64(due, step) : now;
        if (due < now - 500000 || due > now + 5000000)
            due = now;
        if (due > now && !wait(due - now))
            return false;

        auto frame = std::make_shared<Frame>();
        const double scale = std::min({ 1.0, 1280.0 / w, 720.0 / h });
        frame->width = std::max(1, static_cast<int>(w * scale));
        frame->height = std::max(1, static_cast<int>(h * scale));
        frame->stride = (frame->width * 4 + 31) & ~31;
        frame->pixels.resize(frame->stride * frame->height);
        const auto format = static_cast<AVPixelFormat>(decoded->format);
        scaler = sws_getCachedContext(scaler, w, h, format,
                                     frame->width, frame->height, AV_PIX_FMT_RGB32,
                                     SWS_BILINEAR, nullptr, nullptr, nullptr);
        uint8_t* pixels[] = { frame->pixels.data(), nullptr, nullptr, nullptr };
        const int strides[] = { frame->stride, 0, 0, 0 };
        if (!scaler || sws_scale(scaler, decoded->data, decoded->linesize, 0, h, pixels, strides) != frame->height)
            return false;
        const auto* desc = av_pix_fmt_desc_get(format);
        if (desc && (desc->flags & AV_PIX_FMT_FLAG_ALPHA)) {
            for (int y = 0; y < frame->height; ++y) {
                auto* row = frame->pixels.data() + y * frame->stride;
                for (int x = 0; x < frame->width; ++x)
                    row[4 * x + (AV_HAVE_BIGENDIAN ? 0 : 3)] = 255;
            }
        }
        std::atomic_store(&slot.latest, std::shared_ptr<const Frame>(std::move(frame)));
        slot.state = State::Playing;
        return true;
    }

    void playAudio(AVFrame* source)
    {
        if (owner.selected != id) {
            swr_free(&resampler);
            return;
        }
        if (!pcm || (source && (source->sample_rate <= 0 || source->nb_samples > source->sample_rate)))
            return;
        av_frame_unref(pcm);
        pcm->sample_rate = sampleRate;
        pcm->format = AV_SAMPLE_FMT_S16;
#ifdef AV_CHANNEL_LAYOUT_STEREO
        av_channel_layout_default(&pcm->ch_layout, 2);
#else
        // FFmpeg builds before AVChannelLayout use a channel mask.
        pcm->channel_layout = AV_CH_LAYOUT_STEREO;
        pcm->channels = 2;
        if (source && !source->channel_layout && source->channels > 0)
            source->channel_layout = av_get_default_channel_layout(source->channels);
#endif
        if (!resampler) {
            if (!source)
                return;
            resampler = swr_alloc();
            if (!resampler || swr_config_frame(resampler, pcm, source) < 0) {
                swr_free(&resampler);
                return;
            }
        }
        if (swr_convert_frame(resampler, pcm, source) < 0)
            swr_free(&resampler);
        else if (pcm->nb_samples > 0)
            owner.queue(id, *pcm);
    }

    bool decode(Decoder& stream, const AVPacket* data)
    {
        int result = avcodec_send_packet(stream.codec, data);
        if (result < 0)
            return result == AVERROR_INVALIDDATA;
        while (!owner.stopping && (result = avcodec_receive_frame(stream.codec, decoded)) >= 0) {
            if (&stream == &video) {
                if (!publish())
                    return false;
            } else {
                playAudio(decoded);
            }
            av_frame_unref(decoded);
        }
        return result == AVERROR(EAGAIN) || result == AVERROR_EOF || result == AVERROR_INVALIDDATA;
    }

    bool run(const std::string& url)
    {
        if (!input || !packet || !decoded)
            return false;
        input->interrupt_callback = { interrupt, this };
        deadline = av_gettime_relative() + 10000000;
        if (avformat_open_input(&input, url.c_str(), nullptr, nullptr) < 0 ||
            avformat_find_stream_info(input, nullptr) < 0 || !video.open(input, AVMEDIA_TYPE_VIDEO))
            return false;
        if (owner.audioEnabled)
            audio.open(input, AVMEDIA_TYPE_AUDIO);
        const auto fps = av_guess_frame_rate(input, input->streams[video.index], nullptr);
        if (fps.num > 0 && fps.den > 0)
            interval = av_rescale_q(1, av_inv_q(fps), AVRational { 1, AV_TIME_BASE });

        while (!owner.stopping) {
            deadline = av_gettime_relative() + 10000000;
            const int result = av_read_frame(input, packet);
            if (result == AVERROR(EAGAIN)) {
                if (!wait(10000))
                    return false;
                continue;
            }
            if (result == AVERROR_EOF) {
                if (!decode(video, nullptr))
                    return false;
                if (audio.index >= 0) {
                    decode(audio, nullptr);
                    playAudio(nullptr);
                }
                return slot.state == State::Playing;
            }
            if (result < 0)
                return false;
            if (packet->stream_index == video.index) {
                if (!decode(video, packet))
                    return false;
            } else if (packet->stream_index == audio.index) {
                if (owner.selected == id)
                    decode(audio, packet);
                else if (resampler) {
                    avcodec_flush_buffers(audio.codec);
                    swr_free(&resampler);
                }
            }
            av_packet_unref(packet);
        }
        return false;
    }
};

#endif//APPCAI_MEDIA

Monitor::Monitor(bool audio) : impl(std::make_unique<Impl>(audio))
{
#ifdef APPCAI_MEDIA
    // FFmpeg diagnostics can include complete camera URLs.
    av_log_set_level(AV_LOG_QUIET);
#endif
}

Monitor::~Monitor()
{
    stop();
}

bool Monitor::start(int id, const std::string& url)
{
    if (!valid(id) || url.empty())
        return false;
    auto& slot = impl->slots[id];
#ifdef APPCAI_MEDIA
    if (slot.worker.joinable())
        return false;
    slot.state = State::Opening;
    try {
        slot.worker = std::thread([this, id, url] {
            auto& state = impl->slots[id].state;
            try {
                Impl::Player player(*impl, id);
                state = player.run(url) ? State::Ended : State::Error;
            } catch (...) {
                state = State::Error;
            }
        });
        return true;
    } catch (...) {
        // Report thread creation failure just like a decoder failure.
    }
#endif
    slot.state = State::Error;
    return false;
}

void Monitor::select(int id)
{
    if (!valid(id))
        return;
#ifdef APPCAI_MEDIA
    std::lock_guard<std::mutex> lock(impl->mutex);
#ifdef APPCAI_WINMM
    if (impl->selected != id && impl->audioReady)
        impl->device.clear();
#else
    if (impl->selected != id && impl->device)
        SDL_ClearQueuedAudio(impl->device);
#endif
#endif
    impl->selected = id;
}

int Monitor::selected() const noexcept
{
    return impl->selected;
}

std::shared_ptr<const Frame> Monitor::frame(int id) const
{
    return valid(id) ? std::atomic_load(&impl->slots[id].latest) : nullptr;
}

State Monitor::state(int id) const noexcept
{
    return valid(id) ? impl->slots[id].state.load() : State::Error;
}

void Monitor::stop()
{
#ifdef APPCAI_MEDIA
    {
        std::lock_guard<std::mutex> lock(impl->mutex);
        impl->stopping = true;
    }
    impl->wake.notify_all();
#endif
    for (auto& slot : impl->slots) {
#ifdef APPCAI_MEDIA
        if (slot.worker.joinable())
            slot.worker.join();
#endif
        std::atomic_store(&slot.latest, std::shared_ptr<const Frame>());
        slot.state = State::Empty;
    }
#ifdef APPCAI_MEDIA
#ifdef APPCAI_WINMM
    impl->device.close();
#else
    if (impl->device)
        SDL_CloseAudioDevice(impl->device);
    if (impl->audioReady)
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    impl->device = 0;
#endif
    impl->audioReady = false;
    impl->audioTried = false;
    impl->stopping = false;
#endif
}

}//namespace cai
