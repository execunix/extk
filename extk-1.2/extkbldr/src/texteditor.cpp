/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "texteditor.h"
#include "workfiles.h"
#include "editorstyle.h"
#include <explat.h>
#include <exproject_p.h>
#include <extextlayout.h>

#include <algorithm>
#include <cctype>
#include <string_view>
#include <utility>

namespace {

constexpr int32 tabSize = 4;
constexpr int32 topPad = 8;
constexpr int32 barWidth = 12;
constexpr char utf8Bom[] = "\xef\xbb\xbf";

// A row is indexed once per operation. For ASCII rows a byte already is
// a grapheme, so no break table is needed. Tab stops use the document grid.
class Row {
public:
    explicit Row(std::string_view value) : text(value) {
        if (std::any_of(text.begin(), text.end(), [](unsigned char c) { return c >= 0x80; })) {
            breaks = exGraphemeBoundaries(text);
        }
    }

    size_t length() const noexcept { return breaks.empty() ? text.size() : breaks.size() - 1; }
    size_t byte(size_t i) const noexcept { return breaks.empty() ? i : breaks[i]; }

    int32 advance(int32 cell, size_t i) const noexcept {
        if (text[byte(i)] == '\t') return cell + tabSize - cell % tabSize;
        return cell + exGraphemeCells(text.substr(byte(i), byte(i + 1) - byte(i)));
    }

    int32 cellAt(size_t end) const noexcept {
        int32 cell = 0;
        for (size_t i = 0; i < length() && byte(i + 1) <= end; ++i) cell = advance(cell, i);
        return cell;
    }

private:
    std::string_view text;
    std::vector<size_t> breaks;
};

int32 cellOf(std::string_view s, size_t start, size_t end) {
    return Row(s.substr(start, end - start)).cellAt(end - start);
}

struct Thumb {
    int32 height;
    int32 travel;
    int32 y;
};

Thumb scrollbar(int32 height, int32 rows, int32 visible, int32 top) noexcept {
    const int32 size = std::min(height, std::max(22, static_cast<int32>(int64(height) * visible / rows)));
    const int32 travel = height - size;
    return {size, travel, static_cast<int32>(int64(top) * travel / std::max(1, rows - visible))};
}

} // namespace

uint32 TextEditor::onFocus(ExWidget*, ExCbInfo* info) {
    if (info->type == Ex_CbLostFocus && !preedit.empty()) {
        preedit.clear();
        reveal();
    }
    changed();
    return Ex_Continue;
}

TextEditor* TextEditor::create(ExWidget* parent) {
    auto* editor = new TextEditor();
    editor->setFlags(Ex_FreeMemory | Ex_Selectable);
    editor->uiInit(parent);
    editor->setBg(EditorStyle::cDesign);
    editor->setEditorFontSize(defaultFontSize);
    editor->setFlags(Ex_FocusRender, Ex_BitFalse); // caret instead of the button focus ring
    const bool attached = editor->addListener(editor->focusIn, Ex_CbGotFocus) &&
                          editor->addListener(editor->focusOut, Ex_CbLostFocus);
    exassert(attached);
    return editor;
}

void TextEditor::setEditorFontSize(int32 size) {
    size = std::clamp(size, 9, 32);
    if (getFontSize() == size) return;
    const int32 row = rowOf(cursor.caret);
    const bool caretVisible = row >= top && row < top + visibleRows();
    setFontSize(size);
    // Snap the 0.6 em monospace grid to whole pixels for drawing and hit testing.
    cellWidth = (3 * size + 2) / 5;
    rowHeight = size + cellWidth;
    if (caretVisible) {
        left = 0;
        reveal();
    } else {
        scroll(0); // keep the first visible line when reading away from the caret
    }
}

void TextEditor::reset() {
    preedit.clear();
    original = buffer;
    const size_t lf = buffer.find('\n');
    newline = lf != std::string::npos && lf > 0 && buffer[lf - 1] == '\r' ? "\r\n" : "\n";
    edits.clear();
    applied = historyBytes = 0;
    cursor = {};
    top = left = 0;
    preferredCell = scrollGrip = -1;
    indexLines();
    changed();
}

void TextEditor::newFile() {
    file.clear();
    buffer.clear();
    bom = false;
    reset();
}

bool TextEditor::loadFile(const std::string& path, std::string& err) {
    std::string content;
    if (!readWorkText(path, content, err)) return false;
    const bool nextBom = content.compare(0, 3, utf8Bom) == 0;
    if (nextBom) content.erase(0, 3);
    // A designer save can leave the source unchanged. Keep the selection,
    // viewport and undo history when the exact bytes still match.
    const bool refresh = path == file && !isDirty();
    if (refresh && nextBom == bom && content == original) return true;
    const int32 row = refresh ? line() : 1;
    const int32 col = refresh ? column() : 1;
    file = path;
    bom = nextBom;
    buffer = std::move(content);
    reset();
    if (refresh) goTo(row, col);
    return true;
}

bool TextEditor::saveFile(const std::string& path, std::string& err, bool overwrite) {
    const std::string& target = path.empty() ? file : path;
    if (target.empty() || !isWorkText(target) || target.find_first_of("\t\r\n") != std::string::npos) {
        err = "저장할 파일 이름을 지정하세요.";
        return false;
    }
    const std::string prefix = bom ? utf8Bom : "";
    const bool same = sameWorkFile(file, target);
    if (same || (overwrite && exFileExists(target))) {
        std::string disk;
        if (!readWorkText(target, disk, err)) return false;
        if (same && disk != prefix + original) {
            err = "파일이 외부에서 변경되었습니다. 다른 이름으로 저장하세요.";
            return false;
        }
    }
    const auto write = same || overwrite ? exWriteTextFile : exCreateTextFile;
    if (!write(target, prefix + buffer, err)) return false;
    file = target;
    original = buffer;
    changed();
    return true;
}

void TextEditor::indexLines() {
    lines.assign(1, 0);
    size_t pos = 0;
    while ((pos = buffer.find('\n', pos)) != std::string::npos) lines.push_back(++pos);
}

int32 TextEditor::rowOf(size_t offset) const noexcept {
    return static_cast<int32>(std::upper_bound(lines.begin(), lines.end(), offset) - lines.begin()) - 1;
}

size_t TextEditor::endOf(int32 row) const noexcept {
    return row + 1 < static_cast<int32>(lines.size()) ? exPrevGrapheme(buffer, lines[row + 1]) : buffer.size();
}

int32 TextEditor::line() const noexcept {
    return rowOf(cursor.caret) + 1;
}

int32 TextEditor::column() const {
    const size_t start = lines[rowOf(cursor.caret)];
    return static_cast<int32>(Row(std::string_view(buffer).substr(start, cursor.caret - start)).length()) + 1;
}

int32 TextEditor::visibleRows() const noexcept {
    return std::max(1, (getH() - topPad) / rowHeight);
}

int32 TextEditor::gutter() const noexcept {
    int32 width = 32 + 3 * cellWidth;
    for (size_t n = lines.size(); n > 999; n /= 10) width += cellWidth;
    return width;
}

size_t TextEditor::offsetAt(int32 row, float64 cell) const {
    const size_t start = lines[row];
    const Row grid(std::string_view(buffer).substr(start, endOf(row) - start));
    size_t i = 0;
    for (int32 x = 0; i < grid.length() && x < cell; ++i) {
        const int32 after = grid.advance(x, i);
        if (cell - x < after - cell) break;
        x = after;
    }
    return start + grid.byte(i);
}

size_t TextEditor::displayOffset() const noexcept {
    return preedit.empty() ? cursor.caret : std::min(cursor.anchor, cursor.caret);
}

int32 TextEditor::caretCell() const {
    const size_t at = displayOffset();
    const size_t start = lines[rowOf(at)];
    if (preedit.empty()) return cellOf(buffer, start, at);
    const auto before = buffer.substr(start, at - start) + preedit;
    return Row(before).cellAt(at - start + preeditCursor);
}

ExRect TextEditor::textCursorRect() const {
    const ExRect rc(calcRect());
    const int32 row = rowOf(displayOffset());
    return ExRect(rc.x + gutter() + (caretCell() - left) * cellWidth,
                  rc.y + topPad + (row - top) * rowHeight, 2, rowHeight);
}

bool TextEditor::textInput(const ExTextInput& input) {
    if (input.type == ExTextInput::Cancel) {
        if (preedit.empty()) return true;
        preedit.clear();
        reveal();
        return true;
    }
    if (!isWorkText(input.text)) return false;
    if (input.type == ExTextInput::Preedit) {
        if (input.text.size() > workFileLimit || input.text.find_first_of("\r\n") != std::string::npos) return false;
        preedit = input.text;
        preeditCursor = std::min(input.cursor, preedit.size());
        reveal();
        return true;
    }
    preedit.clear();
    changed();
    if (input.text.empty()) return true;
    return replace(std::min(cursor.anchor, cursor.caret), std::max(cursor.anchor, cursor.caret), input.text);
}

void TextEditor::setGeometry(int32 x, int32 y, int32 w, int32 h) {
    const bool resized = getW() != w || getH() != h;
    ExBasic::setGeometry(x, y, w, h);
    if (resized) reveal();
}

void TextEditor::reveal() {
    const int32 row = rowOf(displayOffset());
    const int32 cell = caretCell();
    const int32 width = std::max(1, (getW() - gutter() - barWidth - 3) / cellWidth);
    const int32 rows = visibleRows();
    top = std::clamp(top, row - rows + 1, row);
    top = std::min(top, std::max(0, static_cast<int32>(lines.size()) - rows));
    left = std::clamp(left, cell - width + 1, cell);
    changed();
}

void TextEditor::scroll(int32 count) {
    const int32 limit = std::max(0, static_cast<int32>(lines.size()) - visibleRows());
    top = static_cast<int32>(std::clamp<int64>(int64(top) + count, 0, limit));
    changed();
}

void TextEditor::move(size_t pos, bool extend) {
    preedit.clear();
    cursor.caret = pos;
    if (!extend) cursor.anchor = pos;
    preferredCell = -1;
    reveal();
}

void TextEditor::goTo(int32 line, int32 column) {
    const int32 row = std::clamp(line, 1, static_cast<int32>(lines.size())) - 1;
    const size_t start = lines[row];
    const Row grid(std::string_view(buffer).substr(start, endOf(row) - start));
    move(start + grid.byte(std::min(grid.length(), size_t(std::max(column, 1) - 1))), false);
}

void TextEditor::apply(const Edit& edit, bool forward) {
    const auto& from = forward ? edit.removed : edit.inserted;
    const auto& to = forward ? edit.inserted : edit.removed;
    buffer.replace(edit.start, from.size(), to);
    indexLines();
    preedit.clear();
    size_t end = edit.start + to.size();
    // Inserting or removing text can join the two neighbouring clusters.
    if (forward && end && end < buffer.size()) end = exNextGrapheme(buffer, exPrevGrapheme(buffer, end));
    cursor = forward ? Cursor{end, end} : edit.before;
    preferredCell = -1;
    reveal();
    if (onEdit) onEdit();
}

bool TextEditor::replace(size_t start, size_t end, const std::string& value) {
    if (buffer.size() - (end - start) + value.size() + (bom ? 3U : 0U) > workFileLimit) {
        if (onError) onError("편집 후 크기가 2 MiB를 넘어 입력하지 않았습니다.");
        return false;
    }
    if (buffer.compare(start, end - start, value) == 0) {
        move(end, false);
        return true;
    }
    while (edits.size() > applied) {
        historyBytes -= edits.back().bytes();
        edits.pop_back();
    }
    edits.push_back({cursor, start, buffer.substr(start, end - start), value});
    historyBytes += edits.back().bytes();
    while (edits.size() > 512 || historyBytes > 4 * workFileLimit) {
        historyBytes -= edits.front().bytes();
        edits.pop_front();
    }
    applied = edits.size();
    apply(edits.back(), true);
    return true;
}

void TextEditor::undo() {
    if (canUndo()) apply(edits[--applied], false);
}

void TextEditor::redo() {
    if (canRedo()) apply(edits[applied++], true);
}

void TextEditor::indent(bool outdent) {
    const size_t begin = std::min(cursor.anchor, cursor.caret);
    const size_t end = std::max(cursor.anchor, cursor.caret);
    const int32 first = rowOf(begin);
    if (begin == end && !outdent) {
        const int32 cell = cellOf(buffer, lines[first], begin);
        replace(begin, end, std::string(tabSize - cell % tabSize, ' '));
        return;
    }
    const int32 last = rowOf(end > begin ? end - 1 : end);
    const size_t start = lines[first], stop = endOf(last);
    std::string block;
    for (int32 row = first; row <= last; ++row) {
        size_t from = lines[row];
        const size_t to = row == last ? stop : lines[row + 1];
        if (!outdent) {
            block.append(tabSize, ' ');
        } else if (buffer[from] == '\t') {
            ++from;
        } else {
            while (from < to && from - lines[row] < tabSize && buffer[from] == ' ') ++from;
        }
        block.append(buffer, from, to - from);
    }
    if (!replace(start, stop, block)) return;
    if (begin == end) {
        const size_t removed = stop - start - block.size();
        move(begin - std::min(begin - start, removed), false);
    } else {
        cursor.anchor = start;
        reveal();
    }
}

bool TextEditor::key(const ExKey& k) {
    if (k.mods & ExModAlt) return false;
    if (!preedit.empty() && !(k.mods & ExModCtrl) && k.code != ExKeyCode::Char) {
        if (k.code == ExKeyCode::Escape) return textInput({ExTextInput::Cancel, {}});
        return true;
    }
    const bool ctrl = (k.mods & ExModCtrl) != 0;
    const bool shift = (k.mods & ExModShift) != 0;
    const size_t p = cursor.caret;
    const size_t start = std::min(cursor.anchor, p), end = std::max(cursor.anchor, p);
    const int32 row = rowOf(p);
    if (ctrl && k.code == ExKeyCode::Char) {
        switch (k.ch) {
            case U'a': cursor.anchor = 0; move(buffer.size(), true); break;
            case U'x':
            case U'c':
                if (start < end) {
                    clipboard = buffer.substr(start, end - start);
                    if (k.ch == U'x') replace(start, end, "");
                }
                break;
            case U'v': if (!clipboard.empty()) replace(start, end, clipboard); break;
            case U'z': shift ? redo() : undo(); break;
            case U'y': redo(); break;
            default: return false;
        }
        return true;
    }
    switch (k.code) {
        case ExKeyCode::Char:
            (void)textInput({ExTextInput::Commit, k.text});
            break;
        case ExKeyCode::Return: {
            const size_t from = lines[rowOf(start)];
            const size_t until = std::min(start, buffer.find_first_not_of(" \t", from));
            replace(start, end, newline + buffer.substr(from, until - from));
            break;
        }
        case ExKeyCode::Tab: indent(shift); break;
        case ExKeyCode::Delete: replace(start, start < end ? end : exNextGrapheme(buffer, p), ""); break;
        case ExKeyCode::BackSpace: replace(start < end ? start : exPrevGrapheme(buffer, p), end, ""); break;
        case ExKeyCode::Left: move(!shift && start < end ? start : exPrevGrapheme(buffer, p), shift); break;
        case ExKeyCode::Right: move(!shift && start < end ? end : exNextGrapheme(buffer, p), shift); break;
        case ExKeyCode::Home: move(ctrl ? 0 : lines[row], shift); break;
        case ExKeyCode::End: move(ctrl ? buffer.size() : endOf(row), shift); break;
        case ExKeyCode::Up:
        case ExKeyCode::Down:
        case ExKeyCode::PageUp:
        case ExKeyCode::PageDown: {
            const bool up = k.code == ExKeyCode::Up || k.code == ExKeyCode::PageUp;
            const bool page = k.code == ExKeyCode::PageUp || k.code == ExKeyCode::PageDown;
            const int32 delta = (up ? -1 : 1) * (page ? visibleRows() : 1);
            const int32 target = std::clamp(row + delta, 0, static_cast<int32>(lines.size()) - 1);
            const int32 cell = preferredCell < 0 ? cellOf(buffer, lines[row], p) : preferredCell;
            move(offsetAt(target, cell), shift);
            preferredCell = cell;
            break;
        }
        case ExKeyCode::Escape:
            if (start == end) return false;
            move(p, false);
            break;
        default: return false;
    }
    return true;
}

uint32 TextEditor::onInput(ExCbInfo* info) {
    const bool press = info->type == Ex_CbButPress;
    const bool release = info->type == Ex_CbButRelease;
    if (!info->exmsg || (!press && !release && info->type != Ex_CbPtrMove)) return Ex_Continue;
    if (!press && getWindow()->getCapture() != this) return Ex_Continue;
    const int32 x = localX(info), y = localY(info);
    const int32 count = static_cast<int32>(lines.size());
    const Thumb thumb = scrollbar(getH(), count, visibleRows(), top);
    if (press) {
        captureBegin();
        scrollGrip = -1;
        if (x >= getW() - barWidth && thumb.travel > 0) {
            scrollGrip = (y >= thumb.y && y < thumb.y + thumb.height) ? y - thumb.y : thumb.height / 2;
        }
    }
    if (!(info->exmsg->flag & Ex_PtrCancelled)) {
        if (scrollGrip >= 0) {
            if (thumb.travel > 0) {
                const int32 at = std::clamp(y - scrollGrip, 0, thumb.travel);
                top = static_cast<int32>(int64(at) * (count - visibleRows()) / thumb.travel);
                changed();
            }
        } else {
            const int32 row = std::clamp(top + (y < 0 ? -1 : (y - topPad) / rowHeight), 0, count - 1);
            const int32 margin = gutter();
            const float64 cell = x < margin ? 0. : left + float64(x - margin) / cellWidth;
            move(offsetAt(row, cell), !press || (info->exmsg->wParam & Ex_PtrModShift));
        }
    }
    if (release) {
        captureEnd();
        scrollGrip = -1;
    }
    return Ex_Continue;
}

namespace {

constexpr uint32 plain = EditorStyle::cText;
constexpr uint32 keyword = 0xff569cd6U;
constexpr uint32 literal = 0xffce9178U;
constexpr uint32 comment = 0xff6a9955U;

// Lightweight highlighting is intentionally local to one visible line.
uint32 token(std::string_view row, size_t& pos) {
    const size_t start = pos;
    const unsigned char ch = row[pos++];
    if (row.substr(start, 2) == "//" || row.substr(start, 4) == "<!--") {
        pos = row.size();
        return comment;
    }
    if (ch == '"' || ch == '\'') {
        while (pos < row.size()) {
            const char c = row[pos++];
            if (c == ch) break;
            if (c == '\\' && pos < row.size()) ++pos;
        }
        return literal;
    }
    if (std::isalnum(ch) || ch == '_' || ch == '#') {
        while (pos < row.size() &&
               (std::isalnum(static_cast<unsigned char>(row[pos])) || row[pos] == '_')) ++pos;
        const auto word = row.substr(start, pos - start);
        if (std::isdigit(ch)) return 0xffb5cea8U;
        static constexpr std::string_view keywords[] = {
            "auto", "bool", "break", "case", "char", "class", "const", "constexpr", "continue",
            "default", "delete", "double", "else", "enum", "false", "float", "for", "if", "int",
            "namespace", "new", "noexcept", "nullptr", "override", "private", "protected", "public",
            "return", "static", "struct", "switch", "template", "this", "true", "using", "void", "while"
        };
        if (ch == '#' || (start && row[start - 1] == '<') ||
            (start >= 2 && row.substr(start - 2, 2) == "</")) return keyword;
        for (const auto& k : keywords) if (word == k) return keyword;
        if (pos < row.size() && row[pos] == '=') return 0xff9cdcfeU;
        if (pos < row.size() && row[pos] == '(') return 0xffdcdcaaU;
    } else if (ch >= 0x80) {
        while (pos < row.size() && static_cast<unsigned char>(row[pos]) >= 0x80U) ++pos;
    }
    return plain;
}

} // namespace

void TextEditor::paint(Exgl& cr, const Exgl::Rect& rc) {
    paintFrame(cr, rc);
    exgl_t* c = cr.cr();
    const int32 count = static_cast<int32>(lines.size());
    const int32 last = std::min(count, top + visibleRows() + 1);
    const int32 current = rowOf(displayOffset());
    const size_t lo = std::min(cursor.anchor, cursor.caret), hi = std::max(cursor.anchor, cursor.caret);
    const int32 margin = gutter();
    const int32 width = std::max(1, getW() - margin - barWidth);
    const int32 right = left + width / cellWidth + 1;
    auto* const face = fontFace();

    exgl_save(c);
    // The system monospace alias can be missing on embedded targets.
    // ExRes falls back to the registered UI face when the code font is absent.
    auto* const codeFace = resources().font("__editorCode");
    if (codeFace) exgl_set_font_face(c, codeFace);
    else exgl_set_font_face(c, fontFace());
    exgl_set_font_size(c, getFontSize());
    exgl_font_extents_t metrics{};
    exgl_font_extents(c, &metrics);
    const int32 baseline = static_cast<int32>((rowHeight + metrics.ascent - metrics.descent + 1.) / 2.);
    exgl_text_extents_t glyph{};
    exgl_text_extents(c, "0", &glyph);
    const bool fixed = glyph.x_advance == cellWidth && resources().hasFont("__editorCode");
    for (int32 row = top; row < last; ++row) {
        const auto y = rc.y + topPad + (row - top) * rowHeight;
        if (row == current && lo == hi) {
            cr.fill_rect_rgba({rc.x, y, rc.w, double(rowHeight)}, toColor(0xff282828U));
        }
        const auto number = std::to_string(row + 1);
        EditorStyle::source(c, row == current ? 0xffc6c6c6U : 0xff858585U);
        exglText(c, number.c_str(), rc.x + margin - 18 - number.size() * glyph.x_advance, y + baseline);
    }

    exgl_save(c);
    exgl_new_path(c);
    exgl_rectangle(c, rc.x + margin, rc.y, width, rc.h);
    exgl_clip(c);
    for (int32 row = top; row < last; ++row) {
        const auto y = rc.y + topPad + (row - top) * rowHeight;
        const size_t start = lines[row], end = endOf(row);
        const auto xAt = [&](int32 cell) { return rc.x + margin + (cell - left) * cellWidth; };
        if (preedit.empty() && lo != hi && lo <= end && hi > start) {
            const int32 a = cellOf(buffer, start, std::max(lo, start));
            const int32 b = cellOf(buffer, start, std::min(hi, end)) + (hi > end ? 1 : 0);
            cr.fill_rect_rgba({xAt(a), y, double((b - a) * cellWidth), double(rowHeight)}, toColor(0xff264f78U));
        }
        // Compose a temporary display row. The selection and undo stack keep
        // the original document until the input method commits a result.
        std::string display;
        std::string_view text(buffer.data() + start, end - start);
        if (!preedit.empty()) {
            if (row == current) {
                display = buffer.substr(start, lo - start) + preedit;
                display.append(buffer, hi, endOf(rowOf(hi)) - hi);
                text = display;
            } else if (start > lo && start <= hi) {
                continue;
            }
        }
        const Row grid(text);
        int32 cell = 0;
        size_t pos = 0;
        uint32 color = plain;
        for (size_t i = 0; i < grid.length() && cell < right;) {
            const size_t first = grid.byte(i);
            if (cell < left && grid.advance(cell, i) <= left) {
                cell = grid.advance(cell, i++);
                continue;
            }
            while (pos <= first) color = token(text, pos);
            const auto x = xAt(cell);
            const bool documentFont = grid.byte(i + 1) - first > 1;
            const char ch = text[first];
            cell = grid.advance(cell, i++);
            if (ch == '\t' || ch == '\r' || ch == ' ') continue;
            while (i < grid.length() && grid.byte(i) < pos && cell < right &&
                   text[grid.byte(i)] != '\t' && text[grid.byte(i)] != '\r' &&
                   (grid.byte(i + 1) - grid.byte(i) > 1) == documentFont) {
                cell = grid.advance(cell, i++);
            }
            const auto run = text.substr(first, grid.byte(i) - first);
            EditorStyle::source(c, color);
            if (!documentFont && fixed) {
                exglText(c, std::string(run).c_str(), x, y + baseline);
                continue;
            }
            const bool switchFace = documentFont && face && face != codeFace;
            if (switchFace) {
                exgl_save(c);
                exgl_set_font_face(c, face);
            }
            ExTextLayout layout;
            if (layout.shape(c, run, tabSize * cellWidth, cellWidth)) layout.draw(c, x, y + baseline);
            if (switchFace) exgl_restore(c);
        }
        if (row == current && getFlags(Ex_Focused)) {
            if (!preedit.empty()) {
                const auto begin = xAt(grid.cellAt(lo - start));
                const auto finish = xAt(grid.cellAt(lo - start + preedit.size()));
                cr.fill_rect_rgba({begin, y + rowHeight - 2., finish - begin, 1.}, toColor(0xff4fc1ffU));
            }
            const size_t caret = preedit.empty() ? cursor.caret : lo + preeditCursor;
            const auto x = xAt(grid.cellAt(caret - start));
            cr.fill_rect_rgba({x, y + 1, 2., rowHeight - 2.}, toColor(0xffaeafadU));
        }
    }
    exgl_restore(c);
    const auto thumb = scrollbar(getH(), count, visibleRows(), top);
    if (thumb.travel > 0) {
        cr.fill_rect_rgba({rc.x + rc.w - barWidth, rc.y + thumb.y, double(barWidth), double(thumb.height)},
                          toColor(0xff484848U));
    }
    exgl_restore(c);
}
