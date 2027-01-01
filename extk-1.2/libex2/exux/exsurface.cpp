/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exsurface.h"
#include <mutex>
#include <utility>

struct ExSurface::Frames {
    std::unique_ptr<ExImage> back, middle, front;
    std::mutex exchange;
    bool writing = false;
    bool ready = false;
    bool closed = false;
};

bool ExSurface::Producer::publish(int32 width, int32 height, const Paint& paint) const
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
    if (!image || image->width != width || image->height != height) {
        image = std::make_unique<ExImage>();
        if (!image->init(width, height, Ex_IMAGE_DIRECT_8888)) {
            image.reset();
            return false;
        }
        image->fill(0U);
    }
    // The callback writes a premultiplied frame using the image stride.
    const bool complete = paint(image.get());
    ExglSurface::markDirty(image.get());
    if (!complete || !image) {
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

ExSurface::~ExSurface() noexcept
{
    closeFrames();
}

uint32 ExSurface::init(ExWidget* parent, const char* name, const ExRect* area)
{
    closeFrames();
    auto next = std::make_shared<Frames>();
    const uint32 status = ExWidget::init(parent, name, area);
    if (status != 0U) return status;
    frames = std::move(next);
    drawFunc = ExDrawFunc(this, &ExSurface::draw);
    return 0U;
}

void ExSurface::closeFrames()
{
    if (auto queue = std::move(frames)) {
        std::lock_guard lock(queue->exchange);
        queue->closed = true;
    }
}

ExSurface::Producer ExSurface::producer() const noexcept
{
    Producer handle;
    handle.frames = frames;
    return handle;
}

bool ExSurface::present()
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

void ExSurface::draw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
{
    const ExRect rc = widget->calcRect();
    if (rc.w <= 0 || rc.h <= 0) {
        return;
    }
    const bool opaque = widget->getFlags(Ex_Opaque) != 0U;
    if (!opaque && (!frames || !frames->front)) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    if (opaque) gl.fill_rect_rgba(rc, ExglCtx::Color(0., 0., 0.));
    if (frames && frames->front) gl.drawImage(*frames->front, rc.x, rc.y, rc.w, rc.h);
    gl.restoreDraw();
}
