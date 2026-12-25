/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etsurface_h__
#define __etsurface_h__

#include <exwindow.h>
#include <functional>
#include <memory>

// A normal GUI widget. Only copies of Producer may be passed to workers.
class EtSurface : public ExWidget {
    struct Frames;

public:
    class Producer {
    public:
        // Fill the entire borrowed ARGB32 image synchronously. Pixels are
        // premultiplied BGRA on little-endian targets. Do not retain the image.
        // Return false from paint to discard this attempt. Concurrent calls,
        // invalid sizes and handles retired by destroy() or init() return false.
        using Paint = std::function<bool(cr_surface_t*)>;
        bool publish(int32 width, int32 height, const Paint& paint) const;

    private:
        friend class EtSurface;
        std::weak_ptr<Frames> frames;
    };

    ~EtSurface() noexcept override;
    uint32 init(ExWidget* parent, const char* name = "EtSurface", const ExRect* area = nullptr);
    Producer producer() const noexcept;
    // Poll from a GUI timer. Only a newly completed frame causes damage().
    // Frames stretch to the widget. setOpaque(true) adds a black background.
    bool present();
    Ex_DECLARE_TYPEINFO(EtSurface, ExWidget);

private:
    std::shared_ptr<Frames> frames;
    void closeFrames();
    void onWidgetDestroyed() override { closeFrames(); }
    void draw(ExCanvas*, const ExWgtRes*, const ExRegion*);
};

#endif//__etsurface_h__
