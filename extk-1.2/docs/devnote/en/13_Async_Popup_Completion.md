# Handling asynchronous popup completion in one callback

[한국어](../13_Async_Popup_Completion.md)

[Development notes](README.md) · [12. Nested loops and completion in modal dialogs](12_Sync_Popup_Nested_Loop_Design.md) · [ExDialog API](../../refdoc/en/api/ExDialog.md#open) · [ExCbInfo](../../refdoc/en/api/ExCallback.md#excbinfo)

2026-12-24 · The experiment compared asynchronous completion methods using `534132c` on `dev-test`.

> **Current API** · `openNotify()`, `CbCompleted`, and `Reply` belong only to the test patch. [`ExDialog::open()` and `openInline()`](../../refdoc/en/api/ExDialog.md#open) return whether a session started. A failed start invokes no completion callback. A successful session invokes its registered callback once [after unlinking the session and attempting to restore focus](../../../libex2/exux/exdialog.cpp#L142-L184). The argument is `true` for acceptance or `false` for rejection, hiding, or destruction before a reply. The app checks the lifetime of receivers referenced by the callback.

The test code, patches, and logs were removed with the temporary `wip/main-watch/` directory. The results below were recorded before removal.

While editing settings, open the exit confirmation popup. Declining returns you to Settings. Accepting the settings then saves them once. To handle both responses in one function, **connect a single listener during screen initialization and have `ExDialog` report the popup ID and result directly in `ExCbInfo`**.

[Note 12](12_Sync_Popup_Nested_Loop_Design.md) describes registration and return in synchronous `exec()` calls. The test code below uses the former `connect()` API. Current code registers widget listeners with [ExWidget::link()](../../refdoc/en/api/ExWidget.md#link) and passes the asynchronous completion callback to [ExDialog::open()](../../refdoc/en/api/ExDialog.md#open).

---
## 1. How ExDialog reports completion and the screen chooses the next action

Currently, [`WndMain::openPopup()`](../../../appdemo2/src/view/wndmain.cpp#L631-L663) handles shutdown checks and settings synchronously. When `askModal()` returns, set the next action in the place you called it. If you switch to asynchronous, you should know which popup you opened at the time the response came.

The proposed method only calls `settings.openNotify(POPUP_SETTINGS, ++serial)` when opening the configuration. `ExDialog` keeps two values in the session that it received when it opened. When closed, add the reason for completion and notify the `ExWindow` who owns the dialog. `libexux` returns the app's popup ID, so you don't need to refer to your app's `message.h`.

| How to Call | The value that the caller receives | Where to handle completions |
| --- | --- | --- |
| Original [`exec()`](../../../libex2/exux/exdialog.cpp#L306-L324) | Exit the nested event loop and return whether or not to approve. | Divide by return value from the function called. |
| Original [`open(initialFocus, completed)`](../../../libex2/exux/exdialog.h#L51-L53) | Returns whether to start. | Each request is approved by the specified `Completion(bool)`. |
| Proposed `openNotify(id, request, initialFocus)` | Returns whether to start. The default for `initialFocus` is `nullptr`. | Once connected to the screen, the `onPopupDone()` receives the ID, the request number, and the reason for completion. |

**Why centralize completion notifications** — With `openNotify()`, `ExDialog` reports the ID and request number it received when the popup opened. The app no longer needs a lambda at every `open()` call to check the receiver’s lifetime and convert the result into a notification such as [`Ex_CbPopupClose`](../../../appdemo2/src/message.h#L46-L49). `Result` distinguishes rejection from a popup disappearing. `Completion(bool)` reports `false` for both.

The test patch adds the following public API to `ExDialog`.

```cpp
static constexpr uint32 CbCompleted = Ex_CbUser + 0x22U;
enum class Result { Accepted, Rejected, Cancelled };
struct Reply {
    uint64 request;
    Result result;
};
bool openNotify(uint32 id, uint64 request, ExWidget* initialFocus = nullptr);
```

![A flow that processes exit checks and configuration changes in a callback and branches by ID only approved requests](img/13-01-popup-completion.svg)

[View original](img/13-01-popup-completion.svg)

---
## 2. A C++17 example of handling completion with ExCbInfo

The test screen below uses the same listener to check exit and change settings. `openPopup()` determines which dialog to open. `onPopupDone()` records all responses and branches to popup ID only for approved requests. The actual shutdown and saving of the settings were replaced by an increase in `exits` and `saves`, respectively.

```cpp
using Result = ExDialog::Result;

struct Answer {
    uint32 id;
    uint64 request;
    Result result;
};

class Screen : public ExWindow {
public:
    ExDialog popup, settings;
    uint64 serial = 0;
    unsigned exits = 0, saves = 0;
    std::vector<Answer> answers;

    Screen() {
        init("screen", 320, 240);
        popup.initDialog(this, "quit");
        settings.initDialog(this, "settings");
        const auto link = connect(this, &Screen::onPopupDone, ExDialog::CbCompleted);
        assert(link.connected());
    }

    bool openPopup(const uint32 id) {
        switch (id) {
            case POPUP_QUIT_ASK: return popup.openNotify(id, ++serial);
            case POPUP_SETTINGS: return settings.openNotify(id, ++serial);
            default: return false;
        }
    }

    uint32 onPopupDone(ExWidget* sender, ExCbInfo* info) {
        assert(sender == this && info->type == ExDialog::CbCompleted);
        assert(!info->exmsg && info->data);
        const auto& reply = *static_cast<const ExDialog::Reply*>(info->data);
        answers.push_back({info->subtype, reply.request, reply.result});
        if (reply.result != Result::Accepted) return Ex_Continue;
        switch (info->subtype) {
            case POPUP_QUIT_ASK: ++exits; break;
            case POPUP_SETTINGS: ++saves; break;
        }
        return Ex_Continue;
    }
};
```

Only the existing fields in [`ExCbInfo`](../../../libex2/excu/excallback.h#L22-L30) can deliver the required values. Like [Notice of Selection of `ExListView`](../../../libex2/exux/exlistview.cpp#L418-L422), the event type (`type`) is fixed and the details are passed to `subtype` and `data`.

| Parameters | Value passed in example | Significance of the completion function |
| --- | --- | --- |
| `sender` | `this` pointing to the `Screen` object | Own `ExWindow` called listener. If popup is already destroyed, you can still process the cancellation on the remaining screen. |
| `info->type` | `ExDialog::CbCompleted` | This value identifies the completion notice of the dialog. |
| `info->subtype` | [`POPUP_QUIT_ASK` or `POPUP_SETTINGS`](../../../appdemo2/src/message.h#L38-L44) | Identifies the popup that closed. |
| `info->data` | Pointer to `ExDialog::Reply` | `request` is the request number you specified when you opened it, and `result` is one of `Accepted`, `Rejected`, and `Cancelled`. |
| `info->exmsg` | `nullptr` | It's also done with hiding and destruction, so you don't rely on input messages. |

**Each return value serves a different purpose.** A `true` return from `openNotify()` means the request started. Read the decision from `reply.result`. Return `Ex_Continue` from the listener to receive future responses. Returning the approval value directly would [remove the listener](../../../libex2/excu/excallback.cpp#L259-L279) because `true` has the [same value as `Ex_Remove`](../../../libex2/excu/extypes.h#L58-L72).

**Copy only the required values from callback.** `info` and `info->data` `reply` are valid only while `invokeListener()` is running. In the example `answers`, the ID, the request number, and the result are left as values. If you copy only `ExCbInfo`, `data` will have the address of the local variable.

---
## 3. Nested requests and immediate completion

The nesting test opens the settings dialog first and the exit confirmation dialog on top of it. Rejecting exit request 2 leaves settings request 1 active. Accepting only responses that match the most recently issued number would prevent saving the settings for request 1. Since `openPopup()` in `appdemo2` blocks requests while a dialog is active, we reproduced this sequence on a separate test screen.

![The order in which you open the setting 1 and the exit confirmation 2, reject the 2 and approve the 1](img/13-02-nested-requests.svg)

[View original](img/13-02-nested-requests.svg)

**The popup ID identifies the task type. The request number identifies one attempt to open a popup.** All popups on a screen share `serial` in this example, so even a failed attempt uses a number. Follow the steps below when keeping a separate draft for each request.

1. Before calling `openNotify()`, assign the request number and keep the compilation with that number.
2. If it fails at the beginning, delete only the request you have just prepared. Leave the same ID request that is already open.
3. Find the edit with `reply.request` in the Done function and check the ID. If the request has already been invalidated, skip it. Valid requests are first pulled out of the list and saved or discarded.

A response can arrive while the dialog is [setting the initial focus](../../../libex2/exux/exdialog.cpp#L293-L304). In the reentrancy test, the focus callback accepts the first request and the completion handler reopens the same popup. The second request is already in progress when the first `openNotify()` returns. Marking the first request as pending at that point would revive a completed request.

---
## 4. Completion callback flow

[`exDismiss()`](../../../libex2/exux/exdialog.cpp#L142-L170) removes the completed session from the list before attempting to restore focus. A new popup may open or the owning `ExWindow` may be destroyed during that step. The test patch reads the request from the detached session `s` to keep it separate from any new popup request. It checks the receiver’s lifetime again just before sending the notification.

```cpp
if (s.notifyId) {
    if (!s.windowAlive.expired()) {
        using Result = ExDialog::Result;
        const auto outcome = s.cancelled ? Result::Cancelled :
                             accepted ? Result::Accepted : Result::Rejected;
        ExDialog::Reply reply{s.request, outcome};
        ExCbInfo info(ExDialog::CbCompleted, *s.notifyId, nullptr, &reply);
        (void)s.window->invokeListener(info.type, &info);
    }
} else if (s.completed) {
    s.completed(accepted);
}
```

![After the session clean-up, we check the lifetime of the receiver, record the response, and increase the number of shutdowns and save settings per approved popup.](img/13-03-completion-flowchart.svg)

[Figure 13-03 · View original](img/13-03-completion-flowchart.svg)

`openNotify()` does not create nested loops that wait for user responses. At the end of the call, [`invokeListener()`](../../../libex2/extk/exwidget.h#L380-L387) calls the listener directly. If the next popup closes immediately, the callback call may overlap. When you need to stop processing these chains, like [Delay forwarding example](#7-the-appdemo2-example-with-openpopup-and-onpopupdone), the listener can copy and publish only the value and leave the subsequent work to the GUI loop. The results and edits are then copied and re-validated at the time of execution for the receiver and the request.

---
## 5. Acceptance, rejection, and screen destruction

When the user presses the **Cancel** button, the setting popup calls `reject()`. The result is `Rejected`. `Cancelled` writes if the program hides or destroys popup before receiving a response. [The distinction between outcomes in note 12](12_Sync_Popup_Nested_Loop_Design.md#33-dialog-results-and-cancellation) applied to asynchronous notice.

| Situation | Suggested Notice | What to do on the Settings screen |
| --- | --- | --- |
| Call `accept()` with Save button | `Accepted` | Attempts to save as an edit at the time of approval. |
| Call `reject()` with Cancel button or Esc | `Rejected` | Discard the edit and return to the previous screen. |
| Before responding popup [Hide](../../../libex2/exux/exdialog.cpp#L205-L215) or [Destroy](../../../libex2/exux/exdialog.cpp#L339-L345) | `Cancelled` if `ExWindow` is alive | Clean up requests only. Do not read values from a closed widget. |
| Proprietary Destroy Up to `ExWindow` | Skip to content | We also organize the screen-owned edits. |
| Failed to open | Returns `false` without sending a notification | The caller cleans up only the failed request. |

If you do the same thing for rejection and cancellation, it checks the result like [2 C++17 examples](#2-a-c17-example-of-handling-completion-with-excbinfo). If each popup has different behavior after rejection, put `switch (info->subtype)` first and check `reply.result` in each quarter. In both cases, the completion function selects the following actions, and file storage or error recovery is handled by function-specific functions.

---
## 6. User interactions when changing settings

The figure shows the synchronous [Set Popup](../../../appdemo2/src/view/wgtsettings.cpp#L106-L143) and [Storage processing of the main window](../../../appdemo2/src/view/wndmain.cpp#L747-L773) of the current `appdemo2`. If you close with [Esc](../../../libex2/exux/exdialog.cpp#L381-L385), it retains the existing settings. If you select Save, new skins and languages will be applied only if the file is saved successfully.

![Activity diagram that handles user and settings popup, main window settings changes and displays different results depending on undo, save success, and save failure](img/13-04-settings-user-activity.svg)

[Figure 13-04 · View original](img/13-04-settings-user-activity.svg)

**Acceptance can still lead to a failed save.** [`WgtSettings::askModal()`](../../../appdemo2/src/view/wgtsettings.cpp#L180-L203) copies the selected values to a draft when `exec(gWatchGui, …)` returns acceptance. When saving changes, [`saveEnv()`](../../../appdemo2/src/env.cpp#L599-L666) acquires a lock and rereads the latest file. [`showSettings()`](../../../appdemo2/src/view/wndmain.cpp#L747-L773) applies the settings to the screen only on `EnvSaveResult::Saved` and restores the previous settings on failure. In an asynchronous version, copy the selections to a per-request draft before `accept()` because restoring focus can reopen the same popup.

First decide which component should receive notifications for the user list. Despite its name, [`POPUP_USER_EDIT`](../../../appdemo2/src/view/wndmain.cpp#L653-L655) opens the user list. The list should handle edits to individual users, leaving the main window to [save changes and handle conflicts](../../../appdemo2/src/view/wndmain.cpp#L719-L739) when the user accepts the entire list. The test patch always notifies the owning `ExWindow`, so the listener in `WndMain` also receives completion notifications from the [editor opened by the list](../../../appdemo2/src/view/wgtuserlistpopup.cpp#L239-L265). The [review](#9-review-of-completion-notifications) describes possible improvements.

---
## 7. The appdemo2 example with `openPopup()` and `onPopupDone()`

As the [flowchart in section 1](#1-how-exdialog-reports-completion-and-the-screen-chooses-the-next-action) shows, **one listener per screen** handles the results for [options B and C](12_Sync_Popup_Nested_Loop_Design.md#342-compare-improvements) from note 12. The popup still blocks input to the underlying widgets, but the caller returns without waiting for a response. `openPopup()` passes the popup ID and request number. When `ExDialog` closes, it puts both values and the result in [`ExCbInfo`](../../../libex2/excu/excallback.h#L22-L30) and notifies the `CbCompleted` listener of the owning `ExWindow`. Placing `openPopup()` next to `onPopupDone()` makes it easy to compare the two lists of IDs.

Below is a sketch that changed [`WndMain::openPopup()` of `appdemo2`](../../../appdemo2/src/view/wndmain.cpp#L631-L663) this way. `openNotify()`, `CbCompleted`, `Result`, and `Reply` are only in the `libexux` test patch in this article. On the app side, we assume that the preparatory part from `askModal()` to `exec()` is separated by `prepare()`. The declaration and listener parameters are the same as [2 C++17 examples](#2-a-c17-example-of-handling-completion-with-excbinfo).

```cpp
// Sketch: openNotify(), CbCompleted, Result, and Reply come from the libexux
// test patch of this article. prepare() is the setup part of askModal().
//
// The constructor connects the listener once:
//     (void)connect(this, &WndMain::onPopupDone, ExDialog::CbCompleted);
uint32 WndMain::openPopup(const uint32 popupId)
{
    if (ExDialog::active(*this)) {
        return Ex_Break;
    }
    pageWidgets.stopInputFilter();
    const uint64 request = ++popupSerial;      // before opening: it may complete at once
    switch (popupId) {
        case POPUP_QUIT_ASK:
            popup.prepare(res.s.quit, res.s.popup_quit_message, true);
            (void)popup.openNotify(popupId, request);
            break;
        case POPUP_SETTINGS:
            settingsDrafts[request] = env.ui;  // the popup writes its choice here before accept()
            settings.prepare(&settingsDrafts[request]);
            if (!settings.openNotify(popupId, request)) {
                settingsDrafts.erase(request);
            }
            break;
        default:
            return Ex_Continue;
    }
    return Ex_Break;                           // no nested loop
}

uint32 WndMain::onPopupDone(ExWidget*, ExCbInfo* info)
{
    const auto& reply = *static_cast<const ExDialog::Reply*>(info->data);
    handlePopupDone(info->subtype, reply);
    return Ex_Continue;                        // true would equal Ex_Remove
}

void WndMain::handlePopupDone(const uint32 id, const ExDialog::Reply& reply)
{
    using Result = ExDialog::Result;
    switch (id) {
        case POPUP_QUIT_ASK:
            if (reply.result == Result::Accepted) {
                ExQuitMainLoop();
            }
            break;
        case POPUP_SETTINGS: {
            const auto draft = settingsDrafts.find(reply.request);
            if (draft == settingsDrafts.end()) {
                break;                         // already invalidated
            }
            const UiSettings edited = draft->second;
            settingsDrafts.erase(draft);       // take it out before saving
            if (reply.result == Result::Accepted) {
                saveAndApplySettings(edited);  // the code after askModal() in showSettings()
            }
            break;
        }
    }
}
```

- **Assign the request number before opening the popup.** If the initial focus target accepts immediately, completion can occur [before `openNotify()` returns](../../../libex2/exux/exdialog.cpp#L293-L304). If startup fails, discard only the draft just prepared.
- **The screen stores drafts by request number.** No lambda captures a local variable, so no `shared_ptr` is needed. Reopening the same popup keeps earlier responses separate. The function that saves and applies approved changes contains the code that follows `askModal()` in the existing [`showSettings()`](../../../appdemo2/src/view/wndmain.cpp#L747-L773).
- **Return `Ex_Continue` from the listener.** Returning approval directly would remove the listener before the next notification because `true` equals `Ex_Remove`.
- **Distinguish `Rejected` from `Cancelled`.** The Cancel button and Esc produce `Rejected`. Hiding or destroying the popup programmatically before a response produces `Cancelled`. In either case, this example simply discards the draft.

[`exDismiss()`](../../../libex2/exux/exdialog.cpp#L142-L170) invokes the `openNotify()` listener directly, so `onPopupDone()` runs while the popup is closing. Opening another popup or closing a different one on acceptance can [nest completion callbacks](12_Sync_Popup_Nested_Loop_Design.md#26-call-depth-of-exmodalblock-and-exmodalunblock). To defer processing, have the listener copy just the values and post them with [`ExPostMessage(em, receiver)`](../../../libex2/extk/exmessage.h#L334-L335). On the GUI thread, `exWatchDisp` then calls `handlePopupDone()` when it dispatches that message. The timing matches [message-based completion (B)](12_Sync_Popup_Nested_Loop_Design.md#346-example-b-reporting-completion-with-a-message) in note 12. Add the message number `WM_APP_POPUP_DONE` to the app’s [list of `WM_APP_*` messages](../../../appdemo2/src/message.h#L27-L36).

```cpp
// Deferred variant: the listener posts a copy, and the work runs on a later pass.
uint32 WndMain::onPopupDone(ExWidget*, ExCbInfo* info)
{
    const auto& reply = *static_cast<const ExDialog::Reply*>(info->data);
    const ExMsg em(getHwnd(), WM_APP_POPUP_DONE, info->subtype,
                   int64((reply.request << 2) | static_cast<uint64>(reply.result)));
    if (!ExPostMessage(em, lifetime())) {
        handlePopupDone(info->subtype, reply); // the queue is full: finish now
    }
    return Ex_Continue;
}

// WndMain::onHandler()
if (em->message == WM_APP_POPUP_DONE) {
    const ExDialog::Reply reply{uint64(em->lParam) >> 2,
                                static_cast<ExDialog::Result>(em->lParam & 3)};
    handlePopupDone(em->wParam, reply);
    return Ex_Break;
}
```

The diagram compares two ways to open the settings popup and save changes. Direct notification saves the settings before `accept()` returns in step 4. Deferred delivery posts the notification in step 4 and saves the settings in step 5. In both cases, `openPopup()` returns at step 2, leaving no call frame or nested loop while the app waits for a response.

```text
① Select menu item  WM_APP_SHOW(POPUP_SETTINGS)   onHandler() -> openPopup()
② openPopup()       settings.openNotify(id, n)     Return Ex_Break to the GUI loop
③ User input        GUI loop                       Only the popup receives input
④ Save button       settings.accept()              Directly call onPopupDone() or post WM_APP_POPUP_DONE for later
⑤ Later dispatch    onHandler()                    Deferred call to handlePopupDone() -> saveAndApplySettings()
```

The A, B, and E in the next table are the names in [Compare Improvements](12_Sync_Popup_Nested_Loop_Design.md#342-compare-improvements) in the 12th article. This method of writing is applied to E.

| Comparison | A. Synchronous `askModal()` | E. Asynchronous popup (`openNotify()`) | B. Completion by message |
| --- | --- | --- | --- |
| Location of the code after the response | Next line of the same function | `case` of `handlePopupDone()` | `case` of `onDialogDone()` |
| While waiting for a response | A nested loop and a nested frame are left | No Remaining | No Remaining |
| Completion point | `exec()` is back | Direct: During Closed / Delay: Next Loop | Repeat Next |
| Editorial | Locally Variable | Keep screen by request number | Popup Owned |
| Required changes | nested loop Reinforcement (core) | `libexux` `openNotify()`, app popup `prepare()` | dialog API and message number |

**Keep synchronous option A as the default, as [recommended in note 12](12_Sync_Popup_Nested_Loop_Design.md#344-prefer-synchronous-calls-and-use-asynchronous-completion-only-when-needed).** For popups whose callers cannot wait for a response, consider E before B. Option E adds one function with a distinct name to `libexux` and preserves the `libex2` signatures. Deferred delivery gives it the same execution order as B. [Section 8](#8-completion-notification-tests) reports the results of interacting directly with widgets in the patched fb0 and X11 builds. We did not compile or test `prepare()` or deferred delivery in the sketch above.

---
## 8. Completion notification tests

Linux x86-64 runs `libexux` test and C++17 test `dialog_notify` in two configurations: fb0 and X11 `dialog_notify` verifies how `ExDialog` informs its results directly. Both have passed the exam.

| Test of direct notification examples | Confirmed Results |
| --- | --- |
| Confirm setting 1 and exit 2 | After 2 rejections, 1 approval has arrived. It ended 0 times, 1 times. There were no duplicate notices when calling `accept()` again. |
| Open Settings as request 3, then open the same popup as request 4 | Request 4 failed to start and request 3 remained active. Even after two hide operations, request 3 received `Cancelled` only once. |
| 5 exit approvals and 6 popup destruction | 5 was `Accepted` and 6 was `Cancelled`. The notification order on the first screen is 2 → 1 → 3 → 5 → 6. |
| Destroy existing `open()` calls and receivers | No new notices have occurred in the existing `open(nullptr, {})`. When the owned `ExWindow` was destroyed on a separate screen, the external counter was checked 0 times. |
| Accept immediately on focus and reopen the same popup | The second request opened before the first `openNotify()` returned. The listener received exactly one acceptance for the first request and one rejection for the second. |

The receiver destruction test attached an external counter with `addListener()`. A listener registered with `connect()` [disconnects automatically when the receiver expires](../../../libex2/excu/exlink.cpp#L11-L21), so the on-screen response log alone cannot show whether the dialog skipped the notification. On fb0, we temporarily removed the lifetime check just before notification. The counter detected the notification and the test failed as intended.

Reproduction scripts were run with the following command in `extk-1.2/` on Linux x86-64. The script copied the source to the temporary directory and applied patches only to `extk-1.2/libex2/exux/exdialog.h` and `extk-1.2/libex2/exux/exdialog.cpp`. Test patches were used only for this test and not for storage sources.

```bash
bash wip/main-watch/dialog_notify.sh .
```

The test checked the number of callbacks and quarters. Actual file storage, app shutdown, and user input and resizing in Windows were not included in the trial range.

---
## 9. Review of completion notifications

The test patch and reproduction script were checked again on December 24, 2026. The script result was the same as the execution record. The following four must be set before adoption.

1. **Let callers choose the receiver.** The test patch always calls the owning `ExWindow`’s listener from [`exDismiss()`](../../../libex2/exux/exdialog.cpp#L142-L170). When a user list opens an editor, the list should receive the edit result. Attaching its listener to the window would deliver every popup completion in that window and require filtering by ID. We propose passing the receiver to `openNotify(receiver, id, request, initialFocus)` and checking its lifetime immediately before notification. If omitted, the owning `ExWindow` would remain the default receiver. Notifying the parent widget would still require forwarding when a different component handles the result.
2. **Keep popup IDs unique within each receiver.** If the owning `ExWindow` receives notifications, the app screen and library widgets in that window share one `CbCompleted` event. If each uses `openNotify()`, they need an ID allocation rule. The receiver argument proposed in item 1 lets each receiver assign IDs independently.
3. **Define a reserved range for callback IDs.** The [comment on callback IDs in `appdemo2`](../../../appdemo2/src/message.h#L46-L49) says the library reserves only values below `Ex_CbUser`. However, [`ExListView::CbSelect`](../../../libex2/exux/exlistview.h#L23) already uses `Ex_CbUser + 0x21U`, and the test patch follows that convention by assigning `Ex_CbUser + 0x22U` to `CbCompleted`. We propose reserving offsets from `Ex_CbUser + 0x20U` through `0x3FU` for `libexux`, assigning other values to apps, and updating the comment.
4. **Test interaction with synchronous `exec()` calls.** Since synchronous dialogs are the default, a completion listener might call `askModal()`. The nested loop then runs while `exDismiss()` is invoking the listener. On return, processing resumes with a check of the innermost `exec()` session. The test screen did not call `ExModule::init()`, leaving `exWatchDisp` unset, so `exec()` could not start and the path remains untested. Assign a temporary watch as in the [`libexux` dialog test’s `ModalWatch`](../../../libex2/exux/tests/dialog.cpp#L51-L75). Test `exec()` inside a listener, `openNotify()` over `exec()`, and the reverse order.

---
## 10. Recommendation

**For asynchronous dialogs, we propose `ExDialog::openNotify()` so `libexux` can report completion directly with `ExCbInfo`.** The app connects a `CbCompleted` listener once when initializing the screen. Each time it opens a popup, it passes an ID and a request number. One completion handler reads `info->subtype` and `info->data` to decide what to do next. No per-popup lambda is necessary.

The proposal keeps the `libex2` API and `ExCbInfo` structure intact. Existing `ExDialog::exec()` and `open()` calls stay unchanged. Only requests started with `openNotify()` trigger the new notification. A distinct name keeps existing `open(nullptr, {})` calls unambiguous.

The test patch temporarily set `CbCompleted` to `Ex_CbUser + 0x22U`. Before release, follow the [review recommendations](#9-review-of-completion-notifications) to reserve a range of callback IDs for `libexux`. Decide whether to always notify the owning `ExWindow` or let the caller specify the recipient. The decision to adopt the change and the choice of public API names are both pending until the next release.
