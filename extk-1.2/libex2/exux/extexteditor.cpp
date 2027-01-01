/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "extexteditor.h"
#include "extextlayout_p.h"
#include "exbasic_p.h"
#include "exclipboard.h"
#include <exglfont.h>
#include <exglctx.h>
#include <exiconv.h>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cctype>
#include <map>
#include <utility>
#if defined(_MSC_VER) && !EXTK_USE_EXTERNAL_ICU
#include <icu.h>
#else
#include <unicode/ubrk.h>
#include <unicode/utext.h>
#endif

namespace {
constexpr int32 topPad = 8;
constexpr int32 barWidth = 12;
constexpr uint32 keyword = 0xff569cd6U;
constexpr uint32 literal = 0xffce9178U;
constexpr uint32 comment = 0xff6a9955U;

using Style = ExTextLayout::Block::Style;
enum class Mode { Code, Comment, Xml };

// Scan in logical order. Styles change the source color, never the shaping runs.
Mode lex(std::string_view text, Mode state, std::vector<Style>* spans) {
    size_t pos = 0;
    const auto wordChar = [](unsigned char c) { return std::isalnum(c) || c == '_'; };
    while (pos < text.size()) {
        const size_t start = pos;
        uint32 color = 0;
        if (state == Mode::Code) {
            if (text.substr(pos, 2) == "/*") { state = Mode::Comment; pos += 2; }
            else if (text.substr(pos, 4) == "<!--") { state = Mode::Xml; pos += 4; }
        }
        if (state != Mode::Code) {
            const std::string_view close = state == Mode::Xml ? "-->" : "*/";
            const auto at = text.find(close, pos);
            pos = at == text.npos ? text.size() : at + close.size();
            if (at != text.npos) state = Mode::Code;
            color = comment;
        } else if (text.substr(pos, 2) == "//") {
            pos = text.size();
            color = comment;
        } else {
            const unsigned char ch = text[pos++];
            if (ch == '"' || ch == '\'') {
                while (pos < text.size()) {
                    const unsigned char c = text[pos++];
                    if (c == ch) break;
                    if (c == '\\' && pos < text.size()) ++pos;
                }
                color = literal;
            } else if (spans && (wordChar(ch) || ch == '#')) {
                while (pos < text.size() && wordChar(text[pos])) ++pos;
                const auto word = text.substr(start, pos - start);
                static constexpr std::string_view words[] = {
                    "auto","bool","break","case","char","class","const","constexpr","continue","default",
                    "delete","do","double","else","enum","false","float","for","if","int","namespace",
                    "new","noexcept","nullptr","override","private","protected","public","return",
                    "static","struct","switch","template","this","true","using","void","while"
                };
                if (std::isdigit(ch)) color = 0xffb5cea8U;
                else if (ch == '#' || (start && text[start - 1] == '<') ||
                         (start >= 2 && text.substr(start - 2, 2) == "</") ||
                         std::find(std::begin(words), std::end(words), word) != std::end(words)) color = keyword;
                else if (pos < text.size() && text[pos] == '=') color = 0xff9cdcfeU;
                else if (pos < text.size() && text[pos] == '(') color = 0xffdcdcaaU;
            }
        }
        if (spans && color) spans->push_back({start, pos, color});
    }
    return state;
}

size_t wordBoundary(std::string_view text, size_t pos, bool forward) {
    UErrorCode err = U_ZERO_ERROR;
    std::unique_ptr<UBreakIterator, decltype(&ubrk_close)> it(
        ubrk_open(UBRK_WORD, "root", nullptr, 0, &err), ubrk_close);
    UText input = UTEXT_INITIALIZER;
    utext_openUTF8(&input, text.data(), static_cast<int64_t>(text.size()), &err);
    if (U_SUCCESS(err)) ubrk_setUText(it.get(), &input, &err);
    utext_close(&input);
    if (U_FAILURE(err)) return pos;
    int32 p = static_cast<int32>(pos);
    if (forward) {
        p = ubrk_following(it.get(), p);
        while (p != UBRK_DONE && ubrk_getRuleStatus(it.get()) < UBRK_WORD_NONE_LIMIT)
            p = ubrk_next(it.get());
        return p == UBRK_DONE ? text.size() : static_cast<size_t>(p);
    }
    while (p > 0) {
        p = ubrk_preceding(it.get(), p);
        if (p == UBRK_DONE) break;
        ubrk_next(it.get());
        if (ubrk_getRuleStatus(it.get()) >= UBRK_WORD_NONE_LIMIT) return static_cast<size_t>(p);
    }
    return 0;
}

// Very long one-directional lines need only a compact index of cell advances.
// Keep complete graphemes in each visible slice. BiDi lines keep the full plan.
struct CellIndex {
    std::vector<uint32> boundaries, cells, starts{0};
    size_t length = 0;

    size_t byte(size_t i) const noexcept { return boundaries.empty() ? i : boundaries[i]; }
    size_t index(size_t pos) const noexcept {
        if (boundaries.empty()) return std::min(pos, length);
        return std::upper_bound(boundaries.begin(), boundaries.end(), pos) - boundaries.begin() - 1;
    }
    size_t row(size_t i, bool trailing) const noexcept {
        return std::upper_bound(starts.begin(), starts.end(), i - (i && trailing)) - starts.begin() - 1;
    }
    size_t end(size_t part) const noexcept { return part + 1 == starts.size() ? length : starts[part + 1]; }
    size_t cell(size_t part, size_t i) const noexcept {
        return cells.empty() ? i - starts[part] : cells[i] - cells[starts[part]];
    }
    size_t hit(size_t part, double x) const noexcept {
        size_t a = starts[part], b = end(part);
        if (x <= 0.) return a;
        if (x >= cell(part, b)) return b;
        while (a + 1 < b) {
            const auto mid = a + (b - a) / 2;
            if (cell(part, mid) <= x) a = mid;
            else b = mid;
        }
        return x - cell(part, a) < cell(part, b) - x ? a : b;
    }

    void build(std::string_view s, bool wrap, int32 width, int32 tab) {
        length = s.size();
        if (!std::all_of(s.begin(), s.end(), [](unsigned char c) { return c < 128; })) {
            const auto bytes = exGraphemeBoundaries(s);
            if (bytes.empty()) return;
            // exGraphemeBoundaries limits byte offsets to INT32_MAX.
            boundaries.reserve(bytes.size());
            for (const size_t offset : bytes)
                boundaries.push_back(static_cast<uint32>(offset));
            length = bytes.size() - 1;
        }
        if (!boundaries.empty() || s.find('\t') != s.npos) cells.resize(length + 1);
        if (!wrap && cells.empty()) return;
        size_t space = 0;
        for (size_t i = 0; i < length;) {
            const auto first = starts.back();
            const char ch = s[byte(i)];
            const auto at = cell(starts.size() - 1, i);
            const size_t advance = ch == '\t' ? tab - at % tab :
                boundaries.empty() ? 1 : exGraphemeCells(s.substr(byte(i), byte(i + 1) - byte(i)));
            if (wrap && i > first && at + advance > size_t(width)) {
                if (space > first) i = space;
                starts.push_back(static_cast<uint32>(i));
                continue;
            }
            if (!cells.empty()) cells[i + 1] = cells[i] + static_cast<uint32>(advance);
            ++i;
            if (ch == ' ' || ch == '\t') space = i;
        }
    }
};

struct Thumb { int32 height, travel, y; };
Thumb scrollbar(int32 height, size_t count, size_t visible, size_t at) {
    const auto size = std::min<double>(height, std::max(22., double(height) * visible / count));
    const int32 travel = height - static_cast<int32>(size);
    return {height - travel, travel, count <= visible ? 0 :
        static_cast<int32>(travel * (double(std::min(at, count - visible)) / (count - visible)))};
}
} // namespace

struct ExTextEditor::Paragraph {
    Block block;
    std::vector<Style> styles;
    std::vector<size_t> spaces;
    std::unique_ptr<CellIndex> grid;
    std::string display;
    size_t offset = 0, baseRow = 0, baseCell = 0;
    int32 viewport = -1;
    bool styled = false;
    Mode state = Mode::Code;
    uint64 used = 0;
    size_t rows() const noexcept { return grid ? grid->starts.size() : std::max<size_t>(1, block.lineCount()); }
};

struct ExTextEditor::Layout {
    std::map<size_t, Paragraph> paragraphs;
    std::map<size_t, size_t> extra;
    std::vector<Mode> initial{Mode::Code};
    uint64 revision = 0, fontRevision = 0, clock = 0;
    ExglFontFace* face = nullptr;
    int32 width = 0, height = 0;
    // Unvisited lines count as one row until they enter the viewport.
    size_t before(size_t line) const {
        size_t count = line;
        for (auto& entry : extra) {
            if (entry.first >= line) break;
            count += entry.second;
        }
        return count;
    }
    Row at(size_t index) const {
        for (auto& entry : extra) {
            if (entry.first > index) break;
            if (entry.first + entry.second >= index) return {entry.first, index - entry.first};
            index -= entry.second;
        }
        return {index, 0};
    }

    void apply(const Document& doc) {
        if (revision == doc.revision()) return;
        const auto change = doc.lastChange();
        if (revision + 1 != doc.revision()) {
            paragraphs.clear();
            extra.clear();
            initial.resize(1);
        } else {
            const size_t first = change.firstLine;
            // Styles on later lines depend on the lexical state of this line.
            initial.resize(std::min(initial.size(), first + 1));
            const auto shift = [&](auto& table) {
                using Table = std::decay_t<decltype(table)>;
                Table moved;
                auto i = table.lower_bound(first);
                while (i != table.end()) {
                    auto node = table.extract(i++);
                    if (node.key() < first + change.removedLines) continue;
                    node.key() = node.key() - change.removedLines + change.addedLines;
                    moved.insert(std::move(node));
                }
                table.merge(moved);
            };
            shift(paragraphs);
            shift(extra);
        }
        revision = doc.revision();
    }
};

ExTextEditor::ExTextEditor() : doc(std::make_shared<Document>()), layout(std::make_unique<Layout>()) {
    fontSize = defaultFontSize;
    bg = 0xff1e1e1eU;
    fg = 0xffd4d4d4U;
    observeDocument();
}
ExTextEditor::~ExTextEditor() = default;

void ExTextEditor::attach(ExWidget* parent) {
    setFlags(Ex_FreeMemory | Ex_Selectable);
    uiInit(parent);
    setFlags(Ex_FocusRender, Ex_BitFalse);
    const bool ok = addListener(focusIn, Ex_CbGotFocus) && addListener(focusOut, Ex_CbLostFocus);
    exassert(ok);
    (void)ok;
}

ExTextEditor* ExTextEditor::create(ExWidget* parent) {
    auto* editor = new ExTextEditor;
    editor->attach(parent);
    return editor;
}

uint32 ExTextEditor::onFocus(ExWidget*, ExCbInfo* info) {
    typingUntil = 0;
    if (info->type == Ex_CbLostFocus && !preedit.empty()) textInput({ExTextInput::Cancel, {}});
    changed();
    return Ex_Continue;
}

void ExTextEditor::invalidate() {
    *layout = {};
    layout->revision = doc->revision();
    top.sub = 0;
    preferred = -1.;
}

void ExTextEditor::textStyleChanged() {
    const int32 size = std::clamp(fontSize > 0 ? fontSize : defaultFontSize, 9, 32);
    fontSize = size;
    cellWidth = (3 * size + 2) / 5;
    rowHeight = size + cellWidth;
    invalidate();
    changed();
}

void ExTextEditor::setEditorFontSize(int32 size) {
    const int32 row = distance(current());
    const bool visible = row >= 0 && row < visibleRows();
    setFontSize(std::clamp(size, 9, 32));
    if (visible) scrollToCaret();
    else scroll(0);
}

void ExTextEditor::setWrap(bool on) {
    if (wrap == on) return;
    wrap = on;
    left = 0;
    invalidate();
    scrollToCaret();
}

void ExTextEditor::setReadOnly(bool on) {
    if (on && !preedit.empty()) textInput({ExTextInput::Cancel, {}});
    readOnly = on;
    changed();
}

void ExTextEditor::setLineNumbers(bool on) {
    numbers = on;
    invalidate();
    scrollToCaret();
}

void ExTextEditor::setHighlight(bool on) {
    if (highlight == on) return;
    highlight = on;
    layout->initial.resize(1);
    for (auto& entry : layout->paragraphs) entry.second.styled = false;
    changed();
}

void ExTextEditor::setWhitespace(bool on) {
    if (whitespace == on) return;
    whitespace = on;
    for (auto& entry : layout->paragraphs) entry.second.styled = false;
    changed();
}

void ExTextEditor::setTabWidth(int32 cells) {
    tabSize = std::clamp(cells, 1, 32);
    invalidate();
    scrollToCaret();
}

void ExTextEditor::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    const bool resized = w != getW() || h != getH();
    ExBasic::setGeometry(x, y, w, h);
    if (resized) scrollToCaret();
}

ExTextEditor::View ExTextEditor::view() const noexcept { return {cursor, top.line, top.sub, left, trailing}; }

void ExTextEditor::observeDocument() {
    observer = std::make_shared<int>(0);
    doc->observe(observer, [this] {
        // A second view or the document owner may edit without dispatching a key here.
        typingUntil = 0;
        if (!preedit.empty()) {
            preedit.clear();
            invalidate();
        }
        const auto c = doc->lastChange();
        const auto adjust = [&](size_t pos) {
            if (pos < c.start) return pos;
            if (pos <= c.start + c.removedBytes) return boundary(c.start + c.addedBytes);
            return boundary(pos - c.removedBytes + c.addedBytes);
        };
        cursor = {adjust(cursor.anchor), adjust(cursor.caret)};
        if (top.line >= c.firstLine + c.removedLines)
            top.line = top.line - c.removedLines + c.addedLines;
        else if (top.line >= c.firstLine) top = {c.firstLine, 0};
        layout->apply(*doc);
        preferred = -1.;
        changed();
    });
}

void ExTextEditor::setDocument(std::shared_ptr<Document> value) {
    doc = value ? std::move(value) : std::make_shared<Document>();
    observeDocument();
    invalidate();
    restoreView({});
}

void ExTextEditor::restoreView(const View& state) {
    typingUntil = 0;
    if (!preedit.empty()) invalidate();
    preedit.clear();
    emptyMatch = std::string::npos;
    cursor = {boundary(state.cursor.anchor), boundary(state.cursor.caret)};
    trailing = state.trailing;
    top = {std::min(state.top, doc->lineCount() - 1), 0};
    left = wrap ? 0 : std::max(0, state.left);
    if (wrap) top.sub = std::min(state.sub, paragraph(top.line).rows() - 1);
    preferred = -1.;
    changed();
}

void ExTextEditor::setText(const std::string& s) {
    const auto rev = doc->revision();
    doc->reset(s);
    if (doc->revision() == rev) {
        if (onError) onError("Invalid text or document size.");
        return;
    }
    invalidate();
    restoreView({});
}

void ExTextEditor::newFile() { setText({}); }

bool ExTextEditor::loadFile(const std::string& file, std::string& err, const std::string& encoding) {
    const bool same = file == path() && !isDirty();
    const int32 row = same ? line() : 1, col = same ? column() : 1;
    const auto generation = doc->revision();
    if (!doc->loadFile(file, err, encoding)) return false;
    if (same && generation == doc->revision()) return true;
    invalidate();
    restoreView({});
    if (same) goTo(row, col);
    return true;
}

bool ExTextEditor::saveFile(const std::string& file, std::string& err, bool overwrite, const std::string& encoding) {
    if (!doc->saveFile(file, err, overwrite, encoding)) return false;
    changed();
    return true;
}

size_t ExTextEditor::boundary(size_t pos) const {
    if (pos >= text().size()) return text().size();
    return pos ? exNextGrapheme(text(), pos - 1) : 0;
}

void ExTextEditor::setSelection(size_t anchor, size_t caret) {
    cursor.anchor = boundary(anchor);
    move(boundary(caret), true);
}

std::string_view ExTextEditor::lineText(size_t n) const {
    const auto from = doc->lineStart(n);
    return std::string_view(text()).substr(from, doc->lineEnd(n) - from);
}

int32 ExTextEditor::line() const noexcept { return static_cast<int32>(doc->lineAt(cursor.caret)) + 1; }
int32 ExTextEditor::column() const {
    const auto row = doc->lineAt(cursor.caret);
    const auto s = lineText(row).substr(0, cursor.caret - doc->lineStart(row));
    if (s.size() > 4096 && preedit.empty()) {
        const auto& p = paragraph(row);
        if (p.grid) return int32(p.grid->index(s.size())) + 1;
    }
    if (std::all_of(s.begin(), s.end(), [](unsigned char c) { return c < 128; })) return int32(s.size()) + 1;
    return static_cast<int32>(exGraphemeBoundaries(s).size());
}

void ExTextEditor::goTo(int32 line, int32 column) {
    const size_t n = std::min<size_t>(std::max(1, line) - 1, doc->lineCount() - 1);
    if (column <= 1) { move(doc->lineStart(n), false); return; }
    if (preedit.empty() && lineText(n).size() > 4096) {
        const auto& p = paragraph(n);
        if (p.grid) {
            move(doc->lineStart(n) + p.grid->byte(std::min<size_t>(column - 1, p.grid->length)), false);
            return;
        }
    }
    const auto bytes = exGraphemeBoundaries(lineText(n));
    if (bytes.empty()) return;
    const auto i = std::min<size_t>(std::max(1, column) - 1, bytes.size() - 1);
    move(doc->lineStart(n) + bytes[i], false);
}

int32 ExTextEditor::visibleRows() const noexcept { return std::max(1, (getH() - topPad) / rowHeight); }
int32 ExTextEditor::gutter() const noexcept {
    if (!numbers) return 6;
    int32 width = 32 + 3 * cellWidth;
    for (size_t n = doc->lineCount(); n > 999; n /= 10) width += cellWidth;
    return width;
}
int32 ExTextEditor::columns() const noexcept { return std::max(1, (getW() - gutter() - barWidth - 3) / cellWidth); }
size_t ExTextEditor::displayOffset() const noexcept {
    return std::min(text().size(), preedit.empty() ? cursor.caret : start());
}

const ExTextEditor::Paragraph& ExTextEditor::paragraph(size_t n) const {
    auto& cache = *layout;
    auto* const gff = fontFace();
    const auto rev = exTextFontRevision();
    if (cache.face != gff || cache.fontRevision != rev || cache.width != columns() || cache.height != visibleRows()) {
        cache = {};
        cache.face = gff;
        cache.fontRevision = rev;
        cache.width = columns();
        cache.height = visibleRows();
        cache.revision = doc->revision();
    }
    cache.apply(*doc);
    Mode state = Mode::Code;
    if (highlight) {
        while (cache.initial.size() <= n)
            cache.initial.push_back(lex(lineText(cache.initial.size() - 1), cache.initial.back(), nullptr));
        state = cache.initial[n];
    }
    auto& entries = cache.paragraphs;
    auto found = entries.find(n);
    const auto textLine = lineText(n);
    const bool composing = !preedit.empty() && n == doc->lineAt(displayOffset());
    const auto page = std::max(8, visibleRows() + 2);
    const auto stripe = std::max(256, columns());
    const int32 viewport = wrap ? (n == top.line ? int32(top.sub) / page : 0) : left / stripe;
    if (found != entries.end()) {
        auto& old = found->second;
        if (old.styled && old.state == state && (!old.grid || old.viewport == viewport)) {
            old.used = ++cache.clock;
            return old;
        }
    }
    if (found == entries.end() && entries.size() >= size_t(std::max(96, visibleRows() * 3))) {
        const auto oldest = std::min_element(entries.begin(), entries.end(),
            [](const auto& a, const auto& b) { return a.second.used < b.second.used; });
        entries.erase(oldest);
    }
    auto& item = entries[n];
    item.used = ++cache.clock;
    item.state = state;
    std::string_view s = textLine;
    if (composing) {
        if (item.display.empty()) {
            item.display.assign(text(), doc->lineStart(n), start() - doc->lineStart(n));
            item.display += preedit;
            item.display.append(text(), end(), doc->lineEnd(doc->lineAt(end())) - end());
        }
        s = item.display;
    }
    if (item.viewport < 0 && s.size() > 4096 && !exTextNeedsBidi(s)) {
        item.grid = std::make_unique<CellIndex>();
        item.grid->build(s, wrap, columns(), tabSize);
    }
    if (item.grid) {
        const auto& grid = *item.grid;
        item.baseRow = wrap ? std::min(size_t(viewport) * page, item.rows() - 1) : 0;
        const auto first = wrap ? grid.starts[item.baseRow] : grid.hit(0, double(viewport) * stripe);
        const auto last = wrap ? grid.end(std::min(item.rows() - 1, item.baseRow + 2 * page)) :
                                grid.hit(0, double(viewport + 2) * stripe + 2);
        item.baseCell = grid.cell(item.baseRow, first);
        item.offset = grid.byte(first);
        if (highlight && item.offset) state = lex(s.substr(0, item.offset), state, nullptr);
        s = s.substr(item.offset, grid.byte(last) - item.offset);
        if (viewport != item.viewport) item.block = {};
    }
    item.viewport = viewport;
    item.styles.clear();
    item.spaces.clear();
    item.styled = true;
    if (highlight) lex(s, state, &item.styles);
    if (whitespace) {
        for (size_t i = 0; i < s.size(); ++i)
            if (s[i] == ' ' || s[i] == '\t') item.spaces.push_back(i);
    }
    if (item.block.lineCount()) return item;
    ExglCtx gc;
    gc.font = gff;
    gc.fontSize = fontPx();
    const auto fe = gff ? gc.fontExtents() : ExglFontExtents{};
    Block::Options opt;
    opt.cellWidth = cellWidth;
    opt.tabWidth = tabSize * cellWidth;
    opt.wrap = wrap ? Block::Wrap::PreferSpaces : Block::Wrap::NoWrap;
    opt.lineGap = std::max(0., rowHeight - fe.height);
    const ExglRect box(0., 0., double(columns() * cellWidth), double(rowHeight));
    if (item.grid) {
        std::vector<size_t> cuts;
        const auto& grid = *item.grid;
        for (size_t i = item.baseRow + 1; i < grid.starts.size(); ++i) {
            if (grid.byte(grid.starts[i]) >= item.offset + s.size()) break;
            cuts.push_back(grid.starts[i] - grid.starts[item.baseRow]);
        }
        opt.wrap = Block::Wrap::NoWrap;
        item.block.layoutRows(&gc, s, box, opt, &cuts, double(item.baseCell) * cellWidth);
    } else item.block.layout(&gc, s, box, opt);
    if (item.rows() > 1) cache.extra[n] = item.rows() - 1;
    else cache.extra.erase(n);
    return item;
}

ExTextEditor::Row ExTextEditor::step(Row row, int32 delta) const {
    const size_t last = doc->lineCount() - 1;
    row.line = std::min(last, row.line);
    if (!wrap && preedit.empty())
        return {size_t(std::clamp<int64>(int64(row.line) + delta, 0, int64(last))), 0};
    const size_t first = doc->lineAt(start()), finish = doc->lineAt(end());
    if (!preedit.empty() && row.line > first && row.line <= finish) row = {first, 0};
    row.sub = std::min(row.sub, paragraph(row.line).rows() - 1);
    int64 steps = int64(row.sub) + delta;
    while (steps < 0 && row.line > 0) {
        --row.line;
        if (!preedit.empty() && row.line == finish) row.line = first;
        steps += paragraph(row.line).rows();
    }
    while (steps >= int64(paragraph(row.line).rows())) {
        const auto next = (!preedit.empty() && row.line == first ? finish : row.line) + 1;
        if (next > last) return {row.line, paragraph(row.line).rows() - 1};
        steps -= paragraph(row.line).rows();
        row.line = next;
    }
    return {row.line, size_t(std::max<int64>(0, steps))};
}

ExTextEditor::Row ExTextEditor::current() const {
    const size_t n = doc->lineAt(displayOffset());
    if (!wrap) return {n, 0};
    const size_t byte = displayOffset() - doc->lineStart(n) + (preedit.empty() ? 0 : preeditCursor);
    const auto& p = paragraph(n);
    const bool last = preedit.empty() ? trailing : preeditCursor == preedit.size();
    const auto at = !preedit.empty() && last ? exNextGrapheme(p.display, byte - 1) : byte;
    return {n, p.grid ? p.grid->row(p.grid->index(at), last) : p.block.lineAt({at, last})};
}

int32 ExTextEditor::distance(Row row) const {
    if (!wrap && preedit.empty()) return int32(row.line) - int32(top.line);
    if (row.line < top.line || (row.line == top.line && row.sub < top.sub)) return -1;
    Row at = top;
    for (int32 i = 0; i < visibleRows(); ++i) {
        if (row.line == at.line && row.sub == at.sub) return i;
        at = step(at, 1);
    }
    return visibleRows();
}

ExTextEditor::Block::Position ExTextEditor::hit(Row row, double x) const {
    const auto& item = paragraph(row.line);
    const auto& b = item.block;
    const size_t from = doc->lineStart(row.line);
    if (item.grid) {
        const auto& grid = *item.grid;
        const auto i = grid.hit(row.sub, x / cellWidth);
        return {from + grid.byte(i), i == grid.end(row.sub)};
    }
    if (!b.lineCount())
        return {from + size_t(std::clamp(x / cellWidth + .5, 0., double(lineText(row.line).size()))), false};
    const auto& line = b.line(std::min(row.sub, b.lineCount() - 1));
    auto pos = b.hitTest(x, line.y + line.height * .5);
    pos.byte += from;
    return pos;
}

double ExTextEditor::caretX() const {
    const auto n = doc->lineAt(displayOffset());
    const size_t byte = displayOffset() - doc->lineStart(n);
    const auto& item = paragraph(n);
    if (item.grid) {
        const auto& grid = *item.grid;
        const bool last = preedit.empty() ? trailing : preeditCursor == preedit.size();
        size_t pos = preedit.empty() ? byte : byte + preeditCursor;
        if (!preedit.empty() && last) pos = exNextGrapheme(item.display, pos - 1);
        const auto index = grid.index(pos);
        return double(grid.cell(grid.row(index, last), index)) * cellWidth;
    }
    if (!item.block.lineCount()) return double(byte) * cellWidth;
    if (preedit.empty()) return item.block.caretRect({byte, trailing}).x;
    const size_t p = byte + preeditCursor;
    if (preeditCursor != preedit.size()) return item.block.caretRect({p, false}).x;
    return item.block.caretRect({exNextGrapheme(item.display, p - 1), true}).x;
}

ExRect ExTextEditor::textCursorRect() const {
    const ExRect rc(calcRect());
    const double x = rc.x + gutter() + caretX() - double(left) * cellWidth;
    return ExRect(int32(std::clamp(x, -32000., 32000.)),
        rc.y + topPad + std::clamp(distance(current()), -1, visibleRows()) * rowHeight, 2, rowHeight);
}

void ExTextEditor::scroll(int32 rows) {
    top = step(top, rows);
    top = step(step(top, visibleRows() - 1), 1 - visibleRows());
    changed();
}

void ExTextEditor::scrollToCaret() {
    const auto row = current();
    top = step(top, 0);
    const int32 where = distance(row);
    if (where < 0) top = row;
    if (where >= visibleRows()) top = step(row, 1 - visibleRows());
    const auto cell = int32(std::round(caretX() / cellWidth));
    left = wrap ? 0 : std::clamp(left, std::max(0, cell - columns() + 1), cell);
    scroll(0);
}

void ExTextEditor::move(size_t pos, bool extend, bool last) {
    if (!preedit.empty()) {
        preedit.clear();
        invalidate();
    }
    typingUntil = 0;
    cursor.caret = std::min(pos, text().size());
    if (!extend) cursor.anchor = cursor.caret;
    trailing = last;
    preferred = -1.;
    emptyMatch = std::string::npos;
    scrollToCaret();
}

void ExTextEditor::edited() {
    if (!preedit.empty()) {
        preedit.clear();
        invalidate();
    }
    layout->apply(*doc);
    move(cursor.caret, true);
    const auto life = lifetime();
    auto notify = onEdit;
    if (notify) notify();
    if (!life.expired()) emit(ExEvent::Change, 0);
}

bool ExTextEditor::replace(size_t a, size_t b, std::string_view value) {
    if (readOnly) return false;
    const auto rev = doc->revision();
    Cursor after;
    if (!doc->replace(a, b, value, cursor, after)) {
        if (onError) onError("Invalid text, range or document size.");
        return false;
    }
    cursor = after;
    if (rev != doc->revision()) edited();
    else move(cursor.caret, false);
    return true;
}

void ExTextEditor::undo() {
    Cursor after;
    if (!readOnly && doc->undo(after)) {
        cursor = after;
        edited();
    }
}
void ExTextEditor::redo() {
    Cursor after;
    if (!readOnly && doc->redo(after)) {
        cursor = after;
        edited();
    }
}

void ExTextEditor::indent(bool outdent) {
    const size_t a = start(), b = end();
    if (a == b && !outdent) {
        const int32 cell = int32(caretX() / cellWidth);
        replace(a, b, std::string(tabSize - cell % tabSize, ' '));
        return;
    }
    const auto first = doc->lineAt(a), last = doc->lineAt(b > a ? b - 1 : b);
    const auto from = doc->lineStart(first), until = doc->lineEnd(last);
    std::string block;
    for (size_t i = first; i <= last; ++i) {
        size_t begin = doc->lineStart(i);
        const size_t stop = i == last ? until : doc->lineStart(i + 1);
        if (!outdent) block.append(tabSize, ' ');
        else if (begin < stop && text()[begin] == '\t') ++begin;
        else while (begin < stop && begin - doc->lineStart(i) < size_t(tabSize) && text()[begin] == ' ') ++begin;
        block.append(text(), begin, stop - begin);
    }
    const auto life = lifetime();
    if (!replace(from, until, block) || life.expired()) return;
    if (a == b) move(a - std::min(a - from, until - from - block.size()), false);
    else setSelection(from, from + block.size());
}

void ExTextEditor::paste() {
    auto* window = getWindow();
    if (readOnly || !window) return;
    const auto weak = std::weak_ptr<Document>(doc);
    const auto life = lifetime();
    const auto rev = doc->revision();
    const bool focused = getFlags(Ex_Focused);
    ExClipboard::readText(*window, [this, life, weak, rev, saved = cursor, focused](const std::string& s) {
        if (life.expired() || weak.lock() != doc || doc->revision() != rev || readOnly || !preedit.empty() ||
            (focused && !getFlags(Ex_Focused)) || saved.anchor != cursor.anchor || saved.caret != cursor.caret) return;
        if (!s.empty()) replace(start(), end(), s);
    });
}

bool ExTextEditor::textInput(const ExTextInput& input) {
    typingUntil = 0;
    if (input.type == ExTextInput::Cancel) {
        if (!preedit.empty()) move(cursor.caret, true, trailing);
        return true;
    }
    if (readOnly || !exValidUtf8(input.text) || input.text.find('\0') != std::string::npos) return false;
    if (input.type == ExTextInput::Preedit) {
        if (input.text.size() > 1024 * 1024 || input.text.find_first_of("\r\n") != std::string::npos) return false;
        if (preedit != input.text) {
            const auto n = doc->lineAt(start());
            layout->paragraphs.erase(n);
            layout->extra.erase(n);
            preedit = input.text;
        }
        preeditCursor = std::min(input.cursor, preedit.size());
        scrollToCaret();
        return true;
    }
    if (!preedit.empty()) move(cursor.caret, true);
    return input.text.empty() || replace(start(), end(), input.text);
}

bool ExTextEditor::key(const ExKey& k) {
    if (k.code == ExKeyCode::Char && !k.text.empty()) {
        // Only adjacent printable character keys form a typing group. IME
        // commits, paste, selection replacement and navigation break the group.
        if (!readOnly && preedit.empty() && start() == end() && k.text.size() == 1 &&
            k.text[0] > ' ' && k.text[0] < 127) {
            const auto now = uint64(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count());
            Cursor after = cursor;
            if (!doc->type(cursor.caret, k.text, after, typingUntil && now <= typingUntil)) {
                if (onError) onError("Document size limit reached.");
                return false;
            }
            cursor = after;
            const auto life = lifetime();
            const auto revision = doc->revision();
            edited();
            if (!life.expired() && doc->revision() == revision && cursor.caret == after.caret)
                typingUntil = now + 1000;
            return true;
        }
        return textInput({ExTextInput::Commit, k.text});
    }
    typingUntil = 0;
    if (k.mods & ExModAlt) return false;
    if (!preedit.empty()) {
        if (k.code == ExKeyCode::Escape) return textInput({ExTextInput::Cancel, {}});
        return true;
    }
    const bool ctrl = (k.mods & ExModCtrl) != 0, shift = (k.mods & ExModShift) != 0;
    const size_t p = cursor.caret, a = start(), b = end();
    const auto row = doc->lineAt(p);
    if (ctrl && k.code == ExKeyCode::Char) {
        switch (k.ch) {
            case U'a': setSelection(0, text().size()); break;
            case U'x':
            case U'c':
                if (a < b && getWindow() && ExClipboard::writeText(*getWindow(), text().substr(a, b - a))
                    && k.ch == U'x') replace(a, b, "");
                break;
            case U'v': paste(); break;
            case U'z': shift ? redo() : undo(); break;
            case U'y': redo(); break;
            default: return false;
        }
        return true;
    }
    switch (k.code) {
        case ExKeyCode::Return: {
            const size_t from = doc->lineStart(doc->lineAt(a));
            const size_t until = std::min(a, text().find_first_not_of(" \t", from));
            replace(a, b, doc->newline() + text().substr(from, until - from));
            break;
        }
        case ExKeyCode::Tab:
            if (readOnly) return false;
            indent(shift);
            break;
        case ExKeyCode::Delete:
            replace(a, a < b ? b : ctrl ? wordBoundary(text(), p, true) : exNextGrapheme(text(), p), "");
            break;
        case ExKeyCode::BackSpace:
            replace(a < b ? a : ctrl ? wordBoundary(text(), p, false) : exPrevGrapheme(text(), p), b, "");
            break;
        case ExKeyCode::Left:
        case ExKeyCode::Right: {
            const bool right = k.code == ExKeyCode::Right;
            if (ctrl) move(wordBoundary(text(), p, right), shift);
            else if (!shift && a < b) move(right ? b : a, false);
            else {
                const auto& item = paragraph(row);
                if (item.grid || !item.block.lineCount()) {
                    if (wrap && item.grid) {
                        const auto& grid = *item.grid;
                        const auto i = grid.index(p - doc->lineStart(row));
                        if (i && i < grid.length && right == trailing && grid.row(i, true) != grid.row(i, false)) {
                            move(p, shift, !trailing);
                            break;
                        }
                    }
                    move(right ? exNextGrapheme(text(), p) : exPrevGrapheme(text(), p), shift, right);
                    break;
                }
                const size_t from = doc->lineStart(row);
                const auto pos = item.block.moveVisual({p - from, trailing}, right ? 1 : -1);
                if (from + pos.byte != p || pos.trailing != trailing) move(from + pos.byte, shift, pos.trailing);
                else if (right != item.block.line(current().sub).rtl) {
                    if (row + 1 < doc->lineCount()) move(doc->lineStart(row + 1), shift);
                } else if (row) move(doc->lineEnd(row - 1), shift, true);
            }
            break;
        }
        case ExKeyCode::Home:
        case ExKeyCode::End: {
            const bool home = k.code == ExKeyCode::Home;
            if (ctrl) move(home ? 0 : text().size(), shift);
            else {
                const auto at = current();
                const auto& item = paragraph(row);
                if (item.grid) {
                    const auto& grid = *item.grid;
                    const auto i = home ? grid.starts[at.sub] : grid.end(at.sub);
                    move(doc->lineStart(row) + grid.byte(i), shift, !home);
                } else if (!item.block.lineCount())
                    move(home ? doc->lineStart(row) : doc->lineEnd(row), shift);
                else {
                    const auto& ln = item.block.line(at.sub);
                    move(doc->lineStart(row) + (home ? ln.start : ln.end), shift, !home);
                }
            }
            break;
        }
        case ExKeyCode::Up:
        case ExKeyCode::Down:
        case ExKeyCode::PageUp:
        case ExKeyCode::PageDown: {
            const bool up = k.code == ExKeyCode::Up || k.code == ExKeyCode::PageUp;
            const bool page = k.code == ExKeyCode::PageUp || k.code == ExKeyCode::PageDown;
            const double x = preferred < 0 ? caretX() : preferred;
            const auto pos = hit(step(current(), (up ? -1 : 1) * (page ? visibleRows() : 1)), x);
            move(pos.byte, shift, pos.trailing);
            preferred = x;
            break;
        }
        case ExKeyCode::Escape:
            if (a == b) return false;
            move(p, false);
            break;
        default: return false;
    }
    return true;
}

uint32 ExTextEditor::onInput(ExCbInfo* info) {
    const bool press = info->type == Ex_CbButPress;
    const bool release = info->type == Ex_CbButRelease;
    if (!info->exmsg || (!press && !release && info->type != Ex_CbPtrMove)) return Ex_Continue;
    if (!press && getWindow()->getCapture() != this) return Ex_Continue;
    if (press && !preedit.empty()) textInput({ExTextInput::Cancel, {}});
    const int32 x = localX(info), y = localY(info);
    const size_t count = layout->before(doc->lineCount());
    const auto thumb = scrollbar(getH(), count, visibleRows(), layout->before(top.line) + top.sub);
    if (press) {
        captureBegin();
        scrollGrip = -1;
        if (x >= getW() - barWidth && thumb.travel > 0)
            scrollGrip = y >= thumb.y && y < thumb.y + thumb.height ? y - thumb.y : thumb.height / 2;
    }
    if (!(info->exmsg->flag & Ex_PtrCancelled)) {
        if (scrollGrip >= 0) {
            if (thumb.travel > 0 && count > size_t(visibleRows())) {
                const int32 at = std::clamp(y - scrollGrip, 0, thumb.travel);
                top = layout->at(uint64(at) * (count - visibleRows()) / thumb.travel);
                scroll(0);
            }
        } else {
            const auto row = step(top, y < 0 ? -1 : (y - topPad) / rowHeight);
            const auto pos = hit(row, x < gutter() ? 0. : double(left) * cellWidth + x - gutter());
            move(pos.byte, !press || (info->exmsg->wParam & Ex_PtrModShift), pos.trailing);
        }
    }
    if (release) {
        captureEnd();
        scrollGrip = -1;
    }
    return Ex_Continue;
}

namespace {
void editorSource(ExglCtx* gc, uint32 argb) {
    gc->setSourceRgba(FD8V((argb >> 16) & 255U), FD8V((argb >> 8) & 255U),
                         FD8V(argb & 255U), FD8V(argb >> 24));
}

std::pair<size_t, size_t> brackets(std::string_view text, size_t caret) {
    constexpr std::string_view pairs = "()[]{}";
    const auto none = std::make_pair(text.npos, text.npos);
    if (caret >= text.size() || pairs.find(text[caret]) == pairs.npos) {
        if (!caret || caret > text.size()) return none;
        --caret;
    }
    const size_t i = pairs.find(text[caret]);
    if (i == pairs.npos) return none;
    const int dir = i % 2 ? -1 : 1;
    int depth = 1;
    for (size_t p = caret + dir; p < text.size() && std::abs(int64(p) - int64(caret)) <= 65536; p += dir) {
        if (text[p] == pairs[i]) ++depth;
        if (text[p] == pairs[i ^ 1] && !--depth) return {caret, p};
    }
    return none;
}
} // namespace

void ExTextEditor::paint(ExglCtx& gl, const ExglCtx::Rect& rc) {
    paintFrame(gl, rc);
    auto* const gc = &gl;
    auto* const gff = fontFace();
    if (!gff) return;
    gc->save();
    gc->setFontFace(gff);
    gc->setFontSize(fontPx());
    const int32 margin = gutter();
    const double x = rc.x + margin - double(left) * cellWidth;
    const size_t active = doc->lineAt(displayOffset());
    const auto pair = highlight && preedit.empty() && start() == end() ?
        brackets(text(), displayOffset()) : std::make_pair(text().npos, text().npos);
    Row at = step(top, 0);
    const int32 width = std::max(1, getW() - margin - barWidth);
    std::vector<ExglRect> spans;
    const auto& m = gc->getMatrix();
    const bool limit = gc->target && m.isTranslation() &&
                       (whitespace || start() != end() || pair.first != text().npos || !preedit.empty());
    ExglBox viewport;
    bool haveViewport = false;
    for (int32 visible = 0; visible <= visibleRows();) {
        const auto& p = paragraph(at.line);
        const auto& block = p.block;
        const double y = rc.y + topPad + (visible - int32(at.sub)) * rowHeight;
        const double dx = x + double(p.baseCell) * cellWidth;
        const double sliceY = y + double(p.baseRow) * rowHeight;
        const auto from = doc->lineStart(at.line) + p.offset;
        const auto stop = doc->lineEnd(at.line);
        const bool composing = at.line == active && !preedit.empty();
        if (block.lineCount()) {
            const auto& first = block.line(0);
            const double dy = sliceY + (rowHeight - first.height) * .5;
            if (at.line == active && start() == end())
                gl.fill_rect_rgba({rc.x, y + current().sub * rowHeight, rc.w, double(rowHeight)}, toColor(0xff282828U));
            if (numbers && !at.sub) {
                const auto s = std::to_string(at.line + 1);
                editorSource(gc, at.line == active ? 0xffc6c6c6U : 0xff858585U);
                gc->drawText(s.c_str(), rc.x + margin - 16 - s.size() * cellWidth, dy + first.baseline);
            }
            gc->save();
            gc->newPath();
            gc->rectangle(rc.x + margin, rc.y + topPad, width, std::max(0., rc.h - topPad));
            gc->clip();
            // All paragraphs share the same device clip. Selection and IME
            // use the editor row height, while dots follow the font metrics.
            ExglRect bounds;
            const ExglRect* clip = nullptr;
            if (limit) {
                if (!haveViewport) {
                    gc->clipExtents(viewport.l, viewport.t, viewport.r, viewport.b);
                    haveViewport = true;
                }
                const double pad = cellWidth * .5 + 2.;
                bounds.set(viewport.l - dx - pad, viewport.t - std::max(sliceY, dy) - rowHeight - 2.,
                           viewport.r - viewport.l + pad + 2.,
                           viewport.b - viewport.t + std::abs(dy - sliceY) + rowHeight + 4.);
                if (viewport.l >= viewport.r || viewport.t >= viewport.b) bounds.w = 0.;
                clip = &bounds;
            }
            if (preedit.empty() && start() < end() && start() <= stop && end() > from) {
                const auto a = std::max(from, start()) - from, b = std::min(end(), stop) - from;
                block.collectSelection(a, b, clip, spans);
                for (const auto& r : spans)
                    gl.fill_rect_rgba({dx + r.x, sliceY + r.y, r.w, double(rowHeight)}, toColor(0xff264f78U));
                if (end() > stop && block.line(block.lineCount() - 1).end >= stop - from) {
                    auto r = block.caretRect({stop - from, true});
                    gl.fill_rect_rgba({dx + r.x, sliceY + r.y, double(cellWidth), double(rowHeight)}, toColor(0xff264f78U));
                }
            }
            for (size_t pos : {pair.first, pair.second}) {
                if (pos >= from && pos < stop) {
                    block.collectSelection(pos - from, pos - from + 1, clip, spans);
                    for (const auto& r : spans)
                        gl.fill_rect_rgba({dx + r.x, sliceY + r.y, r.w, double(rowHeight)}, toColor(0xff46565bU));
                }
            }
            editorSource(gc, textColor());
            block.draw(gc, dx, dy, p.styles);
            if (!p.spaces.empty()) {
                block.collectMarkers(p.spaces, clip, spans);
                for (const auto& r : spans)
                    gl.fill_rect_rgba({dx + r.x + cellWidth * .5, dy + r.y + r.h * .5, 2., 2.}, toColor(0xff838383U));
            }
            if (at.line == active && getFlags(Ex_Focused)) {
                if (composing) {
                    const auto a = std::max(start(), from) - from;
                    const auto b = std::max(start() + preedit.size(), from) - from;
                    block.collectSelection(a, b, clip, spans);
                    for (const auto& r : spans)
                        gl.fill_rect_rgba({dx + r.x, sliceY + r.y + rowHeight - 2., r.w, 1.}, toColor(0xff4fc1ffU));
                }
                gl.fill_rect_rgba({x + caretX(), y + current().sub * rowHeight + 1., 2., rowHeight - 2.},
                                  toColor(0xffaeafadU));
            }
            gc->restore();
        }
        visible += int32(p.rows() - at.sub);
        at = {(composing ? doc->lineAt(end()) : at.line) + 1, 0};
        if (at.line >= doc->lineCount()) break;
    }
    const auto thumb = scrollbar(getH(), layout->before(doc->lineCount()), visibleRows(),
                                 layout->before(top.line) + top.sub);
    if (thumb.travel > 0)
        gl.fill_rect_rgba({rc.x + rc.w - barWidth, rc.y + thumb.y, double(barWidth), double(thumb.height)},
                          toColor(0xff484848U));
    gc->restore();
}
