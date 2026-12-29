# appdemo 02 · The widget tree and panel layout

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-02.md)

## Overview

Hide the right panel with `Right Panel` at the bottom. Six buttons disappear, yet the terminal still reports the same widget count. Show the panel again and check whether the buttons remain in the widget tree and how the visibility flags change on the buttons and their ancestors.

**Key points**

- The `enum` count stays at 31 when you hide the panel. When you start a traversal with a button, the callback returns `Ex_Discard` at the hidden panel, so the traversal skips its children.
- `WndMain::onLayout()` computes the work area of the 800 × 480 window, and each panel lays out its child buttons in the same callback.
- Resizing recomputes the layout and discards manual offsets. `setVisible(false)` clears input state and `visualRgn` but keeps the children's visibility flags.

## Traverse the same tree in two ways

On Linux with X11, start the app from `extk-1.2/` using the [first-run instructions](appdemo-01.md). Close any popups, dialogs, and the appcore results widget. If the four channels are active, click `Disconnect`.

1. With the right panel hidden, enter `enum` in the launching terminal. The entry for `pan2` has `[ ]`, while `btns2-0` through `btns2-5` below it have `[*]`.
2. Click `List Widgets`, the first button on the bottom row. Find `pan2 enter` in both the `enumBackToFront` and `enumFrontToBack` sections. The hidden panel’s children and `pan2 leave` are absent.
3. Show the panel with `Right Panel` and repeat both inspections. The total from `enum` remains 31, and the traversal started by the button now includes the children of `pan2`.

Click [Connect 4](appdemo.md#connect-4) and run `enum` to see the count increase to 36. [WgtChannels::open()](../../../../appdemo/src/view/wgtchannels.cpp) attaches `Channels` and its children `TCP1` through `TCP4` to the main window. Click `Disconnect` to detach this branch and return to 31 widgets.

The `init(parent, name, NULL)` call in `initBtn()` connects the `panes[3]` array and button arrays declared as [WndMain members](../../../../appdemo/src/view/wndmain.h). The diagram shows only the panel branches of the main window.

```text
AppDemoWndMain
├─ pan0  panes[0] ─ btns0[0] … btns0[4]
├─ pan1  panes[1] ─ btns1[0] … btns1[5]
└─ pan2  panes[2] ─ btns2[0] … btns2[5]
```

The [terminal callback on_enum()](../../../../appdemo/src/appdemo.cpp) increments `subtype` on each `Ex_CbEnumEnter` and prints the current node’s `isFlagVisible()` result. The [button callback onEnum()](../../../../appdemo/src/view/wndmain.cpp) returns `Ex_Discard` when this flag is clear. The [traversal functions](../../../../libex2/extk/exwidget.cpp) then skip both the children and the leave callback for that node. The two directions also start at opposite ends of each sibling list.

## Calculate the layout of an 800 × 480 window

[WndMain::onLayout()](../../../../appdemo/src/view/wndmain.cpp) reserves 36 pixels for the title and 30 for the menu, then insets all four edges by 16 pixels. Applying [ExRect::offset() and inset()](../../../../libex2/extk/exgeomet.h) leaves a working rectangle of `(16, 82, 768, 382)`. The coordinates below are `(x, y, width, height)` relative to the parent. Each percentage uses integer division.

| Panel | Position and size within the working rectangle | Startup geometry |
| --- | --- | --- |
| `pan0` | Starts at 88% of the height and occupies 12%. | `(16, 418, 768, 45)` |
| `pan1` | Starts at the upper left and uses 18% of the width and 84% of the height. | `(16, 82, 138, 320)` |
| `pan2` | Starts 82% of the width from the left and has the same size as `pan1`. | `(645, 82, 138, 320)` |

Each `panes[i].layout()` calls the same listener again with a panel as the target. After accounting for margins and spacing, the bottom panel distributes its width across five columns. The side panels divide their height into six rows. The callback sets `cbinfo->subtype` to `Ex_LayoutDone` when it finishes.

## Distinguish movement from visibility

Move the panel with `Move Left` and resize the window horizontally. The [WM_SIZE handler](../../../../libex2/extk/exwproc.cpp) calculates the new layout from the new dimensions, so the previous manual offset is lost. An unchanged size skips the layout pass.

`setVisible(false)` releases input state, clears `visualRgn`, and requests a region rebuild. The children retain their own flags. If a button marked `[*]` is missing, inspect its parents. `isVisible()` checks ancestor flags up to the disjoint `ExWindow`. A later rendering pass accounts for occlusion by other widgets.

## Wrapping up

If a button marked `[*]` in `enum` is missing from the screen, first check the parent panel’s visibility flag. If the button moves after a resize, inspect the coordinates that `onLayout()` calculates relative to the panel’s top-left corner.

The next article covers button input and focus movement. Thank you for reading.

[Previous · 01](appdemo-01.md) · [App contents](appdemo.md) · [Next · 03](appdemo-03.md)
