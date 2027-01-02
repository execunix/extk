/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#if CONF_CAIRO
#include "../../appcommon/appgl.h"
#endif
#include <eximage.h>
#include <exgl.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <explat.h>
#include <filesystem>
#include <initializer_list>
#include <thread>
#include <vector>
#include <jpeglib.h>
#include <png.h>

#ifdef NDEBUG
#error Image tests require assertions
#endif

// Run in a temporary directory. The argument points to appdemo/res/img.
static uint32 pixel(const ExImage& image, int x, int y)
{
    return reinterpret_cast<const uint32*>(image.bits + y * image.bpl)[x];
}

// Every query and decode must restore the caller's file position, even on failure.
template<class Check>
static void checkFile(const char* path, Check check)
{
#ifdef WIN32
    std::wstring wide;
    assert(ExPath::toWin32(path, wide));
    const ExIoFd file = CreateFileW(wide.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(file != INVALID_HANDLE_VALUE);
    assert(SetFilePointer(file, 1, nullptr, FILE_BEGIN) == 1);
    auto position = [file] { return SetFilePointer(file, 0, nullptr, FILE_CURRENT); };
#else
    const ExIoFd file = open(path, O_RDONLY);
    assert(file >= 0 && lseek(file, 1, SEEK_SET) == 1);
    auto position = [file] { return lseek(file, 0, SEEK_CUR); };
#endif
    check([&](ExImage& image, uint32 format, bool query = false) {
        const bool ok = image.loadFd(file, format, query);
        assert(position() == 1);
        return ok;
    });
#ifdef WIN32
    assert(CloseHandle(file));
#else
    assert(close(file) == 0);
#endif
}

static void load(ExImage& image, const char* path, int w, int h, uint32 format)
{
    assert(image.load(path, true));
    assert(!image.bits && (image.flags & Ex_ImageQuery) && image.width == w && image.height == h);
    assert(image.format == format && image.bpp == 32 && image.bpl == w * 4);
    assert(image.load(path));
    assert(image.bits && !(image.flags & Ex_ImageQuery) && image.width == w && image.height == h);
    checkFile(path, [&](const auto& read) {
        ExImage borrowed;
        borrowed.chroma = image.chroma;
        assert(read(borrowed, format, true));
        assert(!borrowed.bits && (borrowed.flags & Ex_ImageQuery) && borrowed.width == w && borrowed.height == h);
        assert(borrowed.format == format && borrowed.bpp == 32 && borrowed.bpl == w * 4);
        assert(read(borrowed, format));
        assert(borrowed.bits && !(borrowed.flags & Ex_ImageQuery) && borrowed.format == format);
        assert(borrowed.getBitsSize() == image.getBitsSize());
        assert(std::memcmp(image.bits, borrowed.bits, image.getBitsSize()) == 0);
        const uint32 wrong = format == Ex_IMM_BMP ? Ex_IMM_JPG : Ex_IMM_BMP;
        assert(!read(borrowed, wrong));
        assert(!borrowed.bits && !borrowed.flags && !borrowed.width && !borrowed.height);
        if (format != Ex_IMM_GIF) assert(!read(borrowed, Ex_IMM_GIF));
        if (format != Ex_IMM_TIFF) assert(!read(borrowed, Ex_IMM_TIFF));
    });
    assert(image.format == format && image.bpp == 32 && image.bpl == w * 4);
    assert(ExglSurface::status(&image) == ExglStatus::Ok);
}

static void reject(ExImage& image, const char* path, bool query = false)
{
    assert(!image.load(path, query));
    assert(!image.bits && !(image.flags & Ex_ImageQuery) && !image.width && !image.height && !image.bpl);
}

// A broken pixel stream can still have a valid metadata query.
static void rejectFile(ExImage& image, const char* path, uint32 format, int w = 0, int h = 0)
{
    const auto metadata = [&] {
        assert(!image.bits && image.width == w && image.height == h);
        assert(bool(image.flags & Ex_ImageQuery) == (w != 0));
        assert(image.bpl == w * 4);
        if (w) assert(image.format == format && image.bpp == 32);
    };
    assert(image.load(path, true) == (w != 0));
    metadata();
    reject(image, path);
    checkFile(path, [&](const auto& read) {
        assert(read(image, format, true) == (w != 0));
        metadata();
        assert(!read(image, format));
        assert(!image.bits && !(image.flags & Ex_ImageQuery) && !image.width && !image.height && !image.bpl);
    });
}

using Bytes = std::vector<uint8>;

static void writeBytes(const char* path, std::initializer_list<Bytes> parts)
{
    FILE* out = fopen(path, "wb");
    assert(out);
    for (const auto& part : parts)
        assert(fwrite(part.data(), 1, part.size(), out) == part.size());
    assert(fclose(out) == 0);
}

#if CONF_CAIRO
static void comparePng(const ExImage& image, const char* path)
{
    auto* ref = AppGl::readPng(path);
    assert(cairo_surface_status(ref) == CAIRO_STATUS_SUCCESS);
    assert(cairo_image_surface_get_width(ref) == image.width);
    assert(cairo_image_surface_get_height(ref) == image.height);
    const uint32 alpha = cairo_image_surface_get_format(ref) == CAIRO_FORMAT_RGB24 ? 0xff000000U : 0U;
    cairo_surface_flush(ref);
    const auto* data = cairo_image_surface_get_data(ref);
    const int stride = cairo_image_surface_get_stride(ref);
    for (int y = 0; y < image.height; ++y) {
        const auto* row = reinterpret_cast<const uint32*>(data + y * stride);
        for (int x = 0; x < image.width; ++x)
            assert(pixel(image, x, y) == (row[x] | alpha));
    }
    cairo_surface_destroy(ref);
}
#endif

static void writeBmp(int height, int depth, const uint8* rows, size_t size)
{
    const uint32 palette[] = { 0xff0000, 0x0000ff };
    BITMAPINFOHEADER info {};
    info.biSize = sizeof(info);
    info.biWidth = 3;
    info.biHeight = height;
    info.biPlanes = 1;
    info.biBitCount = depth;
    info.biClrUsed = depth == 8 ? 2 : 0;
    BITMAPFILEHEADER header {};
    header.bfType = 0x4d42;
    header.bfOffBits = sizeof(header) + sizeof(info) + info.biClrUsed * 4;
    header.bfSize = header.bfOffBits + size;
    FILE* out = fopen("test.bmp", "wb");
    assert(out);
    assert(fwrite(&header, sizeof(header), 1, out) == 1);
    assert(fwrite(&info, sizeof(info), 1, out) == 1);
    assert(fwrite(palette, 4, info.biClrUsed, out) == info.biClrUsed);
    assert(fwrite(rows, 1, size, out) == size);
    assert(fclose(out) == 0);
}

static void testBmp()
{
    ExImage image;
    const uint8 rgb[] = {
        0,0,255, 0,255,0, 255,0,0, 0,0,0,
        255,0,0, 0,255,0, 0,0,255, 0,0,0
    };
    for (const int h : { -2, 2 }) {
        writeBmp(h, 24, rgb, sizeof(rgb));
        load(image, "test.bmp", 3, 2, Ex_IMM_BMP);
        const int red = h < 0 ? 0 : 1;
        assert(pixel(image, 0, red) == 0xffff0000 && pixel(image, 2, red) == 0xff0000ff);
        assert(pixel(image, 0, 1 - red) == 0xff0000ff && pixel(image, 1, 1 - red) == 0xff00ff00);
    }
    image.clear();
    image.chroma = 0xff0000;
    load(image, "test.bmp", 3, 2, Ex_IMM_BMP);
    assert(pixel(image, 0, 1) == 0);
    const uint8 indexed[] = { 0,1,0,0 };
    writeBmp(1, 8, indexed, sizeof(indexed));
    load(image, "test.bmp", 3, 1, Ex_IMM_BMP);
    assert(pixel(image, 1, 0) == 0xff0000ff && pixel(image, 2, 0) == 0xffff0000);
    const uint8 rgb555[] = { 0,124, 224,3, 31,0, 0,0 };
    writeBmp(1, 16, rgb555, sizeof(rgb555));
    load(image, "test.bmp", 3, 1, Ex_IMM_BMP);
    assert(pixel(image, 0, 0) == 0xfff80000 && pixel(image, 2, 0) == 0xff0000f8);
    const uint8 bgrx[] = { 3,2,1,0, 6,5,4,0, 9,8,7,0 };
    writeBmp(1, 32, bgrx, sizeof(bgrx));
    load(image, "test.bmp", 3, 1, Ex_IMM_BMP);
    assert(pixel(image, 2, 0) == 0xff070809);
    writeBmp(2, 24, rgb, sizeof(rgb) - 1);
    assert(image.load("test.bmp", true));
    reject(image, "test.bmp");
    writeBmp(1, 12, rgb, sizeof(rgb));
    reject(image, "test.bmp", true);
    reject(image, "test.bmp");
}

static void testGif()
{
    constexpr const char* path = "test.GiF";
    const auto write = [&](std::initializer_list<Bytes> parts) { writeBytes(path, parts); };
    ExImage image;
    const auto bad = [&](std::initializer_list<Bytes> parts, bool queryable = false) {
        write(parts);
        rejectFile(image, path, Ex_IMM_GIF, queryable ? 2 : 0, queryable ? 1 : 0);
    };
    const Bytes screen = { 'G','I','F','8','7','a', 2,0, 1,0, 0x80,1,0 };
    const Bytes redBlue = { 255,0,0, 0,0,255 };
    const Bytes frame = { 0x2c, 0,0, 0,0, 2,0, 1,0, 0 };
    const Bytes data = { 2, 2,0x44,0x0a, 0 }; // clear, 0, 1, end
#ifdef EX_NO_GIF
    bad({screen, redBlue, frame, data, {0x3b}});
#else
    write({screen, redBlue, frame, data, {0x3b}});
    load(image, path, 2, 1, Ex_IMM_GIF);
    assert(pixel(image, 0, 0) == 0xffff0000U && pixel(image, 1, 0) == 0xff0000ffU);

    // The local table overrides the global colors inside the image only.
    const Bytes canvas = { 'G','I','F','8','9','a', 5,0, 4,0, 0x80,1,0 };
    const Bytes offset = { 0x2c, 2,0, 1,0, 2,0, 1,0, 0x80 };
    const Bytes greenYellow = { 0,255,0, 255,255,0 };
    const Bytes control = { 0x21,0xf9,4, 1,0,0,1, 0 }; // index 1 is transparent
    const Bytes comment = { 0x21,0xfe, 2,'x','y', 1,'z', 0 };
    const auto partial = [&](uint32 background, uint32 second) {
        load(image, path, 5, 4, Ex_IMM_GIF);
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 5; ++x) {
                const uint32 color = y == 1 && x == 2 ? 0xff00ff00U : y == 1 && x == 3 ? second : background;
                assert(pixel(image, x, y) == color);
            }
    };
    write({canvas, redBlue, offset, greenYellow, data, {0x3b}});
    partial(0xff0000ffU, 0xffffff00U);
    write({canvas, redBlue, control, comment, offset, greenYellow, data, {0x3b}});
    partial(0, 0);
    auto localOnly = canvas;
    localOnly[10] = 0;
    write({localOnly, offset, greenYellow, data, {0x3b}});
    partial(0, 0xffffff00U);

    // Plain Text consumes the preceding graphics control, unlike a comment.
    const Bytes plainText = { 0x21,1,12, 0,0, 0,0, 1,0, 1,0, 1,1,0,1, 1,'A',0 };
    write({canvas, redBlue, control, plainText, offset, greenYellow, data, {0x3b}});
    partial(0xff0000ffU, 0xffffff00U);

    // Stop at the first image data terminator, even if the next image is truncated.
    const Bytes loop = { 0x21,0xff,11, 'N','E','T','S','C','A','P','E','2','.','0', 3,1,0,0,0 };
    write({canvas, redBlue, loop, offset, greenYellow, data, frame, data, {0x3b}});
    partial(0xff0000ffU, 0xffffff00U);
    write({canvas, redBlue, offset, greenYellow, data, {0x2c}});
    partial(0xff0000ffU, 0xffffff00U);

    // All four interlace passes: row indices 0,8,4,2,6,1,3,5,7 in five-bit codes.
    Bytes palette(16 * 3);
    for (uint8 i = 0; i < 16; ++i) palette[i * 3] = i;
    write({{'G','I','F','8','7','a', 1,0, 9,0, 0x83,0,0}, palette,
           {0x2c, 0,0, 0,0, 1,0, 9,0, 0x40}, {4, 7,0x10,0x20,0x22,0x4c,0x18,0xe5,0x44, 0,0x3b}});
    load(image, path, 1, 9, Ex_IMM_GIF);
    for (uint32 y = 0; y < 9; ++y) assert(pixel(image, 0, y) == (0xff000000U | (y << 16)));

    // LZW codes 4,0,1,6,8,4,1,5 cross a sub-block boundary, grow from
    // three to four bits, refer to the next dictionary entry and reset.
    write({{'G','I','F','8','9','a', 8,0, 1,0, 0x80,0,0}, redBlue,
           {0x2c, 0,0, 0,0, 8,0, 1,0, 0}, {2, 1,0x44, 3,0x8c,0x94,0x02, 0,0x3b}});
    load(image, path, 8, 1, Ex_IMM_GIF);
    for (int x = 0; x < 8; ++x) assert(pixel(image, x, 0) == (x & 1 ? 0xff0000ffU : 0xffff0000U));

    // Clear and 4091 zero literals fill all 12 bits (45052 bits in the stream).
    // Read entry 4095 before clearing, then emit blue and end at three bits.
    Bytes saturated = { 2 };
    for (int i = 0; i < 22; ++i) {
        saturated.push_back(255);
        saturated.insert(saturated.end(), 255, 0);
    }
    saturated[2] = 4;
    saturated.push_back(26);
    saturated.insert(saturated.end(), 21, 0);
    saturated.insert(saturated.end(), {0xf0,0xff,0x04,0x90,0x02,0});
    write({{'G','I','F','8','9','a', 0xfe,15, 1,0, 0x80,0,0}, redBlue,
           {0x2c, 0,0, 0,0, 0xfe,15, 1,0, 0}, saturated, {0x3b}});
    load(image, path, 4094, 1, Ex_IMM_GIF);
    for (int x = 0; x < 4093; ++x) assert(pixel(image, x, 0) == 0xffff0000U);
    assert(pixel(image, 4093, 0) == 0xff0000ffU);

    // Cross a buffered read while skipping an extension. The maximum
    // palette uses nine-bit codes for clear, index 0, index 255 and end.
    Bytes longComment = { 0x21,0xfe };
    for (int i = 0; i < 16; ++i) {
        longComment.push_back(255);
        longComment.insert(longComment.end(), 255, 'x');
    }
    longComment.push_back(0);
    Bytes full(256 * 3);
    full.front() = full.back() = 255;
    write({{'G','I','F','8','9','a', 2,0, 1,0, 0xf7,0,0}, full, longComment, frame,
           {8, 5,0x00,0x01,0xfc,0x0b,0x08, 0,0x3b}});
    load(image, path, 2, 1, Ex_IMM_GIF);
    assert(pixel(image, 0, 0) == 0xffff0000U && pixel(image, 1, 0) == 0xff0000ffU);

    auto invalid = screen;
    invalid[4] = '8';
    bad({invalid, redBlue, frame, data});
    invalid = screen;
    invalid[6] = 0;
    bad({invalid, redBlue, frame, data});
    invalid = screen;
    invalid[7] = invalid[9] = 0x10; // over 64 MiB of decoded pixels
    bad({invalid, redBlue, frame, data});
    invalid = control;
    invalid[6] = 2; // transparent index outside the active table
    bad({canvas, redBlue, invalid, offset, greenYellow, data});
    invalid = frame;
    invalid[5] = 0;
    bad({screen, redBlue, invalid, data});
    bad({screen, {255,0,0}});
    bad({screen, redBlue, {0x3b}});
    bad({screen, redBlue, {0x2c,0,0}});
    bad({screen, redBlue, {0x21,0xf9,4,1,0}});
    bad({canvas, redBlue, offset, {0,255,0}});
    bad({localOnly, frame, data});
    bad({screen, redBlue, offset, greenYellow, data});
    bad({screen, redBlue, frame});
    for (uint8 minimum : {1, 9}) bad({screen, redBlue, frame, {minimum}, data});

    // A query stops just after the LZW minimum code size. Pixel errors
    // must still fail a full decode and leave the image empty.
    bad({screen, redBlue, frame, {2}}, true);
    bad({screen, redBlue, frame, {2, 2,0x44}}, true);          // truncated block
    bad({screen, redBlue, frame, {2, 2,0x44,0x01, 0}}, true); // too few pixels
    bad({screen, redBlue, frame, {2, 2,0x44,0x52, 0}}, true); // too many pixels
    bad({screen, redBlue, frame, {2, 2,0x54,0x0a, 0}}, true); // invalid palette index
    bad({screen, redBlue, frame, {2, 2,0x7c,0x0a, 0}}, true); // invalid dictionary code
    bad({screen, redBlue, frame, {2, 2,0x44,0x08, 0}}, true); // missing end code
    bad({screen, redBlue, frame, {2, 2,0x44,0x0a}}, true);    // missing block terminator
#endif
}

// Build a Classic TIFF with the strip bytes before the directory. The returned
// offset is the link to the next page, initially zero.
struct TiffFixture {
    bool big = false;
    uint32 width = 2, height = 2, rows = 2;
    uint32 bits = 8, samples = 3, photo = 2, alpha = 0;
    uint32 compression = 1, orientation = 1, planar = 1, predictor = 1;
    std::vector<uint32> palette;

    size_t append(Bytes& file, const std::vector<Bytes>& strips, size_t link = 4) const
    {
        const auto put = [&](size_t at, uint32 value, size_t bytes) {
            for (size_t i = 0; i < bytes; ++i) {
                file[at + (big ? bytes - 1 - i : i)] = static_cast<uint8>(value);
                value >>= 8;
            }
        };
        if (file.empty()) {
            file.resize(8);
            file[0] = file[1] = big ? 'M' : 'I';
            put(2, 42, 2);
        }
        std::vector<uint32> offsets, sizes;
        for (const auto& strip : strips) {
            offsets.push_back(static_cast<uint32>(file.size()));
            sizes.push_back(static_cast<uint32>(strip.size()));
            file.insert(file.end(), strip.begin(), strip.end());
        }
        if (file.size() & 1) file.push_back(0);
        struct Tag {
            uint32 id, type;
            std::vector<uint32> values;
        };
        std::vector<Tag> tags = {
            {256,4,{width}}, {257,4,{height}}, {258,3,std::vector<uint32>(samples, bits)},
            {259,3,{compression}}, {262,3,{photo}}, {273,4,offsets}, {274,3,{orientation}},
            {277,3,{samples}}, {278,4,{rows}}, {279,4,sizes}, {284,3,{planar}}
        };
        if (predictor != 1) tags.push_back({317,3,{predictor}});
        if (!palette.empty()) tags.push_back({320,3,palette});
        if (alpha) tags.push_back({338,3,{alpha}});
        size_t at = file.size();
        put(link, static_cast<uint32>(at), 4);
        const size_t next = at + 2 + 12 * tags.size();
        file.resize(next + 4);
        put(at, static_cast<uint32>(tags.size()), 2);
        at += 2;
        for (const auto& tag : tags) {
            put(at, tag.id, 2);
            put(at + 2, tag.type, 2);
            put(at + 4, static_cast<uint32>(tag.values.size()), 4);
            const size_t unit = tag.type == 3 ? 2 : 4;
            size_t data = at + 8;
            if (unit * tag.values.size() > 4) {
                data = file.size();
                put(at + 8, static_cast<uint32>(data), 4);
                file.resize(data + unit * tag.values.size());
            }
            for (const uint32 value : tag.values) {
                put(data, value, unit);
                data += unit;
            }
            at += 12;
        }
        return next;
    }
};

static void testTiff()
{
    ExImage image;
    TiffFixture page;
    const Bytes top = { 255,0,0, 0,255,0 };
    const Bytes bottom = { 0,0,255, 255,255,255 };
    constexpr const char* path = "test.TiF";
#ifndef EX_NO_TIFF
    const auto checkRgb = [&] {
        const uint32 rgb[] = { 0xffff0000U, 0xff00ff00U, 0xff0000ffU, 0xffffffffU };
        const int flip[] = { 0, 1, 3, 2 };
        for (int i = 0; i < 4; ++i)
            assert(pixel(image, i % 2, i / 2) == rgb[i ^ flip[page.orientation - 1]]);
    };
#endif
    page.rows = 1;
    for (const bool big : { false, true }) {
        page.big = big;
        const char* const name = big ? "test.tIFf" : path;
        for (page.orientation = 1; page.orientation <= 4; ++page.orientation) {
            Bytes file;
            const size_t next = page.append(file, {top, bottom});
            TiffFixture second;
            second.big = big;
            second.width = second.height = 1;
            second.append(file, {{0,0,0}}, next);
            writeBytes(name, {file});
#ifdef EX_NO_TIFF
            rejectFile(image, name, Ex_IMM_TIFF);
#else
            load(image, name, 2, 2, Ex_IMM_TIFF);
            checkRgb();
#endif
        }
    }
#ifndef EX_NO_TIFF
    const auto write = [&](const std::vector<Bytes>& strips) {
        Bytes file;
        page.append(file, strips);
        writeBytes(path, {file});
    };
    const auto decode = [&](const std::vector<Bytes>& strips) {
        write(strips);
        load(image, path, page.width, page.height, Ex_IMM_TIFF);
    };
    const auto bad = [&](const std::vector<Bytes>& strips, bool queryable = false) {
        write(strips);
        rejectFile(image, path, Ex_IMM_TIFF, queryable ? page.width : 0, queryable ? page.height : 0);
    };

    // Three packed samples per row. Padding must not carry into the next row.
    const Bytes packed[] = { {0x60,0x80}, {0x3c,0xc4}, {0x0f,0xf0,0xf0,0x50}, {0,255,255,255,0,85} };
    for (int i = 0; i < 4; ++i) {
        page = {};
        page.width = 3;
        page.samples = 1;
        page.bits = 1U << i;
        const uint32 gray[] = { 0,255,255,255,0, i ? 85U : 0U };
        for (page.photo = 0; page.photo <= 1; ++page.photo) {
            decode({packed[i]});
            for (int j = 0; j < 6; ++j) {
                const uint32 g = page.photo ? gray[j] : 255 - gray[j];
                assert(pixel(image, j % 3, j / 3) == ExARGB(255, g, g, g));
            }
        }
        page.photo = 3;
        page.big = true;
        const uint32 levels = 1U << page.bits;
        page.palette.resize(3 * levels);
        page.palette[0] = 65535;
        if (i) page.palette[levels + (levels - 1) / 3] = 0x8000;
        page.palette.back() = 65535;
        decode({packed[i]});
        for (int j = 0; j < 6; ++j) {
            const uint32 color = gray[j] == 0 ? 0xffff0000U : gray[j] == 255 ? 0xff0000ffU : 0xff008000U;
            assert(pixel(image, j % 3, j / 3) == color);
        }
        page.palette.pop_back();
        bad({packed[i]});
    }

    // Associated and unassociated alpha produce the same premultiplied ARGB.
    page = {};
    page.height = 1;
    page.samples = 4;
    for (page.alpha = 1; page.alpha <= 2; ++page.alpha) {
        decode({page.alpha == 1 ? Bytes{100,50,25,128, 0,0,0,0} : Bytes{200,100,50,128, 1,2,3,0}});
        assert(pixel(image, 0, 0) == 0x80643219U && pixel(image, 1, 0) == 0);
    }
    page.alpha = 0;
    bad({{100,50,25,128, 0,0,0,0}});

    // PackBits no-op, literal and repeat runs. LZW predictor 2 restarts each
    // row and adds differences to the preceding pixel's matching RGB channel.
    page = {};
    page.compression = 32773;
    decode({{128, 0,255, 254,0, 1,255,0, 255,0, 253,255}});
    checkRgb();
    bad({{255}}, true);
    bad({{245,0}}, true); // a repeat run may not span rows
    page.predictor = 2;
    bad({{251,0, 251,0}});
    page.compression = 5;
    decode({{0x80,0x3f,0xc0,0x00,0x00,0x0b,0xfc,0x00,0x00,0x00,0x3f,0xdf,0xef,0xf0,0x04,0x04}});
    checkRgb();

    // MSB-first codes 256,0,255,258,260,257 use the next dictionary entry.
    // Each strip starts with a fresh dictionary.
    page = {};
    page.width = 7;
    page.rows = page.samples = page.photo = 1;
    page.compression = 5;
    const Bytes alternating = { 0x80,0x00,0x1f,0xf0,0x28,0x24,0x04 };
    decode({alternating, {0x80,0x3f,0xc0,0x10,0x28,0x24,0x04}});
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 7; ++x)
            assert(pixel(image, x, y) == ((x + y) & 1 ? 0xffffffffU : 0xff000000U));
    bad({alternating, {0,0}}, true); // no clear code
    bad({alternating, {0x80,0x40,0xa0,0x20}}, true); // invalid dictionary entry
    bad({alternating, {0x80,0x00,0x1f,0xf0,0x28,0x20}}, true); // missing end code
    page.width = 1;
    page.height = page.rows = 7;
    decode({alternating}); // dictionary strings split across rows
    for (int y = 0; y < 7; ++y)
        assert(pixel(image, 0, y) == (y & 1 ? 0xffffffffU : 0xff000000U));
    page.height = 6;
    bad({alternating}, true); // one pixel still pending at the end of the strip

    // TIFF changes width one entry earlier than GIF. After clear, emit
    // 254, 512 and 1024 zeros at 9, 10 and 11 bits, then 255 and end at 12.
    page.width = 1791;
    page.height = 1;
    Bytes growing(2335);
    growing.front() = 0x80;
    growing.insert(growing.end(), {0x1f,0xe2,0x02});
    decode({growing});
    for (int x = 0; x < 1790; ++x) assert(pixel(image, x, 0) == 0xff000000U);
    assert(pixel(image, 1790, 0) == 0xffffffffU);
    page.bits = 4;
    page.predictor = 2;
    bad({growing});

    // Cross the 4 KiB read window and the 128-strip batch boundary. The last
    // strip has only one row, and a query must validate it too.
    page = {};
    page.width = 17;
    page.height = 257;
    page.samples = page.photo = 1;
    std::vector<Bytes> strips;
    for (int i = 0; i < 129; ++i) strips.emplace_back(i == 128 ? 17 : 34, static_cast<uint8>(i));
    decode(strips);
    for (int y = 0; y < 257; ++y)
        assert(pixel(image, 16, y) == ExARGB(255, y / 2, y / 2, y / 2));
    strips.back().pop_back();
    bad(strips);

    page = {};
    page.rows = 1;
    bad({top}); // missing strip
    bad({top, {0}}); // short uncompressed strip
    page.planar = 2;
    bad({top, bottom});
    page.planar = 1;
    page.orientation = 5;
    bad({top, bottom});
    page.orientation = 1;
    for (const uint32 compression : { 4, 7, 8 }) {
        page.compression = compression;
        bad({top, bottom});
    }
    page.compression = 1;
    Bytes file;
    page.append(file, {top, bottom});
    // The two LONG offset values precede the two LONG strip lengths.
    const size_t firstOffset = file.size() - 4 * 4;
    file[firstOffset] = 0; // the TIFF header cannot serve as pixel data
    writeBytes(path, {file});
    rejectFile(image, path, Ex_IMM_TIFF);
    file[firstOffset] = 8;
    file[2] = 43; // BigTIFF
    writeBytes(path, {file});
    rejectFile(image, path, Ex_IMM_TIFF);
    file[2] = 42;
    file.pop_back(); // truncated strip byte counts
    writeBytes(path, {file});
    rejectFile(image, path, Ex_IMM_TIFF);
#endif
}

static void writePng(int color)
{
    FILE* out = fopen("test.png", "wb");
    assert(out);
    auto* png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    assert(png);
    auto* info = png_create_info_struct(png);
    assert(info);
    png_init_io(png, out);
    png_set_IHDR(png, info, 2, 2, 8, color, PNG_INTERLACE_ADAM7,
                 PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
    png_color palette[] = { { 128,0,0 }, { 0,0,255 } };
    png_byte alpha[] = { 128,0 };
    png_color_16 bg {};
    bg.red = bg.green = bg.blue = 255;
    if (color == PNG_COLOR_TYPE_PALETTE) {
        png_set_PLTE(png, info, palette, 2);
        png_set_tRNS(png, info, alpha, 2, nullptr);
    } else if (color == PNG_COLOR_TYPE_RGBA) {
        png_set_bKGD(png, info, &bg);
    }
    png_set_gAMA(png, info, 0.45455);
    png_write_info(png, info);
    png_byte rgba[] = { 128,0,0,128, 0,0,255,0 };
    png_byte indices[] = { 0,1 };
    png_byte gray[] = { 128,255 };
    png_bytep row = color == PNG_COLOR_TYPE_RGBA ? rgba :
                    color == PNG_COLOR_TYPE_GRAY ? gray : indices;
    png_bytep rows[] = { row, row };
    png_write_image(png, rows);
    png_write_end(png, info);
    png_destroy_write_struct(&png, &info);
    assert(fclose(out) == 0);
}

static void testPng()
{
    ExImage image;
    for (const int color : { PNG_COLOR_TYPE_RGBA, PNG_COLOR_TYPE_PALETTE, PNG_COLOR_TYPE_GRAY }) {
        writePng(color);
        load(image, "test.png", 2, 2, Ex_IMM_PNG);
#if CONF_CAIRO
        comparePng(image, "test.png");
#endif
        for (int y = 0; y < 2; ++y) {
            const bool gray = color == PNG_COLOR_TYPE_GRAY;
            assert(pixel(image, 0, y) == (gray ? 0xff808080U : 0x80400000U));
            assert(pixel(image, 1, y) == (gray ? 0xffffffffU : 0U));
        }
    }
    std::filesystem::resize_file("test.png", std::filesystem::file_size("test.png") - 6);
    reject(image, "test.png");
}

static void writeJpeg(const char* path, bool progressive)
{
    FILE* out = fopen(path, "wb");
    assert(out);
    jpeg_compress_struct info {};
    jpeg_error_mgr error {};
    info.err = jpeg_std_error(&error);
    jpeg_create_compress(&info);
    jpeg_stdio_dest(&info, out);
    info.image_width = 5;
    info.image_height = 3;
    info.input_components = 3;
    info.in_color_space = JCS_RGB;
    jpeg_set_defaults(&info);
    if (progressive)
        jpeg_simple_progression(&info);
    jpeg_start_compress(&info, TRUE);
    // Force skip_input_data to refill the fixed-size JPEG input buffer.
    static const JOCTET comment[9000] {};
    jpeg_write_marker(&info, JPEG_COM, comment, sizeof(comment));
    JSAMPLE data[] = { 255,0,0, 255,0,0, 255,0,0, 255,0,0, 255,0,0 };
    JSAMPROW row = data;
    while (info.next_scanline < info.image_height)
        assert(jpeg_write_scanlines(&info, &row, 1) == 1);
    jpeg_finish_compress(&info);
    jpeg_destroy_compress(&info);
    assert(fclose(out) == 0);
}

static void testJpeg()
{
    writeJpeg("red.jpeg", false);
    writeJpeg("progressive.jpg", true);
    ExImage image;
    reject(image, "progressive.jpg", true);
    reject(image, "progressive.jpg");
    std::filesystem::copy_file("red.jpeg", "short.jpg");
    std::filesystem::resize_file("short.jpg", std::filesystem::file_size("red.jpeg") - 2);
    const auto run = [] {
        ExImage local;
        for (int i = 0; i < 8; ++i) {
            reject(local, "short.jpg");
            load(local, "red.jpeg", 3, 2, Ex_IMM_JPG);
            const uint32 c = pixel(local, 2, 1);
            assert(ExAValue(c) == 255 && ExRValue(c) > 245 && ExBValue(c) < 10);
        }
    };
    std::thread a(run), b(run);
    a.join();
    b.join();
}

static void testSave()
{
    ExImage image, decoded;
    assert(!image.savePng("empty.png") && !image.savePngFd(ExIoFdNone));
    assert(image.init(259, 256, Ex_IMAGE_DIRECT_8888));
    image.width = 256;
    for (unsigned a = 0; a < 256; ++a) {
        for (unsigned x = 0; x < 256; ++x) {
            const unsigned c = std::min(a, x);
            assert(image.setPixel(x, a, ExARGB(a, c, a - c, c / 2)));
        }
    }
    const char* const path = u8"test-\uD55C\U0001F680.png";
    assert(image.savePng(path));
    load(decoded, path, 256, 256, Ex_IMM_PNG);
    for (int y = 0; y < 256; ++y)
        assert(!std::memcmp(image.bits + y * image.bpl, decoded.bits + y * decoded.bpl, 1024));
#ifdef WIN32
    const ExIoFd file = CreateFileW(L"fd.png", GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(file != INVALID_HANDLE_VALUE);
#else
    const ExIoFd file = open("fd.png", O_CREAT | O_TRUNC | O_RDWR, 0600);
    assert(file >= 0);
#endif
    assert(image.savePngFd(file));
    assert(decoded.loadFd(file, Ex_IMM_PNG));
    assert(pixel(decoded, 77, 140) == ExARGB(140, 77, 63, 38));
#ifdef WIN32
    assert(SetFilePointer(file, 0, nullptr, FILE_CURRENT) > 0 && CloseHandle(file));
#else
    assert(lseek(file, 0, SEEK_CUR) > 0 && close(file) == 0);
    const ExIoFd readonly = open("fd.png", O_RDONLY);
    assert(readonly >= 0 && !image.savePngFd(readonly) && close(readonly) == 0);
#endif
    assert(!image.savePng(nullptr) && !image.savePngFd(ExIoFdNone));
}

int main(int argc, char** argv)
{
#ifdef _MSC_VER
    _set_error_mode(_OUT_TO_STDERR);
#endif
    assert(argc == 2);
    dprint_verbose = -1;
    ExImage image;
    assert(!image.loadFd(ExIoFdNone, Ex_IMM_JPG));
#ifdef WIN32
    assert(!image.loadFd(INVALID_HANDLE_VALUE, Ex_IMM_PNG));
#else
    int pipefd[2];
    assert(pipe(pipefd) == 0);
    assert(!image.loadFd(pipefd[0], Ex_IMM_PNG));
    assert(close(pipefd[0]) == 0 && close(pipefd[1]) == 0);
#endif
    assert(!image.init(0, 4, Ex_IMAGE_DIRECT_8888));
    assert(!image.init(INT32_MAX, 1, Ex_IMAGE_DIRECT_8888));
    assert(!image.init(1, INT32_MAX, Ex_IMAGE_DIRECT_8888));
    assert(!image.init(1, 1, 0));
    const std::string base(argv[1]);
    const std::string png = base + "/S01051.PNG";
    for (const bool borrow : {false, true}) {
        uint32 storage = 0;
        ExImage queried;
        assert(queried.load(png.c_str(), true) && (queried.flags & Ex_ImageQuery));
        assert(queried.format == Ex_IMM_PNG && !queried.bits);
        if (borrow)
            assert(queried.init(1, 1, Ex_IMAGE_DIRECT_8888, {&storage, sizeof(storage)}));
        else
            assert(queried.init(1, 1, Ex_IMAGE_DIRECT_8888));
        assert(queried.bits && !(queried.flags & Ex_ImageQuery) && queried.format == ExImage().format);
    }
    load(image, png.c_str(), 1024, 640, Ex_IMM_PNG);
    assert(pixel(image, 0, 0) == 0xff9f6b7e);
#if CONF_CAIRO
    comparePng(image, png.c_str());
#endif
    load(image, (base + "/S01090.bmp").c_str(), 1024, 640, Ex_IMM_BMP);
    assert(pixel(image, 0, 0) == 0xffd4f3f2);
#ifdef WIN32
    const std::string folder = std::string(160, 'x') + u8"-\uD55C\uAE00";
    const std::string name = folder + "/" + std::string(120, 'y') + u8"-\U0001F680.png";
    std::wstring directory, source, destination;
    assert(ExPath::toWin32(folder, directory) && CreateDirectoryW(directory.c_str(), nullptr));
    assert(ExPath::toWin32(png, source));
    assert(ExPath::toWin32(name, destination) && destination.size() > MAX_PATH);
    assert(CopyFileW(source.c_str(), destination.c_str(), TRUE));
    load(image, name.c_str(), 1024, 640, Ex_IMM_PNG);
    assert(DeleteFileW(destination.c_str()) && RemoveDirectoryW(directory.c_str()));
#endif
    testBmp();
    testGif();
    testTiff();
    testPng();
    testJpeg();
    testSave();
    puts("Image decoding passed");
}
