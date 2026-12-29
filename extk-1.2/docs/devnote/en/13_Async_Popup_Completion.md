# Handling asynchronous popup completion in one callback

[한국어](../13_Async_Popup_Completion.md)

[Development notes](README.md) · [12. Nested loops and completion in modal dialogs](12_Sync_Popup_Nested_Loop_Design.md) · [ExDialog API](../../refdoc/en/api/ExDialog.md#open) · [ExCbInfo](../../refdoc/en/api/ExCallback.md#excbinfo)

2026-12-24 · The experiment compared asynchronous completion methods using `534132c` on `dev-test`.

> **Current API** · `openNotify()`, `CbCompleted`, and `Reply` belong only to the test patch. [`ExDialog::open()` and `openInline()`](../../refdoc/en/api/ExDialog.md#open) return whether a session started. A failed start invokes no completion callback. A successful session invokes its registered callback once [after unlinking the session and attempting to restore focus](../../../libex2/exux/exdialog.cpp#L139-L178). The argument is `true` for acceptance or `false` for rejection, hiding, or destruction before a reply. The app checks the lifetime of receivers referenced by the callback.

The test code, patches, and logs were removed with the temporary `wip/main-watch/` directory. The results below were recorded before removal.

While editing settings, open the exit confirmation popup. Declining returns you to Settings. Accepting the settings then saves them once. To handle both responses in one function, **connect a single listener during screen initialization and have `ExDialog` report the popup ID and result directly in `ExCbInfo`**.

[Note 12](12_Sync_Popup_Nested_Loop_Design.md) describes registration and return in synchronous `exec()` calls. The test code below uses the former `connect()` API. Current code registers widget listeners with [ExWidget::link()](../../refdoc/en/api/ExWidget.md#link) and passes the asynchronous completion callback to [ExDialog::open()](../../refdoc/en/api/ExDialog.md#open).

---
## 1. How ExDialog reports completion and the screen chooses the next action

Currently, [`WndMain::openPopup()`](../../../appdemo2/src/view/wndmain.cpp#L592-L624) handles shutdown checks and settings synchronously. When `askModal()` returns, set the next action in the place you called it. If you switch to asynchronous, you should know which popup you opened at the time the response came.

The proposed method only calls `settings.openNotify(POPUP_SETTINGS, ++serial)` when opening the configuration. `ExDialog` keeps two values in the session that it received when it opened. When closed, add the reason for completion and notify the `ExWindow` who owns the dialog. `libextk` returns the app's popup ID, so you don't need to refer to your app's `message.h`.

| How to Call | The value that the caller receives | Where to handle completions |
| --- | --- | --- |
| Original [`exec()`](../../../libex2/exux/exdialog.cpp#L298-L316) | Exit the nested event loop and return whether or not to approve. | Divide by return value from the function called. |
| Original [`open(initialFocus, completed)`](../../../libex2/exux/exdialog.h#L50-L52) | Returns whether to start. | Each request is approved by the specified `Completion(bool)`. |
| Proposed `openNotify(id, request, initialFocus)` | Returns whether to start. The default for `initialFocus` is `nullptr`. | Once connected to the screen, the `onPopupDone()` receives the ID, the request number, and the reason for completion. |

**Why collect completed notices in one place** — `openNotify()` directly informs you of the ID and request number that `ExDialog` received when it opened popup. So every time your app calls `open()`, you don't have to write lambda to check for receiver life and convert it to a notification like [`Ex_CbPopupClose`](../../../appdemo2/src/message.h#L43-L46) in your app. Unlike `false` in `Completion(bool)`, `Result` distinguishes between user rejection and popup loss.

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

Only the existing fields in [`ExCbInfo`](../../../libex2/excu/excallback.h#L22-L30) can deliver the required values. Like [Notice of Selection of `ExListView`](../../../libex2/exux/exlistview.cpp#L386-L395), the event type (`type`) is fixed and the details are passed to `subtype` and `data`.

| Parameters | Value passed in example | Significance of the completion function |
| --- | --- | --- |
| `sender` | `this` pointing to the `Screen` object | Own `ExWindow` called listener. If popup is already destroyed, you can still process the cancellation on the remaining screen. |
| `info->type` | `ExDialog::CbCompleted` | This value identifies the completion notice of the dialog. |
| `info->subtype` | [`POPUP_QUIT_ASK` or `POPUP_SETTINGS`](../../../appdemo2/src/message.h#L34-L41) | Tell me which popup is finished. |
| `info->data` | Pointer to `ExDialog::Reply` | `request` is the request number you specified when you opened it, and `result` is one of `Accepted`, `Rejected`, and `Cancelled`. |
| `info->exmsg` | `nullptr` | It's also done with hiding and destruction, so you don't rely on input messages. |

When **The return value is different.** `openNotify()` returns `true`, it means that the request has been initiated. Approvals are read in `reply.result`. The listener returns `Ex_Continue` for the next response. `true` is [Same as `Ex_Remove`](../../../libex2/excu/extypes.h#L58-L64) and [The listener is removed](../../../libex2/excu/excallback.cpp#L259-L279).

**Copy only the required values from callback.** `info` and `info->data` `reply` are valid only while `invokeListener()` is running. In the example `answers`, the ID, the request number, and the result are left as values. If you copy only `ExCbInfo`, `data` will have the address of the local variable.

---
## 3. Nested requests and immediate completion

In the nested test, open the settings first and then open OK to exit on them. If you reject the 2nd shutdown request, the 1st setup request is still valid. If you receive the same response as your most recently issued number, you will not be able to save settings 1. Currently, `appdemo2`'s `openPopup()` blocks requests if they already have an active dialog, so this order was reproduced on a separate test screen.

![The order in which you open the setting 1 and the exit confirmation 2, reject the 2 and approve the 1](img/13-02-nested-requests.svg)

[View original](img/13-02-nested-requests.svg)

In the **The popup ID identifies the type of task, and the request number identifies a single open attempt.** example, every popup on the screen shares `serial`, so any failed attempt will also use a number. When an app manages a request-specific edit, it handles it in the following order.

1. Before calling `openNotify()`, assign the request number and keep the compilation with that number.
2. If it fails at the beginning, delete only the request you have just prepared. Leave the same ID request that is already open.
3. Find the edit with `reply.request` in the Done function and check the ID. If the request has already been invalidated, skip it. Valid requests are first pulled out of the list and saved or discarded.

The reason this order is required is because it can be answered in [Passing the first focus](../../../libex2/exux/exdialog.cpp#L270-L296). The reentry test approves the first request in focus callback and reopens the same popup during completion. A second request is already in progress when the first `openNotify()` is returned. If you record your first request as pending immediately after the return, the finished request will be revived.

---
## 4. Completion callback flow

[`exDismiss()`](../../../libex2/exux/exdialog.cpp#L139-L167) first removes the finished session from the list and attempts to restore focus. In the process, a new popup may open or the `ExWindow` may be destroyed. The test patch reads the request value from the separated session `s`. Do not mix with new popup requests. Just before the notice, make sure the receiver is alive again.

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
| Before responding popup [Hide](../../../libex2/exux/exdialog.cpp#L197-L206) or [Destroy](../../../libex2/exux/exdialog.cpp#L331-L337) | `Cancelled` if `ExWindow` is alive | Clean up requests only. Do not read values from a closed widget. |
| Proprietary Destroy Up to `ExWindow` | Skip to content | We also organize the screen-owned edits. |
| Failed to open | `false` return, no notice | The pager only cleans up failed requests. |

If you do the same thing for rejection and cancellation, it checks the result like [2 C++17 examples](#2-a-c17-example-of-handling-completion-with-excbinfo). If each popup has different behavior after rejection, put `switch (info->subtype)` first and check `reply.result` in each quarter. In both cases, the completion function selects the following actions, and file storage or error recovery is handled by function-specific functions.

---
## 6. User interactions when changing settings

The figure shows the synchronous [Set Popup](../../../appdemo2/src/view/wgtsettings.cpp#L88-L123) and [Storage processing of the main window](../../../appdemo2/src/view/wndmain.cpp#L708-L734) of the current `appdemo2`. If you close with [Esc](../../../libex2/exux/exdialog.cpp#L373-L376), it retains the existing settings. If you select Save, new skins and languages will be applied only if the file is saved successfully.

![Activity diagram that handles user and settings popup, main window settings changes and displays different results depending on undo, save success, and save failure](img/13-04-settings-user-activity.svg)

[Figure 13-04 · View original](img/13-04-settings-user-activity.svg)

**Acceptance can still lead to a failed save.** [`WgtSettings::askModal()`](../../../appdemo2/src/view/wgtsettings.cpp#L163-L186) copies the selected values to a draft when `exec(gWatchGui, …)` returns acceptance. When saving changes, [`saveEnv()`](../../../appdemo2/src/env.cpp#L598-L660) acquires a lock and rereads the latest file. [`showSettings()`](../../../appdemo2/src/view/wndmain.cpp#L709-L735) applies the settings to the screen only on `EnvSaveResult::Saved` and restores the previous settings on failure. In an asynchronous version, copy the selections to a per-request draft before `accept()` because restoring focus can reopen the same popup.

When applying to a user list, you must specify where you receive notifications from. [`POPUP_USER_EDIT`](../../../appdemo2/src/view/wndmain.cpp#L614-L616) opens the user list, unlike its name. Editing results from individual users are processed from the list, and the main window is natural to take over the [Storage and Crash Processing](../../../appdemo2/src/view/wndmain.cpp#L680-L700) when the entire list is approved. However, the test patch always sends a notification to the owner `ExWindow`, so the completion of [Open Editor](../../../appdemo2/src/view/wgtuserlistpopup.cpp#L187-L212) also arrives at the listener of `WndMain`. The room was cleaned up in [Review Opinion](#9-review-of-completion-notifications).

---
## 7. The appdemo2 example with `openPopup()` and `onPopupDone()`

Like [1 Flow Chart](#1-how-exdialog-reports-completion-and-the-screen-chooses-the-next-action), [B·C Solution](12_Sync_Popup_Nested_Loop_Design.md#342-compare-improvements) writes the result processing part of article 12 to **One listener per screen**. The pop-up remains modal to user input, but the caller returns without waiting for a response. The opening `openPopup()` passes the popup ID and request number, and when it closes, `ExDialog` puts both values and results in the [`ExCbInfo`](../../../libex2/excu/excallback.h#L22-L30) and alerts the `CbCompleted` listener of the own `ExWindow`. With `openPopup()` and `onPopupDone()` up and down, you can compare the same list of IDs side by side.

Below is a sketch that changed [`WndMain::openPopup()` of `appdemo2`](../../../appdemo2/src/view/wndmain.cpp#L592-L624) this way. `openNotify()`, `CbCompleted`, `Result`, and `Reply` are only in the `libextk` test patch in this article. On the app side, we assume that the preparatory part from `askModal()` to `exec()` is separated by `prepare()`. The declaration and listener parameters are the same as [2 C++17 examples](#2-a-c17-example-of-handling-completion-with-excbinfo).

```cpp
// Sketch: openNotify(), CbCompleted, Result, and Reply come from the libextk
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

- If the widget that received the first focus of **The request number is assigned before opening.** is approved immediately, the [Before `openNotify()` is returned](../../../libex2/exux/exdialog.cpp#L270-L296) can be completed. If it fails at the beginning, delete only the edits you have just prepared.
- `shared_ptr` is not required because **The editor will keep the screen with the request number.** local variable is not captured in lambda, and reopening the same popup does not mix with the previous response. After approval, storage and application are functions that have moved the code from the current [`showSettings()`](../../../appdemo2/src/view/wndmain.cpp#L708-L734) to `askModal()`.
- If you return **The listener returns `Ex_Continue`.** approval as it is, `true` is the same value as `Ex_Remove`, and the listener will fail from the next notification.
- The Cancel button and Esc for the **Difference between `Rejected` and `Cancelled`.** user are `Rejected`, and `Cancelled` if the program hides or destroys popup before responding. In both cases, the above example will only be edited.

`openNotify()`'s notification is called directly from within [`exDismiss()`](../../../libex2/exux/exdialog.cpp#L139-L167), so `onPopupDone()` runs while popup is closed. After approval, if there is a chain operation that opens the next popup or closes another popup, it may be [Done calls overlapping again](12_Sync_Popup_Nested_Loop_Design.md#26-call-depth-of-exmodalblock-and-exmodalunblock). In this case, the listener copies only the value and publishes it to the existing [`ExPostMessage(em, receiver)`](../../../libex2/extk/exmessage.h#L334-L335), so the GUI thread’s `exWatchDisp` calls `handlePopupDone()` when it dispatches the posted message. You get the same execution point as [Message method completed (B)](12_Sync_Popup_Nested_Loop_Design.md#346-example-b-message-method-completed) in article 12. `WM_APP_POPUP_DONE` is the number to add to your app's [List of `WM_APP_*`](../../../appdemo2/src/message.h#L25-L32).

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

The order is as follows until you open and save the settings popup. Direct notices finish saving before `accept()` returns from 4, delay delivery is only posted from 4 and then saved at 5. In both cases, `openPopup()` returns at 2, leaving no call frame and nested loop while waiting for a response.

```text
① Select menu item  WM_APP_SHOW(POPUP_SETTINGS)   onHandler() -> openPopup()
② openPopup()       settings.openNotify(id, n)     Return Ex_Break to the GUI loop
③ User input        GUI loop                       Only the popup receives input
④ Save button       settings.accept()              Directly call onPopupDone() or post WM_APP_POPUP_DONE for later
⑤ Later dispatch    onHandler()                    Deferred call to handlePopupDone() -> saveAndApplySettings()
```

The A, B, and E in the next table are the names in [Compare Improvements](12_Sync_Popup_Nested_Loop_Design.md#342-compare-improvements) in the 12th article. This method of writing is applied to E.

| Compare | A. Synchronous `askModal()` | E. asynchronous popup (`openNotify()`) | B. Message method completed |
| --- | --- | --- | --- |
| Location of the code after the response | Next line of the same function | `case` of `handlePopupDone()` | `case` of `onDialogDone()` |
| While waiting for a response | A nested loop and a nested frame are left | No Remaining | No Remaining |
| Completion point | `exec()` is back | Direct: During Closed / Delay: Next Loop | Repeat Next |
| Editorial | Locally Variable | Keep screen by request number | Popup Owned |
| Required changes | nested loop Reinforcement (core) | `libextk` `openNotify()`, app popup `prepare()` | dialog API and message number |

**Keep synchronous option A as the default, as [recommended in note 12](12_Sync_Popup_Nested_Loop_Design.md#344-prefer-synchronous-calls-and-use-asynchronous-completion-only-when-needed).** For popups whose callers cannot wait for a response, consider E before B. Option E adds one function with a distinct name to `libextk` and preserves the `libex2` signatures. Deferred delivery gives it the same execution order as B. The [test results in section 8](#8-completion-notification-tests) cover direct widget interaction with the test patch in the fb0 and X11 builds. We did not compile or test `prepare()` or deferred delivery in the sketch above.

---
## 8. Completion notification tests

Linux x86-64 runs `libextk` test and C++17 test `dialog_notify` in two configurations: fb0 and X11 `dialog_notify` verifies how `ExDialog` informs its results directly. Both have passed the exam.

| Test of direct notification examples | Confirmed Results |
| --- | --- |
| Confirm setting 1 and exit 2 | After 2 rejections, 1 approval has arrived. It ended 0 times, 1 times. There were no duplicate notices when calling `accept()` again. |
| Open Settings as request 3, then open the same popup as request 4 | Request 4 failed to start and request 3 remained active. Even after two hide operations, request 3 received `Cancelled` only once. |
| 5 exit approvals and 6 popup destruction | 5 was `Accepted` and 6 was `Cancelled`. The notification order on the first screen is 2 → 1 → 3 → 5 → 6. |
| Destroy existing `open()` calls and receivers | No new notices have occurred in the existing `open(nullptr, {})`. When the owned `ExWindow` was destroyed on a separate screen, the external counter was checked 0 times. |
| Instantly approve in focus and reopen the same popup | The second request was opened before the first `openNotify()` was returned. I received one approval of the first request and one rejection of the second request. |

The receiver destruction test connected an external counter with `addListener()`. The listener registered with `connect()` is [Auto-disable at end of life](../../../libex2/excu/exlink.cpp#L11-L21), so it is difficult to determine if the notification itself has been omitted by the screen's response history alone. In the fb0 configuration, when the same test was run with a temporary patch minus the life test before the notification, the external counter detected the notification and the test failed as intended.

Reproduction scripts were run with the following command in `extk-1.2/` on Linux x86-64. The script copied the source to the temporary directory and applied patches only to `extk-1.2/libex2/exux/exdialog.h` and `extk-1.2/libex2/exux/exdialog.cpp`. Test patches were used only for this test and not for storage sources.

```bash
bash wip/main-watch/dialog_notify.sh .
```

The test checked the number of callbacks and quarters. Actual file storage, app shutdown, and user input and resizing in Windows were not included in the trial range.

---
## 9. Review of completion notifications

The test patch and reproduction script were checked again on December 24, 2026. The script result was the same as the execution record. The following four must be set before adoption.

1. The **You should be able to choose where to receive notifications.** test patch always calls the listener of the `ExWindow` it owns in [`exDismiss()`](../../../libex2/exux/exdialog.cpp#L139-L167). In the user list → edit where dialog opens another dialog, the list must receive the edit result. If the list connects the listener to the window separately, all popup in that window must be completed and filtered by ID. `openNotify(receiver, id, request, initialFocus)` suggests how to verify the life of the receiver just before receiving notice. If you omit the receiver, it will notify the `ExWindow` as it is now owned. There is also a way to notify the parent widget in the dialog, but the parent and the processing subject will need to pass the code back on to the other screen.
2. Inform **The popup ID must not overlap within a receiver.**-owned `ExWindow` that the app screen and library widget in the same window share one `CbCompleted`. Each `openNotify()` requires a rule that divides the ID range. If you use the receiver argument of 1, you can set the ID for each receiver.
3. **You must specify the reservation range of the callback number.** [`appdemo2`'s callback number annotation](../../../appdemo2/src/message.h#L43-L46) explains that libraries only book values below `Ex_CbUser`. However, [`ExListView::CbSelect`](../../../libex2/exux/exlistview.h#L23) already uses `Ex_CbUser + 0x21U`, and `CbCompleted` in the test patch uses `Ex_CbUser + 0x22U` in the same way. `libextk` schedules from `Ex_CbUser + 0x20U` to `0x3FU`, and the app proposes a way to fix the comment together after setting other values.
4. Since the **You should test if you mix with the synchronous `exec()`.** synchronous dialog is the default policy, it may occur to open `askModal()` within the completed listener. The nested loop is executed with `exDismiss()` calling the listener, followed by the process of checking the innermost `exec()` session after returning. The test screen does not call `ExInitProcess()`, so this path has not been verified because `exWatchDisp` is empty and `exec()` does not start. In a test that specifies a temporary watch, such as [`ModalWatch` of `libextk` dialog test](../../../libex2/exux/tests/dialog.cpp#L51-L62), you need to check the sequence of `exec()` in the listener, `exec()`, and `openNotify()` in the opposite order.

---
## 10. Recommendation

The **The asynchronous dialog proposes `ExDialog::openNotify()`, where `libextk` informs the completion directly to `ExCbInfo`.** app only connects the `CbCompleted` listener once during screen reset. When you open popup, pass the ID and request number, and read `info->subtype` and `info->data` in one complete function to determine the next action. You don't have to write lambda every time you open popup.

`libex2`'s API and `ExCbInfo` structure are maintained. We will only send new notices to requests started with `openNotify()`, leaving the old `ExDialog::exec()` and `open()` intact. Using a separate name does not cause ambiguity in existing `open(nullptr, {})` calls.

The `CbCompleted` value of the test patch was temporarily specified as `Ex_CbUser + 0x22U`. Prior to deployment, you should set the [Review Opinion](#9-review-of-completion-notifications) to `libextk`'s callback number reservation scope and decide whether to pin the notification receiver to its own `ExWindow` or accept it as an argument. Actual reflection and public API names are determined in the next version release.
