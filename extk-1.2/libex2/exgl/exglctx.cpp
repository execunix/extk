/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exglapi.h"
#include "exglbitmap.h"
#include "eximage.h"
#include "exglfont.h"
#include <algorithm>
#include <cmath>
#include <new>

exgl_status_t exgl_surface_status(const exgl_surface_t* s)
{
    if (!s || !s->bits) return EXGL_STATUS_NULL_POINTER;
    return s->bpp == 32 && s->width > 0 && s->height > 0
        ? EXGL_STATUS_SUCCESS : EXGL_STATUS_INVALID_SIZE;
}

int exgl_format_stride_for_width(exgl_format_t format, int width)
{
    return format == EXGL_FORMAT_ARGB32 && width > 0 && width <= INT32_MAX / 4 ? width * 4 : -1;
}

exgl_surface_t* exgl_image_surface_create(exgl_format_t format, int w, int h)
{
    if (exgl_format_stride_for_width(format, w) < 0 || h <= 0) return nullptr;
    auto* s = ExImage::create(w, h, Ex_IMAGE_DIRECT_8888);
    if (s) {
        s->egRefs = 1;
        s->fill(0);
    }
    return s;
}

exgl_surface_t* exgl_image_surface_create_for_data(uint8* data, exgl_format_t format, int w, int h, int stride)
{
    const int minimum = exgl_format_stride_for_width(format, w);
    if (!data || minimum < 0 || stride < minimum || h <= 0 || stride > INT32_MAX / h) return nullptr;
    auto* s = new (std::nothrow) ExImage;
    if (!s || !s->init(w, h, Ex_IMAGE_DIRECT_8888, {data, size_t(stride) * h, stride})) {
        delete s;
        return nullptr;
    }
    s->egRefs = 1;
    return s;
}

uint8* exgl_image_surface_get_data(exgl_surface_t* s) { return s ? s->bits : nullptr; }
int exgl_image_surface_get_width(const exgl_surface_t* s) { return s ? s->width : 0; }
int exgl_image_surface_get_height(const exgl_surface_t* s) { return s ? s->height : 0; }
int exgl_image_surface_get_stride(const exgl_surface_t* s) { return s ? s->bpl : 0; }

void exgl_surface_flush(ExImage* s) {
    (void)s; // EXGL writes are synchronous.
}
void exgl_surface_mark_dirty(ExImage* s) {
    if (!s) return;
    s->flags &= ~ExglBitmapOp::AlphaMask;
}
void exgl_surface_mark_dirty_rectangle(ExImage* s, int32, int32, int32, int32) {
    exgl_surface_mark_dirty(s);
}

exgl_surface_t* exgl_surface_reference(exgl_surface_t* s)
{
    if (s && s->egRefs) ++s->egRefs;
    return s;
}

void exgl_surface_destroy(exgl_surface_t* s)
{
    if (s && s->egRefs && !--s->egRefs) delete s;
}

exgl_status_t exgl_surface_write_to_png(exgl_surface_t* s, const char* name)
{
    if (!s || !name) return EXGL_STATUS_NULL_POINTER;
    return s->savePng(name) ? EXGL_STATUS_SUCCESS : EXGL_STATUS_WRITE_ERROR;
}

exgl_t* exgl_create(exgl_surface_t* target)
{
    if (exgl_surface_status(target) != EXGL_STATUS_SUCCESS) return nullptr;
    auto* c = new (std::nothrow) exgl_t;
    if (c) {
        c->target = exgl_surface_reference(target);
    }
    return c;
}

exgl_surface_t* exgl_get_target(exgl_t* c) { return c ? const_cast<ExImage*>(c->target) : nullptr; }

ExglCtx::~ExglCtx()
{
    exgl_surface_destroy(image);
    for (int i = 0; i < depth; ++i) exgl_surface_destroy(saved[i]->image);
}

void exgl_destroy(exgl_t* c)
{
    if (!c) return;
    auto* target = exgl_get_target(c);
    delete c;
    exgl_surface_destroy(target);
}

exgl_status_t exgl_status(const ExglCtx* c) {
    if (!c || !c->target) return EXGL_STATUS_NULL_POINTER;
    return c->overflow ? EXGL_STATUS_INVALID_PATH_DATA : c->error;
}

const char* exgl_status_to_string(exgl_status_t status)
{
    switch (status) {
        case EXGL_STATUS_SUCCESS: return "success";
        case EXGL_STATUS_NULL_POINTER: return "missing surface or context";
        case EXGL_STATUS_INVALID_PATH_DATA: return "invalid or oversized path";
        case EXGL_STATUS_INVALID_RESTORE: return "restore without save";
        case EXGL_STATUS_INVALID_MATRIX: return "singular or nonfinite matrix";
        case EXGL_STATUS_INVALID_CLIP: return "clip must be an axis-aligned rectangle";
        case EXGL_STATUS_STACK_OVERFLOW: return "save stack full";
        case EXGL_STATUS_INVALID_SIZE: return "invalid surface size";
        case EXGL_STATUS_WRITE_ERROR: return "image write failed";
    }
    return "unknown status";
}

void exgl_save(exgl_t* c)
{
    if (!c || c->error) return;
    if (c->depth == exgl_t::SaveCapacity) {
        c->error = EXGL_STATUS_STACK_OVERFLOW;
        return;
    }
    exgl_surface_reference(c->image);
    c->saved[c->depth++].emplace(static_cast<const ExglState&>(*c));
}

void exgl_restore(exgl_t* c)
{
    if (!c || c->error) return;
    if (!c->depth) {
        c->error = EXGL_STATUS_INVALID_RESTORE;
        return;
    }
    exgl_surface_destroy(c->image);
    auto& state = c->saved[--c->depth];
    static_cast<ExglState&>(*c) = *state;
    state.reset();
}

void exgl_set_operator(ExglCtx* c, exgl_operator_t op) {
    if (!c) return;
    c->op = op;
}

void exgl_set_line_width(ExglCtx* c, double w) {
    if (!c) return;
    c->lineWidth = w > 0. && w <= 4096. ? w : 0.;
}
void exgl_set_line_cap(exgl_t* c, exgl_line_cap_t cap) { if (c) c->cap = cap; }
void exgl_set_line_join(exgl_t* c, exgl_line_join_t join) { if (c) c->join = join; }
void exgl_set_antialias(exgl_t* c, exgl_antialias_t aa) { if (c) c->antialias = aa; }
void exgl_set_fill_rule(exgl_t* c, exgl_fill_rule_t rule) { if (c) c->rule = rule; }

void exgl_matrix_init(exgl_matrix_t* m, double xx, double yx, double xy, double yy, double x0, double y0)
{
    *m = {xx, yx, xy, yy, x0, y0};
}
void exgl_matrix_init_identity(exgl_matrix_t* m) { *m = {1, 0, 0, 1, 0, 0}; }
void exgl_matrix_init_translate(exgl_matrix_t* m, double x, double y) { *m = {1, 0, 0, 1, x, y}; }
void exgl_matrix_init_scale(exgl_matrix_t* m, double x, double y) { *m = {x, 0, 0, y, 0, 0}; }
void exgl_matrix_init_rotate(exgl_matrix_t* m, double a)
{
    const double s = std::sin(a), c = std::cos(a);
    *m = {c, s, -s, c, 0, 0};
}
void exgl_matrix_transform_distance(const exgl_matrix_t* m, double* x, double* y)
{
    const double u = *x;
    *x = m->xx * u + m->xy * *y;
    *y = m->yx * u + m->yy * *y;
}
void exgl_matrix_transform_point(const exgl_matrix_t* m, double* x, double* y)
{
    exgl_matrix_transform_distance(m, x, y);
    *x += m->x0;
    *y += m->y0;
}
void exgl_matrix_multiply(exgl_matrix_t* out, const exgl_matrix_t* a, const exgl_matrix_t* b)
{
    // Apply a first, then b. Either input may alias out.
    auto result = *a;
    exgl_matrix_transform_distance(b, &result.xx, &result.yx);
    exgl_matrix_transform_distance(b, &result.xy, &result.yy);
    exgl_matrix_transform_point(b, &result.x0, &result.y0);
    *out = result;
}
void exgl_matrix_translate(exgl_matrix_t* m, double x, double y)
{
    exgl_matrix_transform_point(m, &x, &y);
    m->x0 = x;
    m->y0 = y;
}
void exgl_matrix_scale(exgl_matrix_t* m, double x, double y)
{
    m->xx *= x;
    m->yx *= x;
    m->xy *= y;
    m->yy *= y;
}
void exgl_matrix_rotate(exgl_matrix_t* m, double a)
{
    exgl_matrix_t r;
    exgl_matrix_init_rotate(&r, a);
    exgl_matrix_multiply(m, &r, m);
}
exgl_status_t exgl_matrix_invert(exgl_matrix_t* m)
{
    if (!m) return EXGL_STATUS_NULL_POINTER;
    const double det = m->xx * m->yy - m->yx * m->xy;
    if (!std::isfinite(det) || !det) return EXGL_STATUS_INVALID_MATRIX;
    exgl_matrix_t inv{m->yy / det, -m->yx / det, -m->xy / det, m->xx / det, -m->x0, -m->y0};
    exgl_matrix_transform_distance(&inv, &inv.x0, &inv.y0);
    if (!std::isfinite(inv.x0) || !std::isfinite(inv.y0)) return EXGL_STATUS_INVALID_MATRIX;
    *m = inv;
    return EXGL_STATUS_SUCCESS;
}

void exgl_get_matrix(const exgl_t* c, exgl_matrix_t* m) { if (c && m) *m = c->matrix; }
void exgl_set_matrix(exgl_t* c, const exgl_matrix_t* m)
{
    if (!c || !m || c->error) return;
    auto inv = *m;
    if (exgl_matrix_invert(&inv)) c->error = EXGL_STATUS_INVALID_MATRIX;
    else c->matrix = *m;
}
void exgl_transform(exgl_t* c, const exgl_matrix_t* m)
{
    if (!c || !m) return;
    exgl_matrix_t next;
    exgl_matrix_multiply(&next, m, &c->matrix);
    exgl_set_matrix(c, &next);
}
void exgl_translate(exgl_t* c, double x, double y)
{
    const exgl_matrix_t m{1, 0, 0, 1, x, y};
    exgl_transform(c, &m);
}
void exgl_scale(exgl_t* c, double x, double y)
{
    const exgl_matrix_t m{x, 0, 0, y, 0, 0};
    exgl_transform(c, &m);
}
void exgl_rotate(exgl_t* c, double a)
{
    exgl_matrix_t m;
    exgl_matrix_init_rotate(&m, a);
    exgl_transform(c, &m);
}
void exgl_identity_matrix(exgl_t* c) { if (c) exgl_matrix_init_identity(&c->matrix); }
void exgl_user_to_device(const exgl_t* c, double* x, double* y)
{
    exgl_matrix_transform_point(&c->matrix, x, y);
    *x -= c->ox;
    *y -= c->oy;
}
void exgl_device_to_user(const exgl_t* c, double* x, double* y)
{
    auto inv = c->matrix;
    if (exgl_matrix_invert(&inv)) return;
    *x += c->ox;
    *y += c->oy;
    exgl_matrix_transform_point(&inv, x, y);
}

void exgl_clip_preserve(exgl_t* c)
{
    if (!c || c->error) return;
    ExBox box(0, 0, 0, 0);
    if (c->count > 1 || c->overflow) {
        const auto* p = c->path;
        if (!c->isRectangle()) {
            c->error = EXGL_STATUS_INVALID_CLIP;
            return;
        }
        const auto edge = [](double v) { return int(std::ceil(v - .5)); };
        box = ExBox(edge(std::min(p[0].x, p[2].x)), edge(std::min(p[0].y, p[2].y)),
                    edge(std::max(p[0].x, p[2].x)), edge(std::max(p[0].y, p[2].y)));
    }
    if (c->clipped && !box.intersect(c->clipBox)) box = ExBox(0, 0, 0, 0);
    c->clipBox = box;
    c->clipped = true;
}
void exgl_clip(exgl_t* c) { exgl_clip_preserve(c); exgl_new_path(c); }
void exgl_reset_clip(exgl_t* c) { if (c) c->clipped = false; }
void exgl_clip_extents(exgl_t* c, double* x0, double* y0, double* x1, double* y1)
{
    if (!c || !c->target) return;
    ExBox b(0, 0, c->target->width, c->target->height);
    bool visible = (!c->clipped || b.intersect(c->clipBox)) && (!c->clip || b.intersect(*c->clip));
    if (visible && c->damage) {
        ExBox extent(0, 0, 0, 0);
        visible = false;
        for (int i = 0; i < c->damage->n_boxes; ++i) {
            ExBox box = c->damage->boxes[i];
            box.move(-c->ox, -c->oy);
            if (!box.intersect(b)) continue;
            if (!visible) extent = box;
            else {
                extent.l = std::min(extent.l, box.l);
                extent.t = std::min(extent.t, box.t);
                extent.r = std::max(extent.r, box.r);
                extent.b = std::max(extent.b, box.b);
            }
            visible = true;
        }
        b = extent;
    }
    if (!visible) {
        *x0 = *x1 = *y0 = *y1 = 0.;
        return;
    }
    *x0 = *y0 = HUGE_VAL;
    *x1 = *y1 = -HUGE_VAL;
    for (int i = 0; i < 4; ++i) {
        double x = i & 1 ? b.r : b.l, y = i & 2 ? b.b : b.t;
        exgl_device_to_user(c, &x, &y);
        *x0 = std::min(*x0, x); *y0 = std::min(*y0, y);
        *x1 = std::max(*x1, x); *y1 = std::max(*y1, y);
    }
}

void exgl_set_font_face(exgl_t* c, exgl_font_face_t* f) { if (c) c->font = f; }
void exgl_set_font_size(exgl_t* c, double size) { if (c) c->fontSize = size; }
void exgl_font_extents(exgl_t* c, exgl_font_extents_t* fe)
{
    if (c && fe) exglFontExtents(c->font, c->fontSize, fe);
}
void exgl_text_extents(exgl_t* c, const char* text, exgl_text_extents_t* te)
{
    if (c && te) exglTextExtents(c->font, c->fontSize, text, te);
}
void exgl_show_text(exgl_t* c, const char* text)
{
    if (!c || !text || c->error) return;
    double x = 0., y = 0.;
    exgl_get_current_point(c, &x, &y);
    exgl_text_extents_t ext{};
    exgl_text_extents(c, text, &ext);
    exglText(c, text, x, y);
    exgl_move_to(c, x + ext.x_advance, y + ext.y_advance);
}
