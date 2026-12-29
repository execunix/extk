# [libex2-02] ExCallback design compared with Photon callbacks and Qt signals and slots

[한국어](../libex2-02.md)

[All articles](README.md) · Article 10 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=10) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-01.html) · [Previous article](libex2-01.md) · [Next article](libex2-03.md)

## Overview

In `libex2`, pressing and releasing a button invokes the callback attached to its widget. This article explains how [`ExCallback`](../../../../libex2/excu/excallback.h) works and how to use it in widgets. Its design draws on **the QNX Photon widget library's callback model** and **Qt signals and slots**, adapting callback invocation to embedded systems.

Suppose you want a button to gain focus on press and trigger an action only if the user releases it over the same button. The listener must distinguish a press from activation. After comparing the design with Photon and Qt, we'll see how one listener handles both events.

**Key points**

- `ExCallback` binds a member function directly to a widget. Its return code determines whether the next callback runs.
- When a settings dialog filter consumes the Enter key, any new command it posts during that call is delivered separately.
- One listener registered for `Ex_CbActivate` receives press, release, and activation events. Check `info->type` to distinguish them.

**Contents**

1. [Design influences from Photon and Qt](#1-design-influences-from-photon-and-qt)
2. [Comparison at a glance](#2-comparison-at-a-glance)
3. [ExCallback structure](#3-excallback-structure)
4. [Controlling the callback chain with return codes](#4-controlling-the-callback-chain-with-return-codes)
5. [ExCbInfo](#5-excbinfo)
6. [Where to use callbacks](#6-where-to-use-callbacks)
7. [Invocation order and priority](#7-invocation-order-and-priority)
8. [Using callbacks](#8-using-callbacks)
9. [Pitfalls and limitations](#9-pitfalls-and-limitations)
10. [Summary](#10-summary)

## 1. Design influences from Photon and Qt

### Ideas from QNX Photon

Photon’s widget callback is in `int cb(PtWidget_t* widget, void* client_data, PtCallbackInfo_t* cbinfo)` form, and registers with **Widgets by callback type** like `PtAddCallback(widget, Pt_CB_ACTIVATE, cb, data)`. The return value of callback(`Pt_CONTINUE`, `Pt_END`, `Pt_HALT`) will continue to pass the event. The callback information structure contains the reasons (`reason`), the details (`reason_subtype`), the original event (`event`), and the data by callback (`cbdata`).

libex2 corresponds to:

- Type in the widget's listener list and register as `widget->addListener(f, data, Ex_CbActivate)`.
- Chain control with return code: `Ex_Continue`, `Ex_Break`, `Ex_Halt` etc
- callback information structure: `ExCbInfo{type, subtype, exmsg, data}`
- The name and meaning of the filters and handlers, modal loops (`ExWatch::runModal`), and widget flags (`Ex_Selectable`, `Ex_AutoHighlight`, `Ex_Ghost`, `Ex_Blocked`) that deal with the original event

### Ideas from Qt signals and slots

Qt makes **Connect the member function of the object as it is** like `connect(sender, &Sender::clicked, receiver, &Receiver::onClicked)`, and **The compiler checks the type** when connecting. Between threads, the slot can be executed on the receiving side of the thread with a QueuedConnection.

The libex2 is next.

- Member Function Connection: `widget->addListener(this, &MyWnd::onClick, Ex_CbActivate)`. You don't need to create a static function that takes and casts `void*` like Photon.
- Check compile time type: Check argument type with template constructor and `static_assert`.
- `widget->link(this, &MyWnd::onClick, Ex_CbActivate)` and `ExTimer::initBound()` also track the receiver’s lifetime.
- Sends a task to the GUI event loop, such as `ExPostMessage()` between threads.

### Features left out

libex2 connects functions with templates without the meta object compiler(moc) of Qt. `ExCallback` does not own a receiver. You can connect callbacks prepared by the caller directly to the list. Enrollment methods that pass functions and receivers assign nodes from the list, and require separate memory for life-tracking status and managed connections.

## 2. Comparison at a glance

| Item | QNX Photon | Qt Signal/Slot | libex2 ExCallback |
| --- | --- | --- | --- |
| Registration | `PtAddCallback(w, Pt_CB_xxx, f, data)` | `connect(s, &S::sig, r, &R::slot)` | `w->addListener(f, data, type)`, `w->link(obj, &C::m, type)` and so on |
| Callback targets | C function with `void*` data | Member functions, free functions, lambdas with or without captures, and function objects | Functions with data, member functions, noncapturing lambdas, and capturing lambdas that fit in fixed storage |
| Type Inspection | None (`void*` Cast) | Compile time (function pointer syntax) | Compile time (template, `static_assert`) |
| Additional Tools | None | Moc Required (`Q_OBJECT`) | No separate code generator |
| Chain Control | Return value `Pt_CONTINUE` / `Pt_END` / `Pt_HALT` | Slot return value does not stop the next slot call | Return value `Ex_Continue` / `Ex_Break` / `Ex_Remove` / `Ex_Halt` |
| Self-removal | Call `PtRemoveCallback` | Use `disconnect` or `Qt::SingleShotConnection` (Qt 6) | **Return `Ex_Remove`** |
| Call order | No explicit priority | Connection order | **Priority** from 0 to 255, lowest first. For ties, the most recently registered callback runs first. |
| Callback Information | `PtCallbackInfo_t` | The signal argument | `ExCbInfo` (+ Original message `ExMsg`) |
| thread is | Photon message/pulse | QueuedConnection Automatic Processing | Direct transfer to `ExPostMessage(msg, life)` |
| On destruction | Destroying the widget also destroys its callback list. | Automatic disconnection | `link()` and `initBound()` track the receiver’s lifetime. The caller must remove ordinary registrations. |
| Callback method | Function pointer + data | Connection Object | Stores the target and list connection information together in `ExCallback`. |

## 3. ExCallback structure

In [An example connecting two buttons to a function](#83-handling-multiple-widgets-with-one-listener), `plus` and `minus` each have a listener. Both listeners call `Counter::change()` and use the same `Counter` as a receiver. You can see which button you started with in the first argument `button` of the method. The receiver and the button are different.

### Callback types by signature

`Counter::change(ExWidget*, ExCbInfo*)` receives the button and the action details via `ExCallback`. GUI builds add [`ExDrawFunc` and `ExFlushFunc`](../../../../libex2/extk/excbfunc.h) for drawing a widget and presenting the updated region of a window. Both return `void`. See [Callback structures](libex2-01.md#callback-structures) for the three signatures.

See [ExPolyFunc](libec2-02.md#1-how-expolyfunc-stores-functions-and-captures) for how callbacks store free functions, member functions, and capturing lambdas. [Core callback types](libec2-02.md#4-core-callback-types) lists the signatures for I/O notifications and thread hooks.

## 4. Controlling the callback chain with return codes

[Window message handler](../../../../libex2/extk/exwproc.cpp) forwards the general message in the order of filters, defaults, and handlers. You can see the difference by returning `Ex_Continue` and `Ex_Break` corresponding to Photon's `Pt_CONTINUE` and `Pt_END` from the window filter.

| Filter's return value | Next processing of the same message | this filter in the following message |
| --- | --- | --- |
| `Ex_Continue` | Pass to the next filter. Once all the filters have passed, the default processing begins. | Re-call. |
| `Ex_Break` | Skip remaining filters, default handling, and handlers. | Re-call. |
| `Ex_Remove` | Pass to the next filter. | Registration is unlocked. |
| `Ex_End` | Stop forwarding with `Ex_Break`. | Registration is unlocked. |

When the button listener returns `Ex_Break`, the remaining calls to that listener list are aborted. [Button Pressing Processing](../../../../libex2/extk/exwproc.cpp) calls the listener and checks if the object is still valid. You can find out how to combine the return value and the range of processing in `Ex_Halt` in [callback return code](libec2-02.md#5-return-codes).

## 5. ExCbInfo

This is Photon's `PtCallbackInfo_t`.

```cpp
struct ExCbInfo {
    uint32  type;     // Callback type (Ex_CbActivate, etc.)    ← reason
    uint32  subtype;  // Subtype (for example, Ex_LayoutInit)
    ExMsg*  exmsg;    // Message (coordinates, key code, etc.)  ← event
    void*   data;     // Additional callback data               ← cbdata
};
```

A chain call syntax is also available to easily fill in temporary objects.

```cpp
ExCbInfo ci(0);
widget->invokeListener(Ex_CbActivate, &ci(Ex_CbActivate, 0, msg));   // Fill with operator()
cb(obj, ci.set(Ex_CbUser + 1));                                      // set() returns a pointer
```

[`set(type)` and `set(type, subtype)`](../../../../libex2/excu/excallback.h) only replaces the specified field. To delete the previous message and data, specify a third argument like `ci.set(type, 0U, nullptr)`.

When timer expires, `exmsg` is empty. In [An example of distinguishing two timers](#87-timers), look for the timer that has expired with `info->timer()`.

## 6. Where to use callbacks

| Location | Register / Remove | Call Terms |
| --- | --- | --- |
| The widget listener | `link(…)`/`unlink()` or `addListener(…)`/`removeListener(type, prio)` | When calling the listener list with the specified type |
| Window Filters | `addFilter(…, prio)` / `removeFilter(cb)` | Basic handling of generic window messages **I'm...** (for event filters in Qt) |
| Window Handler | `addHandler(…, prio)` / `removeHandler(cb)` | When the `ExWindow` and handle are valid without interrupting the filter and default handling |
| timer | `init()` or `initBound()` after `start()`/`stop()` | Run on expiry of the specified watch |
| I/O Notifications | `ExWatch::ioAdd(…, fd, events)` / `ioDel(fd)` | Linux fd event or Windows HANDLE signal |
| Watch hooks | `hookStartup`, `hookProcess`, `hookCleanup` | Watch thread startup, event loop, and shutdown |
| Independent list | `ExCallbackList::add` / `remove` / `invoke` | When the app directly `invoke()` (self event bus) |
| Independent list by type | `ExListenerList::add(…, type)` / `invoke(type, …)` | The app calls directly. Just like the widget listener |

[Callback list](../../../../libex2/excu/excallback.h) connects nodes to the pointer in `ExCallback`. Independent callback lists and window filters and handlers each use a bucket. The widget listener selects one of four buckets depending on the type and compares the whole type within it.

## 7. Invocation order and priority

Press `Setup` in [appdemo](appdemo-01.md) to open the configuration dialog and press Enter. Buttons that receive focus from the main window will not be executed. The filter in the configuration dialog handles the key input first.

![If the configuration filter receives the Enter key and publishes the command 12345 and returns Ex_Break, the main filter does not receive the same key. A successful post command is passed to the configuration handler through filter and default handling with a separate message.](img/libex2-02-01-enter-command.svg)

1. [`WgtSetup::init()`](../../../../appdemo/src/view/wgtsetup.cpp) registers the configuration filter as Priority 4. It is called before [Primary Priority 5](../../../../libex2/extk/exwindow.h) in [`WndMain::onFilter()`](../../../../appdemo/src/view/wndmain.cpp).
2. When the dialog is open, `WgtSetup::onFilter()` publishes `WM_COMMAND` as `PostMessage()` and returns `Ex_Break` if `WM_KEYDOWN` has `wParam` as `VK_RETURN` What ends here is the processing of the current key message.
3. The successful post command will later re-examine the filter. If the dialog is open and passes through the default processing, [`WgtSetup::onHandler()`](../../../../appdemo/src/view/wgtsetup.cpp) leaves the `wParam` value 12345 in the debug log.

You can check the order of calls of the same priority and the rules for changing registrations during the circuit in [Call order and priority](libec2-02.md#6-call-order-and-priority).

## 8. Using callbacks

When you manipulate the widget, the registered function passes the widget address and `ExCbInfo`. Even if you connect the same function to multiple widgets, you can distinguish which widget's behavior occurred with two arguments.

### 8.1 Four ways to connect a callback

You can register a member function, a static member function, a free function, or a lambda. The examples in [Four ways to bind callbacks](libec2-02.md#7-four-ways-to-bind-callbacks) run without a display.

### 8.2 Lambda expressions

To log the widget name and callback type for each stage of a button press, pass a noncapturing lambda to `addListener()` and specify `Ex_CbActivate`. This example passes `nullptr` because the first parameter requires no additional data.

```cpp
#include <extk2.h>
#include <cstdio>

void traceButton(ExWidget& button) {
    button.addListener([](void*, ExWidget* widget, ExCbInfo* info) -> uint32 {
        std::printf("%s %u\n", widget->getName(), static_cast<unsigned>(info->type));
        return Ex_Continue;
    }, nullptr, Ex_CbActivate);
}
```

The lambda above converts to a function pointer. To capture state, store the closure with `cb.bind<ExWidget, ExCbInfo>(fn)` and register it with `button.addListener(cb, Ex_CbActivate)`. Compare [noncapturing lambdas](libec2-02.md#noncapturing-lambdas) with [capturing by value and by reference](libec2-02.md#capturing-by-value-and-by-reference) in libec2-02.

### 8.3 Handling multiple widgets with one listener

![The pressed button receives a release callback. Activation requires the same target under the pointer and no cancellation flag.](img/libex2-02-02-activation.svg)

The listener moves focus to the button you press and changes the value only on activation. Call `bind()` once after initializing both buttons.

```cpp
#include <extk2.h>

struct Counter : ExWindow {
    ExWidget plus, minus;
    int value = 0;

    void bind() {
        plus.setFlags(Ex_Selectable);
        minus.setFlags(Ex_Selectable);
        plus.addListener(this, &Counter::change, Ex_CbActivate);
        minus.addListener(this, &Counter::change, Ex_CbActivate);
    }

    uint32 change(ExWidget* button, ExCbInfo* info) {
        if (info->type == Ex_CbButPress)
            giveFocus(button);
        if (info->type == Ex_CbActivate)
            value += button == &plus ? 1 : -1;
        return Ex_Continue;
    }
};
```

A listener registered for `Ex_CbActivate` receives press, move, release, and activation callbacks. Check `info->type` for the current action. On release, if `info->exmsg` is present, check `info->exmsg->flag` for `Ex_PtrCancelled`. The template only checks that the first parameter uses `ExWidget` or a derived type. If you use a derived type, register the listener only on widgets of that type.

**C++ buttons and XML events**

In `libextk`, the C++ [ExButton](../../../../libex2/exux/exbutton.h) derives from `ExLabel` and accepts the same `Ex_CbActivate` listeners. The XML `<Button>` tag creates an [ExXmlButton](../../../../libex2/exux/exbasic.cpp). Its `onInput()` maps `Ex_CbButPress`, `Ex_CbButRelease`, and `Ex_CbActivate` to [`ExEvent`](../../../../libex2/exux/excore.h) values `Press`, `Release`, and `Click`, respectively.

In [widgets.xml](../../../../extkbldr/ui/widgets.xml), `btnOk` specifies `onClick="okClicked"`. The [generated code](../../../../libex2/exux/excodegen.cpp) uses `on(ExEvent::Click, …)` to call `void okClicked(ExBasic& sender, int32 value)`. A click sets `value` to `0`. For `spnTemp`, `onChange` maps to `ExEvent::Change` and passes the new temperature. [ExBasic::on()](../../../../libex2/exux/exbasic.h) keeps one handler per event on each widget. Registering another handler for the same event replaces the previous one.

### 8.4 Intercepting keyboard input with a window filter

The filter receives the original message before the widget. Just as Qt's `eventFilter()` returns `true` to prevent the event, returning `Ex_Break` does not go to the widget.

```cpp
#include <extk2.h>

void blockEscape(ExWindow& window) {
    window.addFilter([](void*, ExWindow*, ExCbInfo* info) -> uint32 {
        if (info->exmsg->message == WM_KEYDOWN && info->exmsg->wParam == VK_ESCAPE)
            return Ex_Break;
        return Ex_Continue;
    }, nullptr);
}
```

### 8.5 One-shot callbacks with Ex_Remove

If the filter returns `Ex_Remove` when it receives the message it was waiting for, only its registration will be released. If you return `Ex_Break | Ex_Remove`, processing of the current message will also end here. You can see that [First batch filter](appdemo-03.md#2-layout-callbacks) only handles `WM_CREATE` once.

### 8.6 Receiver lifetime and disconnection

![Before the panel is destroyed, the count will be 1 with the button call and the listener will be turned off after the destruction to keep the 1 even if the call is called again.](img/libex2-02-03-link.svg)

Connect the `link()` to the panel that can disappear before the button. The example below shows if the buttons and panels are independent of each other. When you destroy a panel, you no longer call the listener for that panel.

```cpp
#include <extk2.h>
#include <cassert>

struct Panel : ExWidget {
    int count = 0;
    uint32 onButton(ExWidget*, ExCbInfo* ci) {
        if (ci->type == Ex_CbActivate) ++count;
        return Ex_Continue;
    }
};

int main() {
    ExWidget button;
    Panel panel;
    button.init(nullptr, "button");
    panel.init(nullptr, "panel");
    ExLink link = button.link(&panel, &Panel::onButton, Ex_CbActivate);
    button.invokeListener(Ex_CbActivate);
    assert(link.linked() && panel.count == 1);
    panel.destroy();
    button.invokeListener(Ex_CbActivate);
    assert(!link.linked() && panel.count == 1);
    button.destroy();
}
```

Copying `ExLink` indicates the same registration. If you call `unlink()` from one of the copies, only its registration is unlocked. If you drop the handle, the registration is retained. A receiver without `lifetime()` can register with `link(life.weak(), receiver, method, type)` with `ExLife` as a member. Disconnect and invalidation in the event loop you own.

The regular `addListener()`, `addFilter()`, and `addHandler()` functions do not track receiver lifetimes. Unregister the receiver before destroying it. Queuing a removal request leaves a delay before removal takes effect. See [removing filters and handlers separately](appdemo-03.md#6-modal-dialogs).

### 8.7 Timers

Separate timers for showing and hiding a widget can share a callback. The first argument, `widget`, refers to the same widget in both calls. Check [`info->timer()`](../../../../libex2/excu/excallback.h) to identify the timer that expired.

![show and hide pass the same widget and call Feedback::onEvent(). When the show expires, schedule a hide and end the loop when the hide expires.](img/libex2-02-04-timer-sender.svg)

The following example examines only the order of calls in Main Watch. Create a window, or actually show and hide widgets. `show` and `hide` only run once, respectively.

```cpp
#include <extk2.h>
#include <cstdio>

static ExWatch mainWatch("Main");

struct Feedback {
    ExWidget sender;
    ExTimer show, hide;
    int phase = 0;

    uint32 onEvent(ExWidget* widget, ExCbInfo* info)
    {
        if (widget == &sender && phase == 0 && info->timer() == &show) {
            std::puts("same widget: show");
            phase = 1;
            hide.start(10U);
        } else {
            phase = (widget == &sender && phase == 1 && info->timer() == &hide) ? 2 : -1;
            std::printf("same widget: %s\n", phase == 2 ? "hide" : "unexpected");
            mainWatch.setHalt();
        }
        return Ex_Continue;
    }

    bool run()
    {
        show.init(&mainWatch, this, &Feedback::onEvent, &sender);
        hide.init(&mainWatch, this, &Feedback::onEvent, &sender);
        show.start(10U);
        mainWatch.process();
        show.fini();
        hide.fini();
        return phase == 2;
    }
};

int main(int, char* argv[])
{
    if (!ExInitProcess(&mainWatch, argv[0])) return 1;
    bool ok = false;
    if (mainWatch.init(16U, 0U) && mainWatch.enter()) {
        ok = Feedback().run();
        mainWatch.leave();
    }
    mainWatch.fini();
    ExFiniProcess();
    return ok ? 0 : 1;
}
```

On Linux x86-64, save the code as `extk-1.2/feedback.cpp`. Build the [X11 library from part 01](libex2-01.md#1-headers-and-a-minimal-app) and run the commands in `extk-1.2/`. The timer and message examples use only `<extk2.h>` and `libex2` from the toolkit.

```sh
c++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    feedback.cpp -Lout/dbg -lex2_x11_x64 \
    -lX11 -pthread -Wl,-rpath,'$ORIGIN/out/dbg' -o feedback
./feedback
```

The program prints `same widget: show` followed by `same widget: hide`. Call `fini()` on both timers before releasing the receiver and the widget passed as the fourth argument to [`init()`](../../../../libex2/excu/extimer.h). Update the screen on the GUI thread. The [clock widget in part 01](libex2-01.md#8-scheduling-timers-with-extimer) uses `initBound()` to tie the timer to the widget’s lifetime.

### 8.8 I/O notifications and watch hooks

Callbacks registered with `ioAdd()` are called when the target is ready to be monitored. `hookStartup` and `hookCleanup` call before and after the watch thread starts the loop. In [I/O Registration](libec2-03.md#6-registering-an-io-source) and [The start and end hook of the watch test](appdemo-02.md#21-startup-and-shutdown-hooks-in-the-watch-test), you can check the order of each call.

### 8.9 Passing work between threads

After the worker thread is [Post a message](libex2-01.md#10-messages-with-exmsg-and-exemitmessage), the receiver may disappear before the GUI thread is ejected. The following example puts two commands into the local [`ExMsgFifo`](../../../../libex2/extk/exmessage.h) with different lifetime tokens so that they are not affected at the time of execution for both threads, and ends only the first lifetime.

| When | First column | Second column |
| --- | --- | --- |
| Both were successful. | Command 1, token `a` valid | Command 2, token `b` valid |
| After the `first.invalidate()` | Command 1, Token `a` expires | Command 2, token `b` valid |
| First `getMessage(msg)` | Skips an expired item. | Remove command 2. |

```cpp
#include <extk2.h>
#include <cstdio>

static bool checkMessages()
{
    ExMsgFifo queue;
    ExLife first, second;
    const ExWeakLife a = first.weak();
    const ExWeakLife b = second.weak();
    if (!queue.post(ExMsg(None, WM_COMMAND, 1U), a)
        || !queue.post(ExMsg(None, WM_COMMAND, 2U), b))
        return false;
    first.invalidate();
    ExMsg msg;
    if (!queue.getMessage(msg))
        return false;
    const bool empty = !queue.getMessage(msg);
    std::printf("posted: 1 2, delivered: %u, empty=%d\n",
        static_cast<unsigned>(msg.wParam), empty);
    return msg.message == WM_COMMAND && msg.wParam == 2U && empty;
}

int main() {
    return checkMessages() ? 0 : 1;
}
```

On Linux x86-64, save the code as `extk-1.2/commands.cpp` and run it on `extk-1.2/` in the same environment as [timer examples](#87-timers).

```sh
c++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    commands.cpp -Lout/dbg -lex2_x11_x64 \
    -lX11 -pthread -Wl,-rpath,'$ORIGIN/out/dbg' -o commands
./commands
```

The example prints `posted: 1 2, delivered: 2, empty=1`. The first [`getMessage(msg)`](../../../../libex2/extk/exmessage.cpp) skips the expired entry and copies the second command. The next call returns `false` and leaves `msg` unchanged. `ExMsgFifo::post()` only enqueues the message. In an app, [`ExPostMessage(msg, life)`](libex2-03.md#4-notifying-the-gui-from-a-worker-thread) also wakes `exWatchDisp` when needed. While `ExApp::runGui()` is running, the GUI thread handles the message.

### 8.10 Building a command handler with ExCallbackList

`ExCallbackList` can be used without widgets. The two arguments passed to `invoke()` are `const void*`, so the type and lifetime of the data passed by the caller must be tailored to each handler. In [Console Command Handler](appdemo-03.md#9-console-command-handlers), the callback that handled the command ends the call with `Ex_Break`.

### 8.11 Drawing and output functions

Specify [ExDrawFunc](../../../../libex2/extk/excbfunc.h) for widget `drawFunc` and `ExFlushFunc` for window `flushFunc`. In [Display Example](appdemo-03.md#8-display-output-with-lcdout), you can check the connection between the two functions.

Each widget has one `drawFunc`. To write the same function in multiple widgets, substitute a new `ExDrawFunc` for each widget and distinguish the widget from the `wgtres` in the function.

A drawing callback must never modify any widget. Read widget state and draw only within the supplied region. Move widgets, change their visibility, and call `damage()` in an input handler or timer callback.

## 9. Pitfalls and limitations

| Item | Description |
| --- | --- |
| Capturing lambdas | `fits()` checks the storage conditions, such as size and alignment. Keep the object captured as a reference until the last call is completed. |
| Lifecycle Management | `link()` and `initBound()` track the receiver life. For regular registration, turn off the receiver and data directly before they disappear. |
| Data Pointer | In function + data form, data becomes `void*` when it is stored. The author is responsible for whether the type and function passed during registration is correct. |
| Remove widget listener | `removeListener(type, prio)` is not a function, but **Type and priority** deletes the same first item. When placing multiple listeners in one type, give them a different priority or let them drop themselves with `Ex_Remove`. |
| Add a callback during a call | Calls a new callback after the outermost call in the same list. |
| Call for argument | The two types of `bind<S, C>()` match the actual call argument, including `const`. |

## 10. Summary

- **From Photon:** widget, callback list by type, chain control with return code, callback information structure, filter and handler, modal loop
- **From Qt:** member function connection, compile-time type checking, event loop running on each thread
- In libex2, you can set the order of execution as a priority, unregister with `Ex_Remove`, or track the lifetime of the receiver with `link()`.

When you use the same function in multiple places, you can also leave a separate object for each registration, which can be turned off one by one without affecting other registrations.

## Wrapping up

Pressing the button moves focus. Releasing it changes the counter if the activation conditions are met. The listener uses `info->type` to distinguish a press from an activation and its return code to decide whether the next listener receives the input.

The next article explores `ExWatch`, which runs callbacks in the event loop and synchronizes threads. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/excu/excallback.h`, `excallback.cpp`, `extk-1.2/libex2/extk/excbfunc.h`)
- [[libec2-02] ExCallback structure and invocation order](libec2-02.md)
- [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md)
- [Creating member widgets and buttons in appdemo](appdemo-03.md#1-creating-member-widgets-and-buttons)
- License: MPL-2.0
