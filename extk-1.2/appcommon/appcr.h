/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __appcr_h__
#define __appcr_h__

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

// Native Cairo drawing belongs to the executable. Each scope owns a context
// that restricts drawing to the damaged area of this canvas.
class AppCr {
public:
    struct Face {
        cairo_font_face_t* crf = nullptr;
        struct FT_FaceRec_* ftFace = nullptr;

        static void finiFtLib();
        static void initFtLib();

        bool load(const char* path, const char* name);
        void destroy();
    };

    using Rect = Exgl::Rect;
    using Point = Exgl::Point;
    using Box = Exgl::Box;
    using Color = Exgl::Color;
    using Size = Exgl::Size;
    using Context = cairo_t;
    using FontFace = cairo_font_face_t;
    using Surface = cairo_surface_t;
    using FontExtents = cairo_font_extents_t;
    using TextExtents = cairo_text_extents_t;
    using Pattern = cairo_pattern_t;
    static cairo_status_t writePng(cairo_surface_t* surface, const char* filename);
    static cairo_surface_t* readPng(const char* filename);
protected:
    const ExCanvas* const canvas;
    cairo_t* const context;
    const ExRegion* const damage;
    void set_region(const ExRegion* srcrgn);
public:
    // The surface borrows pixels. Finish all Cairo work before changing the
    // image storage, resizing the canvas or returning control to EXGL.
    using ImageSurface = std::unique_ptr<cairo_surface_t, decltype(&cairo_surface_destroy)>;
    static ImageSurface surface(const ExImage& image) noexcept;
    ~AppCr() noexcept;
    AppCr(const ExCanvas* const canvas, const ExRegion* const damage) noexcept;
public:
    explicit AppCr(const Exgl& gl) noexcept : AppCr(gl.getCanvas(), gl.eg()->damage) {}
    AppCr(const AppCr&) = delete;
    AppCr& operator=(const AppCr&) = delete;
    operator cairo_t*() const noexcept { return cr(); }
    cairo_t* cr() const noexcept { return context; }

    cairo_pattern_t* linear(double x, double y, double x1, double y1) {
        return cairo_pattern_create_linear(x, y, x1, y1);
    }
    void fill_rect_rgba(const Rect& r, const Color& c);
    void fill_rect_rgba(float64 x, float64 y, float64 w, float64 h, const Color& c);

    static void text_extent(cairo_t* cr, cairo_font_face_t* crf, float64 size,
                            const char* utf8, cairo_text_extents_t* te);

    static const uint32 Left    = (1U << 0);
    static const uint32 Right   = (2U << 0);
    static const uint32 Center  = (0U << 0);
    static const uint32 Top     = (1U << 2);
    static const uint32 Bottom  = (2U << 2);
    static const uint32 VCenter = (0U << 2);

    static Point text_align(const exgl_font_extents_t& fe, const cairo_text_extents_t& te,
                            const Rect& r, uint32 align = 0U) {
        const cairo_font_extents_t metrics{fe.ascent, fe.descent, fe.height,
                                          fe.max_x_advance, fe.max_y_advance};
        return text_align(metrics, te, r, align);
    }

    static Point text_align(const cairo_font_extents_t& fe, const cairo_text_extents_t& te,
                            const Rect& r, uint32 align = 0U);

    Point text_align(const char* utf8, const Rect& r, uint32 align = 0U);

    void show_text(const char* utf8, const Color& c, const Rect& r, uint32 align = 0U);

    void show_text(const char* utf8, const Color& c, const Point& p);

    void show_text(const char* utf8, float64 r, float64 g, float64 b, float64 x, float64 y);

    void set_font(cairo_font_face_t* font, float64 size);
    void new_path() { cairo_new_path(cr()); }
    void close_path() { cairo_close_path(cr()); }
    void move_to(double x, double y) { cairo_move_to(cr(), x, y); }
    void line_to(double x, double y) { cairo_line_to(cr(), x, y); }
    void stroke() { cairo_stroke(cr()); }
    void paint() { cairo_paint(cr()); }
    void fill_preserve() { cairo_fill_preserve(cr()); }
    void set_line_width(double width) { cairo_set_line_width(cr(), width); }
    void set_source_rgb(double r, double g, double b) { cairo_set_source_rgb(cr(), r, g, b); }
    void set_source_rgba(double r, double g, double b, double a) { cairo_set_source_rgba(cr(), r, g, b, a); }
    void set_source_surface(const ExImage* image, double x, double y) {
        cairo_set_source_surface(cr(), surface(*image).get(), x, y);
    }
    void set_source(Pattern* pattern) { cairo_set_source(cr(), pattern); }
    void paint_with_alpha(double opacity) { cairo_paint_with_alpha(cr(), opacity); }
    void pattern_add_color_stop_rgb(Pattern* p, double t, double r, double g, double b) { cairo_pattern_add_color_stop_rgb(p, t, r, g, b); }
    void pattern_add_color_stop_rgba(Pattern* p, double t, double r, double g, double b, double a) { cairo_pattern_add_color_stop_rgba(p, t, r, g, b, a); }
    void pattern_destroy(Pattern* pattern) { cairo_pattern_destroy(pattern); }
    void fill() { cairo_fill(cr()); }
    void rectangle(double x, double y, double w, double h) { cairo_rectangle(cr(), x, y, w, h); }
    void round_stroke() {
        cairo_set_line_join(cr(), CAIRO_LINE_JOIN_ROUND);
        cairo_set_line_cap(cr(), CAIRO_LINE_CAP_ROUND);
        cairo_set_antialias(cr(), CAIRO_ANTIALIAS_GRAY);
    }
};

#else
using AppCr = Exgl;
#endif

#endif//__appcr_h__
