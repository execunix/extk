# [libex2-05] The ExWidget tree and a performance comparison with STL containers

[한국어](../libex2-05.md)

[All articles](README.md) · Article 13 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=13) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-04.html) · [Previous article](libex2-04.md) · [Next article](libex2-06.md)

## Overview

Attach three overlapping buttons A, B, and C in that order. C appears in front. Call `A.toFront()` and A now covers the other two buttons. [ExWidget](../../../../libex2/exwidget.h) changes the order of the sibling links without creating new buttons or copying pixels.

In libex2, pointers in each widget link siblings into an **intrusive circular doubly linked list**. This article examines how the widgets link together and how to traverse them, then compares measurements for the same tree built with `std::list`, `std::vector`, `std::set`, and `std::map`.

**Key points**

- The circular doubly linked list lets a parent find both its first and last child in O(1) time using a single `childHead` pointer.
- Z-order operations such as `toFront()` change only the order of the links. Inserting or removing a sibling leaves pointers to other widgets valid.
- Recursion was the fastest of the three `ExWidget` traversal methods tested on 286 nodes. On 127,551 nodes, `std::vector` was the fastest of all the methods tested.

**Contents**

1. [Tree structure](#1-tree-structure)
2. [Attaching and detaching widgets](#2-attaching-and-detaching-widgets)
3. [Traversing back to front and front to back](#3-traversing-back-to-front-and-front-to-back)
4. [API summary](#4-api-summary)
5. [Building the tree with STL containers](#5-building-the-tree-with-stl-containers)
6. [Benchmark setup](#6-benchmark-setup)
7. [Traversal performance](#7-traversal-performance)
8. [Changing the Z-order or parent](#8-changing-the-z-order-or-parent)
9. [Advantages and drawbacks](#9-advantages-and-drawbacks)
10. [Possible improvements and pitfalls](#10-possible-improvements-and-pitfalls)

## 1. Tree structure

[ExWidget](../../../../libex2/exwidget.h) has four link fields. `parent` points to the parent and `childHead` to the first child. `broNext` and `broPrev` point to adjacent siblings toward the front and back, respectively.

![The two-way sibling link from parent P's first child A through B and C back to A](img/libex2-05-01-sibling-ring.svg)

Siblings form a **circular doubly linked list**. The last sibling's `broNext` points to the first, and the first sibling's `broPrev` points to the last. A parent can thus find the last child in O(1) time using only `childHead`.

The [public accessors](../../../../libex2/exwidget.h) stop at the ends of the list. Pass parent P from the diagram as `parent` in the following example.

```cpp
#include <ex2.h>
#include <cassert>

void checkSiblings(ExWidget& parent) {
    auto* a = parent.getChildHead();
    auto* c = parent.getChildTail();
    assert(a && c && a != c);
    assert(!a->getBroPrev() && !c->getBroNext());
    a->toFront();
    assert(parent.getChildTail() == a);
    assert(c->getBroNext() == a);
}
```

- **The sibling list defines the Z-order.** The head is at the back and the tail is at the front.
- Each widget stores 32 bytes of link pointers on a 64-bit system. The links need no separate list nodes or containers.
- An only child's `broNext` and `broPrev` both point to the child itself.

## 2. Attaching and detaching widgets

[`attachTail()`](../../../../libex2/exwidget.cpp) places the child in front and `attachHead()` places it at the back. When a widget changes parents, `unlinkParent()` uses `vanish()` on the old `ExWindow` to clean up input state and mark the area for repainting. If a focus callback destroys the widget or moves it elsewhere, the original move stops. Reordering siblings with `toFront()` or `toBack()` preserves input state and checks for overlap with the siblings the widget passes.

Moving A to the front changes the order to B, C, A. [`unlinkParent()`](../../../../libex2/exwidget.cpp) combines the regions where A overlapped B and C in the last frame and asks the parent to update that area. Calling `toFront()` again on A returns immediately.

![How detaching or destroying the panel affects the item's parent and lifetime](img/libex2-05-02-detach.svg)

`detachParent()` preserves links to descendants. `detachAll()` severs every link in the subtree, including the link to the parent. Both operations leave the widgets alive. The example below checks whether destroying a detached panel also destroys its child. If you call `panel.detachAll()` first, `item` is no longer a descendant of the panel, so you must destroy it separately.

```cpp
#include <ex2.h>
#include <cassert>

int main() {
    ExWidget first, second, panel, item;
    first.init(nullptr, "first");
    second.init(nullptr, "second");
    panel.init(&first, "panel");
    item.init(&panel, "item");
    const auto life = item.lifetime();
    second.attachTail(&panel);
    assert(panel.getParent() == &second && item.getParent() == &panel);
    panel.detachParent();
    assert(!panel.getParent() && !life.expired());
    panel.destroy();
    assert(life.expired() && item.getParent() == nullptr);
    assert(panel.destroy() == 1U);
    first.destroy();
    second.destroy();
}
```

Starting with the descendants, [`destroy()`](../../../../libex2/exwidget.cpp) sets `Ex_Destroyed`, invalidates each lifetime, and unlinks each widget from the tree. Once the entire subtree is detached, it invokes `onWidgetDestroyed()` and `Ex_CbDestroyed` and cleans up managed connections. `ExApp::collect()` frees widgets created by `create()` with `Ex_FreeMemory`. The owner manages the memory of objects initialized directly with `init()`, as in the example.

## 3. Traversing back to front and front to back

The [renderer](../../../../libex2/exrender.cpp) traverses the tree in both directions. See [the article on ExRender](libex2-04.md).

- **Front to back.** Compute exposed and opaque regions in a single traversal. Visit children from tail to head, then add the parent's opaque region.
- **Back to front.** Draw the parent first, then visit children from head to tail.

There are three ways to traverse the tree.

![The order of callbacks that are enumerated from the front to the next and prev when traversing the root P and the two children A and B, A and X and Y](img/libex2-05-03-traversal.svg)

### 3.1 Recursion as used by ExRender

The following function shows the order in which branches are not skipped. In the drawing order, before the child, in the order of combining the opaque regions, the child is processed and then visited the current widget.

```cpp
#include <ex2.h>

void walk(ExWidget& w, bool frontFirst, void (*visit)(ExWidget&)) {
    if (frontFirst) {
        for (auto* c = w.getChildTail(); c; c = c->getBroPrev())
            walk(*c, true, visit);
        visit(w);
    } else {
        visit(w);
        for (auto* c = w.getChildHead(); c; c = c->getBroNext())
            walk(*c, false, visit);
    }
}
```

`getBroNext()` and `getBroPrev()` determine if the circular list has been rotated one time, compared to the parent's head/tail, and return the `nullptr` at the end.

### 3.2 Iterators with next() and prev()

You can use the parent pointer to do the **Without stack** translocation and reverse order.

If you only tour the subtree of A in the figure, you will visit `A.last()`, Y. `Y.next()` is B, so the last widget must be set when touring the partial tree. If you cross this boundary, `next()` or `prev()` can move to another branch.

```cpp
#include <ex2.h>

int countSubtree(ExWidget& root, bool reverse) {
    ExWidget* const last = root.last();
    ExWidget* const end = reverse ? &root : last;
    int n = 0;
    for (ExWidget* w = reverse ? last : &root; w;
         w = reverse ? w->prev() : w->next()) {
        ++n;
        if (w == end) break;
    }
    return n;
}
```

[Existing compatible API](../../../../libex2/exwidget.h), `realize()`, also transverses this range, setting `Ex_Realized` to an unhandled widget, and then sending `Ex_CbRealized`. `unrealize()` reverses and turns off if the hidden widget is realized. If both functions are already requested by the start widget, return 1, and 0 when the circuit is finished.

### 3.3 Callback traversal with enumBackToFront and enumFrontToBack

[`enumBackToFront()` and `enumFrontToBack()`](../../../../libex2/exwidget.cpp) send `Ex_CbEnumEnter` on entry to each widget and `Ex_CbEnumLeave` on exit. Both enter the parent first and leave it after visiting every child. They differ only in sibling order. To reproduce the order of `prev()` with `enumFrontToBack()`, process each widget **on exit**.

- Returning `Ex_Discard` from the entry callback will skip both the offspring and the exit callback from that widget.
- If you return `Ex_Break` from an incoming or outgoing callback, the widget stops touring.
- To enumerate only one subtree, pass the same widget as the start and end arguments. You don't need a recursion call to use the parent pointer.

If you increase `subtype` once in the entry callback, you get the number of widgets in the subtree, including the root. The same goes for [Example checking the number of widgets with the console command](appdemo-03.md#counting-widgets).

```cpp
#include <ex2.h>

static uint32 onEnter(void*, const ExWidget*, ExCbInfo* info) {
    if (info->type == Ex_CbEnumEnter) ++info->subtype;
    return Ex_Continue;
}

int countByCallback(ExWidget& root) {
    ExCbInfo info(0U);
    ExCallback cb(&onEnter, static_cast<void*>(nullptr));
    ExWidget::enumBackToFront(&root, &root, cb, &info);
    return info.subtype;
}
```

## 4. API summary

| Category | API | Complexity |
| --- | --- | --- |
| Attachment | `init(parent, …)`, `attachHead(child)`, `attachTail(child)` | O(1) to change the links, plus cleanup of the previous state |
| Detachment | `detachParent()`, `detachAll()` | Updating links takes O(1). Since `detachAll()` descends via `last()` each time, a linear tree can take O(n²). |
| Z-order | `toFront()`, `toBack()` | Depends on the siblings passed and the regions involved |
| Parent and window | `getParent()`, `getWindow()` | O(1) and O(depth), respectively |
| Children and siblings | `getChildHead()`, `getChildTail()`, `getBroNext()`, `getBroPrev()` | O(1) |
| Preorder traversal | `next()`, `prev()`, `last()` | O(depth) worst case per step, O(n) for a full traversal |
| Enumeration | `enumBackToFront()`, `enumFrontToBack()` | O(n) |
| Find by coordinates | `getPointOwner(pt)`, `getSelectable(pt)` | O(n) |
| Debugging | `dumpBackToFront()`, `dumpFrontToBack()` | O(n) |

## 5. Building the tree with STL containers

If you make the same tree STL, each parent will have one child container. The comparison is yours. Memory is an example of a 64-bit environment, depending on the STL implementation and build options. The connection cost of the table did not include the area calculation and focus treatment of `ExWindow`.

| Structure | Child Storage | Take care of yourself | Back to Top | Memory |
| --- | --- | --- | --- | --- |
| **ExWidget** (intrusive) | Links in widget | Change Link O(1) | Change Link O(1) | Link 32B per widget, no separate node |
| `std::list<W*>` | List Nodes | If you have an iterator, O(1) | O(1) (`splice`) | 24B per parent + node per child (hip) |
| `std::vector<W*>` | Continuous Array | O(n) (Find + Clear) | O(n) (`rotate`) | 24B per parent + 8B per child, reassigned |
| `std::set<W*, z순>` | Red-black tree, with Z key order value | If iterator is removed, the division is repaid O(1) | O(log n) (Clear and reload with new key) | 48B per parent + RB node per child (hip) |
| `std::map<z, W*>` | Red-Black Tree | If iterator is removed, the division is repaid O(1) | O(log n) | 48B per parent + RB node per child (hip) |

set/map must represent the sibling sequence as an alignment key (Z value). If you give a new key (`++counter`) every time you send it to the front, it will overflow one day, and you will need the opposite direction key to send it back, so you need to reposition the key separately.

## 6. Benchmark setup

- The timings in sections 7 and 8 use **536-byte** nodes, matching the size of `ExWidget` when measured. With the current headers, `sizeof(ExWidget)` is **592 bytes** in an X11 debug build on x86-64 Linux with GCC 13.3 and C++17.
- **ExWidget** builds the actual class of libex2 into `-O2`. I added another **Pure Intrusive** here. Subtract from the 4pointer algorithm, such as ExWidget, just the same as `vanish()`.
- Trees are two things.
  - GUI workload with 1 + 5 + 5×8 + 5×8×6 = 286 nodes, which fit in cache. Repeat 20,000 times.
  - Large tree with 1 + 50 + 50² + 50³ = 127,551 nodes, which exceed the cache capacity. Repeat five times.
- We timed back-to-front traversal (B2F, preorder) and its exact reverse, front-to-back traversal (F2B), separately.
- On x86-64 Linux with GCC `-O2`, we took the minimum of three runs. With variation of about ±20% between runs, the comparison focuses on **differences of at least a factor of two**.

## 7. Traversal performance

The time it took to visit one node (ns).

![ExWidget recursion and four STL containers on the GUI scale for time per node from front to back](img/libex2-05-04-traversal-times.svg)

| Structure / Method | GUI Scale B2F | GUI Scale F2B | Big Tree B2F | Big Tree F2B |
| --- | --- | --- | --- | --- |
| ExWidget Recursion (ExRender method) | 2.44 | 2.59 | 24.2 | 24.1 |
| ExWidget `next()` / `prev()` | 3.46 | 3.73 | 25.5 | 26.4 |
| ExWidget `enum*` (callback) | 5.91 | 6.97 | 26.7 | 27.8 |
| Pure Intrusive Recursion | 2.10 | 2.16 | 18.2 | 19.4 |
| Pure Intrusive `seekNext` / `seekPrev` | 2.32 | 2.67 | 35.7 | 38.2 |
| `std::list` | 2.14 | 2.18 | 22.7 | 19.2 |
| `std::vector` | 2.14 | 2.19 | **15.6** | **16.6** |
| `std::set` (Z Key) | 4.06 | **8.47** | 100.9 | 91.0 |
| `std::map` (Z Key) | 4.70 | **8.21** | 84.0 | 84.6 |

### Effect of traversal direction

- On the GUI scale, the **ExWidget Recursion** took 2.44 ns from behind per node and 2.59 ns from front to back. Find both the first and last children in O(1) and follow the sibling link in each direction.
- `std::list` and `std::vector` are similar in both directions.
- `std::set` increased from 4.06 ns to 8.47 ns and `std::map` from 4.70 ns to 8.21 ns. The behavior of moving a copy of the base iterator back one column when the reverse iterator refers to an element can affect the cost.

### Comparing ExWidget traversal methods

- In GUI scale, **Recursion** was the fastest of the three methods in ExWidget. [ExRender](../../../../libex2/exrender.cpp) also uses this method.
- [`next()` and `prev()`](../../../../libex2/exwidget.h) calls [`seekNext()` and `seekPrev()`](../../../../libex2/exwidget.cpp) in the header, respectively. The GUI took about 40% longer than the recursion, but the difference was small in the big tree.
- The **Callback opens** took about 2.4 to 2.7 times the recursion of the GUI. You can specify the action at both entry and exit points, which is convenient for tree output.
- In large trees, pure integral `seekNext` and `seekPrev` took longer than a recursion. When you check the end of a sibling list, you may be involved in reading your parent's `childHead`, but it's difficult to see the impact of this table alone.

### Large trees

In the larger tree, the `std::vector` was the fastest to store the child pointer in continuous memory. Intrusive and list are similar, and the time in set/map was about 5 to 6.5 times that of vector.

## 8. Changing the Z-order or parent

The table reports nanoseconds per operation over 1,000,000 iterations. Each operation selects a random leaf widget and either moves it to the front of its siblings (`toFront`) or assigns it to another parent.

| Structure | GUI tree, toFront (6 siblings) | GUI tree, reparent | Large tree, toFront (50 siblings) | Large tree, reparent |
| --- | --- | --- | --- | --- |
| ExWidget | 18.7 | 22.4 | 272 | 274 |
| Pure Intrusive | 19.2 | 22.1 | 224 | 247 |
| `std::list` | **13.8** | **18.0** | 231 | 324 |
| `std::vector` | 29.9 | 43.8 | 551 | 623 |
| `std::set` (Z Key) | 70.1 | 105.4 | 2087 | 3004 |
| `std::map` (Z Key) | 75.3 | 100.3 | 1521 | 2277 |

- At the time of the measurement, the intrusive and `std::list` were similar. When both structures know the location, change the link by a certain number of times.
- **`std::vector`** took about 1.6 to 2.3 times longer than ExWidget. There is an O(n) operation that finds its position and pulls its back.
- **`std::set` and `std::map`** took about 3.7 to 11 times longer than ExWidget. To send to the front, you need to erase (un-node) and re-insert it with a new key (node allocation, O(log n) comparison, balance). In this implementation, set reads the Z value of another widget object when compared.
- The current `ExWidget` also handles the redraw area and input state. The cost of changing the parent on the actual screen also depends on the area covered and the focus state.

## 9. Advantages and drawbacks

### Advantages

1. **No separate sibling nodes.** The list uses links embedded in the widgets.
2. **Direct access to neighbors.** A widget pointer suffices to find adjacent siblings. Region calculations and lists of widgets awaiting destruction may still need additional memory.
3. **Symmetric access.** Finding either the first or last child takes O(1) time.
4. **Nonrecursive traversal.** `next()`, `prev()`, and `enum*` traverse even deep trees with O(1) extra space.
5. **Stable pointers.** Adding or removing a sibling leaves pointers to other widgets valid.

### Drawbacks

1. **Slower traversal than a vector on large trees.** Jumping between large widget objects reduces cache efficiency.
2. **No direct access by count or index.** Finding the number of children or the nth child requires traversal, a drawback for lists and grids.
3. **Manual link management.** Checking for the end of a circular list against the parent's head pointer is error-prone.
4. **Standard iterators require extra work.** `next()` alone does not supply the iterator range required by `std::find_if`.
5. **Even leaves store links.** On a 64-bit system, the links take 32 bytes, about 6% of the object size measured in this test.

> When comparing display performance, time traversal, region calculations, callbacks, and drawing separately.

## 10. Possible improvements and pitfalls

| Item | Description |
| --- | --- |
| `next()`/`prev()` Inline | Moving `seekNext()`/`seekPrev()` to the header will result in a near-recursion speed. (not measured) |
| `detachParent()` Cost | You may need to restore the area of the previous screen immediately after hiding it. Do not leave the `vanish()` unattended. |
| Browse Ancestors | `getWindow()`, `isVisible()`, and `getBox()` go up (O (deep)) each time. It is effective to cache the results in the most common places. |
| Looking up siblings of the root | With no parent, both `getBroNext()` and `getBroPrev()` return `nullptr`. |
| Modifications in Circuit | You can also destroy other widgets in callback. If possible, make changes after completing the tour, and check the validity of the saved items with `lifetime()`. |

## Wrapping up

Linking siblings in a circular doubly linked list preserves the addresses of live widgets when the Z-order or parent changes. In this test, `std::vector` traversed 127,551 nodes in the shortest time. For a real screen, measure traversal, region calculations, and drawing separately.

The next article looks at mkcore, the build system used for this library and its examples. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/exwidget.h`, `exwidget.cpp`)
- [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md)
- [[libex2-04] Region culling and opaque and transparent drawing in ExRender](libex2-04.md)
- License: GPL-2.0+
