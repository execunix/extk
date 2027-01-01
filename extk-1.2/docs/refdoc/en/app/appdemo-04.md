# appdemo 04 · Popup menus and modal dialogs

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-04.md)

## Overview

Use the arrow keys to navigate the popup menu and drag the title to move the settings dialog. Both are widgets drawn over the main window. Compare how they intercept input and when each returns control to its caller.

**Key points**

- The `Menu` structure represents the menu tree with `parent`, `child`, `next`, and `prev`, and `popList` tracks open popups.
- `Setup` registers a modal control with `gWatchGui.beginModal()` and waits in `gWatchGui.runModal()`. Both the `×` button and `Esc` call `gWatchGui.endModal()` with the handle returned by `beginModal()`.
- The filter is registered at startup, so `Esc` closes only the dialog even when you open it from the keyboard.

## Find a command ID in the Edit menu

Follow the [launch instructions](appdemo-01.md) from `extk-1.2/` on Linux with X11. After clicking the menu, keep the pointer still and press each key once.

| Input | Selection and checkpoint |
| --- | --- |
| Click `Edit` | A popup opens below the menu bar and its background gradually darkens. |
| `↓` | Selects the first item, `Go To`, and opens its submenu on the right. |
| `→` | Moves focus to `Go To Line...`. |
| `Enter` | Closes the popups and prints `WM_COMMAND: 2002` in the terminal. |

[WgtMenu::load()](../../../../appdemo/src/view/wgtmenu.cpp) assigns labels and command IDs. This demo logs 2002 and keeps running. It has no line navigation dialog. Save `File → Exit` for the end of the exercise because `onHandler()` returns `Ex_Halt` for ID 100.

## Relate the menu tree to open popups

In the [Menu structure](../../../../appdemo/src/view/wgtmenu.h), `parent` and `child` represent the hierarchy. `next` and `prev` represent sibling order. `view` points to the widget that draws the item. Each menu bar and popup item stores its menu pointer with `setData()`, allowing `findMenu()` to recover the item under the pointer. `WgtMenu::popup()` starts a timer for each popup with [WndMain::startFade()](../../../../appdemo/src/view/wndmain.cpp). Every 33 ms the main thread [calculates opacity from elapsed time](../../../../appdemo/src/view/wndmain.h), and the GUI thread applies it to the popup. Updates stop when the opacity reaches 75% at 660 ms or the popup closes. Reopening the popup assigns a fresh ID so the GUI thread can discard values from the previous popup.

During layout, [`Menu::measure()`](../../../../appdemo/src/view/wgtmenu.cpp) measures each label and saves the result in `extents`. Drawing passes those metrics to [`ExglText::align()`](../api/ExglText.md#align), so moving the pointer between items does not require measuring the labels again for alignment.

Popups share the [`gWatchGui` pool](../../../../appdemo/src/watch.h) of 212 slots with other registrations. The [registration batch](../api/ExCallback.md#excallbackpool) for a single popup accepts up to 48 listeners. Each item needs three listeners, so a popup can have at most 16 items even if the pool has more free slots. The menu allocates the popup and its item widgets separately on the heap. If the batch limit is exceeded or the pool lacks free slots, the menu rolls back the new registrations and keeps navigation at the previous level.

```text
WM_KEYDOWN → WgtMenu::onFilter() → moveMenuFocus()
  → MoveTable::fill() → showPopup() → menuFocus()
Enter → showPopup(NULL) → PostMessage(WM_COMMAND) → onHandler()
```

`MoveTable::fill()` walks enabled siblings to find the first, last, previous, and next items, with wraparound at the ends. `showPopup()` removes popups that are no longer on the current path from the front of `popList`. The first popup opens below the bar and the next one to the right of its parent item. When `Esc` closes the menu, `menuFocus()` restores the focus saved in `oldFocus`.

Moving between items in the same popup changes the highlight on the previous and current items. `showPopup()` requests a redraw of the parent item only when it closes the popup opened by that item.

## Open and close Setup

1. Click `Setup`, the second button on the left. The dialog opens on the `TCP` tab the first time. Drag the title bar inside the teal border to move the dialog.
2. Enter `enum` in the terminal. The default tree grows from 31 widgets to 48. Of the [11 controls in WgtPage1](../../../../appdemo/src/view/wgtsetup.cpp), `TCP` shows four and `Stress Test` shows seven. The `TCP` controls are `RateDown`, `RateUp`, `SizeDown`, and `SizeUp`.
3. Click `−` or `+` next to `Target rate` and `Packet size` to change the packet rate and payload size for the [four channels](appdemo.md#connect-4).
4. Select the `Stress Test` tab. With the switch set to `Off`, you can preset the number of outstanding requests (`In flight per channel`), the target frame rate (`Target FPS`), and the number of translucent layers (`Blend layers`). Switching to `On` applies the three settings and lets you select higher rates and larger packets on the `TCP` tab.
5. Switch back to `Off` and check that both `TCP` settings have returned to their values before the stress test. Click `×` at the top right and look for `runModal r:0x3f`. Run `enum` again to confirm that the count has returned to 31.

![The Setup dialog with a teal border and a close icon at the top right](img/appdemo-setup.png)

[WndMain](../../../../appdemo/src/view/wndmain.cpp) initializes `WgtSetup` and its children and registers the window filter and handler at startup. Each [showModal()](../../../../appdemo/src/view/wgtsetup.cpp) call registers a local `ExModalCtrl`, attaches the existing widget, and filters pending mouse messages for this window.

Clicking the menu bar while `Setup` is open leaves the menu closed. When the dialog opens or moves, or when the main window changes size, `moveWithin()` calls `setSelect()` to extend the input area to all four edges of the window. The child widgets receive input first. The dialog blocks input to underlying widgets everywhere else. `WgtMenu::onFilter()` also skips the menu search while the dialog is open.

`WgtPage1::adjust()` redraws the row whose value changed. Moving the selection updates the previous and current rows. Turning the stress test on or off also updates the status text.

In this app, `exWatchDisp` points to `gWatchGui`. Only the watch assigned to the GUI thread can enter a modal loop. To request a dialog from the Main Watch, use `gWatchGui.post()`. [gWatchGui.runModal()](../api/ExWatch.md#beginmodal) processes input and drawing. When the close callback answers with `gWatchGui.endModal()`, the loop returns and the caller hides and detaches the widget. Reopening uses the same widget and a fresh handle.

## Open and close Setup from the keyboard

Press `Home → ↓ → Enter` to open the dialog. Close it and open it again to see the same tab and settings.

| Keys | Action while the dialog is open |
| --- | --- |
| `F1`, `F2` | Select the first setting on `TCP` or `Stress Test`, respectively. |
| `Tab`, `↑`, `↓` | Move between settings on the current tab. `Tab` wraps from the last setting to the first. |
| `←`, `→`, `Home`, `End` | Adjust by one step or select the minimum or maximum. During a stress test, `F1 → End` removes the rate limit. |
| `Space`, `Enter` | Toggle `On` and `Off` when the first setting on `Stress Test` is selected. |
| `Esc` | Close the dialog and keep the settings. |

Press `F2 → End` to enable the stress test, then press `Esc`. The preregistered filter takes priority for key input only while the dialog is open. The dialog closes and the main window stays open. To end the test, reopen `Setup` and press `F2 → Home`.

## Wrapping up

The popup menu and the Setup dialog are both widgets drawn in the main window. Pressing `Esc` in the menu restores the previous focus. In Setup, `Esc` ends the modal loop and returns control to the caller.

The next article covers timers and screen updates. Thank you for reading.

[Previous · 03](appdemo-03.md) · [App contents](appdemo.md) · [Next · 05](appdemo-05.md)
