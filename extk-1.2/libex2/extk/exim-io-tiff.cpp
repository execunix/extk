/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "eximage.h"
#ifndef EX_NO_TIFF
#include "exim-io.h"
#include "exim-lzw.h"
#include <algorithm>
#include <cstring>
#include <memory>
#include <new>
#ifndef WIN32
#include <sys/stat.h>
#endif

namespace {

constexpr uint32 maxBytes = 64U << 20;
constexpr uint32 maxRowBytes = 1U << 20;
constexpr uint32 maxEntries = 1024;
constexpr uint32 maxStrips = 65536;
constexpr uint32 batchSize = 128;
enum Compression : uint32 { Uncompressed = 1, Lzw = 5, PackBits = 32773 };
enum Photometric : uint32 { WhiteIsZero, BlackIsZero, Rgb, Palette };

// Classic TIFF offsets are absolute. Keep directory entries, adjacent strips
// and small reads in one window. loadFd() owns the caller's file position.
class TiffFile {
    ExIoFd file;
    uint32 length = 0;
    uint32 begin = 0, end = 0;
    uint8 buffer[4096];
    bool little = true;

    bool refill(uint32 offset)
    {
        if (offset >= length || (offset != end && !exImageSeek(file, offset))) return false;
        const uint32 count = std::min<uint32>(length - offset, sizeof(buffer));
        if (!exImageRead(file, buffer, count)) return false;
        begin = offset;
        end = offset + count;
        return true;
    }

public:
    explicit TiffFile(ExIoFd fd) noexcept : file(fd) {}

    bool contains(uint32 offset, uint32 count) const noexcept
    {
        return offset <= length && count <= length - offset;
    }

    int byte(uint32 offset)
    {
        if ((offset < begin || offset >= end) && !refill(offset)) return -1;
        return buffer[offset - begin];
    }

    bool read(uint32 offset, uint8* dst, uint32 count)
    {
        if (!contains(offset, count)) return false;
        while (count) {
            if ((offset < begin || offset >= end) && !refill(offset)) return false;
            const uint32 n = std::min(count, end - offset);
            std::memcpy(dst, buffer + (offset - begin), n);
            offset += n;
            dst += n;
            count -= n;
        }
        return true;
    }

    uint32 word(const uint8* p) const noexcept
    {
        return little ? p[0] | (p[1] << 8) : p[1] | (p[0] << 8);
    }

    uint32 dword(const uint8* p) const noexcept
    {
        return little ? word(p) | (word(p + 2) << 16) : (word(p) << 16) | word(p + 2);
    }

    bool directory(uint32& offset, uint32& count)
    {
#ifdef WIN32
        LARGE_INTEGER size;
        if (!GetFileSizeEx(file, &size) || size.QuadPart < 8 || size.QuadPart > maxBytes)
            return false;
        length = static_cast<uint32>(size.QuadPart);
#else
        struct stat info {};
        if (fstat(file, &info) || info.st_size < 8 || info.st_size > maxBytes) return false;
        length = static_cast<uint32>(info.st_size);
#endif
        uint8 header[8];
        if (!read(0, header, 8) || header[0] != header[1] ||
            (header[0] != 'I' && header[0] != 'M')) return false;
        little = header[0] == 'I';
        offset = dword(header + 4);
        if (word(header + 2) != 42 || offset < 8 || !read(offset, header, 2)) return false;
        count = word(header);
        offset += 2;
        // Require space for the next IFD offset, but read only the first page.
        return count && count <= maxEntries && contains(offset, count * 12 + 4);
    }
};

// A SHORT or LONG array fits in the IFD entry when it occupies at most four bytes.
struct Field {
    uint32 offset = 0, count = 0, bytes = 0;

    bool parse(const TiffFile& file, const uint8* entry, uint32 pos)
    {
        const uint32 type = file.word(entry + 2);
        if (type != 3 && type != 4) return false;
        bytes = type == 3 ? 2 : 4;
        count = file.dword(entry + 4);
        if (!count || count > maxBytes / bytes) return false;
        const uint32 size = bytes * count;
        offset = size <= 4 ? pos + 8 : file.dword(entry + 8);
        return offset >= 8 && file.contains(offset, size);
    }

    bool read(TiffFile& file, uint32 first, uint32 n, uint32* values) const
    {
        if (n > batchSize || first > count || n > count - first) return false;
        uint8 data[batchSize * 4];
        if (!file.read(offset + first * bytes, data, n * bytes)) return false;
        for (uint32 i = 0; i < n; ++i)
            values[i] = bytes == 2 ? file.word(data + 2 * i) : file.dword(data + 4 * i);
        return true;
    }

    bool uniform(TiffFile& file, uint32 samples, uint32& value) const
    {
        uint32 values[4];
        if (count != samples || samples > 4 || !read(file, 0, samples, values)) return false;
        value = values[0];
        for (uint32 i = 1; i < samples; ++i)
            if (values[i] != value) return false;
        return true;
    }
};

struct TiffPage {
    uint32 width = 0, height = 0;
    uint32 bits = 1, samples = 1, photo = ~0U, alpha = 0;
    uint32 compression = Uncompressed, predictor = 1, orientation = 1;
    uint32 rowsPerStrip = ~0U, stripCount = 0, rowBytes = 0;
    Field offsets, sizes;
    uint32 colors[256];

    bool parse(TiffFile& file);
    bool palette(TiffFile& file, const Field& map);
    bool strips(TiffFile& file, ExImage* image) const;
    void render(uint8* row, uint32 y, ExImage& image) const noexcept;
};

bool TiffPage::parse(TiffFile& file)
{
    uint32 pos, entries;
    if (!file.directory(pos, entries)) return false;

    Field depths, map, formats;
    uint32 last = 0;
    for (uint32 i = 0; i < entries; ++i, pos += 12) {
        uint8 entry[12];
        if (!file.read(pos, entry, 12)) return false;
        const uint32 tag = file.word(entry);
        if (tag <= last) return false;
        last = tag;
        Field* array = nullptr;
        uint32* scalar = nullptr;
        uint32 requiredOne = 1;
        switch (tag) {
            case 256: scalar = &width; break;
            case 257: scalar = &height; break;
            case 258: array = &depths; break;
            case 259: scalar = &compression; break;
            case 262: scalar = &photo; break;
            case 266: // FillOrder, most significant bit first
            case 284: // PlanarConfiguration, contiguous samples
            case 32997: scalar = &requiredOne; break; // ImageDepth
            case 273: array = &offsets; break;
            case 274: scalar = &orientation; break;
            case 277: scalar = &samples; break;
            case 278: scalar = &rowsPerStrip; break;
            case 279: array = &sizes; break;
            case 317: scalar = &predictor; break;
            case 320: array = &map; break;
            case 322: case 323: case 324: case 325: return false; // tiles
            case 338: scalar = &alpha; break;
            case 339: array = &formats; break;
            default: continue;
        }
        if (array) {
            if (!array->parse(file, entry, pos)) return false;
        } else {
            const uint32 type = file.word(entry + 2);
            if ((type != 3 && type != 4) || file.dword(entry + 4) != 1) return false;
            *scalar = type == 3 ? file.word(entry + 8) : file.dword(entry + 8);
            if (requiredOne != 1) return false;
        }
    }

    if (!width || !height || uint64(width) * height > maxBytes / sizeof(uint32) ||
        !rowsPerStrip || !samples || samples > 4 || photo > Palette ||
        orientation < 1 || orientation > 4) return false;
    if (compression != Uncompressed && compression != PackBits && compression != Lzw) return false;
    if (depths.count && !depths.uniform(file, samples, bits)) return false;
    uint32 format = 1;
    if (formats.count && (!formats.uniform(file, samples, format) || format != 1)) return false;
    if (predictor != 1 && !(predictor == 2 && compression == Lzw && bits == 8)) return false;
    if (photo == Rgb) {
        if (bits != 8 || !((samples == 3 && !alpha) ||
                           (samples == 4 && (alpha == 1 || alpha == 2)))) return false;
    } else {
        if (samples != 1 || alpha || (bits != 1 && bits != 2 && bits != 4 && bits != 8))
            return false;
        if (!palette(file, map)) return false;
    }

    stripCount = (height - 1) / rowsPerStrip + 1;
    rowBytes = (width * samples * bits + 7) / 8;
    return stripCount <= maxStrips && offsets.count == stripCount && sizes.count == stripCount &&
           rowBytes <= maxRowBytes;
}

bool TiffPage::palette(TiffFile& file, const Field& map)
{
    const uint32 levels = 1U << bits;
    if (photo == Palette) {
        if (map.bytes != 2 || map.count != 3 * levels) return false;
        uint8 data[3 * 256 * 2];
        if (!file.read(map.offset, data, map.count * 2)) return false;
        for (uint32 i = 0; i < levels; ++i) {
            const auto channel = [&](uint32 plane) {
                return (file.word(data + 2 * (i + plane * levels)) + 128) / 257;
            };
            colors[i] = ExARGB(255, channel(0), channel(1), channel(2));
        }
    } else {
        for (uint32 i = 0; i < levels; ++i) {
            const uint32 gray = (photo == WhiteIsZero ? levels - 1 - i : i) * 255 / (levels - 1);
            colors[i] = ExARGB(255, gray, gray, gray);
        }
    }
    return true;
}

// Each strip has its own byte limit, even when the next strip is contiguous.
struct Strip {
    TiffFile& file;
    uint32 pos, end;

    int byte() { return pos < end ? file.byte(pos++) : -1; }

    bool read(uint8* out, uint32 count)
    {
        if (count > end - pos || !file.read(pos, out, count)) return false;
        pos += count;
        return true;
    }

    bool unpack(uint8* out, uint32 count)
    {
        // PackBits packets must not span rows. Control 128 is a no-op.
        while (count) {
            const int control = byte();
            if (control < 0) return false;
            if (control == 128) continue;
            const uint32 n = control < 128 ? control + 1 : 257 - control;
            if (n > count) return false;
            if (control < 128) {
                if (!read(out, n)) return false;
            } else {
                const int value = byte();
                if (value < 0) return false;
                std::memset(out, value, n);
            }
            out += n;
            count -= n;
        }
        return true;
    }
};

struct TiffLzw {
    Strip& strip;
    ExLzwDictionary& dict;
    uint32 value = 0;
    int bits = 0, width = 9;

    // TIFF stores codes most significant bit first, regardless of file byte order.
    int code()
    {
        while (bits < width) {
            const int b = strip.byte();
            if (b < 0) return -1;
            value = (value << 8) | static_cast<uint32>(b);
            bits += 8;
        }
        bits -= width;
        return static_cast<int>((value >> bits) & ((1U << width) - 1));
    }

    bool row(uint8* out, uint32 count)
    {
        while (count) {
            // A single dictionary string may continue on the next row.
            if (!dict.pending()) {
                const int c = code();
                if (c == 256) {
                    dict.reset(256);
                    width = 9;
                    continue;
                }
                if (c == 257 || !dict.expand(c)) return false;
                // TIFF switches one entry earlier than GIF (after 510, 1022, 2046).
                if (width < 12 && dict.nextCode() == (1 << width) - 1) ++width;
            }
            do {
                *out++ = dict.pop();
            } while (--count && dict.pending());
        }
        return true;
    }
};

void TiffPage::render(uint8* row, uint32 y, ExImage& image) const noexcept
{
    if (predictor == 2) {
        for (uint32 j = samples; j < rowBytes; ++j) row[j] += row[j - samples];
    }
    if (orientation == 3 || orientation == 4) y = height - 1 - y;
    auto* dst = reinterpret_cast<uint32*>(image.bits + y * image.bpl);
    const bool reverse = orientation == 2 || orientation == 3;
    if (photo == Rgb) {
        for (uint32 x = 0; x < width; ++x, row += samples) {
            const uint32 a = alpha ? row[3] : 255;
            // ExtraSamples=1 already carries associated (premultiplied) alpha.
            const auto channel = [&](uint32 c) {
                return alpha == 2 ? (c * a + 127) / 255 : std::min(a, c);
            };
            dst[reverse ? width - 1 - x : x] =
                ExARGB(a, channel(row[0]), channel(row[1]), channel(row[2]));
        }
    } else {
        const uint32 mask = (1U << bits) - 1;
        for (uint32 x = 0; x < width; ++x) {
            const uint32 bit = x * bits;
            const uint32 index = (row[bit / 8] >> (8 - bits - bit % 8)) & mask;
            dst[reverse ? width - 1 - x : x] = colors[index];
        }
    }
}

bool TiffPage::strips(TiffFile& file, ExImage* image) const
{
    std::unique_ptr<uint8[]> row;
    std::unique_ptr<ExLzwDictionary> dict;
    if (image) {
        row.reset(new (std::nothrow) uint8[rowBytes]);
        if (compression == Lzw) dict.reset(new (std::nothrow) ExLzwDictionary);
        if (!row || (compression == Lzw && !dict)) return false;
    }

    // Batch both tables instead of seeking twice per strip or copying all
    // entries. Limit the total input even if several strips overlap.
    uint32 remaining = maxBytes, y = 0;
    for (uint32 start = 0; start < stripCount; start += batchSize) {
        uint32 positions[batchSize], lengths[batchSize];
        const uint32 count = std::min(batchSize, stripCount - start);
        if (!offsets.read(file, start, count, positions) ||
            !sizes.read(file, start, count, lengths)) return false;
        for (uint32 i = 0; i < count; ++i) {
            const uint32 pos = positions[i], size = lengths[i];
            const uint32 rows = std::min(rowsPerStrip, height - y);
            if (pos < 8 || !size || size > remaining || !file.contains(pos, size) ||
                (compression == Uncompressed && size != rowBytes * rows)) return false;
            remaining -= size;
            const uint32 stop = y + rows;
            if (!image) {
                y = stop;
                continue;
            }
            Strip strip{file, pos, pos + size};
            if (compression == Lzw) {
                TiffLzw lzw{strip, *dict};
                if (lzw.code() != 256) return false;
                dict->reset(256);
                for (; y < stop; ++y) {
                    if (!lzw.row(row.get(), rowBytes)) return false;
                    render(row.get(), y, *image);
                }
                if (dict->pending() || lzw.code() != 257) return false;
            } else {
                for (; y < stop; ++y) {
                    const bool ok = compression == PackBits ? strip.unpack(row.get(), rowBytes)
                                                            : strip.read(row.get(), rowBytes);
                    if (!ok) return false;
                    render(row.get(), y, *image);
                }
            }
        }
    }
    return y == height;
}

} // namespace

bool ExImage::loadTiff(ExIoFd fd, bool query)
{
    TiffFile file(fd);
    TiffPage page;
    if (!page.parse(file)) return false;
    if (query)
        return page.strips(file, nullptr) && setInfo(page.width, page.height, Ex_IMAGE_DIRECT_8888);
    return init(page.width, page.height, Ex_IMAGE_DIRECT_8888) && page.strips(file, this);
}
#else
bool ExImage::loadTiff(ExIoFd, bool) { return false; }
#endif
