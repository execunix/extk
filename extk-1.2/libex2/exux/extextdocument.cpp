/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "extextdocument.h"
#include "explat.h"
#include "exproject.h"
#include "exproject_p.h"
#include "extextlayout.h"
#include <exiconv.h>

#include <algorithm>
#include <deque>
#include <filesystem>
#include <utility>
#include <vector>

#if defined(_MSC_VER) && !EXTK_USE_EXTERNAL_ICU
#include <icu.h>
#else
#include <unicode/ucnv.h>
#include <unicode/ucnv_err.h>
#endif

namespace {

using Cursor = ExTextDocument::Cursor;
using Change = ExTextDocument::Change;
constexpr size_t maxBytes = INT32_MAX;

bool fail(std::string& err, const std::string& message) {
    err = message;
    return false;
}

bool valid(std::string_view text) noexcept {
    if (text.size() > maxBytes || !exValidUtf8(text)) return false;
    for (size_t i = 0; i < text.size(); ++i) {
        const auto ch = static_cast<unsigned char>(text[i]);
        if ((ch < 0x20 && ch != '\t' && ch != '\r' && ch != '\n') || ch == 0x7f ||
            (ch == 0xc2 && static_cast<unsigned char>(text[i + 1]) < 0xa0)) return false;
    }
    return true;
}

// Store offsets relative to the start of a page. A short edit scans only the
// inserted bytes and moves the bases of later pages, not each following line.
class Lines {
    static constexpr size_t capacity = 1024;
    struct Page {
        size_t row = 0, base = 0;
        std::vector<uint32> offset;
    };
    std::vector<Page> pages{{0, 0, {0}}};

    size_t pageAt(size_t byte) const noexcept {
        const auto it = std::upper_bound(pages.begin(), pages.end(), byte,
            [](size_t pos, const Page& page) { return pos < page.base; });
        return static_cast<size_t>(it - pages.begin() - 1);
    }

public:
    size_t count() const noexcept { return pages.back().row + pages.back().offset.size(); }

    size_t start(size_t row) const noexcept {
        const auto& page = *std::prev(std::upper_bound(pages.begin(), pages.end(), row,
            [](size_t i, const Page& p) { return i < p.row; }));
        return page.base + page.offset[row - page.row];
    }

    size_t rowAt(size_t byte) const noexcept {
        const auto& page = pages[pageAt(byte)];
        const auto it = std::upper_bound(page.offset.begin(), page.offset.end(), byte - page.base);
        return page.row + static_cast<size_t>(it - page.offset.begin() - 1);
    }

    Change splice(const std::string& text, size_t begin, size_t oldEnd, size_t newEnd,
                  std::string_view removed = {}) {
        // Undo can split a CRLF that did not exist before an edit.
        const bool joinsLeft = begin && text[begin - 1] == '\r';
        const bool joinsRight = newEnd < text.size() && text[newEnd] == '\n';
        const bool oldCR = removed.empty() ? joinsLeft : removed.back() == '\r';
        const bool oldLF = removed.empty() ? joinsRight : removed.front() == '\n';
        if (joinsLeft && (oldLF || text[begin] == '\n')) --begin;
        if (joinsRight && (oldCR || (newEnd && text[newEnd - 1] == '\r'))) {
            ++oldEnd;
            ++newEnd;
        }
        const size_t first = rowAt(begin), last = rowAt(oldEnd);
        const size_t a = pageAt(begin), b = pageAt(oldEnd);
        const size_t base = pages[a].base, row = pages[a].row;
        auto& offsets = pages[a].offset;
        const size_t head = first + 1 - row;
        const auto& tail = pages[b];
        const size_t skip = last + 1 - tail.row;
        std::vector<uint32> starts(offsets.begin(), offsets.begin() + head);
        for (size_t i = begin; i < newEnd;) {
            const char ch = text[i++];
            if (ch != '\r' && ch != '\n') continue;
            if (ch == '\r' && i < newEnd && text[i] == '\n') ++i;
            starts.push_back(static_cast<uint32>(i - base));
        }
        const size_t added = starts.size() - head;
        for (size_t i = skip; i < tail.offset.size(); ++i) {
            starts.push_back(static_cast<uint32>(tail.base + tail.offset[i] - oldEnd + newEnd - base));
        }
        for (size_t i = b + 1; i < pages.size(); ++i) {
            pages[i].row = pages[i].row - (last - first) + added;
            pages[i].base = pages[i].base - oldEnd + newEnd;
        }
        const size_t n = (starts.size() + capacity - 1) / capacity;
        if (n > b - a + 1) pages.insert(pages.begin() + b + 1, n - (b - a + 1), Page{});
        else if (n < b - a + 1) pages.erase(pages.begin() + a + n, pages.begin() + b + 1);
        if (n == 1) {
            pages[a].offset = std::move(starts);
        } else {
            const size_t step = (starts.size() + n - 1) / n;
            for (size_t i = 0; i < n; ++i) {
                const size_t from = i * step, to = std::min(from + step, starts.size());
                auto& page = pages[a + i];
                page.row = row + from;
                page.base = base + starts[from];
                page.offset.resize(to - from);
                for (size_t j = from; j < to; ++j) page.offset[j - from] = starts[j] - starts[from];
            }
        }
        return {first, last - first + 1, added + 1};
    }
};

struct Edit {
    size_t start;
    std::string removed, inserted;
};

struct Batch {
    std::vector<Edit> edits;
    Cursor before, after;
    uint64 previous = 0, next = 0;
    size_t bytes = 0;
};

} // namespace

struct ExTextDocument::Data {
    std::string buffer, file, disk;
    std::string eol = "\n", codec = "UTF-8";
    bool signature = false;
    size_t limit = maxBytes;
    Lines lines;
    Change change;
    uint64 serial = 0, state = 0, saved = 0;
    std::deque<Batch> history;
    size_t applied = 0, historyBytes = 0, depth = 0;
    bool grouping = false;
    struct Observer {
        std::weak_ptr<void> life;
        std::function<void()> callback;
    };
    std::vector<Observer> observers;

    void prune() {
        observers.erase(std::remove_if(observers.begin(), observers.end(),
            [](const Observer& observer) { return observer.life.expired(); }), observers.end());
    }

    void notify() {
        if (observers.empty()) return;
        prune();
        // A callback can detach views or release the last document handle.
        const auto listeners = observers;
        for (const auto& entry : listeners) {
            if (!entry.life.expired()) entry.callback();
        }
    }

    size_t capacity() const noexcept {
        return signature && codec == "UTF-8" ? limit - std::min<size_t>(3, limit) : limit;
    }

    void init(std::string text) {
        const auto old = lines.count(), bytes = buffer.size();
        lines = Lines{};
        buffer = std::move(text);
        lines.splice(buffer, 0, 0, buffer.size());
        change = {0, old, lines.count(), 0, bytes, buffer.size()};
        const auto i = buffer.find_first_of("\r\n");
        eol = i != buffer.npos && buffer[i] == '\r' ? (buffer[i + 1] == '\n' ? "\r\n" : "\r") : "\n";
        history.clear();
        depth = applied = historyBytes = 0;
        grouping = false;
        saved = state = ++serial;
    }

    void apply(const Edit& edit, bool forward) {
        const auto& from = forward ? edit.removed : edit.inserted;
        const auto& to = forward ? edit.inserted : edit.removed;
        buffer.replace(edit.start, from.size(), to);
        change = lines.splice(buffer, edit.start, edit.start + from.size(), edit.start + to.size(), from);
        change.start = edit.start;
        change.removedBytes = from.size();
        change.addedBytes = to.size();
    }

    void replay(const Batch& batch, bool forward, Cursor& out) {
        const auto old = lines.count(), bytes = buffer.size();
        if (forward) {
            for (const auto& edit : batch.edits) apply(edit, true);
        } else {
            for (auto i = batch.edits.rbegin(); i != batch.edits.rend(); ++i) apply(*i, false);
        }
        if (batch.edits.size() > 1) change = {0, old, lines.count(), 0, bytes, buffer.size()};
        state = forward ? batch.next : batch.previous;
        out = forward ? batch.after : batch.before;
        ++serial;
    }
};

ExTextDocument::ExTextDocument() : data(std::make_unique<Data>()) {}
ExTextDocument::~ExTextDocument() = default;
ExTextDocument::ExTextDocument(ExTextDocument&&) noexcept = default;
ExTextDocument& ExTextDocument::operator=(ExTextDocument&&) noexcept = default;

const std::string& ExTextDocument::text() const noexcept { return data->buffer; }
const std::string& ExTextDocument::path() const noexcept { return data->file; }
const std::string& ExTextDocument::encoding() const noexcept { return data->codec; }
bool ExTextDocument::bom() const noexcept { return data->signature; }
const std::string& ExTextDocument::newline() const noexcept { return data->eol; }
bool ExTextDocument::isDirty() const noexcept { return data->saved != data->state; }
bool ExTextDocument::canUndo() const noexcept { return !data->depth && data->applied > 0; }
bool ExTextDocument::canRedo() const noexcept { return !data->depth && data->applied < data->history.size(); }
uint64 ExTextDocument::revision() const noexcept { return data->serial; }
ExTextDocument::Change ExTextDocument::lastChange() const noexcept { return data->change; }
size_t ExTextDocument::lineCount() const noexcept { return data->lines.count(); }
size_t ExTextDocument::lineAt(size_t byte) const noexcept { return data->lines.rowAt(byte); }
size_t ExTextDocument::lineStart(size_t row) const noexcept {
    return row < lineCount() ? data->lines.start(row) : text().size();
}

size_t ExTextDocument::lineEnd(size_t row) const noexcept {
    if (row >= lineCount() - 1) return text().size();
    const size_t end = data->lines.start(row + 1);
    return end >= 2 && text()[end - 1] == '\n' && text()[end - 2] == '\r' ? end - 2 : end - 1;
}

bool ExTextDocument::boundary(size_t pos) const noexcept {
    return !pos || pos == text().size() || exNextGrapheme(text(), pos - 1) == pos;
}

size_t ExTextDocument::byteLimit() const noexcept { return data->limit; }

void ExTextDocument::setByteLimit(size_t bytes) {
    data->limit = std::min(bytes, maxBytes);
}

void ExTextDocument::observe(const std::weak_ptr<void>& life, std::function<void()> callback) {
    data->prune();
    if (!life.expired() && callback) data->observers.push_back({life, std::move(callback)});
}

bool ExTextDocument::initialize(std::string text, bool draft) {
    if (text.size() > data->limit || !valid(text)) return false;
    data->init(std::move(text));
    data->file.clear();
    std::string{}.swap(data->disk);
    data->codec = "UTF-8";
    data->signature = false;
    if (draft) data->saved = 0;
    data->notify();
    return true;
}

void ExTextDocument::reset(std::string text) {
    (void)initialize(std::move(text), false);
}

bool ExTextDocument::restoreDraft(std::string text) {
    return initialize(std::move(text), true);
}

void ExTextDocument::markSaved() noexcept {
    data->saved = data->state;
    data->grouping = false;
}

bool ExTextDocument::replace(size_t start, size_t end, std::string_view value, Cursor before, Cursor& after) {
    return edit(start, end, value, before, after, false);
}

bool ExTextDocument::type(size_t pos, std::string_view value, Cursor& caret, bool append) {
    return edit(pos, pos, value, caret, caret, append);
}

bool ExTextDocument::edit(size_t start, size_t end, std::string_view value, Cursor before, Cursor& after,
                          bool append) {
    auto& d = *data;
    if (start > end || end > text().size() || value.size() > d.capacity() ||
        text().size() - (end - start) + value.size() > d.capacity() || !valid(value) ||
        !boundary(start) || !boundary(end)) return false;
    if (text().compare(start, end - start, value) == 0) {
        after = {end, end};
        return true;
    }
    Edit edit{start, text().substr(start, end - start), std::string(value)};
    const bool join = append && !d.depth && isDirty() && d.applied && !canRedo() &&
                      d.history.back().edits.size() == 1 && d.history.back().edits.back().removed.empty() &&
                      d.history.back().edits.back().start + d.history.back().edits.back().inserted.size() == start;
    while (d.history.size() > d.applied) {
        d.historyBytes -= d.history.back().bytes;
        d.history.pop_back();
    }
    if (!d.grouping && !join) {
        d.history.emplace_back();
        d.history.back().before = before;
        d.history.back().previous = d.state;
        d.grouping = d.depth > 0;
        ++d.applied;
    }
    auto& batch = d.history.back();
    const size_t bytes = edit.removed.size() + edit.inserted.size();
    if (join) {
        batch.edits.back().inserted += edit.inserted;
        d.apply(edit, true);
    } else {
        batch.edits.push_back(std::move(edit));
        d.apply(batch.edits.back(), true);
    }
    size_t pos = start + value.size();
    if (pos && pos < text().size()) pos = exNextGrapheme(text(), pos - 1);
    batch.after = after = {pos, pos};
    batch.next = d.state = ++d.serial;
    batch.bytes += bytes;
    d.historyBytes += bytes;
    // A large paste or replace-all is always undoable as one unit.
    while (d.applied > 1 && (d.history.size() > 512 || d.historyBytes > 8U * 1024U * 1024U)) {
        d.historyBytes -= d.history.front().bytes;
        d.history.pop_front();
        --d.applied;
    }
    d.notify();
    return true;
}

void ExTextDocument::beginEdit() { ++data->depth; }
void ExTextDocument::endEdit() {
    if (data->depth && !--data->depth) data->grouping = false;
}

bool ExTextDocument::undo(Cursor& out) {
    if (!canUndo()) return false;
    data->replay(data->history[--data->applied], false, out);
    data->notify();
    return true;
}

bool ExTextDocument::redo(Cursor& out) {
    if (!canRedo()) return false;
    data->replay(data->history[data->applied++], true, out);
    data->notify();
    return true;
}

namespace {

struct Format {
    std::string codec = "UTF-8";
    bool bom = false;

    const char* name() const noexcept {
        // ICU's bare cp949 alias can refer to the incompatible IBM code page.
        return codec == "CP949" ? "windows-949-2000" : codec.c_str();
    }

    std::string_view prefix() const noexcept {
        if (!bom) return {};
        if (codec == "UTF-16LE") return "\xff\xfe";
        if (codec == "UTF-16BE") return "\xfe\xff";
        return "\xef\xbb\xbf";
    }
};

Format formatFor(const std::string& name) {
    std::string key;
    for (const char c : name) {
        if (c != ' ' && c != '-' && c != '_') key += c >= 'a' && c <= 'z' ? char(c - 'a' + 'A') : c;
    }
    if (name.empty() || key == "UTF8") return {};
    if (key == "UTF8BOM" || key == "UTF8SIG") return {"UTF-8", true};
    if (key == "UTF16" || key == "UTF16LE") return {"UTF-16LE", true};
    if (key == "UTF16BE") return {"UTF-16BE", true};
    if (key == "CP949" || key == "WINDOWS949" || key == "MS949") return {"CP949", false};
    return {name, false};
}

using Converter = std::unique_ptr<UConverter, decltype(&ucnv_close)>;

bool transcode(std::string_view src, const Format& from, const Format& to, std::string& out) {
    if (src.size() > maxBytes) return false;
    if (from.codec == "UTF-8" && to.codec == "UTF-8") {
        out.assign(src);
        return true;
    }
    UErrorCode status = U_ZERO_ERROR;
    const Converter input(ucnv_open(from.name(), &status), ucnv_close);
    const Converter output(ucnv_open(to.name(), &status), ucnv_close);
    if (U_FAILURE(status)) return false;
    ucnv_setToUCallBack(input.get(), UCNV_TO_U_CALLBACK_STOP, nullptr, nullptr, nullptr, &status);
    ucnv_setFromUCallBack(output.get(), UCNV_FROM_U_CALLBACK_STOP, nullptr, nullptr, nullptr, &status);
    const auto bytes = static_cast<int32_t>(src.size());
    const int32_t count = ucnv_toUChars(input.get(), nullptr, 0, src.data(), bytes, &status);
    if (U_FAILURE(status) && status != U_BUFFER_OVERFLOW_ERROR) return false;
    status = U_ZERO_ERROR;
    std::vector<UChar> wide(static_cast<size_t>(count));
    ucnv_toUChars(input.get(), wide.data(), count, src.data(), bytes, &status);
    if (U_FAILURE(status)) return false;
    const int32_t length = ucnv_fromUChars(output.get(), nullptr, 0, wide.data(), count, &status);
    if (U_FAILURE(status) && status != U_BUFFER_OVERFLOW_ERROR) return false;
    status = U_ZERO_ERROR;
    out.resize(static_cast<size_t>(length));
    ucnv_fromUChars(output.get(), out.data(), length, wide.data(), count, &status);
    return U_SUCCESS(status);
}

bool decode(std::string_view bytes, Format& format, std::string& text, bool automatic) {
    if (format.codec.find('\0') != std::string::npos) return false;
    format.bom = false;
    for (const Format& f : {Format{"UTF-8", true}, Format{"UTF-16LE", true}, Format{"UTF-16BE", true}}) {
        if (bytes.substr(0, f.prefix().size()) != f.prefix()) continue;
        if (!automatic && f.codec != format.codec) return false;
        format = f;
        bytes.remove_prefix(f.prefix().size());
        break;
    }
    return transcode(bytes, format, {}, text) && valid(text);
}

bool readFile(const std::string& path, size_t limit, std::string& bytes, std::string& err) {
    if (path.empty() || path.find('\0') != path.npos || !exValidUtf8(path)) return fail(err, "Invalid file name");
    std::error_code ec;
    const auto size = std::filesystem::file_size(std::filesystem::u8path(path), ec);
    if (!ec && size > limit) return fail(err, "File exceeds the byte limit");
    if (!exReadTextFile(path, bytes)) return fail(err, "Cannot read " + path);
    return bytes.size() <= limit || fail(err, "File exceeds the byte limit");
}

} // namespace

bool ExTextDocument::loadFile(const std::string& path, std::string& err, const std::string& encoding) {
    err.clear();
    std::string bytes;
    if (!readFile(path, data->limit, bytes, err)) return false;
    auto format = formatFor(encoding);
    std::string content;
    if (!decode(bytes, format, content, encoding.empty())) return fail(err, "Invalid text or encoding");
    if (content.size() > data->limit) return fail(err, "Decoded text exceeds the byte limit");
    if (path == data->file && !isDirty() && bytes == data->disk &&
        data->codec == format.codec && content == text()) return true;
    data->file = path;
    data->init(std::move(content));
    data->disk = std::move(bytes);
    data->codec = std::move(format.codec);
    data->signature = format.bom;
    data->notify();
    return true;
}

bool ExTextDocument::saveFile(const std::string& path, std::string& err, bool overwrite, const std::string& encoding) {
    err.clear();
    const std::string target = path.empty() ? data->file : path;
    if (target.empty() || target.find_first_of("\r\n\t\0", 0, 4) != target.npos || !exValidUtf8(target))
        return fail(err, "Invalid file name");
    auto format = encoding.empty() ? Format{data->codec, data->signature} : formatFor(encoding);
    std::string bytes;
    if (format.codec.find('\0') != std::string::npos || !transcode(text(), {}, format, bytes))
        return fail(err, "Cannot encode document as " + format.codec);
    if (format.codec != "UTF-8" && format.codec != "UTF-16LE" && format.codec != "UTF-16BE") {
        // Legacy mappings can silently drop default-ignorable code points.
        std::string check;
        if (!transcode(bytes, format, {}, check) || check != text()) return fail(err, "Lossy text conversion");
    }
    if (format.bom) bytes.insert(0, format.prefix());
    if (bytes.size() > data->limit) return fail(err, "Encoded text exceeds the byte limit");
    const bool same = exSameFile(data->file, target);
    const bool existing = same || (overwrite && exFileExists(target));
    if (existing) {
        std::string disk;
        if (!readFile(target, data->limit, disk, err)) return false;
        if (same) {
            if (disk != data->disk) return fail(err, "File changed on disk. Save to a different path.");
        } else {
            std::string check;
            Format detect;
            auto requested = format;
            if (!decode(disk, detect, check, true) && !decode(disk, requested, check, false))
                return fail(err, "Destination is not a text file");
        }
    }
    if (!(existing ? exWriteTextFile : exCreateTextFile)(target, bytes, err)) return false;
    data->file = target;
    data->disk = std::move(bytes);
    data->codec = std::move(format.codec);
    data->signature = format.bom;
    markSaved();
    return true;
}
