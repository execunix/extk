/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "appgl.h"
#include "extools.h"
#include "exiconv.h"
#include <ft2build.h>
#include <cairo-ft.h>
#include FT_FREETYPE_H
#include <cstddef>
#include <cerrno>

AppGl::ImageSurface AppGl::surface(const ExImage& image) noexcept
{
    return ImageSurface(cairo_image_surface_create_for_data(image.bits, CAIRO_FORMAT_ARGB32,
                        image.width, image.height, image.bpl), cairo_surface_destroy);
}

cairo_status_t AppGl::writePng(cairo_surface_t* surface, const char* filename)
{
#ifdef WIN32
    std::wstring path;
    if (!filename || !exWin32Path(filename, path))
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
    if (!filename || !exWin32Path(filename, path))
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
    if (!exWin32Path(name, path))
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
    cairo_destroy(context);
    exgl_surface_mark_dirty(canvas->gc.crs);
}

AppGl::AppGl(const ExCanvas* const canvas, const ExRegion* const damage) noexcept
    : canvas(canvas), context(cairo_create(surface(canvas->gc).get())), damage(damage)
{
    cairo_surface_mark_dirty(cairo_get_target(context));
    cairo_translate(context, -double(canvas->origin.x), -double(canvas->origin.y));
    cairo_new_path(context);
    if (damage) {
        set_region(damage);
        cairo_clip(context);
    }
}

void AppGl::set_region(const ExRegion* srcrgn)
{
    cairo_t* cr = context;
    for (int32 i = 0; i < srcrgn->n_boxes; i++) {
        cairo_rectangle(cr,
                        (float64)srcrgn->boxes[i].u.ul.x,
                        (float64)srcrgn->boxes[i].u.ul.y,
                        (float64)srcrgn->boxes[i].width(),
                        (float64)srcrgn->boxes[i].height());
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

void // static
AppGl::text_extent(cairo_t* cr, cairo_font_face_t* crf, float64 size,
                     const char* utf8, cairo_text_extents_t* te)
{
    cairo_set_font_face(cr, crf);
    cairo_set_font_size(cr, size);
    cairo_text_extents(cr, utf8, te);
}

AppGl::Point // static
AppGl::text_align(const cairo_font_extents_t& fe, const cairo_text_extents_t& te, const Rect& r, uint32 align)
{
    Point p;
    switch (align & 0x3) {
        case Center: p.x = r.x + (r.w - te.width) / 2.; break;
        case Right: p.x = r.x + r.w - te.width; break;
        default: p.x = r.x;
    }
    switch (align & (0x3 << 2)) {
        case VCenter: p.y = r.y + (r.h + fe.height) / 2.; break;
        case Bottom: p.y = r.y + r.h; break;
        default: p.y = r.y + fe.height;
    }
    p.x -= te.x_bearing;
    p.y -= fe.descent;
    return p;
}

AppGl::Point
AppGl::text_align(const char* utf8, const Rect& r, uint32 align)
{
    cairo_t* cr = context;
    cairo_text_extents_t te;
    cairo_text_extents(cr, utf8, reinterpret_cast<cairo_text_extents_t*>(&te));
    cairo_font_extents_t fe;
    cairo_font_extents(cr, &fe);
    return text_align(fe, te, r, align);
}

void AppGl::show_text(const char* utf8, const Color& c, const Rect& r, uint32 align)
{
    cairo_t* cr = context;
    AppGl::Point p(text_align(utf8, r, align));
    cairo_set_source_rgb(cr, c.r, c.g, c.b);
    cairo_move_to(cr, p.x, p.y);
    cairo_show_text(cr, utf8);
}

void AppGl::show_text(const char* utf8, const Color& c, const Point& p)
{
    cairo_t* cr = context;
    cairo_set_source_rgb(cr, c.r, c.g, c.b);
    cairo_move_to(cr, p.x, p.y);
    cairo_show_text(cr, utf8);
}

void AppGl::show_text(const char* utf8, float64 r, float64 g, float64 b, float64 x, float64 y)
{
    cairo_t* cr = context;
    cairo_set_source_rgb(cr, r, g, b);
    cairo_move_to(cr, x, y);
    cairo_show_text(cr, utf8);
}

void AppGl::set_font(cairo_font_face_t* font, float64 size)
{
    cairo_t* cr = context;
    cairo_set_font_face(cr, font);
    cairo_set_font_size(cr, size);
    cairo_font_extents_t fe;
    cairo_font_extents(cr, &fe);
    canvas->fe = {fe.ascent, fe.descent, fe.height, fe.max_x_advance, fe.max_y_advance};
}
