/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../../appcommon/appgl.h"
#include <eximage.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <exiconv.h>
#include <filesystem>
#include <thread>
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

static void load(ExImage& image, const char* path, int w, int h, uint32 format)
{
    assert(image.load(path, true));
    assert(!image.bits && !image.crs && image.width == w && image.height == h);
    assert(image.format == format && image.bpp == 32 && image.bpl == w * 4);
    assert(image.load(path));
    assert(image.bits && image.crs && image.width == w && image.height == h);
    ExImage borrowed;
    borrowed.chroma = image.chroma;
#ifdef WIN32
    std::wstring wide;
    assert(exWin32Path(path, wide));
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
    assert(borrowed.loadFd(file, format, true) && position() == 1);
    assert(!borrowed.bits && !borrowed.crs && borrowed.width == w && borrowed.height == h);
    assert(borrowed.loadFd(file, format) && position() == 1);
    assert(borrowed.bits && borrowed.crs && borrowed.format == format);
    assert(borrowed.getBitsSize() == image.getBitsSize());
    assert(std::memcmp(image.bits, borrowed.bits, image.getBitsSize()) == 0);
    const uint32 wrong = format == Ex_IMM_BMP ? Ex_IMM_JPG : Ex_IMM_BMP;
    assert(!borrowed.loadFd(file, wrong) && position() == 1);
    assert(!borrowed.bits && !borrowed.crs && !borrowed.width && !borrowed.height);
    assert(!borrowed.loadFd(file, Ex_IMM_GIF) && position() == 1);
    assert(!borrowed.loadFd(file, Ex_IMM_TIFF) && position() == 1);
#ifdef WIN32
    assert(CloseHandle(file));
#else
    assert(close(file) == 0);
#endif
    assert(image.format == format && image.bpp == 32 && image.bpl == w * 4);
#if !CONF_CAIRO
    assert(image.crs == &image);
#else
    assert(exgl_image_surface_get_data(image.crs) == image.bits);
#endif
}

static void reject(ExImage& image, const char* path, bool query = false)
{
    assert(!image.load(path, query));
    assert(!image.bits && !image.crs && !image.width && !image.height && !image.bpl);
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
    load(image, (base + "/S01051.PNG").c_str(), 1024, 640, Ex_IMM_PNG);
    assert(pixel(image, 0, 0) == 0xff9f6b7e);
#if CONF_CAIRO
    comparePng(image, (base + "/S01051.PNG").c_str());
#endif
    load(image, (base + "/S01090.bmp").c_str(), 1024, 640, Ex_IMM_BMP);
    assert(pixel(image, 0, 0) == 0xffd4f3f2);
#ifdef WIN32
    const std::string folder = std::string(160, 'x') + u8"-\uD55C\uAE00";
    const std::string name = folder + "/" + std::string(120, 'y') + u8"-\U0001F680.png";
    std::wstring directory, source, destination;
    assert(exWin32Path(folder, directory) && CreateDirectoryW(directory.c_str(), nullptr));
    assert(exWin32Path(base + "/S01051.PNG", source));
    assert(exWin32Path(name, destination) && destination.size() > MAX_PATH);
    assert(CopyFileW(source.c_str(), destination.c_str(), TRUE));
    load(image, name.c_str(), 1024, 640, Ex_IMM_PNG);
    assert(DeleteFileW(destination.c_str()) && RemoveDirectoryW(directory.c_str()));
#endif
    testBmp();
    testPng();
    testJpeg();
    testSave();
    puts("Image decoding passed");
}
