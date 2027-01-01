/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// Keep the ICU regular expression engine out of static clients that never search.
#include "extexteditor.h"
#include <exiconv.h>
#include <algorithm>
#include <iterator>

#if defined(_MSC_VER) && !EXTK_USE_EXTERNAL_ICU
#include <icu.h>
#else
#include <unicode/ubrk.h>
#include <unicode/uregex.h>
#include <unicode/utext.h>
#endif

namespace {

using Range = ExTextDocument::Range;
using Search = ExTextDocument::Search;
constexpr size_t maxBytes = INT32_MAX;

bool fail(std::string& err, const std::string& message) {
    err = message;
    return false;
}

using Pattern = std::unique_ptr<URegularExpression, decltype(&uregex_close)>;
using Input = std::unique_ptr<UText, decltype(&utext_close)>;
using Breaks = std::unique_ptr<UBreakIterator, decltype(&ubrk_close)>;

// Both ICU iterators read the original UTF-8 storage. Native offsets returned
// by the matcher and capture groups therefore need no UTF-16 index map.
class Matcher {
    struct Offset {
        size_t raw, nfc;
    };
    std::string normalized;
    std::vector<Offset> shifts;
    Pattern pattern{nullptr, uregex_close};
    Breaks graphemes{nullptr, ubrk_close}, words{nullptr, ubrk_close};
    UErrorCode status = U_ZERO_ERROR;
    std::string_view source;
    bool regex = false;

    // NFC preserves grapheme boundaries, including a decomposed Hangul
    // syllable. Only record points at which the UTF-8 length delta changes.
    bool mapOffsets(std::string_view original, std::string& err) {
        const Input raw(utext_openUTF8(nullptr, original.data(), original.size(), &status), utext_close);
        const Breaks it(ubrk_open(UBRK_CHARACTER, "root", nullptr, 0, &status), ubrk_close);
        ubrk_setUText(it.get(), raw.get(), &status);
        if (!checked(err)) return false;
        size_t lastRaw = 0, lastNfc = 0;
        for (;;) {
            const auto a = ubrk_next(it.get()), b = ubrk_next(graphemes.get());
            if (a == UBRK_DONE || b == UBRK_DONE) return a == b || fail(err, "Invalid NFC boundary map");
            if (a - lastRaw != b - lastNfc) shifts.push_back({static_cast<size_t>(a), static_cast<size_t>(b)});
            lastRaw = a;
            lastNfc = b;
        }
    }

    size_t convert(size_t byte, bool toNfc) const noexcept {
        const auto it = std::upper_bound(shifts.begin(), shifts.end(), byte,
            [toNfc](size_t value, const Offset& offset) { return value < (toNfc ? offset.raw : offset.nfc); });
        if (it == shifts.begin()) return byte;
        const auto& offset = *std::prev(it);
        return toNfc ? byte - offset.raw + offset.nfc : byte - offset.nfc + offset.raw;
    }

    bool checked(std::string& err) const {
        return U_SUCCESS(status) || fail(err, u_errorName(status));
    }

public:
    bool open(std::string_view text, std::string_view query, const Search& opts, std::string& err) {
        err.clear();
        if (query.empty() || query.size() > maxBytes || !exValidUtf8(query)) return fail(err, "Invalid search text");
        source = text;
        regex = opts.regex;
        std::string needle;
        if (!regex) {
            const auto ascii = [](unsigned char c) { return c < 128; };
            if (!std::all_of(query.begin(), query.end(), ascii)) {
                if (!exNormalizeNfc(query, needle)) return fail(err, "Cannot normalize the search text");
                query = needle;
            }
            if (!std::all_of(text.begin(), text.end(), ascii)) {
                if (!exNormalizeNfc(text, normalized) || normalized.size() > maxBytes)
                    return fail(err, "Cannot normalize the document");
                if (normalized != text) text = normalized;
                else std::string{}.swap(normalized);
            }
        }
        const Input expr(utext_openUTF8(nullptr, query.data(), query.size(), &status), utext_close);
        const Input input(utext_openUTF8(nullptr, text.data(), text.size(), &status), utext_close);
        if (!checked(err)) return false;
        uint32_t flags = regex ? UREGEX_MULTILINE : UREGEX_LITERAL;
        if (!opts.matchCase) flags |= UREGEX_CASE_INSENSITIVE;
        pattern.reset(uregex_openUText(expr.get(), flags, nullptr, &status));
        if (!checked(err)) return false;
        uregex_setTimeLimit(pattern.get(), 5000, &status);
        uregex_setUText(pattern.get(), input.get(), &status);
        graphemes.reset(ubrk_open(UBRK_CHARACTER, "root", nullptr, 0, &status));
        ubrk_setUText(graphemes.get(), input.get(), &status);
        if (!normalized.empty() && !mapOffsets(source, err)) return false;
        if (opts.wholeWord) {
            words.reset(ubrk_open(UBRK_WORD, "root", nullptr, 0, &status));
            ubrk_setUText(words.get(), input.get(), &status);
        }
        return checked(err);
    }

    bool next(Range& out, std::string& err, int32_t from = -1) {
        auto* re = pattern.get();
        if (from >= 0) from = static_cast<int32_t>(convert(static_cast<size_t>(from), true));
        for (UBool match = from < 0 ? uregex_findNext(re, &status) : uregex_find(re, from, &status);
             match && U_SUCCESS(status); match = uregex_findNext(re, &status)) {
            const auto start = uregex_start(re, 0, &status);
            const auto end = uregex_end(re, 0, &status);
            if (!checked(err)) return false;
            if (!ubrk_isBoundary(graphemes.get(), start) || !ubrk_isBoundary(graphemes.get(), end)) continue;
            if (words && (!ubrk_isBoundary(words.get(), start) || !ubrk_isBoundary(words.get(), end))) continue;
            out = {convert(static_cast<size_t>(start), false), convert(static_cast<size_t>(end), false)};
            return true;
        }
        checked(err);
        return false;
    }

    bool expand(std::string_view replacement, std::string& out, size_t limit, std::string& err) {
        const auto append = [&](std::string_view part) {
            if (part.size() > limit - out.size()) return fail(err, "Replacement exceeds the byte limit");
            out.append(part);
            return true;
        };
        if (!regex) return append(replacement);
        for (size_t i = 0; i < replacement.size();) {
            const auto special = replacement.find_first_of("$\\", i);
            if (!append(replacement.substr(i, special - i))) return false;
            if (special == replacement.npos) break;
            i = special + 1;
            if (i == replacement.size()) return fail(err, "Incomplete replacement escape");
            if (replacement[special] == '\\') {
                const char c = replacement[i++];
                if (!append(c == 'n' ? "\n" : c == 'r' ? "\r" : c == 't' ? "\t" : replacement.substr(i - 1, 1)))
                    return false;
                continue;
            }
            if (replacement[i] == '$') {
                ++i;
                if (!append("$")) return false;
                continue;
            }
            int32_t group = 0;
            if (replacement[i] == '{') {
                const size_t end = replacement.find('}', ++i);
                if (end == replacement.npos) return fail(err, "Unclosed capture name");
                group = uregex_groupNumberFromCName(pattern.get(), replacement.data() + i,
                                                   static_cast<int32_t>(end - i), &status);
                i = end + 1;
            } else {
                const size_t first = i;
                while (i < replacement.size() && replacement[i] >= '0' && replacement[i] <= '9') {
                    if (group > 1000000) return fail(err, "Invalid capture number");
                    group = group * 10 + replacement[i++] - '0';
                }
                if (i == first) return fail(err, "Expected capture number");
            }
            const auto a = uregex_start(pattern.get(), group, &status);
            const auto b = uregex_end(pattern.get(), group, &status);
            if (!checked(err)) return false;
            if (a >= 0 && !append(source.substr(static_cast<size_t>(a), static_cast<size_t>(b - a)))) return false;
        }
        return true;
    }
};

} // namespace

bool ExTextDocument::find(std::string_view query, size_t from, const Search& opts, Range& out, std::string& err) const {
    Matcher matcher;
    if (!matcher.open(text(), query, opts, err)) return false;
    from = std::min(from, text().size());
    Range hit;
    if (!opts.backward) {
        if (!boundary(from)) from = exNextGrapheme(text(), from);
        if (matcher.next(hit, err, static_cast<int32_t>(from)) ||
            (err.empty() && opts.wrap && from && matcher.next(hit, err, 0))) {
            out = hit;
            return true;
        }
        return false;
    }
    bool found = false;
    while (matcher.next(hit, err)) {
        if (hit.end > from && (found || !opts.wrap)) break;
        out = hit;
        found = true;
        if (hit.end > from) from = text().size(); // wrap to the last match
    }
    return found && err.empty();
}

bool ExTextDocument::replaceMatch(Range selected, std::string_view query, std::string_view replacement,
                                  const Search& opts, Cursor before, Cursor& after, std::string& err) {
    std::string value;
    {
        Matcher matcher;
        if (!matcher.open(text(), query, opts, err)) return false;
        Range hit;
        if (selected.start > selected.end || selected.end > text().size() || !boundary(selected.start) ||
            !matcher.next(hit, err, static_cast<int32_t>(selected.start)) ||
            hit.start != selected.start || hit.end != selected.end) return false;
        if (!matcher.expand(replacement, value, byteLimit(), err)) return false;
    }
    return replace(selected.start, selected.end, value, before, after) || fail(err, "Invalid or oversized replacement");
}

size_t ExTextDocument::replaceAll(std::string_view query, std::string_view replacement, const Search& opts,
                                  Cursor before, Cursor& after, std::string& err) {
    // Build just the span between the first and last hits before mutating the
    // document. ICU advances even on empty matches. A failed edit is atomic.
    std::string value;
    size_t count = 0, begin = 0, end = 0;
    {
        Matcher matcher;
        if (!matcher.open(text(), query, opts, err)) return 0;
        Range hit;
        while (matcher.next(hit, err)) {
            if (!count) begin = end = hit.start;
            if (hit.start - end > byteLimit() - value.size()) {
                err = "Replacement exceeds the byte limit";
                return 0;
            }
            value.append(text(), end, hit.start - end);
            if (!matcher.expand(replacement, value, byteLimit(), err)) return 0;
            end = hit.end;
            ++count;
        }
    }
    if (!count || !err.empty()) return 0;
    if (replace(begin, end, value, before, after)) return count;
    err = "Invalid or oversized replacement";
    return 0;
}

bool ExTextEditor::find(std::string_view query, const Document::Search& options, std::string& err) {
    size_t from = options.backward ? start() : end();
    if (query == lastQuery && searchRevision == doc->revision() && from == emptyMatch) {
        const auto next = options.backward ? exPrevGrapheme(text(), from) : exNextGrapheme(text(), from);
        if (next == from && !options.wrap) { err.clear(); return false; }
        from = next != from ? next : options.backward ? text().size() : 0;
    }
    Document::Range out;
    if (!doc->find(query, from, options, out, err)) return false;
    lastQuery.assign(query);
    setSelection(out.start, out.end);
    searchRevision = doc->revision();
    if (out.start == out.end) emptyMatch = out.start;
    return true;
}

bool ExTextEditor::replaceMatch(std::string_view query, std::string_view value, const Document::Search& options,
                                std::string& err) {
    if (readOnly) { err = "Read-only document"; return false; }
    const auto rev = doc->revision();
    Cursor after;
    if (!doc->replaceMatch({start(), end()}, query, value, options, cursor, after, err)) return false;
    cursor = after;
    if (rev != doc->revision()) edited();
    else move(after.caret, false);
    return true;
}

size_t ExTextEditor::replaceAll(std::string_view query, std::string_view value, const Document::Search& options,
                                std::string& err) {
    if (readOnly) { err = "Read-only document"; return 0; }
    const auto rev = doc->revision();
    Cursor after;
    const auto count = doc->replaceAll(query, value, options, cursor, after, err);
    if (count) {
        cursor = after;
        if (rev != doc->revision()) edited();
        else move(after.caret, false);
    }
    return count;
}
