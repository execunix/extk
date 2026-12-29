/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exglapi_h__
#define __exglapi_h__

#include "exgltypes.h"
#include "exglctx.h"

// The factories own the returned objects. An Exgl scope and an ExCanvas
// instead provide borrowed contexts, patterns and surfaces for allocation-free drawing.
exgl_t* exgl_create(exgl_surface_t* target);
void exgl_destroy(exgl_t* c);
exgl_surface_t* exgl_get_target(exgl_t* c);
exgl_status_t exgl_status(const exgl_t* c);
const char* exgl_status_to_string(exgl_status_t status);
exgl_surface_t* exgl_image_surface_create(exgl_format_t format, int width, int height);
exgl_surface_t* exgl_image_surface_create_for_data(uint8* data, exgl_format_t format, int width, int height, int stride);
int exgl_format_stride_for_width(exgl_format_t format, int width);
exgl_status_t exgl_surface_status(const exgl_surface_t* surface);
uint8* exgl_image_surface_get_data(exgl_surface_t* surface);
int exgl_image_surface_get_width(const exgl_surface_t* surface);
int exgl_image_surface_get_height(const exgl_surface_t* surface);
int exgl_image_surface_get_stride(const exgl_surface_t* surface);
exgl_surface_t* exgl_surface_reference(exgl_surface_t* surface);
void exgl_surface_destroy(exgl_surface_t* surface);
void exgl_surface_flush(exgl_surface_t* surface);
void exgl_surface_mark_dirty(exgl_surface_t* surface);
void exgl_surface_mark_dirty_rectangle(exgl_surface_t* surface, int x, int y, int w, int h);
exgl_status_t exgl_surface_write_to_png(exgl_surface_t* surface, const char* name);
exgl_pattern_t* exgl_pattern_create_linear(double x0, double y0, double x1, double y1);
void exgl_pattern_destroy(exgl_pattern_t* pattern);
void exgl_pattern_add_color_stop_rgb(exgl_pattern_t*, double offset, double r, double g, double b);
void exgl_pattern_add_color_stop_rgba(exgl_pattern_t*, double offset, double r, double g, double b, double a);

void exgl_save(exgl_t*);
void exgl_restore(exgl_t*);
void exgl_set_operator(exgl_t*, exgl_operator_t);
void exgl_set_source(exgl_t*, exgl_pattern_t*);
void exgl_set_source_rgb(exgl_t*, double r, double g, double b);
void exgl_set_source_rgba(exgl_t*, double r, double g, double b, double a);
void exgl_set_source_surface(exgl_t*, exgl_surface_t*, double x, double y);
void exgl_set_antialias(exgl_t*, exgl_antialias_t);
void exgl_set_line_width(exgl_t*, double width);
void exgl_set_line_cap(exgl_t*, exgl_line_cap_t);
void exgl_set_line_join(exgl_t*, exgl_line_join_t);
void exgl_set_fill_rule(exgl_t*, exgl_fill_rule_t);
void exgl_new_path(exgl_t*);
void exgl_new_sub_path(exgl_t*);
void exgl_move_to(exgl_t*, double x, double y);
void exgl_line_to(exgl_t*, double x, double y);
void exgl_rel_move_to(exgl_t*, double dx, double dy);
void exgl_rel_line_to(exgl_t*, double dx, double dy);
void exgl_curve_to(exgl_t*, double x1, double y1, double x2, double y2, double x3, double y3);
void exgl_close_path(exgl_t*);
void exgl_rectangle(exgl_t*, double x, double y, double w, double h);
void exgl_arc(exgl_t*, double x, double y, double radius, double start, double end);
void exgl_arc_negative(exgl_t*, double x, double y, double radius, double start, double end);
bool exgl_has_current_point(const exgl_t*);
void exgl_get_current_point(const exgl_t*, double* x, double* y);
void exgl_clip(exgl_t*);
void exgl_clip_preserve(exgl_t*);
void exgl_reset_clip(exgl_t*);
void exgl_clip_extents(exgl_t*, double* x0, double* y0, double* x1, double* y1);
void exgl_paint(exgl_t*);
void exgl_paint_with_alpha(exgl_t*, double alpha);
void exgl_stroke(exgl_t*);
void exgl_stroke_preserve(exgl_t*);
void exgl_fill(exgl_t*);
void exgl_fill_preserve(exgl_t*);

void exgl_matrix_init(exgl_matrix_t*, double xx, double yx, double xy, double yy, double x0, double y0);
void exgl_matrix_init_identity(exgl_matrix_t*);
void exgl_matrix_init_translate(exgl_matrix_t*, double tx, double ty);
void exgl_matrix_init_scale(exgl_matrix_t*, double sx, double sy);
void exgl_matrix_init_rotate(exgl_matrix_t*, double radians);
void exgl_matrix_translate(exgl_matrix_t*, double tx, double ty);
void exgl_matrix_scale(exgl_matrix_t*, double sx, double sy);
void exgl_matrix_rotate(exgl_matrix_t*, double radians);
exgl_status_t exgl_matrix_invert(exgl_matrix_t*);
void exgl_matrix_multiply(exgl_matrix_t* result, const exgl_matrix_t* a, const exgl_matrix_t* b);
void exgl_matrix_transform_distance(const exgl_matrix_t*, double* x, double* y);
void exgl_matrix_transform_point(const exgl_matrix_t*, double* x, double* y);
void exgl_translate(exgl_t*, double x, double y);
void exgl_scale(exgl_t*, double x, double y);
void exgl_rotate(exgl_t*, double radians);
void exgl_transform(exgl_t*, const exgl_matrix_t*);
void exgl_set_matrix(exgl_t*, const exgl_matrix_t*);
void exgl_get_matrix(const exgl_t*, exgl_matrix_t*);
void exgl_identity_matrix(exgl_t*);
void exgl_user_to_device(const exgl_t*, double* x, double* y);
void exgl_device_to_user(const exgl_t*, double* x, double* y);

void exgl_set_font_face(exgl_t*, exgl_font_face_t*);
void exgl_set_font_size(exgl_t*, double size);
void exgl_font_extents(exgl_t*, exgl_font_extents_t*);
void exgl_text_extents(exgl_t*, const char* text, exgl_text_extents_t*);
void exgl_show_text(exgl_t*, const char* text);

// The caller promises to keep the image immutable until ExImage::clear().
void exglMarkReadOnly(ExImage& src) noexcept;
void exglDrawImage(ExglCtx*, const ExImage&, double x, double y, double w, double h);
void exglText(ExglCtx*, const char* utf8, double x, double baseline);

// Draw synchronously into the canvas, respecting its origin and damage.
// End this scope before another renderer accesses the pixels.
class Exgl {
    const ExCanvas* const canvas;
    mutable ExglCtx local;
public:
    struct Face {
        ExglFontFace* crf = nullptr;
        static void initFtLib() {}
        static void finiFtLib() {}
        bool load(const char* path, const char* name);
        void destroy() { crf = nullptr; }
    };
    using Context = exgl_t;
    using FontFace = exgl_font_face_t;
    using Surface = exgl_surface_t;
    using FontExtents = exgl_font_extents_t;
    using TextExtents = exgl_text_extents_t;
    using Pattern = exgl_pattern_t;
    using Point = ExglPoint;
    using Size = ExglSize;
    using Rect = ExglRect;
    using Box = ExglBox;
    using Color = ExglColor;

    static const uint32 Left    = (1U << 0);
    static const uint32 Right   = (2U << 0);
    static const uint32 Center  = (0U << 0);
    static const uint32 Top     = (1U << 2);
    static const uint32 Bottom  = (2U << 2);
    static const uint32 VCenter = (0U << 2);

    Exgl(const ExCanvas* canvas, const ExRegion* damage) noexcept;
    ~Exgl() noexcept;
    Exgl(const Exgl&) = delete;
    Exgl& operator=(const Exgl&) = delete;
    const ExCanvas* getCanvas() const noexcept { return canvas; }
    exgl_t* eg() const noexcept { return &local; }
    ExglCtx* cr() const noexcept { return eg(); }
    operator ExglCtx*() const noexcept { return cr(); }
    ExglGradient* linear(double x, double y, double x1, double y1) {
        local.scratch = {x, y, x1-x, y1-y, {}};
        return &local.scratch;
    }
    void fill_rect_rgba(const Rect& r, const Color& c);
    void fill_rect_rgba(double x, double y, double w, double h, const Color& c);
    void set_font(ExglFontFace* font, double size);
    static void text_extent(ExglCtx*, ExglFontFace*, double, const char*, exgl_text_extents_t*);
    static Point text_align(const exgl_font_extents_t& fe, const exgl_text_extents_t& te,
                            const Rect& r, uint32 align = 0U);
    Point text_align(const char* text, const Rect& r, uint32 align = 0U);
    void show_text(const char* text, const Color& color, const Rect& r, uint32 align = 0U);
    void show_text(const char* text, const Color& color, const Point& p);
    void show_text(const char* text, double r, double g, double b, double x, double y);
    void new_path() { exgl_new_path(cr()); }
    void close_path() { exgl_close_path(cr()); }
    void move_to(double x, double y) { exgl_move_to(cr(), x, y); }
    void line_to(double x, double y) { exgl_line_to(cr(), x, y); }
    void stroke() { exgl_stroke(cr()); }
    void paint() { exgl_paint(cr()); }
    void fill_preserve() { exgl_fill_preserve(cr()); }
    void set_line_width(double width) { exgl_set_line_width(cr(), width); }
    void set_source_rgb(double r, double g, double b) { exgl_set_source_rgb(cr(), r, g, b); }
    void set_source_rgba(double r, double g, double b, double a) { exgl_set_source_rgba(cr(), r, g, b, a); }
    void set_source_surface(Surface* surface, double x, double y) { exgl_set_source_surface(cr(), surface, x, y); }
    void set_source(Pattern* pattern) { exgl_set_source(cr(), pattern); }
    void paint_with_alpha(double opacity) { exgl_paint_with_alpha(cr(), opacity); }
    void pattern_add_color_stop_rgb(Pattern* p, double t, double r, double g, double b) { exgl_pattern_add_color_stop_rgb(p, t, r, g, b); }
    void pattern_add_color_stop_rgba(Pattern* p, double t, double r, double g, double b, double a) { exgl_pattern_add_color_stop_rgba(p, t, r, g, b, a); }
    void pattern_destroy(Pattern* pattern) { exgl_pattern_destroy(pattern); }
    void fill() { exgl_fill(cr()); }
    void rectangle(double x, double y, double w, double h) { exgl_rectangle(cr(), x, y, w, h); }
    void round_stroke() {
        exgl_set_line_join(cr(), EXGL_LINE_JOIN_ROUND);
        exgl_set_line_cap(cr(), EXGL_LINE_CAP_ROUND);
        exgl_set_antialias(cr(), EXGL_ANTIALIAS_GRAY);
    }
};


#endif//__exglapi_h__
