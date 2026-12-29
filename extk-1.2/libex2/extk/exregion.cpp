/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exregion.h"
#include <algorithm>
#include <cstdlib>
#include <new>

#include <atomic>
#include <cstdint>
#ifdef _MSC_VER
#include <intrin.h>
#include <io.h>
#else
#include <unistd.h>
#endif

namespace {
std::atomic<bool> failed{false};
std::atomic<bool> invalid{false};

void fail() noexcept
{
    if (!failed.exchange(true, std::memory_order_acq_rel)) {
        constexpr char message[] = "EXGL region storage failure\n";
#ifdef _MSC_VER
        const auto written = ::_write(2, message, sizeof(message) - 1);
#else
        const auto written = ::write(STDERR_FILENO, message, sizeof(message) - 1);
#endif
        (void)written;
    }
}

template<int Count, int Width>
struct Blocks {
    static_assert(Count > 0 && Count <= 64);
    static_assert(std::atomic<uint64>::is_always_lock_free);
    ExBox boxes[Count][Width];
    std::atomic<uint64> used{0};

    ExBox* take(int32 minimum, int32& capacity) noexcept
    {
        if (minimum > Width)
            return nullptr;
        constexpr uint64 mask = UINT64_MAX >> (64 - Count);
        uint64 state = used.load(std::memory_order_relaxed);
        while (state != mask) {
#ifdef _MSC_VER
            unsigned long slot;
            _BitScanForward64(&slot, ~state & mask);
#else
            const unsigned slot = __builtin_ctzll(~state & mask);
#endif
            if (used.compare_exchange_weak(state, state | (uint64{1} << slot),
                                           std::memory_order_acquire,
                                           std::memory_order_relaxed)) {
                capacity = Width;
                return boxes[slot];
            }
        }
        return nullptr;
    }

    bool put(ExBox* ptr) noexcept
    {
        const auto offset = reinterpret_cast<std::uintptr_t>(ptr) -
                            reinterpret_cast<std::uintptr_t>(boxes);
        if (offset >= sizeof(boxes) || offset % sizeof(boxes[0]) != 0)
            return false;
        const uint64 bit = uint64{1} << (offset / sizeof(boxes[0]));
        return (used.fetch_and(~bit, std::memory_order_release) & bit) != 0;
    }
};

// 60 KiB of box storage plus occupancy masks. Each block has one owner.
struct Storage {
    Blocks<64, 12> small;
    Blocks<16, 64> medium;
    Blocks<8, 256> large;
};

Storage& storage() noexcept
{
    // Static storage, initialized before its first use even when that use
    // comes from a global widget constructor in another translation unit.
    static Storage pool;
    return pool;
}
} // namespace

// Detect failures of temporary regions inside a render without poisoning
// unrelated frames on other threads or later calls on the same thread.
thread_local uint64 ExRegion::capacityFailures = 0;

bool ExRegion::invalidPool() noexcept
{
    return invalid.load(std::memory_order_acquire);
}

bool ExRegion::poolFailed() noexcept
{
    return failed.load(std::memory_order_acquire);
}

ExBox* ExRegion::acquire(int32 minimum, int32& capacity) noexcept
{
    if (!invalidPool()) {
        auto& pool = storage();
        if (auto* p = pool.small.take(minimum, capacity)) return p;
        if (auto* p = pool.medium.take(minimum, capacity)) return p;
        if (auto* p = pool.large.take(minimum, capacity)) return p;
        fail();
    }
    return nullptr;
}

void ExRegion::release(ExBox* ptr) noexcept
{
    auto& pool = storage();
    if (!pool.small.put(ptr) && !pool.medium.put(ptr) && !pool.large.put(ptr)) {
        // An invalid return is not a recoverable shortage of free blocks.
        invalid.store(true, std::memory_order_release);
        fail();
    }
}

namespace {
int32 coordinate(int64 value) noexcept
{
    return static_cast<int32>(std::clamp<int64>(value, INT32_MIN, INT32_MAX));
}

bool containsPoint(const ExBox& box, int32 x, int32 y) noexcept
{
    return box.l <= x && x < box.r && box.t <= y && y < box.b;
}
} // namespace

ExRegion::~ExRegion() noexcept
{
    if (work)
        work->bound = false;
    else if (boxes != &extent)
        release(boxes);
}

void ExRegion::clear() noexcept
{
    overflow = false;
    if (!work && boxes != &extent) {
        release(boxes);
        boxes = &extent;
        size = 1;
    }
    n_boxes = 0;
    extent.init0();
}

bool ExRegion::reserve(int32 count) noexcept
{
    if (count <= size)
        return true;
    if (work)
        return false;

    int32 capacity = 0;
    ExBox* next = acquire(count, capacity);
    if (!next)
        return false;
    std::copy_n(boxes, n_boxes, next);
    if (boxes != &extent)
        release(boxes);
    boxes = next;
    size = capacity;
    return true;
}

void ExRegion::setRect(const ExBox& box) noexcept
{
    // Take a snapshot before releasing a block that may contain the argument.
    const ExBox saved(box);
    clear();
    if (saved.valid()) {
        extent = saved;
        if (work)
            boxes[0] = saved;
        n_boxes = 1;
    }
}

void ExRegion::copy(const ExRegion& source)
{
    if (this == &source)
        return;
    if (source.overflowed() || (work && (overflowed() || source.n_boxes > size))) {
        failCapacity();
        return;
    }
    if (source.empty()) {
        clear();
    } else if (source.n_boxes == 1) {
        setRect(source.extent);
    } else if (reserve(source.n_boxes)) {
        overflow = false;
        std::copy_n(source.boxes, source.n_boxes, boxes);
        n_boxes = source.n_boxes;
        extent = source.extent;
    } else {
        failCapacity();
    }
}

void ExRegion::getRects(ExBox** out, int32* count) const
{
    // This legacy export is always owned by the caller and freed with free().
    *out = nullptr;
    *count = 0;
    if (empty())
        return;
    auto* data = static_cast<ExBox*>(std::malloc(sizeof(ExBox) * n_boxes));
    if (!data)
        return;
    for (int32 i = 0; i < n_boxes; ++i)
        new (data + i) ExBox(boxes[i]);
    *out = data;
    *count = n_boxes;
}

bool ExRegion::getRects(ExBox* out, int32 capacity, int32& required) const noexcept
{
    required = n_boxes;
    if (overflowed() || capacity < n_boxes || (!out && n_boxes))
        return false;
    if (n_boxes && out != boxes)
        std::copy_n(boxes, n_boxes, out);
    return true;
}

namespace {
enum class Operation { Union, Intersection, Difference, Xor };

bool selected(Operation op, bool a, bool b) noexcept
{
    switch (op) {
    case Operation::Union:        return a || b;
    case Operation::Intersection: return a && b;
    case Operation::Difference:   return a && !b;
    case Operation::Xor:          return a != b;
    }
    return false;
}

// Use a wider coordinate for translated operands. INT32_MAX itself is a
// valid right or bottom edge, so it cannot serve as an end marker.
struct Edges {
    const ExBox* box;
    const ExBox* end;
    int64 dx;
    bool inside = false;

    int64 next() const noexcept
    {
        return box == end ? INT64_MAX : (inside ? box->r : box->l) + dx;
    }

    void cross() noexcept
    {
        if (inside)
            ++box;
        inside = !inside;
    }
};

struct Bands {
    const ExBox* first;
    const ExBox* after;
    const ExBox* end;
    int64 dx, dy;

    Bands(const ExRegion& source, int64 dx, int64 dy) noexcept
        : first(source.boxes), after(first), end(first + source.n_boxes), dx(dx), dy(dy) {}

    int64 boundary() const noexcept
    {
        return first == end ? INT64_MAX : (first == after ? first->t : first->b) + dy;
    }

    // End one band and start its successor at the same y when they touch.
    void advance(int64 y) noexcept
    {
        if (first != after && first->b + dy == y)
            first = after;
        if (first != end && first == after && first->t + dy == y) {
            do {
                ++after;
            } while (after != end && after->t == first->t);
        }
    }

    Edges edges() const noexcept { return {first, after, dx}; }
};
} // namespace

// A sweep reads the two ordered inputs without modifying either one.
// Publish only a complete result, including when the input aliases the target.
struct ExRegion::Writer {
    ExRegion& target;
    Workspace scratch{nullptr};
    ExRegion output;
    int32 previous = 0;

    explicit Writer(ExRegion& target) noexcept : target(target)
    {
        if (target.work) {
            ExBox* base = target.work->data;
            scratch.data = target.boxes == base ? base + target.size : base;
            output.work = &scratch;
            output.boxes = scratch.data;
            output.size = target.size;
        }
    }

    bool append(ExBox box) noexcept
    {
        if (output.n_boxes == INT32_MAX || !output.reserve(output.n_boxes + 1))
            return false;
        output.boxes[output.n_boxes++] = box;
        return true;
    }

    // Delay writing a matching prefix. Extending the last band must also
    // work when the rectangle buffer is already exactly full.
    bool row(Edges a, Edges b, Operation op, int32 top, int32 bottom) noexcept
    {
        const int32 first = output.n_boxes;
        int32 match = previous;
        int32 left = 0;
        while (a.box != a.end || b.box != b.end) {
            const int64 ax = a.next(), bx = b.next();
            const bool before = selected(op, a.inside, b.inside);
            if (ax <= bx) a.cross();
            if (bx <= ax) b.cross();
            const bool after = selected(op, a.inside, b.inside);
            if (after == before)
                continue;
            const int32 x = coordinate(std::min(ax, bx));
            if (after) {
                left = x;
            } else if (left < x) {
                if (output.n_boxes == first && match < first) {
                    const ExBox& old = output.boxes[match];
                    if (old.b == top && old.l == left && old.r == x) {
                        ++match;
                        continue;
                    }
                }
                if (output.n_boxes == first && !prefix(match, top, bottom))
                    return false;
                if (!append(ExBox(left, top, x, bottom)))
                    return false;
            }
        }
        if (output.n_boxes == first && match == first) {
            for (int32 i = previous; i < first; ++i)
                output.boxes[i].b = bottom;
        } else {
            if (output.n_boxes == first && !prefix(match, top, bottom))
                return false;
            previous = first;
        }
        return true;
    }

    bool prefix(int32 end, int32 top, int32 bottom) noexcept
    {
        for (int32 i = previous; i < end; ++i) {
            const ExBox& old = output.boxes[i];
            if (!append(ExBox(old.l, top, old.r, bottom)))
                return false;
        }
        return true;
    }

    void publish() noexcept
    {
        if (output.empty()) {
            target.clear();
            return;
        }
        if (output.n_boxes == 1) {
            target.setRect(output.boxes[0]);
            return;
        }
        if (target.work) {
            target.boxes = output.boxes;
        } else {
            target.clear();
            target.boxes = output.boxes;
            target.size = output.size;
            output.boxes = &output.extent;
        }
        target.n_boxes = output.n_boxes;
        target.extent = target.boxes[0];
        for (int32 i = 1; i < target.n_boxes; ++i)
            target.extent.join(target.boxes[i]);
    }

    static bool apply(ExRegion& target, const ExRegion& other, Operation op,
                      int64 dx = 0, int64 dy = 0) noexcept
    {
        Writer writer(target);
        Bands a(target, 0, 0), b(other, dx, dy);
        int64 y = std::min(a.boundary(), b.boundary());
        while (y != INT64_MAX) {
            a.advance(y);
            b.advance(y);
            const int64 next = std::min(a.boundary(), b.boundary());
            if (next == INT64_MAX)
                break;
            const int32 top = coordinate(y), bottom = coordinate(next);
            if (top < bottom && !writer.row(a.edges(), b.edges(), op, top, bottom)) {
                target.failCapacity();
                return false;
            }
            y = next;
        }
        writer.publish();
        return true;
    }
};

void ExRegion::combine(const ExRegion& other)
{
    if (other.overflowed()) return failCapacity();
    if (overflowed() || other.empty() || this == &other)
        return;
    if (n_boxes == 1 && extent.contain(other.extent))
        return;
    if (empty() || (other.n_boxes == 1 && other.extent.contain(extent))) {
        copy(other);
        return;
    }
    Writer::apply(*this, other, Operation::Union);
}

void ExRegion::intersect(const ExRegion& other)
{
    if (other.overflowed()) return failCapacity();
    if (overflowed() || empty() || this == &other)
        return;
    if (other.empty() || !ExBox::isIntersect(extent, other.extent)) {
        setEmpty();
    } else if (n_boxes == 1 && other.n_boxes == 1) {
        ExBox box;
        box.intersect(extent, other.extent);
        setRect(box);
    } else if (n_boxes == 1 && extent.contain(other.extent)) {
        copy(other);
    } else if (other.n_boxes != 1 || !other.extent.contain(extent)) {
        Writer::apply(*this, other, Operation::Intersection);
    }
}

void ExRegion::subtract(const ExRegion& other)
{
    if (other.overflowed()) return failCapacity();
    if (overflowed() || empty() || other.empty() || !ExBox::isIntersect(extent, other.extent))
        return;
    if (this == &other || (other.n_boxes == 1 && other.extent.contain(extent)))
        setEmpty();
    else
        Writer::apply(*this, other, Operation::Difference);
}

void ExRegion::x_or(const ExRegion& other)
{
    if (other.overflowed()) return failCapacity();
    if (overflowed() || other.empty())
        return;
    if (this == &other)
        setEmpty();
    else if (empty())
        copy(other);
    else
        Writer::apply(*this, other, Operation::Xor);
}

void ExRegion::shrink(int32 dx, int32 dy)
{
    if (empty() || (!dx && !dy))
        return;
    if (n_boxes == 1) {
        setRect(ExBox(coordinate(int64(extent.l) + dx), coordinate(int64(extent.t) + dy),
                      coordinate(int64(extent.r) - dx), coordinate(int64(extent.b) - dy)));
        return;
    }

    // Erosion intersects all translations in [-radius, radius]. Dilation
    // takes their union. A shifted copy of a contiguous range of translations
    // can double its width in one sweep, without a second input buffer.
    for (int axis = 0; axis < 2 && !empty(); ++axis) {
        const int64 distance = axis ? dy : dx;
        const int64 radius = distance < 0 ? -distance : distance;
        const Operation op = distance < 0 ? Operation::Union : Operation::Intersection;
        int64 width = 1;
        for (int sign : {-1, 1}) {
            int64 remaining = radius;
            while (remaining && !empty()) {
                const int64 step = std::min(width, remaining);
                const int64 shift = sign * step;
                if (!Writer::apply(*this, *this, op, axis ? 0 : shift, axis ? shift : 0))
                    return;
                width += step;
                remaining -= step;
            }
        }
    }
}

void ExRegion::move(int32 dx, int32 dy) noexcept
{
    if (empty() || (!dx && !dy))
        return;
    if (int64(extent.l) + dx >= INT32_MIN && int64(extent.r) + dx <= INT32_MAX &&
        int64(extent.t) + dy >= INT32_MIN && int64(extent.b) + dy <= INT32_MAX) {
        for (int32 i = 0; i < n_boxes; ++i)
            boxes[i].move(dx, dy);
        if (boxes != &extent)
            extent.move(dx, dy);
        return;
    }

    // Clipping at the coordinate limits can drop intervals and make two
    // adjacent bands identical. Compact in place without acquiring storage.
    int32 count = 0, previous = 0;
    for (int32 i = 0; i < n_boxes;) {
        const int32 first = count, y = boxes[i].t;
        do {
            const ExBox& b = boxes[i++];
            const ExBox moved(coordinate(int64(b.l) + dx), coordinate(int64(b.t) + dy),
                              coordinate(int64(b.r) + dx), coordinate(int64(b.b) + dy));
            if (moved.valid())
                boxes[count++] = moved;
        } while (i < n_boxes && boxes[i].t == y);
        bool same = first - previous == count - first;
        for (int32 j = previous; same && j < first; ++j) {
            const ExBox& a = boxes[j];
            const ExBox& b = boxes[first + (j - previous)];
            same = a.b == b.t && a.l == b.l && a.r == b.r;
        }
        if (same) {
            for (int32 j = previous; j < first; ++j)
                boxes[j].b = boxes[first].b;
            count = first;
        } else {
            previous = first;
        }
    }
    if (!count)
        clear();
    else if (count == 1)
        setRect(boxes[0]);
    else {
        n_boxes = count;
        extent = boxes[0];
        for (int32 i = 1; i < count; ++i)
            extent.join(boxes[i]);
    }
}

bool ExRegion::equal(const ExRegion& other) const noexcept
{
    return n_boxes == other.n_boxes &&
           (empty() || (extent == other.extent && std::equal(boxes, boxes + n_boxes, other.boxes)));
}

bool ExRegion::contain(int32 x, int32 y) const noexcept
{
    if (empty() || !containsPoint(extent, x, y))
        return false;
    for (int32 i = 0; i < n_boxes && boxes[i].t <= y; ++i)
        if (containsPoint(boxes[i], x, y))
            return true;
    return false;
}

ExOverlap ExRegion::contain(const ExBox& box) const noexcept
{
    if (empty() || !ExBox::isIntersect(extent, box))
        return Ex_OverlapOut;
    int32 covered = box.t;
    for (int32 i = 0; i < n_boxes && boxes[i].t < box.b; ++i) {
        const ExBox& b = boxes[i];
        if (b.b <= box.t || b.r <= box.l || box.r <= b.l)
            continue;
        if (b.t > covered || b.l > box.l || b.r < box.r)
            return Ex_OverlapPart;
        covered = b.b;
        if (covered >= box.b)
            return Ex_OverlapIn;
    }
    return covered == box.t ? Ex_OverlapOut : Ex_OverlapPart;
}

void ExRegion::enumSpansintersect(const ExSpan* spans, int32 count, bool sorted,
                                  ExSpanFunc callback, void* data)
{
    if (!spans || !callback || empty())
        return;
    int32 first = 0;
    for (int32 i = 0; i < count; ++i) {
        const ExSpan& span = spans[i];
        if (span.w <= 0 || span.y < extent.t || span.y >= extent.b)
            continue;
        if (sorted) {
            while (first < n_boxes && boxes[first].b <= span.y)
                ++first;
        }
        const int32 end = coordinate(int64(span.x) + span.w);
        for (int32 j = first; j < n_boxes && boxes[j].t <= span.y; ++j) {
            const ExBox& b = boxes[j];
            if (b.b <= span.y)
                continue;
            const int32 left = std::max(b.l, span.x), right = std::min(b.r, end);
            if (left < right) {
                ExSpan clipped(left, span.y, right - left);
                callback(&clipped, data);
            }
        }
    }
}
