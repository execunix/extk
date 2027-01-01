/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "textprint.h"
#include <excanvas.h>
#include <exiconv.h>
#include <exproject_p.h>
#include <extextlayout_p.h>
#include <zlib.h>

#include <cstring>
#include <iomanip>
#include <locale>
#include <ostream>
#include <vector>

namespace {

using Block = ExTextLayout::Block;

// Two pixels per PDF point, A4 at 144 dpi with half-inch margins.
constexpr int width = 1190, height = 1684, margin = 72;
constexpr int innerWidth = width - 2 * margin, innerHeight = height - 2 * margin;

bool fail(std::string& err, const char* message) {
    err = message;
    return false;
}

// All pages share the same image placement command. Keep only the cross-
// reference offsets and the scratch space for one page while streaming.
class Pdf {
    std::ostream& out;
    std::vector<std::streamoff> offsets{0, 0, 0, 0};
    std::vector<uint8> gray, compressed;

    void object(size_t id) {
        if (id == offsets.size()) offsets.push_back(0);
        offsets[id] = out.tellp();
        out << id << " 0 obj\n";
    }

public:
    explicit Pdf(std::ostream& stream)
        : out(stream), gray(width * height), compressed(compressBound(width * height)) {
        out.imbue(std::locale::classic());
        out << "%PDF-1.4\n%\xE2\xE3\xCF\xD3\n";
        object(1);
        out << "<< /Type /Catalog /Pages 2 0 R >>\nendobj\n";
        object(3);
        constexpr char paint[] = "q\n595 0 0 842 0 0 cm\n/Sheet Do\nQ\n";
        out << "<< /Length " << sizeof(paint) - 1 << " >>\nstream\n" << paint << "endstream\nendobj\n";
    }

    bool page(const ExImage& image) {
        for (int y = 0; y < height; ++y) {
            const auto* row = reinterpret_cast<const uint32*>(image.bits + y * image.bpl);
            for (int x = 0; x < width; ++x) gray[y * width + x] = ExBValue(row[x]);
        }
        uLongf size = static_cast<uLongf>(compressed.size());
        if (compress2(compressed.data(), &size, gray.data(), width * height, Z_BEST_SPEED) != Z_OK) return false;
        const size_t id = offsets.size();
        object(id);
        out << "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842]\n"
               "/Resources << /XObject << /Sheet " << id + 1 << " 0 R >> >> /Contents 3 0 R >>\nendobj\n";
        object(id + 1);
        out << "<< /Type /XObject /Subtype /Image /Width " << width << " /Height " << height
            << " /ColorSpace /DeviceGray /BitsPerComponent 8 /Filter /FlateDecode /Length "
            << size << " >>\nstream\n";
        out.write(reinterpret_cast<const char*>(compressed.data()), size);
        out << "\nendstream\nendobj\n";
        return bool(out);
    }

    bool finish() {
        object(2);
        out << "<< /Type /Pages /Count " << (offsets.size() - 4) / 2 << " /Kids [\n";
        for (size_t id = 4; id < offsets.size(); id += 2) out << id << " 0 R\n";
        out << "] >>\nendobj\n";
        const std::streamoff start = out.tellp();
        if (start <= 0 || start > 9999999999LL) return false;
        out << "xref\n0 " << offsets.size() << "\n0000000000 65535 f \n" << std::setfill('0');
        for (size_t i = 1; i < offsets.size(); ++i) {
            if (offsets[i] <= 0) return false;
            out << std::setw(10) << offsets[i] << " 00000 n \n";
        }
        out << "trailer\n<< /Size " << offsets.size()
            << " /Root 1 0 R >>\nstartxref\n" << start << "\n%%EOF\n";
        return bool(out);
    }
};

bool paginate(std::string_view text, ExglFontFace* gff, Pdf& pdf, std::string& err) {
    ExCanvas canvas;
    if (!canvas.init(width, height)) return fail(err, "Cannot allocate PDF page");
    auto& image = canvas.fbo;
    std::memset(image.bits, 255, image.getBitsSize());
    ExglCtx gl(&canvas, nullptr);
    gl.set_font(gff, 22.);
    gl.set_source_rgb(0., 0., 0.);
    auto* const gc = gl.gc();
    Block block;
    Block::Options options;
    // Retain natural advances for joining scripts and proportional fonts.
    ExTextLayout digit;
    if (!digit.shape(gc, "0") || !(digit.width() > 0.)) return fail(err, "Cannot measure the print font");
    options.tabWidth = 4. * digit.width();
    const ExglRect box(0, 0, innerWidth, innerHeight);
    double used = 0.;
    const auto draw = [&](size_t rows) {
        for (size_t i = 0; i < rows;) {
            const auto& first = block.line(i);
            if (first.height > innerHeight) return fail(err, "Print font exceeds the printable height");
            if (used + first.height > innerHeight) {
                if (!pdf.page(image)) return fail(err, "Cannot write PDF page");
                std::memset(image.bits, 255, image.getBitsSize());
                used = 0.;
            }
            double span = 0.;
            do {
                const auto& line = block.line(i);
                const double bottom = (line.y - first.y) + line.height;
                if (used + bottom > innerHeight) break;
                if (line.width > innerWidth) return fail(err, "Unbreakable text exceeds the printable area");
                span = bottom;
                ++i;
            } while (i < rows);
            gc->save();
            gc->rectangle(margin, margin + used, innerWidth, span);
            gc->clip();
            block.draw(gc, margin, margin + used - first.y);
            gc->restore();
            if (gc->status() != ExglStatus::Ok) return fail(err, "Cannot draw PDF page");
            used += span;
        }
        return true;
    };

    // Preserve an entire bidirectional paragraph for ICU. On a long LTR
    // line, keep a bounded lookahead and resume at a measured line break.
    constexpr size_t batch = 8192;
    for (;;) {
        const auto end = text.find_first_of("\r\n");
        auto line = text.substr(0, end);
        const bool split = line.size() > batch && !exTextNeedsBidi(line);
        do {
            size_t bytes = split && line.size() > batch ? exNextGrapheme(line, batch - 1) : line.size();
            if (!block.layout(gc, line.substr(0, bytes), box, options))
                return fail(err, "Cannot lay out document for printing");
            size_t rows = block.lineCount();
            if (bytes < line.size()) {
                if (rows == 1) {
                    // A very long indivisible group has no break to resume at.
                    if (block.line(0).width > innerWidth)
                        return fail(err, "Unbreakable text exceeds the printable area");
                    if (!block.layout(gc, line, box, options))
                        return fail(err, "Cannot lay out document for printing");
                    rows = block.lineCount();
                    bytes = line.size();
                } else {
                    // The partial last row can still change when text follows.
                    --rows;
                    bytes = block.line(rows).start;
                }
            }
            if (!draw(rows)) return false;
            line.remove_prefix(bytes);
        } while (!line.empty());
        if (end == text.npos) break;
        const bool crlf = text[end] == '\r' && end + 1 < text.size() && text[end + 1] == '\n';
        text.remove_prefix(end + (crlf ? 2 : 1));
    }
    return (pdf.page(image) && pdf.finish()) || fail(err, "Cannot finish PDF");
}

} // namespace

bool printTextPdf(const std::string& text, ExglFontFace* gff, const std::string& path,
                  bool overwrite, std::string& err) {
    err.clear();
    if (!gff || text.find('\0') != text.npos || !exValidUtf8(text))
        return fail(err, "Invalid font or UTF-8 text");
    if (path.empty() || path.find_first_of("\r\n\t\0", 0, 4) != path.npos || !exValidUtf8(path))
        return fail(err, "Invalid PDF file name");
    return exWriteStagedFile(path, overwrite, [&](std::ostream& out) {
        Pdf pdf(out);
        return paginate(text, gff, pdf, err);
    }, err);
}
