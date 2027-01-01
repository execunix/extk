/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __demo_gl_h__
#define __demo_gl_h__

#include "../../appcommon/appgl.h"

// Operations used by the demo in addition to the common AppGl interface.
// Bind the native functions with their actual parameter types.
namespace demo2::gl {
#if CONF_CAIRO
inline constexpr auto save = cairo_save;
inline constexpr auto restore = cairo_restore;
inline constexpr auto clip = cairo_clip;
inline constexpr auto resetClip = cairo_reset_clip;
inline constexpr auto translate = cairo_translate;
inline constexpr auto rotate = cairo_rotate;
inline constexpr auto scale = cairo_scale;
inline constexpr auto arc = cairo_arc;
inline constexpr auto curveTo = cairo_curve_to;
inline constexpr auto strokePreserve = cairo_stroke_preserve;

inline void evenOdd(AppGl& gl) { cairo_set_fill_rule(gl, CAIRO_FILL_RULE_EVEN_ODD); }
inline void antialias(AppGl& gl) { cairo_set_antialias(gl, CAIRO_ANTIALIAS_GRAY); }
inline void roundJoin(AppGl& gl) { cairo_set_line_join(gl, CAIRO_LINE_JOIN_ROUND); }
inline void roundCap(AppGl& gl) { cairo_set_line_cap(gl, CAIRO_LINE_CAP_ROUND); }
inline bool good(AppGl& gl) { return cairo_status(gl) == CAIRO_STATUS_SUCCESS; }
inline void clear(AppGl& gl)
{
    cairo_set_operator(gl, CAIRO_OPERATOR_CLEAR);
    gl.paint();
    cairo_set_operator(gl, CAIRO_OPERATOR_OVER);
}
#else
inline void save(AppGl& gl) { gl.gc()->save(); }
inline void restore(AppGl& gl) { gl.gc()->restore(); }
inline void clip(AppGl& gl) { gl.gc()->clip(); }
inline void resetClip(AppGl& gl) { gl.gc()->resetClip(); }
inline void arc(AppGl& gl, double x, double y, double radius, double start, double end) noexcept {
    gl.gc()->arc(x, y, radius, start, end);
}
inline void curveTo(AppGl& gl, double x1, double y1, double x2, double y2, double x3, double y3) noexcept {
    gl.gc()->curveTo(x1, y1, x2, y2, x3, y3);
}
inline void strokePreserve(AppGl& gl) { gl.gc()->strokePreserve(); }

inline void translate(AppGl& gl, double x, double y) noexcept { gl.gc()->translate(x, y); }
inline void rotate(AppGl& gl, double radians) noexcept { gl.gc()->rotate(radians); }
inline void scale(AppGl& gl, double x, double y) noexcept { gl.gc()->scale(x, y); }
inline void evenOdd(AppGl& gl) { gl.gc()->setFillRule(ExglFillRule::EvenOdd); }
inline void antialias(AppGl& gl) { gl.gc()->setAntialias(ExglAntialias::Gray); }
inline void roundJoin(AppGl& gl) { gl.gc()->setLineJoin(ExglLineJoin::Round); }
inline void roundCap(AppGl& gl) { gl.gc()->setLineCap(ExglLineCap::Round); }
inline bool good(AppGl& gl) { return gl.gc()->status() == ExglStatus::Ok; }
inline void clear(AppGl& gl)
{
    gl.gc()->setOperator(ExglOperator::Clear);
    gl.paint();
    gl.gc()->setOperator(ExglOperator::Over);
}
#endif
} // namespace demo2::gl

#endif//__demo_gl_h__
