/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "appgl.h"
#include <exgltypes.h>
#include "explat.h"
#include <ft2build.h>
#include <cairo-ft.h>
#include FT_FREETYPE_H
#include <cstddef>
#include <cerrno>
#include <new>

struct AppGlStorage {
    static void fail(ExCanvas* cv) noexcept {
        if (cv) cv->drawFailed = true;
    }
    static void setDepth(ExCanvas* cv, unsigned depth) noexcept {
        if (cv) cv->adapterDepth = depth;
    }
};

template<> bool ExCanvas::prepare<AppGl>() noexcept {
    if (!isReady()) return false;
    if (releaseAdapter) {
        if (cairo_status(gc<AppGl>()) == CAIRO_STATUS_SUCCESS) return true;
        drawFailed = true;
        if (adapterDepth) return false;
        detachAdapter();
    }
    static_assert(sizeof(AppGl) <= sizeof(adapter) && alignof(AppGl) <= alignof(void*));
    auto* const gl = ::new (static_cast<void*>(adapter)) AppGl(&fbo, 0, 0, nullptr);
    if (cairo_status(gl->gc()) != CAIRO_STATUS_SUCCESS) {
        gl->~AppGl();
        drawFailed = true;
        return false;
    }
    gl->canvas = this;
    releaseAdapter = [](void* p) noexcept { std::launder(static_cast<AppGl*>(p))->~AppGl(); };
    return true;
}

template<> AppGl& ExCanvas::gc<AppGl>() noexcept {
    if (!releaseAdapter) std::terminate();
    return *std::launder(reinterpret_cast<AppGl*>(adapter));
}

void AppGl::set_source(const Pattern& pattern)
{
    auto* const source = cairo_pattern_create_linear(pattern.x0(), pattern.y0(), pattern.x1(), pattern.y1());
    for (int i = 0; i < pattern.count(); ++i) {
        const auto& stop = pattern.stop(i);
        cairo_pattern_add_color_stop_rgba(source, stop.offset, stop.r, stop.g, stop.b, stop.a);
    }
    cairo_set_source(gc(), source);
    cairo_pattern_destroy(source);
}

AppGl::ImageSurface AppGl::surface(const ExImage& image) noexcept
{
    return ImageSurface(cairo_image_surface_create_for_data(image.bits, CAIRO_FORMAT_ARGB32,
                        image.width, image.height, image.bpl), cairo_surface_destroy);
}

cairo_status_t AppGl::writePng(cairo_surface_t* surface, const char* filename)
{
#ifdef WIN32
    std::wstring path;
    if (!filename || !ExPath::toWin32(filename, path))
        return CAIRO_STATUS_INVALID_STRING;
    FILE* file = _wfopen(path.c_str(), L"wb");
    if (!file)
        return CAIRO_STATUS_WRITE_ERROR;
    const auto write = [](void* context, const unsigned char* data, unsigned int length) {
        return fwrite(data, 1, length, static_cast<FILE*>(context)) == length
             ? CAIRO_STATUS_SUCCESS : CAIRO_STATUS_WRITE_ERROR;
    };
    const cairo_status_t status = cairo_surface_write_to_png_stream(surface, write, file);
    if (fclose(file) != 0 && status == CAIRO_STATUS_SUCCESS)
        return CAIRO_STATUS_WRITE_ERROR;
    return status;
#else
    return cairo_surface_write_to_png(surface, filename);
#endif
}

cairo_surface_t* AppGl::readPng(const char* filename)
{
#ifdef WIN32
    std::wstring path;
    if (!filename || !ExPath::toWin32(filename, path))
        return cairo_image_surface_create_from_png_stream([](void*, uint8*, uint32) { return CAIRO_STATUS_READ_ERROR; }, nullptr);
    FILE* const file = _wfopen(path.c_str(), L"rb");
    if (!file) {
        // Return a Cairo error surface so callers can always query and destroy it.
        const auto missing = [](void*, uint8*, uint32) { return CAIRO_STATUS_FILE_NOT_FOUND; };
        if (errno == ENOENT)
            return cairo_image_surface_create_from_png_stream(missing, nullptr);
        return cairo_image_surface_create_from_png_stream([](void*, uint8*, uint32) { return CAIRO_STATUS_READ_ERROR; }, nullptr);
    }
    const auto read = [](void* context, uint8* data, uint32 length) {
        return fread(data, 1, length, static_cast<FILE*>(context)) == length
             ? CAIRO_STATUS_SUCCESS : CAIRO_STATUS_READ_ERROR;
    };
    auto* image = cairo_image_surface_create_from_png_stream(read, file);
    fclose(file);
    return image;
#else
    return filename ? cairo_image_surface_create_from_png(filename)
                    : cairo_image_surface_create_from_png_stream([](void*, uint8*, uint32) { return CAIRO_STATUS_READ_ERROR; }, nullptr);
#endif
}

// AppGl::Face
//
static FT_Library ftLib;
// Keep FreeType alive across overlapping application font users.
// Serialize init/fini pairs with GUI use.
static unsigned ftLibUsers;

void AppGl::Face::finiFtLib()
{
    exassert(ftLibUsers != 0U);
    if (ftLibUsers != 0U && --ftLibUsers == 0U && ftLib != NULL) {
        FT_Done_FreeType(ftLib);
        ftLib = NULL;
    }
}

void AppGl::Face::initFtLib()
{
    if (ftLib == NULL) {
        FT_Init_FreeType(&ftLib);
    }
    ++ftLibUsers;
}

#ifdef WIN32
// A wide FILE stream lets FreeType seek in large fonts without copying the full
// font. FreeType calls close on FT_Open_Face failure and on the final FT_Done_Face.
static bool openFont(const std::string& name, FT_Face* face)
{
    std::wstring path;
    if (!ExPath::toWin32(name, path))
        return false;
    FILE* file = _wfopen(path.c_str(), L"rb");
    if (!file)
        return false;
    const auto size = _fseeki64(file, 0, SEEK_END) == 0 ? _ftelli64(file) : -1;
    if (size <= 0 || size > ULONG_MAX) {
        fclose(file);
        return false;
    }
    auto* stream = new (std::nothrow) FT_StreamRec{};
    if (!stream) {
        fclose(file);
        return false;
    }
    stream->size = static_cast<unsigned long>(size);
    stream->descriptor.pointer = file;
    stream->read = [](FT_Stream s, unsigned long offset, unsigned char* buf, unsigned long count) {
        FILE* fp = static_cast<FILE*>(s->descriptor.pointer);
        if (_fseeki64(fp, offset, SEEK_SET) != 0)
            return count == 0 ? 1UL : 0UL;
        return count ? static_cast<unsigned long>(fread(buf, 1, count, fp)) : 0UL;
    };
    stream->close = [](FT_Stream s) {
        fclose(static_cast<FILE*>(s->descriptor.pointer));
        delete s;
    };
    FT_Open_Args args{};
    args.flags = FT_OPEN_STREAM;
    args.stream = stream;
    return FT_Open_Face(ftLib, &args, 0, face) == FT_Err_Ok;
}
#endif

bool AppGl::Face::load(const char* path, const char* name)
{
    if (!ftLib || !path || !name)
        return false;
    const std::string file = ExPath::join(path, name);
    FT_Face face = nullptr;
#ifdef WIN32
    const bool opened = openFont(file, &face);
#else
    const bool opened = FT_New_Face(ftLib, file.c_str(), 0, &face) == FT_Err_Ok;
#endif
    if (!opened) {
        dprint1("%s(%s) cannot open font\n", _func_, file.c_str());
        return false;
    }
    cairo_font_face_t* font = cairo_ft_font_face_create_for_ft_face(face, FT_LOAD_DEFAULT | FT_LOAD_NO_BITMAP);
    if (!font || cairo_font_face_status(font) != CAIRO_STATUS_SUCCESS) {
        dprint1("%s(%s) cairo_ft_font_face_create_for_ft_face fail\n", _func_, file.c_str());
        if (font) cairo_font_face_destroy(font);
        FT_Done_Face(face);
        return false;
    }
    ftFace = face;
    crf = font;
    return true;
}

void AppGl::Face::destroy()
{
    exassert(ftLib != NULL);

    if (crf != NULL) {
        cairo_font_face_destroy(crf);
        crf = NULL;
    }
    if (ftFace != NULL) {
        FT_Done_Face(ftFace);
        ftFace = NULL;
    }
}

// AppGl
//
AppGl::~AppGl() noexcept
{
    cairo_surface_flush(cairo_get_target(context));
    for (auto* path : paths) if (path) cairo_path_destroy(path);
    cairo_destroy(context);
    ExglSurface::markDirty(target);
}

AppGl::AppGl(ExImage* image, int ox, int oy, const ExRegion* const damage) noexcept
    : target(image), context(cairo_create(surface(*image).get()))
{
    cairo_surface_mark_dirty(cairo_get_target(context));
    cairo_translate(context, -double(ox), -double(oy));
    cairo_new_path(context);
    if (damage) {
        set_region(damage);
        cairo_clip(context);
    }
}

bool AppGl::saveDraw() noexcept
{
    if (depth == ExglCtx::SaveCapacity || cairo_status(context) != CAIRO_STATUS_SUCCESS) {
        AppGlStorage::fail(canvas);
        return false;
    }
    // Cairo's graphics state excludes the current path.
    const bool hasPoint = cairo_has_current_point(context) != 0;
    auto* const path = (depth || hasPoint) ? cairo_copy_path(context) : nullptr;
    if (path && path->status != CAIRO_STATUS_SUCCESS) {
        cairo_path_destroy(path);
        AppGlStorage::fail(canvas);
        return false;
    }
    cairo_surface_mark_dirty(cairo_get_target(context));
    cairo_save(context);
    if (cairo_status(context) != CAIRO_STATUS_SUCCESS) {
        if (path) cairo_path_destroy(path);
        AppGlStorage::fail(canvas);
        return false;
    }
    if (hasPoint) currentPoints |= uint16(1U << depth);
    paths[depth++] = path;
    AppGlStorage::setDepth(canvas, depth);
    cairo_new_path(context);
    return true;
}

void AppGl::clip(const ExRegion* region) noexcept
{
    if (depth > 1) cairo_reset_clip(context);
    if (canvas) cairo_translate(context, -double(canvas->origin.x), -double(canvas->origin.y));
    if (region) {
        set_region(region);
        cairo_clip(context);
    }
}

void AppGl::restoreDraw() noexcept
{
    if (!depth) {
        AppGlStorage::fail(canvas);
        return;
    }
    cairo_new_path(context);
    cairo_restore(context);
    auto*& path = paths[--depth];
    if (path) {
        cairo_append_path(context, path);
        if (!(currentPoints & (1U << depth))) cairo_new_sub_path(context);
        currentPoints &= uint16(~(1U << depth));
        cairo_path_destroy(path);
        path = nullptr;
    }
    cairo_surface_flush(cairo_get_target(context));
    ExglSurface::markDirty(target);
    AppGlStorage::setDepth(canvas, depth);
    if (cairo_status(context) != CAIRO_STATUS_SUCCESS) AppGlStorage::fail(canvas);
}

void AppGl::set_region(const ExRegion* srcrgn)
{
    cairo_t* cr = context;
    for (int32 i = 0; i < srcrgn->n_boxes; i++) {
        cairo_rectangle(cr,
                        (float64)srcrgn->boxes[i].u.ul.x,
                        (float64)srcrgn->boxes[i].u.ul.y,
                        double(srcrgn->boxes[i].r) - srcrgn->boxes[i].l,
                        double(srcrgn->boxes[i].b) - srcrgn->boxes[i].t);
    }
}

void AppGl::fill_rect_rgba(const Rect& r, const Color& c)
{
    cairo_t* cr = context;
    cairo_set_source_rgba(cr, c.r, c.g, c.b, c.a);
    cairo_rectangle(cr, r.x, r.y, r.w, r.h);
    cairo_fill(cr);
}

void AppGl::fill_rect_rgba(float64 x, float64 y, float64 w, float64 h, const Color& c)
{
    cairo_t* cr = context;
    cairo_set_source_rgba(cr, c.r, c.g, c.b, c.a);
    cairo_rectangle(cr, x, y, w, h);
    cairo_fill(cr);
}

ExglTextMetrics AppGl::textMetrics(const char* text) const
{
    cairo_text_extents_t te{};
    cairo_text_extents(context, text, &te);
    cairo_font_extents_t fe{};
    cairo_font_extents(context, &fe);
    return ExglTextMetrics::from(fe, te);
}

void exDrawText(AppGl& gl, const char* text, const ExglColor& color, const ExglRect& box, uint32 flags)
{
    exDrawText(gl, text, color, ExglText::align(gl.textMetrics(text), box, flags));
}

void exDrawText(AppGl& gl, const char* text, const ExglColor& color, const ExglPoint& point)
{
    gl.set_source_rgb(color.r, color.g, color.b);
    gl.move_to(point.x, point.y);
    cairo_show_text(gl.gc(), text);
}

void AppGl::set_font(cairo_font_face_t* font, float64 size)
{
    cairo_t* cr = context;
    cairo_set_font_face(cr, font);
    cairo_set_font_size(cr, size);
}
