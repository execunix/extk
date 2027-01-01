/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// Directional glyph runs for EXGL and Cairo.
#include "exhanshape.h"
#include "extextlayout.h"

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include FT_TRUETYPE_TABLES_H

#if defined(_MSC_VER) && !EXTK_USE_EXTERNAL_ICU
#include <icu.h>
#else
#include <unicode/uchar.h>
#include <unicode/unorm2.h>
#include <unicode/uscript.h>
#include <unicode/utf8.h>
#endif

#include <algorithm>
#include <cmath>

namespace {

enum class Script : uint8_t { Common, Latin, Hangul, Arabic, Hebrew, Count };

struct Run {
    size_t start, end;
    Script script;
};

struct UnitGlyph {
    uint32_t id, cluster;
    int32_t x_advance, x_offset, y_offset;
};

// ---------------------------------------------------------------------------
// Treat out-of-range reads as zero. A zero relative offset denotes an absent table.
// ---------------------------------------------------------------------------
struct View {
    const uint8_t* p = nullptr;
    size_t n = 0;

    explicit operator bool() const { return n != 0; }
    bool has(size_t off, size_t len) const { return off <= n && len <= n - off; }
    uint16_t u16(size_t o) const { return has(o, 2) ? uint16_t(p[o] << 8 | p[o + 1]) : 0; }
    int16_t i16(size_t o) const { return int16_t(u16(o)); }
    uint32_t u32(size_t o) const { return uint32_t(u16(o)) << 16 | u16(o + 2); }
    View from(size_t o) const { return o < n ? View { p + o, n - o } : View { }; }
    View slice(size_t o, size_t len) const { return has(o, len) ? View { p + o, len } : View { }; }

    View follow16(size_t field) const
    {
        uint16_t o = u16(field);
        return o ? from(o) : View { };
    }
};

int coverage_index(View c, uint32_t g)
{
    uint32_t lo = 0, hi = c.u16(2);
    if (c.u16(0) == 1) {
        while (lo < hi) {
            uint32_t m = (lo + hi) / 2, v = c.u16(4 + 2 * m);
            if (v == g)
                return c.has(4 + 2 * m, 2) ? int(m) : -1;
            if (v < g)
                lo = m + 1;
            else
                hi = m;
        }
    } else if (c.u16(0) == 2) {
        while (lo < hi) {
            uint32_t m = (lo + hi) / 2;
            size_t r = 4 + 6 * size_t(m);
            if (!c.has(r, 6))
                hi = m;
            else if (g < c.u16(r))
                hi = m;
            else if (g > c.u16(r + 2))
                lo = m + 1;
            else
                return int(c.u16(r + 4) + (g - c.u16(r)));
        }
    }
    return -1;
}

uint32_t class_of(View d, uint32_t g)
{
    if (d.u16(0) == 1) {
        uint32_t first = d.u16(2);
        return g >= first && g - first < d.u16(4) ? d.u16(6 + 2 * size_t(g - first)) : 0;
    }
    if (d.u16(0) == 2) {
        uint32_t lo = 0, hi = d.u16(2);
        while (lo < hi) {
            uint32_t m = (lo + hi) / 2;
            size_t r = 4 + 6 * size_t(m);
            if (!d.has(r, 6))
                hi = m;
            else if (g < d.u16(r))
                hi = m;
            else if (g > d.u16(r + 2))
                lo = m + 1;
            else
                return d.u16(r + 4);
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Script and combining mark classification
// ---------------------------------------------------------------------------
bool in(uint32_t c, uint32_t a, uint32_t b) { return c >= a && c <= b; }

constexpr uint32_t kSBase = 0xAC00, kLBase = 0x1100, kVBase = 0x1161, kTBase = 0x11A7;

bool is_syllable(uint32_t c) { return in(c, 0xAC00, 0xD7A3); }
bool is_jamo_l(uint32_t c) { return in(c, 0x1100, 0x115F) || in(c, 0xA960, 0xA97C); }
bool is_jamo_v(uint32_t c) { return in(c, 0x1160, 0x11A7) || in(c, 0xD7B0, 0xD7C6); }
bool is_jamo_t(uint32_t c) { return in(c, 0x11A8, 0x11FF) || in(c, 0xD7CB, 0xD7FB); }
bool modern_l(uint32_t c) { return in(c, 0x1100, 0x1112); }
bool modern_v(uint32_t c) { return in(c, 0x1161, 0x1175); }
bool modern_t(uint32_t c) { return in(c, 0x11A8, 0x11C2); }

bool is_mark(uint32_t c)
{
    if (in(c, 0x0590, 0x08FF) || c == 0xFB1E || in(c, 0x10EC0, 0x10EFF))
        return u_charType(static_cast<UChar32>(c)) == U_NON_SPACING_MARK;
    return in(c, 0x0300, 0x036F) || in(c, 0x1AB0, 0x1AFF) || in(c, 0x1DC0, 0x1DFF) || in(c, 0x20D0, 0x20FF) || in(c, 0x302A, 0x302F) || in(c, 0xFE00, 0xFE0F) || in(c, 0xFE20, 0xFE2F) || in(c, 0xE0100, 0xE01EF);
}

int mark_order(uint32_t c) { return u_getCombiningClass(static_cast<UChar32>(c)); }

// Default-ignorable controls
bool is_ignorable(uint32_t c)
{
    return c == 0x00AD || c == 0x034F || c == 0x061C || in(c, 0x180B, 0x180F) || in(c, 0x200B, 0x200F) || in(c, 0x202A, 0x202E) || in(c, 0x2060, 0x206F) || in(c, 0xFE00, 0xFE0F) || c == 0xFEFF || in(c, 0xE0000, 0xE0FFF);
}

Script script_of(uint32_t c)
{
    if (c < 0x80)
        return in(c | 0x20, 'a', 'z') ? Script::Latin : Script::Common;
    if (is_syllable(c) || in(c, 0x1100, 0x11FF) || in(c, 0x3131, 0x318E) || in(c, 0xA960, 0xA97C) || in(c, 0xD7B0, 0xD7FB) || in(c, 0x3200, 0x321E) || in(c, 0x3260, 0x327E) || in(c, 0xFFA0, 0xFFDC) || in(c, 0x302E, 0x302F))
        return Script::Hangul;
    if (in(c, 0x0590, 0x08FF) || in(c, 0xFB1D, 0xFDFF) || in(c, 0xFE70, 0xFEFC) || in(c, 0x10EC0, 0x10EFF)) {
        const auto script = u_getIntPropertyValue(static_cast<UChar32>(c), UCHAR_SCRIPT);
        if (script == USCRIPT_ARABIC)
            return Script::Arabic;
        if (script == USCRIPT_HEBREW)
            return Script::Hebrew;
    }
    if (c == 0xAA || c == 0xBA || (in(c, 0xC0, 0x2B8) && c != 0xD7 && c != 0xF7) || in(c, 0x1D00, 0x1D25) || in(c, 0x1E00, 0x1EFF) || in(c, 0x2C60, 0x2C7F) || in(c, 0xA722, 0xA787) || in(c, 0xA78B, 0xA7FF) || in(c, 0xAB30, 0xAB64) || in(c, 0xFB00, 0xFB06) || in(c, 0xFF21, 0xFF3A) || in(c, 0xFF41, 0xFF5A) || in(c, 0x2160, 0x2188) || in(c, 0x212A, 0x212B))
        return Script::Latin;
    return Script::Common;
}

// Use the same Unicode data as exNormalizeNfc. Only try canonical Latin
// decompositions into a BMP base and a combining mark.
bool decompose_latin(uint32_t c, uint32_t& base, uint32_t& mark)
{
    if (c < 0xC0 || c > 0xFFFF || script_of(c) != Script::Latin)
        return false;
    UErrorCode status = U_ZERO_ERROR;
    const auto* nfc = unorm2_getNFCInstance(&status);
    UChar pair[2];
    if (U_FAILURE(status) || unorm2_getRawDecomposition(nfc, static_cast<UChar32>(c), pair, 2, &status) != 2
        || U_FAILURE(status) || !is_mark(pair[1]))
        return false;
    base = pair[0];
    mark = pair[1];
    return true;
}

// Replace malformed sequences with U+FFFD.
uint32_t next_utf8(std::string_view s, size_t& i)
{
    auto pos = static_cast<int32_t>(i);
    UChar32 cp;
    U8_NEXT(reinterpret_cast<const uint8_t*>(s.data()), pos, static_cast<int32_t>(s.size()), cp);
    i = static_cast<size_t>(pos);
    return cp < 0 ? 0xFFFD : static_cast<uint32_t>(cp);
}

// ---------------------------------------------------------------------------
// Glyph buffer
// ---------------------------------------------------------------------------
enum Mask : uint32_t {
    kGlobal = 1, kLjmo = 2, kVjmo = 4, kTjmo = 8,
    kIsol = 16, kInit = 32, kMedi = 64, kFina = 128
};
enum GlyphClass : uint8_t { kBase = 1, kLigature = 2, kMark = 3 };

int32_t coordinate(int64_t value) noexcept
{
    return int32_t(std::clamp<int64_t>(value, INT32_MIN, INT32_MAX));
}

struct Item {
    uint32_t cp = 0, gid = 0, cluster = 0, mask = kGlobal;
    uint8_t cls = 0;
    bool dead = false; // Consumed by a ligature
    bool ignorable = false; // Control with no substitution
    bool expanded = false; // Noninitial output of a multiple substitution
    uint16_t lig_id = 0; // Groups a ligature with its marks
    uint16_t lig_comp = 0; // One-based component index, or component count on the ligature
    int32_t space = 0; // Advance for a missing special space
    int32_t xa = 0, xo = 0, yo = 0;
    int32_t attach = -1; // Index of the base for a mark
};
using Buffer = std::vector<Item>;

// Transparent marks do not interrupt joining. Inspect neighbouring code
// points across face changes, keeping ZWJ and ZWNJ in the logical stream.
int adjacent_joining(std::string_view text, int32_t pos, bool before)
{
    const auto* bytes = reinterpret_cast<const uint8_t*>(text.data());
    const auto length = static_cast<int32_t>(text.size());
    while (before ? pos > 0 : pos < length) {
        UChar32 c;
        if (before)
            U8_PREV(bytes, 0, pos, c);
        else
            U8_NEXT(bytes, pos, length, c);
        const int type = u_getIntPropertyValue(c, UCHAR_JOINING_TYPE);
        if (type != U_JT_TRANSPARENT)
            return type;
    }
    return U_JT_NON_JOINING;
}

void arabic_forms(Buffer& buf, int before, int after)
{
    const auto joins_left = [](int type) {
        return type == U_JT_DUAL_JOINING || type == U_JT_LEFT_JOINING || type == U_JT_JOIN_CAUSING;
    };
    const auto joins_right = [](int type) {
        return type == U_JT_DUAL_JOINING || type == U_JT_RIGHT_JOINING || type == U_JT_JOIN_CAUSING;
    };
    Item* previous = nullptr;
    bool connected = false;
    const auto finish = [&](bool next) {
        if (previous)
            previous->mask |= connected ? (next ? kMedi : kFina) : (next ? kInit : kIsol);
    };
    for (auto& item : buf) {
        const int type = u_getIntPropertyValue(static_cast<UChar32>(item.cp), UCHAR_JOINING_TYPE);
        if (type == U_JT_TRANSPARENT)
            continue;
        const bool join = joins_left(before) && joins_right(type);
        finish(join);
        previous = type == U_JT_NON_JOINING || type == U_JT_JOIN_CAUSING ? nullptr : &item;
        connected = join;
        before = type;
    }
    finish(joins_left(before) && joins_right(after));
}

struct Lookup {
    uint16_t type = 0, flag = 0, mark_set = 0;
    std::vector<View> subtables;
    // Power-of-two filter of possible starting glyphs. Collisions are harmless.
    std::vector<uint64_t> starts;

    void add(uint32_t g) { starts[(g >> 6) & (starts.size() - 1)] |= uint64_t(1) << (g & 63); }
    bool may_start(uint32_t g) const { return starts[(g >> 6) & (starts.size() - 1)] >> (g & 63) & 1; }
};

struct LayoutTable {
    View data;
    bool is_gpos = false;
    std::vector<Lookup> lookups;
};

struct PlannedLookup {
    uint16_t index;
    uint32_t mask, value;
};

struct Plan {
    std::vector<PlannedLookup> gsub, gpos;
    bool gpos_has_kern = false, gpos_has_mark = false, kern_enabled = true, zero_marks = true;
};

constexpr int kMaxNesting = 6;
constexpr unsigned kMaxContext = 64;

// ---------------------------------------------------------------------------
// Apply GSUB and GPOS lookups.
// ---------------------------------------------------------------------------
class Engine {
public:
    Engine(const LayoutTable& table, View gdef_classes, View gdef_attach, View gdef_sets,
        Buffer& buf)
        : t_(table)
        , classes_(gdef_classes)
        , attach_(gdef_attach)
        , sets_(gdef_sets)
        , buf_(buf)
        , ops_(int64_t(buf.size()) * 2048 + 65536)
        , max_items_(buf.size() * 32 + 256)
    {
    }

    void run(const std::vector<PlannedLookup>& plan)
    {
        for (const auto& pl : plan) {
            if (pl.index >= t_.lookups.size())
                continue;
            const Lookup& lk = t_.lookups[pl.index];
            mask_ = pl.mask;
            value_ = pl.value;
            dirty_ = false;
            for (size_t i = 0; i < buf_.size() && ops_ > 0;) {
                const Item& it = buf_[i];
                size_t next = i + 1;
                if (!it.dead && (it.mask & mask_) && lk.may_start(it.gid) && !skipped(it, lk) && apply(lk, i, next, 0))
                    i = std::max(next, i + 1);
                else
                    i++;
            }
            if (dirty_)
                buf_.erase(std::remove_if(buf_.begin(), buf_.end(), [](const Item& x) { return x.dead; }),
                    buf_.end());
        }
    }

    uint8_t classify(uint32_t gid, uint8_t fallback) const
    {
        return classes_ ? uint8_t(class_of(classes_, gid)) : fallback;
    }

private:
    enum class Kind { Glyph, Class, Coverage };
    struct Rule {
        Kind kind;
        View def; // Class definition or base for coverage offsets
        bool test(uint32_t gid, uint16_t v) const
        {
            if (kind == Kind::Glyph)
                return gid == v;
            if (kind == Kind::Class)
                return class_of(def, gid) == v;
            return v && coverage_index(def.from(v), gid) >= 0;
        }
    };

    bool skipped(const Item& g, uint16_t flag, uint16_t mark_set) const
    {
        if ((flag & 2) && g.cls == kBase)
            return true;
        if ((flag & 4) && g.cls == kLigature)
            return true;
        if (g.cls != kMark)
            return false;
        if (flag & 8)
            return true;
        if (flag & 0x10) {
            uint32_t off = mark_set < sets_.u16(2) ? sets_.u32(4 + 4 * size_t(mark_set)) : 0;
            return !off || coverage_index(sets_.from(off), g.gid) < 0;
        }
        if (flag >> 8)
            return class_of(attach_, g.gid) != uint32_t(flag >> 8);
        return false;
    }
    bool skipped(const Item& g, const Lookup& lk) const { return skipped(g, lk.flag, lk.mark_set); }

    // Find a matching glyph in either direction, skipping invisible controls.
    template <class Test>
    int64_t step(int64_t i, int dir, const Lookup& lk, bool context, Test test)
    {
        for (i += dir; i >= 0 && i < int64_t(buf_.size()); i += dir) {
            if (--ops_ <= 0)
                return -1;
            const Item& g = buf_[size_t(i)];
            if (g.dead || skipped(g, lk))
                continue;
            bool may_skip = g.ignorable && (t_.is_gpos || context || g.cp != 0x200C);
            int r = test(g); // Match (1), mismatch (0) or unconstrained (-1)
            if (r == 1 || (r == -1 && !may_skip))
                return i;
            if (!may_skip)
                return -1;
        }
        return -1;
    }
    int64_t step_any(int64_t i, int dir, const Lookup& lk)
    {
        return step(i, dir, lk, false, [](const Item&) { return -1; });
    }

    bool match_input(size_t i, unsigned count, View vals, const Rule& rule, const Lookup& lk,
        size_t* pos)
    {
        if (!count || count > kMaxContext)
            return false;
        pos[0] = i;
        int64_t at = int64_t(i);
        for (unsigned k = 1; k < count; k++) {
            uint16_t want = vals.u16(2 * size_t(k - 1));
            at = step(at, 1, lk, false, [&](const Item& g) {
                return int((g.mask & mask_) && rule.test(g.gid, want));
            });
            if (at < 0)
                return false;
            pos[k] = size_t(at);
        }
        return true;
    }
    bool match_context(int64_t at, int dir, unsigned count, View vals, const Rule& rule,
        const Lookup& lk)
    {
        for (unsigned k = 0; k < count; k++) {
            uint16_t want = vals.u16(2 * size_t(k));
            at = step(at, dir, lk, true, [&](const Item& g) { return int(rule.test(g.gid, want)); });
            if (at < 0)
                return false;
        }
        return true;
    }

    // Execute nested lookups after a contextual match.
    void apply_records(size_t* pos, unsigned count, View recs, unsigned nrec, size_t& next,
        int depth)
    {
        size_t end = pos[count - 1] + 1;
        for (unsigned r = 0; r < nrec && ops_ > 0; r++) {
            unsigned seq = recs.u16(4 * size_t(r)), li = recs.u16(4 * size_t(r) + 2);
            if (seq >= count || li >= t_.lookups.size() || depth >= kMaxNesting)
                continue;
            const Lookup& lk = t_.lookups[li];
            if (!lk.may_start(buf_[pos[seq]].gid))
                continue;
            size_t before = buf_.size(), ignored = 0;
            if (!apply(lk, pos[seq], ignored, depth + 1))
                continue;
            size_t grown = buf_.size() - before;
            if (grown) {
                end += grown;
                for (unsigned k = seq + 1; k < count; k++)
                    pos[k] += grown;
                unsigned add = unsigned(std::min<size_t>(grown, kMaxContext - count));
                for (unsigned k = count; k-- > seq + 1;)
                    pos[k + add] = pos[k];
                for (unsigned k = 0; k < add; k++)
                    pos[seq + 1 + k] = pos[seq] + 1 + k;
                count += add;
            }
            unsigned w = 0;
            for (unsigned k = 0; k < count; k++)
                if (!buf_[pos[k]].dead)
                    pos[w++] = pos[k];
            count = w;
            if (!count)
                break;
        }
        next = end;
    }

    bool apply_context(View s, size_t i, size_t& next, const Lookup& lk, bool chain, int depth)
    {
        size_t pos[kMaxContext];
        unsigned fmt = s.u16(0);
        uint32_t gid = buf_[i].gid;
        if (fmt == 3) {
            size_t o = 2;
            unsigned nb = 0, na = 0;
            View back, ahead;
            if (chain) {
                nb = s.u16(o);
                back = s.from(o + 2);
                o += 2 + 2 * size_t(nb);
            }
            unsigned ni = s.u16(o), nrec = 0;
            o += 2;
            if (!chain) {
                nrec = s.u16(o);
                o += 2;
            }
            View input = s.from(o);
            o += 2 * size_t(ni);
            if (chain) {
                na = s.u16(o);
                ahead = s.from(o + 2);
                o += 2 + 2 * size_t(na);
                nrec = s.u16(o);
                o += 2;
            }
            Rule rule { Kind::Coverage, s };
            if (!ni || !rule.test(gid, input.u16(0)))
                return false;
            if (!match_input(i, ni, input.from(2), rule, lk, pos))
                return false;
            if (!match_context(int64_t(i), -1, nb, back, rule, lk))
                return false;
            if (!match_context(int64_t(pos[ni - 1]), 1, na, ahead, rule, lk))
                return false;
            apply_records(pos, ni, s.from(o), nrec, next, depth);
            return true;
        }
        if (fmt != 1 && fmt != 2)
            return false;
        int cov = coverage_index(s.follow16(2), gid);
        if (cov < 0)
            return false;
        Rule rb { Kind::Glyph, { } }, ri = rb, ra = rb;
        size_t sets = 4;
        unsigned set_index = unsigned(cov);
        if (fmt == 2) {
            if (chain) {
                rb = { Kind::Class, s.follow16(4) };
                ri = { Kind::Class, s.follow16(6) };
                ra = { Kind::Class, s.follow16(8) };
                sets = 10;
            } else {
                ri = { Kind::Class, s.follow16(4) };
                sets = 6;
            }
            set_index = class_of(ri.def, gid);
        }
        if (set_index >= s.u16(sets))
            return false;
        View set = s.follow16(sets + 2 + 2 * size_t(set_index));
        for (unsigned k = 0, n = set.u16(0); k < n && ops_ > 0; k++, ops_--) {
            View r = set.follow16(2 + 2 * size_t(k));
            if (!r)
                continue;
            size_t o = 0;
            unsigned nb = 0, na = 0;
            View back, ahead;
            if (chain) {
                nb = r.u16(0);
                back = r.from(2);
                o = 2 + 2 * size_t(nb);
            }
            unsigned ni = r.u16(o), nrec = 0;
            o += 2;
            if (!chain) {
                nrec = r.u16(o);
                o += 2;
            }
            if (!ni)
                continue;
            View input = r.from(o);
            o += 2 * size_t(ni - 1);
            if (chain) {
                na = r.u16(o);
                ahead = r.from(o + 2);
                o += 2 + 2 * size_t(na);
                nrec = r.u16(o);
                o += 2;
            }
            if (!match_input(i, ni, input, ri, lk, pos))
                continue;
            if (!match_context(int64_t(i), -1, nb, back, rb, lk))
                continue;
            if (!match_context(int64_t(pos[ni - 1]), 1, na, ahead, ra, lk))
                continue;
            apply_records(pos, ni, r.from(o), nrec, next, depth);
            return true;
        }
        return false;
    }

    void replace(Item& g, uint32_t gid, uint8_t fallback_class)
    {
        g.gid = gid;
        g.ignorable = false;
        g.cls = classify(gid, fallback_class);
    }

    bool apply(const Lookup& lk, size_t i, size_t& next, int depth)
    {
        for (const View& s : lk.subtables) {
            if (--ops_ <= 0)
                return false;
            if (t_.is_gpos ? apply_pos(lk, s, i, next, depth) : apply_sub(lk, s, i, next, depth))
                return true;
        }
        return false;
    }

    // GSUB
    bool apply_sub(const Lookup& lk, View s, size_t i, size_t& next, int depth)
    {
        if (lk.type == 5 || lk.type == 6)
            return apply_context(s, i, next, lk, lk.type == 6, depth);
        int cov = coverage_index(s.follow16(2), buf_[i].gid);
        if (cov < 0)
            return false;
        size_t slot = 6 + 2 * size_t(cov);
        switch (lk.type) {
        case 1: {
            uint32_t g;
            if (s.u16(0) == 1)
                g = uint16_t(buf_[i].gid + s.u16(4));
            else if (s.u16(0) == 2 && cov < s.u16(4))
                g = s.u16(slot);
            else
                return false;
            replace(buf_[i], g, buf_[i].cls);
            return true;
        }
        case 2: {
            if (s.u16(0) != 1 || cov >= s.u16(4))
                return false;
            View seq = s.follow16(slot);
            unsigned n = seq.u16(0);
            if (!seq.has(2, 2 * size_t(n)))
                return false;
            if (n == 0) {
                buf_[i].dead = dirty_ = true;
                return true;
            }
            if (buf_.size() + n > max_items_)
                return false;
            Item proto = buf_[i];
            if (n > 1) {
                ops_ -= int64_t((buf_.size() - i) / 8);
                buf_.insert(buf_.begin() + ptrdiff_t(i) + 1, n - 1, proto);
            }
            for (unsigned k = 0; k < n; k++) {
                replace(buf_[i + k], seq.u16(2 + 2 * size_t(k)), proto.cls == kLigature ? uint8_t(kBase) : proto.cls);
                buf_[i + k].expanded = k > 0;
            }
            next = i + n;
            return true;
        }
        case 3: {
            if (s.u16(0) != 1 || cov >= s.u16(4))
                return false;
            View set = s.follow16(slot);
            if (!value_ || value_ > set.u16(0))
                return false;
            replace(buf_[i], set.u16(2 * size_t(value_)), buf_[i].cls);
            return true;
        }
        case 4: {
            if (s.u16(0) != 1 || cov >= s.u16(4))
                return false;
            View set = s.follow16(slot);
            size_t pos[kMaxContext];
            for (unsigned k = 0, n = set.u16(0); k < n && ops_ > 0; k++, ops_--) {
                View lig = set.follow16(2 + 2 * size_t(k));
                unsigned nc = lig.u16(2);
                if (!match_input(i, nc, lig.from(4), Rule { Kind::Glyph, { } }, lk, pos))
                    continue;
                ligate(pos, nc, lig.u16(0));
                next = pos[nc - 1] + 1;
                return true;
            }
            return false;
        }
        }
        return false;
    }

    void ligate(const size_t* pos, unsigned count, uint32_t gid)
    {
        Item& first = buf_[pos[0]];
        if (count == 1) {
            replace(first, gid, first.cls);
            return;
        }
        bool rest_marks = true;
        for (unsigned k = 1; k < count; k++)
            rest_marks &= buf_[pos[k]].cls == kMark;
        bool real = !rest_marks; // Combining a base with marks does not create a ligature.
        uint16_t id = 0;
        if (real)
            id = ++next_lig_ ? next_lig_ : ++next_lig_;

        unsigned done = 0; // Components consumed so far
        size_t last = pos[count - 1];
        for (unsigned k = 0; k < count && real; k++) {
            const Item& c = buf_[pos[k]];
            unsigned own = c.cls == kLigature && c.lig_id ? std::max<unsigned>(1, c.lig_comp) : 1;
            uint16_t old = c.lig_id;
            size_t stop = k + 1 < count ? pos[k + 1] : buf_.size();
            for (size_t j = pos[k] + 1; j < stop; j++) {
                Item& m = buf_[j];
                if (m.dead)
                    continue;
                if (m.cls != kMark || (j > last && (!old || m.lig_id != old))) {
                    if (j > last)
                        break;
                    continue;
                }
                unsigned at = old && m.lig_id == old && m.lig_comp ? std::min<unsigned>(m.lig_comp, own) : own;
                m.lig_id = id;
                m.lig_comp = uint16_t(done + at);
            }
            done += own;
        }
        uint32_t cluster = first.cluster, tail = buf_[last].cluster;
        for (size_t j = pos[0]; j <= last; j++)
            cluster = std::min(cluster, buf_[j].cluster);
        for (size_t j = pos[0]; j <= last; j++)
            buf_[j].cluster = cluster;
        for (size_t j = last + 1; j < buf_.size() && buf_[j].cluster == tail; j++)
            buf_[j].cluster = cluster;
        for (unsigned k = 1; k < count; k++)
            buf_[pos[k]].dead = true;
        dirty_ = true;
        replace(first, gid, real ? uint8_t(kLigature) : first.cls);
        if (real) {
            first.lig_id = id;
            first.lig_comp = uint16_t(std::min(done, 0xFFFFu));
            first.expanded = false;
        }
    }

    // GPOS
    static size_t value_size(unsigned fmt)
    {
        size_t n = 0;
        for (; fmt; fmt &= fmt - 1)
            n += 2;
        return n;
    }
    static void add_value(Item& g, View s, size_t o, unsigned fmt)
    {
        if (fmt & 1) {
            g.xo = coordinate(int64_t(g.xo) + s.i16(o));
            o += 2;
        }
        if (fmt & 2) {
            g.yo = coordinate(int64_t(g.yo) + s.i16(o));
            o += 2;
        }
        if (fmt & 4) {
            g.xa = coordinate(int64_t(g.xa) + s.i16(o));
        }
    }

    bool attach_mark(size_t mark, size_t base, View mark_array, unsigned mark_index, View base_array,
        size_t anchor_row, unsigned class_count)
    {
        if (mark_index >= mark_array.u16(0))
            return false;
        size_t rec = 2 + 4 * size_t(mark_index);
        unsigned cls = mark_array.u16(rec);
        if (cls >= class_count)
            return false;
        View ma = mark_array.follow16(rec + 2), ba = base_array.follow16(anchor_row + 2 * size_t(cls));
        if (!ma || !ba)
            return false;
        Item& m = buf_[mark];
        m.xo = ba.i16(2) - ma.i16(2);
        m.yo = ba.i16(4) - ma.i16(4);
        m.attach = int32_t(base);
        return true;
    }

    bool apply_pos(const Lookup& lk, View s, size_t i, size_t& next, int depth)
    {
        if (lk.type == 7 || lk.type == 8)
            return apply_context(s, i, next, lk, lk.type == 8, depth);
        int cov = coverage_index(s.follow16(2), buf_[i].gid);
        if (cov < 0)
            return false;
        unsigned fmt = s.u16(0);
        switch (lk.type) {
        case 1: {
            unsigned vf = s.u16(4);
            if (fmt == 1)
                add_value(buf_[i], s, 6, vf);
            else if (fmt == 2 && cov < s.u16(6))
                add_value(buf_[i], s, 8 + value_size(vf) * size_t(cov), vf);
            else
                return false;
            return true;
        }
        case 2: {
            int64_t j = step_any(int64_t(i), 1, lk);
            if (j < 0)
                return false;
            unsigned vf1 = s.u16(4), vf2 = s.u16(6);
            size_t s1 = value_size(vf1), s2 = value_size(vf2);
            uint32_t second = buf_[size_t(j)].gid;
            View v;
            if (fmt == 1) {
                if (cov >= s.u16(8))
                    return false;
                View set = s.follow16(10 + 2 * size_t(cov));
                size_t rec = 2 + s1 + s2;
                uint32_t lo = 0, hi = set.u16(0);
                while (lo < hi) {
                    uint32_t m = (lo + hi) / 2, g = set.u16(2 + rec * m);
                    if (g == second) {
                        v = set.from(2 + rec * m + 2);
                        break;
                    }
                    if (g < second)
                        lo = m + 1;
                    else
                        hi = m;
                }
                if (lo >= hi)
                    return false;
            } else if (fmt == 2) {
                uint32_t c1 = class_of(s.follow16(8), buf_[i].gid), c2 = class_of(s.follow16(10), second);
                uint32_t n1 = s.u16(12), n2 = s.u16(14);
                if (c1 >= n1 || c2 >= n2)
                    return false;
                v = s.from(16 + (size_t(c1) * n2 + c2) * (s1 + s2));
            } else {
                return false;
            }
            add_value(buf_[i], v, 0, vf1);
            add_value(buf_[size_t(j)], v, s1, vf2);
            next = size_t(j) + (vf2 ? 1 : 0);
            return true;
        }
        case 4:
        case 5: {
            if (fmt != 1 || buf_[i].cls != kMark)
                return false;
            View base_cov = s.follow16(4);
            int64_t j = int64_t(i);
            int bi = -1;
            while (--j >= 0) {
                if (--ops_ <= 0)
                    return false;
                const Item& g = buf_[size_t(j)];
                if (g.dead || g.cls == kMark || g.ignorable)
                    continue;
                bi = coverage_index(base_cov, g.gid);
                if (bi >= 0 || !g.expanded)
                    break;
            }
            if (j < 0 || bi < 0)
                return false;
            unsigned classes = s.u16(6);
            View marks = s.follow16(8), bases = s.follow16(10);
            if (bi >= bases.u16(0))
                return false;
            if (lk.type == 4)
                return attach_mark(i, size_t(j), marks, unsigned(cov), bases,
                    2 + 2 * size_t(classes) * size_t(bi), classes);
            View lig = bases.follow16(2 + 2 * size_t(bi));
            unsigned comps = lig.u16(0);
            if (!comps)
                return false;
            const Item &m = buf_[i], &g = buf_[size_t(j)];
            unsigned c = comps - 1;
            if (m.lig_id && m.lig_id == g.lig_id && m.lig_comp)
                c = std::min<unsigned>(m.lig_comp, comps) - 1;
            return attach_mark(i, size_t(j), marks, unsigned(cov), lig, 2 + 2 * size_t(classes) * c, classes);
        }
        case 6: {
            if (fmt != 1 || buf_[i].cls != kMark)
                return false;
            int64_t j = int64_t(i);
            while (--j >= 0) {
                if (--ops_ <= 0)
                    return false;
                const Item& g = buf_[size_t(j)];
                if (g.dead || g.ignorable || skipped(g, uint16_t(lk.flag & ~0xE), lk.mark_set))
                    continue;
                break;
            }
            if (j < 0 || buf_[size_t(j)].cls != kMark)
                return false;
            const Item &a = buf_[i], &b = buf_[size_t(j)];
            // Do not stack marks belonging to different ligature components.
            if (a.lig_id != b.lig_id ? !((a.lig_id && !a.lig_comp) || (b.lig_id && !b.lig_comp))
                                     : (a.lig_id && a.lig_comp != b.lig_comp))
                return false;
            int bi = coverage_index(s.follow16(4), b.gid);
            View bases = s.follow16(10);
            if (bi < 0 || bi >= bases.u16(0))
                return false;
            unsigned classes = s.u16(6);
            return attach_mark(i, size_t(j), s.follow16(8), unsigned(cov), bases,
                2 + 2 * size_t(classes) * size_t(bi), classes);
        }
        }
        return false;
    }

    const LayoutTable& t_;
    View classes_, attach_, sets_;
    Buffer& buf_;
    int64_t ops_;
    size_t max_items_;
    uint32_t mask_ = kGlobal, value_ = 1;
    uint16_t next_lig_ = 0;
    bool dirty_ = false;
};

std::vector<Run> itemize(std::string_view s)
{
    std::vector<Run> runs;
    for (size_t i = 0; i < s.size();) {
        size_t at = i;
        Script sc = script_of(next_utf8(s, i));
        if (runs.empty())
            runs.push_back({ 0, i, sc });
        else if (sc == Script::Common || sc == runs.back().script)
            runs.back().end = i;
        else if (runs.back().script == Script::Common)
            runs.back().script = sc, runs.back().end = i;
        else
            runs.push_back({ at, i, sc });
    }
    return runs;
}

// The font is already open and its collection index has been selected.
// Copy only small, immutable tables. FreeType owns the outlines.
struct ShapeData {
    std::vector<std::vector<uint8_t>> tables;
    View cmap, hmtx, kern;
    View gdef_classes, gdef_attach, gdef_sets;
    int upem = 0;
    uint32_t glyphs = 0, hmetrics = 0;
    unsigned cmap_format = 0;
    uint32_t space_glyph = 0;
    uint16_t latin1[256] = { };
    bool latin1_ready = false;
    LayoutTable gsub, gpos;
    Plan plans[2][int(Script::Count)]; // Proportional and fixed-cell plans by script

    View table(FT_Face face, FT_ULong tag)
    {
        FT_ULong length = 0;
        if (FT_Load_Sfnt_Table(face, tag, 0, nullptr, &length) || !length || length > face->stream->size)
            return { };
        auto& data = tables.emplace_back(length);
        if (FT_Load_Sfnt_Table(face, tag, 0, data.data(), &length) || length != data.size())
            return { };
        return { data.data(), data.size() };
    }

    bool parse(FT_Face face)
    {
        if (!face || !FT_IS_SCALABLE(face) || !FT_IS_SFNT(face) || !face->stream || face->num_glyphs <= 0 || face->num_glyphs > 65535)
            return false;
        const auto* hhea = static_cast<const TT_HoriHeader*>(FT_Get_Sfnt_Table(face, ft_sfnt_hhea));
        upem = face->units_per_EM;
        if (!hhea || upem < 16 || upem > 16384)
            return false;
        glyphs = uint32_t(face->num_glyphs);
        hmetrics = hhea->number_Of_HMetrics;
        hmtx = table(face, FT_MAKE_TAG('h', 'm', 't', 'x'));
        if (!hmetrics || hmetrics > glyphs || !hmtx.has(0, 4 * size_t(hmetrics)))
            return false;
        if (!pick_cmap(table(face, FT_MAKE_TAG('c', 'm', 'a', 'p'))))
            return false;
        for (uint32_t c = 0; c < 256; c++)
            latin1[c] = uint16_t(map(c));
        latin1_ready = true;
        kern = table(face, FT_MAKE_TAG('k', 'e', 'r', 'n'));
        View gdef = table(face, FT_MAKE_TAG('G', 'D', 'E', 'F'));
        if (gdef.u16(0) == 1) {
            gdef_classes = gdef.follow16(4);
            gdef_attach = gdef.follow16(10);
            if (gdef.u16(2) >= 2)
                gdef_sets = gdef.follow16(12);
        }
        load_layout(gsub, table(face, FT_MAKE_TAG('G', 'S', 'U', 'B')), false);
        load_layout(gpos, table(face, FT_MAKE_TAG('G', 'P', 'O', 'S')), true);
        space_glyph = map(' ');

        for (int fixed : { 0, 1 })
            for (Script s : { Script::Common, Script::Latin, Script::Hangul, Script::Arabic, Script::Hebrew })
                plans[fixed][int(s)] = make_plan(s, fixed);
        return true;
    }

    bool pick_cmap(View t)
    {
        int best = -1;
        for (unsigned i = 0, n = t.u16(2); i < n; i++) {
            size_t r = 4 + 8 * size_t(i);
            unsigned pid = t.u16(r), eid = t.u16(r + 2);
            View s = t.from(t.u32(r + 4));
            unsigned fmt = s.u16(0);
            if (fmt != 4 && fmt != 12)
                continue;
            s = s.slice(0, fmt == 4 ? s.u16(2) : s.u32(4));
            if (fmt == 4 && (!s.u16(6) || (s.u16(6) & 1) || !s.has(16, 4 * size_t(s.u16(6)))))
                continue;
            if (fmt == 12 && (!s.u32(12) || s.u32(12) > (s.n - 16) / 12))
                continue;
            int score = pid == 3 && eid == 10 ? 6 : pid == 0 && (eid == 4 || eid == 6) ? 5
                : pid == 3 && eid == 1                                                 ? 3
                : pid == 0 && eid != 5                                                 ? 2
                                                                                       : -1;
            if (score > best) {
                best = score;
                cmap = s;
                cmap_format = fmt;
            }
        }
        return best >= 0;
    }

    uint32_t map(uint32_t c) const
    {
        if (c < 256 && latin1_ready)
            return latin1[c];
        uint32_t g = 0;
        if (cmap_format == 12) {
            uint32_t lo = 0, hi = uint32_t(std::min<size_t>(cmap.u32(12), cmap.n / 12));
            while (lo < hi) {
                uint32_t m = (lo + hi) / 2;
                size_t r = 16 + 12 * size_t(m);
                if (c < cmap.u32(r))
                    hi = m;
                else if (c > cmap.u32(r + 4))
                    lo = m + 1;
                else {
                    g = cmap.u32(r + 8) + (c - cmap.u32(r));
                    break;
                }
            }
        } else if (c <= 0xFFFF) {
            uint32_t segs = cmap.u16(6) / 2, lo = 0, hi = segs;
            size_t ends = 14, starts = ends + 2 * size_t(segs) + 2, deltas = starts + 2 * size_t(segs),
                   ranges = deltas + 2 * size_t(segs);
            while (lo < hi) {
                uint32_t m = (lo + hi) / 2;
                if (c > cmap.u16(ends + 2 * size_t(m)))
                    lo = m + 1;
                else
                    hi = m;
            }
            size_t k = 2 * size_t(lo);
            if (lo < segs && c >= cmap.u16(starts + k)) {
                uint16_t delta = cmap.u16(deltas + k), ro = cmap.u16(ranges + k);
                if (!ro)
                    g = uint16_t(c + delta);
                else {
                    g = cmap.u16(ranges + k + ro + 2 * size_t(c - cmap.u16(starts + k)));
                    if (g)
                        g = uint16_t(g + delta);
                }
            }
        }
        return g < glyphs ? g : 0;
    }

    int adv(uint32_t g) const
    {
        return g < glyphs ? hmtx.u16(4 * size_t(std::min(g, hmetrics - 1))) : 0;
    }
    void load_layout(LayoutTable& t, View data, bool is_gpos)
    {
        t.is_gpos = is_gpos;
        if (data.u16(0) != 1)
            return;
        t.data = data;
        View list = data.follow16(8);
        unsigned n = list.u16(0);
        // Bound expansion of overlapping or malformed lookup tables.
        int64_t subtables_left = 500000, budget = 500000;
        t.lookups.resize(std::min<size_t>(n, list.n / 2));
        size_t words = 8; // Limit start filters to about 4 MiB per layout table.
        while (words * 64 < glyphs && words * 2 * t.lookups.size() <= 524288)
            words *= 2;
        for (size_t i = 0; i < t.lookups.size(); i++) {
            Lookup& lk = t.lookups[i];
            View l = list.follow16(2 + 2 * i);
            lk.starts.assign(words, 0);
            lk.type = l.u16(0);
            lk.flag = l.u16(2);
            unsigned count = l.u16(4);
            if (lk.flag & 0x10)
                lk.mark_set = l.u16(6 + 2 * size_t(count));
            const unsigned ext = is_gpos ? 9 : 7;
            const bool is_ext = lk.type == ext;
            for (unsigned k = 0; k < count && subtables_left > 0; k++, subtables_left--) {
                View s = l.follow16(6 + 2 * size_t(k));
                if (is_ext) {
                    if (s.u16(0) != 1 || s.u16(2) == ext)
                        continue;
                    if (lk.type != ext && lk.type != s.u16(2))
                        continue;
                    lk.type = s.u16(2);
                    s = s.from(s.u32(4));
                }
                if (!s)
                    continue;
                lk.subtables.push_back(s);
                bool ctx = is_gpos ? lk.type == 7 || lk.type == 8 : lk.type == 5 || lk.type == 6;
                View cov = s.follow16(2);
                if (ctx && s.u16(0) == 3) {
                    bool chain = lk.type == (is_gpos ? 8 : 6);
                    cov = s.follow16(chain ? 6 + 2 * size_t(s.u16(2)) : 6);
                }
                add_coverage(lk, cov, budget);
            }
        }
    }

    static void add_coverage(Lookup& lk, View c, int64_t& budget)
    {
        unsigned n = c.u16(2);
        for (unsigned i = 0; i < n; i++) {
            if (budget <= 0) { // Fall back to testing all glyphs.
                std::fill(lk.starts.begin(), lk.starts.end(), ~uint64_t(0));
                return;
            }
            if (c.u16(0) == 1) {
                if (!c.has(4 + 2 * size_t(i), 2))
                    return;
                lk.add(c.u16(4 + 2 * size_t(i)));
                if (i % 64 == 0)
                    budget--;
            } else {
                size_t r = 4 + 6 * size_t(i);
                if (!c.has(r, 6))
                    return;
                uint32_t a = c.u16(r), b = c.u16(r + 2);
                budget -= 1 + (b >= a ? (b - a) / 64 : 0);
                for (uint32_t g = a; g <= b; g++)
                    lk.add(g);
            }
        }
    }

    // OpenType feature selection
    View find_langsys(const LayoutTable& t, Script script, uint32_t language) const
    {
        View list = t.data.follow16(4);
        unsigned n = list.u16(0);
        const uint32_t dflt = FT_MAKE_TAG('D', 'F', 'L', 'T'), latn = FT_MAKE_TAG('l', 'a', 't', 'n');
        uint32_t own = script == Script::Hangul ? FT_MAKE_TAG('h', 'a', 'n', 'g')
            : script == Script::Arabic          ? FT_MAKE_TAG('a', 'r', 'a', 'b')
            : script == Script::Hebrew          ? FT_MAKE_TAG('h', 'e', 'b', 'r')
            : script == Script::Latin           ? latn
                                                : dflt;
        for (uint32_t want : { own, dflt, FT_MAKE_TAG('d', 'f', 'l', 't'), latn }) {
            for (unsigned i = 0; i < n; i++) {
                size_t r = 2 + 6 * size_t(i);
                if (list.u32(r) != want)
                    continue;
                View s = list.follow16(r + 4);
                for (unsigned k = 0, m = language ? s.u16(2) : 0; k < m; k++)
                    if (s.u32(4 + 6 * size_t(k)) == language)
                        return s.follow16(4 + 6 * size_t(k) + 4);
                return s.follow16(0);
            }
        }
        return { };
    }

    struct Enabled {
        uint32_t tag, mask, value;
    };

    void collect(const LayoutTable& t, Script script, uint32_t language,
        const std::vector<Enabled>& on, std::vector<PlannedLookup>& out, Plan* found) const
    {
        View ls = find_langsys(t, script, language), features = t.data.follow16(6);
        if (!ls)
            return;
        auto add = [&](unsigned fi, bool required) {
            if (fi >= features.u16(0))
                return;
            uint32_t tag = features.u32(2 + 6 * size_t(fi));
            if (found && tag == FT_MAKE_TAG('k', 'e', 'r', 'n'))
                found->gpos_has_kern = true;
            if (found && tag == FT_MAKE_TAG('m', 'a', 'r', 'k'))
                found->gpos_has_mark = true;
            uint32_t mask = required ? uint32_t(kGlobal) : 0, value = 1;
            for (const Enabled& e : on)
                if (e.tag == tag && e.value)
                    mask |= e.mask, value = e.value;
            if (!mask)
                return;
            View f = features.follow16(2 + 6 * size_t(fi) + 4);
            for (unsigned k = 0, n = f.u16(2); k < n && out.size() < 65536; k++)
                if (f.has(4 + 2 * size_t(k), 2))
                    out.push_back({ f.u16(4 + 2 * size_t(k)), mask, value });
        };
        if (ls.u16(2) != 0xFFFF)
            add(ls.u16(2), true);
        for (unsigned i = 0, n = ls.u16(4); i < n; i++)
            if (ls.has(6 + 2 * size_t(i), 2))
                add(ls.u16(6 + 2 * size_t(i)), false);
        std::stable_sort(out.begin(), out.end(),
            [](const PlannedLookup& a, const PlannedLookup& b) { return a.index < b.index; });
        size_t w = 0;
        for (const PlannedLookup& p : out) {
            if (w && out[w - 1].index == p.index) {
                out[w - 1].mask |= p.mask;
                out[w - 1].value = std::max(out[w - 1].value, p.value);
            } else {
                out[w++] = p;
            }
        }
        out.resize(w);
    }

    Plan make_plan(Script script, bool fixed) const
    {
        std::vector<Enabled> on;
        const auto def = [&](const char* s, uint32_t mask = kGlobal) {
            on.push_back({ FT_MAKE_TAG(s[0], s[1], s[2], s[3]), mask, 1 });
        };
        for (const char* s : { "rvrn", "ccmp", "locl", "rlig", "rclt",
                 "abvm", "blwm", "mark", "mkmk", "dist" })
            def(s);
        if (script == Script::Arabic || script == Script::Hebrew) {
            def("rtla");
            if (script == Script::Arabic) {
                def("isol", kIsol);
                def("init", kInit);
                def("medi", kMedi);
                def("fina", kFina);
            }
        } else {
            def("ltra");
            def("ltrm");
        }
        if (!fixed) {
            def("kern");
            def("liga");
            def("clig");
        }
        // Contextual alternates can replace ordinary spaces in a Hangul run.
        if (script == Script::Hangul) {
            def("ljmo", kLjmo);
            def("vjmo", kVjmo);
            def("tjmo", kTjmo);
        } else
            def("calt");
        Plan p;
        collect(gsub, script, 0, on, p.gsub, nullptr);
        collect(gpos, script, 0, on, p.gpos, &p);
        p.kern_enabled = !fixed;
        p.zero_marks = script != Script::Hangul;
        return p;
    }

    // Prefer a precomposed glyph when available.
    void put(Buffer& b, uint32_t cp, uint32_t cluster, uint32_t mask = kGlobal) const
    {
        Item it;
        it.cp = cp;
        it.cluster = cluster;
        it.mask = mask;
        it.ignorable = is_ignorable(cp);
        it.gid = map(cp);
        if (!it.gid && !it.ignorable)
            substitute(it);
        b.push_back(it);
    }

    // Approximate missing spaces and hyphens from the same face.
    void substitute(Item& it) const
    {
        uint32_t c = it.cp;
        if (c == 0x2011)
            it.gid = map(0x2010) ? map(0x2010) : map('-');
        if (c == 0x2010)
            it.gid = map('-');
        if (!space_glyph)
            return;
        auto em = [&](int parts) { return (upem + parts / 2) / parts; };
        int w = c == 0x2000 || c == 0x2002 ? em(2) : c == 0x2001 || c == 0x2003 || c == 0x3000 ? upem
            : c == 0x2004                                                                      ? em(3)
            : c == 0x2005                                                                      ? em(4)
            : c == 0x2006                                                                      ? em(6)
            : c == 0x2009 || c == 0x202F                                                       ? em(5)
            : c == 0x200A                                                                      ? em(16)
            : c == 0x2007                                                                      ? adv(map('0'))
            : c == 0x2008                                                                      ? adv(map('.'))
                                                                                               : 0;
        if (w || c == 0x00A0)
            it.gid = space_glyph;
        it.space = w;
    }

    bool put_syllable(Buffer& b, uint32_t l, uint32_t v, uint32_t t, uint32_t cluster) const
    {
        if (modern_l(l) && modern_v(v) && (!t || modern_t(t))) {
            uint32_t s = kSBase + ((l - kLBase) * 21 + (v - kVBase)) * 28 + (t ? t - kTBase : 0);
            if (map(s))
                return put(b, s, cluster), true;
        }
        if (!map(l) || !map(v) || (t && !map(t)))
            return false;
        put(b, l, cluster, kGlobal | kLjmo);
        put(b, v, cluster, kGlobal | kVjmo);
        if (t)
            put(b, t, cluster, kGlobal | kTjmo);
        return true;
    }

    Buffer normalize(std::string_view s, uint32_t cluster_base, bool rtl = false) const
    {
        struct Ch {
            uint32_t cp, cluster;
        };
        std::vector<Ch> in_;
        in_.reserve(s.size());
        for (size_t i = 0; i < s.size();) {
            uint32_t at = uint32_t(i);
            auto c = next_utf8(s, i);
            if (rtl) {
                const auto mirrored = static_cast<uint32_t>(u_charMirror(static_cast<UChar32>(c)));
                if (mirrored != c && map(mirrored))
                    c = mirrored;
            }
            in_.push_back({ c, cluster_base + at });
        }
        auto cp = [&](size_t i) { return i < in_.size() ? in_[i].cp : 0; };
        Buffer out;
        out.reserve(in_.size());
        std::vector<uint32_t> marks;
        for (size_t i = 0; i < in_.size();) {
            uint32_t c = in_[i].cp, cl = in_[i].cluster;
            size_t used = 1;
            if (is_jamo_l(c) && is_jamo_v(cp(i + 1))) {
                uint32_t t = is_jamo_t(cp(i + 2)) ? cp(i + 2) : 0;
                if (put_syllable(out, c, cp(i + 1), t, cl)) {
                    i += t ? 3 : 2;
                    continue;
                }
            } else if (is_syllable(c)) {
                uint32_t s0 = c - kSBase, l = kLBase + s0 / 588, v = kVBase + s0 / 28 % 21, t = s0 % 28;
                bool more = !t && is_jamo_t(cp(i + 1));
                uint32_t tc = more ? cp(i + 1) : t ? kTBase + t
                                                   : 0;
                if ((more || !map(c)) && put_syllable(out, l, v, tc, cl)) {
                    i += more ? 2 : 1;
                    continue;
                }
            } else if (!is_mark(c)) {
                marks.clear();
                if (!map(c)) { // Try a canonical decomposition if the composed form is absent.
                    uint32_t base = c, b2, m2;
                    while (!map(base) && decompose_latin(base, b2, m2) && map(m2)) {
                        marks.insert(marks.begin(), m2);
                        base = b2;
                    }
                    if (map(base))
                        c = base;
                    else
                        marks.clear();
                }
                while (is_mark(cp(i + used)))
                    marks.push_back(cp(i + used++));

                // ICU already ordered and composed the display text. A decomposed
                // replacement above is used only when the original glyph is missing.
                put(out, c, cl);
                for (const auto m : marks)
                    put(out, m, cl);
                i += used;
                continue;
            }
            // Keep a following mark in the cluster of its base.
            if (is_mark(c) && !out.empty())
                cl = out.back().cluster;
            put(out, c, cl);
            i++;
        }
        for (size_t i = 1; i < out.size(); i++)
            if (out[i].cp == 0x200D)
                out[i].cluster = out[i - 1].cluster;
        return out;
    }

    // Kerning and mark placement
    int kern_pair(uint32_t a, uint32_t b) const
    {
        if (kern.u16(0) != 0)
            return 0;
        int total = 0;
        size_t o = 4;
        uint32_t want = a << 16 | b;
        for (unsigned i = 0, n = kern.u16(2); i < n && kern.has(o, 14); i++) {
            unsigned cov = kern.u16(o + 4);
            if (cov >> 8 == 0 && (cov & 7) == 1) {
                uint32_t lo = 0, hi = kern.u16(o + 6);
                while (lo < hi) {
                    uint32_t m = (lo + hi) / 2, v = kern.u32(o + 14 + 6 * size_t(m));
                    if (v == want) {
                        int k = kern.i16(o + 14 + 6 * size_t(m) + 4);
                        total = cov & 8 ? k : total + k;
                        break;
                    }
                    if (v < want)
                        lo = m + 1;
                    else
                        hi = m;
                }
            }
            size_t len = kern.u16(o + 2);
            if (len < 14)
                break;
            o += len;
        }
        return total;
    }

    struct Box {
        float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        bool ok = false;
    };

    static Box bounds(const ExHanShape::Font& font, uint32_t glyph)
    {
        if (!font.lock)
            return { };
        const auto face = font.lock(font.context);
        if (!face)
            return { };
        Box box;
        if (!FT_Load_Glyph(face, glyph, FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP | FT_LOAD_IGNORE_TRANSFORM) && face->glyph->format == FT_GLYPH_FORMAT_OUTLINE && face->glyph->outline.n_points) {
            FT_BBox b;
            FT_Outline_Get_CBox(&face->glyph->outline, &b);
            box = { float(b.xMin), float(b.yMin), float(b.xMax), float(b.yMax), true };
        }
        if (font.unlock)
            font.unlock(font.context);
        return box;
    }
    // Position marks geometrically when the font provides no mark anchors.
    void place_marks(const ExHanShape::Font& font, Buffer& buf) const
    {
        for (size_t i = 0; i < buf.size(); i++) {
            if (is_mark(buf[i].cp) || !(i + 1 < buf.size() && is_mark(buf[i + 1].cp)))
                continue;
            Box base = bounds(font, buf[i].gid);
            if (!base.ok)
                base = { 0, 0, float(buf[i].xa), 0, true };
            const float space = float(upem) / 16;
            for (size_t k = i + 1; k < buf.size() && is_mark(buf[k].cp); k++) {
                Item& m = buf[k];
                if (m.ignorable || !m.gid)
                    continue;
                m.xa = 0;
                m.attach = int32_t(i);
                Box b = bounds(font, m.gid);
                if (!b.ok)
                    continue;
                m.xo = int32_t(std::lround((base.x0 + base.x1 - b.x0 - b.x1) / 2));
                int order = mark_order(m.cp);
                if (order == 230 || order == 232 || order == 234) {
                    m.yo = std::max(0, int32_t(std::lround(base.y1 + space - b.y0)));
                    base.y1 = b.y1 + float(m.yo);
                } else if (order == 220 || order == 233) {
                    m.yo = std::min(0, int32_t(std::lround(base.y0 - space - b.y1)));
                    base.y0 = b.y0 + float(m.yo);
                }
            }
        }
    }

    void shape_run(const ExHanShape::Font& font, std::string_view display, size_t offset,
        const Run& run, bool fixed, bool rtl, std::vector<UnitGlyph>& out) const
    {
        const auto& plan = plans[fixed][int(run.script)];
        const auto text = display.substr(offset + run.start, run.end - run.start);
        Buffer buf = normalize(text, uint32_t(run.start), rtl);
        if (buf.empty())
            return;
        if (rtl && run.script == Script::Arabic)
            arabic_forms(buf, adjacent_joining(display, int32_t(offset + run.start), true),
                adjacent_joining(display, int32_t(offset + run.end), false));
        {
            Engine e(gsub, gdef_classes, gdef_attach, gdef_sets, buf);
            for (Item& it : buf)
                it.cls = e.classify(it.gid, is_mark(it.cp) ? kMark : kBase);
            e.run(plan.gsub);
        }
        for (Item& it : buf) {
            // Substitutions, including nested lookups, supply new indices.
            if (it.gid >= glyphs)
                it.gid = 0;
            it.xa = it.space ? it.space : adv(it.gid);
        }
        Engine(gpos, gdef_classes, gdef_attach, gdef_sets, buf).run(plan.gpos);
        if (!plan.gpos_has_mark)
            place_marks(font, buf);
        if (kern && plan.kern_enabled && !plan.gpos_has_kern) {
            size_t prev = buf.size();
            for (size_t i = 0; i < buf.size(); i++) {
                if (buf[i].cls == kMark || buf[i].attach >= 0 || buf[i].ignorable)
                    continue;
                if (prev < buf.size()) {
                    // Split kerning across the caret, compensating the second origin.
                    const int adjustment = kern_pair(buf[prev].gid, buf[i].gid);
                    const int right = adjustment / 2;
                    buf[prev].xa = coordinate(int64_t(buf[prev].xa) + adjustment - right);
                    buf[i].xa = coordinate(int64_t(buf[i].xa) + right);
                    buf[i].xo = coordinate(int64_t(buf[i].xo) + right);
                }
                prev = i;
            }
        }
        for (Item& it : buf) {
            if (it.ignorable) {
                it.gid = space_glyph;
                it.xa = it.xo = it.yo = 0;
            } else if (plan.zero_marks && it.cls == kMark) {
                it.xa = 0;
            }
        }
        // Convert attachment offsets into coordinates relative to the pen.
        int64_t pen = 0;
        std::vector<int64_t> pens(buf.size());
        for (size_t i = 0; i < buf.size(); i++) {
            Item& it = buf[i];
            // The logical pen starts at the right edge for an RTL run.
            // Each glyph's origin is still measured from its left edge.
            pens[i] = rtl ? -pen - it.xa : pen;
            if (it.attach >= 0 && size_t(it.attach) < i && !it.ignorable) {
                const Item& b = buf[size_t(it.attach)];
                it.xo = coordinate(int64_t(it.xo) + b.xo + pens[size_t(it.attach)] - pens[i]);
                it.yo = coordinate(int64_t(it.yo) + b.yo);
            }
            pen += it.xa;
            // Keep a zero-width boundary for controls without drawing a
            // space or a missing-glyph box, even with a fixed cell width.
            out.push_back({ it.ignorable ? UINT32_MAX : it.gid, it.cluster, it.xa, it.xo, it.yo });
        }
    }

    bool covers(std::string_view cluster) const
    {
        for (size_t i = 0; i < cluster.size();) {
            const auto cp = next_utf8(cluster, i);
            if (!map(cp) && !is_ignorable(cp)) {
                const auto items = normalize(cluster, 0);
                return std::all_of(items.begin(), items.end(), [](const Item& item) {
                    return item.gid || item.ignorable;
                });
            }
        }
        return true;
    }
};

} // namespace

struct ExHanShape::Impl : ShapeData { };

ExHanShape::ExHanShape()
    : impl(new Impl)
{
}
ExHanShape::~ExHanShape() = default;

std::unique_ptr<ExHanShape> ExHanShape::load(FT_Face face)
{
    std::unique_ptr<ExHanShape> shaper(new ExHanShape);
    if (!shaper->impl->parse(face))
        return nullptr;
    return shaper;
}

bool ExHanShape::layout(Font primary, Font fallback, std::string_view text,
    const std::vector<size_t>& offsets, double xSize, double ySize,
    double tabWidth, double cellWidth, std::vector<Glyph>& glyphs,
    std::vector<double>& positions, bool rtl, const std::vector<Font>* extra)
{
    glyphs.clear();
    positions.clear();
    if (!primary.shape || offsets.empty() || offsets.front() || offsets.back() != text.size() || text.size() > INT32_MAX
        || !(xSize > 0. && ySize > 0.) || !std::isfinite(xSize) || !std::isfinite(ySize)
        || !std::isfinite(tabWidth) || !std::isfinite(cellWidth))
        return false;

    const bool fixed = cellWidth > 0.;
    const auto& main = *primary.shape->impl;
    if (tabWidth <= 0.) {
        const auto space = main.space_glyph;
        const double width = space ? xSize * main.adv(space) / main.upem : 0.5 * xSize;
        tabWidth = std::max(1., 4. * (fixed ? cellWidth : width));
    }
    // A single grapheme may expand as well as contract under NFC. Record its
    // new start before grouping neighbouring graphemes into runs.
    const auto original = [&](size_t i) {
        return text.substr(offsets[i], offsets[i + 1] - offsets[i]);
    };
    const size_t count = offsets.size() - 1;
    std::string display, nfc;
    display.reserve(text.size());
    struct Cluster {
        size_t byte;
        size_t alternate;
    };
    std::vector<Cluster> clusters;
    clusters.reserve(offsets.size());
    for (size_t i = 0; i < count; ++i) {
        if (offsets[i + 1] <= offsets[i] || offsets[i + 1] > text.size())
            return false;
        auto label = original(i);
        if (label.size() > 1) {
            if (!exNormalizeNfc(label, nfc))
                return false;
            label = nfc;
        }
        size_t alternate = 0;
        if ((fallback.shape || extra) && label != "\t" && !main.covers(label)) {
            if (fallback.shape && fallback.shape != primary.shape && fallback.shape->impl->covers(label))
                alternate = 1;
            else if (extra) {
                for (size_t j = 0; j < extra->size(); ++j) {
                    const auto* other = (*extra)[j].shape;
                    if (other && other != primary.shape && other->impl->covers(label)) {
                        alternate = j + 2;
                        break;
                    }
                }
            }
        }
        clusters.push_back({ display.size(), alternate });
        display.append(label);
    }
    if (display.size() > INT32_MAX)
        return false;
    clusters.push_back({ display.size(), 0 });

    positions.resize(offsets.size());
    double x = 0.;
    std::vector<UnitGlyph> units;
    for (size_t start = 0; start < count;) {
        if (text[offsets[start]] == '\t') {
            x = (std::floor(x / tabWidth) + 1.) * tabWidth;
            positions[++start] = x;
            continue;
        }
        const size_t alternate = clusters[start].alternate;
        const auto& font = alternate == 0 ? primary : alternate == 1 ? fallback : (*extra)[alternate - 2];
        const auto& data = *font.shape->impl;
        const double dx = xSize / data.upem;
        const double dy = ySize / data.upem;
        size_t end = start + 1;
        while (end < count && text[offsets[end]] != '\t' && clusters[end].alternate == alternate)
            ++end;
        const auto run = std::string_view(display).substr(clusters[start].byte,
            clusters[end].byte - clusters[start].byte);
        units.clear();
        for (const Run& r : itemize(run))
            data.shape_run(font, display, clusters[start].byte, r, fixed, rtl, units);

        // A ligature can cover several editable graphemes. Give each a
        // caret stop, but never split one grapheme at a mark or jamo.
        size_t placed = start, firstGlyph = glyphs.size();
        const auto place = [&](size_t byte) {
            size_t next = placed;
            while (next < end && clusters[next + 1].byte <= byte)
                ++next;
            if (next == placed)
                return;
            if (fixed) {
                const double measured = x;
                x = positions[placed];
                for (size_t i = placed; i < next; ++i) {
                    if (glyphs.size() > firstGlyph)
                        x += cellWidth * exGraphemeCells(original(i));
                    positions[i + 1] = x;
                }
                if (rtl)
                    for (size_t i = firstGlyph; i < glyphs.size(); ++i)
                        glyphs[i].x += measured - x;
                firstGlyph = glyphs.size();
            } else {
                x = std::max(positions[placed], x);
                const double step = (x - positions[placed]) / static_cast<double>(next - placed);
                for (size_t i = placed + 1; i < next; ++i)
                    positions[i] = positions[placed] + step * static_cast<double>(i - placed);
                positions[next] = x;
            }
            placed = next;
        };
        for (const auto& g : units) {
            place(clusters[start].byte + g.cluster);
            if (g.id == UINT32_MAX)
                continue;
            const double advance = dx * g.x_advance;
            const double origin = rtl ? -x - advance : x;
            glyphs.push_back({ g.id, uint32_t(placed), origin + dx * g.x_offset, -dy * g.y_offset, alternate });
            x += advance;
        }
        place(clusters[end].byte);
        start = end;
    }
    if (!std::isfinite(x)) {
        glyphs.clear();
        positions.clear();
        return false;
    }
    if (rtl)
        for (auto& g : glyphs)
            g.x += x;
    return true;
}
