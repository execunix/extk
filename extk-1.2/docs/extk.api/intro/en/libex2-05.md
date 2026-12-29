# [libex2-05] The ExWidget tree and a performance comparison with STL containers

[한국어](../libex2-05.md)

[All articles](README.md) · Article 13 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=13) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-04.html) · [Previous article](libex2-04.md) · [Next article](libex2-06.md)

## Overview

Attach three overlapping buttons A, B, and C in that order. C appears in front. Call `A.toFront()` and A now covers the other two buttons. [ExWidget](../../../../libex2/extk/exwidget.h) changes the order of the sibling links without creating new buttons or copying pixels.

In libex2, pointers in each widget link siblings into an **intrusive circular doubly linked list**. This article examines how the widgets link together and how to traverse them, then compares measurements for the same tree built with `std::list`, `std::vector`, `std::set`, and `std::map`.

**Key points**

- The circular doubly linked list lets a parent find both its first and last child in O(1) time using a single `childHead` pointer.
- `ExButton` inherits from `ExLabel`. Changing the button’s parent with `attachTail()` or its Z-order with `toFront()` preserves its type.
- Recursion was the fastest of the three `ExWidget` traversal methods tested on 286 nodes. On 127,551 nodes, `std::vector` was the fastest of all the methods tested.

**Contents**

1. [Tree structure](#1-tree-structure) · [Widget inheritance](#11-widget-inheritance)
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

### 1.1 Widget inheritance

Attach a button to a panel and the button’s parent is an `ExPanel`. The base class of `ExButton` is `ExLabel`. The **class hierarchy** shows which features each class inherits. The **widget tree** shows where each object is attached at runtime.

![The five direct subclasses of ExWidget, the path from ExBasic via ExLabel to ExButton, and the parent and child objects at runtime](img/libex2-05-01-widget-hierarchy.svg)

[Figure 05-01 · View original](img/libex2-05-01-widget-hierarchy.svg)

The arrows at the top lead from each base class to its direct subclasses. In `libex2`, [ExWidget](../../../../libex2/extk/exwidget.h) inherits geometry and drawing resources from `ExWgtRes` and manages tree links and input listeners. [ExWindow](../../../../libex2/extk/exwindow.h) adds focus and window input handling. The other four branches, `ExDialog`, `ExListView`, `ExSurface`, and [ExBasic](../../../../libex2/exux/exbasic.h), come from `libextk`.

`ExBasic` provides `findById()` to search the widget and its descendants by ID and `on()` to register a handler for an `ExEvent`. The classes a widget inherits from determine which additional features it supports.

| Widget | Inheritance path from `ExBasic` | Behavior |
| --- | --- | --- |
| C++ [ExButton](../../../../libex2/exux/exbutton.h) | `ExBasic → ExLabel → ExButton` | Use `setSrc()` and `setFit()` from `ExLabel` to specify and fit an image. The button draws text over the image and handles the pressed and selected states. |
| XML `<Label>` and `<Image>` | `ExBasic → ExLabel` | `<Label>` can display text and an image together. `<Image>` uses `ExLabel::createImage()` to create an image-only label. |
| XML `<Button>` | `ExBasic → ExXmlButton` | The button uses [XML properties and events](../../../refdoc/en/api/ClassHierarchy.md#libextk). Use `ExXmlButton` when checking the type of a button loaded from XML. |
| Panel | `ExBasic → ExContainer → ExPanel` | `ExContainer` lays out its children when resized. `ExPanel` draws the background and border. |

The example connects `panel` and `button` as shown at the bottom of the diagram. Calling `button.detachParent()` empties the panel’s child list and makes `button.getParent()` return `nullptr`. The detached button still passes the `ExIsBase<ExLabel>(&button)` check.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exux2.h>
#include <cassert>
#include <cstdio>

int main() {
    ExPanel panel;
    ExButton button;
    if (button.init(&panel, "apply", "Apply") != 0U)
        return 1;

    assert(button.getParent() == &panel);
    assert(panel.getChildHead() == &button);
    assert(ExIsBase<ExLabel>(&button));

    button.detachParent();
    assert(button.getParent() == nullptr);
    assert(panel.getChildHead() == nullptr);
    assert(ExIsBase<ExLabel>(&button));

    button.destroy();
    panel.destroy();
    std::printf("sizeof(ExWidget) = %zu\n", sizeof(ExWidget));
}
```

On x86-64 Linux, save the example as `extk-1.2/hierarchy.cpp` and run these commands from `extk-1.2/`. The program uses the X11 libraries without opening a window. After checking the links and types, it prints `sizeof(ExWidget)` in bytes for comparison with [Section 6](#6-benchmark-setup).

```sh
make -j4 CONF_X11=y libextk
c++ -std=c++17 -O0 -g -D_DEBUG -DDPRINT -DCONF_X11 \
    -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
    $(pkg-config --cflags freetype2) hierarchy.cpp -Lout/dbg \
    -lextk_x11_x64 -lex2_x11_x64 -pthread -Wl,-rpath,'$ORIGIN/out/dbg' -o hierarchy
./hierarchy
```

### 1.2 Parent and sibling links

[ExWidget](../../../../libex2/extk/exwidget.h) uses four pointers for the widget tree. `parent` points to the parent and `childHead` to the first child. `broNext` and `broPrev` point to adjacent siblings toward the front and back, respectively.

![The two-way sibling link from parent P's first child A through B and C back to A](img/libex2-05-02-sibling-ring.svg)

Siblings form a **circular doubly linked list**. The last sibling's `broNext` points to the first, and the first sibling's `broPrev` points to the last. A parent can thus find the last child in O(1) time using only `childHead`.

The [public accessors](../../../../libex2/extk/exwidget.h) stop at the ends of the list. Pass parent P from the diagram as `parent` in the following example.

```cpp
#include <extk2.h>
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

[`attachTail()`](../../../../libex2/extk/exwidget.cpp) places the child in front and `attachHead()` places it at the back. When a widget changes parents, `unlinkParent()` uses `vanish()` on the old `ExWindow` to clean up input state and mark the area for repainting. If a focus callback destroys the widget or moves it elsewhere, the original move stops. Reordering siblings with `toFront()` or `toBack()` preserves input state and checks for overlap with the siblings the widget passes.

Moving A to the front changes the order to B, C, A. [`unlinkParent()`](../../../../libex2/extk/exwidget.cpp) combines the regions where A overlapped B and C in the last frame and asks the parent to update that area. Calling `toFront()` again on A returns immediately.

![How detaching or destroying the panel affects the item's parent and lifetime](img/libex2-05-03-detach.svg)

`detachParent()` preserves links to descendants. `detachAll()` severs every link in the subtree, including the link to the parent. Both operations leave the widgets alive. The example below checks whether destroying a detached panel also destroys its child. If you call `panel.detachAll()` first, `item` is no longer a descendant of the panel, so you must destroy it separately.

```cpp
#include <extk2.h>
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

Starting with the descendants, [`destroy()`](../../../../libex2/extk/exwidget.cpp) sets `Ex_Destroyed`, invalidates each lifetime, and unlinks each widget from the tree. Once the entire subtree is detached, it invokes `onWidgetDestroyed()` and `Ex_CbDestroyed` and cleans up managed connections. `ExApp::collect()` frees widgets created by `create()` with `Ex_FreeMemory`. The owner manages the memory of objects initialized directly with `init()`, as in the example.

The destruction, reclamation, and window-detachment queues use separate links embedded in each object. Duplicate requests do not add another entry. For objects from a pool, register [`setReclaimer(owner, fn)`](../../../refdoc/en/api/ExWidget.md#destroy) before destruction. After the destruction callbacks finish, [ExApp::collect()](../../../../libex2/extk/exapp.cpp) invokes the registered callback to return the slot to its owner. Register the callback again before reusing the slot. Calling `collect()` inside a destruction callback defers collection.

## 3. Traversing back to front and front to back

The [renderer](../../../../libex2/extk/exrender.cpp) traverses the tree in both directions. See [the article on ExRender](libex2-04.md).

- **Front to back.** Compute exposed and opaque regions in a single traversal. Visit children from tail to head, then add the parent's opaque region.
- **Back to front.** Draw the parent first, then visit children from head to tail.

There are three ways to traverse the tree.

![Traversal order for next(), prev(), and front-to-back callbacks on root P, its children A and B, and A’s children X and Y](img/libex2-05-04-traversal.svg)

### 3.1 Recursion as used by ExRender

When no branches are skipped, drawing visits the parent before its children. Accumulating opaque regions visits the parent after its children.

```cpp
#include <extk2.h>

void walk(const ExWidget& w, bool frontFirst, void (*visit)(const ExWidget&)) {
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
#include <extk2.h>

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

[`realize()`](../../../../libex2/extk/exwidget.h) traverses this subtree in preorder. For each visible widget that has yet to be realized, it sets `Ex_Realized` and sends `Ex_CbRealized`. `unrealize()` walks in reverse and clears the flag even on hidden widgets. Both functions return 1 if the starting widget already has the requested state and 0 after traversal.

### 3.3 Callback traversal with enumBackToFront and enumFrontToBack

[`enumBackToFront()` and `enumFrontToBack()`](../../../../libex2/extk/exwidget.cpp) send `Ex_CbEnumEnter` on entry to each widget and `Ex_CbEnumLeave` on exit. Both enter the parent first and leave it after visiting every child. They differ only in sibling order. To reproduce the order of `prev()` with `enumFrontToBack()`, process each widget **on exit**.

- Return `Ex_Discard` on entry to skip the widget’s descendants and its exit callback.
- Return `Ex_Break` on entry or exit to stop the traversal.
- To enumerate only one subtree, pass the same widget as the start and end arguments. You don't need a recursion call to use the parent pointer.

If you increase `subtype` once in the entry callback, you get the number of widgets in the subtree, including the root. The same goes for [Example checking the number of widgets with the console command](appdemo-03.md#counting-widgets).

```cpp
#include <extk2.h>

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

Each parent in the STL versions owns a container of pointers to its children. The memory figures are examples for a 64-bit system and vary with the STL implementation and build options. The link costs exclude region calculations and focus handling in `ExWindow`.

| Structure | Child storage | Detach a child | Move to front | Memory |
| --- | --- | --- | --- | --- |
| **ExWidget** (intrusive) | Embedded links | O(1) link updates | O(1) link updates | 32 B per widget for tree links, no separate node |
| `std::list<W*>` | List nodes | O(1) with a saved iterator | O(1) (`splice`) | 24 B per parent and one heap node per child |
| `std::vector<W*>` | Contiguous array | O(n) to find and erase | O(n) (`rotate`) | 24 B per parent and 8 B per slot, subject to reallocation |
| `std::set<W*, ZOrder>` | Red-black tree ordered by Z value | Amortized O(1) with an iterator | O(log n) to erase and reinsert | 48 B per parent and one heap node per child |
| `std::map<z, W*>` | Red-black tree | Amortized O(1) with an iterator | O(log n) | 48 B per parent and one heap node per child |

Ordered sets and maps need keys that encode sibling order. Assigning a larger key (`++counter`) for each move to the front eventually exhausts the key range. Moving to the back requires smaller keys, so the implementation also needs a way to renumber them.

## 6. Benchmark setup

- The timings in Sections 7 and 8 use **536-byte** nodes, matching the size of `ExWidget` at the time of the benchmark. With the current headers, the example in Section 1 reports **672 bytes** for `sizeof(ExWidget)` in both fb0 and X11 debug builds on x86-64 Linux with GCC 13.3 and C++17.
- **ExWidget** uses the actual libex2 class compiled with `-O2`. **Pure Intrusive** uses the same four links and omits work such as `vanish()`.
- The benchmark uses two tree sizes.
  - GUI workload with 1 + 5 + 5×8 + 5×8×6 = 286 nodes, which fit in cache. Repeat 20,000 times.
  - Large tree with 1 + 50 + 50² + 50³ = 127,551 nodes, which exceed the cache capacity. Repeat five times.
- We timed back-to-front traversal (B2F, preorder) and its exact reverse, front-to-back traversal (F2B), separately.
- On x86-64 Linux with GCC `-O2`, we took the minimum of three runs. With variation of about ±20% between runs, the comparison focuses on **differences of at least a factor of two**.

## 7. Traversal performance

The time it took to visit one node (ns).

![Time per node for recursive ExWidget traversal and four STL containers in both directions on the GUI tree](img/libex2-05-05-traversal-times.svg)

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

- In GUI scale, **Recursion** was the fastest of the three methods in ExWidget. [ExRender](../../../../libex2/extk/exrender.cpp) also uses this method.
- The inline [`next()` and `prev()`](../../../../libex2/extk/exwidget.h) wrappers call [`seekNext()` and `seekPrev()`](../../../../libex2/extk/exwidget.cpp), respectively. They took about 40% longer than recursion on the GUI tree. The gap narrowed on the large tree.
- **Callback enumeration** took about 2.4 to 2.7 times as long as recursion on the GUI tree. Separate entry and exit callbacks are useful for printing a tree.
- On the large tree, the pure intrusive `seekNext` and `seekPrev` took longer than recursion. Checking the parent’s `childHead` at sibling boundaries may contribute, but the table cannot isolate the effect of cache misses.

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
2. **Direct access to neighbors.** A widget pointer suffices to find adjacent siblings. The destruction and reclamation queues also use embedded links. Region calculations may require additional memory.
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
| Inlining `next()` and `prev()` | The wrappers are already inline. Moving `seekNext()` and `seekPrev()` to the header might reduce call overhead. The benchmark did not measure this change. |
| Cost of `detachParent()` | Detaching a widget can expose an area of its old window. Keep the `vanish()` step so the window can repaint that area. |
| Ancestor lookups | `getWindow()`, `isVisible()`, and `getBox()` walk the ancestor chain in O(depth) time. Reuse results only while the tree and relevant state remain unchanged. |
| Looking up siblings of the root | With no parent, both `getBroNext()` and `getBroPrev()` return `nullptr`. |
| Changes during traversal | A listener can destroy another widget. Save a `lifetime()` token before calling the listener and check `expired()` before accessing the widget again. |
| Draw callbacks | Read the `const ExWgtRes*` and draw on the canvas. Move changes to the tree or widget properties and calls to `damage()` to input listeners or timers. |

## Wrapping up

Linking siblings in a circular doubly linked list preserves the addresses of live widgets when the Z-order or parent changes. In this test, `std::vector` traversed 127,551 nodes in the shortest time. For a real screen, measure traversal, region calculations, and drawing separately.

The next article looks at mkcore, the build system used for this library and its examples. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/extk/exwidget.h`, `exwidget.cpp`)
- [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md)
- [[libex2-04] Region culling and opaque and transparent drawing in ExRender](libex2-04.md)
- License: MPL-2.0
