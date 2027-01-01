# [appdemo2-08] Message filters and modal popups

[한국어](../appdemo2-08.md)

[All articles](README.md) · Article 25 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=25) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-appdemo2-08.html)

## Overview

On the Widgets page, press **Install Input Filter**, then press `+`. The app logs the coordinates and the counter stays at its previous value.
Now press **F4** to open the list view demo. The buttons in the popup still work.
To explain both results, follow which input the window intercepts and when it removes the filter.

Run `user` to open the user list view, then press **Add** to open the user editor above it.
The editor and the user list view each have a **Save** button.
Saving in the editor adds a row to the draft in the list view. Save again in the user list view to write the new profile to the configuration file. Check the status bar for the result.
We’ll trace the messages, the return values of the nested modal dialogs, and the final write to disk.

**Key points**

- A message passes through the window filter, the default event handler, and the window handler in that order. Processing stops as soon as a stage returns `Ex_Break`.
- Among filters of equal priority, the most recently registered filter runs first. The app registers the temporary input filter at priority 3 to intercept presses.
- Saving in the editor changes only the working copy in the list view. To write that copy to the configuration file, save again in the user list view.

## 1. Three stages of message handling

![Window filters run in ascending priority order. Ex_Break stops processing before the remaining filters, default event handler, or window handler can run.](img/appdemo2-08-01-filters.svg)

[`DefWndProc()` and `dispatchWindowMessage()`](../../../../libex2/extk/exwproc.cpp) process an ordinary window message in three stages. The filters run first, followed by default event processing and then the window handlers.
If any stage returns a value with the `Ex_Break` bit set, processing stops for that message.
Processing also stops if a callback destroys the window. Before invoking the handlers, the dispatcher checks that the window handle still matches the message target.
Each new message starts at the beginning of the filter chain.

| Stage | Function | Example in appdemo2 |
| --- | --- | --- |
| Window filters | `window->invokeFilter()` | The [main filter](../../../../appdemo2/src/view/wndmain.cpp) routes key events and named widget commands to the current input target. A [temporary filter](../../../../appdemo2/src/view/wgtpages.cpp) intercepts specific presses. |
| Default event processing | `procWndEvent()` | The window procedure [locates the button under the pointer](../../../../libex2/extk/exwproc.cpp) and invokes the widget callback for an event such as `Ex_CbButPress`. |
| Window handlers | `window->invokeHandler()` | [WndMain::onHandler()](../../../../appdemo2/src/view/wndmain.cpp) handles requests to switch pages, open popups, capture PNGs, and quit. |

**Check which callback list returned the value.** A widget listener and a window filter can return the same value for a pointer press, but different callers interpret it.
The [pointer press handler](../../../../libex2/extk/exwproc.cpp) ignores the widget listener’s return value and checks whether the pressed widget is still the target.

### Call order for filters with equal priority

The default priority for [ExWindow::tryAddFilterCopy()](../../../../libex2/extk/exwindow.h) is 5.
[ExCallback::ListBase::insert()](../../../../libex2/excu/excallback.cpp) places entries with lower numbers first. For equal numbers, **the most recently registered entry runs first**.
The table also shows when each filter is registered.

| Priority | Filter | Registration and behavior |
| --- | --- | --- |
| 0 | [Input conversion on Windows](../../../../appdemo2/src/view/wndmain.cpp) | Before recording, apply the Shift state and convert wheel coordinates and deltas to window coordinates and row counts. |
| 0 | [Display updates on Windows](../../../../appdemo2/src/view/wndmain.cpp) | Check the session number in `WM_APP_FRAME`, update the display with the latest values, and return `Ex_Break` for this message. |
| 0 | [App message log](../../../../appdemo2/src/appdemo2.cpp) | `run_window()` registers the filter. It prints traced messages and lets processing continue. |
| 1 | [X11 window configuration](../../../../appdemo2/src/watch.cpp) | On `WM_CREATE`, set the input mask and minimum size hints, then return `Ex_Remove`. |
| 1 | [Input recording](../../../../appdemo2/src/inputrecording.cpp) | With `--record` on Linux or Windows, the app registers this filter after opening the window. It records input and lets processing continue. |
| 2 | [Pointer indicator](../../../../appdemo2/src/view/cursorfeedback.cpp) | Track the pointer position and update the indicator widget. |
| 3 | [Temporary filter on the Widgets page](../../../../appdemo2/src/view/wgtpages.cpp) | While enabled, handle ordinary presses within the page and the Esc key. |
| 5 | [Initial layout filter](../../../../appdemo2/src/view/wndmain.cpp) | Lay out the window on the first `WM_CREATE` and return `Ex_Break \| Ex_Remove`. |
| 5 | [Main filter](../../../../appdemo2/src/view/wndmain.cpp) | Select the target for keys, characters, list view wheel events, and named widget commands. |
| 5 | [Resize filter](../../../../appdemo2/src/appdemo2.cpp) | On X11 and Windows, adjust the [canvas size](appdemo2-04.md) on `WM_SIZE`. |

Check the source for the registration order at priority 5.
`run_window()` registers the resize filter first. Then `WndMain::start()` registers the main filter followed by the initial layout filter.
While all three filters remain active, they run in the order **initial layout → main → resize**.
After the initial placement, only the two filters remain.

### Choosing a return value

| Return value | This message | Next Message |
| --- | --- | --- |
| `Ex_Continue` | Proceed to the next filter. | Keep your registration. |
| `Ex_Break` | Skip filters, default handling, and window handlers. | Keep your registration. |
| `Ex_Remove` | Mark the current filter as a target for removal and proceed to the next filter. | Do not call this filter again. |
| `Ex_Break \| Ex_Remove` | Ends the current message process and removes the filter. | Do not call this filter again. |

The layout filter combines the flags to lay out the window once and prevent later stages from handling the same `WM_CREATE` again.
The X11 configuration filter returns only `Ex_Remove` so the layout filter can receive the same message.

[Return flags](../../../../libex2/excu/extypes.h) · [Marking callbacks for removal and ending traversal](../../../../libex2/excu/excallback.cpp) · [Calling filters during window creation on Linux](../../../../libex2/extk/exwindow.cpp)

## 2. Intercept presses and remove the temporary filter

[setInputFilter(true)](../../../../appdemo2/src/view/wgtpages.cpp) calls `getWindow()` to find the window and registers `onInputFilter()` at priority 3. It stores the returned `ExCallbackHandle` in `inputFilter`.
It checks for an existing registration first to avoid installing the same filter twice.

The [coordinate check](../../../../appdemo2/src/view/wgtpages.cpp) uses two rectangles.

```cpp
if ((event->message == WM_LBUTTONDOWN) && calcRect().contain(event->pt) &&
    !filter_button.calcRect().contain(event->pt)) {
    filter_point = event->pt;
    filter_sampled = true;
    (void)filter_demo.damage();
    return Ex_Break;
}
```

The first rectangle covers the entire Widgets page. The second covers the button that removes the filter.
Replace both by window basis and compare it to the pointer position.
Call [damage()](appdemo2-06.md) to redraw only the cards that display the input results.

| Input while the filter is active | Action and return code | Result |
| --- | --- | --- |
| Press `+` inside the page | Display the coordinates and return `Ex_Break` | The default handler does not put the button in the pressed state. |
| Press the button to remove the filter | `Ex_Continue` | The button’s [activation callback](../../../../appdemo2/src/view/wgtpages.cpp) can turn off the filter. |
| Release the pointer | `Ex_Continue` | The handler can finish processing a press that began outside the page. |
| Esc | Remove the filter and return `Ex_Break` | Esc removes the filter without closing the main window. |
| Press a menu item outside the page | `Ex_Continue` | You can switch pages or open a popup from the menu. |

`inputFilter.unbind()` uses the registration handle to remove that filter.
If the filter removes itself while handling Esc, the [filter list](../../../../libex2/excu/excallback.cpp) marks it for deletion and skips it in nested calls.
The app returns the slot to the pool when the outermost traversal ends.
Even if the pool reuses the slot, the old handle cannot remove the new filter.

[Switching pages](../../../../appdemo2/src/view/wndmain.cpp), [opening a popup](../../../../appdemo2/src/view/wndmain.cpp), and [destroying the window](../../../../appdemo2/src/view/wndmain.cpp) also trigger [stopInputFilter()](../../../../appdemo2/src/view/wgtpages.cpp).
When you reselect the same page, the page number does not change, so the filter remains.

### Exercise 1. Check which presses the filter consumes

In a terminal connected to the X11 display on x86-64 Linux, change to `extk-1.2/appdemo2/`.

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

1. Press **Install Input Filter**, then press `+` once. The pointer indicator and coordinates appear, but the counter stays at 40.
2. Press Esc once. The filter is removed and the window stays open. Press `+` to increase the counter to 41.
3. Reinstall the filter and press F4 to open the list view demo. Opening the popup removes the temporary filter. Press Esc to close the popup, then press `+`. The value increases to 42.

## 3. Compare the paths that open a popup

The same popup can open along different paths depending on the input.
Set a breakpoint in [WndMain::openPopup()](../../../../appdemo2/src/view/wndmain.cpp) and compare the call stacks.

| Input | Execution path |
| --- | --- |
| Click Settings or activate it with the keyboard | [Menu listener](../../../../appdemo2/src/view/wgtmenu.cpp) → `SendWidgetAction()` → `ExPostMessage()` → message queue → window handler |
| `widget menu/menu_6` | `WM_APP_WIDGET_COMMAND` → main filter → menu listener → [SendWidgetAction()](../../../../appdemo2/src/widgetcommand.cpp) calls the window handler directly with `WM_APP_SHOW` |
| `settings` | [Command callback](../../../../appdemo2/src/appdemo2.cpp) → `WM_APP_SHOW, POPUP_SETTINGS` → message queue → window handler |
| F4 | The [main filter](../../../../appdemo2/src/view/wndmain.cpp) calls `openPopup(POPUP_LIST)` directly to open the list view demo. |
| `list` | [Command callback](../../../../appdemo2/src/appdemo2.cpp) → `WM_APP_SHOW, POPUP_LIST` → message queue → window handler → [list view demo](../../../../appdemo2/src/view/wndmain.cpp) |
| `user` | [Command callback](../../../../appdemo2/src/appdemo2.cpp) → `WM_APP_SHOW, POPUP_USER_EDIT` → message queue → window handler → [user list view](../../../../appdemo2/src/view/wndmain.cpp) |

A named widget command also sends the initial `WM_APP_WIDGET_COMMAND` through the queue.
The follow-up action runs immediately, so the settings dialog is already open when the next `widget` or `capture` command runs.
See [Part 09](appdemo2-09.md) for the command processing order.

### What does askModal() do?

The [message popup](../../../../appdemo2/src/view/wgtpopup.cpp) sets its position and text, then calls [ExDialog::exec(gWatchGui, &btn_ok)](../../../../libex2/exux/exdialog.cpp).

1. [PopupDrag::reset()](../../../../appdemo2/src/view/popupdrag.h) resets the drag offset to zero.
2. `gWatchGui.beginModal()` registers a local control object. `ExDialog::begin()` checks the window and popup state and saves the previous focus.
3. `exResetPointer()` clears the previous press, pointer entry, capture, and button repeat state. The dialog brings the overlay to the front and shows it.
4. The [message queue’s `filter()` function](../../../../libex2/extk/exmessage.cpp) removes pending mouse messages for the window. This helps prevent the input that opened the popup from activating a button inside it.
5. The dialog sets the initial focus. `exec()` waits for a response in `gWatchGui.runModal()` until a callback calls `accept()` or `reject()`.
6. The dialog hides the popup and restores the previous focus if it is still valid. When a nested popup closes, the dialog also checks the outer modal’s focus scope.

The overlay is a selectable widget of the same size as the entire window.
Since [`ExDialog::initDialog()`](../../../../libex2/exux/exdialog.cpp), which [The popup message](../../../../appdemo2/src/view/wgtpopup.cpp) calls, specifies `Ex_Selectable`, the dark areas outside the panel also receive pointer input.
Use [Capture of 05 pointers](appdemo2-05.md) to turn off the title.

## 4. Open the editor over the user list view

![The main loop, user list view, and editor add modal controls to the same GUI thread’s stack. Closing the editor and then the list restores focus in reverse order.](img/appdemo2-08-02-modal.svg)

While the caller of `gWatchGui.runModal()` waits for a response, [the modal loop on `gWatchGui`](../../../../libex2/extk/exmodal.cpp) continues to handle messages, timers, drawing, and I/O.
While the user list view is open, the title bar clock keeps ticking and the app can still receive screen capture commands.

[openPopup()](../../../../appdemo2/src/view/wndmain.cpp) will consume a new `WM_APP_SHOW` request if it is already visible.
If you press **Add** or **Edit** in the user list view, [editProfile()](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) calls the editor's `askModal()` directly.
The editor's `askModal()` is executed in `askModal()` of the user's list view popup.

In [The widget tree](appdemo2-04.md), the user list view popup and editor are the [`WndMain` as a parent](../../../../appdemo2/src/view/wndmain.cpp) sibling widgets.
[`WgtList`](../../../../appdemo2/src/view/wgtuserlistpopup.cpp), which displays rows, belongs to the frame in popup.
[ExDialog](../../../../libex2/exux/exdialog.cpp) moves the editor to `toFront()` before the user list view popup.

| Action | Dialog waiting for a response | Focus and input handling |
| --- | --- | --- |
| Open the user list view | `WgtUserListPopup` | Focus moves to the list view frame if the list has entries, or to Add if it is empty. |
| Add or edit | `WgtUserEdit` | The editor gives focus to the name field. The user list view popup remains behind. |
| Cancel in the editor | `WgtUserListPopup` | The profile stays unchanged. The dialog restores the previous focus if it is still valid. |
| Save in the editor | `WgtUserListPopup` | The list view updates the draft and selects the row just added or edited. |
| Close the user list view | Main window | The main window checks and restores the previous focus. |

[endModal()](../../../../libex2/extk/exmodal.cpp) uses the handle to find the pending call and records the first response. Each call detaches its own control object when `runModal()` returns.
Within one `ExWindow`, `ExDialog` directs input to the topmost dialog. Close the editor before closing the user list view.

### When an open modal dialog receives input

The [main filter](../../../../appdemo2/src/view/wndmain.cpp) finds the active modal dialog with `ExDialog::active()`. While the editor is open, it handles named widget commands and keyboard input.
[onChar()](../../../../appdemo2/src/view/wgtuseredit.cpp) handles Latin letters according to the selected keyboard layout. Hangul committed by the operating system passes through the [shared input method](../../../../libex2/exux/extextinput.h) and reaches the name field only while it has focus.
Only the active modal dialog receives wheel input, so the list view behind the editor stays in place.

The meaning of the return value depends on the modal dialog. Check both the return type of `askModal()` and the conditions for cancellation.

| Modal | Return value | Easy to miss conditions |
| --- | --- | --- |
| [Message](../../../../appdemo2/src/view/wgtpopup.cpp) | `true` on confirmation | If OK is the only button, Esc also confirms the message. |
| [List view demo](../../../../appdemo2/src/view/wgtlistpopup.cpp) | Selected index or `-1` | Confirming without a selection still returns `-1`. |
| [Settings](../../../../appdemo2/src/view/wgtsettings.cpp) | `true` on save | The [main window](../../../../appdemo2/src/view/wndmain.cpp) updates its colors and labels after the file has been saved successfully. |
| [User editor](../../../../appdemo2/src/view/wgtuseredit.cpp) | `true` on Save | Update only the profile passed to the editor. |
| [User list view popup](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) | Storage `true` | Return the edit to the caller and attempt to save the main window file. |

## 5. Enter a name with the two-set Korean keyboard layout

![The editor above the user list view shows “한글” entered on the Dubeolsik keyboard. It also shows the name, role, input mode, Save, and Cancel.](../img/appdemo2-08-03-user-edit.png)

The editor starts in English mode.
Select Dubeolsik and press ㅎ, ㅏ, ㄴ, ㄱ, ㅡ, and ㄹ on the on-screen keyboard. The name field shows “한글” as in the screenshot.
On X11 and Windows, type `gksrmf` on an English keyboard.
See the [key map](../../../../libex2/exux/exhangulinput.cpp) and the [character input function](../../../../appdemo2/src/view/wgtuseredit.cpp) for the conversion steps.

| Control | Editor behavior |
| --- | --- |
| F6 | Cycle through English, Dubeolsik, and Cheonjiin, then focus the name field. |
| Tab / Shift+Tab | Move between fields and buttons. Skip Save when disabled. |
| Backspace | Undo the last jamo in the current composition. If none remains, delete the character before the cursor. |
| Role button | Switch between Operator and Observer. |
| Save | Commit any remaining composition, trim whitespace from both ends of the name, and save it as UTF-8. |

The [profile definition](../../../../appdemo2/src/env.h) allows up to 100 users and up to 32 Unicode code points per display name.
[Name validation](../../../../appdemo2/src/view/wgtuseredit.cpp) counts committed characters and the current composition preview together.
[Allowed characters](../../../../appdemo2/src/env.cpp) include printable ASCII, Hangul jamo, compatibility jamo, and precomposed Hangul syllables.
A name consisting entirely of whitespace cannot be saved.

The [built-in keyboard](../../../../libex2/exux/exhangulinput.h) tracks committed text separately from the syllable being composed.
Typing `gkrry` commits “학” and uses the second ㄱ as the initial consonant of “교”, producing “학교”.
Using Shift+R to enter ㄲ, as in `gkRy`, produces “하꾜”. On the Cheonjiin keyboard, tapping the same consonant button again within 750 ms cycles to another consonant.

To use the operating system’s Korean input method, leave the name field in English mode and switch input languages with the Hangul/English key.
X11 uses XIM and Windows uses an IME. The [name field](../../../../appdemo2/src/view/wgtuseredit.cpp) underlines text being composed.
If the input method does not supply a preview, the field receives only committed text.
Commit the composition and press Backspace once at the end of the decomposed syllable `한`. The [grapheme boundaries determined by ICU](../../../../libex2/exux/extextlayout.cpp) cause all three jamo to be deleted together.
The profile length check still counts three code points. Normalization during [text layout](appdemo2-07.md#settings-that-determine-hangul-glyph-widths-and-positions) leaves the stored name bytes unchanged.

## 6. What the two Save buttons do

![Saving in the editor updates one profile in the working copy. Saving in the user list view attempts to write the INI file. Cancellation, conflicting edits, and file errors affect which data remains in memory.](img/appdemo2-08-04-save.svg)

When you open the user list view popup, the app [copies the user data into `draft`](../../../../appdemo2/src/view/wgtuserlistpopup.cpp).
The list view reads the [row count and names from the draft](../../../../appdemo2/src/view/wgtuserlistpopup.h). After an addition, edit, or deletion, [`refreshRows()`](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) adjusts the selection and the range of visible rows.
The [summary at the top right of the popup](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) shows the selected user’s role.
The [editor’s save handler](../../../../appdemo2/src/view/wgtuseredit.cpp) calls `accept()` if it can commit the text being composed.
[editProfile()](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) adds the profile returned by the editor to `draft` or replaces the selected profile.
Pressing **Cancel** in the user list view at this point discards all changes made so far.

When you press **Save** in the user list view, [WgtUserListPopup::askModal()](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) calls `profiles.swap(draft)` to pass the draft to the caller.
[WndMain::showUserList()](../../../../appdemo2/src/view/wndmain.cpp) receives and saves the result as follows.

```cpp
UserProfiles edited = env.users;
if (!userList.askModal(edited, userEdit)) {
    return;
}
env.users.swap(edited);
const EnvSaveResult result = saveEnv(EnvSaveMode::ConfirmUserList);
```

After `env.users.swap(edited)`, `env.users` holds the draft and `edited` holds the user data from before the edit.
If the write fails, the app [swaps the two lists again](../../../../appdemo2/src/view/wndmain.cpp) to restore the previous data.

| Action or result | User data in memory | File contents and next steps |
| --- | --- | --- |
| Cancel in the editor | `draft` as it was before the editor opened | You can keep editing other profiles. |
| Save in the editor, then cancel in the user list view | `env.users` as it was before the popup opened | The file remains unchanged. |
| Save successfully in the user list view | The data written to the file | The status bar shows the number of users saved. |
| `UserConflict` | The latest data saved by another instance | The app leaves the file intact. Reopen the user list view and edit the latest data. |
| `Error` | The previous data held in `edited` | The app reports a save failure. Check write permissions and the file in the working directory. |

[`saveEnv()`](../../../../appdemo2/src/env.cpp) rereads the file using the [locking and merge procedure in Part 07](appdemo2-07.md#when-two-instances-edit-the-same-ini-file).
The user list view saves in `ConfirmUserList` mode. Even if no profile changed locally, the app [loads the latest user data into `env.users`](../../../../appdemo2/src/env.cpp) and writes the file.
This also converts older single-user settings to the current format with `users.count`, `users.0.name`, and `users.0.role`.

### Editing the same profile in two instances

Prepare a new working directory and run apps A and B in it.
In both apps, open **Edit users**, select `Demo User`, and press **Edit**.
In both instances, the initial role is `Operator`.

| Step | Controls | Result |
| --- | --- | --- |
| 1 | In A, append `a` to the name and save in the editor. | A’s draft contains `Demo Usera` with the Operator role. |
| 2 | In B, change only the role to `Observer` and save in the editor. | B’s draft contains `Demo User` with the Observer role. |
| 3 | Save in A’s user list view. | The file now contains `Demo Usera` with the Operator role. |
| 4 | Save in B’s user list view. | B reports `UserConflict` and leaves A’s profile in the file. |

In a test using app commands under Xvfb on Linux, B’s status bar displayed `Users changed elsewhere. Reopen to edit.`
Reopening the user list view showed **Demo Usera** and the role and count **Operator 1 / 100** at the top right.
To finish changing the role in B, change the latest profile’s role to Observer, then save in the editor and again in the user list view.

The [profile comparison function](../../../../appdemo2/src/env.cpp) compares the **entire list of users**, including names, roles, and row order.
The app checks for conflicts only if it changed the list locally. It returns `UserConflict` when the latest list on disk differs from both the original list (`saved_local.users`) and the current draft (`current.users`).
Even edits to different profiles can conflict. Identical edits in both apps cause no conflict.
On a conflict, the [save function](../../../../appdemo2/src/env.cpp) copies the latest list into `env.users` and `saved_local.users`. Reopening the list view lets you edit that version.

### Exercise 2. Enter one character and verify the saved value

Run Linux X11 to `extk-1.2/appdemo2/`.
Use the build executable in Practice 1.
Each time you create a new working directory, the `appdemo2.ini` you use will remain the same.

```sh
lab=$(mktemp -d ../out/modal.XXXXXX) && (
    cd "$lab" && ../dbg/appdemo2_x11_x64_a.bin <<'EOF'
user
widget user_profiles_add
widget user_mode_dubeolsik
widget user_key_g
widget user_key_k
widget user_key_s
widget user_save
widget user_profiles_save
quit
EOF
)
grep '^users[.]' "$lab/appdemo2.ini"
```

1. Open the user list view with `user` and the editor for a new profile with `user_profiles_add`.
2. In Dubeolsik mode, press the buttons corresponding to `g`, `k`, and `s` to enter ㅎ, ㅏ, and ㄴ. Run `user_save` to add a profile named “한” to the draft.
3. Save the user data to disk with `user_profiles_save`. In a new directory, one default profile and one new profile produce the following output.

```ini
users.count=2
users.0.name=Demo User
users.0.role=operator
users.1.name=한
users.1.role=operator
```

**You can also compare cancellations.** Change `user_profiles_save` to `user_profiles_cancel` and run it in the new practice directory.
The changed user is not written to the file.
If you don't have any other configuration changes, the INI file itself won't be created, so the last `grep` might indicate that the file is not found.

## Wrapping up

The temporary filter intercepts a button press before it can change the counter. A modal dialog continues to handle input and screen updates while waiting for a response.
Even with nested modal dialogs, the caller can use the return value of `askModal()` to distinguish Save from Cancel.
The next article automates these actions with commands and input recording.
Thank you for reading.

[Previous · Resources and timers](appdemo2-07.md) · [Contents](appdemo2-02.md#contents) · [Next · Commands and input automation](appdemo2-09.md)
