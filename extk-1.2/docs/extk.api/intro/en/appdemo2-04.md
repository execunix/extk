# [appdemo2-04] Widget tree and layout

[한국어](../appdemo2-04.md)

[All articles](README.md) · Article 21 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=21) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-appdemo2-04.html)

## Overview

Run `enum` to inspect the first row of the menu on the left. Its position is `(8, 8)`.
Move the pointer to window coordinates `(8, 8)` and it lands on the title bar, above the first menu row.
The row position is relative to the **menu**. The pointer coordinates are relative to the **window**.

On an 800×480 screen, find the object that owns each widget and the callback that positions it. Then calculate where the widget appears in window coordinates.
Expand the menu and switch pages to see how the same objects change position and visibility.

**Key points**

- A widget’s `area` is relative to its parent. Add the positions of its ancestors to get window coordinates. For the first menu row, `(8, 8)` becomes `(16, 60)`.
- `init()` attaches pages and buttons to their parent widget. The parent’s `Ex_CbLayout` listener positions its children.
- A one-time `WM_CREATE` filter sets the initial layout. On resize, the app prepares a new buffer and each parent passes updated rectangles to its children.

## 1. Identify parents and children on screen

![The 800×480 Widgets page in Korean with the Night skin. The title bar is at the top, the menu on the left, the counter and touch area on the right, and the status bar at the bottom.](../img/appdemo2-04-01-main.png)

The image is the screen that selected Korean in the settings.
When you start with a new setting, the Night skin displays English.
Even if you change the language, the names of the code are the same as `menu_0` and `PageWidgets`.

[WndMain::onLayout()](../../../../appdemo2/src/view/wndmain.cpp) sets the window width to `W` and the height to `H`, and divides the area as follows.
In the table, the position is a pixel coordinate based on the upper left of the window.

| Area and widget name | Starting point (x, y) | Width × Height | Size from 800×480 |
| --- | --- | --- | --- |
| Title Bar `title` | (0, 0) | W × 44 | 800×44 |
| Left menu `menu` | (8, 52) | 150 × (H − 90) | 150×390 |
| 3 body pages | (166, 52) | (W − 174) × (H − 90) | 626×390 |
| Status Bar `status` | (0, H − 30) | W × 30 | 800×30 |
| 5 popup overlays | (0, 0) | W × H | 800×480 |

The menu and content area both start at y=52, below the 44-pixel title bar and an 8-pixel gap.
The content starts at x=166 after the 8-pixel left margin, the 150-pixel menu, and an 8-pixel gap.
Allowing another 8 pixels for the right margin leaves 626 pixels for the content.
See the [frame constants](../../../../appdemo2/src/view/wndmain.cpp) and the [body rectangle calculation](../../../../appdemo2/src/view/wndmain.cpp).

### How the widget tree determines stacking order

![The WndMain tree includes the title, menu and its rows, status bar, three pages, five popups, and pointer marker. The user list view and the editor are sibling widgets.](img/appdemo2-04-02-widget-tree.svg)

Two widgets that overlap on the screen can have the same parent.
Pressing **Add** in the user list view opens the editor on top of the list view popup.
The [window member declarations](../../../../appdemo2/src/view/wndmain.h) and [child initialization code](../../../../appdemo2/src/view/wndmain.cpp) show that `userList` and `userEdit` both have `WndMain` as their parent.
[Part 08](appdemo2-08.md) explains the order in which the two modal dialogs open.

| What to find on screen | Example path in the tree | What to check |
| --- | --- | --- |
| First Menu Row | `menu/menu_0` | All 8 rows are direct children of `menu`. |
| Counter increment button | `PageWidgets/btn_inc` | The page handles button layout and input. |
| Animation stage and robot | `PageAnim/stage/robot` | The [robot widget](../../../../appdemo2/src/view/wgtpages.cpp) displays the frame prepared with `ExSurface`. If the frame is not ready, the parent `stage` draws it directly. |
| About page image | `PageAbout/about_image` | You can drag the image within the content area. |
| First row of the user list view | `WgtUserListPopup/user_profiles_list/WgtList/row_0` | The frame (`user_profiles_list`) contains the list view (`WgtList`). |
| Name field | `WgtUserEdit/user_name` | Since the editor is a direct child of the window, the path starts here. |

The clock in the title bar prints together when you draw `title`.
The circle following the pointer is an independent widget called `cursor_feedback`.
The elements on the screen and the tree nodes do not always correspond one-to-one.

[Title·Status bar drawing](../../../../appdemo2/src/view/wndmain.cpp) · [User list view and frame](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) · [Name field](../../../../appdemo2/src/view/wgtuseredit.cpp) · [Pointer Display](../../../../appdemo2/src/view/cursorfeedback.cpp)

## 2. Create widgets and assign layout responsibilities

[WndMain::start()](../../../../appdemo2/src/view/wndmain.cpp) sets the name and initial size of the root with `ExWindow::init()` and creates `ExCanvas`.
Next, connect the three pages to the window and fill in the pointer array for the page transition. `pageAnim` already receives a window reference when it is created as [Member of `WndMain`](../../../../appdemo2/src/view/wndmain.h).

```cpp
if (!pageWidgets.init(this)) return -1;
if (!pageAnim.init()) return -1;
if (!pageAbout.init(this)) return -1;
pages[0] = &pageWidgets;
pages[1] = &pageAnim;
pages[2] = &pageAbout;
```

The `pages[]` array lets the app look up the three existing pages by number.
Each page joins the tree when [ExWidget::init()](../../../../libex2/extk/exwidget.cpp) calls `attachTail(this)` on the parent.
Pass `nullptr` as the last argument to defer the initial rectangle until `layout()`.

### Trace the increment button

[WgtPageWidgets::init()](../../../../appdemo2/src/view/wgtpages.cpp) connects the page itself to the window and registers the drawing function and the layout listener.

```cpp
(void)ExWidget::init(parent, "PageWidgets", nullptr);

drawFunc = ExDrawFunc(this, &WgtPageWidgets::onDraw);
if (!tryAddListenerCopy(gWatchGui.cbpool,
        ExCallback(this, &WgtPageWidgets::onLayout), Ex_CbLayout)) return false;
```

Within this function, `btn_inc.init(this, ...)`'s `this` is a widget page.
The same `this` is different from the `WndMain::start()` we saw earlier.
When you add a new button, look for the code on the page to put the button in the order below.

| Tasks | Implementation of increasing buttons | Result |
| --- | --- | --- |
| Set lifetime | [Member declarations](../../../../appdemo2/src/view/wgtpages.h) | Page holds `WgtButton btn_inc`. |
| Name with parents | [Reset button](../../../../appdemo2/src/view/wgtpages.cpp) | I can find `PageWidgets/btn_inc`. |
| Calculate size and location | [Page Layout](../../../../appdemo2/src/view/wgtpages.cpp) | The four buttons will share the same width for the page width. |
| Action Connection | [Register a listener](../../../../appdemo2/src/view/wgtpages.cpp) · [Activation Processing](../../../../appdemo2/src/view/wgtpages.cpp) | Raise the counter if `widget == &btn_inc`. |
| Show changes | [Update the counter](../../../../appdemo2/src/view/wgtpages.cpp) | Request `damage()` on the page that draws the gauge and counter. |

Keeping the button name separate from its label lets you reuse automated commands after changing the display language.
The [WgtButton](../../../../appdemo2/src/view/wgtbutton.h) on this page follows the inheritance chain `ExWidget` → [ExBasic → ExLabel](../../../../libex2/exux/exbasic.h) → [ExButton](../../../../libex2/exux/exbutton.h) → `WgtButton`.
Both XML `<Image>` and `<Label>` create an `ExLabel`. XML `<Button>` creates an `ExXmlButton`, which derives directly from `ExBasic`.
[WgtButton::init()](../../../../appdemo2/src/view/wgtbutton.cpp) calls [ExButton::init()](../../../../libex2/exux/exbutton.cpp) to set the default flags, then installs the app’s drawing function.

## 3. Convert parent coordinates to window coordinates

![Add the first row’s position within the menu, (8, 8), to the menu origin, (8, 52), to get (16, 60) in window coordinates.](img/appdemo2-04-03-coordinates.svg)

The first row starts at the [inner margin of the menu](../../../../appdemo2/src/view/wgtmenu.cpp).
At the default window size, the first row has an `area` of `(8, 8, 134, 39)`. Its rectangle in window coordinates is `(16, 60, 134, 39)`.
Converting to window coordinates leaves the width and height unchanged.

| Value or API | Reference frame and calculation | Purpose |
| --- | --- | --- |
| `area` | Parent-relative `ExRect(x, y, w, h)` passed to `layout()` | Position children inside a container |
| `getRect()`, `getBox()` | Sum of the current `area` offsets of the widget and its ancestors below the window | Find the child’s window coordinates before the next culling pass |
| `origin` | The parent’s origin plus the widget’s `area.x, area.y`, calculated during culling | Drawing origin on the window canvas |
| `calcRect()` | Stored `origin` and current `area.w, area.h` | Draw the widget or compare its position with pointer coordinates in the window |
| `extent` | Intersection of the window-relative rectangle and the parent’s `extent` | Clips anything outside the parent. |
| `visualRgn` | `extent` minus opaque regions in front of the widget | Identify the region available for drawing |
| `setSelect(ExBox)` | Margins on all four sides of a nonempty `extent` | Set a hit area that differs from the visible bounds |

[Calculating coordinates](../../../../libex2/extk/exwidget.cpp) · [Clipping to the parent](../../../../libex2/extk/exwidget.cpp) · [Excluding opaque regions](../../../../libex2/extk/exwidget.cpp) · [Hit testing](../../../../libex2/extk/exwidget.h) · [Pointer examples](../../../../appdemo2/src/view/wgtpages.cpp)

**In the layout callback, calculate each child’s position from the new `area`.** The `calcRect()` method uses the stored origin.
After the parent moves, the widget may retain its previous origin until the next culling pass.
Use `calcRect()` in a drawing callback to locate the widget in window coordinates.

## 4. Handle the initial layout and window resizing

![Initial layout at WM_CREATE and resizing on X11 both trigger child layout and a full redraw.](img/appdemo2-04-04-layout.svg)

At startup and on resize, each parent passes a new rectangle to its children. On resize, the app prepares the new drawing buffer before laying out the widgets.

### Lay out the tree on the first WM_CREATE

1. `ExWindow::init()` stores the [initial window size](../../../../libex2/extk/exwindow.cpp) in `area`.
2. The [one-shot filter](../../../../appdemo2/src/view/wndmain.cpp) reads `self->area.w` and `self->area.h` on `WM_CREATE` and calls `window->layout(ar)`. Returning `Ex_Break | Ex_Remove` ends processing for this message and removes the filter.
3. [ExWidget::layout()](../../../../libex2/extk/exwidget.cpp) stores the new `area` and calls the `Ex_CbLayout` listener with `Ex_LayoutInit`. Layout requests pass from the window to the menu and from the menu to each row.
4. The container sets `cbinfo->subtype = Ex_LayoutDone` after positioning its children. Currently, `layout()` sets `Ex_Exposed` after the listener returns without checking the subtype. For visible widgets, [setRebuildFlag()](../../../../libex2/extk/exwidget.cpp) requests region recalculation on ancestors that have a canvas.
5. The [next culling pass](../../../../libex2/extk/exrender.cpp) collects the regions before and after the move and computes the new origin and visible region.

The [main window](../../../../appdemo2/src/view/wndmain.cpp) uses `ExStackLayout` to position hidden pages in the same rectangle.
Switching pages requires no new window or recalculation of the content area.

```cpp
ExRect content((gap + nav_w) + gap, body_y,
               ((area.w - nav_w) - (gap * 3)), body_h);
ExStackLayout stack;
for (auto* page : pages) {
    stack.addWidget(page);
}
stack.apply(content);
```

### Resizing on each platform

| Environment | Source of size information | Layout and buffer handling |
| --- | --- | --- |
| Linux X11 | The [X11 event handler](appdemo2-10.md#6-handle-window-resizing-and-exposure) sends the new width and height in `WM_SIZE`. | Replace the canvas and X11 output image only after allocating both. |
| Windows | `WM_SIZE` supplies the client area dimensions. | The [resize filter](../../../../appdemo2/src/lcdout.cpp) replaces the canvas unless the window is minimized. |
| Linux fb0 | The app reads the physical resolution from `/dev/fb0` at startup. | For a 90° or 270° rotation, swap the width and height to determine the logical window and canvas size. |

For example, if you change the size of the window from 800×480 to 960×600, the upper left-hand corner of the body remains in `(166, 52)`.
The [layout formulas in Section 1](#1-identify-parents-and-children-on-screen) give a change in content width from 626 to 786 pixels and in height from 390 to 510 pixels.
The top of the status bar goes down from y=450 to y=570.

X11 and Windows return `Ex_Break` after [LcdOut::onSize()](../../../../appdemo2/src/lcdout.cpp) processes `WM_SIZE`. Therefore, the core's default size handler does not reprocess the same message.
[resizeCanvas()](../../../../appdemo2/src/lcdout.cpp) keeps the current buffer and layout if the window and canvas already match the requested size. If allocation fails, it keeps the existing canvas.
If the replacement is successful, update the screen size and the upper limit of the input coordinates, call `window->layout()`, and specify the entire window as the update region.
Popup restricts panel size and drag position within an overlay that covers the entire window.

[X11 buffer replacement](../../../../appdemo2/src/lcdout.cpp) · [fb0 Initial Size](../../../../appdemo2/src/watch.cpp) · [Rotate Conversion](../../../../libex2/extk/exscreen.cpp) · [Popup Location Limitation](../../../../appdemo2/src/view/popupdrag.cpp)

## 5. Show and hide menus and pages

[WgtMenu::entries[]](../../../../appdemo2/src/view/wgtmenu.cpp) specifies depth, action, argument, and label per row.
The [initialization loop](../../../../appdemo2/src/view/wgtmenu.cpp) uses the array index to assign the name and `id`. The [activation callback](../../../../appdemo2/src/view/wgtmenu.cpp) uses the same index to look up the action.

| Rows | Behavior | Results |
| --- | --- | --- |
| `menu_0` through `menu_2` | `NavPage` | Send `WM_COMMAND` with `CMD_PAGE_SHOW` and a page number from 0 to 2. |
| `menu_3` | `NavGroup` | Expand or fold a demo group. |
| `menu_4` | `NavPopup`, depth 1 | Visible only when the group is expanded. Send `WM_APP_SHOW` to open the list view demo. |
| `menu_5` through `menu_7` | `NavPopup`, depth 0 | Open the user list view, settings, and quit confirmation, respectively. |

When you expand a group, [applyExpand()](../../../../appdemo2/src/view/wgtmenu.cpp) changes the visibility of the child rows and lays out the menu again.
The [menu layout loop](../../../../appdemo2/src/view/wgtmenu.cpp) counts only visible rows and reserves space for gaps and child rows first.
At 800×480, the existing rows stay 39 pixels high. The new child row adds 34 pixels plus a 4-pixel gap, moving `menu_5` down by 38 pixels.

[showPage()](../../../../appdemo2/src/view/wndmain.cpp) shows one of pages 0–2 and updates the [menu selection](../../../../appdemo2/src/view/wgtmenu.cpp) and status text.
The app keeps the current focus when possible.
The current page marked with `Ex_Set` can differ from the item with keyboard focus.
The [robot page](../../../../appdemo2/src/view/wgtpages.cpp) requests phase calculations from the main thread only while the page is visible and the animation is running.

## 6. Exercise · Verify the layout calculations

Open the terminal connected to the X11 screen on Linux x86-64 and run it on `extk-1.2/appdemo2/`.
The environment required for [Build to go.](../../../../appdemo2/README.en.md#build) is clear.
Running in a new practice directory starts with the default size separated from the existing `appdemo2.ini`.

```sh
make CONF_X11=y -j"$(nproc)"
lab=$(mktemp -d ../out/layout.XXXXXX) && (
    cd "$lab" && ../dbg/appdemo2_x11_x64_a.bin <<'EOF'
enum
widget menu/menu_3
enum
widget menu/menu_1
enum
quit
EOF
)
```

1. In the first output, look for `8,52-150x390` on `menu` and `8,8-134x39` on `menu_0`. The leading dots indicate depth in the tree.
2. In the second output, `menu_4` changes to `[*]`. The parent-relative y coordinate of `menu_5` changes from 180 to 218. The widget count stays the same.
3. In the third output, `PageWidgets` is hidden and `PageAnim` is visible. Both pages occupy `166,52-626x390`.

**Check the parent’s visibility too.** The [`enum` command](../../../../appdemo2/src/appdemo2.cpp) reports only the widget’s own `isFlagVisible()` value.
The button's display flag may be on, even within a hidden page.
To check visibility across the ancestor chain, use [isVisible()](../../../../libex2/extk/exwidget.cpp).
If the window manager changed the initial size, substitute the actual root dimensions into the formula in Section 1.

### What to check when closing the window

Hiding a page keeps the object available for reuse.
On exit, the app [calls `destroy()` on the window and releases the object](../../../../appdemo2/src/appdemo2.cpp).
[ExWidget::destroy()](../../../../libex2/extk/exwidget.cpp) ends the widget’s lifetime, detaches it from the tree, and sends `Ex_CbDestroyed`.
[`WndMain::stopDisplay()`](../../../../appdemo2/src/view/wndmain.cpp) acquires the Main Watch lock, waiting for any running callback to finish. It then stops the display timer and clears pending values.
[`WndMain::onDestroyed()`](../../../../appdemo2/src/view/wndmain.cpp) calls `stopDisplay()`, closes the input method, removes pointer indicators and temporary input filters, and stops the robot animation. If the app has already released the display timer on leaving `run_window()`, `stopDisplay()` returns immediately.
When a new widget registers a timer or window filter, decide where to remove it as well.

## Wrapping up

Each layout callback positions a child widget relative to its parent. After a resize, each parent only needs to recompute the layout of its immediate children.
On boards using fb0, the display’s physical resolution and rotation determine the window size at startup. The same layout code works there too.
In the next article, we’ll look at how widgets handle input events and focus.
Thank you for reading.

[Previous · Program startup and input messages](appdemo2-03.md) · [Contents](appdemo2-02.md#contents) · [Next · Widget events and focus](appdemo2-05.md)
