# Thread design for window message handling

[한국어](../11_Window_Message_Thread_Design.md)

[Development notes](README.md) · [12. Nested loops and completion in modal dialogs](12_Sync_Popup_Nested_Loop_Design.md) · [ExWatch API](../../refdoc/en/api/ExWatch.md) · [ExThread API](../../refdoc/en/api/ExThread.md) · [Note 22 · Integrated design](22_Integrated_Design.md)

Design reviewed on 2026-12-24 · Implementation updated on 2026-12-27 · [Current design and test results](#4-implemented-architecture) · [Animation updates](#5-animation-updates) · [Execution diagram](#61-from-start-to-finish) · [Execution order and locking in the two demos](#6-execution-order-and-locking-in-the-two-demos)

> **Design history** · Sections 1–3 compare alternatives considered at `534132c` for separating Windows message processing from waiting. `exWatchDisp` now handles the GUI work that Main Watch handled at the time. `ExModalBlock()` and `ExModalUnblock()` refer to the test implementation. See the [ExWatch modal API](../../refdoc/en/api/ExWatch.md#beginmodal) for the current interface.

The test code, patches, and logs for sections 1–3 were removed with the temporary `wip/main-watch/` directory. The results below were recorded before removal.

---
## 1. Cause

In the Windows test, holding a window border still during a drag could delay Main Watch timers and I/O callbacks until the user released the border. Window messages continued to flow.

[Main Watch's Repeats](../../../libex2/extk/exmodal.cpp#L156-L191) will process message processing → timer call → screen output and resource recovery → I/O queue. [Message Processing](../../../libex2/extk/exmodal.cpp#L17-L68) in Windows handles up to 64 cases at a time. Check the native message first for every eighth, and if the native queue is empty, then process the internal message in turn. When `DispatchMessageW()` to [`DefWindowProcW()`](../../../libex2/extk/exwproc.cpp#L377-L386) enters [Move/size control loops](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-entersizemove), the main thread does not exit from the first step. Since it does not reach [`MsgWaitForMultipleObjectsEx()`](../../../libex2/excu/exwatch_w32.cpp#L126-L185), even if you reduce the latency or set up `evWake`, the next step will not be executed.

[Note 12](12_Sync_Popup_Nested_Loop_Design.md) covers the issues that arise when a modal dialog runs a nested Main Watch loop.

---
## 2. Proposed designs

### 2.1. Preliminary review and comparison criteria

`libex2` was reviewed on the premise of maintaining existing APIs and documented behavior. Comparison criteria are callback execution thread and order, polling costs when idle, and the range of corrections for existing apps. The experimental patch was applied only to the experimental copy.

### 2.2. Reproduction and input processing by environment

| Environment | Manipulation and observations | Check before passing it to a common treatment |
| --- | --- | --- |
| Windows | Under Wine 10.0, we sent `SC_SIZE` to a child window and held it for about 1.2 seconds. Across all five baseline runs, the 50 ms periodic task and I/O processing each ran 0 times during resizing. | Preserve creation, destruction, and capture release in the [window procedure](../../../libex2/extk/exwproc.cpp#L404-L530), the native width of `WPARAM`, and any `LRESULT` that must be returned immediately. Queuing every message would change synchronous responses. |
| Linux X11 | Move/size control is tracked by Openbox in a separate process. In the Xvfb and Openbox tests, five shifts and five resizings were changed before the button was released. | The same display event queue is read in one place. Check [Enter left in Xlib](../../../appdemo2/src/watch.cpp#L274-L303) before waiting and keep the input method and app filter in the processing order. The test did not measure the worst delay. |
| Linux fb0 | Only one full-screen window is used, so the design excludes the user from resizing it. | [Initial size notification at time of creation](../../../libex2/extk/exwindow.cpp#L410-L443) is maintained. The difference between the host test and the actual board's display and touch check. |

The capture loss and [Touch Input Loss](../../../appdemo2/src/watch.cpp#L313-L323) are canceled so that the button is not pressed. Wheel coordinates, movement, keyboard shortcuts, and confirmation strings convey the same meaning to the app, regardless of the platform. Interpretation of native values is left in platform-specific code, such as [Wheel Conversion in Windows](../../../appdemo2/src/view/wndmain.cpp#L370-L397) and [X11's Key Wheel Handling](../../../appdemo2/src/watch.cpp#L140-L174).

### 2.3. Windows operation step by step difference

| Situation | Reviewed processing and limitations |
| --- | --- |
| Right after you press the title bar | Prior to `WM_ENTERSIZEMOVE`, the drag determination interval cannot be treated as an auxiliary queue that is turned on after entry. Reviewed [Chromium's default processing delay][cap] and [winit's input processing change][ws]. To track the drag directly, double-click, title button, snap, and capture actions must be re-verified. |
| Hold the border and stop | Since there is no change of position, `WM_WINDOWPOSCHANGED` alone cannot process timer or I/O. If you run both loops in one thread, you need a notification that Windows can pass to the main thread at timer expiration or I/O readiness. |
| Continuous movement and size control | [Processing immediately after changing the position of GTK][gtkFast] complements screen updates while moving. Using this method should limit the amount of work to be done at once and prevent reentry of the same call. |
| System menu Move command, Esc or loss of capture | Track why each modal state began and the order in which states end, as in [GTK][gtkEnter]. Keep monitoring if the menu closes while the move continues. |
| File selector·Default dialog, extended user callback | You may not receive a move-to-size notification or the main thread does not receive a message. In this section, we divide the UI response and the demand to receive I/O regardless of the UI. |

[SDL’s update path][sdlit] invokes callbacks without fetching another OS message. [Godot][godot] avoids reentering an active iteration. For EXTK, we compared reentering the full event loop on notification with processing only ready work.

### 2.4. Wait strategies and measurements

The [2022 implementation][fix] and [2026 proposal][two] separated message processing from watch waits. At the time, `ExModalBlock()` was incomplete. After [merging the loops][one] and [sharing modal processing][nested], the implementation now [releases only the innermost dialog][lifo]. The record does not establish whether modal complexity was the reason for abandoning the thread split.

| Method | Advantages and Costs |
| --- | --- |
| Keep the main loop and use a helper thread only to wait during resizing | See [how Electron separates waiting and execution][elwait], [work on the main thread][el], and [Chromium’s nested-loop wakeups][wake]. The callback thread stays the same. Signal the main thread only when work is ready. |
| Keep the main loop and delegate waits to a helper thread | The [helper thread experiment](#211-waiting-on-a-helper-thread) handles timers and I/O through the same path in native and nested modal loops. There is no need to transfer handles when a move or resize begins or ends. Each event costs one cross-thread message. |
| Main Watch handles the event and a separate Window Thread owns the window and message loop | Main Watch's timer I/O runs independently of Windows's default processing. You need to distinguish between what the window procedure will answer immediately and what the app will do later, and manage the lifetime of the frame to be displayed. |
| Separate thread handles pipe reading | [Qt's continuous read][qpipe] allows you to continue receiving even if the UI is delayed. You need to set the buffer limit, stop and resume saturation, and take ownership until cancellation is complete. |

**The reason for the decision** â€” All of the table's methods have a stand-by subject outside the default procedure, so that the main thread can know the ready state even if it stays in the movement/size control loop. Wakes the main thread only at the ready time without periodically checking its state, and timer and I/O callbacks run on Main Watch as they do now.

- In the Independent Win32 test, the auxiliary standby was handled 24 times each 50 ms cycle for about 1.2 seconds in Wine 10.0. On the fifth record, polling was 0 times, and UI notifications were 25 to 27 times. We compared only the number of calls and did not measure the CPU usage. There is no reproduction script, and the C++17 console program linked to `user32` was run in Wine 10.0. There is no test yet that incorporates the method of delegating the wait to the core only during adjustment.

### 2.5. Window Thread Separation Test

In the **Main Watch continues to run even during non-client area movement and size control. However, we cannot guarantee the existing behavior by passing all window messages to Main Watch asynchronous.** test, the window procedure's call history was passed. Some of the input that was posted to the OS didn't come to the procedure, and the result that the caller had to receive immediately couldn't be returned to the copy.

[`DefWndProc(HWND, …)`](../../../libex2/extk/exwproc.cpp#L486-L530) registered with [Window Class](../../../libex2/extk/exwindow.cpp#L753-L770) is called [`DispatchMessageW()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-dispatchmessagew) **before being returned.**. The test confirmed the value 73 returned by this procedure on the outside call. Messages that require basic processing are passed to `DefWindowProcW()` in the procedure. If this function executes [Move/size control loops](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-entersizemove), the outer `GetMessageW()` loop can call the same procedure again in the inner loop, even if it does not pass to the next iteration. `WM_NCCREATE` and `WM_CREATE` came in before `CreateWindowExW()` returned. To observe these calls, you need to record them in **Entry of registered window procedures**.

The test program has Main Watch with `ExMsg`, `ExTimer`, IoMux, and nested `modalBlock()`, and a normal thread creates a top-level window and executes `GetMessageW()` → `TranslateMessage()` → `DispatchMessageW()`. I started resizing and moving from Window Thread to `WM_SYSCOMMAND`, respectively, and published Esc in Main Watch after about 800 ms. In the control, the same procedure stopped processing messages with `Sleep(800)`.

| Test Conditions | Work every time on Main Watch | Procedure entry record and Main Watch reception result |
| --- | --- | --- |
| 3 times resize | 25 ms timer 32times, I/O 1cases, Internal message 1cases | I got all 180. I read 55 of the 59 cases that came in during the resizing before it was over. |
| Move 3 times | 25 ms timer 32times, I/O 1cases, Internal message 1cases | All 162 were received. I read 43 of the 48 that came on the move before the end of the move. |
| Window Thread Stops 3 | 25 ms timer 31~32times, I/O 1times, Internal message 1time | I received 147. There were 0 incoming messages while stopping. |

- **Delivery order and point of view** — Each time you enter the procedure, you copy the message number, order number, and the required value and send it to [`ExPostMessage()`](../../../libex2/extk/exmessage.cpp#L209-L217). From 6 movements and size adjustments to creation to destruction, 342 sequences and types were matched. Of the 107 reports from `WM_ENTERSIZEMOVE` through `WM_EXITSIZEMOVE`, 98 were read by Main Watch before the end sign and 9 after. 107 also contains 6 exit messages. Just because you've received all of your entry records doesn't mean you're done with manipulation.
- **Response Time** — We posted `WM_APP + 51` about 100 ms after startup. Main Watch received it after 0–3 ms during a move or resize and after 700–702 ms in the stationary control run. These measurements used `GetTickCount64()`. In all nine runs, the request to exit the inner modal loop came at 250–252 ms. The caller returned before the window thread finished moving, resizing or waiting. The I/O source was an auto-reset event signaled once at startup by the window thread.
- **Message not coming to procedure** — F8 and Esc's `WM_KEYDOWN`, all six `PostMessageW()` movements and size adjustments, did not come to the procedure. The `WM_KEYUP` of the F8 has arrived six times. In the stop control, both `WM_KEYDOWN` and `WM_KEYUP` of the F8 came after the stop was cleared. This result is limited to the combined input from Wine. [`WM_QUIT`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-quit) has been checked 9 times on `GetMessageW()` and has not been on the procedure.
- **Process finished before return** â€” Initialized the minimum width of [`WM_GETMINMAXINFO`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-getminmaxinfo) to 9, which was queried twice. In the first query, Main Watch read the copied value 9 and scored 317 as a result of the test. The original page that the caller read was 9. In the second query, the [Update source like current code](../../../libex2/extk/exwproc.cpp#L129-L140) caller received 317. Win64's `WPARAM` value, `0x1234567887654321`, remained [`ExMsg::wParam`](../../../libex2/extk/exmessage.h#L234-L253) to `0x87654321`. The life of the data pointed to by the pointer and the width of the arguments must be checked by message.

9 executions were obtained using MinGW-w64, Wine 10.0, and Xvfb on Linux x86-64. `extk-1.2/` to `bash wip/main-watch/window_thread.sh .`. I turned on [`WaitForMultipleObjects()` quarter of the existing IoMux](../../../libex2/excu/exwatch_w32.cpp#L126-L185) and removed the native queue lookup from `dispatch()` of the temporary copy. We used the actual class registration code and `DefWndProc` for Win32, and we replaced widget callback and rendering with test code. We have also identified `WM_SIZE` and `WM_PAINT`, which are guided by `SetWindowPos()` and `UpdateWindow()`. Mouse manipulation, display, and lossless delivery in high-load situations on Windows are not included in the verification scope.

In the new Wine environment, we processed 32 timer, 1 I/O, and 1 internal message every time during 6 shifts and size adjustments. The total number of calls was changed to 324, and they all arrived in order. The number of procedure calls themselves is not a fixed value, so each execution contrasts that call with reception.

### 2.6. Message-by-message location and lock range

**The value that Windows must receive before returning is determined by Window Thread. The widget and app's subsequent processing is sent to Main Watch.** One message can contain both steps. Only [`exWatchDisp->enter()` and `leave()`](../../../libex2/excu/exwatch.h#L393-L394) protects the data that Window Thread shares with Main Watch when it needs to be directly read or changed. The table below shows the design when the thread was separated.

| Message | Instantly Processed in Window Thread | Protect with `enter()` and `leave()` | What to pass on to Main Watch |
| --- | --- | --- | --- |
| `WM_SIZE`·`WM_MOVE` | Copy the changed size, position and minimum. | There is no time to just send money. | [Canvas resize and layout](../../../libex2/extk/exwproc.cpp#L150-L180), run drawing again. |
| `WM_MOUSEMOVE`·button·wheel | Convert [Coordinates and wheel movement](../../../libex2/exux/exhost_w32.cpp#L112-L132) and call `SetCapture()`·`ReleaseCapture()` when needed. | There is no OS capture and coordinate conversion. | Send coordinates/buttons/visions in order. [Target widget and press status, repeat timer](../../../libex2/extk/exwproc.cpp#L181-L266) is managed by Main Watch. |
| `WM_CAPTURECHANGED`·`WM_CANCELMODE`·focus loss | Capture/focus records the changes and completes the necessary OS processing. | Remove the [Original `getPressed()`](../../../libex2/extk/exwproc.cpp#L511-L530) lookup. If the previous push is still in the queue, the state of the lock is old. | Put the remaining press in the same queue as the previous press and press [Cancel without a click](../../../libex2/extk/exwproc.cpp#L287-L318). |
| `WM_KEYDOWN`·`WM_KEYUP`·`WM_CHAR` | Copy the key and formula key status, characters, and repetition information. The basic handling of the system key is determined here. | No need for copy. | Handles [keyboard shortcut·Modular input·widget focus](../../../appdemo2/src/view/wndmain.cpp#L431-L513) and key iteration states. |
| `WM_IME_SETCONTEXT`·`WM_IME_COMPOSITION` | by [Modify the display flag and copy the string from the input method](../../../libex2/exux/extextinput.cpp#L436-L508). Once the definitive string has been processed, it prevents double input by default. | Read only the value when sharing the generation number or cursor position of the input target. | Passes the confirmation/combination string and cursor position. After a confirmation callback, check again to see if the input target is the same. |
| [`WM_NCHITTEST`](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-nchittest)·`WM_GETMINMAXINFO`·[`WM_SIZING`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-sizing) | Returns the value or renews the original structure. The basic border decision is left to the OS. | Copy only the custom area and variable limits when you share them. [Core Constant](../../../libex2/extk/exwproc.cpp#L16-L17) and [Fixed value of ExHost](../../../libex2/exux/exhost_w32.cpp#L144-L149) are not required. | If necessary, only the result of the decision or the confirmed size will be notified. We do not pass the original pointer. |
| `WM_NCLBUTTONDOWN`·[`WM_SYSCOMMAND`](https://learn.microsoft.com/en-us/windows/win32/menurc/wm-syscommand)·[`WM_WINDOWPOSCHANGED`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-windowposchanged) | Basic motion and movement and size control are left to `DefWindowProcW()`. If you skip the default handling of location changes, you may not get `WM_SIZE`·`WM_MOVE`. | **Unlock all locks before calling the default procedure.** | If necessary, inform `WM_ENTERSIZEMOVE`·`WM_EXITSIZEMOVE` and change results. |
| [`WM_PAINT`](https://learn.microsoft.com/en-us/windows/win32/gdi/wm-paint)·`WM_ERASEBKGND` | `BeginPaint()`·Complete frame output·Run `EndPaint()`. If you have deleted the background, respond immediately. | Obtains the reference and size of the finished frame. The life and content of the pixel is guaranteed even after the lock is unlocked until the output is complete. | Send the required update region. [First Frame Rendering](../../../appdemo2/src/lcdout.cpp#L119-L132) is in Main Watch. |
| [`WM_CLOSE`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-close) | If you need to confirm termination, post the request and return 0 to withhold the default destruction. When a notice of approval comes, the possession thread destroys it. | You don't have a unique request number in your thread. | Decide on [Close Approval or Rejection](../../../libex2/exux/exhost_w32.cpp#L133-L137). Do not apply previous approval to windows that are already closed or reopened. |
| `WM_NCCREATE`·`WM_CREATE`·`WM_DESTROY`·`WM_NCDESTROY` | Return creation success immediately and clean up the native connection when it is destroyed. | Maintaining the [Traditional public mapping](../../../libex2/extk/exwproc.cpp#L404-L439) protects only the `HWND` connection, release and generation changes. | Sending you the results of creation and destruction. The widget initialization and recovery are handled by Main Watch and passed separately by `WM_QUIT`. |
| [`WM_GETTEXT`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-gettext)·`WM_SETTEXT` | Immediately fill in the buffer and return value of the caller. | Window title is not owned by Window Thread. Copy content only when using a shared string. | If necessary, only the title change will be notified. |
| [`WM_COPYDATA`](https://learn.microsoft.com/en-us/windows/win32/dataxchg/wm-copydata) | Copy the data before returning and answer for acceptance. | No independent copies are sent. | Subsequent actions are passed only when acceptance means taking orders. If you ask for success, you cannot return success. |
| App-only `WM_APP + n` | The return value and ownership are only classified by the specified message. If there is a pointer, copy it when it is valid. | No need for self-ownership. Using shared objects only protects validation and lifetime. | The asynchronous command passes the value. The command waiting for the caller to process the result requires a separate response protocol. |

When adjusting the region or position in [`WM_NCCALCSIZE`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-nccalcsize) or [`WM_WINDOWPOSCHANGING`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-windowposchanging), update the source before returning it. Notifications after the change is over can only be copied and delivered with a value.

I have **If the lock is not resolved**. [`ExDialog`'s Session List](../../../libex2/exux/exdialog.cpp#L54-L88) is `thread_local`, so even if you get a lock in Window Thread, you won't be able to see the modal state of Main Watch. [Filters and handlers](../../../libex2/extk/exwproc.cpp#L449-L468) is in Main Watch. If the filter needs to change the `LRESULT` of the original call or cancel the default handling, first check to see if you can separate that judgment with Window Thread-only code.

[`ExPostMessage()`](../../../libex2/extk/exmessage.cpp#L209-L217) puts data into [The lock itself](../../../libex2/extk/exmessage.h#L280-L322) and wakes the Main Watch when needed. You don't need to get Main Watch lock for publishing. Window Thread runs an OS call or publication after `leave()` when you finish copying the shared value. In the opposite direction, if Main Watch calls [`setTitle()`](../../../libex2/extk/exwindow.cpp#L281-L316) with a lock, it can wait for `WM_SETTEXT` to be processed by [`SetWindowTextW()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowtextw). If you wait for the same lock again in that procedure, both sides stop.

### 2.7. Resize test according to lock range

In the same Wine environment, we kept the `SC_SIZE` for about 800 ms and compared the two methods three times each. I started the 25 ms timer in Main Watch first. Window Thread posted an entry notification, set up an I/O event, and then queryed for the minimum width with `WM_GETMINMAXINFO`. Esc was published by the test thread to end control in the control group.

- **If you copy only the shared value** — Locked only when reading the minimum width, then wrote 317 to the original. During the adjustment, timer was executed 32 to 33 times, and the entry notification was processed at 0 ms and I/O at 0 to 1 ms.
- **If you have locked the entire basic processing** — 317 returned for the same query while locked before or after `DefWindowProcW()`. The timer in control was 0. The entry notification is 803~807 ms, and I/O is 803*806 ms. [Recursion Lock](../../../libex2/excu/exthread.cpp#L123-L199) is an internal query and `leave()` has an external lock.

We ran `bash wip/main-watch/window_thread.sh . locks` six times from `extk-1.2/`. We measured elapsed time from the start of resizing with `GetTickCount64()`. A reading of 0 ms means both samples fell within one clock tick. This test compares the effects of lock scope. At the time, reading the owner from a plain `DWORD` before acquiring the kernel mutex could cause a data race. Today [ExMutex](../../../libex2/excu/exthread.h#L56-L77) uses a [native recursive mutex](../../../libex2/excu/exthread.cpp#L123-L199) for exclusion and a thread identifier and atomic variable to track ownership.

### 2.8. API compatibility range of libex2

- The thread separation test maintained the signature of `ExModalBlock()` and `ExModalUnblock()`, the resulting pointer, the order of `ExPostMessage()`, and the execution thread of `ExTimer` and I/O callback. Since then, modal global functions have been changed to [ExWatch Modal API](../../refdoc/en/api/ExWatch.md#beginmodal). `ExModalCtrl`'s decomposition reinforcement is covered in [Intrusive `ExModalCtrl` Review](12_Sync_Popup_Nested_Loop_Design.md#35-intrusive-exmodalctrl-review) in Article 12. When adding a new overload, make sure that the derived class does not conflict with an existing source that deduces the function address.
- Currently, [Linux](../../../libex2/excu/exwatch.cpp) and [Windows](../../../libex2/excu/exwatch_w32.cpp) both refuse duplicate registration and maintain existing callbacks. Use the `ioMod()` for replacement. If callback changes registration, the `Ex_Remove` returned from the previous call does not apply to the new registration. For more information, see the [Korean](../../refdoc/ko/api/ExWatch.md#ioadd) and [English](../../refdoc/en/api/ExWatch.md#ioadd) references.
- **Cross-platform tests** — One program checked three cases on both Windows and Linux. A single I/O callback consumed three signals, only messages addressed to live receivers were delivered, and a worker message ended the inner modal loop. We ran five trials on each of five configurations, using the default `epoll` on fb0 and X11, `ppoll` and `epoll2` on fb0, and Win64 under Wine. Each trial consumed all three signals together, delivered two valid messages, and returned from the nested loop.
- **Differences in `invoke(0)`** — In a separate test that called `invoke(0)` and sent a signal after 100 ms to check only the ready state without waiting, the fb0 and X11 configuration that used [Basic Linux `epoll`](../../../libex2/excu/exwatch.cpp#L256-L314) waited for 100 ms and consumed the signal, and `ppoll`, `epoll2`, and Wine Win64 returned immediately. At the time of the test, setting `timerfd` to 0 turned off the timer and waited for another input. If [Current implementation](../../../libex2/excu/exwatch.cpp#L121-L140) has zero or less latency, it passes 0 to `epoll_wait()` and returns immediately.

### 2.9. Notifications and I/O boundary conditions

| Situation | Effects and Responses When Mishandled |
| --- | --- |
| Enter only the internal message or change the next timer | If you wait for an external I/O, you miss a new task. [Post an internal message](../../../libex2/extk/exmessage.cpp#L209-L228), the earliest deadline changes, registration changes and terminations must also be notified to the waiter. If I/O is followed, the timer expiration time will be checked. |
| Post Failure·Duplicate Notice·Late Notification | [thread message][thread] can be lost in nested loop. Send notifications with a dedicated window and keep the actual work separate. If it fails to publish, return only the post mark to try again, and late notifications from previous operations filter out to the generation number. |
| Automatic reset, manual reset, and proprietary handle | Auto reset events do not re-query because they are already consumed the moment they succeed in waiting. The manual reset event is turned off on the waiting target until the completion process and resume confirmation are complete. The directory change notification requires that the next watchdog be requested again, and mutex leaves the owned thread waiting. |
| Unknown handle type, insufficient slots or wait failure | `ioAdd()` cannot infer the handle type. Transfer only handles that support a change of waiter. Include control and shutdown events in the [wait limit][wait] while preserving the existing registration capacity. If transfer is impossible or the wait returns `WAIT_FAILED`, return that registration to the original loop. This can delay notifications during resizing. |
| Callback replacement, removal and handle reuse | Distinguish the handle value, registration ID and callback version. An old callback returning `Ex_Remove` must leave a new registration intact. Discard old signals on handle reuse. As in [Qt][qthread], close handles only after the waiter has stopped using them. |
| Command queue saturation·Partial read·Reconnect | [Read Linux FD](../../../appdemo2/src/watch.cpp#L802-L835) and [Windows pipe finished](../../../appdemo2/src/watch.cpp#L999-L1027) are separate and [Line assembly and order](../../../appdemo2/src/watch.cpp#L702-L789) is shared. When the queue is full, stop production and send back when it is not posted. After processing the last command, resume reading and wait for [Canceled when done](../../../appdemo2/src/watch.cpp#L1061-L1080). |

[Current Windows registration code](../../../libex2/excu/exwatch_w32.cpp#L83-L124) wakes the waiting watch when it registers, modifies, and releases the handle. When you turn off, you can wait for the queue to finish using the previous handle list, allowing the handle to be closed after the `ioDel()` succeeds. At the time of the test, the main thread from [`dispatch()`](../../../libex2/extk/exmodal.cpp#L17-L68) to [`DefWindowProcW()`](../../../libex2/extk/exwproc.cpp#L377-L386) held Main Watch lock. In this state, waiting for an auxiliary thread to unregister may result in a deadlock.

### 2.10. Do not wait while moving or adjusting the size

This is the method we reviewed when we needed to keep windows and widgets in a thread. The main thread can only work when Windows sends notifications to a dedicated window.

1. **Maintains normal loops.** Windows uses existing message queues and Linux uses existing I/O queues. Allows processing to wait only from the inside and to deliver ready work. It also maintains the hook and execution of the [`ExWatch::process()`](../../../libex2/excu/exwatch.cpp#L684-L699) running separately.
2. Pass the handle and the next expiry time (absolute time) to the secondary thread, as in **When control starts, just wait.** `WM_ENTERSIZEMOVE` to [`appdemo2` pipe completion event](../../../appdemo2/src/watch.cpp). Wait for only one thread. The secondary thread waits for exit, change, and I/O to `WaitForMultipleObjects()`, and uses the closest timer due time limit. The internal message arrival or due date change is also known as a control event.
3. The **Only work prepared in the main.** secondary thread stores the prep results and publishes `PostMessageW()` to `WM_ExEvWake` in a dedicated window only when there are no unprocessed notifications. It does not depend on Main Watch lock or the synchronous `SendMessageW()`. The main thread will shorten the internal message, expiry timer, and prepared I/O, and check the lifetime and shutdown status again. Update the screen at a safe time, and re-enable only the finished input source to be monitored. Reentry on the same call leaves only the next processing request, and after clearing the notification mark, check again for new tasks.
4. **Distinguish termination from return.** Avoid reentering `dispatch()` or `modalBlock()` while handling a notification. When the modal ends, stop processing that invocation, copy the result and run `collect()` at a safe point in the original `modalBlock()`. On `WM_EXITSIZEMOVE`, recover any signals consumed by the helper and transfer waiting back to the main thread. Confirm removal before closing handles.

The following figure shows the scope of processing to share with Linux based on this.

![Input processing for Windows and Linux, Main Watch and the role of apps](img/11-01-shared-events.svg)

[View original](img/11-01-shared-events.svg)

The diagram shows how Main Watch and the waiting thread coordinate while the user moves or resizes a window.

![Main Watch and the waiting thread during a move or resize](img/11-02-main-watch.svg)

[View original](img/11-02-main-watch.svg)

### 2.11. Waiting on a helper thread

The previous experiment delegated waits only during a move or resize. This version delegated all waits for I/O handles and timer deadlines. Windows and callbacks stayed on the main thread. The helper posted a wakeup to a message-only window. Whichever loop retrieved the message on the main thread then ran the callbacks. On 2026-12-24, a C++17 example was implemented and compared with the existing design under Wine. The experiment left library and application sources unchanged.

- **Timers and I/O continued during moves and resizes.** During a resize lasting about 800 ms, the 25 ms timer ran 32 times and the 50 ms I/O callback ran 15–16 times. Neither ran during the same operation in the single-threaded wait experiment.
- **The window and callbacks stay on the same thread, avoiding thread-affinity issues in Window Thread.** During resizing, `DestroyWindow()` succeeded when called from a timer callback, and `SetWindowTextW()` took 65–303 µs.
- **Nested loops required three rules.** Exclude running callbacks from waits, publish the next deadline before dispatch and leave one wakeup pending if work remains. With these rules, no callback reentered and the longest timer interval was 26.1 ms.
- **Each event required one posted message.** Mean I/O latency ranged from 0.14 to 1.27 ms with the helper thread and from 0.04 to 0.52 ms with the existing design. The difference varied across runs. All measurements used Wine 10.0 and Xvfb. Native Windows remained untested in this experiment.

#### 2.11.1. How the helper thread waits

![In the main thread, onWake() in the nested loop with callback A executes the timer and I/O callback, and the secondary thread only takes the wait and wake postings.](img/11-03-aux-wait-handoff.svg)

[View original](img/11-03-aux-wait-handoff.svg)

| thread | Responsibilities | What Not to Do |
| --- | --- | --- |
| Main thread | Window creation, destruction, message dispatch, timer, I/O, widget callback, modal loop, screen update | Stand by Handle |
| Auxiliary thread | Wait for control events and I/O handles to the next timer due, ready state record, and publish wakes | Callback execution, Main Watch lock, `SendMessageW()` |

OS modal loops such as [Move/size control loops](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-entersizemove), `ExModalBlock()`, and `MessageBox()` on Windows all dispatch the posting message. So, if you only have a message-only window (hereinafter inbox) that receives the wake message, the reason why Main Watch stops during movement and size adjustment in the **Handle timer and I/O in the same path, no matter which loop the main thread enters.** current structure is outlined in [Chapter 1](#1-cause).

When comparing the three options, you should first check which thread owns the window and which thread executes the callback.

| Approach | Window Ownership | Run callback | Waiting thread | Handover of the beginning and end of operation | Thread Affinity |
| --- | --- | --- | --- | --- | --- |
| Current Structure | Main | Main | Main `MsgWaitForMultipleObjectsEx()` | None | No problem |
| [Don't delegate waiting](#210-do-not-wait-while-moving-or-adjusting-the-size) | Main | Main | Assist only during operation | Handing over handle and consumed signal from `WM_ENTERSIZEMOVE` and `WM_EXITSIZEMOVE` | No problem |
| [Window Thread](#32-windows-standby-and-common-event-handling) | Window Thread | Main | Main | None | Callback's `HWND` call is synchronized between threads |
| **Not this verse.** | Main | Main | Always adjudicating | None | No problem |

This is **Not limited to the operating range, always applied**, which is "not just delegating the wait" in front of it. As the waiting subject does not change, there is no need to pass over the handle and the auto-reset signal that has already been consumed at the beginning and end of the operation. In addition to moving and scaling, the same path works in the loop of the open `MessageBox()` or file selection dialog in the callback. Instead, you always pay for one message between threads for each event.

#### 2.11.2. Auxiliary thread waiting examples

The test program `aux_wait.cpp` compared the two methods to the same stimulus.

| Method | Wait | Run callback |
| --- | --- | --- |
| `handoff` | Auxiliary thread `WaitForMultipleObjects()` | `onWake()` in the main thread inbox |
| `single` | main thread `MsgWaitForMultipleObjectsEx()` (currently in the same form as `libex2`) | Main thread |

The input source and timer protect only the markings that are shared with the auxiliary thread with a small lock. `ready` has received a signal but has not yet been executed, and `busy` and `running` are running callback. The timer list covers only the main thread and only one of the closest deadlines is known to the secondary thread.

```cpp
struct Source {
    HANDLE handle;
    Callback callback;
    void* data;
    bool ready = false; // signaled, waiting for the main thread
    bool busy = false;  // callback running: keep it out of the wait set
};
```

The standby loop for the secondary thread only waits for the control event `ctrl` and the pending input source. Only leave a mark after the signal has arrived or expired, and only post a message when there is no unhandled wake-up. If the main thread changes or sets a new deadline for `ready` or `busy`, set `ctrl` to recreate the wait set.

```cpp
// Auxiliary thread, after WaitForMultipleObjects() returns.
{
    std::lock_guard<std::mutex> g(lock);
    if (signaled) signaled->ready = true;
    if (expired) timerDue = true;
    if ((signaled || expired || timerDue) && !wakePosted) {
        wakePosted = true;
        post = true;
    }
}
if (post && !PostMessageW(inbox, WM_APP_WAKE, 0, 0)) {
    // count the failure and allow the next event to post again
}
```

`onWake()` in the main thread is called from the window procedure in inbox. The same function is used in basic loops, in `DefWindowProcW()`'s travel and size control loops, and in nested loops.

```cpp
void onWake()
{
    std::vector<Source*> seen;
    {
        std::lock_guard<std::mutex> g(lock);
        wakePosted = false;
        timerDue = false;
        for (Source* s : sources) {
            if (s->ready) seen.push_back(s);
        }
    }
    runTimers();       // re-arms and publishes before each callback
    publishDeadline();
    for (Source* s : seen) {
        {
            std::lock_guard<std::mutex> g(lock);
            if (!s->ready) continue; // a nested loop already ran it
            s->ready = false;
            s->busy = true;
        }
        keepWake();
        runSource(s);  // clears busy and sets ctrl afterwards
    }
}
```

#### 2.11.3. Three rules for nested loops

Callback can open nested loops with `ExModalBlock()` or `MessageBox()` at any time. Within that loop, the wake message arrives and `onWake()` is called again, so it follows the following three rules:

1. **Exclude callbacks already in progress.** The `busy` flag excludes an input source from the helper thread’s wait set. The `running` flag excludes a timer from deadline calculations and dispatch. A nested loop cannot reenter the same callback. A level-triggered handle is reported again only after the callback finishes and clears the signal.
2. **Publish the next deadline before the callback.** `runTimers()` reschedules a periodic timer, calls `publishDeadline()` and then invokes the callback. Waiting until the callback returns would leave the helper thread unaware of the next deadline during a nested loop.
3. **Keep a wakeup pending while work remains.** Immediately before each callback, `keepWake()` posts a wakeup if another input source is ready or another timer has expired. Mark each source `busy` only just before dispatch so a nested loop can process the other ready sources first.

#### 2.11.4. Auxiliary thread standby test results

Each scenario uses a 25 ms cycle timer, an auto reset event that signals every 50 ms, and a manual reset event that is set once to 300 ms. The callback of the manual reset event works for 5 ms and then clears the signal.

| Scenario | Description |
| --- | --- |
| `drag` | Send `SC_SIZE` to the child window, stay in the resizing loop for about 800 ms and end with Esc. Call `DestroyWindow()` to 300 ms and `SetWindowTextW()` to 400 ms in the loop. |
| `nested` | 110 ms timer callback opens nested loop and 510 ms timers close. The 104 ms timer will signal another input source and work for 8 ms, leaving the input source ready at the time of entering the nested loop. |
| `source` | 110 ms timer signaled I/O callback opens the same nested loop. |

Build with MinGW-w64 GCC 14 (POSIX thread) on a Linux x86-64 host and run it in Wine 10.0 and Xvfb. Every time I run, I create a new Wine prefix, and I run each combination three times. Below is the maximum of 3 times.

| Sinario | Timer in operation | Operation I/O | I/O average delay | I/O maximum delay | timer max interval | Callback in secondary thread |
| --- | --- | --- | --- | --- | --- | --- |
| `handoff drag` | 32 | 15~16 | 0.25~0.50 ms | 1.4~1.5 ms | 25.8~26.4 ms | 0 |
| `single drag` | 0 | 0 | 0.22~0.52 ms | 1.7~3.2 ms | None¹ | 0 |
| `handoff nested` | 16 | 8 | 0.14~0.62 ms | 0.2~1.1 ms | 25.7~26.1 ms | 0 |
| `single nested` | 16 | 8 | 0.04~0.37 ms | 0.04~0.9 ms | 25.7~26.1 ms | 0 |
| `handoff source` | 16 | 8 | 0.15~1.27 ms | 0.2~2.2 ms | 25.7~26.1 ms | 0 |
| `single source` | 16 | 8 | 0.26~0.30 ms | 0.7~1.0 ms | 25.9~26.2 ms | 0 |

¹ In `single drag`, the operation began at startup. The first timer ran only after the operation ended. The zero timer count during the drag confirms the pause.

- **Moving and resizing** — Only `handoff` kept timers and I/O running at their usual rates during the operation. Both counts fell to zero in `single`, as in the [earlier measurements](#24-wait-strategies-and-measurements).
- **Window calls** — In `handoff drag`, `DestroyWindow()` succeeded during the operation and `SetWindowTextW()` took 65–303 µs. In `single drag`, both calls ran only after the operation ended.
- **Nested loops** — Neither `nested` nor `source` reentered a callback. The maximum timer interval was 26.1 ms. Sources ready at loop entry ran 8.3–9.2 ms after the signal, including 8 ms of deliberate work in the timer callback that signalled them. The range for `single` was 8.2–8.9 ms.
- **Cost** — `handoff` posted 85 wakeup messages during `drag` and 51–55 in the nested scenarios. No posts failed. Compared with `single` in the same run, mean I/O latency ranged from 0.23 ms lower to 0.98 ms higher. On Wine, differences below 1 ms were hard to distinguish from run-to-run variation.

Reproduction scripts were run with the following command in `extk-1.2/` on Linux x86-64. MinGW-w64(POSIX thread), 64-bit Wine, Xvfb

```bash
bash wip/main-watch/aux_wait.sh
```

**Why this approach worked in the experiment** — Delegating just the wait kept callbacks on the main thread. The callbacks could still call `setTitle()`, `showWindow()` and input method functions on the thread that created the window. The window procedure and callbacks needed no extra lock between them. Every message loop dispatched wakeups along the same path, including move, resize and nested modal loops.

#### 2.11.5. Proposed integration with libex2

The experiment proposed splitting the Windows work in [`IomuxMap::invoke()`](../../../libex2/excu/exwatch_w32.cpp#L187-L210) and [`runModal()`](../../../libex2/extk/exmodal.cpp#L156-L191) as follows. The Linux path would stay unchanged.

| At the time of the experiment | Proposed change |
| --- | --- |
| `invoke()` waits for handles and messages with `MsgWaitForMultipleObjectsEx()`. | The main thread waits for messages and the helper thread waits for handles. |
| Main Watch waits on `evWake`. | Include `evWake` in the helper thread’s wait set. [`ExPostMessage()`](../../../libex2/extk/exmessage.cpp#L209-L217) on another thread still only needs to signal `evWake`. |
| `modalBlock()` processes timers, refreshes the screen and waits for I/O. | Reuse the processing code in the inbox’s `onWake()`. Run timers, ready I/O, `flush()` and `collect()` in that order. |
| `timerset.invoke()` returns the next wait duration. | Convert the duration to an absolute deadline and notify the helper thread. Also notify it when a timer is added or changed. |
| `ioAdd()`, `ioMod()` and `ioDel()` update the handle array. | Signal `ctrl` after a change. After `Ex_Remove` or `ioDel()`, close the handle only when the helper thread confirms its removal from the wait set. |

- **Locking** — `dispatch()` calls `DispatchMessageW()` while holding the Main Watch lock. The inbox window procedure and the move/resize loop both run inside that call, so the main thread already holds the lock. In the test it kept the lock while calling the default procedure. The helper thread used only its own lock.
- **Handle count** — The helper thread reserved one slot for `ctrl`, leaving 63 for registrations. The existing `MsgWaitForMultipleObjectsEx()` path reserved one slot for messages and had the same limit.
- **Time** — [`ExGetTickCount()`](../../../libex2/excu/exwatch_w32.cpp#L21-L33) uses `QueryPerformanceCounter()` on Windows and returns microseconds. The Windows wait functions still round positive delays up to whole milliseconds. Clock resolution alone does not determine callback latency.
- **Internal messages** — The move/resize loop does not drain `exMsgList`. A design decision remains on whether `onWake()` should process those messages or defer them until the loop exits. The first option requires testing widget input during default window processing.

#### 2.11.6. Further checks for the helper thread experiment

- **Native Windows** — All measurements used Wine 10.0 and Xvfb. Verify wakeup delivery on Windows while moving or resizing a window, while holding the title bar and during menu and scrollbar modal loops.
- **OS modal loops** — The test did not cover `MessageBox()` or `GetOpenFileNameW()`. Both dispatch posted messages, so we expect behavior similar to the nested `GetMessageW()` loop in the example.
- **Long callbacks** — A long callback still delays other work on the main thread.
- **Latency** — Each event passes through an extra thread, which can increase mean latency. The results varied across Wine runs. Repeat the measurements on target hardware for applications with frequent I/O.

---
## 3. Alternatives

### 3.1. Recommended design at review

A single **Windows requires two threads.** main thread does not reach Main Watch's standby phase while `DefWindowProcW()` is running a movement/size adjustment loop ([Chapter 1](#1-cause)). To continue processing the timer and I/O in this interval, the message loop and the wait must be placed in different threads. In Linux, the window manager of X11 handles movement and size adjustment in a separate process, and fb0 has no scaling, so one thread is sufficient ([Section 2.2](#22-reproduction-and-input-processing-by-environment)) as it is now.

I’ve looked at two ways to divide things into two threads. Either configuration, the app callback runs on Main Watch, and there is no need to hand over the standby handle at the beginning and end of the movement and size control.

| Configuration | Main thread | The second thread | Checkpoint |
| --- | --- | --- | --- |
| **[Window Thread Separation](#32-windows-standby-and-common-event-handling)** (Priority Review) | Main Watch: timer·I/O·modal·widget callback | Windows creation and destruction, message loops, and instant response back to Windows | The `HWND` API called by callback is the synchronous transmission between threads. |
| [Delegate waits to a helper thread](#211-waiting-on-a-helper-thread) | Windows, message loops and all Main Watch callbacks | Wait for I/O handles and timer deadlines, then post a wakeup | One cross-thread message per event. |

If Windows Thread separation is reviewed first, and the thread affinity of the `HWND` API called by callback becomes an issue, it is determined against the configuration that only waits on the secondary thread. [Intermediate cancellation](12_Sync_Popup_Nested_Loop_Design.md#29-intermediate-cancellation-tests-and-life-problems) can be handled from `libextk` in any configuration.

### 3.2. Windows Standby and Common Event Handling

1. The main thread registered by **Main Watch continues to wait and execute.** [`ExInitProcess()`](../../../libex2/excu/exthread.cpp#L372-L421) handles internal messages and layouts with timer, I/O, modal, and widget. On Windows, IoMux waits for `evWake` and the registration handle with `WaitForMultipleObjects()`. The next timer is the upper limit of the waiting time. Do not change the waiting subject even if you are in movement/size control. Linux maintains the existing X11 and fb0 input paths and I/O queues.
2. **Windows Thread owns the window.** A regular thread creates `HWND` and pulls out the message to dispatch it. You don't need a star watch. Resize limits, nonclient region determinations, capture and input method handling end in this thread. The synchronous query is answered with the latest pre-received settings, and the required basic processing is performed only once. Only `enter()` and `leave()` are protected when you need to read the shared values. In this case, we proposed to unlock the shared value before calling `DefWindowProcW()`. In the final implementation, you can see how to protect widgets and window procedures together in [Section 6.2](#62-win32-message-handling-and-lock).
3. **Sends only the value the app will spend in order.** Coordinates, keys, fixed string, changed size, and the generation number of the window are copied and notified to Main Watch. Retransmitting the original to [Original `DefWndProc(ExMsg&)`](../../../libex2/extk/exwproc.cpp#L449-L483) can cause the filter or OS basic processing to be re-run, separating the widget delivery path. Since [Existing Queue](../../../libex2/extk/exmessage.h#L280-L296) is 256 units, we will store and retry pressing, pressing, canceling, and closing in order for [Publishing failed](../../../libex2/extk/exmessage.cpp#L120-L162). Restricts the number of times to be processed at once by combining the continuous movements of the same conditions, so that the timer and I/O are returned in turn.
4. When **Check marks and exits separately.** Main Watch publishes a frame that has finished drawing, Window Thread will be [Show in `WM_PAINT`](../../../appdemo2/src/lcdout.cpp#L119-L153). Keep the previous frame until the [Sizes change.](../../../appdemo2/src/lcdout.cpp#L177-L223) display is complete. The termination request is sent to the own thread, and when that thread receives [Destroy the Window](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-destroywindow) and then `WM_QUIT`, Main Watch will notify you of completion. Main Watch checks that there are no more events to pass and retrieves resources.

![Independent execution of Main Watch during movement and size adjustment and immediate response of window thread and event delivery](img/11-04-window-thread.svg)

[View original](img/11-04-window-thread.svg)

#### 3.2.1. In the window thread

**Keep Main Watch on the main thread and let one window thread create windows, process messages and destroy the windows.** This keeps Main Watch running during a Windows move or resize and preserves both the `libex2` APIs and callback thread assignments on Windows and Linux.

- **The app handles events in the same way.** Both environments send tasks to `ExPostMessage()`, determine when to run with `ExTimer`, and manage I/O with [`ioAdd()`·`ioMod()`·`ioDel()`](../../../libex2/excu/exwatch.h#L427-L438). [Wait for handle in Windows](../../../libex2/excu/exwatch_w32.cpp#L126-L185) and [Waiting for file descriptors on Linux](../../../libex2/excu/exwatch.cpp#L256-L314) are handled by IoMux in each environment. No need to add a separate window thread to Linux.
- **Maintain the same loop during operation.** Main Watch continues to manage timer dues and I/O, so you don't have to pass the watch handle or periodically check the ready state every time you grab or release the border. Reading the shared values in Wine’s [lock range comparison test](#27-resize-test-according-to-lock-range) and unlocking the lock would run 25 ms timer 32 to 33 times for about 800 ms, and not once if the lock was kept throughout the basic process.
- **Manage modal and widget states in one place.** Modal calls, response handling, and widget callback can be placed in Main Watch to maintain the existing synchronous call flow and [threaded dialog session](../../../libex2/exux/exdialog.cpp#L54-L88). Window Thread returns the results that Windows immediately demands and delivers only the values your app needs.

**The adoption condition is whether you can maintain the behavior of an existing API.** Current [Capture Loss Treatment](../../../libex2/extk/exwproc.cpp#L511-L524) and [`ExHost`'s separate window procedure](../../../libex2/exux/exhost_w32.cpp#L91-L159) access the widget status directly. [Queue Filter `PeekMessageW()`](../../../libex2/extk/exmessage.cpp#L184-L207) and [Exit Request `PostQuitMessage()`](../../../libex2/extk/exapp.cpp#L166-L180) also depend on running thread. You should test this path and any existing filters that cancel the OS default process or change the return value. Apps that have difficulty maintaining a sync response leave an existing single thread path.

### 3.3. Actual Environmental Verification and Adoption Standards

In **Determine whether to adopt in the real environment.** Windows, you can contrast when you post to the OS, enter procedure, receive Main Watch, and return value for synchronous, and check title bar pressing, border stop and continuous adjustment, menu switching, Esc, and pipe reconnection and termination. Separately from [Test of existing `SetWindowPos()`](../../../libex2/exux/tests/appdemo2/win32.cpp#L214-L220), the preparation time, UI callback time, and screen display time are measured. Linux checks the output and touch of the X11 drag and the actual fb0 board.

When Window Thread cannot process messages, new input and screen updates are delayed. Main Watch timers and I/O can also be delayed by a long-running callback or a synchronous request to Window Thread. At this point, testing covered Wine and a Linux host. We later adopted the design in section 4, which separates common I/O from GUI processing.

---
## 4. Implemented architecture

**Both demos use `ExApp::runGui()` to run two threads on Windows and Linux.** MainThread, the initial thread, handles common I/O as in a console app. The GUI thread creates the window, processes input and widget callbacks, draws the screen, and destroys the window. Running widgets and the window procedure on the same thread preserves the synchronous return value of `DefWindowProcW()` and avoids copying frames between threads.

![MainThread's common input and output, GUI Thread's event handling, two-way command and completion notification](img/11-05-main-gui.svg)

[View original](img/11-05-main-gui.svg)

### 4.1. Processing range by watch

| Item | MainThread | GUI Thread |
| --- | --- | --- |
| watch | `exWatchMain` | `exWatchDisp`, default `exWatchLast` during execution |
| Loop | [`ExWatch::process()`](../../../libex2/excu/exwatch.cpp) | [`ExMainLoop()`](../../../libex2/extk/exapp.cpp) → `guiloop()` → `runModal()` |
| Windows | `WaitForMultipleObjects()` | `MsgWaitForMultipleObjectsEx()`, message dispatch and `DefWindowProcW()` |
| Linux | Console·FIFO·socket and device I/O | X11 connection and buffer left event, fb0 output and pointer input |
| timer | Compute communication deadlines, reconnection, retry input, animation of two demos | Repeat buttons and keys, run commands and play inputs |
| Mode without GUI | `libec2`'s basic execution thread | does not create. |

Each watch has its own timer tree, wake event and inbox. The default inbox holds 64 posts. `ExWatch::Storage` accepts a power of two from 1 to 64. The active loop determines [which Windows wait function to use](../../../libex2/excu/exwatch_w32.cpp). On Linux, each watch waits with epoll or ppoll. Only one watch reads the X11 connection. [ExHost on X11](../../../libex2/exux/exhost_x11.cpp) registers the connection descriptor and `kickfd` with `exWatchDisp`. The latter prompts a check of the internal Xlib queue.

The [core watch](../../../libex2/excu/exwatch.h) handles posted work, timers, and I/O. The `libec2` build used with `<excu2.h>` defines `EX_CORE_ONLY` and omits modal state and window message dispatch. The `libex2` build used with `<extk2.h>` adds the [GUI loop](../../../libex2/extk/exmodal.cpp) to that core. On Windows, a watch supports up to 64 wait slots with modal loops disabled or 63 with them enabled. In both cases one slot belongs to `evWake`, the internal `ExEvCnt`. When supplying `ExWatch::Storage`, keep a separate store for each watch at a fixed address until `fini()` returns.

### 4.2. Start and end

1. The main thread registers the process once with `ExApp::init()` and prepares Main Watch with `exWatchMain->init(max, 0)`. The common I/O and timer specifies `exWatchMain`.
2. Call [`ExApp::runGui()`](../../refdoc/en/api/ExApp.md#rungui) with Main Watch lock unlocked before creating a window. The GUI thread locks its own watch and calls the entry function. Apps using [`ExHost::runGui()`](../../refdoc/en/api/ExHost.md#rungui) create a host as the default constructor in callback.
3. The GUI entry function creates a window and widget and executes `ExMainLoop()`. At the end of the loop, clean up the widget and display device in the same thread and return the exit code.
4. When the GUI entry function returns, Main Watch's `setHalt()` wakes up the queue. When Main Watch stops first, it calls `ExWatch` to `fini()` in the GUI thread to request a stop. The main thread unlocks the lock, waits for the GUI thread to finish, and then cleans up the common I/O and process.

In both thread configurations, `ExQuitMainLoop()` requests a stop directly to the `ExWatch` (`exWatchDisp`) in the GUI thread. The shutdown does not depend on the empty seat of the regular queue. The GUI cleanup also takes place when running callback or OS default processing is returned. The way we create windows first in one thread and call `ExMainLoop()` directly remains a compatible path. The initialization and end order for both demos can be checked in [Section 6.1](#61-from-start-to-finish).

### 4.3. Command order and queue saturation

In [Enter appdemo2's command](../../../appdemo2/src/watch.cpp), MainThread assembles read data by input source in rows. When you pass a group, it pauses the reading of the input. GUI Thread checks the margins of internal message queues and executes one line per cycle. This is to process the follow-up action following the click first and then execute the next command.

When the inbox is full, a timer on the sending watch retries the post. If posting a completion fails, the timer retries just the notification. MainThread resumes reading on completion. [`post()`](../../refdoc/en/api/ExWatch.md#post) stores pointers to the callback and data. The sender must keep the buffer intact until processing finishes. Ordering across the default 64-entry inbox and the 256-entry `ExMsgFifo` is unspecified.

**Each posting path has its own owner and storage rules.**

| Path | Stored values and order | Limits and resumption |
| --- | --- | --- |
| [`ExWatch::post()` and `postBatch()`](../../../libex2/excu/exwatch.cpp#L498-L610) | The destination watch stores pointers to the callback and data. A batch either fits in full or contributes no entries. | By default, `drainPosts()` handles up to 64 callbacks and checks for due timers every eight callbacks. Remaining work wakes the watch again. |
| [`ExPostMessage()`](../../../libex2/extk/exmessage.cpp#L79-L160) | The global `ExMsgFifo` copies the `ExMsg`. The `u64[2]` field holds 16 bytes, and pointer fields copy addresses only. A full queue reclaims expired receivers’ slots while preserving the order of surviving entries. | Publishers share one wakeup for `exWatchDisp` until the queue empties. After processing 64 messages, `dispatch()` signals the watch again. |
| [X11 input](../../../libex2/extk/exapp.cpp#L704-L735) | Both `onXeventSample()` in `appdemo` and [`WatchGui::on_x11()` in appdemo2](../../../appdemo2/src/watch.cpp#L98-L164) can translate one XIM text commit into several messages. | If the FIFO fills, the reader keeps the remaining translated messages and posts them before reading the next X event. |

When a nested message returns, the [window procedure](../../../libex2/extk/exwproc.cpp#L453-L476) checks the `ExWindow` lifetime before restoring the outer `exmsg`. Default processing uses any `wParam` value rewritten by a filter. If default processing destroys the window or changes its handle, the procedure skips subsequent handlers.

### 4.4. Test Results and Limitations

Before implementation, we connected two watches in a test program and ran each scenario five times in an MSVC debug build on Windows x64 and an X11 debug build on x86-64 Linux under WSL. Each watch ran a 20 ms timer. The stall test paused a message-only window procedure or an X11 property-change callback for about 500 ms. In the nesting test, the GUI thread called `runModal()` and Main Watch responded with `endModal()` about 500 ms later.

| Test Conditions | Windows MainThread / GUI Thread | Linux MainThread / GUI Thread | 64 tasks sent to GUI |
| --- | --- | --- | --- |
| Stop processing GUI event | 24~26 Times / 0 Times | 25~27 Times / 0 Times | It was done after the stop was cleared. |
| Run EXTK nested modals | 25~26 Times / 24~26 Times | 25th / 25th | Nested Loop. |

After implementation, [watch regression test](../../../appdemo/tests/watch_gui.cpp) confirmed Main Watch input and output, both exit sequences, queue saturation, nested modal response and restart, while maintaining GUI lock. [appdemo Command Test](../../../appdemo/tests/command_gui.cpp) checks for retrying when both queues are full, exiting while reading is pending, and processing input ends. [Windows App Trial](../../../libex2/exux/tests/appdemo2/win32.cpp) checks window ownership thread, resizing, re-connecting pipes, input history, capture and shutdown. `appdemo2`, built with Visual Studio 2026 and MSYS2 MINGW64 on Windows x64, passed the test. On Linux, we ran the X11 app on Xvfb and tested the memory canvas and simulated touch input in the fb0 configuration.

In Windows, the normal timer of `WatchGui` can be delayed even during a common input/output loop. The two demos show how to keep the screen updated in [Chapter 5](#5-animation-updates).

---
## 5. Animation updates

If you drag the titlebar of the `appdemo2` on Windows or hold the border, the seconds on the watch continue to change. When the robot is playing, the robot keeps moving. At this time, the Windows movement and size control loop receives a message, but [External Loops](../../../libex2/extk/exmodal.cpp#L168-L184) cannot execute the following GUI timer until `DispatchMessageW()` returns.

In `166fcba`, the previous two thread implementations, the watch lock was unlocked before dispatching the message and calling the default handling. In the meantime, the thread handling the timer has updated the screen itself by calling `hookTimer` to `flushMainWnd()`. Currently, [Window procedure](../../../libex2/extk/exwproc.cpp#L377-L386) calls `DefWindowProcW()` while retaining the `ExWatch` lock of the GUI thread. The [Resize handling of appdemo2](../../../appdemo2/src/lcdout.cpp) also replaces the canvas. Therefore, both demos calculate only the values to be displayed in MainThread and cover widgets and canvas in GUI Thread.

### 5.1. Recommended Structures

![GUI update that goes through Windows message and Linux watch notifications with calculations of the WndMain-owned timer](img/11-06-animation-dispatch.svg)

[View original](img/11-06-animation-dispatch.svg)

`appdemo` and `appdemo2` combine the names of the two classes that inherit `ExWatch` into roles. The common input and output is handled by `WatchApp` instance `gWatchApp`, while the window and widget are handled by `WatchGui` instance `gWatchGui`. In `libex2`, the pointers to the two watches are `exWatchMain` and `exWatchDisp`, respectively.

**distinguishes between the object that stores the timer and the watch that executes the expiration callback.** timer, start time, calculated values and notification status are managed by [appdemo WndMain](../../../appdemo/src/view/wndmain.h) and [appdemo2 WndMain](../../../appdemo2/src/view/wndmain.h). When you start a view, you pass `gWatchApp` as a reference, and the view passes the address of that watch to the first argument in [`ExTimer::init()`](../../refdoc/en/api/ExTimer.md#init). Each app uses an existing `ExTimer` and two watches.

| App | Call to start view | Resources and execution locations in the view |
| --- | --- | --- |
| [appdemo](../../../appdemo/src/appdemo.cpp) | `gWndMain->start(gWatchApp)` | [`WndMain::startFrames()`](../../../appdemo/src/view/wndmain.cpp), called at the end of `start()`, connects `toyTimer`, `fadeTimers`, `backBufUpdater`, `panelTimer` and the notification retry timer `frameRetry` to `&app`. |
| [appdemo2](../../../appdemo2/src/appdemo2.cpp) | `window.start(gWatchApp)` | [`WndMain::start()`](../../../appdemo2/src/view/wndmain.cpp) is registered as `displayTimer.init(&app, this, &WndMain::onDisplay)`. Schedule one timer back to the earliest of clocks, robots and pointers. |

In both apps, `this` points to the view, and `&app` points to Main Watch. The member functions that run on MainThread only deal with the calculation value and the transfer state of the view. The GUI Thread takes the value from the lock of the same watch and reflects it to the widget.

1. **Calculation** — MainThread’s timer callback calculates the value to read and display elapsed time or current time. Do not repeat the callback as long as the delayed frame count.
2. **Notice** â€” Limit each main window to one pending notification. If you have already sent a notification, only the latest value will be replaced. If the transfer fails, timer will try again.
3. **Mark** — GUI Thread copies the latest value and unlocks the lock. Change the widget property, mark the area of change with `damage()`, and then print it with `flush()`. The value that arrived during the drawing is reflected in the next update.
4. **Cleanup** â€” Turn off reservations by synchronizing with Main Watch when timer is running before destroying the view. Notifications that have already arrived will only be processed if they match the session being executed. On Linux, callbacks referenced by `post()` are placed on `gWatchGui` that stays longer than the view. Queue does not contain a widget address.

| Environment | Notification Paths | When to update the screen |
| --- | --- | --- |
| Windows | Send app-specific `WM_APP_FRAME` to target `HWND` with [`PostMessageW()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-postmessagew). | The window filter reflects the value and calls `flush()` directly. Windows dispatches this message even while moving or adjusting the size. |
| Linux X11·fb0 | [`ExWatch::post()`](../../refdoc/en/api/ExWatch.md#post) to `gWatchGui`. | Reflects the value in callback in `WatchGui` and draws it together in the existing output stage in `ExMainLoop()`. |

On Windows, [`ExPostMessage()`](../../../libex2/extk/exmessage.cpp#L209-L217) uses an EXTK internal queue. This queue and the receive queue of `ExWatch::post()` are not handled directly by the Windows internal loop. So both demos use the native message queue of the target window for animation notifications. Command input and completion notices maintain the order of [Section 4.3](#43-command-order-and-queue-saturation).

### 5.2. Display value by app

| Target | Calculated in MainThread | What's reflected in GUI thread |
| --- | --- | --- |
| [appdemo Characters](../../../appdemo/src/view/wndmain.cpp) | Compute the letter type, position change, size and opaqueness over elapsed time at an interval of 50 ms after the first 1 ms. | I only draw again if the text looks different. |
| [appdemo Menu](../../../appdemo/src/view/wgtmenu.cpp) | Increase background opaqueness for 660 ms at 33 ms interval. | The same popup is only reflected when it is still open. |
| [appdemo back buffer widget](../../../appdemo/src/view/wndmain.cpp) | Calculate the position of the button and the amount of movement in the background at 25 ms intervals after the first 1 ms. | The back buffer widget displays the new and changed area in the main window. |
| [appdemo Panel](../../../appdemo/src/view/wndmain.h) | When you turn on Panel Movement, you calculate the coordinates and the direction of progress at intervals of 25 ms from 100 ms. | Move the panel. Calculate the next move based on the location shown on the screen when you stop moving or change the layout. |
| [The appdemo2 clock](../../../appdemo2/src/view/wndmain.cpp) | Read local time every 1 second to create an `HH:MM:SS` string. | Displays only the title and the change area of the status bar. |
| [appdemo2 Robot](../../../appdemo2/src/view/wgtpages.cpp) | Calculates the progress step and rotation angle in 50 ms increments at the start time and speed of playback. | Screen-reflect the results of your work in the latest posture. The requested result will be discarded prior to pause and speed changes. |
| [The appdemo2 Pointer](../../../appdemo2/src/view/cursorfeedback.cpp) | Display for 650 ms after the last input, and then lower the opaque at about 33 ms interval for 350 ms after. | Set the position and display order, and hide when the effect is over. |

The input order is important to repeat the button and the [apptetris Block Drop](../../../apptetris/src/gameview.cpp) keeps the GUI timer. Applying multiple drops at the same time while the display is delayed may cause the user to lose the opportunity to move the next block.

### 5.3. Update test during mobile and size control

To select the delivery path, we ran a Visual Studio 2026 debug build with Cairo on a separate desktop on Windows x64. Each watch had a 20 ms timer. We used `SC_MOVE` and `SC_SIZE` to keep the Windows internal loop active for 500–516 ms, repeating each case five times. The figures count changes in window pixel values per run.

| How to request update | Moving | Resizing |
| --- | ---: | ---: |
| `WatchGui`'s regular timer | 0 views | 0 views |
| MainThread → `ExWatch::post()` | 0 views | 0 views |
| GUI Thread [`WM_TIMER`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-timer) | 15~16 sessions | 14~16 Times |
| MainThread → `PostMessageW()` → GUI Thread `flush()` | 24 times | 24 times |

In this test, the operation sent to `ExWatch::post()` was processed after the Windows internal loop was completed. The table compares the delivery path and the frame rate of the actual app depends on the widget configuration and drawing cost.

If you specify [appdemo2, Windows regression test](../../../libex2/exux/tests/appdemo2/win32.cpp) to `--move-size`, move and resize will begin. The test program uses [`GetGUIThreadInfo()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getguithreadinfo) to check if the GUI thread has entered each operation. In that state, check to see if the pixel in the second display area changes twice, and then finish the operation with Esc.

Go from the MSYS2 MINGW64 shell on Windows to `extk-1.2/`, exit the other `appdemo2` and run the following command. During the test, do not manipulate windows with mouse or keyboard.

```sh
make -C appdemo2 -f win32.mk test WIN32_TEST_ARGS=--move-size
```

The final app was confirmed on a separate desktop on Windows x64: Both demos are Cairo debug build.

| Target | Test Conditions | Result |
| --- | --- | --- |
| `appdemo2` | 3 times in Visual Studio 2026, 1 time in MSYS2 MINGW64, use `--move-size` | During each move and resizing, each seconds display has changed more than once. Then passed resizing, command pipe, input history, capture and exit tests. |
| `appdemo` | Run `SC_MOVE` 3 times with Visual Studio 2026 as a temporary test program | Each time, we compared it 22 times at approximately 55 ms intervals in a moving loop, and the back buffer widget changed its inspection area 22 times. This value does not show frame rate. |

This path works when Windows continues to process native messages. If the GUI callback itself takes a long time, or the thread waits for another task to complete, the display will also be delayed. The frame spacing when moving the actual mouse quickly and the screen and touch response of the fb0 board need to be checked separately.

---
## 6. Execution order and locking in the two demos

### 6.1. From start to finish

[appdemo](../../../appdemo/src/appdemo.cpp) and [appdemo2](../../../appdemo2/src/appdemo2.cpp) prepare the environment and public resources in MainThread and maintain them until the end of the GUI Thread. Window creation and destruction, widget callback, and screen output are handled by GUI Thread. The diagram below is to start and finish normally in the GUI mode of both demos.

![WatchApp runs two loops together after the environment and resources are ready, and WatchGui cleans the window and joins the process](img/11-07-watch-lifecycle.svg)

[View original](img/11-07-watch-lifecycle.svg)

1. Pass `ExApp::init()` to `&gWatchApp` at the program entry point. `WatchApp::runApp()` calls `init(16, 0)`, `initEnv()`, and `initRes()` in turn. `startup()` registers the input source and timer used by the platform and app. The schematic console, FIFO, socket and pipe are examples of input and output that can be handled in Main Watch. [appdemo's Windows I/O Registration Example](../../../appdemo/src/watch.cpp) is in `initIomux()`.
2. When [`ExApp::runGui()`](../../../libex2/extk/exapp.cpp#L134-L158) creates a GUI thread, MainThread processes the work published between `process()` and common input and output, timer and watch. There are no steps for MainThread to wait until the GUI is ready.
3. `WatchGui::runGui()` completes the initialization of the display device with `startup()` and creates `WndMain`. Connect the animation timer of the view to Main Watch with `start(gWatchApp)`, then display the first screen with `flush()` and enter `ExMainLoop()`.
4. When the GUI loop ends, Main Watch timer in the view stops first. [`GuiRun`](../../../libex2/extk/exapp.cpp#L101-L130) wakes Main Watch when the entry function returns after destroying the window and clearing the display and GUI input. MainThread unlocks the watch lock and waits for the end of the GUI thread in `gui.fini()`.
5. When `ExApp::runGui()` returns, `WatchApp` cleans up common input and output and timer with `cleanup()` and calls `finiRes()`. If the storage condition is satisfied, call `saveEnv()` and then `fini()` to clean up Main Watch. When you call `ExApp::fini()` at the entry point of the program, the exit process ends.

| Category | appdemo | appdemo2 |
| --- | --- | --- |
| Get ready for resources | If you don't read [Required font or image](../../../appdemo/src/res.cpp), it cleans up the resources you have and doesn't start the GUI. | If you can't find [Resource Paths](../../../appdemo2/src/res.cpp), initialize and run FreeType and your screen settings. |
| Save environment | Attempts to save only after preparing the GUI device. | When the actual display size is set, update the change criteria to `beginEnvSession()`. Saves when GUI execution is completed normally and returns an error if it fails to save. |

### 6.2. Win32 message handling and lock

**Retains the `ExWatch` lock of the GUI thread while pulling and processing messages, and unlocks while waiting for input and output and messages.** [`PeekMessageW()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-peekmessagew) can handle messages sent to windows by other threads while querying queues. The same lock condition is required for reentry window procedures and widget callback.

[ExPostMessage()](../../../libex2/extk/exmessage.cpp#L209-L217) copies a message into the global queue and signals `exWatchDisp`. Even when consecutive posts share one notification, [dispatch()](../../../libex2/extk/exmodal.cpp#L17-L68) processes up to 64 messages per turn and signals the watch again when it reaches that limit. On Windows, every eighth turn within the batch checks the native queue first.

| Run Range | Lock and Reentry Handling |
| --- | --- |
| [`ExMsgFifo::filterImpl()`](../../../libex2/extk/exmessage.cpp#L184-L207) | After checking the internal message, solve FIFO mutex first. Filter native queues while retaining the `ExWatch` lock of the GUI thread and republish out-of-range `WM_QUIT` with exit code. |
| [`ExPeekMessage()`](../../../libex2/extk/exmessage.cpp#L251-L266) and [`dispatch()`](../../../libex2/extk/exmodal.cpp#L17-L68) | Keep a watch lock owned by the caller, both in a single thread-compatible loop and in a GUI loop on both threads. Do not call `leave()` and `enter()` from before and after message lookup, conversion, dispatch and [Basic Processing](../../../libex2/extk/exwproc.cpp#L377-L386). |
| [`ExDialog::begin()`](../../../libex2/exux/exdialog.cpp#L247-L288) | After filtering the mouse message, recheck the dialog and window's life, connection, display status, session redundancy, and handle changes. If you hide or destroy a dialog in callback, it will not connect to a new session. |
| [watch's waiting period](../../../libex2/excu/exwatch_w32.cpp#L139-L160) | Main Watch waits for `WaitForMultipleObjects()` and GUI loops for `MsgWaitForMultipleObjectsEx()`. Each watch unlocks with `leave()` before it waits and reacquires with `enter()` after the wait. |

Another watch can lock the target watch to modify shared state whose lifetime is guaranteed. The GUI thread [starts and runs modal loops](../../../libex2/extk/exmodal.cpp#L74-L87). Other threads can [answer or cancel a modal](../../../libex2/extk/exmodal.cpp#L127-L154) using its handle. In both demos, the GUI thread locks Main Watch while copying animation values. If the main thread holds that lock and waits for the GUI watch lock, the threads can deadlock. Use [asynchronous notification](#51-recommended-structures) to avoid this lock order.

### 6.3. Regression Test

On Windows x64, we built Visual Studio 2026 and MSYS2 MINGW64 to run [Message Processing Test](../../../libex2/exux/tests/win32/message.cpp) and [Moving and Size Control Tests](../../../libex2/exux/tests/appdemo2/win32.cpp). Both build identified the lock ownership of the window procedure during message lookup in a single thread and two threads. If you hide the dialog, `open()` and `exec()` stop entering and the next `exec()` is completed. Even if you destroyed the dialog, there was no new session left, and the exit code for `WM_QUIT` was retained. You can run both tests together with the commands from MSYS2 to [Section 5.3](#53-update-test-during-mobile-and-size-control).

Visual Studio 2026 built a separate trial copy of the two demos, with an exception being raised while processing Win32 frame notifications. Both apps returned `EXIT_FAILURE`, and appdemo2 did not call `saveEnv()`.

In Xvfb on WSL Linux x86-64, we have seen the execution and termination of both demos, display device connection failure, missing resources, recording and playback of appdemo2. appdemo runs with Cairo and EXGL respectively. The fb0 configuration has been tested with memory canvas and mock touch input, and the screen and touch behavior of the actual board need to be checked separately.

[cap]: https://github.com/chromium/chromium/blob/dce51f26ee8dd25ce856e6ce12d04ab45de686f3/ui/views/win/hwnd_message_handler.cc#L4182-L4271
[ws]: https://github.com/rust-windowing/winit/pull/4136
[gtkFast]: https://github.com/GNOME/gtk/blob/4.20.0/gdk/win32/gdkevents-win32.c#L2941-L2952
[gtkEnter]: https://github.com/GNOME/gtk/blob/4.20.0/gdk/win32/gdkevents-win32.c#L2741-L2799
[sdlit]: https://github.com/libsdl-org/SDL/blob/4efb4a0d95e8187a77f2574d197e6843e483c5bf/src/main/SDL_main_callbacks.c#L121-L135
[godot]: https://github.com/godotengine/godot/blob/4.6-stable/platform/windows/display_server_windows.cpp#L5958-L5977
[fix]: https://github.com/execunix/extk/commit/edebf03ecaa108bd1aa8dd0927e4d10a199ad23a
[two]: https://github.com/execunix/extk/commit/43029985a1de09180ef989f51dd639fba3910470
[one]: https://github.com/execunix/extk/commit/362dc9d6025bed8800b12cf5951f9fa3829c05df
[nested]: https://github.com/execunix/extk/commit/39421420ba8affa2b26ddbd42bdef3b4f83ea538
[lifo]: https://github.com/execunix/extk/commit/adb20fcf5647d06d298a5286ea2ffc44d6db99b9
[elwait]: https://github.com/electron/electron/blob/v35.0.0/shell/common/node_bindings_win.cc#L32-L49
[el]: https://github.com/electron/electron/blob/v35.0.0/shell/common/node_bindings.cc#L867-L940
[wake]: https://github.com/chromium/chromium/blob/dce51f26ee8dd25ce856e6ce12d04ab45de686f3/base/message_loop/message_pump_win.cc#L116-L190
[qpipe]: https://github.com/qt/qtbase/blob/v6.8.3/src/corelib/io/qwindowspipereader.cpp#L341-L381
[thread]: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-postthreadmessagew
[wait]: https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-waitformultipleobjects
[qthread]: https://github.com/qt/qtbase/blob/v6.8.3/src/corelib/kernel/qwineventnotifier.cpp#L161-L249
