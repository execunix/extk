/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <excairo.h>
#undef NDEBUG
#include <cassert>
#include <cstring>

namespace {
struct Png {
    uint8 bytes[1024]{};
    size_t size = 0, pos = 0;

    static cr_status_t write(void* data, const uint8* bytes, uint32 length)
    {
        auto& png = *static_cast<Png*>(data);
        if (length > sizeof(png.bytes) - png.size) return CR_STATUS_WRITE_ERROR;
        std::memcpy(png.bytes + png.size, bytes, length);
        png.size += length;
        return CR_STATUS_SUCCESS;
    }

    static cr_status_t read(void* data, uint8* bytes, uint32 length)
    {
        auto& png = *static_cast<Png*>(data);
        if (length > png.size - png.pos) return CR_STATUS_READ_ERROR;
        std::memcpy(bytes, png.bytes + png.pos, length);
        png.pos += length;
        return CR_STATUS_SUCCESS;
    }
};

void testRecording()
{
    const cr_rectangle_t bounds{0, 0, 3, 1};
    auto* recording = cr_recording_surface_create(CR_CONTENT_COLOR_ALPHA, &bounds);
    cr_rectangle_t extent{};
    assert(cr_recording_surface_get_extents(recording, &extent));
    assert(extent.width == 3 && extent.height == 1);
    auto* cr = cr_create(recording);
    cr_rectangle(cr, 1, 0, 1, 1);
    cr_clip(cr);
    auto* clip = cr_copy_clip_rectangle_list(cr);
    assert(clip->status == CR_STATUS_SUCCESS && clip->num_rectangles == 1);
    assert(clip->rectangles[0].x == 1 && clip->rectangles[0].width == 1);
    cr_rectangle_list_destroy(clip);
    cr_set_source_rgb(cr, 1, 0, 0);
    cr_paint(cr);
    cr_destroy(cr);
    cr_recording_surface_ink_extents(recording, &extent.x, &extent.y, &extent.width, &extent.height);
    assert(extent.x == 1 && extent.y == 0 && extent.width == 1 && extent.height == 1);

    uint32 pixels[3]{};
    auto* image = cr_image_surface_create_for_data(reinterpret_cast<uint8*>(pixels), CR_FORMAT_ARGB32,
                                                    3, 1, sizeof(pixels));
    cr = cr_create(image);
    cr_set_source_surface(cr, recording, 0, 0);
    cr_surface_destroy(recording); // The source holds its own reference.
    cr_paint(cr);
    cr_destroy(cr);
    cr_surface_flush(image);
    assert(pixels[0] == 0 && pixels[1] == 0xffff0000U && pixels[2] == 0);
    pixels[0] = 0xff00ff00U;
    cr_surface_mark_dirty_rectangle(image, 0, 0, 1, 1);

    Png png;
    assert(cr_surface_write_to_png_stream(image, Png::write, &png) == CR_STATUS_SUCCESS);
    auto* decoded = cr_image_surface_create_from_png_stream(Png::read, &png);
    assert(cr_surface_status(decoded) == CR_STATUS_SUCCESS);
    assert(cr_image_surface_get_width(decoded) == 3 && cr_image_surface_get_height(decoded) == 1);
    cr_surface_flush(decoded);
    assert(std::memcmp(cr_image_surface_get_data(decoded), pixels, sizeof(pixels)) == 0);
    cr_surface_destroy(decoded);

    png.size = png.pos = 0;
    decoded = cr_image_surface_create_from_png_stream(Png::read, &png);
    assert(cr_surface_status(decoded) == CR_STATUS_READ_ERROR);
    cr_surface_destroy(decoded);
    png.size = sizeof(png.bytes);
    assert(cr_surface_write_to_png_stream(image, Png::write, &png) == CR_STATUS_WRITE_ERROR);
    cr_surface_destroy(image);
}

void testPatterns()
{
    auto* gradient = cr_pattern_create_linear(1, 2, 3, 4);
    cr_matrix_t translation, scale, matrix;
    cr_matrix_init_translate(&translation, 1, 2);
    cr_matrix_init_scale(&scale, 3, 4);
    cr_matrix_multiply(&matrix, &translation, &scale);
    cr_pattern_set_matrix(gradient, &matrix);
    cr_matrix_init_identity(&matrix);
    cr_pattern_get_matrix(gradient, &matrix);
    double x = 2, y = 1;
    cr_matrix_transform_point(&matrix, &x, &y);
    assert(x == 9 && y == 12);
    cr_pattern_set_filter(gradient, CR_FILTER_NEAREST);
    assert(cr_pattern_get_filter(gradient) == CR_FILTER_NEAREST);
    cr_pattern_add_color_stop_rgba(gradient, .25, 1, 0, .5, .75);
    double offset, r, g, b, a;
    assert(cr_pattern_get_color_stop_rgba(gradient, 0, &offset, &r, &g, &b, &a) == CR_STATUS_SUCCESS);
    assert(offset == .25 && r == 1 && g == 0 && b == .5 && a == .75);
    assert(cr_pattern_get_rgba(gradient, &r, &g, &b, &a) == CR_STATUS_PATTERN_TYPE_MISMATCH);
#if CR_VERSION >= CR_VERSION_ENCODE(1, 18, 0)
    cr_pattern_set_dither(gradient, CR_DITHER_BEST);
    assert(cr_pattern_get_dither(gradient) == CR_DITHER_BEST);
#endif
    cr_pattern_destroy(gradient);

    auto* mesh = cr_pattern_create_mesh();
    cr_mesh_pattern_begin_patch(mesh);
    cr_mesh_pattern_move_to(mesh, 2, 3);
    cr_mesh_pattern_line_to(mesh, 7, 3);
    cr_mesh_pattern_line_to(mesh, 7, 8);
    cr_mesh_pattern_line_to(mesh, 2, 8);
    cr_mesh_pattern_set_corner_color_rgba(mesh, 2, 0, 1, .5, .75);
    cr_mesh_pattern_end_patch(mesh);
    uint32 count = 0;
    assert(cr_mesh_pattern_get_patch_count(mesh, &count) == CR_STATUS_SUCCESS && count == 1);
    assert(cr_mesh_pattern_get_corner_color_rgba(mesh, 0, 2, &r, &g, &b, &a) == CR_STATUS_SUCCESS);
    assert(r == 0 && g == 1 && b == .5 && a == .75);
    auto* path = cr_mesh_pattern_get_path(mesh, 0);
    assert(path->status == CR_STATUS_SUCCESS && path->num_data >= 2);
    assert(path->data[0].header.type == CR_PATH_MOVE_TO);
    assert(path->data[1].point.x == 2 && path->data[1].point.y == 3);
    cr_path_destroy(path);
    cr_pattern_destroy(mesh);
}

void testObserver()
{
    auto* target = cr_image_surface_create(CR_FORMAT_ARGB32, 4, 4);
    auto* observer = cr_surface_create_observer(target, CR_SURFACE_OBSERVER_NORMAL);
    auto* device = cr_device_reference(cr_surface_get_device(observer));
    assert(device && cr_device_status(device) == CR_STATUS_SUCCESS);
    cr_user_data_key_t key{};
    int releases = 0;
    const auto destroy = [](void* data) { ++*static_cast<int*>(data); };
    assert(cr_device_set_user_data(device, &key, &releases, destroy) == CR_STATUS_SUCCESS);
    int paints = 0;
    const auto onPaint = [](cr_surface_t*, cr_surface_t*, void* data) { ++*static_cast<int*>(data); };
    assert(cr_surface_observer_add_paint_callback(observer, onPaint, &paints) == CR_STATUS_SUCCESS);
    auto* cr = cr_create(observer);
    cr_paint(cr);
    cr_destroy(cr);
    cr_device_flush(device);
    assert(paints == 1);
    cr_surface_destroy(observer);
    cr_surface_destroy(target);
    assert(!releases && cr_device_get_user_data(device, &key) == &releases);
    cr_device_destroy(device);
    assert(releases == 1);
}

void testGlyphs()
{
    // A user font maps code points directly to indices without installed system fonts.
    auto* face = cr_user_font_face_create();
    const auto render = [](cr_scaled_font_t*, ulong, cr_t* cr, cr_text_extents_t* extents) {
        cr_rectangle(cr, 0, -1, .5, 1);
        cr_fill(cr);
        extents->x_advance = 1;
        return cr_status(cr);
    };
    cr_user_font_face_set_render_glyph_func(face, render);
    assert(cr_user_font_face_get_render_glyph_func(face) == render);
    auto* image = cr_image_surface_create(CR_FORMAT_ARGB32, 16, 8);
    auto* cr = cr_create(image);
    cr_set_font_face(cr, face);
    cr_font_face_destroy(face);
    cr_set_font_size(cr, 8);
    cr_glyph_t* glyphs = nullptr;
    cr_text_cluster_t* clusters = nullptr;
    cr_text_cluster_flags_t flags{};
    int32 count = 0, groups = 0;
    const char text[] = u8"A한";
    auto* scaled = cr_get_scaled_font(cr);
    assert(cr_scaled_font_text_to_glyphs(scaled, 0, 8, text, -1, &glyphs, &count,
                                         &clusters, &groups, &flags) == CR_STATUS_SUCCESS);
    assert(count == 2 && glyphs[0].index == 'A' && glyphs[1].index == U'한');
    assert(groups == 2 && clusters[0].num_bytes == 1 && clusters[1].num_bytes == 3);
    cr_show_text_glyphs(cr, text, -1, glyphs, count, clusters, groups, flags);
    assert(cr_status(cr) == CR_STATUS_SUCCESS);
    cr_surface_flush(image);
    const auto* row = reinterpret_cast<const uint32*>(cr_image_surface_get_data(image)
                                                     + 4 * cr_image_surface_get_stride(image));
    assert(row[2] && !row[6] && row[10] && !row[14]);
    cr_text_cluster_free(clusters);
    cr_glyph_free(glyphs);
    glyphs = nullptr;
    count = 0;
    assert(cr_scaled_font_text_to_glyphs(scaled, 0, 8, text, 1, &glyphs, &count) == CR_STATUS_SUCCESS);
    assert(count == 1 && glyphs[0].index == 'A');
    cr_glyph_free(glyphs);
    cr_destroy(cr);
    cr_surface_destroy(image);
}
}

void testCairo()
{
    static_assert(noexcept(cr_version()) && noexcept(cr_version_string()));
    assert(cr_version() >= CR_VERSION_ENCODE(1, 16, 0) && *cr_version_string());
    testRecording();
    testPatterns();
    testObserver();
    testGlyphs();
}
