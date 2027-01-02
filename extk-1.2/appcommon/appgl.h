/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __appgl_h__
#define __appgl_h__

#include <excanvas.h>
#include <memory>
#if __has_include(<cairo/cairo.h>)
#include <cairo/cairo.h>
#else
#include <cairo.h>
#endif
struct FT_FaceRec_;

// The executable supplies the optional Cairo backend for the canvas.
class AppGl {
    friend class ExCanvas;
public:
    struct Face {
        cairo_font_face_t* crf = nullptr;
        struct FT_FaceRec_* ftFace = nullptr;

        static void finiFtLib();
        static void initFtLib();

        bool load(const char* path, const char* name);
        void destroy();
    };

    using Context = cairo_t;
    using FontFace = cairo_font_face_t;

    static cairo_status_t writePng(cairo_surface_t* surface, const char* filename);
    static cairo_surface_t* readPng(const char* filename);
protected:
    ExImage* const target;
    AppGl(ExImage* image, int ox, int oy, const ExRegion* region) noexcept;
    cairo_t* const context;
private:
    ExCanvas* canvas = nullptr;
    cairo_path_t* paths[ExglCtx::SaveCapacity]{};
    uint16 depth = 0;
    uint16 currentPoints = 0; // cairo_copy_path omits a trailing new_sub_path.
public:
    // The surface borrows pixels. Finish all Cairo work before changing the
    // image storage, resizing the canvas or returning control to EXGL.
    using ImageSurface = std::unique_ptr<cairo_surface_t, decltype(&cairo_surface_destroy)>;
    static ImageSurface surface(const ExImage& image) noexcept;
    ~AppGl() noexcept;
    AppGl(ExCanvas* cv, const ExRegion* region) noexcept : AppGl(&cv->fbo, cv->origin.x, cv->origin.y, region) {}
    explicit AppGl(ExglCtx& gl) noexcept : AppGl(gl.getTarget(), gl.ox, gl.oy, gl.damage) {}
    [[nodiscard]] bool saveDraw() noexcept;
    void restoreDraw() noexcept;
    void clip(const ExRegion* region) noexcept;
    AppGl(const AppGl&) = delete;
    AppGl& operator=(const AppGl&) = delete;
    operator cairo_t*() const noexcept { return gc(); }
    cairo_t* gc() const noexcept { return context; }

    ExglTextMetrics textMetrics(const char* text) const;
};

template<> bool ExCanvas::prepare<AppGl>() noexcept;
template<> AppGl& ExCanvas::gc<AppGl>() noexcept;

// Cairo advances the current point from the specified RGB line origin.
void exDrawText(AppGl& gl, const char* text, const ExglColor& color, const ExglPoint& point);
void exDrawText(AppGl& gl, const char* text, const ExglColor& color, const ExglRect& box, uint32 flags = 0U);

#endif//__appgl_h__
