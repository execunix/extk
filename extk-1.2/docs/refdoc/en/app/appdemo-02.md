# appdemo 02 · The widget tree and panel layout

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-02.md)

## Overview

Toggle the right panel with `btns0-1` along the bottom. Six buttons disappear together, yet the terminal reports the same widget count. This exercise separates membership in the widget tree, a widget’s own visibility flag, and the visibility of its ancestors.

**Key points**

- Hiding the panel leaves the `enum` count at 31, while the button-started traversals skip the hidden panel's children by returning `Ex_Discard`.
- `WndMain::onLayout()` computes the work area of the 800 × 480 window, and each panel lays out its child buttons in the same callback.
- Resizing recomputes the layout and discards manual offsets. `setVisible(false)` clears input state and `visualRgn` but keeps the children's visibility flags.

## Traverse the same tree in two ways

Complete [the first run](appdemo-01.md) from `extk-1.2/` on Linux with X11. Close any popups or dialogs.

1. With the right panel hidden, enter `enum` in the launching terminal. The entry for `pan2` has `[ ]`, while `btns2-0` through `btns2-5` below it have `[*]`.
2. Click `btns0-0`, the first button on the bottom row. Find `pan2 enter` in both the `enumBackToFront` and `enumFrontToBack` sections. The hidden panel’s children and `pan2 leave` are absent.
3. Show the panel with `btns0-1` and repeat both inspections. The total from `enum` remains 31, and the traversal started by the button now includes the children of `pan2`.

The `init(parent, name, NULL)` call in `initBtn()` connects the `panes[3]` array and button arrays declared as [WndMain members](../../../../appdemo/src/view/wndmain.h). The diagram shows only the panel branches of the main window.

```text
AppDemoWndMain
├─ pan0  panes[0] ─ btns0[0] … btns0[4]
├─ pan1  panes[1] ─ btns1[0] … btns1[5]
└─ pan2  panes[2] ─ btns2[0] … btns2[5]
```

The [terminal callback on_enum()](../../../../appdemo/src/appdemo.cpp) increments `subtype` on each `Ex_CbEnumEnter` and prints the current node’s `isFlagVisible()` result. The [button callback onEnum()](../../../../appdemo/src/view/wndmain.cpp) returns `Ex_Discard` when this flag is clear. The [traversal functions](../../../../libex2/exwidget.cpp) then skip both the children and the leave callback for that node. The two directions also start at opposite ends of each sibling list.

## Calculate the layout of an 800 × 480 window

[WndMain::onLayout()](../../../../appdemo/src/view/wndmain.cpp) reserves 36 pixels for the title and 30 for the menu, then insets all four edges by 16 pixels. Applying [ExRect::offset() and inset()](../../../../libex2/exgeomet.h) leaves a working rectangle of `(16, 82, 768, 382)`. The coordinates below are `(x, y, width, height)` relative to the parent. Each percentage uses integer division.

| Panel | Position and size within the working rectangle | Startup geometry |
| --- | --- | --- |
| `pan0` | Starts at 88% of the height and occupies 12%. | `(16, 418, 768, 45)` |
| `pan1` | Starts at the upper left and uses 18% of the width and 84% of the height. | `(16, 82, 138, 320)` |
| `pan2` | Starts 82% of the width from the left and has the same size as `pan1`. | `(645, 82, 138, 320)` |

Each `panes[i].layout()` calls the same listener again with a panel as the target. After accounting for margins and spacing, the bottom panel distributes its width across five columns. The side panels divide their height into six rows. The callback sets `cbinfo->subtype` to `Ex_LayoutDone` when it finishes.

## Distinguish movement from visibility

Move the panel with `btns0-2` and resize the window horizontally. The [WM_SIZE handler](../../../../libex2/exwproc.cpp) calculates the new layout from the new dimensions, so the previous manual offset is lost. An unchanged size skips the layout pass.

`setVisible(false)` releases input state, clears `visualRgn`, and requests a region rebuild. The children retain their own flags. If a button marked `[*]` is missing, inspect its parents. `isVisible()` checks ancestor flags up to the disjoint window. A later rendering pass accounts for occlusion by other widgets.

## Wrapping up

Separating the visibility flag from actual visibility makes it clear where to start when a button is missing. Parent-relative coordinates and the layout callback keep the layout code in one place even when the window size changes.

The next article covers button input and focus movement. Thank you for reading.

[Previous · 01](appdemo-01.md) · [App contents](appdemo.md) · [Next · 03](appdemo-03.md)
