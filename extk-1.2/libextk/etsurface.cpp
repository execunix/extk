/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etsurface.h"
#include <mutex>
#include <utility>

struct EtSurface::Frames {
    using Image = std::unique_ptr<cr_surface_t, decltype(&cr_surface_destroy)>;
    Image back{nullptr, cr_surface_destroy};   // producer only
    Image middle{nullptr, cr_surface_destroy}; // newest frame or a spare
    Image front{nullptr, cr_surface_destroy};  // GUI only
    std::mutex exchange;
    bool writing = false;
    bool ready = false;
    bool closed = false;
};

bool EtSurface::Producer::publish(int32 width, int32 height, const Paint& paint) const
{
    const auto queue = frames.lock();
    if (!queue || width <= 0 || height <= 0 || !paint) {
        return false;
    }
    {
        std::lock_guard lock(queue->exchange);
        if (queue->closed || queue->writing) {
            return false;
        }
        queue->writing = true;
    }
    // Keep arbitrary producer code outside the exchange lock, including when
    // the widget is destroyed or another handle tries to publish concurrently.
    struct EndWrite {
        Frames& queue;
        ~EndWrite() {
            std::lock_guard lock(queue.exchange);
            queue.writing = false;
        }
    } end{*queue};

    auto& image = queue->back;
    if (!image || cr_image_surface_get_width(image.get()) != width ||
        cr_image_surface_get_height(image.get()) != height) {
        image.reset();
        image.reset(cr_image_surface_create(CR_FORMAT_ARGB32, width, height));
    }
    if (cr_surface_status(image.get()) != CR_STATUS_SUCCESS) {
        image.reset();
        return false;
    }
    // The callback may use Cairo or write pixels directly using the image stride.
    cr_surface_flush(image.get());
    const bool complete = paint(image.get());
    cr_surface_mark_dirty(image.get());
    if (!complete || cr_surface_status(image.get()) != CR_STATUS_SUCCESS) {
        image.reset();
        return false;
    }
    std::lock_guard lock(queue->exchange);
    if (queue->closed) {
        return false;
    }
    image.swap(queue->middle);
    queue->ready = true;
    return true;
}

EtSurface::~EtSurface() noexcept
{
    closeFrames();
}

uint32 EtSurface::init(ExWidget* parent, const char* name, const ExRect* area)
{
    closeFrames();
    frames = std::make_shared<Frames>();
    drawFunc = ExDrawFunc(this, &EtSurface::draw);
    return ExWidget::init(parent, name, area);
}

void EtSurface::closeFrames()
{
    if (auto queue = std::move(frames)) {
        std::lock_guard lock(queue->exchange);
        queue->closed = true;
    }
}

EtSurface::Producer EtSurface::producer() const noexcept
{
    Producer handle;
    handle.frames = frames;
    return handle;
}

bool EtSurface::present()
{
    if (!frames) {
        return false;
    }
    {
        std::lock_guard lock(frames->exchange);
        if (!frames->ready) {
            return false;
        }
        frames->front.swap(frames->middle);
        frames->ready = false;
    }
    damage();
    return true;
}

void EtSurface::draw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
{
    const ExRect rc = widget->calcRect();
    if (rc.w <= 0 || rc.h <= 0) {
        return;
    }
    ExCairo cr(canvas, damage);
    cr_rectangle(cr, rc.x, rc.y, rc.w, rc.h);
    cr_clip(cr);
    if (widget->getFlags(Ex_Opaque)) {
        cr_set_source_rgb(cr, 0., 0., 0.);
        cr_paint(cr);
    }
    if (frames && frames->front) {
        auto* const image = frames->front.get();
        cr_translate(cr, rc.x, rc.y);
        cr_scale(cr, static_cast<float64>(rc.w) / cr_image_surface_get_width(image),
                     static_cast<float64>(rc.h) / cr_image_surface_get_height(image));
        cr_set_source_surface(cr, image, 0., 0.);
        cr_pattern_set_extend(cr_get_source(cr), CR_EXTEND_PAD);
        cr_paint(cr);
    }
}
