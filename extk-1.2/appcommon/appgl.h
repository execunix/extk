/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __appgl_h__
#define __appgl_h__

#include <excanvas.h>
#ifndef CONF_CAIRO
#define CONF_CAIRO 0
#endif

#if CONF_CAIRO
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

    using Rect = ExglCtx::Rect;
    using Point = ExglCtx::Point;
    using Box = ExglCtx::Box;
    using Color = ExglCtx::Color;
    using Size = ExglCtx::Size;
    using Context = cairo_t;
    using FontFace = cairo_font_face_t;
    using Surface = cairo_surface_t;
    using Pattern = ExglPattern;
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
    void set_region(const ExRegion* srcrgn);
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
    void identityMatrix() noexcept { cairo_identity_matrix(context); }
    void clip(const ExRegion* region) noexcept;
    AppGl(const AppGl&) = delete;
    AppGl& operator=(const AppGl&) = delete;
    operator cairo_t*() const noexcept { return gc(); }
    cairo_t* gc() const noexcept { return context; }

    void fill_rect_rgba(const Rect& r, const Color& c);
    void fill_rect_rgba(float64 x, float64 y, float64 w, float64 h, const Color& c);

    ExglTextMetrics textMetrics(const char* text) const;
    void set_font(cairo_font_face_t* font, float64 size);
    void new_path() { cairo_new_path(gc()); }
    void close_path() { cairo_close_path(gc()); }
    void move_to(double x, double y) { cairo_move_to(gc(), x, y); }
    void line_to(double x, double y) { cairo_line_to(gc(), x, y); }
    void stroke() { cairo_stroke(gc()); }
    void paint() { cairo_paint(gc()); }
    void fill_preserve() { cairo_fill_preserve(gc()); }
    void set_line_width(double width) { cairo_set_line_width(gc(), width); }
    void set_source_rgb(double r, double g, double b) { cairo_set_source_rgb(gc(), r, g, b); }
    void set_source_rgba(double r, double g, double b, double a) { cairo_set_source_rgba(gc(), r, g, b, a); }
    void set_source_surface(const ExImage* image, double x, double y) {
        cairo_set_source_surface(gc(), surface(*image).get(), x, y);
    }
    void set_source(const Pattern& pattern);
    void set_source(cairo_pattern_t* pattern) { cairo_set_source(gc(), pattern); }
    void paint_with_alpha(double opacity) { cairo_paint_with_alpha(gc(), opacity); }
    void fill() { cairo_fill(gc()); }
    void rectangle(double x, double y, double w, double h) { cairo_rectangle(gc(), x, y, w, h); }
    void round_stroke() {
        cairo_set_line_join(gc(), CAIRO_LINE_JOIN_ROUND);
        cairo_set_line_cap(gc(), CAIRO_LINE_CAP_ROUND);
        cairo_set_antialias(gc(), CAIRO_ANTIALIAS_GRAY);
    }
};

template<> bool ExCanvas::prepare<AppGl>() noexcept;
template<> AppGl& ExCanvas::gc<AppGl>() noexcept;

// Cairo advances the current point from the specified RGB line origin.
void exDrawText(AppGl& gl, const char* text, const ExglColor& color, const ExglPoint& point);
void exDrawText(AppGl& gl, const char* text, const ExglColor& color, const ExglRect& box, uint32 flags = 0U);

#else
using AppGl = ExglCtx;
#endif

#endif//__appgl_h__
