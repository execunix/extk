# Nested loops and completion in modal dialogs

[한국어](../12_Sync_Popup_Nested_Loop_Design.md)

[Development notes](README.md) · [11. Thread design for window message handling](11_Window_Message_Thread_Design.md) · [13. Handling asynchronous popup completion in one callback](13_Async_Popup_Completion.md) · [ExWatch Modal API](../../refdoc/en/api/ExWatch.md#beginmodal) · [ExDialog API](../../refdoc/en/api/ExDialog.md#open) · [Note 22 · Integrated design](22_Integrated_Design.md)

2026-12-24 · Design review and test results for `534132c`.

> **Update on 2026-12-26** · [ExWatch](../../refdoc/en/api/ExWatch.md#beginmodal) uses `beginModal()` to link an `ExModalCtrl` on the caller’s stack. `endModal()` and `cancelModal()` record the first response for a handle. Each `runModal()` call detaches its own control object as the loops unwind from the inside out. The default limit is eight levels, including the main loop. The 32-level test below used the previous configuration.
>
> Removed modal global functions and compatible methods that responded with control object pointers. Respondents call `endModal(handle, value)` or `cancelModal(handle)` of the registered watch. Callback does not keep the address of the control object. The exit reason and response value are read from `ExModalResult`.
>
> [ExDialog::exec(watch, initialFocus)](../../refdoc/en/api/ExDialog.md#exec) checks `exWatchDisp` and keeps the synchronous session, watch reference, and response handle on the stack. In appdemo2, a typical call is `exec(gWatchGui, &btn_ok)`. Passing another watch returns `false` before the dialog appears. Each thread has eight fixed slots for asynchronous sessions. Use `openInline()` for small completion handlers. The comparisons and examples below describe the implementation at the time of the review. The [GUI Thread](11_Window_Message_Thread_Design.md#4-implemented-architecture) now runs the GUI and modal loops formerly handled by the Main Watch. Source links point to the current code for each role.

> **Current API** · In the review below, “current” refers to the time of the test. See the implementation results above for the API and nesting limits in use today.

[exmodal.h](../../../libex2/extk/exmodal.h) and [exmodal.cpp](../../../libex2/extk/exmodal.cpp) contain the GUI modal types and loop. The `libec2` build uses `EX_CORE_ONLY` and excludes modal state. If an outer registration receives a response during a nested call, its control object stays on the stack until the outer call returns.

When `exWatchDisp` is set, only the [watch assigned to the GUI](../../../libex2/extk/exmodal.cpp#L80-L88) can enter a modal loop. The Main Watch takes this role in a single-threaded GUI. During `ExApp::runGui()`, the watch on the GUI thread takes over. The [watch tests](../../../appdemo/tests/watch_gui.cpp) check that `beginModal()` on a worker watch returns an empty handle and that `guiloop()` leaves `WM_QUIT` in the queue. A standalone loop with no `exWatchDisp` can register on a locked watch.

**Registration and return in the current modal loop**

1. [`ExDialog::exec()`](../../../libex2/exux/exdialog.cpp#L302-L320) checks that the caller is using the watch responsible for the GUI and registers the handle before showing the dialog. The first focus callback can answer immediately. If setup fails, the local `ExModalCtrl` releases its registration on destruction.
2. Pass a copy of the [`ExModalHandle`](../../../libex2/extk/exmodal.h) to another thread. [`finishModal()`](../../../libex2/extk/exmodal.cpp#L132-L147) accepts only the first reply to a pending request matching the watch and registration number. The handle does not extend the watch’s lifetime. Keep the watch alive until responders finish.
3. When a posted callback enters [`runModal()`](../../../libex2/extk/exmodal.cpp#L157-L201), the loop first checks for remaining work in the same batch. A response to the active loop or a halt stops the loop before its next stage. The returning loop detaches its own registration before calling `ExApp::collect()`.
4. The [nesting tests](../../../libex2/exux/tests/dialog.cpp#L105-L213) check synchronous depth and asynchronous slot availability separately. Both `open()` and `openInline()` return their asynchronous slot before invoking the completion callback, which can then reopen the same dialog.

The test code, patches, and logs were removed with the temporary `wip/main-watch/` directory. The results below were recorded before removal.

---
## 1. Cause

At the time of this review, a synchronous dialog in EXTK reentered the loop used by [`ExMainLoop()`](../../../libex2/extk/exapp.cpp#L160-L164) via [`modalBlock()`](../../../libex2/extk/exmodal.cpp#L11-L16). Timers and I/O continued to run, but the inner loop could overwrite I/O results that the outer loop had yet to process. Closing a middle dialog in a stack of asynchronous dialogs could also release the input state of the top dialog. Together these problems could cause **the modal result to become final before the caller actually returned**.

[Note 11](11_Window_Message_Thread_Design.md) covers thread design and the Main Watch stall during move and resize operations on Windows.

---
## 2. Proposed designs

### 2.1. Preliminary review and comparison criteria

`libex2` maintains documented behavior with existing APIs, and `libextk`, still pre-deployment, reviewed the premise that the dialog API and the caller could be changed together. The comparison criteria are the caller's return point and the order of delivery of results, nested input and object life, and the scope of modifications for existing apps. The experimental patch was applied only to the experimental copy.

### 2.2. Synchronous and asynchronous modal pros and cons

**Modal sets the target to receive input, and synchronous and asynchronous expressions determine whether the caller is waiting for a response.** Both methods work in GUI thread. [Window Filters](../../../appdemo2/src/view/wndmain.cpp#L415-L514) finds the input target with [`ExDialog::active(window)`](../../../libex2/exux/exdialog.cpp#L213-L217). [`ExWatch::runModal()`](../../refdoc/en/api/ExWatch.md#beginmodal) itself does not limit the input range.

| Check-out | Synchronous `ExDialog::exec()` | Asynchronous `ExDialog::open()` |
| --- | --- | --- |
| Control flow | The caller waits for a response. A [nested loop](../../../libex2/exux/exdialog.cpp#L302-L320) [processes messages, timers, screen updates and I/O](../../../libex2/extk/exmodal.cpp#L157-L201) until [`ExModalCtrl`](../../../libex2/extk/exmodal.h#L35-L52) or Main Watch signals termination. | [Register the session](../../../libex2/exux/exdialog.cpp#L230-L300) and return to the caller. A completion callback or message handler processes the response. |
| Return value | [The current `true`](../../refdoc/en/api/ExDialog.md#exec) means the dialog is alive after approval. `false` is difficult to distinguish between rejection, cancellation, and startup failures. | [The current `true`](../../refdoc/en/api/ExDialog.md#open) stands for open success. Approval is accepted as a registered completion function. The completion function is not called when opening fails. |
| Readability and condition management | You can write the recovery to a function and put the edit in local variable if it fails. | You can complete the caller's task without waiting. Once the steps have been taken, the code is easy to disperse, and you should keep your edits and requests until they are answered. |
| Reentry And Lifespan | While waiting, another callback can change the same data or destroy the widget. Deeper nesting increases the burden of call stacks and unprocessed I/O management. | You can avoid overspending. If you respond during the first focus process, [Complete Functions](../../../libex2/exux/exdialog.cpp#L138-L166) may run before `open()` returns. If the completion function calls the next action directly, a recursion can occur. |
| Cancel and end | Release from the innermost wait. If you cancel the middle dialog, the function returns only after all of the inner queues have been completed. | You can only split the middle session. You must preserve the input from the remaining dialog, and ensure that no previous responses are passed to the reopened session. |

When we look at [End Confirmation Example](#271-examples-of-each-design) and [32-step call depth test](#26-call-depth-of-exmodalblock-and-exmodalunblock) in both ways, we can distinguish between the caller's return point and the completion function. In a single thread configuration at the time of review, Main Watch may be delayed due to long callbacks or default movement/size adjustment in Windows ([Article 11](11_Window_Message_Thread_Design.md#1-cause)).

### 2.3. Modal Loop Implementation Method

| Method | Event processing and delivery of results | Example |
| --- | --- | --- |
| nested loop | The open function processes the event and waits to return the result. | EXTK `exec()`, Win32 `DialogBox()`·`MessageBox()`·`IFileDialog::Show()` |
| Session and Repeat | Every time the caller starts a session and processes a pending event, it inserts a different action. | Cocoa `beginModalSessionForWindow:`·`runModalSession:` |
| Notice of Completion | The caller does not wait and receives the result as callback, message, signal. | EXTK `open()`, Qt `open()`, GTK 4, `GtkAlertDialog`, Cocoa Sheet, Web `<dialog>`, Android `Dialog` |
| Status Based | Check the modal state and user input each time in the main loop. | Dear ImGui `BeginPopupModal()` |

A vimodal dialog created from Win32 to `CreateDialog()` can also send results to the owner with a user message. [Qt][qtdialog] and [GTK 4][gtk4Migration] guide the asynchronous response method to reduce reentry problems that may occur in nested loops.

### 2.4. Use Cases by Modal Method

| Use Cases | Current implementation | Attention when choosing and switching |
| --- | --- | --- |
| App information and modal demonstrations | [The two popup](../../../appdemo2/src/view/wndmain.cpp#L601-L606) All use [`askModal() → exec()`](../../../appdemo2/src/view/wgtpopup.cpp#L161-L180). | App information can be opened with `open()` without the completion function because it doesn't write results. Synchronization demonstration keeps `exec()` because it shows the behavior the caller is waiting for. |
| Confirm termination | [Ends immediately after approval](../../../appdemo2/src/view/wndmain.cpp#L607-L611) is synchronous. | The current flow ending with one conditional is easy to read. If the caller needs to return first, there is a way to send [Existing `CMD_QUIT` commands](../../../appdemo2/src/view/wndmain.cpp#L566-L571) only when approved. |
| Save list selection and settings | Return [Selection Index](../../../appdemo2/src/view/wgtlistpopup.cpp#L233-L251) or [Save the configuration edit and restore it if it fails](../../../appdemo2/src/view/wndmain.cpp#L709-L735). | The synchronous is simple as it uses the result in the next line and processes it in one function up to recovery. |
| User List → Edit User | The values stored in [Editor](../../../appdemo2/src/view/wgtuseredit.cpp#L696-L733) are reflected in [Edit List](../../../appdemo2/src/view/wgtuserlistpopup.cpp#L188-L214), and must be [Approve List](../../../appdemo2/src/view/wgtuserlistpopup.cpp#L391-L401) to [Save to File](../../../appdemo2/src/view/wndmain.cpp#L681-L701). | In the user list test, you can paste `a` into `John` to save the editor, then cancel the list, leaving `John` in the file, and `Johna` when you save the list. If you change the inner edit to asynchronous, you must withhold the delete/save until the edit results are reflected. |
| XML dialog and project views | They both use `open()`. [XML Dialog](../../../libex2/exux/exxmldialog.cpp#L40-L45) will send 1 and 0 to the change event upon approval. [Project View](../../../libex2/exux/exprojectview.cpp#L254-L266) cleans up the displayed dialog. | Asynchronous is a good place to pass results to event or life management code. Make sure that the receiver is alive at the completion and that the same dialog is still being displayed. |
| Open/save the builder's file | [Same as `FileDialog::start()`](../../../extkbldr/src/filedlg.h#L26-L35) and [POSIX](../../../extkbldr/src/filedlg_posix.cpp#L251-L276) write `open()`, and [Windows](../../../extkbldr/src/filedlg_w32.cpp#L83-L90) calls the completion function before `start()` returns after the system dialog is closed. | It is not possible to assume that callingback is performed asynchronous. [Pager](../../../extkbldr/src/editwin.cpp#L2604-L2633) prepares the required status before calling it to complete. If you close from POSIX directly to `FileDialog::cancel()`, it does not call an external completion function. |

### 2.5. Compare event loop implementations with EXTK

Assume that you open Editor (B) within User List (A) and request the termination of A when B is running. Before **The same thread's synchronous call returns from B.**, it depends on whether you accept A's response, whether the result changes with a duplicate response, and when you subtract A from the waiting list.

Qt, WPF, OpenJFX, GTK and GLib checked the source of the version linked to the table. QNX Photon, Win32, Java AWT and AppKit compared based on public documents and examples.

| Implementation | Exit request and actual return | Compare with EXTK |
| --- | --- | --- |
| QNX Photon 6.5.0 SP1 | [`PtModalBlock()`][qnx] and [`PtModalUnblock()`][photonUnblock] share a control object. Only the first unblock request before the call returns takes effect. The [progress dialog example][photonDialog] handles blocking and unblocking input separately. | EXTK also identifies the wait with a control object. The [comment on duplicate unblock requests differs from the actual behavior](#251-the-difference-between-exmodalunblocks-behavior-and-api-description). |
| Qt 6.8.3 | [`QEventLoop::exec()`][qtloop] rejects the reentry of the same object and puts itself in a thread-specific stack. [`exit(code)`][qtExit] writes the target code and exit marks and wakes the dispatcher. When exiting `exec()`, the local object's constructor turns on its own item. | Qt keeps B on the stack even if it asks for an exit of A. If you call `A.exit(1)`, `A.exit(2)` from the same callback, the return code for the loop is 2. The EXTK core turns on the front entry of the list when you release it. |
| WPF 9.0 | [`ShowDialog()`'s display path][wpfShow] still creates `DispatcherFrame` if modal. [hidden][wpfHide] [`Continue`][wpfContinue] will result in empty work, [`PushFrameImpl()`][wpf] will re-check its condition and restore the call depth in `finally`. | Responds during display, even if there is no frame yet. EXTK also records [The first focus is](../../../libex2/exux/exdialog.cpp#L106-L115) results and [Skips loop entry](../../../libex2/exux/exdialog.cpp#L302-L320). |
| JavaFX 21 | [`exitNestedEventLoop(key, value)`][fxApi] specifies the wait by key. [Unregister key][fxKey] and then [`leave()`][fxLoop] will record the result and `LEAVING` status. If A is waiting for shutdown when B falls, check the front again in the follow-up. | JavaFX throws an exception if you request a shutdown with a key that has already been removed. EXTK's [Intrusive list patch](#352-structure-of-intrusive-list) ignores deduplication of disconnected items. |
| GLib 2.84.4 and GTK 3.24.49 | Each [`gtk_dialog_run()`][gtkRun] call has a response ID and a separate `GMainLoop`. [`g_main_loop_quit()`][glibQuit] clears that loop’s running flag and wakes the shared context. | [Event sources in the same context][glibMain] also run inside the nested loop. EXTK shares Main Watch across loops. The [duplicate response test](#252-testing-acceptance-of-the-outer-dialog-and-duplicate-responses-to-the-inner-dialog) shows how the two approaches differ. |
| Win32 | [`DialogBoxParamW()`][winDialog] disables the owner window and runs a message loop. After [`EndDialog()`][winEnd] requests termination, cleanup occurs when the dialog procedure returns, before the next message is read. | In EXTK the waiting caller also resumes after the current callback. [Win32 examples][winQuit] repost `WM_QUIT`. [EXTK](../../../libex2/extk/exmodal.cpp#L59-L66) records the exit code on the current control object and stops the watch running `dispatch()`. In split mode, that watch runs on the GUI thread. |
| AWT·Swing, Java 21 | [`SecondaryLoop.enter()`][awtLoop] waits for the caller and executes nested loop in the event dispatch thread. Other threads may also request `exit()`. Re-entering during execution with the same object returns `false`. | AWT states that the outer call will resume only after the inner loop. Direct calls to EXTK are predicated on GUI thread and Main Watch lock. |
| AppKit | [`runModal(for:)`][appkitRun] handles events and timer belonging to the modal loop. [`runModalSession(_:)`][appkitStep] can process the pending event and then return to the caller to insert another task. | EXTK [`dispatch()`](../../../libex2/extk/exmodal.cpp#L18-L69) takes message steps only. If you repeat this function, the timer and I/O waits will be lost. |

**Threading and waits** — Photon either processes events itself or waits on a condition variable, depending on [whether another thread can handle events][photonThread]. `Pt_EVENT_PROCESS_ALLOW` and `Pt_EVENT_PROCESS_PREVENT` explicitly select this behavior. In EXTK, only an experimental patch used [a condition variable](#352-structure-of-intrusive-list).

**Reentry** — WPF [rejects nested loop entry while `Dispatcher.DisableProcessing()` is in effect][wpfPush]. [GLib can restrict reentry by event source][glibSource]. For [nested I/O in EXTK](#210-compare-nested-io-and-timer-optimizations), test both reentry into the same callback and preservation of events the outer loop has yet to read.

**Object Life** — [`QDialog::exec()`][qtDialogImpl] uses local `QEventLoop` on the normal widget path, and the native path delegates to the platform. If the dialog is deleted, verify with `QPointer` and return a rejection. `ExDialog` verifies that the object is alive with [Weak lifetime token saved in session](../../../libex2/exux/exdialog.cpp#L53-L87). When calling `ExModalBlock()` directly, the caller must ensure the lifetime of the control object.

#### 2.5.1. The difference between ExModalUnblock's behavior and API description

At the time of the review, the public reference guided us to release the innermost control object only once. The header explained that “only the first call before the return is valid”, [PhotonUnblock’s rule]. At the time, the implementation was as follows:

```cpp
exassert(ctrl == mclist.front());
ctrl->flags |= Ex_Halt;
ctrl->result = result;
mclist.pop_front();
```

[`exassert`](../../../libex2/excu/exdebug.h#L51-L58) prints messages only and continues to execute. Thus, the exit mark and the result are written to the specified `ctrl`, but in the list, the first item is unqualified. Releasing the same `ctrl` twice or ending the outer wait first results in [Other entries may be missing](#253-exdialog-and-exmodalblock-combined). The header comment still lists return values `0` and `-1` and the name `PtModalUnblock()`, which disagree with the `void` signature.

#### 2.5.2. Testing acceptance of the outer dialog and duplicate responses to the inner dialog

At the time of the test, [`finish()`](../../../libex2/exux/exdialog.cpp#L322-L333) in `ExDialog` checked whether the dialog was active in its `ExWindow` and was the innermost synchronous session on that thread. It ignored attempts to accept or reject outer dialog A but recorded [cancellation on hide or destruction](../../../libex2/exux/exdialog.cpp#L168-L180) for processing during B’s cleanup. The current implementation checks the active session per window with [`isActive()`](../../../libex2/exux/exdialog.cpp#L219-L228) and sends synchronous responses using the [watch’s modal handle](../../../libex2/exux/exdialog.cpp#L106-L115).

We opened A and B in turn and responded in **A Approval → B Approval → B Rejection** order in one callback. GTK 3 responded with an idle callback and EXTK with a timer callback. Test code rejected A only if A waits for a response after B returns.

| Configuration | Immediately after approval | B returned the result. | The result that A returned |
| --- | --- | --- | --- |
| GTK 3.24.49 | Records A’s response. | Reject (`GTK_RESPONSE_REJECT`, −2) | Accept (`GTK_RESPONSE_ACCEPT`, −3) |
| EXTK, same `ExWindow` | EXTK ignores the request because A is inactive. | Accepted (`true`) | A separate rejection after B returns yields `false`. |
| EXTK, different `ExWindow` objects | EXTK ignores the request to accept A even if `isActive()` returns true for both A and B. | Accepted (`true`) | A separate rejection after B returns yields `false`. |
| EXTK, `A.setVisible(false)` instead of A approval | Hide A and record cancellations. | Approval (`true`) | `false` without further rejection. |

GTK 3 [assigns an ID to each response][gtkResponse] and disconnects the signal after the loop returns. In EXTK, [`isActive()`](../../../libex2/exux/exdialog.cpp#L219-L228) detects that the session has ended as soon as B is accepted, so a second response is ignored. Only `ExDialog` performs this check.

#### 2.5.3. ExDialog and ExModalBlock combined

[`appdemo2`](../../../appdemo2/src/appdemo2.cpp#L539) runs on the same [`ExMainLoop()`](../../../libex2/extk/exapp.cpp#L160-L164) as [`modalBlock()`](../../../libex2/extk/exmodal.cpp#L11-L16), so when two dialogs are waiting, the list is `[B, A, 메인]` from the inside. The diagnostic program does not open the main loop separately, so only two dialogs are on the waiting list.

In the mixed test, we opened inner loop R with `ExModalBlock(&raw)` in place of B. Inside R we called `A.accept()`, read the list length, first entry, and exit flag for R, then released R. This test deliberately violated the core requirement to release the innermost loop first.

![Immediately after approval of the outer A, the code at the time of the test is left with only A, and the intrusive list patch retains the running R.](img/12-01-nested-loop-order.svg)

[View original](img/12-01-nested-loop-order.svg)

**In both cases R received the result first and A returned acceptance.** The code under test also emitted two assertion messages. [`exInnermostLoop()`](../../../libex2/exux/exdialog.cpp#L89-L115) saw only session A, while [`mclist`](../../../libex2/extk/exmodal.cpp#L80-L155) contained both R and A. The first release wrote the result to A but removed R (`R.front=0`, `R.halt=0`). Releasing R then removed A. The list ended up empty, so checks of only the return value and final length would miss the mismatch.

The intrusive list patch leaves only Rs waiting for a response (`R.front=1`, `R.halt=0`). There were no affirmative messages, and the response rules for the previous test nested with `ExDialog`.

**The lifetime of the control object** — At the time of the test, `appdemo`’s configuration widget passed `ctrl` inside the widget and requested destruction when it was closed. Currently, [`WgtSetup::showModal()`](../../../appdemo/src/view/wgtsetup.cpp#L453-L473) makes `ctrl` local variable and widgets keep the response handle. The local object in the intrusive patch reads `ctrl->prev` even when it disappears after calling `collect()`. If the widget is [Collection Target](../../../libex2/extk/exwidget.cpp#L432-L434), you must either finish the cleanup before it is recovered or keep the control object from returning from the caller. This route was verified by the source. Mixed tests created a control object with the caller's local variable.

#### 2.5.4. Nested Loop Comparison Test Reproduction Method

Reproduction scripts were run with the following command in `extk-1.2/` on a Linux x86-64 host: We used the GTK 3 development package and `xvfb-run`, and the code that applied the reference code and the intrusive list patch was built from a separate temporary directory.

```sh
bash wip/main-watch/nested_loops.sh .
```

Test record is GCC 14.2.0, C++17, `-O0` standard. Both the reference code and the intrusive list patch passed the basic tests of `libextk` and `appdemo2` in fb0·X11. EXTK diagnostics use the `ExWindow` in memory, and the GTK 3 and X11 apps run on Xvfb. The diagnosis and [User list storage/cancellation test](#24-use-cases-by-modal-method) were performed three times per configuration to ensure that the results were the same and recorded only once. In this comparison, we haven’t tested Windows performance and the screen and touch of the actual board.

### 2.6. Call depth of ExModalBlock and ExModalUnblock

This section reviews **Make sure that the C++ call frame waiting for a response doesn't stack at every step** even if you open multiple dialogs. Just the input range for each open dialog, focus to restore, the results should be kept.

In the synchronous API under review, the statement after `void* r = ExModalBlock(&ctrl)` runs once a response arrives or the Main Watch stops. [`ExModalUnblock()`](../../../libex2/extk/exmodal.cpp#L132-L155) records the result and termination flag and removes one list entry. The caller can use `r` only after the current callback finishes and `ExModalBlock()` returns. **With ordinary C++17 function calls, this synchronous contract requires the caller’s local variables and return address to remain available.**

**Reviewed how to divide requests and completions.** [`open()`](../../../libex2/exux/exdialog.cpp#L230-L300) registers the session and returns immediately. However, when [Complete Functions](../../../libex2/exux/exdialog.cpp#L138-L166) closes another dialog directly, the completion call is overridden again. So we put the follow-up into the queue, and we also compared the way the main loop runs one after another.

**Why this approach fits** — Separating the request from completion lets the caller return without leaving a stack frame waiting for a response. Queuing follow-up work also keeps completion handlers from nesting. A synchronous return value requires the caller’s frame to stay on the stack. Where a synchronous result is necessary, use the revised nested loop described in [options for avoiding nested call frames](#27-handling-a-request-without-a-nested-call-frame).

The call depth test was closed in reverse order after opening the `ExMainLoop()` 1·8·32 steps at a time in fb0·X11 builds on Linux x86-64. Each step started with the I/O callback in `ExEvCnt`. The following table shows the **The maximum number of calls that are not returned at the same time** drawn from the 32-step record and the maximum length of the queue. The results were the same for both components.

| Path | `mclist` | I/O Callback | Completed callback |
| --- | ---: | ---: | ---: |
| `ExDialog::exec()` | 33 | 33 | Disabled |
| `open()` Complete function closes the following dialog directly | 1 | 1 | 32 |
| `open()` Complete function puts subsequent processing into queue | 1 | 1 | 1 |

A list length of 1 represents [the main loop’s own wait](../../../libex2/extk/exmodal.cpp#L11-L16). All paths completed once in reverse order. The tests did not measure stack usage in bytes, total memory, or elapsed time. Cancellation in the middle of the queue needs separate verification.

### 2.7. Handling a request without a nested call frame

To keep the synchronous return value, the caller's local variable and return point must be preserved somewhere. Depending on where it is stored, it works.

| Approach | Where the caller’s state is stored | Nested loop | Main Watch iteration suspended | API compatibility |
| --- | --- | --- | --- | --- |
| Currently nested loop | The same stack | Yes | Yes | Retained |
| Completion callback | Heap object owned by the callback | None | None | Call sites must change |

A Main Watch iteration is suspended when an I/O callback opens a dialog while traversing `evrepo` and another iteration starts before that traversal finishes. A completion callback handles the result after the I/O callback returns, avoiding [I/O data overwritten by a nested call](#210-compare-nested-io-and-timer-optimizations).

**The reason for the decision** — Where synchronous results are needed, the caller is left with the current nested loop reinforced, and where there is no need to wait, the call frame is left as a completion process. Both methods are currently implemented in C++17 build and [i.MX8 Cross build](../../../mkcore/config.mk) toolchains without new dependencies or platform-specific stack transitions.

The diagram compares the call stacks for the two approaches after the I/O callback `onReady()` opens the dialog and before the user responds. Read the frames from bottom to top in call order.

![Call frames retained by each design while the inner dialog is open](img/12-02-modal-call-frames.svg)

[View original](img/12-02-modal-call-frames.svg)

#### 2.7.1. Examples of each design

Both approaches give the same result for the [`appdemo2` exit confirmation](../../../appdemo2/src/view/wndmain.cpp#L607-L611). The nested loop shows the implementation at the time of the review. The callback example assumes the addition of `ask()`.

**The Nested Loop** — The pager is a sentence. [`exec()`](../../../libex2/exux/exdialog.cpp#L302-L320) re-runs the same iteration with [`ExModalBlock()`](../../../libex2/extk/exmodal.cpp#L157-L201), and returns when [`exUnblock()`](../../../libex2/exux/exdialog.cpp#L106-L115) on the confirmation button calls `ExModalUnblock()`.

```cpp
if (popup.askModal(res.s.quit, res.s.popup_quit_message, true)) {
    ExQuitMainLoop();
}
```

**Completion callback** — `ask()` sets the prompt, calls [`ExDialog::open()`](../../../libex2/exux/exdialog.cpp#L230-L249), and returns immediately. Pressing the confirmation button invokes the lambda via [`exDismiss()`](../../../libex2/exux/exdialog.cpp#L138-L166).

```cpp
popup.ask(res.s.quit, res.s.popup_quit_message, true, [](bool accepted) {
    if (accepted) {
        ExQuitMainLoop();
    }
});
```

### 2.8. Should the modal list allow removal from the middle?

In the same window, open the sibling dialog in order of A → B → C, and cancel only B with C active. The list below shows only dialogs, the innermost of which is the front. `libex2`'s [Queuing List](../../../libex2/extk/exmodal.cpp#L80-L155) only contains synchronous calls, and `libextk`'s [Session List](../../../libex2/exux/exdialog.cpp#L53-L87) contains `open()` and `exec()` together.

| Compare | B is cancelled. | Cost and Impact |
| --- | --- | --- |
| Immediately remove B alone from the synchronous wait list | Save B’s result separately and leave `[C, A]`. Mark B so that it is not removed again on return. | The [intrusive list](#35-intrusive-exmodalctrl-review) supports O(1) removal without a search or a stored iterator. The stack still unwinds in the order C → B → A. |
| Instantly delete only B from asynchronous sessions | There is no `ExModalCtrl`, so you can separate B and callback once. When C is closed, it passes the restoration target of B to restore the original focus of A. | The search for the session is O(deep) and O(1) if you delete it with the found iterator. Do not initialize the capture and pressing state of C. |

When tracking [pending responses](#253-exdialog-and-exmodalblock-combined), remove only B immediately. When tracking calls that have yet to return, remove each entry on return, [as Qt does][qtloop]. If only `Ex_Halt` is set on B, [the old `modalBlock()`](../../../libex2/extk/exmodal.cpp#L157-L201) skips automatic release on return. After C is released, B can head the list while C’s callback is still running. List length and call depth therefore differ. `ExDialog` separately decides whether to retain or ignore an outer response.

**Rationale** — Removing only B immediately leaves just the pending waits in the list. It finalizes B’s result while preserving C’s response and input state. B’s session and iterator can be released before C ends. Synchronous and asynchronous sessions follow the same rule.

### 2.9. Canceling an intermediate dialog and managing lifetimes

The baseline already passed the synchronous test. It accepted C, cancelled B, accepted A, and restored focus. In the asynchronous test, hiding B twice invoked the completion callback only once, but [`exDismiss()`](../../../libex2/exux/exdialog.cpp#L138-L166) reset pointer state for the entire window.

The test patch passes the restore target and weak life reference to the session just above B in the same window, omitting pointer initialization and immediate focus restoration. In the Linux host test, all the sync tests were passed in the **Maintained capture, click, and pointer entry status of C and restored original focus of A. Both items have been increased from 0/10 to 10/10 for each fb0 and X11 configuration** post-war record, and the `libex2` static library was the same byte. The new API is not in this test range.

| Additional Cases | Review results and remaining confirmations |
| --- | --- |
| Failure to open, immediate response, and repeated cancellation | If [`open()`](../../refdoc/en/api/ExDialog.md#open) fails, it does not invoke the completion callback. Acceptance during initial focus handling can complete the session before the call returns. Only the first termination request for each session takes effect. A session reopened by the callback is separate. |
| Parent destruction, multiple windows, and asynchronous hybrids | Only [The Parent destruction Test](../../../libex2/exux/tests/dialog.cpp#L84-L103) and sibling B cancel. Focus restores are limited to living objects in the same window. The synchronous waits inside the input session and its thread may be different. |
| Callback Exceptions: End of App | If you empty only the core list in the exception test, the active session remains in all combinations. An exception is required for the call and the path to organize the session together. You must also distinguish between individual cancellations and the entire shutdown of Main Watch. |

### 2.10. Compare nested I/O and timer optimizations

On Linux x86-64 with the default `epoll` backend, we ran 10 tests each for fb0 and X11. The test code and scripts compared three configurations — the baseline, preserving pending I/O alone, and preserving pending I/O with a corrected wait timeout.

| Example | Measurement results and analysis |
| --- | --- |
| Wait again in the first I/O callback | The baseline consumed 9 of 10 edge-triggered events. Retaining only undelivered events and coalescing events for the same registration consumed all 10, with 0 duplicate callbacks for level-triggered input. |
| Order and array allocation | Preserving pending events kept the order A → B → return for timers with the same deadline. With up to 32 registrations, 9 pending outer events, and 2 inner events per iteration over 64 iterations, the two fixes together required 1 array allocation of 108 bytes. For heavy input, also measure the cost of checking events against the outer results. |
| Wait timeout after presentation | With a 40 ms one-shot timer and a simulated presentation delay of 20 ms, the median deadline overrun was 20.24 ms with pending I/O preservation alone and 0.10 ms with the timeout correction as well. At a 60 ms delay, the medians were 60.22 ms and 20.31 ms, respectively. No correction can recover time already spent presenting the frame. |

**Why the approach passed** — Keeping only the events the outer call has yet to dispatch avoids dispatching the same level-triggered input twice. It preserves the order of timers with equal deadlines and requires just one array allocation. Adjusting the wait timeout reduces the delay that frame presentation adds to the next timer.

### 2.11. libextk's ExDialog API improvements

[The current `exec()`](../../../libex2/exux/exdialog.h#L62-L68) returns `false` for failure to open, user rejection, and cancellation. Keeping `bool` minimizes changes at call sites but makes these outcomes hard to distinguish. Asynchronous calls reduce nested waits. Removing `exec()` entirely would also change the synchronous demonstration and the order of editing and saving. See [dialog results and cancellation](#33-dialog-results-and-cancellation) for the proposed API.

---
## 3. Alternatives

### 3.1. Recommended Design

In **The dialog keeps the synchronous `exec()` as the base and reinforces the nested loop. Use asynchronous completion only where the caller should not wait for a response.** asynchronous completion, only prompting omits the completion function, and if only one action is required after approval, the command or member function is connected once. After several steps, follow-up actions are performed in succession on the next iteration of Main Watch.

The thread configuration that handles timer and I/O is covered in [the architecture implemented in note 11](11_Window_Message_Thread_Design.md#4-implemented-architecture), even while moving and scaling Windows. The reinforcement below applies to threads that run GUI loops.

**The following changes strengthen synchronous dialogs.** See [completion callback readability and possible improvements](#34-making-completion-callbacks-easier-to-read) for the rationale.

- **Synchronous calls are easier to follow than completion callbacks.** In the callback approach we tried, the code that follows a response moves into the callback. This makes the flow harder to read and departs from the synchronous convention of Win32 `DialogBox()`.
- **Shared state poses a greater risk than stack depth in nested loops.** To keep the synchronous API, protect the outer I/O result array from overwrites, extend `modalUnblock()` beyond the first entry, preserve the order of result retrieval, and ensure cleanup after exceptions. At the time of the review, releasing the same call twice [terminated the process abnormally](#354-intrusive-list-test-results).
- **The lifting treatment is fixed with [Intrusive list](#35-intrusive-exmodalctrl-review), which puts `prev`·`next` to `ExModalCtrl`.** Removes items from any location immediately with O(1), clears the list when exiting with an exception, and does not assign nodes. Putting `cond` allows other threads to wait for results without nesting Main Watch.
- **The dialog that the caller should not wait for uses [`openNotify()`](13_Async_Popup_Completion.md) completion notice or message completion instead of lambda.** dialog informs the owner window of completion and the existing processing unit receives the result. Same as Win32 Bitmodal Dialog.

### 3.2. Modalize without nesting

**Use this path only when a dialog’s caller must return without waiting for a response.** Synchronous calls still use `ExModalBlock()` and `ExModalUnblock()`. On the new path, `ExDialog` in `libextk` separates opening and completion without calling either function. The active session and window filter enforce modal input restrictions. This removes the nested wait but leaves the Windows move/resize loop intact, so the change is independent of the [thread design in note 11](11_Window_Message_Thread_Design.md#4-implemented-architecture).

1. **Startup** — The caller saves the value to be used after the response and the weak lifetime reference of the receiver in the session, calls `open()`, and then returns. An initial focus event can trigger a response. Register the session number and continuation before opening the dialog, and unregister them if the call fails.
2. **Response** — `accept()`·`reject()`·`cancel()` confirms the first result, separates the session and cleans up the input state and focus. The completion function only returns the result and request number in the subsequent work queue and does not open or close the dialog directly.
3. **Resume** — When the old callback returns, Main Watch pulls the task out of the queue. The result is only reflected once when the receiver is alive and the request number is correct. If you reentry during processing, only the new task is left in the queue, followed by an external handler. Results are owned by queues, and [`ExPostMessage()`](../../../libex2/extk/exmessage.h#L332-L335) and `ExEvCnt` are used only for notifications. At [Publishing failed](../../../libex2/extk/exmessage.cpp#L120-L172), you preserve the task and then re-send the notification to the next processing opportunity. When exiting, clean up the remaining tasks and receiver references.

The same principle can be applied to [Apps that only link to `libex2`](../../../appdemo/Makefile#L96-L107). The caller who opens the widget registers the input filter and the response processing target and returns immediately. In the close process, instead of calling `ExModalUnblock()`, the request number and result are copied to the queue, and the address of the widget or local variable is not passed. This transition requires page correction, so it is dealt with separately from the existing synchronous path.

### 3.3. Dialog results and cancellation

The **The middle cancellation allows both methods and removes B immediately.** synchronous call resolves the result except for B in [Intrusive list](#35-intrusive-exmodalctrl-review), and the call stack returns in C → B → A order. The asynchronous call passes the focus restore target of B to C to keep the input state of C.

| Suggestions API | Recommended Actions |
| --- | --- |
| `bool open(ExWidget* initialFocus, Completion completed)` | Maintain an existing base argument. The return value indicates only the start, and a successful start session calls the registered callback once after separation and focus. |
| `Completion` and `Result exec(ExWidget* initialFocus)` | `enum class Result`'s `Accepted`, `Rejected` and `Cancelled` are shared by `void(Result)` callback and `exec()`. The synchronous startup failure returns `NotOpened`. |
| `accept()` · `reject()` · `void cancel()` | [Active Dialog](../../../libex2/exux/tests/focus.cpp#L237-L251) is rejected. `cancel()` also cancels hidden sessions. Hiding and destruction also use the same cancellation path. |

The result of the session is confirmed by the first exit request. [The value to the core](../../../libex2/exux/exdialog.cpp#L106-L115) is the control object address at the time of approval, and `nullptr` at the other end. The iterator of the previous session will not be reused because the callback can reopen the dialog or destroy the receiver.

### 3.4. Making completion callbacks easier to read

#### 3.4.1. Why It's Difficult to Read

The following example adapts [`showUserList()`](../../../appdemo2/src/view/wndmain.cpp#L681-L701) to use a completion callback.

```cpp
// Completion style: the code after the dialog moves into the lambda.
void WndMain::showUserList()
{
    auto edited = std::make_shared<UserProfiles>(env.users);
    const ExWeakLifetime alive = lifetime();
    userList.ask(*edited, userEdit, [this, alive, edited](bool accepted) {
        if (!accepted || alive.expired()) {
            return;
        }
        env.users.swap(*edited);
        // ... save and status update
    });
}
```

- **The flow reverses.** `ask()` The next line is executed before the response, and the code is inside the lambda after the response. If it is chained like [User list → Edit](../../../appdemo2/src/view/wgtuserlistpopup.cpp#L188-L214), indentation is deep.
- The **The code increases.** local edit is moved to the heap and the code for the receiver's lifetime is repeated on each call.
- `DialogBox()` and `MessageBox()` in **It's different than Windows code.** Win32 are synchronous returns, so the `if (popup.askModal(...))` form is more natural for developers with Windows experience.
- If the completion function, like [Call Depth Test](#26-call-depth-of-exmodalblock-and-exmodalunblock), closes the following dialog directly, the completion call is overlapping again. To avoid this, leaving a subsequent work queue makes the structure more complex.

#### 3.4.2. Compare Improvements

| Approach | The shape of the caller | Readability | Relationship with Windows | Loop Nesting | Cost and Limitations |
| --- | --- | --- | --- | --- | --- |
| **A. Synchronous `exec()` retention and nested loop reinforcement** | `if (popup.askModal(...)) { ExQuitMainLoop(); }` | The Best | Same as `DialogBox()` | Yes | Apply the reinforcement items below to the core and `libextk`. |
| **B. Message method completed** | Processes results in message processing in windows after `open(..., POPUP_QUIT_ASK)` | Normal | Same as the nonmodal dialog custom that sends the user message to the owner | None | The resulting payload is small, so the compilation is owned by dialog. |
| C. Member function completion and lifetime connection | `open(this, &WndMain::onQuitAnswer)` | Normal | None | None | It is the same as [`ExTimer::init()`](../../../libex2/excu/extimer.h#L110-L143)'s receiver, messenger, and lifetime connection convention. Lambda capture is gone. |
| D. Dialog owns the compilation | Track results with `settings.draft()` | Auxiliary | None | Not applicable | You don't need a copy of `shared_ptr` to use with B·C. |
| **E. Completion Notice (`openNotify()`)** | Connect the listener once during screen initialization and process the result in `onPopupDone()` `switch` after `openNotify(id, request)` | Normal | The owner window is the same as the nonmodal dialog convention that receives notification of completion | None | Add a function to `libextk`. The notification is executed during the popup close, so the chain operation passes as a message like B. It's from [Article 13](13_Async_Popup_Completion.md). |

**The reason for the decision** — A maintains the same synchronization convention as Win32 `DialogBox()` without changing the caller. B·C·D can only be implemented with C++17 and the existing `WM_APP_*` message, receiver, and member function connection system. Since the post-response process runs on Main Watch, no nested loop is created. E adds one function to `libextk` without changing the signature of `libex2`, and both fb0 and X11 configurations have passed in [Tests](13_Async_Popup_Completion.md#8-completion-notification-tests).

#### 3.4.3. Run Flow

The diagram compares the two recommended ways to open and confirm the user list. In A, `showUserList()` pauses at step 2 while the inner loop processes events. After the response arrives, the next line of the same function saves the list. In B, `showUserList()` returns at step 2. The main loop picks up the completion message posted by the OK button on its next iteration and saves the list in `onDialogDone()`.

![Execution order of synchronous exec() and message completion](img/12-03-modal-sync-message.svg)

[View original](img/12-03-modal-sync-message.svg)

#### 3.4.4. Prefer synchronous calls and use asynchronous completion only when needed

The **The base is A.** `appdemo2`'s synchronous modal is up to two steps (user list → edit). In [Call Depth Test](#26-call-depth-of-exmodalblock-and-exmodalunblock), 32-step synchronous calls returned in reverse order in fb0·X11. Stack usage was not measured. The shared state that actually matters in the nested loop is reinforced in the following order.

1. **Dismiss** — Replace `modalUnblock()` with [Intrusive `ExModalCtrl`](#35-intrusive-exmodalctrl-review). The release of an item, regardless of its location, is omitted by O(1), and the release of an already missing item is ignored, reflecting only the first call as ensured by the API at the time. The signature does not change.
2. **Overlay I/O retention** — Apply [I/O retention](#210-compare-nested-io-and-timer-optimizations). Both re-calling of the level trigger and missing edge triggers were 0. `ppoll` and Windows handle arrays test separately.
3. **Results and recovery order** — Copy the result and then run `collect()`. Keeps `ExModalCtrl` as a widget member as well as [`appdemo` during the test](#253-exdialog-and-exmodalblock-combined).
4. **Cleanup after exceptions** — If a call exits with an exception, an RAII object in the intrusive list removes its pending entry from the core. The [exception test](#29-canceling-an-intermediate-dialog-and-managing-lifetimes) shows that clearing the core list alone leaves an `ExDialog` session active, so the session also needs cleanup.

Handling moves and resizes on Windows is a separate issue. The second thread in the [design recommended in note 11](11_Window_Message_Thread_Design.md#4-implemented-architecture) operates regardless of nesting. With a separate Window Thread, Main Watch runs on a different thread from the message loop. With a helper that handles waits alone, even the innermost loop dispatches wakeup messages. Both arrangements keep timers and I/O running during nested loops.

Collect the result with one listener per **The popup that the caller should not wait for a response will first review E.** screen and do not change `libex2`. After completion, if there is a chain operation that opens the next popup or closes another popup, the listener copies the result and publishes it as a message like B. Write B before `openNotify()`, or in a dialog that is not `ExDialog`.

#### 3.4.5. Example A. Keeping the caller unchanged and improving cleanup

Option A leaves the app’s call sites unchanged. The existing two levels of nesting in [`showUserList()`](../../../appdemo2/src/view/wndmain.cpp#L681-L701) and the [user editor](../../../appdemo2/src/view/wgtuserlistpopup.cpp#L188-L214) also stay in place.

```cpp
void WndMain::showUserList()
{
    UserProfiles edited = env.users;
    if (!userList.askModal(edited, userEdit)) {   // nested loop until the answer
        return;
    }
    env.users.swap(edited);                       // runs after the answer
    // ... save and status update
}
```

Reinforcement is from [`modalBlock()` and `modalUnblock()`](../../../libex2/extk/exmodal.cpp#L80-L155) to [Intrusive `ExModalCtrl`](#35-intrusive-exmodalctrl-review) of the core.

**Why the approach passed** — The intrusive list removes an outer or intermediate entry in O(1) time without disturbing the other entries. It ignores duplicate removal requests by checking whether the entry is still linked. An RAII object cleans up the list even if a callback throws, and no nodes need allocating. The [test results](#354-intrusive-list-test-results) cover outer-first removal, duplicate removal, intermediate removal, and exceptions. With this change, [`ExDialog::finish()`](../../../libex2/exux/exdialog.cpp#L322-L333) could pass requests from outer dialogs to the core.

#### 3.4.6. Example B. Reporting completion with a message

A guide that doesn't write **B only writes where there is no need to wait for a response.** results, a long-opened dialog like the file selector in the builder, where the caller needs to continue even before responding. When you collect the completion process into an existing message handler, you can read it in the same format as [`WM_APP_CAPTURE`](../../../appdemo2/src/view/wndmain.cpp#L554-L565). Below is a sketch of the proposal API, which is not currently available from the source.

```cpp
// Proposal sketch: WM_APP_DIALOG_DONE and open(..., id) do not exist yet.
void WndMain::askQuit()
{
    (void)popup.open(res.s.quit, res.s.popup_quit_message, true, POPUP_QUIT_ASK);
}

int32 WndMain::onDialogDone(const ExMsg& em)
{
    switch (em.wParam) {
        case POPUP_QUIT_ASK:
            if (em.lParam == DIALOG_ACCEPTED) {
                ExQuitMainLoop();
            }
            break;
        case POPUP_SETTINGS:
            applySettings(settings.draft());
            break;
    }
    return Ex_Continue;
}
```

- The dialog separates the session, cleans up the focus, and publishes the dialog number and result in [`ExPostMessage()`](../../../libex2/extk/exmessage.cpp#L209-L217) in the Owners window. Do not pass the life reference of the receiver to the destroyed window.
- The completion process is performed in FIFO order by Main Watch after the previous callback returns. Without a separate follow-up work queue, the [Depth Test](#26-call-depth-of-exmodalblock-and-exmodalunblock) achieves the same effect as the path that the follow-up process put into the queue.
- [Message Number](../../../appdemo2/src/message.h#L27-L36) adds to the app's existing `WM_APP_*` system. If the queue is full and fails to publish, you should leave the results in the dialog and try again.
- To write the same dialog together in a sync and message scheme, C's member function connection is optional. The resulting formats share the [Dialog results and cancellation](#33-dialog-results-and-cancellation)-proposed `Result`.

The user list → Edit chain in the form of a message proceeds in the following order. Each step runs on a different iteration of the main loop after the previous callback returns, so that the call frame is not stacked.

```text
Menu selection   showUserList()    return after userList.open(env.users, POPUP_USER_LIST)
Edit in list     editProfile()     return after userEdit.open(profile, POPUP_USER_EDIT)
Confirm edit     OK button         post WM_APP_DIALOG_DONE(POPUP_USER_EDIT)
Next iteration   onDialogDone()    userList.applyEdit(userEdit.draft())
Confirm list     OK button         post WM_APP_DIALOG_DONE(POPUP_USER_LIST)
Next iteration   onDialogDone()    save after env.users.swap(userList.draft())
```

#### 3.4.7. Examples C and D. Completion via a member function and ownership of the edited copy

Connect a named member function instead of lambda, and the compilation is owned by dialog. The completion time is the same as B, but the result processing is divided into dialog-specific functions, not message `switch`. The receiver life is registered together when connecting like [`ExTimer::init()`](../../../libex2/excu/extimer.h#L110-L143), so it is not checked separately by the caller. Below is a sketch of an API that is not currently in the source.

```cpp
// Proposal sketch: open(receiver, method) and draft() do not exist yet.
void WndMain::showSettings()
{
    (void)settings.open(env.ui, this, &WndMain::onSettingsDone);
}

void WndMain::onSettingsDone(ExDialog::Result result)
{
    if (result != ExDialog::Result::Accepted) {
        return;
    }
    const UiSettings previous = env.ui;
    env.ui = settings.draft();
    // ... save, restore previous on failure, and apply
}
```

C·D eliminates `shared_ptr` and life-check codes to reduce the incident code in the completed callback. However, the fact that the code is in another function after the response is the same as B, does not substitute for A in terms of readability.

#### 3.4.8. Selection Criteria by Processing Method

When the response and processing are separated, such as B·C, the connection method is selected according to the number of operations and the number of branches. [Confirm termination](../../../appdemo2/src/view/wndmain.cpp#L607-L611) executes only one action after approval. [Edit User List](../../../appdemo2/src/view/wndmain.cpp#L681-L701) applies editing results and handles storage failures and conflicts. If you put the same lambda in two places, the user list edit will mix the request life, cancellation, storage, and recovery code in one block. The selection criteria are **Whether the caller knows what the next action is, where the approvals and cancellations will be removed, and whether the answer is worth living.**.

| Method | Cases and limitations that fit well |
| --- | --- |
| The short lambda | If there is no capture and only one movement, you can read it right away. When nested calls, life checks, and storage branches are attached, it becomes difficult to find requests and responses separately. |
| Commands to be executed upon approval | Like [Handling existing `CMD_QUIT`](../../../appdemo2/src/view/wndmain.cpp#L566-L571), the behavior is appropriate if it is already defined by the command. Adding a completion message number for each dialog will remove the caller and the process. |
| Connect one member function per request | Follow [Receiver and member function notation of existing widget](../../../libex2/extk/exwidget.h#L330-L353). If you leave the result processing function just below the start function, you can find the next action by name. If you open it again and again, the previous connection should not accumulate. |
| Phase status and `switch` | If the retry/revert previous step rollback is broken according to various responses, the progress status is collected in one function. Once asked, the confirmation will only increase the status and divergence. |

**The reason for the decision** — You can use both [Currently C++17 build](../../../appdemo2/Makefile#L77) and the existing receiver/member function/command system, and you don’t need to manage the lifetime and resuming point of the interrupted operation. You can choose depending on the number of operations and the number of branches.

#### 3.4.9. Example of passing completion with a request queue

The **The app specifies the following actions where it opens the dialog:** common processing unit is responsible for session-specific request separation, receiver lifetime, queue delivery and redundancy prevention. Below is part of the C++17 exam code. `DialogRequest` and `Editor::edit()` are examples for review.

**Simple verification only links the approval action.** `askQuit()` returns whether to open successfully, and `quit()` is only called when approved.

```cpp
bool askQuit() {
    return request.confirm(popup, this, &ExampleWindow::quit);
}
```

In `appdemo2`, you can put [`WgtPopup`'s title, button, and early focus](../../../appdemo2/src/view/wgtpopup.cpp#L161-L180) inside the popup and connect it with the existing `CMD_QUIT` command upon approval. Show only instructions to omit the completion function. If you need a different action for rejection and cancellation, connect the processing function that receives the entire `Result`.

**The editor places the start and result functions side-by-side.** `Edit` stores the target row, scroll position and profile as values, so the caller does not directly manage the queue or widget lifetime.

```cpp
bool editProfile(std::size_t row, int offset) {
    return editor.edit(request, {row, offset, draft.at(row)},
                       this, &ExampleWindow::onProfileEdited);
}

void onProfileEdited(const Edit& edit) {
    draft.at(edit.row) = edit.value;
    restored = edit.offset;
    ++applied;
}
```

Example `restored` and `applied` are test variables that check the restore location and number of applications. Currently, [User Editor](../../../appdemo2/src/view/wgtuseredit.cpp#L461-L467) confirms the input combination and [Copy name and role after synchronous call returns](../../../appdemo2/src/view/wgtuseredit.cpp#L721-L732). If you change it to asynchronous, you should copy this value to the request just before approval. [List](../../../appdemo2/src/view/wgtuserlistpopup.cpp#L188-L214) reflects only approved edits in the draft and restores selection and scrolling with `refreshRows()`. List storage and failure recovery are handled separately in `WndMain`.

After the editor closes, suspend [deletion, re-editing, and saving](../../../appdemo2/src/view/wgtuserlistpopup.cpp#L237-L253) in the parent list until the result takes effect. Clear the pending state before invoking the result handler so it can start the next request. Cancellation also clears the pending state. Closing or reopening the list invalidates the previous request.

Reading test examples use existing `ExDialog::open()` and `Completion(bool)`. The fb0 and X11 configuration of the Linux host has been checked for both the reference source and the input retention patch. Checked startup failure, rejection, duplication approval, immediate approval in the first focus, preserving the result, preventing re-editing before delivery, re-opening the list, hiding and destroying the receiver. The test runs one queue directly, so it doesn't measure the message delivery or readability of the actual app itself.

#### 3.4.10. Asynchronous popup completion notice

[Compare Improvements](#342-compare-improvements)'s E is a `ExDialog::openNotify()` proposal that brings B·C's result processing to one listener per screen. For suggestions and examples applied to `openPopup()` in `appdemo2`, the test results are covered in [13. Handling asynchronous popup completion in one callback](13_Async_Popup_Completion.md).

### 3.5. Intrusive ExModalCtrl Review

`ExModalCtrl`, `cond`, `prev`, and `next` are used to review how to make the list link directly to the queue. Fixed this release issue in [Operational differences in ExModalUnblock](#251-the-difference-between-exmodalunblocks-behavior-and-api-description), and also confirmed that this structure could replace the nested call frame.

#### 3.5.1. Previous implementation of ExModalCtrl

From the initial commit `2ebb6c7` (2020-04) to just before `3942142` (2026-06), `libex/exapp.cpp`'s `ExModalCtrl` had the following fields: `PtModalUnblock()` remains in the API annotation, so it appears to follow the design of QNX Photon.

```cpp
struct ExModalCtrl {
    uint32          flags;
    void*           result;
    ExThreadCond*   cond;
    ExModalCtrl**   prev;
    ExModalCtrl*    next;
};
```

The three fields were not actually used. `ExModalBlock()`'s body was blocked by `#if 0 // tbd`, and the blocked code simply initialized the three fields into `NULL`. `ExModalUnblock()` only records the exit mark and wakes the main thread, not the list. At the time of the review, `libex2` removed this field and used `std::list<ExModalCtrl*>`. Currently, [ExModalCtrl](../../../libex2/extk/exmodal.h#L35-L52)'s `previous` points to the control object of the outer call.

#### 3.5.2. Structure of intrusive list

Intrusive list patches only change `exwatch.h` and `exwatch.cpp`. `ExModalBlock()` and `ExModalUnblock()` are the same.

- **`prev` and `next`** — `prev` holds the address (`ExModalCtrl**`) of the link that points to this entry. As in BSD `LIST_ENTRY`, removal takes O(1) time at any position. The entry is still linked when `prev != nullptr`. Copies start unlinked.
- **`cond`** — Set only when the thread, not the main thread, is waiting. Main Watch lock is recursion mutex and cannot be paired with condition variables, so leave separate mutex and condition variables for each waiter. `libex2` does not yet have a conditional variable class, so the prototype used `std::condition_variable`.
- **`ExModalCtrlList`** — A list with only the front pointer and number. It does not allocate nodes and provides `empty()`·`size()`·`front()`·`push_front()`·`unlink()`·`pop_front()`.

Disabling will be done immediately regardless of the location of the list. `modalUnblock()` ignores non-connected items, subtracts them from O(1), and records the result and exit marks. If the waiting side is a different thread, inform the condition variable of that thread, and if it is a main thread, wake up Main Watch. The code is in [Intrusive list patch](#353-intrusive-list-patch).

`modalBlock()` is divided into two paths according to the thread called.

- **Main thread** — Run the loop like it used to. When the local RAII object returns, it will remove the item, so it will not remain in the list even if you exit with the callback exception. When Main Watch stops, it wakes up the waiter of another thread with the `nullptr` result.
- **another thread.** — Threads that do not hold Main Watch lock insert an item, unlock the lock, and wait in the self-conditional variable. Main Watch is not nested and its thread's stack stores the calling frame. The prototype distinguishes the thread from the lock, but in practical applications it must be compared to the main thread ID.

If you release B with sibling dialog A → B → C open, the list and call stack will change as follows: The front is the inside. B is dropped immediately, and the call stack still returns in C → B → A order.

```text
Step                     List         Call stack
Open A, B, then C        [C, B, A]    C → B → A
End B while C runs       [C, A]       C → B → A   record B's result and completion flag
End C                    [A]          C returns → B sees the flag and returns immediately
End A                    []           A returns
```

When the worker thread asks the user for confirmation, only A’s `modalBlock()` frame remains on the main thread.

```text
Step                          List      Main thread          Worker thread
Worker waits on W             [W, A]    One loop for A       Wait on a condition variable
Dialog responds, end W        [A]       One loop for A       Get the signal and read the result
```

#### 3.5.3. Intrusive list patch

The complete intrusive list patch below was based on `534132c`. Before removing the temporary files we verified with `git apply --check` that the patch also applied cleanly to the working tree at the time. We left the repository sources unchanged. The header appears first here for readability.

**`extk-1.2/libex2/excu/exwatch.h`** — Add links and waiter pointers to the control object and define an intrusive list instead of `std::list`. Copy constructors and assignment operators don't copy links, so copies don't get stuck in the list.

```diff
diff --git a/libex2/excu/exwatch.h b/libex2/excu/exwatch.h
index 6334366..38cacb8 100644
--- a/libex2/excu/exwatch.h
+++ b/libex2/excu/exwatch.h
@@ -26,15 +26,67 @@
 
 class ExTimer;
 
-// ExModalCtrl - tbd
+// ExModalCtrl
 //
+// The caller owns the control. While ExModalBlock() runs, prev and next link
+// it into the watch list, and cond refers to the waiter of another thread.
+struct ExModalWaiter;
 struct ExModalCtrl {
     uint32          flags;
     void*           result;
-    ExModalCtrl() noexcept : flags(Ex_Continue), result(nullptr) {}
+    ExModalWaiter*  cond;   // set while a thread other than the watch thread waits
+    ExModalCtrl**   prev;   // address of the link to this control, or nullptr
+    ExModalCtrl*    next;
+    ExModalCtrl() noexcept
+        : flags(Ex_Continue), result(nullptr), cond(nullptr), prev(nullptr), next(nullptr) {}
+    ExModalCtrl(const ExModalCtrl& r) noexcept // a copy is never linked
+        : flags(r.flags), result(r.result), cond(nullptr), prev(nullptr), next(nullptr) {}
+    ExModalCtrl& operator=(const ExModalCtrl& r) noexcept {
+        flags = r.flags;
+        result = r.result;
+        return *this;
+    }
+    bool linked() const noexcept { return prev != nullptr; }
 };
 
-typedef std::list<ExModalCtrl*> ExModalCtrlList;
+// Intrusive list of blocked controls, innermost first.
+class ExModalCtrlList {
+    ExModalCtrl*    head;
+    size_t          count;
+public:
+    ExModalCtrlList() noexcept : head(nullptr), count(0U) {}
+    ExModalCtrlList(const ExModalCtrlList&) = delete;
+    ExModalCtrlList& operator=(const ExModalCtrlList&) = delete;
+    bool empty() const noexcept { return head == nullptr; }
+    size_t size() const noexcept { return count; }
+    ExModalCtrl* front() const noexcept { return head; }
+    void push_front(ExModalCtrl* const c) noexcept {
+        c->next = head;
+        if (head != nullptr) {
+            head->prev = &c->next;
+        }
+        head = c;
+        c->prev = &head;
+        count++;
+    }
+    void unlink(ExModalCtrl* const c) noexcept {
+        if (c->prev == nullptr) {
+            return;
+        }
+        *c->prev = c->next;
+        if (c->next != nullptr) {
+            c->next->prev = c->prev;
+        }
+        c->prev = nullptr;
+        c->next = nullptr;
+        count--;
+    }
+    void pop_front() noexcept {
+        if (head != nullptr) {
+            unlink(head);
+        }
+    }
+};
 
 // Watch thread hook proc
 //
@@ -202,6 +254,9 @@ public:
     void* dispatch(ExModalCtrl* const ctrl);
     void* modalBlock(ExModalCtrl* const ctrl);
     void modalUnblock(ExModalCtrl* const ctrl, void* result = nullptr);
+private:
+    void* waitModal(ExModalCtrl* const ctrl);
+    void releaseWaiters();
 public:
     bool ioAdd(uint32 (*f)(void*, const epoll_event*), void* d, const ExOsFd mux_fd, const uint32 events = EPOLLIN | EPOLLERR) { // lambda
         return iomuxmap.add(mux_fd, events, ExNotify(f, d));
```

**`extk-1.2/libex2/excu/exwatch.cpp`** — Add a wait path for other threads (`ExModalWaiter` and `waitModal()`), wake waiters when the Main Watch stops (`releaseWaiters()`), use an RAII object to remove entries even on exceptions, and allow immediate removal at any position.

```diff
diff --git a/libex2/excu/exwatch.cpp b/libex2/excu/exwatch.cpp
index b4f80cb..f54b44b 100644
--- a/libex2/excu/exwatch.cpp
+++ b/libex2/excu/exwatch.cpp
@@ -6,6 +6,8 @@
 #include "exwatch.h"
 #include "exwproc.h"
 #include "exapp.h"
+#include <condition_variable>
+#include <mutex>
 #ifdef __linux__
 #include <atomic>
 #include <time.h>
@@ -484,11 +486,63 @@ void* ExWatch::dispatch(ExModalCtrl* const ctrl) {
     return ctrl->result;
 }
 
+// A thread that does not run this watch waits here instead of nesting a loop.
+struct ExModalWaiter {
+    std::mutex              lock;
+    std::condition_variable done;
+    bool                    signaled = false;
+    void notify() {
+        // Notify under the lock: the waiter may destroy this object on return.
+        std::lock_guard<std::mutex> guard(lock);
+        signaled = true;
+        done.notify_one();
+    }
+};
+
+void* ExWatch::waitModal(ExModalCtrl* const ctrl) {
+    ExModalWaiter waiter;
+    (void)enter();
+    exassert(ctrl->flags == Ex_Continue && !ctrl->linked());
+    const bool halted = ExIsHalt(getHalt());
+    if (!halted) {
+        ctrl->cond = &waiter;
+        mclist.push_front(ctrl);
+    }
+    (void)leave();
+    if (!halted) {
+        std::unique_lock<std::mutex> guard(waiter.lock);
+        waiter.done.wait(guard, [&waiter] { return waiter.signaled; });
+    }
+    (void)enter();
+    mclist.unlink(ctrl);
+    ctrl->cond = nullptr;
+    void* const result = ctrl->result;
+    (void)leave();
+    return result;
+}
+
+void ExWatch::releaseWaiters() {
+    for (ExModalCtrl* c = mclist.front(); c != nullptr;) {
+        ExModalCtrl* const next = c->next;
+        if (c->cond != nullptr) {
+            modalUnblock(c, nullptr);
+        }
+        c = next;
+    }
+}
+
 void* ExWatch::modalBlock(ExModalCtrl* const ctrl) {
+    if (!mutex.isowner()) {
+        return waitModal(ctrl);
+    }
+    struct Unlink { // also on an exception from a callback
+        ExModalCtrlList& list;
+        ExModalCtrl* const ctrl;
+        ~Unlink() { list.unlink(ctrl); }
+    } unlink{mclist, ctrl};
     int64 waittick = 0L;
+    exassert(ctrl->flags == Ex_Continue && !ctrl->linked());
     mclist.push_front(ctrl);
-    exassert(mutex.isowner());
-    exassert(ctrl->flags == Ex_Continue);
     while (!ExIsHalt(ctrl->flags | getHalt())) {
         // seq-2 : dispatch event
         (void)dispatch(ctrl);
@@ -522,20 +576,29 @@ void* ExWatch::modalBlock(ExModalCtrl* const ctrl) {
         #endif
     }
     void* result = ctrl->result;
-    if (ctrl->flags == Ex_Continue) {
+    if (ctrl->linked()) { // the watch halted
         modalUnblock(ctrl, result);
     }
+    if (ExIsHalt(getHalt())) {
+        releaseWaiters();
+    }
     ExApp::collect(); // invalidate ctrl
     return result;
 }
 
 void ExWatch::modalUnblock(ExModalCtrl* const ctrl, void* result) {
-    exassert(ctrl == mclist.front());
     exassert(mutex.isowner());
+    if (!ctrl->linked()) {
+        return; // only the first call matters
+    }
+    mclist.unlink(ctrl); // O(1) at any depth
     ctrl->flags |= Ex_Halt;
     ctrl->result = result;
-    mclist.pop_front();
-    (void)wakeup();
+    if (ctrl->cond != nullptr) {
+        ctrl->cond->notify();
+    } else {
+        (void)wakeup();
+    }
 }
 
 static ExWatch exWatchDflt("exWatchDflt");
```

When you wake up or remove the waiter from the list, you should check the lock order and the lifetime of the waiter object together.

- `ExModalWaiter::notify()` announces the waiter's mutex. As the wait thread awakens and returns, it destroys the local variable, the waiter object, so you can touch the destroyed condition variable by notifying outside the lock.
- `waitModal()` returns `nullptr` immediately, not in the list if Main Watch has already stopped. There is no loop to call `releaseWaiters()` after it stops.
- The `linked()` test at the end of the `modalBlock()` replaces the traditional `flags == Ex_Continue` test. If the loop ends without an exit mark, it will release itself because Main Watch has stopped.
- `Unlink`'s destructor will also run on a normal return, but the item that has already been released will be empty by `prev` and will not do anything.

#### 3.5.4. Intrusive list test results

We ran the test program three times, scenario by scenario, in the core source copy of `534132c`, and the results were the same every time. The value is the list length immediately after the step.

| Scenario | pre-change code | Intrusive list |
| --- | --- | --- |
| Off the inside while running → Off the inside | 2 Responses to Message. When you release the outside, the inside item is missing when you release the inside. | 1, reduce to 0 and return to normal in B → A order. |
| Double-call the inner release | Abnormally terminated with `free(): invalid pointer` (3/3 times). | Ignore the second call and keep 1. |
| A → B → C during C release | 2 Responses to Message. When B is released, when C is released, B is skipped. | B immediately exits and becomes `[C, A]`, retaining the return order C → B → A. |
| Exception in B’s callback | Two entries remained after both A and B returned. | 0 entries remained. |
| The worker thread is waiting. | Unsupported. Unable to execute. | When the main thread was released W, the worker thread received the result. The `modalBlock()` frame of the main thread. |
| worker thread Pending Main Watch Stop | Failed to execute. | Both A and W returned to `nullptr` results. |

In a temporary copy of the patch, both fb0 and X11 configurations have passed the `libextk` basic test. Source compatibility checks have also been passed. At x86-64, `sizeof(ExModalCtrl)` is increased from 16 bytes to 40 bytes. Windows build has not been tested.

#### 3.5.5. Why choose Intrusive List?

**The reason for the decision** — The un-released item is removed immediately, regardless of its location, so the list always shows only unreleased queues. Deduplication is separated by connectivity (`prev`), the RAII object cleans up when exiting with an exception, and does not assign nodes to each call. With `cond`, the waits of other threads can be handled by the same list.

In [the initial experiment in note 10](10_ExListenerList_Intrusive_List_Review.md#75-reasons-for-canceling-the-initial-experiment), we reverted the intrusive list because traversing it for every event was costly. The same concern does not apply to `mclist`, which needs only insertion at the front and removal. The earlier [middle removal proposal](#28-should-the-modal-list-allow-removal-from-the-middle) for removing only B immediately during a synchronous wait required an O(depth) search and iterator lifetime tracking. The intrusive list eliminates both. B’s control object retains its result. When B returns, it checks whether it is still linked to avoid removing itself twice.

The following must be completed prior to application.

- **Compatibility** — `ExModalCtrlList` lacks the iterators and `back()` provided by `std::list`. The library and app use only `empty()`, `size()`, and `front()`. With the patch applied to a working copy, both `libextk` and `appdemo2` built without further changes and passed the basic tests.
- **Lifetime** — Destroying a registered `ExModalCtrl` before removing it leaves a dangling pointer in the list. Check the [order of collection and local cleanup](#253-exdialog-and-exmodalblock-combined) on the main thread. Keep the control object alive until the waiter on the other thread returns.
- **Deadlock** — If the main thread calls `join()` on a worker waiting for it, no loop remains to wake the worker. The test released the lock and joined the worker after the Main Watch stopped.
- **Untested Path** — Windows build, `fini()` called from another thread, and `ExDialog` session cleanup aborted with an exception was not tested.

#### 3.5.6. Can I replace the call frame?

**Calling from the main thread will not replace it.** `ExModalCtrl` keeps only the status of the result and exit indication, and does not store the caller's return address and local variable. The next line of `exec()` requires a nested loop because the frame must remain on the stack to run. The intrusive list only fixes the release order and cleanup problem, and does not eliminate the nesting itself.

While waiting with **You can replace it by calling it from another thread.** `cond`, the call frame is on the stack of that thread, and Main Watch continues to run in one fold. This is the case when the worker thread receives user confirmation while in progress.

To remove the frame from the main thread, you must place the frame elsewhere. If you put it in a subsequent function of the heap, it becomes a complete callback (B·C), and if it is placed in another thread, it becomes the `cond` path above. Same with [How to handle a nested call without frame](#27-handling-a-request-without-a-nested-call-frame).

**Recommendation** — Use `prev` and `next` to implement the removal step in item 1 of the [recommendation](#344-prefer-synchronous-calls-and-use-asynchronous-completion-only-when-needed). They also handle the core list cleanup after exceptions in item 4. Add `cond` when a worker thread needs user confirmation. That change also requires decisions about main thread identification, lifetime rules, and the condition variable class in `libex2`.

### 3.6. Remaining checks for modal loop changes

- You need to clean up the main thread in the intrusive list and check your Windows build.
- You must test the failure, window destruction, and reopening of the message method and have Korean and English API documentation.
- On native Windows, move and resize the window during a synchronous `exec()` call. Check that the [two-thread design](11_Window_Message_Thread_Design.md#4-implemented-architecture) in note 11 continues to process timers and I/O.
- You need to measure your stack usage step by step.

### 3.7. Implementation order and criteria for adoption

1. **Preserve input state first.** In `libextk`, first verify that canceling an intermediate dialog preserves focus and capture. Then introduce `Result` and `cancel()`, avoiding overloads that conflict with the `bool` callback. Update call sites, both language versions of the API reference, and the examples together. Keep synchronous `exec()` and improve nested loops with an [intrusive `ExModalCtrl` list](#35-intrusive-exmodalctrl-review) and [I/O retention](#210-compare-nested-io-and-timer-optimizations). Test asynchronous calls only where the caller can proceed without waiting, as with an About dialog whose result the app ignores. Combine chained completion handlers, immediate responses, cancellation of intermediate dialogs, and reopening. Check the call depth and how many times each result arrives.
2. **Verify the shared loop.** Test two changes separately. Preserve undelivered I/O events, then test recalculating the wait time after `flush()` and `collect()`. Check callback order and source compatibility for each change. Test exceptions, destruction of the parent, reopening, multiple windows, and a mix of synchronous and asynchronous calls. Check that each session ends and each resource is released exactly once. After adding the intrusive list, run the [mixed-call test](#253-exdialog-and-exmodalblock-combined) for paths that combine direct `ExModalBlock()` calls with `exec()`.

[Verification on real systems and acceptance criteria](11_Window_Message_Thread_Design.md#33-testing-on-target-systems-and-criteria-for-adoption) in note 11 lists the checks to run on Windows hardware and Linux boards. Whether to ship the proposed changes and new APIs remains undecided.

[qtloop]: https://github.com/qt/qtbase/blob/v6.8.3/src/corelib/kernel/qeventloop.cpp#L129-L189
[wpf]: https://github.com/dotnet/wpf/blob/v9.0.0/src/Microsoft.DotNet.Wpf/src/WindowsBase/System/Windows/Threading/Dispatcher.cs#L2101-L2149
[qnx]: https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_lib_ref/pt/ptmodalblock.html
[qtdialog]: https://doc.qt.io/qt-6/qdialog.html#exec
[photonUnblock]: https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_lib_ref/pt/ptmodalunblock.html
[photonDialog]: https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/window_mgmt.html#MODALDIALOGS
[photonThread]: https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/lengthy.html#ModalThreadOperations
[qtExit]: https://github.com/qt/qtbase/blob/v6.8.3/src/corelib/kernel/qeventloop.cpp#L252-L262
[qtDialogImpl]: https://github.com/qt/qtbase/blob/v6.8.3/src/widgets/dialogs/qdialog.cpp#L539-L589
[wpfShow]: https://github.com/dotnet/wpf/blob/v9.0.0/src/Microsoft.DotNet.Wpf/src/PresentationFramework/System/Windows/Window.cs#L5581-L5603
[wpfHide]: https://github.com/dotnet/wpf/blob/v9.0.0/src/Microsoft.DotNet.Wpf/src/PresentationFramework/System/Windows/Window.cs#L4429-L4461
[wpfContinue]: https://github.com/dotnet/wpf/blob/v9.0.0/src/Microsoft.DotNet.Wpf/src/WindowsBase/System/Windows/Threading/DispatcherFrame.cs#L22-L89
[wpfPush]: https://github.com/dotnet/wpf/blob/v9.0.0/src/Microsoft.DotNet.Wpf/src/WindowsBase/System/Windows/Threading/Dispatcher.cs#L313-L351
[fxApi]: https://openjfx.io/javadoc/21/javafx.graphics/javafx/application/Platform.html#exitNestedEventLoop(java.lang.Object,java.lang.Object)
[fxKey]: https://github.com/openjdk/jfx/blob/21%2B31/modules/javafx.graphics/src/main/java/com/sun/javafx/tk/quantum/QuantumToolkit.java#L629-L672
[fxLoop]: https://github.com/openjdk/jfx/blob/21%2B31/modules/javafx.graphics/src/main/java/com/sun/glass/ui/EventLoop.java#L98-L168
[gtkRun]: https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtkdialog.c#L1352-L1420
[gtkResponse]: https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtkdialog.c#L1240-L1275
[glibQuit]: https://github.com/GNOME/glib/blob/2.84.4/glib/gmain.c#L4514-L4550
[glibMain]: https://docs.gtk.org/glib/main-loop.html
[glibSource]: https://docs.gtk.org/glib/method.Source.set_can_recurse.html
[gtk4Migration]: https://docs.gtk.org/gtk4/migrating-3to4.html#stop-using-blocking-dialog-functions
[winDialog]: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-dialogboxparamw
[winEnd]: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-enddialog
[winQuit]: https://devblogs.microsoft.com/oldnewthing/20050401-00/?p=35993
[awtLoop]: https://docs.oracle.com/en/java/javase/21/docs/api/java.desktop/java/awt/SecondaryLoop.html
[appkitRun]: https://developer.apple.com/documentation/appkit/nsapplication/runmodal(for:)
[appkitStep]: https://developer.apple.com/documentation/appkit/nsapplication/runmodalsession(_:)
