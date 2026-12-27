/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "eximage.h"
#ifndef EX_NO_JPEG
#include "exim-io.h"
#include <jpeglib.h>
#include <jerror.h>
#include <setjmp.h>

#if defined(_MSC_VER)
#pragma comment(lib, "libjpeg.lib")
#endif

namespace {

struct JpegError : jpeg_error_mgr {
    jmp_buf jump;
    static void fail(j_common_ptr info)
    {
        auto* error = static_cast<JpegError*>(info->err);
        char message[JMSG_LENGTH_MAX];
        error->format_message(info, message);
        dprint1("jpg_error: %s\n", message);
        longjmp(error->jump, 1);
    }
};

// Read directly from the borrowed handle and reject truncated streams.
struct JpegSource : jpeg_source_mgr {
    ExIoFd file;
    JOCTET buffer[4096];

    static void noop(j_decompress_ptr) {}

    static boolean fill(j_decompress_ptr info)
    {
        auto* src = static_cast<JpegSource*>(info->src);
        src->bytes_in_buffer = exImageReadSome(src->file, src->buffer, sizeof(src->buffer));
        if (!src->bytes_in_buffer)
            ERREXIT(info, JERR_INPUT_EOF);
        src->next_input_byte = src->buffer;
        return TRUE;
    }

    static void skip(j_decompress_ptr info, long count)
    {
        if (count <= 0)
            return;
        auto* src = info->src;
        size_t remaining = static_cast<size_t>(count);
        while (remaining > src->bytes_in_buffer) {
            remaining -= src->bytes_in_buffer;
            fill(info);
        }
        src->next_input_byte += remaining;
        src->bytes_in_buffer -= remaining;
    }
};

// Keep all mutable libjpeg state in the caller, outside the setjmp frame.
struct JpegReader {
    jpeg_decompress_struct info {};
    JpegError error {};

    JpegSource source {};

    bool read(ExIoFd input, ExImage& image, bool query)
    {
        info.err = jpeg_std_error(&error);
        error.error_exit = JpegError::fail;
        if (setjmp(error.jump))
            return false;

        jpeg_create_decompress(&info);
        source.file = input;
        source.init_source = JpegSource::noop;
        source.fill_input_buffer = JpegSource::fill;
        source.skip_input_data = JpegSource::skip;
        source.resync_to_restart = jpeg_resync_to_restart;
        source.term_source = JpegSource::noop;
        info.src = &source;
        if (jpeg_read_header(&info, TRUE) != JPEG_HEADER_OK || info.progressive_mode)
            return false;

        info.out_color_space = JCS_RGB;
        info.dct_method = JDCT_FASTEST;
        info.do_fancy_upsampling = FALSE;
        info.scale_num = 1;
        info.scale_denom = 2;
        jpeg_calc_output_dimensions(&info);
        if (query)
            return true;
        if (!image.init(info.output_width, info.output_height, Ex_IMAGE_DIRECT_8888) ||
            !jpeg_start_decompress(&info) || info.output_components != 3)
            return false;

        while (info.output_scanline < info.output_height) {
            JSAMPROW row = image.bits + image.bpl * info.output_scanline;
            if (jpeg_read_scanlines(&info, &row, 1) != 1)
                return false;
            auto* dst = reinterpret_cast<uint32*>(row);
            for (int32 x = image.width - 1; x >= 0; --x) {
                const uint8* p = row + x * 3;
                dst[x] = ExARGB(0xff, p[0], p[1], p[2]);
            }
        }
        return jpeg_finish_decompress(&info) != FALSE;
    }
};

} // namespace

bool ExImage::loadJpg(ExIoFd input, bool query)
{
    JpegReader reader;
    bool ok = reader.read(input, *this, query);
    if (ok && query)
        ok = setInfo(reader.info.output_width, reader.info.output_height, Ex_IMAGE_DIRECT_8888);
    jpeg_destroy_decompress(&reader.info);
    return ok;
}
#else
bool ExImage::loadJpg(ExIoFd, bool) { return false; }
#endif
