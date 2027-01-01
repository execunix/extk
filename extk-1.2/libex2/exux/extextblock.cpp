/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "extextlayout_p.h"
#include <exglfont.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#if defined(_MSC_VER) && !EXTK_USE_EXTERNAL_ICU
#include <icu.h>
#else
#include <unicode/ubidi.h>
#include <unicode/ubrk.h>
#include <unicode/uchar.h>
#include <unicode/utext.h>
#include <unicode/utf8.h>
#include <unicode/utf16.h>
#endif

bool exTextNeedsBidi(std::string_view text) noexcept {
    if (text.size() > INT32_MAX) return false;
    const int32_t len = static_cast<int32_t>(text.size());
    for (int32_t i = 0; i < len;) {
        if (static_cast<unsigned char>(text[i]) < 0x80) {
            ++i;
            continue;
        }
        UChar32 c;
        U8_NEXT(text.data(), i, len, c);
        if (c < 0) return false;
        const auto dir = u_charDirection(c);
        if (dir == U_RIGHT_TO_LEFT || dir == U_RIGHT_TO_LEFT_ARABIC || dir == U_ARABIC_NUMBER ||
            u_hasBinaryProperty(c, UCHAR_BIDI_CONTROL)) return true;
    }
    return false;
}

namespace {
using Block = ExTextLayout::Block;
using Bidi = std::unique_ptr<UBiDi, decltype(&ubidi_close)>;

// ICU break indices are UTF-8 bytes. Only BiDi needs a UTF-16 map, and its
// per-line offsets are relative to the line's start in the paragraph.
struct Paragraph {
    std::vector<UChar> input;
    std::vector<int32_t> units;
    Bidi para{nullptr, ubidi_close};
    Bidi line{nullptr, ubidi_close};
    size_t first = 0;
    bool rtl = false;

    bool init(std::string_view text, const std::vector<size_t>& bytes, size_t start,
              size_t end, Block::Direction direction) {
        first = start;
        rtl = direction == Block::Direction::Rtl;
        const auto source = text.substr(bytes[start], bytes[end] - bytes[start]);
        if (source.empty() || (!rtl && !exTextNeedsBidi(source))) return true;

        int32_t i = 0;
        units.reserve(end - start + 1);
        for (size_t j = start; j <= end; ++j) {
            const auto limit = static_cast<int32_t>(bytes[j] - bytes[start]);
            while (i < limit) {
                UChar32 c;
                U8_NEXT(source.data(), i, limit, c);
                if (c < 0) return false;
                if (c > 0xffff) input.push_back(U16_LEAD(c));
                input.push_back(c > 0xffff ? U16_TRAIL(c) : static_cast<UChar>(c));
            }
            units.push_back(static_cast<int32_t>(input.size()));
        }
        para.reset(ubidi_open());
        line.reset(ubidi_open());
        if (!para || !line) return false;
        UErrorCode status = U_ZERO_ERROR;
        const UBiDiLevel base = direction == Block::Direction::Auto ? UBIDI_DEFAULT_LTR : (rtl ? 1 : 0);
        ubidi_setPara(para.get(), input.data(), units.back(), base, nullptr, &status);
        if (U_FAILURE(status)) return false;
        rtl = (ubidi_getParaLevel(para.get()) & 1) != 0;
        return true;
    }

    template<class Add>
    bool visit(size_t start, size_t limit, Add add) const {
        if (start == limit) return true;
        if (!para) return add(start, limit, false);
        UErrorCode status = U_ZERO_ERROR;
        const auto base = units[start - first];
        ubidi_setLine(para.get(), base, units[limit - first], line.get(), &status);
        if (U_FAILURE(status)) return false;
        const int32_t count = ubidi_countRuns(line.get(), &status);
        if (U_FAILURE(status)) return false;
        const auto index = [&](int32_t pos) {
            return first + static_cast<size_t>(std::lower_bound(units.begin(), units.end(), base + pos) - units.begin());
        };
        for (int32_t i = 0; i < count; ++i) {
            int32_t pos, n;
            const auto dir = ubidi_getVisualRun(line.get(), i, &pos, &n);
            // Attach a split mark to its base, even across a level boundary.
            const auto a = index(pos), b = index(pos + n);
            if (a < b && !add(a, b, dir == UBIDI_RTL)) return false;
        }
        return true;
    }
};

struct Cluster {
    double advance = 0.;
    bool hard = false, paragraph = false, tab = false, space = false;
    bool allow = false, glue = false;
};

struct Planner {
    ExTextPlan& plan;
    std::string_view text;
    const ExglRect& box;
    const Block::Options& opt;
    double fontHeight, descent;
    const ExTextPlan::Shape& shape;
    std::vector<size_t> bytes;
    std::vector<Cluster> clusters;
    double tabWidth = 0.;
    bool hasTabs = false;
    double tabOrigin = 0.;

    bool analyze() {
        bytes = exGraphemeBoundaries(text);
        if (bytes.empty()) return false;
        clusters.resize(bytes.size());
        for (size_t i = 0; i + 1 < bytes.size(); ++i) {
            auto& g = clusters[i];
            UChar32 c;
            int32_t pos = static_cast<int32_t>(bytes[i]);
            U8_NEXT(text.data(), pos, static_cast<int32_t>(bytes[i + 1]), c);
            g.paragraph = c == '\n' || c == '\r' || c == 0x85 || c == 0x2029 || (c >= 0x1c && c <= 0x1e);
            g.hard = g.paragraph || c == 0x2028 || c == '\v' || c == '\f';
            g.tab = c == '\t';
            g.space = c == ' ' || g.tab || c == 0x3000;
            g.glue = c == 0xa0 || c == 0x202f || c == 0x2060 || c == 0xfeff;
            hasTabs |= g.tab;
        }
        if (hasTabs) {
            tabWidth = opt.tabWidth;
            if (tabWidth <= 0.) {
                ExTextPlan::Run space;
                space.offsets = {0, 1};
                if (!shape(space, " ", false)) return false;
                tabWidth = std::max(1., 4. * space.width);
            }
            if (!std::isfinite(tabWidth)) return false;
        }
        if (text.empty() || opt.wrap == Block::Wrap::NoWrap) return true;
        UErrorCode ec = U_ZERO_ERROR;
        std::unique_ptr<UBreakIterator, decltype(&ubrk_close)> breaks(
            ubrk_open(UBRK_LINE, "root", nullptr, 0, &ec), ubrk_close);
        UText input = UTEXT_INITIALIZER;
        utext_openUTF8(&input, text.data(), static_cast<int32_t>(text.size()), &ec);
        if (U_SUCCESS(ec)) ubrk_setUText(breaks.get(), &input, &ec);
        utext_close(&input);
        if (U_FAILURE(ec)) return false;
        size_t i = 1;
        ubrk_first(breaks.get());
        for (int32_t n = ubrk_next(breaks.get()); n != UBRK_DONE; n = ubrk_next(breaks.get())) {
            while (i < bytes.size() && bytes[i] < static_cast<size_t>(n)) ++i;
            if (i < bytes.size() && bytes[i] == static_cast<size_t>(n)) clusters[i - 1].allow = true;
        }
        return true;
    }

    double tab(double x) const noexcept {
        return (std::floor(x / tabWidth) + 1.) * tabWidth - x;
    }

    // Shape only complete directional runs. The initial measurement supplies
    // cluster advances for all tentative breaks, including inside ligatures.
    bool measure(const Paragraph& para, size_t start, size_t end, bool keep, Block::Line& row) {
        double top = fontHeight - descent, bottom = descent;
        row.width = 0.;
        const auto emit = [&](size_t a, size_t b, bool rtl) {
            ExTextPlan::Run run;
            run.start = bytes[a];
            run.end = bytes[b];
            run.slot = plan.runs.size();
            run.rtl = rtl;
            run.tabWidth = clusters[a].tab ? tab(row.width + tabOrigin) : tabWidth;
            run.height = fontHeight;
            run.descent = descent;
            run.x = row.width;
            run.offsets.reserve(b - a + 1);
            for (size_t i = a; i <= b; ++i) run.offsets.push_back(bytes[i] - run.start);
            if (!shape(run, text.substr(run.start, run.end - run.start), keep) ||
                run.positions.size() != run.offsets.size() || !std::isfinite(run.width)) return false;
            for (size_t i = a; i < b; ++i)
                clusters[i].advance = run.positions[i - a + 1] - run.positions[i - a];
            row.width += run.width;
            top = std::max(top, run.height - run.descent);
            bottom = std::max(bottom, run.descent);
            if (keep) plan.runs.push_back(std::move(run));
            return std::isfinite(row.width);
        };
        const auto splitTabs = [&](size_t a, size_t b, bool rtl) {
            if (!hasTabs) return emit(a, b, rtl);
            while (a < b) {
                // A tab advances to a stop relative to the current visual line.
                if (rtl) {
                    size_t i = b - 1;
                    if (!clusters[i].tab) while (i > a && !clusters[i - 1].tab) --i;
                    if (!emit(i, b, rtl)) return false;
                    b = i;
                } else {
                    size_t i = a + 1;
                    if (!clusters[a].tab) while (i < b && !clusters[i].tab) ++i;
                    if (!emit(a, i, rtl)) return false;
                    a = i;
                }
            }
            return true;
        };
        if (!para.visit(start, end, splitTabs)) return false;
        row.baseline = top;
        row.height = top + bottom;
        return true;
    }

    bool separator(size_t i, size_t end) const noexcept {
        return i > 0 && i + 1 < end && clusters[i].allow && !clusters[i - 1].space &&
               !clusters[i + 1].space && text[bytes[i]] == ' ';
    }

    size_t fit(size_t start, size_t end, double available, bool measured = false) const noexcept {
        if (opt.wrap == Block::Wrap::NoWrap) return end;
        size_t space = start, allowed = start, emergency = start;
        double x = 0.;
        for (size_t i = start; i < end; ++i) {
            const auto& g = clusters[i];
            x += g.tab && !measured ? tab(x) : g.advance;
            if (x > available && emergency > start) {
                if (emergency == i && separator(i, end)) return i;
                if (opt.wrap == Block::Wrap::PreferSpaces && space > start) return space;
                return allowed > start ? allowed : emergency;
            }
            if (g.glue || clusters[i + 1].glue) continue;
            emergency = i + 1;
            if (g.allow) {
                allowed = emergency;
                if (g.space) space = emergency;
            }
        }
        return end;
    }

    bool segment(const Paragraph& para, size_t start, size_t end, size_t next) {
        Block::Line row{};
        // Most short paragraphs fit intact. Keep their first shaping pass.
        const size_t initial = plan.runs.size();
        if (!measure(para, start, end, true, row)) return false;
        const bool intact = opt.wrap == Block::Wrap::NoWrap || start + 1 >= end ||
            row.width <= std::max(0., box.w - (start == para.first ? opt.firstLineIndent : 0.));
        if (!intact) plan.runs.resize(initial);
        do {
            const double indent = start == para.first ? opt.firstLineIndent : 0.;
            const double available = std::max(0., box.w - indent);
            size_t stop = intact ? end : fit(start, end, available);
            const size_t first = intact ? initial : plan.runs.size();
            while (!intact) {
                if (!measure(para, start, stop, true, row)) return false;
                if (row.width <= available || opt.wrap == Block::Wrap::NoWrap || stop <= start + 1) break;
                // A new line can undo kerning, change joining forms or reset tabs.
                const auto shorter = fit(start, stop, available, true);
                if (shorter == stop) break;
                plan.runs.resize(first);
                stop = shorter;
            }
            row.start = bytes[start];
            row.end = bytes[stop];
            // A single inter-word space that would occupy a line by itself
            // belongs to the separator. Keep its byte for selection and edits.
            const size_t resume = stop < end && separator(stop, end) ? stop + 1 : stop;
            row.next = bytes[stop == end ? next : resume];
            row.rtl = para.rtl;
            const ExglRect area(box.x + (row.rtl ? 0. : indent), 0., available, row.height);
            row.x = ExglText::align({0., row.width, row.height, 0.}, area, opt.align).x;
            if (!plan.lines.empty()) {
                plan.height += opt.lineGap;
                if (start == para.first) plan.height += opt.paragraphGap;
            }
            row.y = plan.height;
            row.baseline += row.y;
            plan.height += row.height;
            plan.width = std::max(plan.width, row.width + indent);
            if (!std::isfinite(plan.height) || !std::isfinite(row.x)) return false;
            for (size_t i = first; i < plan.runs.size(); ++i) {
                plan.runs[i].x += row.x;
                plan.runs[i].baseline = row.baseline;
            }
            plan.lines.push_back(row);
            start = resume;
        } while (start < end);
        return true;
    }

    bool build(const std::vector<size_t>* starts) {
        if (!analyze()) return false;
        const size_t count = bytes.size() - 1;
        if (starts) {
            // A fixed-cell view has already indexed the visual rows of this
            // LTR slice. Keep its breaks and tab origin when drawing it.
            Paragraph para;
            if (!para.init(text, bytes, 0, count, opt.direction)) return false;
            size_t first = 0;
            for (auto next : *starts) {
                if (next <= first || next > count || !segment(para, first, next, next)) return false;
                first = next;
            }
            if (!segment(para, first, count, count)) return false;
        } else for (size_t start = 0; start <= count;) {
            size_t limit = start;
            while (limit < count && !clusters[limit].paragraph) ++limit;
            Paragraph para;
            if (!para.init(text, bytes, start, limit, opt.direction)) return false;
            for (size_t a = start; a <= limit;) {
                size_t b = a;
                while (b < limit && !clusters[b].hard) ++b;
                if (!segment(para, a, b, b < count ? b + 1 : b)) return false;
                a = b + 1;
            }
            start = limit + 1;
        }
        const double y = ExglText::align({0., 0., plan.height, plan.height}, box, opt.align).y;
        if (!std::isfinite(y) || !std::isfinite(y + plan.height)) return false;
        for (auto& row : plan.lines) {
            row.y += y;
            row.baseline += y;
        }
        for (auto& run : plan.runs) run.baseline += y;
        return true;
    }
};
} // namespace

bool ExTextPlan::layout(std::string_view text, const ExglRect& box, const Block::Options& options,
                        double fontHeight, double descent, const Shape& shape,
                        const std::vector<size_t>* starts, double tabOrigin) {
    *this = {};
    if (!std::isfinite(box.x) || !std::isfinite(box.y) || !std::isfinite(box.w) || !std::isfinite(box.h) ||
        box.w < 0. || box.h < 0. || !(fontHeight > 0.) || !std::isfinite(fontHeight) || !std::isfinite(descent) ||
        !(options.lineGap >= 0.) || !(options.paragraphGap >= 0.) || !(options.firstLineIndent >= 0.) ||
        !std::isfinite(options.lineGap + options.paragraphGap + options.firstLineIndent) ||
        !std::isfinite(options.tabWidth) || !std::isfinite(options.cellWidth) || !shape) return false;
    Planner planner{*this, text, box, options, fontHeight, descent, shape, {}, {}};
    planner.tabOrigin = tabOrigin;
    if (planner.build(starts)) return true;
    *this = {};
    return false;
}

struct ExTextLayout::Block::Data : ExTextPlan {
    std::vector<GlyphRun> glyphs;
    std::vector<size_t> firstRun;
    std::string text;
    ExglFontFace* face = nullptr;
    double pixels = 0., margin = 0.;
    uint64 revision = 0;
    ExglRect box;
    Options options;

    bool matches(ExglCtx* gc, std::string_view s, const ExglRect& rc, const Options& o) const noexcept {
        return face == gc->font && pixels == gc->fontSize && revision == exTextFontRevision() &&
               box.x == rc.x && box.y == rc.y && box.w == rc.w && box.h == rc.h &&
               options.wrap == o.wrap && options.direction == o.direction && options.align == o.align &&
               options.lineGap == o.lineGap && options.paragraphGap == o.paragraphGap &&
               options.firstLineIndent == o.firstLineIndent && options.tabWidth == o.tabWidth &&
               options.cellWidth == o.cellWidth && text == s;
    }

    // Convert a logical advance to a physical caret coordinate.
    static double x(const Run& run, size_t boundary) noexcept {
        const double advance = run.positions[boundary];
        return run.x + (run.rtl ? run.width - advance : advance);
    }
    static size_t boundary(const Run& r, Position pos) noexcept {
        return pos.byte <= r.start ? 0 : exTextBoundaryIndex(r.offsets, pos.byte - r.start, pos.trailing);
    }

    // Runs are in visual order. A logical byte interval alone cannot identify
    // the visible part of a mixed-direction line.
    struct Slice {
        size_t first, last;
        double left = -HUGE_VAL, right = HUGE_VAL;
    };
    Slice visible(const ExglRect* clip) const noexcept {
        if (!clip) return {0, lines.size()};
        if (clip->w <= 0. || clip->h <= 0.) return {0, 0};
        const auto first = std::lower_bound(lines.begin(), lines.end(), clip->y,
            [](const Line& row, double y) { return row.y + row.height < y; });
        const auto last = std::upper_bound(first, lines.end(), clip->y + clip->h,
            [](double y, const Line& row) { return y < row.y; });
        return {size_t(first - lines.begin()), size_t(last - lines.begin()), clip->x, clip->x + clip->w};
    }

    template<class Visit>
    void visitRuns(size_t row, const Slice& slice, Visit visit) const {
        auto begin = runs.begin() + firstRun[row];
        const auto end = runs.begin() + firstRun[row + 1];
        if (slice.left > lines[row].x) begin = std::lower_bound(begin, end, slice.left,
            [](const Run& r, double x) { return r.x + r.width < x; });
        for (; begin != end && begin->x <= slice.right; ++begin) visit(*begin);
    }

    ExglRect caret(size_t i, Position pos) const noexcept {
        const auto& row = lines[i];
        const auto byte = std::min(pos.byte, row.end);
        const bool trailing = byte == row.end || (byte != row.start && pos.trailing);
        for (size_t k = firstRun[i]; k < firstRun[i + 1]; ++k) {
            const auto& run = runs[k];
            if (trailing ? (run.start < byte && byte <= run.end) : (run.start <= byte && byte < run.end))
                return {x(run, boundary(run, {byte, trailing})), row.y, 1., row.height};
        }
        return {row.x, row.y, 1., row.height};
    }

    Position hit(size_t row, double at) const noexcept {
        const size_t begin = firstRun[row], end = firstRun[row + 1];
        if (begin == end) return {lines[row].start, false};
        const auto next = std::upper_bound(runs.begin() + begin, runs.begin() + end, at,
            [](double value, const Run& run) { return value < run.x; });
        const auto& r = next == runs.begin() + begin ? *next : *(next - 1);
        const double logical = r.rtl ? r.width - (at - r.x) : at - r.x;
        const size_t i = exTextNearestIndex(r.positions, logical);
        return {r.start + r.offsets[i], i + 1 == r.offsets.size()};
    }
};

bool ExTextLayout::Block::layout(ExglCtx* gc, std::string_view text, const ExglRect& box, const Options& options) {
    return layoutRows(gc, text, box, options, nullptr, 0.);
}

bool ExTextLayout::Block::layoutRows(ExglCtx* gc, std::string_view text, const ExglRect& box,
                                    const Options& options, const std::vector<size_t>* starts, double tabOrigin) {
    if (!gc || gc->error != ExglStatus::Ok || !gc->font || !(gc->fontSize > 0.) || !std::isfinite(gc->fontSize)) {
        data.reset();
        return false;
    }
    if (!starts && data && data->matches(gc, text, box, options)) return true;
    data.reset();
    const auto fe = gc->fontExtents();
    auto result = std::make_shared<Data>();
    result->margin = 3. * gc->fontSize;
    const auto shape = [&](ExTextPlan::Run& run, std::string_view part, bool keep) {
        ExTextLayout line;
        // Keep the paragraph's original boundaries even at a directional split.
        line.offsets.swap(run.offsets);
        if (!line.shapeRun(gc, part, run.tabWidth, options.cellWidth, run.rtl, &result->margin)) return false;
        line.offsets.swap(run.offsets);
        line.runMetrics(gc, run.height, run.descent, run.rtl, result->margin);
        run.width = line.width();
        run.positions = std::move(line.positions);
        if (keep) {
            result->glyphs.resize(run.slot);
            result->glyphs.push_back(std::move(line.glyphs));
        }
        return true;
    };
    if (!result->layout(text, box, options, fe.height, fe.descent, shape, starts, tabOrigin)) return false;
    result->glyphs.resize(result->runs.size());
    size_t i = 0;
    for (const auto& row : result->lines) {
        result->firstRun.push_back(i);
        while (i < result->runs.size() && result->runs[i].start < row.end) ++i;
    }
    result->firstRun.push_back(i);
    result->text = text;
    result->face = gc->font;
    result->pixels = gc->fontSize;
    result->revision = exTextFontRevision();
    result->box = box;
    result->options = options;
    data = std::move(result);
    return true;
}

size_t ExTextLayout::Block::lineCount() const noexcept { return data ? data->lines.size() : 0; }
const ExTextLayout::Block::Line& ExTextLayout::Block::line(size_t i) const {
    if (!data) throw std::out_of_range("ExTextLayout::Block::line");
    return data->lines.at(i);
}
double ExTextLayout::Block::width() const noexcept { return data ? data->width : 0.; }
double ExTextLayout::Block::height() const noexcept { return data ? data->height : 0.; }

void ExTextLayout::Block::draw(ExglCtx* gc, double dx, double dy, const std::vector<Style>& styles) const {
    if (!data || !gc || gc->error != ExglStatus::Ok || gc->font != data->face || gc->fontSize != data->pixels) return;
    Data::Slice slice{0, data->lines.size()};
    const auto& m = gc->getMatrix();
    if (gc->target && m.isTranslation()) {
        // EXGL transforms glyph origins, but masks stay at device resolution.
        // For other transforms leave clipping to the rasterizer.
        double left, top, right, bottom;
        gc->clipExtents(left, top, right, bottom);
        if (left >= right || top >= bottom) return;
        if (data->lines.size() > 4) {
            const double margin = 3. * data->pixels;
            const ExglRect clip(left - dx - data->margin, top - dy - margin,
                                right - left + 2. * data->margin, bottom - top + 2. * margin);
            slice = data->visible(&clip);
        } else {
            slice.left = left - dx - data->margin;
            slice.right = right - dx + data->margin;
        }
    }
    for (size_t i = slice.first; i < slice.last; ++i) {
        data->visitRuns(i, slice, [&](const ExTextPlan::Run& run) {
            const double origin = run.rtl ? run.x + run.width : run.x;
            const Paint paint{run, styles, run.rtl ? origin - slice.right : slice.left - origin,
                                          run.rtl ? origin - slice.left : slice.right - origin};
            data->glyphs[run.slot].drawRun(gc, run.x + dx, run.baseline + dy, run.positions, &paint);
        });
    }
}

size_t ExTextLayout::Block::lineAt(Position pos) const noexcept {
    if (!data) return 0;
    const auto& rows = data->lines;
    const auto next = std::upper_bound(rows.begin(), rows.end(), pos.byte,
        [](size_t value, const Line& row) { return value < row.start; });
    const auto i = static_cast<size_t>(next - rows.begin() - 1);
    return i && pos.trailing && rows[i - 1].end == pos.byte ? i - 1 : i;
}

ExTextLayout::Block::Position ExTextLayout::Block::hitTest(double x, double y) const noexcept {
    if (!data) return {};
    const auto& rows = data->lines;
    const auto next = std::upper_bound(rows.begin(), rows.end(), y,
        [](double value, const Line& row) { return value < row.y; });
    size_t i = next == rows.begin() ? 0 : static_cast<size_t>(next - rows.begin() - 1);
    if (i + 1 < rows.size() && y > (rows[i].y + rows[i].height + rows[i + 1].y) * .5) ++i;
    return data->hit(i, x);
}

ExglRect ExTextLayout::Block::caretRect(Position pos) const noexcept {
    return data ? data->caret(lineAt(pos), pos) : ExglRect(0, 0, 0, 0);
}

ExTextLayout::Block::Position ExTextLayout::Block::moveVisual(Position pos, int dir) const noexcept {
    if (!data || !dir) return pos;
    const auto i = lineAt(pos);
    const auto& row = data->lines[i];
    const bool left = dir < 0;
    const double x = data->caret(i, pos).x;
    const size_t begin = data->firstRun[i], end = data->firstRun[i + 1];
    for (size_t j = 0; j < end - begin; ++j) {
        const auto& r = data->runs[left ? end - 1 - j : begin + j];
        if (left ? r.x >= x : r.x + r.width <= x) continue;
        const double where = r.rtl ? r.width - (x - r.x) : x - r.x;
        const bool forward = left == r.rtl;
        auto it = forward ? std::upper_bound(r.positions.begin(), r.positions.end(), where + 1e-8)
                          : std::lower_bound(r.positions.begin(), r.positions.end(), where - 1e-8);
        if (forward) {
            if (it == r.positions.end()) continue;
        } else {
            if (it == r.positions.begin()) continue;
            --it;
        }
        const size_t n = static_cast<size_t>(it - r.positions.begin());
        return {r.start + r.offsets[n], forward};
    }
    if (left == row.rtl) {
        if (i + 1 < lineCount()) return {data->lines[i + 1].start, false};
    } else if (i) return {data->lines[i - 1].end, true};
    return pos;
}

std::vector<ExglRect> ExTextLayout::Block::selectionRects(size_t start, size_t end) const {
    std::vector<ExglRect> rects;
    collectSelection(start, end, nullptr, rects);
    return rects;
}

void ExTextLayout::Block::collectSelection(size_t start, size_t end, const ExglRect* clip,
                                            std::vector<ExglRect>& rects) const {
    rects.clear();
    if (!data || start == end) return;
    if (start > end) std::swap(start, end);
    const auto slice = data->visible(clip);
    const auto first = std::max(slice.first, lineAt({start, false}));
    for (size_t i = first; i < slice.last && data->lines[i].start < end; ++i) {
        const auto& row = data->lines[i];
        data->visitRuns(i, slice, [&](const ExTextPlan::Run& r) {
            if (r.end <= start || r.start >= end) return;
            const double a = Data::x(r, Data::boundary(r, {start, false}));
            const double b = Data::x(r, Data::boundary(r, {end, true}));
            if (a != b && std::max(a, b) >= slice.left && std::min(a, b) <= slice.right)
                rects.emplace_back(std::min(a, b), row.y, std::abs(b - a), row.height);
        });
        if (row.next > row.end && start < row.next && end > row.end) {
            const double x = row.rtl ? row.x - 1. : row.x + row.width;
            if (x + 1. >= slice.left && x <= slice.right) rects.emplace_back(x, row.y, 1., row.height);
        }
    }
}

void ExTextLayout::Block::collectMarkers(const std::vector<size_t>& bytes, const ExglRect* clip,
                                          std::vector<ExglRect>& rects) const {
    rects.clear();
    if (!data || bytes.empty()) return;
    const auto slice = data->visible(clip);
    for (size_t i = slice.first; i < slice.last; ++i) {
        const auto& row = data->lines[i];
        if (row.start > bytes.back()) break;
        if (row.next <= bytes.front()) continue;
        data->visitRuns(i, slice, [&](const ExTextPlan::Run& r) {
            if (r.end <= bytes.front() || r.start > bytes.back()) return;
            // Search the monotone logical advances, then intersect the
            // resulting byte range with the editor's sorted marker offsets.
            const double origin = r.rtl ? r.x + r.width : r.x;
            const double left = r.rtl ? origin - slice.right : slice.left - origin;
            const double right = r.rtl ? origin - slice.left : slice.right - origin;
            const auto begin = r.positions.begin(), end = r.positions.end() - 1;
            const auto a = left > 0. ? std::lower_bound(begin, end, left) : begin;
            const auto b = right < r.width ? std::upper_bound(a, end, right) : end;
            if (a == b) return;
            const size_t first = r.start + r.offsets[a - begin];
            const size_t last = r.start + r.offsets[b - begin];
            auto it = std::lower_bound(bytes.begin(), bytes.end(), first);
            for (; it != bytes.end() && *it < last; ++it) {
                const auto index = Data::boundary(r, {*it, false});
                rects.emplace_back(Data::x(r, index), row.y, 1., row.height);
            }
        });
        // A space consumed by a soft wrap belongs to the separator, not a run.
        if (row.next > row.end) {
            const auto it = std::lower_bound(bytes.begin(), bytes.end(), row.end);
            if (it != bytes.end() && *it < row.next) {
                const auto caret = data->caret(i, {*it, false});
                if (caret.x >= slice.left && caret.x <= slice.right) rects.push_back(caret);
            }
        }
    }
}
