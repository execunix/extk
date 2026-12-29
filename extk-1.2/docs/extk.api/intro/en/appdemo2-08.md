# [appdemo2-08] Message filters and modal popups

[한국어](../appdemo2-08.md)

[All articles](README.md) · Article 25 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=25) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-appdemo2-08.html)

## Overview

On the Widgets page, press **Install Input Filter**, then press `+`. The app logs the coordinates and the counter stays at its previous value.
Now press **F4** to open the list view demo. The buttons in the popup still work.
To explain both results, follow which input the window intercepts and when it removes the filter.

Run `user` to open the user list view, then press **Add** to open the user editor above it.
The editor and the user list view each have a **Save** button.
Saving in the editor adds a row to the list view. Saving again in the user list view writes the new profile to the configuration file.
We’ll trace the messages, the return values of the nested modal dialogs, and the final write to disk.

**Key points**

- A message passes through the window filter, the default event handler, and the window handler in that order. Processing stops as soon as a stage returns `Ex_Break`.
- Among filters of equal priority, the most recently registered filter runs first. The app registers the temporary input filter at priority 3 to intercept presses.
- Saving in the editor changes only the working copy in the list view. To write that copy to the configuration file, save again in the user list view.

## 1. Three stages of message handling

![Window filters run in ascending priority order. Ex_Break stops processing before the remaining filters, default event handler, or window handler can run.](img/appdemo2-08-01-filters.svg)

[`DefWndProc()` to `dispatchWindowMessage()`](../../../../libex2/extk/exwproc.cpp) passes a normal window message in the order of filters, default event handlers, and handlers.
If the return value of the previous step has a `Ex_Break` bit, then the message's processing ends there.
If a window is destroyed during callback execution, it will not go to the next step. Before calling the handler, the window handle will still check if the message is the same as the target.
The next message that arrives applies the filter again from the beginning.

| Step | Call Point | Examples of appdemo2 |
| --- | --- | --- |
| Window Filters | `window->invokeFilter()` | [Key and Name command](../../../../appdemo2/src/view/wndmain.cpp) passes to the current input target, and [Temporary Filter](../../../../appdemo2/src/view/wgtpages.cpp) intercepts a specific push. |
| Basic event handling | `procWndEvent()` | Call the widget callback, such as [Find the button with the pointer coordinates](../../../../libex2/extk/exwproc.cpp) `Ex_CbButPress`. |
| Window Handler | `window->invokeHandler()` | [WndMain::onHandler()](../../../../appdemo2/src/view/wndmain.cpp) executes page switching, popup opening, PNG capture, and exit requests. |

**First, check which callback list returned the value.** For example, if a widget listener and window filter return the same value when you press a pointer, the caller that handles the value is different.
[Push processing code](../../../../libex2/extk/exwproc.cpp) discards the return value of the widget listener and checks to see if the pressing target is maintained.

### Call order for filters with equal priority

[ExWindow::tryAddFilterCopy()](../../../../libex2/extk/exwindow.h)'s primary priority is 5.
[ExCallback::ListBase::insert()](../../../../libex2/excu/excallback.cpp) places entries with lower numbers first. For equal numbers, **the most recently registered entry runs first**.
In the table below, the registration conditions are also included with other items.

| Rankings | Filter | Registration time and processing result |
| --- | --- | --- |
| 0 | [Windows Input Conversion](../../../../appdemo2/src/view/wndmain.cpp) | Reflect the Shift state before recording, and convert wheel coordinates and movement to window coordinates and number of rows. |
| 0 | [Update Windows display](../../../../appdemo2/src/view/wndmain.cpp) | Check the session number of `WM_APP_FRAME` and update the screen with the latest values. This message ends with `Ex_Break`. |
| 0 | [App message log](../../../../appdemo2/src/appdemo2.cpp) | Register with `run_window()`. If the target is tracked, print the contents and continue. |
| 1 | [X11 Window Configuration](../../../../appdemo2/src/watch.cpp) | Once you receive `WM_CREATE` from X11, set the input mask and minimum size hint and return `Ex_Remove`. |
| 1 | [Input Recording](../../../../appdemo2/src/inputrecording.cpp) | If `--record` is specified on Linux and Windows, start the window and register. Record the input and continue. |
| 2 | [Pointer Display](../../../../appdemo2/src/view/cursorfeedback.cpp) | Observe the pointer position and update the display widget. |
| 3 | [Widget Page Temporary Filter](../../../../appdemo2/src/view/wgtpages.cpp) | Processes general push and Esc in the page while the user installs. |
| 5 | [Initial layout filter](../../../../appdemo2/src/view/wndmain.cpp) | Lay out the window on the first `WM_CREATE` and return `Ex_Break \| Ex_Remove`. |
| 5 | [Main Filter](../../../../appdemo2/src/view/wndmain.cpp) | Specifies the target of the key, character, list view wheel input, and name-based widget command. |
| 5 | [Resize Filter](../../../../appdemo2/src/appdemo2.cpp) | X11 and Windows take `WM_SIZE` and adjust [Canvas Size](appdemo2-04.md). |

You can check the order of registration for Priority 5 from the source.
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

[Definition in Thai_](../../../../libex2/excu/extypes.h) · [Remove marks and end of circuit](../../../../libex2/excu/excallback.cpp) · [Invoking filters while creating windows in Linux](../../../../libex2/extk/exwindow.cpp)

## 2. Intercept presses and remove the temporary filter

[setInputFilter(true)](../../../../appdemo2/src/view/wgtpages.cpp) registers `onInputFilter()` as priority 3 in windows obtained with `getWindow()` and stores the returned `ExCallbackHandle` in `inputFilter`.
Checks for enrollment first, so no duplicates are added to the already installed filter.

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

| Input while the filter is installed | Returns and Actions | Rationale |
| --- | --- | --- |
| Press `+` inside the page | Display the coordinates and return `Ex_Break` | The default handler does not put the button in the pressed state. |
| Press the button to remove the filter | `Ex_Continue` | The button’s [activation callback](../../../../appdemo2/src/view/wgtpages.cpp) can turn off the filter. |
| Release the pointer | `Ex_Continue` | The handler can finish processing a press that began outside the page. |
| Esc | Remove the filter and return `Ex_Break` | Esc removes the filter without closing the main window. |
| Press a menu item outside the page | `Ex_Continue` | You can switch pages or open a popup from the menu. |

`inputFilter.unbind()` unlocks the filter with the handle it received when registering.
If you turn off while processing Esc, [Filter List](../../../../libex2/excu/excallback.cpp) leaves a delete mark and skips the filter in the nested call.
At the end of the outermost circuit, return the slot to the pool.
If you try the same slot again, you cannot release the new filter with the old handle.

[Switch to another page](../../../../appdemo2/src/view/wndmain.cpp), [Popup is open.](../../../../appdemo2/src/view/wndmain.cpp) and [Window Destruction](../../../../appdemo2/src/view/wndmain.cpp) also call [stopInputFilter()](../../../../appdemo2/src/view/wgtpages.cpp).
When you reselect the same page, the page number does not change, so the filter remains.

### Exercise 1. Check which presses the filter consumes

Go from Terminal X11 to `extk-1.2/appdemo2/` on Linux x86-64.

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

1. Press **Install Input Filter** (Install input filter) and press `+` once. The pointer display and coordinates are shown, and the counter remains at 40.
2. Press the ESC once. The filter is released and the window is retained. Press `+` to change to 41.
3. Reinstall the filter and press F4 to open the list view demo. Opening the popup removes the temporary filter. Press Esc to close the popup, then press `+`. The value increases to 42.

## 3. Compare the paths that open a popup

The order of calls varies depending on which input the same popup opens.
When tracking with the debugger, you can compare the call stack with a breakpoint in [WndMain::openPopup()](../../../../appdemo2/src/view/wndmain.cpp).

| Departure | Execution path |
| --- | --- |
| Click on the Settings menu or activate with keyboard | [Menu listener](../../../../appdemo2/src/view/wgtmenu.cpp) → `SendWidgetAction()` → `ExPostMessage()` → Pass from queue → Window handler |
| `widget menu/menu_6` | `WM_APP_WIDGET_COMMAND` → Main Filter → Menu listener → [SendWidgetAction()](../../../../appdemo2/src/widgetcommand.cpp) calls window handler directly to subsequent `WM_APP_SHOW` |
| `settings` Command | [Command callback](../../../../appdemo2/src/appdemo2.cpp) → `WM_APP_SHOW, POPUP_SETTINGS` → Pass from queue → window handler |
| F4 | [Main Filter](../../../../appdemo2/src/view/wndmain.cpp) to `openPopup(POPUP_LIST)` direct call → list view demo |
| `list` Command | [Command callback](../../../../appdemo2/src/appdemo2.cpp) → `WM_APP_SHOW, POPUP_LIST` → Pass from queue → window handler → [List view Demo](../../../../appdemo2/src/view/wndmain.cpp) |
| `user` Command | [Command callback](../../../../appdemo2/src/appdemo2.cpp) → `WM_APP_SHOW, POPUP_USER_EDIT` → Pass from queue → window handler → [User list view](../../../../appdemo2/src/view/wndmain.cpp) |

The name command also goes through the first `WM_APP_WIDGET_COMMAND` queue.
As a result, configuration modals are already open when the next line of `widget` or `capture` is processed.
You can check the order of the commands in [Part 09](appdemo2-09.md).

### What does askModal() do?

The [message popup](../../../../appdemo2/src/view/wgtpopup.cpp) sets its position and text, then calls [ExDialog::exec(gWatchGui, &btn_ok)](../../../../libex2/exux/exdialog.cpp).

1. Return the drag offset to 0 with [PopupDrag::reset()](../../../../appdemo2/src/view/popupdrag.h).
2. Registers a region control object with `gWatchGui.beginModal()`. Check the status of windows and popup in `ExDialog::begin()` and remember the previous focus.
3. `exResetPointer()` cleans up previous press, entry, capture, and button loops and brings the overlay to the front.
4. Use [filter() of message queue](../../../../libex2/extk/exmessage.cpp) to filter the remaining mouse messages in the window. Reduces the amount of input that popup opens to a new button.
5. Start with the initial focus. `exec()` waits for response with `gWatchGui.runModal()`. If you call `accept()` or `reject()` in the confirmation/cancel callback, the wait is over.
6. Hide the popup and restore the previous focus if it remains valid. When returning from a nested popup, also check the focus scope of the outer modal dialog.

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

| When | Waiting for a response from the inside out | Focus and input processing |
| --- | --- | --- |
| Open the user list view | `WgtUserListPopup` | If there is an item, focus on the list view frame, or on the extra button if it is empty. |
| Add or edit | `WgtUserEdit` | The editor gives focus to the name field. The user list view popup remains behind. |
| Cancel Editor | `WgtUserListPopup` | Restores a valid old focus without changing the profile you were editing. |
| Save Editor | `WgtUserListPopup` | Reflect your profile into the compilation and select the row you've added or edited. |
| Close user list view | Main Window | In the main window, scan and restore the previously used focus. |

[endModal()](../../../../libex2/extk/exmodal.cpp) finds pending calls with the handle and records the first response. When `runModal()` is returned, each call separates its own control object.
In the same `ExWindow`, `ExDialog` receives only the input from the top dialog, so you have to close the editor first to close the user list view popup.

### When an open modal dialog receives input

[Main Filter](../../../../appdemo2/src/view/wndmain.cpp) finds the current modal with `ExDialog::active()`. When you open the editor, the name command and key input are handled within this popup.
[onChar()](../../../../appdemo2/src/view/wgtuseredit.cpp) handles Latin letters according to the selected keyboard layout. Hangul committed by the operating system passes through the [shared input method](../../../../libex2/exux/extextinput.h) and reaches the name field only while it has focus.
The user list view after the editor does not move, as the wheel input is currently only delivered to the modal.

The meaning of the return value depends on the modal dialog. Check both the return type of `askModal()` and the conditions for cancellation.

| Modal | Return value | Easy to miss conditions |
| --- | --- | --- |
| [Message](../../../../appdemo2/src/view/wgtpopup.cpp) | `true` at checkout | A message with a confirmation button will also be processed as an Esc confirmation. |
| [List view Demo](../../../../appdemo2/src/view/wgtlistpopup.cpp) | Selected index or `-1` | If there are no items selected, it is `-1`. |
| [Settings](../../../../appdemo2/src/view/wgtsettings.cpp) | Storage `true` | [Main Window](../../../../appdemo2/src/view/wndmain.cpp) updates its colors and phrases after file save success. |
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
The list view reads and displays [Number of lines in the edit and name of each row](../../../../appdemo2/src/view/wgtuserlistpopup.h). After adding, editing, and deleting, [`refreshRows()`](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) adjusts the selected row and range to be displayed.
The role of the selected user is displayed in [popup Summary area in the upper right](../../../../appdemo2/src/view/wgtuserlistpopup.cpp).
[Save Editor Function](../../../../appdemo2/src/view/wgtuseredit.cpp) calls `accept()` if the combination can be confirmed.
[editProfile()](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) adds the profile received in the editor to `draft` or replaces the selected profile.
Pressing **Cancel** in the user list view at this point discards all changes made so far.

When you press **Save** in the user list view, [WgtUserListPopup::askModal()](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) calls `profiles.swap(draft)` to pass the edit to the caller.
The following is where [WndMain::showUserList()](../../../../appdemo2/src/view/wndmain.cpp) receives the result.

```cpp
UserProfiles edited = env.users;
if (!userList.askModal(edited, userEdit)) {
    return;
}
env.users.swap(edited);
const EnvSaveResult result = saveEnv(EnvSaveMode::ConfirmUserList);
```

When you run `env.users.swap(edited)`, `env.users` contains the edit version, and `edited` contains the user data before editing.
If file write fails, [Exchange the two prices again.](../../../../appdemo2/src/view/wndmain.cpp) restores the old data.

| Situation | User data remaining in memory | Configuration file and following actions |
| --- | --- | --- |
| Cancel in Editor | `draft` before opening the editor | You can continue editing other profiles. |
| Save in Editor and Cancel in User List View | `env.users` before opening popup | I don't write this edit to the file. |
| Successfully saved in user list view | User data recorded in the file | The number of people saved in the status bar is displayed. |
| `UserConflict` | Latest data stored by other instances | Stop overwriting. Re-open the user list view, check the latest data, and edit it. |
| `Error` | Previous data stored in `edited` | Storage failure is displayed. Check the write permissions and file status of the working directory. |

[`saveEnv()`](../../../../appdemo2/src/env.cpp) re-reads the latest files according to [07 File lock and merge procedure](appdemo2-07.md#when-two-instances-edit-the-same-ini-file).
The user list view stores it as `ConfirmUserList`, so if you haven't changed your profile, [Bringing the latest user data to `env.users`](../../../../appdemo2/src/env.cpp) will write the file.
This path is also used to re-write old single-user settings in the current `users.count`, `users.0.name`, and `users.0.role` formats.

### Editing the same profile in two instances

Prepare a new working directory and run apps A and B in it.
In both apps, open **Edit users**, select `Demo User`, and press **Edit**.
Initially, both apps have roles as operators (`Operator`).

| Step | Controls | Result |
| --- | --- | --- |
| 1 | Attach `a` to the end of the name in A and save it in the editor. | The editor is `Demo Usera`, the manager. |
| 2 | Change the role from B to Observer (`Observer`) and save it in the editor. | The editor of B is `Demo User`, Observer. |
| 3 | Save in user list view of A. | `Demo Usera` and the operator are recorded in the file. |
| 4 | Save in user list view of B. | `UserConflict` occurs and the profile stored by A is retained. |

After saving the two edits with the app command in Xvfb on Linux, `Users changed elsewhere. Reopen to edit.` is displayed in the status bar of B.
When the user list view was reopened, its name was **Demo Usera**, its role in the top right and its number of people was **Operator 1 / 100**.
To continue the role change in B, edit this latest profile to become an observer, then save it in the editor and in the user list view.

The [profile comparison function](../../../../appdemo2/src/env.cpp) compares the **entire list of users**, including names, roles, and row order.
If you have changed the list in this app and the latest list you read in the file is different from both the pre-editing baseline (`saved_local.users`) and the current edit (`current.users`), it is determined to be in conflict.
Modifying different profiles can conflict. If the results of the two apps are identical, they do not conflict.
When a crash occurs, [Save Function](../../../../appdemo2/src/env.cpp) reflects the latest list on `env.users` and `saved_local.users`, so when you reopen, you start editing from that list.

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
