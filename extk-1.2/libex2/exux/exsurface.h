/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exsurface_h__
#define __exsurface_h__

#include <exwindow.h>
#include <functional>
#include <memory>

// A normal GUI widget. Only copies of Producer may be passed to workers.
class ExSurface : public ExWidget {
    struct Frames;

public:
    class Producer {
    public:
        // Fill the entire borrowed ARGB32 image synchronously. Pixels are
        // premultiplied BGRA on little-endian targets. Do not retain the image.
        // Return false from paint to discard this attempt. Concurrent calls,
        // invalid sizes and handles retired by destroy() or init() return false.
        using Paint = std::function<bool(ExglCtx::Surface*)>;
        bool publish(int32 width, int32 height, const Paint& paint) const;

    private:
        friend class ExSurface;
        std::weak_ptr<Frames> frames;
    };

    ~ExSurface() noexcept override;
    uint32 init(ExWidget* parent, const char* name = "ExSurface", const ExRect* area = nullptr);
    Producer producer() const noexcept;
    // Poll from a GUI timer. Only a newly completed frame causes damage().
    // Frames stretch to the widget. setOpaque(true) adds a black background.
    bool present();
    Ex_DECLARE_TYPEINFO(ExSurface, ExWidget);

private:
    std::shared_ptr<Frames> frames;
    void closeFrames();
    void onWidgetDestroyed() override { closeFrames(); }
    void draw(ExCanvas*, const ExWgtRes*, const ExRegion*);
};

#endif//__exsurface_h__
