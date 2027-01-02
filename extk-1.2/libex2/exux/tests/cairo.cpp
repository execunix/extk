/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "../../../appcommon/appgl.h"
#undef NDEBUG
#include <cassert>
#include <cstring>
#include <type_traits>

static_assert(std::is_same_v<AppGl::Context, cairo_t>);
static_assert(std::is_same_v<AppGl::FontFace, cairo_font_face_t>);
static_assert(std::is_same_v<decltype(&AppGl::gc), cairo_t* (AppGl::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&AppGl::surface), AppGl::ImageSurface (*)(const ExImage&) noexcept>);
static_assert(std::is_convertible_v<AppGl&, cairo_t*>);

namespace {
struct Png {
    uint8 bytes[1024]{};
    size_t size = 0, pos = 0;

    static cairo_status_t write(void* data, const uint8* bytes, uint32 length)
    {
        auto& png = *static_cast<Png*>(data);
        if (length > sizeof(png.bytes) - png.size) return CAIRO_STATUS_WRITE_ERROR;
        std::memcpy(png.bytes + png.size, bytes, length);
        png.size += length;
        return CAIRO_STATUS_SUCCESS;
    }

    static cairo_status_t read(void* data, uint8* bytes, uint32 length)
    {
        auto& png = *static_cast<Png*>(data);
        if (length > png.size - png.pos) return CAIRO_STATUS_READ_ERROR;
        std::memcpy(bytes, png.bytes + png.pos, length);
        png.pos += length;
        return CAIRO_STATUS_SUCCESS;
    }
};

void testRecording()
{
    const cairo_rectangle_t bounds{0, 0, 3, 1};
    auto* recording = cairo_recording_surface_create(CAIRO_CONTENT_COLOR_ALPHA, &bounds);
    cairo_rectangle_t extent{};
    assert(cairo_recording_surface_get_extents(recording, &extent));
    assert(extent.width == 3 && extent.height == 1);
    auto* cr = cairo_create(recording);
    cairo_rectangle(cr, 1, 0, 1, 1);
    cairo_clip(cr);
    auto* clip = cairo_copy_clip_rectangle_list(cr);
    assert(clip->status == CAIRO_STATUS_SUCCESS && clip->num_rectangles == 1);
    assert(clip->rectangles[0].x == 1 && clip->rectangles[0].width == 1);
    cairo_rectangle_list_destroy(clip);
    cairo_set_source_rgb(cr, 1, 0, 0);
    cairo_paint(cr);
    cairo_destroy(cr);
    cairo_recording_surface_ink_extents(recording, &extent.x, &extent.y, &extent.width, &extent.height);
    assert(extent.x == 1 && extent.y == 0 && extent.width == 1 && extent.height == 1);

    uint32 pixels[3]{};
    auto* image = cairo_image_surface_create_for_data(reinterpret_cast<uint8*>(pixels), CAIRO_FORMAT_ARGB32,
                                                    3, 1, sizeof(pixels));
    cr = cairo_create(image);
    cairo_set_source_surface(cr, recording, 0, 0);
    cairo_surface_destroy(recording); // The source holds its own reference.
    cairo_paint(cr);
    cairo_destroy(cr);
    cairo_surface_flush(image);
    assert(pixels[0] == 0 && pixels[1] == 0xffff0000U && pixels[2] == 0);
    pixels[0] = 0xff00ff00U;
    cairo_surface_mark_dirty_rectangle(image, 0, 0, 1, 1);

    Png png;
    assert(cairo_surface_write_to_png_stream(image, Png::write, &png) == CAIRO_STATUS_SUCCESS);
    auto* decoded = cairo_image_surface_create_from_png_stream(Png::read, &png);
    assert(cairo_surface_status(decoded) == CAIRO_STATUS_SUCCESS);
    assert(cairo_image_surface_get_width(decoded) == 3 && cairo_image_surface_get_height(decoded) == 1);
    cairo_surface_flush(decoded);
    assert(std::memcmp(cairo_image_surface_get_data(decoded), pixels, sizeof(pixels)) == 0);
    cairo_surface_destroy(decoded);

    png.size = png.pos = 0;
    decoded = cairo_image_surface_create_from_png_stream(Png::read, &png);
    assert(cairo_surface_status(decoded) == CAIRO_STATUS_READ_ERROR);
    cairo_surface_destroy(decoded);
    png.size = sizeof(png.bytes);
    assert(cairo_surface_write_to_png_stream(image, Png::write, &png) == CAIRO_STATUS_WRITE_ERROR);
    cairo_surface_destroy(image);
}

void testPatternLifetime()
{
    ExCanvas canvas;
    assert(canvas.init(2, 1));
    {
        AppGl gl(&canvas, nullptr);
        {
            auto* const pattern = cairo_pattern_create_linear(.5, 0., 1.5, 0.);
            cairo_pattern_add_color_stop_rgb(pattern, 1., 0., 0., 1.);
            cairo_pattern_add_color_stop_rgb(pattern, 0., 1., 0., 0.);
            cairo_set_source(gl, pattern);
            cairo_pattern_destroy(pattern);
        }
        cairo_paint(gl);
        assert(cairo_status(gl.gc()) == CAIRO_STATUS_SUCCESS);
    }
    uint32 pixel = 0;
    assert(canvas.fbo.getPixel(0, 0, pixel) && pixel == 0xffff0000U);
    assert(canvas.fbo.getPixel(1, 0, pixel) && pixel == 0xff0000ffU);
}

void testPatterns()
{
    auto* gradient = cairo_pattern_create_linear(1, 2, 3, 4);
    cairo_matrix_t translation, scale, matrix;
    cairo_matrix_init_translate(&translation, 1, 2);
    cairo_matrix_init_scale(&scale, 3, 4);
    cairo_matrix_multiply(&matrix, &translation, &scale);
    cairo_pattern_set_matrix(gradient, &matrix);
    cairo_matrix_init_identity(&matrix);
    cairo_pattern_get_matrix(gradient, &matrix);
    double x = 2, y = 1;
    cairo_matrix_transform_point(&matrix, &x, &y);
    assert(x == 9 && y == 12);
    cairo_pattern_set_filter(gradient, CAIRO_FILTER_NEAREST);
    assert(cairo_pattern_get_filter(gradient) == CAIRO_FILTER_NEAREST);
    cairo_pattern_add_color_stop_rgba(gradient, .25, 1, 0, .5, .75);
    double offset, r, g, b, a;
    assert(cairo_pattern_get_color_stop_rgba(gradient, 0, &offset, &r, &g, &b, &a) == CAIRO_STATUS_SUCCESS);
    assert(offset == .25 && r == 1 && g == 0 && b == .5 && a == .75);
    assert(cairo_pattern_get_rgba(gradient, &r, &g, &b, &a) == CAIRO_STATUS_PATTERN_TYPE_MISMATCH);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1, 18, 0)
    cairo_pattern_set_dither(gradient, CAIRO_DITHER_BEST);
    assert(cairo_pattern_get_dither(gradient) == CAIRO_DITHER_BEST);
#endif
    cairo_pattern_destroy(gradient);

    auto* mesh = cairo_pattern_create_mesh();
    cairo_mesh_pattern_begin_patch(mesh);
    cairo_mesh_pattern_move_to(mesh, 2, 3);
    cairo_mesh_pattern_line_to(mesh, 7, 3);
    cairo_mesh_pattern_line_to(mesh, 7, 8);
    cairo_mesh_pattern_line_to(mesh, 2, 8);
    cairo_mesh_pattern_set_corner_color_rgba(mesh, 2, 0, 1, .5, .75);
    cairo_mesh_pattern_end_patch(mesh);
    uint32 count = 0;
    assert(cairo_mesh_pattern_get_patch_count(mesh, &count) == CAIRO_STATUS_SUCCESS && count == 1);
    assert(cairo_mesh_pattern_get_corner_color_rgba(mesh, 0, 2, &r, &g, &b, &a) == CAIRO_STATUS_SUCCESS);
    assert(r == 0 && g == 1 && b == .5 && a == .75);
    auto* path = cairo_mesh_pattern_get_path(mesh, 0);
    assert(path->status == CAIRO_STATUS_SUCCESS && path->num_data >= 2);
    assert(path->data[0].header.type == CAIRO_PATH_MOVE_TO);
    assert(path->data[1].point.x == 2 && path->data[1].point.y == 3);
    cairo_path_destroy(path);
    cairo_pattern_destroy(mesh);
}

void testObserver()
{
    auto* target = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 4, 4);
    auto* observer = cairo_surface_create_observer(target, CAIRO_SURFACE_OBSERVER_NORMAL);
    auto* device = cairo_device_reference(cairo_surface_get_device(observer));
    assert(device && cairo_device_status(device) == CAIRO_STATUS_SUCCESS);
    cairo_user_data_key_t key{};
    int releases = 0;
    const auto destroy = [](void* data) { ++*static_cast<int*>(data); };
    assert(cairo_device_set_user_data(device, &key, &releases, destroy) == CAIRO_STATUS_SUCCESS);
    int paints = 0;
    const auto onPaint = [](cairo_surface_t*, cairo_surface_t*, void* data) { ++*static_cast<int*>(data); };
    assert(cairo_surface_observer_add_paint_callback(observer, onPaint, &paints) == CAIRO_STATUS_SUCCESS);
    auto* cr = cairo_create(observer);
    cairo_paint(cr);
    cairo_destroy(cr);
    cairo_device_flush(device);
    assert(paints == 1);
    cairo_surface_destroy(observer);
    cairo_surface_destroy(target);
    assert(!releases && cairo_device_get_user_data(device, &key) == &releases);
    cairo_device_destroy(device);
    assert(releases == 1);
}

void testGlyphs()
{
    // A user font maps code points directly to indices without installed system fonts.
    auto* face = cairo_user_font_face_create();
    const auto render = [](cairo_scaled_font_t*, ulong, cairo_t* cr, cairo_text_extents_t* extents) {
        cairo_rectangle(cr, 0, -1, .5, 1);
        cairo_fill(cr);
        extents->x_advance = 1;
        return cairo_status(cr);
    };
    cairo_user_font_face_set_render_glyph_func(face, render);
    assert(cairo_user_font_face_get_render_glyph_func(face) == render);
    auto* image = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 16, 8);
    auto* cr = cairo_create(image);
    cairo_set_font_face(cr, face);
    cairo_font_face_destroy(face);
    cairo_set_font_size(cr, 8);
    cairo_glyph_t* glyphs = nullptr;
    cairo_text_cluster_t* clusters = nullptr;
    cairo_text_cluster_flags_t flags{};
    int32 count = 0, groups = 0;
    const char text[] = u8"A한";
    cairo_font_extents_t fe{};
    cairo_text_extents_t te{};
    cairo_font_extents(cr, &fe);
    cairo_text_extents(cr, text, &te);
    const auto metrics = ExglTextMetrics::from(fe, te);
    const ExglFontExtents exgl{fe.ascent, fe.descent, fe.height, fe.max_x_advance, fe.max_y_advance};
    const auto mixed = ExglTextMetrics::from(exgl, te);
    assert(metrics.xBearing == te.x_bearing && metrics.width == te.width);
    assert(metrics.height == fe.height && metrics.descent == fe.descent);
    assert(mixed.xBearing == metrics.xBearing && mixed.width == metrics.width);
    assert(mixed.height == metrics.height && mixed.descent == metrics.descent);
    auto* scaled = cairo_get_scaled_font(cr);
    assert(cairo_scaled_font_text_to_glyphs(scaled, 0, 8, text, -1, &glyphs, &count,
                                         &clusters, &groups, &flags) == CAIRO_STATUS_SUCCESS);
    assert(count == 2 && glyphs[0].index == 'A' && glyphs[1].index == U'한');
    assert(groups == 2 && clusters[0].num_bytes == 1 && clusters[1].num_bytes == 3);
    cairo_show_text_glyphs(cr, text, -1, glyphs, count, clusters, groups, flags);
    assert(cairo_status(cr) == CAIRO_STATUS_SUCCESS);
    cairo_surface_flush(image);
    const auto* row = reinterpret_cast<const uint32*>(cairo_image_surface_get_data(image)
                                                     + 4 * cairo_image_surface_get_stride(image));
    assert(row[2] && !row[6] && row[10] && !row[14]);
    cairo_text_cluster_free(clusters);
    cairo_glyph_free(glyphs);
    glyphs = nullptr;
    count = 0;
    assert(cairo_scaled_font_text_to_glyphs(scaled, 0, 8, text, 1, &glyphs, &count, nullptr, nullptr, nullptr) == CAIRO_STATUS_SUCCESS);
    assert(count == 1 && glyphs[0].index == 'A');
    cairo_glyph_free(glyphs);
    cairo_destroy(cr);
    cairo_surface_destroy(image);
}
}

#include "exgl/drawing.h"

static_assert(std::is_same_v<TestGl, AppGl>);

int main()
{
    assert(cairo_version() >= CAIRO_VERSION_ENCODE(1, 16, 0) && *cairo_version_string());
    testDrawCallbacks();
    testRecording();
    testPatternLifetime();
    testPatterns();
    testObserver();
    testGlyphs();
}
