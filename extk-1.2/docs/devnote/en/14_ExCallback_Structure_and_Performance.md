# ExCallback design and performance

[한국어](../14_ExCallback_Structure_and_Performance.md)

[Development notes](README.md) · [ExCallback API](../../refdoc/en/api/ExCallback.md) · [ExLink API](../../refdoc/en/api/ExLink.md) · [Measurement Code](../callback/probe.cpp) · [Measurement log](../callback/results.txt)

2026-12-24 · Measured on an x86-64 Linux host at `534132c` on `dev-test`. This note and its benchmarks use the historical `connect()` and `ExConnection` interfaces. The current equivalents are [ExWidget::link()](../../refdoc/en/api/ExWidget.md#link) and [ExLink](../../refdoc/en/api/ExLink.md). Source links point to their current implementations. See [intrusive lists and fixed pools](10_ExListenerList_Intrusive_List_Review.md) for changes in implementation and cost.

> **Current API** · The `connect()` and `ExConnection` measurements predate the intrusive list. Today, use [ExWidget::link()](../../refdoc/en/api/ExWidget.md#link) and [ExLink](../../refdoc/en/api/ExLink.md). [Fixed-pool measurements](10_ExListenerList_Intrusive_List_Review.md#6-registration-and-invocation-costs) compare direct registration with pool copies. The example in section 3.3 uses the current API.

One click on **Save** in the `appdemo2` settings popup calls `WgtSettings::onActivate()` several times. The same function handles press and release. Only a confirmed click accepts the settings. This button illustrates how a callback is registered, invoked, and disconnected when either the sender or the receiver disappears first.

**Findings** — At the time, we recommended `connect()` for widgets whose receiver might be destroyed first. Each additional connection to the same receiver requested 88 B more with `connect()` than with `addListener()`. Both used the same invocation code. In the [host measurements](#62-call-time-and-distribution), calling one listener took 10.52 ns with `connect()` and 10.49 ns with `addListener()`. The difference was within measurement noise. We recommended reviewing the portability of function pointer conversions while preserving lifetime management and nested invocation rules.

---
## Contents

- [1. Scope and selection criteria](#1-scope-and-selection-criteria)
    - [1.1. Actions triggered by the Settings button](#11-actions-triggered-by-the-settings-button)
    - [1.2. Registration methods and lifetimes](#12-registration-methods-and-lifetimes)
- [2. ExCallback and connections](#2-excallback-and-connections)
    - [2.1. Callback value and registration item](#21-callback-value-and-registration-item)
    - [2.2. connect and ownership](#22-connect-and-ownership)
    - [2.3. Explicit and automatic disconnection](#23-explicit-and-automatic-disconnection)
- [3. How Ex_CbActivate runs](#3-how-ex_cbactivate-runs)
    - [3.1. Pointer input and click determination](#31-pointer-input-and-click-determination)
    - [3.2. Listener selection and member function calls](#32-listener-selection-and-member-function-calls)
    - [3.3. Direct call and keyboard input](#33-direct-call-and-keyboard-input)
- [4. Invocation order and nesting](#4-invocation-order-and-nesting)
    - [4.1. Priority and return value](#41-priority-and-return-value)
    - [4.2. Registration and removal during traversal](#42-registration-and-removal-during-traversal)
- [5. Comparing callback systems](#5-comparing-callback-systems)
    - [5.1. QNX Photon and Qt 6](#51-qnx-photon-and-qt-6)
    - [5.2. Type Inspection and Portability](#52-type-inspection-and-portability)
    - [5.3. Forwarding events to parent widgets and across threads](#53-forwarding-events-to-parent-widgets-and-across-threads)
- [6. Invocation time and memory use](#6-invocation-time-and-memory-use)
    - [6.1. Test conditions and method of aggregation](#61-test-conditions-and-method-of-aggregation)
    - [6.2. Call time and distribution](#62-call-time-and-distribution)
    - [6.3. Object size and dynamic allocation](#63-object-size-and-dynamic-allocation)
    - [6.4. List length and time complexity](#64-list-length-and-time-complexity)
- [7. Reproduction and regression testing](#7-reproduction-and-regression-testing)
    - [7.1. Measure on host](#71-measure-on-host)
    - [7.2. Lifespan and reentry test](#72-lifespan-and-reentry-test)
    - [7.3. Existing regression checks and validation ranges](#73-existing-regression-checks-and-validation-ranges)
- [8. Findings and priorities](#8-findings-and-priorities)
    - [8.1. Rating by item](#81-rating-by-item)
    - [8.2. Improvement Priorities](#82-improvement-priorities)

---
## 1. Scope and selection criteria

### 1.1. Actions triggered by the Settings button

If you open the setup popup in `appdemo2` and operate it in the following order, you can tell which step [Registered Functions](../../../appdemo2/src/view/wgtsettings.cpp#L134-L154) determines the action.

| Controls | Expected result | Code to verify |
| --- | --- | --- |
| Keep the Save button pressed. | Pressed status is displayed. It does not approve repeat notifications. | [Button drawing](../../../appdemo2/src/view/drawing.cpp#L363-L407) · [Repeat Notifications](../../../libex2/extk/exwindow.cpp#L735-L747) |
| Press and hold to move to an empty place outside the button. | When pressed, the setting popup remains open. | [Undo Coordinates and Undo Checks](../../../libex2/extk/exwproc.cpp#L291-L318) |
| Press and hold the same button. | The active popup calls `accept()`. | [WgtSettings::onActivate()](../../../appdemo2/src/view/wgtsettings.cpp#L89-L101) |
| Open popup again, focus on the Save button, then press Space. | The same approval code is executed without pressing and releasing pointers. | [Key Handling](../../../appdemo2/src/view/wgtsettings.cpp#L111-L126) · [Focused widget activation](../../../libex2/extk/exfocus.cpp#L100-L110) |

At the time of measurement, `WgtSettings::init()` registered the activation callback on each button with `connect()`. Today it creates the callback `activate` for `WgtSettings::onActivate()` and registers it on each button with `tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)`. All six buttons share this callback. The receiver checks `widget` for the button and `info->type` for the input stage. The [code that accepts the settings](../../../appdemo2/src/view/wgtsettings.cpp#L89-L101) also checks that the popup is active.

The table summarizes the behavior in the app’s source code. The [benchmarks in section 6](#6-invocation-time-and-memory-use) call `ExWidget::invokeListener()` directly, excluding display output and device input.

### 1.2. Registration methods and lifetimes

| Required Actions | API to choose | Disabling and Usage Range |
| --- | --- | --- |
| Buttons and receivers may disappear at different points. | [ExWidget::connect()](../../refdoc/en/api/ExWidget.md#link) | Connect to receiver lifetime. Keep the returned `ExConnection` if you want to stop only the middle registration. |
| The member function's receiver is a regular object, not a widget. | `connect(life.weak(), receiver, method, type)` | The receiver owns the [ExLifetime](../../refdoc/en/api/ExLife.md). Any tokens that are explicitly passed must be alive only as long as the receiver is valid. |
| You can manage enrollments and lifetimes directly, or you can pass regular functions and data together. | [ExWidget::addListener()](../../refdoc/en/api/ExWidget.md#addlistener) | If the receiver or data can disappear first, remove the registration directly while it is valid. |
| Collect callbacks by type without a regular widget. | [ExListenerList](../../refdoc/en/api/ExCallback.md#exlistenerlist) | Use `add()` and `remove()` in the independent list. Distinguishes from widget's life tracking capabilities. |
| The timer can stay longer than the receiver. | [ExTimer::initBound()](../../../libex2/excu/extimer.h#L128-L143) | Call [timer `fini()`](../../../libex2/excu/extimer.cpp#L319-L345) at end of life. |

Entries registered with `connect()` can share a list with those registered with `addListener()`. A [widget’s `removeListener(type, prio)`](../../../libex2/extk/exwidget.h#L377-L379) removes the first entry with the specified type and priority, whether the connection is managed or unmanaged. If several entries match, call `disconnect()` on the specific connection you want to change.

---
## 2. ExCallback and connections

### 2.1. Callback value and registration item

`ExWidget`'s `Listener` inherits `ExCallback`, and `ExCallback` inherits `ExPolyFunc<uint32, const void*, const void*>`. The information and uses that each step holds are different.

| Component | Stored Information | When to use |
| --- | --- | --- |
| [ExPolyFunc](../../../libex2/excu/excallback.h#L64-L141) | `data`, `func` or `vfunc`, `invoker` depending on build | Defines how the regular and member functions are called. |
| [ExCallback](../../../libex2/excu/excallback.h#L320-L369) | Initialize the above field with receiver and member functions or with regular functions and data. | The two arguments of the function and the `uint32` return value are treated in a common format. |
| [ExWidget::Listener](../../../libex2/excu/excallback.h#L348-L360) | `type`, `prio`, `flag`, `mask`, `binding` | Two registrations of the same function have separate priorities, removal flags, and connections. The current traversal does not read `mask`. |
| [ExWidget::ListenerList](../../../libex2/extk/exwidget.h#L323-L324) | `std::list<Listener>`, `influx`, `change` | Send widget Manages one enrollment order and nested call status. |

For example, in `button.connect(&panel, &Panel::onButton, Ex_CbActivate)`, `data` contains a member function pointer that converts `&panel` to `func`. `&button` and event information is passed by the sender when the event comes up. Copying `ExCallback` does not increase the lifespan of `panel`.

### 2.2. connect and ownership

![The sender's Listener owns the Link, and the receiver's ExLifetime owns the State. The handle in the State and the handle stored by the user refer weakly to the same link.](img/14-01-connection-ownership.svg)

[View original](img/14-01-connection-ownership.svg)

Tracing [ExWidget::connect()](../../../libex2/extk/exwidget.h#L330-L353) and [ExConnection::bind()](../../../libex2/excu/exlink.cpp#L45-L57) in call order shows when the code incurs lifetime management costs.

1. If the token is omitted, use `receiver->lifetime()`. [ExLifetime::weak()](../../../libex2/excu/exlink.cpp#L23-L30) creates `State` only when there is no lifespan. Multiple senders can be connected to a receiver to share the same life state.
2. If the sender is in `Ex_Destroyed` state or the receiver or method is `nullptr`, return an empty handle. The expired token is also filtered out in `bind()`, leaving no listener left.
3. Put callback, type, and priority in `Listener` and create `Link`. `Link::context` points to the sender's `listenerList`, and `remove` is the function to remove the connection specified in this list.
4. Add one weak handle to receiver `State::connections`. Keep the iterator of that item in `Link::position`, and put a weak reference to `receiver` in `State`.
5. Insert `Listener` into the sender's list and return `ExConnection` to the caller pointing to the same `Link`. Strong references to maintain registration remain in `Listener::binding`.

If you drop the handle, the registration is retained. If you copy the handle, you can share one registration and uncopy it from any copy. Calling `connect()` again with the same function creates a separate registration. If no previous connection is required, the handle will be cut to `disconnect()` before overwriting.

### 2.3. Explicit and automatic disconnection

[ExConnection::connected()](../../../libex2/excu/exlink.cpp#L59-L62) checks that the `Link` still exists, the `context` is valid, and the receiver’s token has not expired. It returns `true` even for an entry registered during traversal if all three conditions hold. The rules in [section 4.2](#42-registration-and-removal-during-traversal) determine when dispatch can first invoke that entry.

| What triggers removal | Processing Orders and Results |
| --- | --- |
| [Handle `disconnect()`](../../../libex2/excu/exlink.cpp#L64-L73) | Keep `Link` while calling with `link.lock()`. We first empty `context` to prevent deduplication and then call `remove` to save it. The first time it succeeds, it's either a `true`, an empty handle, or `false` if it's already broken. |
| [Removal from the sender’s list](../../../libex2/excu/excallback.h#L706-L716) | Find the entry whose `binding.get()` matches the address of the specified `Link`. During traversal, release `binding` and set `fRemoved`. Outside traversal, erase the entry immediately. |
| [The last strong reference vanishes](../../../libex2/excu/exlink.cpp#L32-L43) | When `~Link()` gets `State` of the receiver with `receiver.lock()`, it erases one item from the linked list with the saved `position`. Another copy of `connected()` is also `false`. |
| [Receiver lifetime ends](../../../libex2/excu/exlink.cpp#L11-L21) | When `invalidate()` or destruction of `ExLifetime` drops the last strong reference, `~State()` walks the registered handles and disconnects each one. Because `~Link()` cannot acquire a strong reference to the `State` being destroyed, it leaves the list being traversed intact. |

**The order is important when one widget is a sender and receiver.** [ExWidget::destroy()](../../../libex2/extk/exwidget.cpp#L380-L437) sets `Ex_Destroyed` to the widgets of the subtree to destroy and invalidates its lifespan. Then, complete the `onWidgetDestroyed()` and `Ex_CbDestroyed` notices on each widget and aggregate the remaining administrative connections with `listenerList.disconnect(nullptr)`.

Thus, registrations with which the widget has linked itself to the receiver are already broken before the destruction notice. Observers living outside the subtree may be notified. `disconnect(nullptr)` skips a regular listener without `binding`. Even when a C++ object dies without explicit `destroy()`, [The widget destroyer](../../../libex2/extk/exwidget.cpp#L147-L149) invalidates its lifetime and cleans up its registration as the member list disappears. Resetting the widget at the same address will not restore the connection to the previous token.

---
## 3. How Ex_CbActivate runs

### 3.1. Pointer input and click determination

`Ex_CbActivate` has two meanings. When you register, it is **Type to select the listener to call**, and when you receive the value of `info->type` in callback, it means **Final activation phase**. [Window message handler](../../../libex2/extk/exwproc.cpp#L453-L475) calls `procWndEvent()` if the filter does not consume the message. In this function, the first argument passed to `invokeListener()` and the first argument to `info->type` make the action clear.

![Press and release in one listener. The final activation is delivered only if it is released from the same widget and the input is not cancelled.](img/14-02-activation.svg)

[View original](img/14-02-activation.svg)

| Input | `invokeListener()`'s first argument | `info->type` | Processing |
| --- | --- | --- | --- |
| Pointer entry and exit | `Ex_CbActivate` | `Ex_CbPtrEnter`, `Ex_CbPtrLeave` | Change the entry status of [Previous widget and new widget](../../../libex2/extk/exwproc.cpp#L36-L66). |
| Move | `Ex_CbActivate` | `Ex_CbPtrMove` | Transfer to [The widget found by capture or coordinates](../../../libex2/extk/exwproc.cpp#L183-L210). |
| Press | `Ex_CbActivate` | `Ex_CbButPress` | Set [Record the widget](../../../libex2/extk/exwproc.cpp#L244-L266) and `Ex_ButPressed`. If the target remains after callback, it will start a repeat timer. |
| Repeat | `Ex_CbActivate` | `Ex_CbButRepeat` | Add the number of [When the widget and the pointer are the same](../../../libex2/extk/exwindow.cpp#L735-L747) iterations to `subtype`. |
| Release | `Ex_CbActivate` | `Ex_CbButRelease` | [Stop Repeating](../../../libex2/extk/exwproc.cpp#L296-L310) First, delete the widget's `Ex_ButPressed` and notify the widget. |
| Final Activation | `Ex_CbActivate` | `Ex_CbActivate` | Call [the Disabling Conditions](../../../libex2/extk/exwproc.cpp#L311-L318) `subtype` one more time with a cumulative number of iterations. |

A release callback may change the pressed target. After the callback returns, the dispatcher checks that the target is still valid and compares it with the result of `getSelectable(pt)` at the release position. It sends the final activation only if both refer to the same valid widget and the message lacks `Ex_PtrCancelled`. A canceled release never counts as a click, even if its coordinates lie inside the button.

### 3.2. Listener selection and member function calls

For example, suppose you connected `Panel`'s `onButton(ExWidget*, ExCbInfo*)` to a button. The order in which the final activation once reaches the receiver is as follows.

1. [ExWidget::invokeListener()](../../../libex2/extk/exwidget.h#L380-L387) calls `listenerList.invoke(exWatchDisp, type, this, cbinfo)`. At this point, `this` is the sender `&button`.
2. [ExWidget::ListenerList::invoke()](../../../libex2/excu/excallback.cpp#L259-L279) first acquires the next iterator. If you have `fRemoved` or `fHoldOff` or `cb.type != type`, skip it. The value we compare here is the first argument in `invokeListener()`.
3. `r = cb(object, cbinfo)` calls [ExPolyFunc::operator()](../../../libex2/excu/excallback.h#L306-L311). The Linux x86-64 GCC configuration uses [`invoker` to `thisfunc`](../../../libex2/excu/excallback.h#L94-L109)'s stored objects and member function pointers. The normal function goes through `funcptr`. The call path for the i.MX8 target board build can be found in [Section 5.2](#52-type-inspection-and-portability).
4. The original type corresponds to `panel.onButton(&button, cbinfo)`. `this` in the member function is receiver `&panel` and the first argument is sender `&button`. After the call is complete, the return value specifies whether the next item should continue to be executed.

**Repeated calls require neither an `ExConnection::connected()` check nor a `weak_ptr::lock()` call.** `addListener()` and `connect()` use the same list and dispatch code. When a lifetime ends, the listener is removed or marked for removal. The traversal can skip marked entries with a flag check. This depends on [the owner’s event loop handling](../../../libex2/excu/exlink.h#L15-L30) registration, invocation, disconnection, and lifetime invalidation.

### 3.3. Direct call and keyboard input

The C++17 examples in this section use the current APIs `link()`, `linked()`, and `unlink()`. Push, release, and final activation without the input device. If the listener runs three times, the number of clicks increases only once. After disconnecting with the copied handle, both times remain the same.

```cpp
#include <extk2.h>
#include <cassert>

struct Panel : ExWidget {
    int calls = 0;
    int clicks = 0;

    uint32 onButton(ExWidget*, ExCbInfo* info) {
        ++calls;
        if (info->type == Ex_CbActivate) ++clicks;
        return Ex_Continue;
    }
};

int main() {
    ExWidget button;
    Panel panel;
    button.init(nullptr);
    panel.init(nullptr);

    const auto link = button.link(&panel, &Panel::onButton, Ex_CbActivate);
    const auto copy = link;
    ExCbInfo info(Ex_CbButPress);
    button.invokeListener(Ex_CbActivate, &info);
    button.invokeListener(Ex_CbActivate, info.set(Ex_CbButRelease, 0U));
    button.invokeListener(Ex_CbActivate);
    assert(panel.calls == 3 && panel.clicks == 1);

    const bool removed = copy.unlink();
    assert(removed && !link.linked());
    button.invokeListener(Ex_CbActivate);
    assert(panel.calls == 3 && panel.clicks == 1);
    panel.destroy();
    button.destroy();
}
```

If you give only one argument, `invokeListener(type)` creates [`ExCbInfo(type)`](../../../libex2/excu/excallback.h#L22-L30). `subtype` is 0 and `exmsg` and `data` are `nullptr`. The example above calls the listener without changing the coordinate determination or pressing state. In callbacks that read the actual input message, first check `info->exmsg`, and copy the value to be written separately after the call is over.

When [ExDialog::onKeyDown()](../../../libex2/exux/exdialog.cpp#L359-L384) receives Enter or Space, it passes only the final steps to the focus target that can be activated with [ExFocusScope::activate()](../../../libex2/extk/exfocus.cpp#L100-L110). `exmsg` points to the key message. If Enter cannot enable focus target, it will also try the default button. This path is blocked if the click process requires a pointer push history.

---
## 4. Invocation order and nesting

### 4.1. Priority and return value

[insertCallback()](../../../libex2/excu/excallback.cpp#L189-L208) only inserts items with `prio` smaller than the new value. The range is 0~255, default is 5. If it's a small value, then the latest registration is first. For example, if you register in order A(5), B(3), C(5), it is called in order B → C → A.

The settings popup registers its callback at the default priority, then adds the theme and language buttons to their groups. The [group connection](../../../libex2/exux/exbutton.h#L29-L39) uses priority 3, so [group selection](../../../libex2/exux/exbuttongroup.cpp#L88-L99) runs before the popup callback. The group changes the selection only if `isEnabled()` returns true. An [ExButton](../../../libex2/exux/exbutton.h#L11-L27) can still receive raw input when disabled, so check `isEnabled()` before running a command.

| [Return value](../../../libex2/excu/extypes.h#L58-L74) | Value | [Effect on widget listener](../../../libex2/excu/excallback.cpp#L259-L279) |
| --- | ---: | --- |
| `Ex_Continue` | `0x00` | Go to the next listener. |
| `Ex_Remove` | `0x01` | Place the connection for the current registration, mark Delete, then proceed to the next item. |
| `Ex_Break` | `0x02` | Stops the remaining calls from the current list and keeps the registration. |
| `Ex_End` | `0x03` | Apply `Ex_Remove` and `Ex_Break` together. |
| `Ex_Halt` | `0x80` | The dispatcher checks this flag before normal removal. If an `ExWatch` is in charge, it sets the halt state and ends traversal. Otherwise, it adds the `Ex_End` bits to the return value. |

The impact range of `Ex_Break` depends on how the caller handles the return value. Returns from [Window Filters](../../../libex2/extk/exwproc.cpp#L464-L474), skipping the default handling and handler. In [Button release](../../../libex2/extk/exwproc.cpp#L296-L318), we discard the listener's return value, so even if we return `Ex_CbButRelease` to `Ex_Break`, we won't cancel until the final activation.

### 4.2. Registration and removal during traversal

Each time [InvocationGuard](../../../libex2/excu/excallback.h#L630-L647) is on the same list, increase the `influx` and decrease it when it comes out. `change` records if the list needs to be cleaned. The following example is when A in the same list disconnects his connection during execution and then breaks the next item B, adds D, and then calls one more time. Suppose that the original item C returns `Ex_Continue`.

| Step | `influx` | List Status and Execution Results |
| --- | ---: | --- |
| The outer invocation calls A. | 1 | The order is A, B, C. The iterator already points to B. |
| A disconnects itself and B, then registers D. | 1 | A and B carry `fRemoved` and D carries `fHoldOff`. A continues executing. |
| A invokes the same list recursively. | 2 | The nested invocation skips A, B and D and runs only C. |
| After the nested invocation, A returns `Ex_Continue`. | 1 | The outer invocation skips B and D and runs C again. |
| The outermost invocation returns. | 0 | `finishInvocation()` removes A and B and enables D. Subsequent invocations run C and D in priority order. |

The guard’s destructor runs the cleanup even if a callback throws. Removing entries during traversal leaves the next iterator valid, so dispatch need not copy the list on each call. Note 10 describes the revised [registration methods for each list](10_ExListenerList_Intrusive_List_Review.md#2-state-held-by-lists-and-entries) and [why the list cannot be copied](10_ExListenerList_Intrusive_List_Review.md#33-why-copying-the-list-is-prohibited).

**To prevent reentry, run `disconnect()` before nesting calls.** `Ex_Remove` is applied after returning from callback. Also, if your goal is to process just one click, you should first check the `info->type == Ex_CbActivate`. If you return `Ex_Remove` directly from the push or pointer entry, the registration disappears before the click is confirmed.

---
## 5. Comparing callback systems

### 5.1. QNX Photon and Qt 6

Compare the two APIs referenced in [ExCallback Design Documentation](../../extk.api/intro/en/libex2-02.md) from a widget input processing perspective. Photon is the normal widget callback, Qt is the signal/slot associated with the function pointer syntax, and `libex2` is the listener of `ExWidget`. The comparison below covers the differences between public APIs and implementations. The target for measuring the run time is the `libex2`'s two registration methods.

| Item | QNX Photon | Qt 6 | libex2 |
| --- | --- | --- | --- |
| Registration Unit | [PtAddCallback()](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_lib_ref/pt/ptaddcallback.html) puts functions and data into the specified list of widgets. | Give [QObject::connect()](https://doc.qt.io/qt-6/qobject.html#connect) a sender, signal, receiver and slot. | Type and register in the common list of widgets sent to `addListener()` or `connect()`. |
| Arguments | Callbacks receive the widget, `void*` user data, and `PtCallbackInfo_t*`. [PtBasic](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_widget_ref/ptbasic.html) maintains separate callback lists for pressing (`Pt_CB_ARM`), releasing outside the button (`Pt_CB_DISARM`), releasing over the button (`Pt_CB_ACTIVATE`), and repeating while held (`Pt_CB_REPEAT`). | Each signal defines its arguments. A [button](https://doc.qt.io/qt-6/qabstractbutton.html#signals) distinguishes `pressed()`, `released()`, and `clicked(bool)`. | Callbacks receive the sending widget and `ExCbInfo`. A single registration type can cover multiple input phases. |
| Type Inspection | The C function signature is fixed, and the type of data pointed to by `void*` is correct by the author. | When connected to [Function pointer syntax](https://doc.qt.io/qt-6/signalsandslots.html), it checks when compiling signal and slot argument compatibility. | Templates and `static_assert` examine the inheritance relationship between member functions and arguments. The type of object that is actually passed is not checked. |
| Call order | There are no numeric priority arguments in the General Registration API. | [Slots connected directly to the same signal](https://doc.qt.io/qt-6/signalsandslots.html#signals) calls in connection order. | Start small, then call the same value from the items you registered later. |
| Control subsequent calls | [PtInvokeCallbackType()](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_wid_build/libs/ptinvokecallbacktype.html) returns `Pt_CONTINUE`, `Pt_HALT`, and `Pt_END` as a result of the list's processing, and `Pt_END` consumes the event on the page that was called. [The widget callback](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_widget_ref/ptcallback_t.html) returns `Pt_CONTINUE` if it is not specified in the resource description. | There is no rule to stop the next slot run with the return value of a regular slot. | Apply `Ex_Break` and `Ex_Remove` respectively or together. |
| Individual release and lifetime | [PtRemoveCallback()](https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_lib_ref/pt/ptremovecallback.html) clears the first item where the function and the data match. You need to manage the lifetime of user data. | Release to `QMetaObject::Connection`. [QObject is missing](https://doc.qt.io/qt-6/qobject.html#dtor.QObject) Clean up the city-related connections. | `ExConnection` identifies the registration. `connect()` corresponds to the receiver token expiration and the destruction of the sender. |
| Call Target and Build | Use a C function signature and a data pointer. | Supports member functions, function objects, and capturing lambda. The meta object code of the `Q_OBJECT` class is created with [moc](https://doc.qt.io/qt-6/moc.html). | Connect member functions without creating separate code. Lambda without normal functions or capture can be passed along with data to `addListener()`. |

`libex2`'s priority and return code are useful for checking multiple processors for the same input in order and stopping subsequent processing if necessary. To process clicks, it is more obvious to split the press, release, and activation into different callback lists or signals, such as Photon and Qt. If the argument type is different for each event, the method of setting the argument for each signal is advantageous, such as Qt.

### 5.2. Type Inspection and Portability

[Registration Template](../../../libex2/extk/exwidget.h#L330-L376) examines the relationship between receiver and member functions, and checks whether the class of the first argument is of the `ExWidget` family and the second is the `ExCbInfo` family. It does not actually check until the object to be delivered is its derived class. For example, a method that receives `ExButton*` passes an inheritance relationship check, but when you connect to a pure `ExWidget` instance, you cannot use that object as `ExButton`. It is safe to use a common base type for functions that take multiple widgets together.

At the time of measurement, [ExCallback Constructor](../../../libex2/excu/excallback.h#L363-L367) converted the actual member function pointer to the `Any::*` format, and the regular function pointer to a common circle. At the time, the call path was divided into two depending on the platform settings. Currently, [ExPolyFunc](../../../libex2/excu/excallback.h) calls `std::invoke` by restoring the pointer type at the time of registration.

| Configuration | `EX2CONF_DISABLE_STDCALL` | Member Functions | General Functions |
| --- | :---: | --- | --- |
| Build without `_MSC_VER` and `STDCPP_EABI` (this time with Linux x86-64 GCC measurements) | 1 | `invoker` refers to [`thisfunc`](../../../libex2/excu/excallback.h#L94-L99) as `Any::*` type. | `funcptr` is called as a common circular `uint32 (*)(void*, const void*, const void*)`. |
| MSVC, ARM·AArch64 GCC(`STDCPP_EABI`) | 0 | [`operator()`](../../../libex2/excu/excallback.h#L306-L311) calls directly to type `Any::*`. | Calls a regular function pointer in the same common body as a member function pointer. Depends on the call protocol where the receiving object is passed to the first argument. |

i.MX8 cross build (`_a64`) uses the path of the second line, as [Makefile](../../../libex2/target-ar/Makefile#L40) defines `STDCPP_EABI`. The generic function passed to `addListener()` and the lambda without capture are also called with this path. [6 Measurements](#6-invocation-time-and-memory-use) is the path to the first row.

In C++, as another member function pointer type, [Guarantee when reverting to the original type after conversion](https://eel.is/c++draft/expr.reinterpret.cast) does not apply to calls that use the converted type. [Function Call Rules](https://eel.is/c++draft/expr.call) requires that the type used and defined in the call satisfy the call compatibility. Since both paths are called as a converted type rather than the original type, this also applies to the host build. `invoker` distinguishes between member and regular functions and does not restore the original type. The result of running normally on the host alone cannot guarantee the same behavior on other compilers, optimization settings, and multiple and virtual inheritances.

The first one to be reviewed is **How to preserve the type of the original member function pointer when registering, and restore the receiver and argument from the call function compiled with that type**. The problem of limiting the type of the actual sender is only left by changing the call function. You should review the two improvements and compare the public type size, allocation per registration, call cost and existing code compatibility, respectively.

### 5.3. Forwarding events to parent widgets and across threads

XML `<Button>` creates an `ExXmlButton`, which derives directly from `ExBasic`. [ExXmlButton::onInput()](../../../libex2/exux/exbasic.cpp#L687-L695) maps a press, a release, and final activation to `ExEvent::Press`, `ExEvent::Release`, and `ExEvent::Click`. [ExBasic::on()](../../../libex2/exux/exbasic.h#L86-L88) stores one [`std::function`](../../../libex2/exux/exbasic.h#L32-L35) per event and accepts capturing lambdas. Registering a new handler for the same event replaces the previous handler. At the time of measurement, `connect()` provided ordered, independent connections for multiple listeners. Today [ExWidget::link()](../../refdoc/en/api/ExWidget.md#link) serves that purpose.

The C++ `ExButton` also inherits `ExBasic::on()` through `ExLabel`. [ExButton::init()](../../../libex2/exux/exbutton.cpp#L30-L39) omits the [input listeners used by XML widgets](../../../libex2/exux/exbasic.cpp#L129-L138), so a click does not automatically emit `ExEvent::Click`. The settings popup uses [WgtButton](../../../appdemo2/src/view/wgtbutton.h), which derives from `ExButton`. Its `Ex_CbActivate` listener checks `info->type` so that the popup acts only on final activation.

Qt's [QueuedConnection](https://doc.qt.io/qt-6/qt.html#ConnectionType-enum) executes the slot in the receiver thread's event loop. In `libex2`, the listener runs synchronously in the thread that calls `invokeListener()`. If the worker thread needs to update the GUI, use [`ExPostMessage(msg, life)`](../../../libex2/extk/exmessage.h#L332-L335) with the pre-earned token in the GUI thread. Check [Transfer failed](../../../libex2/extk/exmessage.cpp#L214-L217) and manage the lifetime of the data passed to the address in the message. Skips items that have expired the [When sending a message from the queue](../../../libex2/extk/exmessage.cpp#L45-L59) token. This token does not extend the life of the data pointed to by the pointer.

---
## 6. Invocation time and memory use

### 6.1. Test conditions and method of aggregation

We've seen the impact of lifetime tracking on the time of call and on the memory of a single registration. We measured the memory allocation during registration and the time of call in the list after registration.

| Condition | Settings |
| --- | --- |
| Host | Intel Xeon Gold 5420+, Linux x86-64, Logical CPU 14 fixed |
| Build | GCC 14.2.0, libstdc++, C++17, `-O2`, `CONF_X11=n`, `RELEASE_BUILD=y`, Static `libex2_fb0_x64.a` |
| Comparison | The test [registered listeners on separate senders](../callback/probe.cpp#L87-L100) with `addListener()` and `connect()`. The receivers were also separate. Both registrations used the same member function, type, and default priority. |
| Callback body | [Receiver::handle()](../callback/probe.cpp#L46-L52) checks `info->type`, increments an integer counter, and returns `Ex_Continue`. Each invocation runs all listeners on the list, either one or eight. |
| Call path | The host build calls `invoker`. The figures do not carry over to the i.MX8 `_a64` build, which uses [a different path](#52-type-inspection-and-portability). |
| Time unit | Elapsed time measured with `std::chrono::steady_clock` divided by 500,000, in **nanoseconds per `invokeListener()` call**. |
| Repetitions | The [benchmark loop](../callback/probe.cpp#L101-L124) warms up each method for two intervals of 500,000 iterations, then measures 21 intervals. The two methods alternate order at every interval. |
| Aggregation | Take the median of the 21 intervals per run. Launch the same executable in five fresh processes and report the median of those five medians. |

Including warm-up calls, each receiver’s counter must equal `23 × 500,000 × listener count`. With eight listeners, a single measured invocation includes all eight callbacks. Registration, removal, message delivery, hit testing, and drawing are excluded.

The current [Measurement Code](../callback/probe.cpp) is the first version of the output format and assertion after the initial measurement. The measurement method did not change, and the [Retest Logs](../callback/results.txt#L55-L125) was obtained with this code. The object size and allocation results were the same as the initial measurement.

### 6.2. Call time and distribution

Compare [Measurement log](../callback/results.txt#L19-L53)'s execution-specific medians in the same row. All units are ns/s.

| Run | 1 · `addListener` | 1 · `connect` | 8 · `addListener` | 8 · `connect` |
| --- | ---: | ---: | ---: | ---: |
| 1 | 10.45 | 10.33 | 55.72 | 55.62 |
| 2 | 12.39 | 12.76 | 50.27 | 50.19 |
| 3 | 10.52 | 10.38 | 50.25 | 50.19 |
| 4 | 10.44 | 10.52 | 50.39 | 50.22 |
| 5 | 10.49 | 10.62 | 37.20 | 37.07 |
| **Median** | **10.49** | **10.52** | **50.27** | **50.19** |

The differences (`connect` − `addListener`) were +0.03 ns for one listener and −0.08 ns for eight. With one listener, the faster method varied between runs. With eight listeners, `connect()` was 0.06–0.17 ns faster in all five initial runs. In the [repeat measurements](../callback/results.txt#L55-L125), `connect()` was slower in three of five runs. Both methods varied together over roughly 37–56 ns. The results establish neither a consistent speed advantage nor equivalence under all conditions.

The practical conclusion from this experiment is that **There's a weak reason to give up life tracking to reduce the cost of recurring calls** is the point. If you frequently replace connections during a call or search for long lists of multiple types, a separate measurement is required.

### 6.3. Object size and dynamic allocation

[Measurement tool](../callback/probe.cpp#L15-L44) records the number and size of requests passed from a single thread to a regular `operator new(std::size_t)`. Resets the counter by [the widget 's](../callback/probe.cpp#L60-L85) task. The next value is [All five times the same.](../callback/results.txt#L10-L17).

| Measurement interval | Number of requests | Request size total | Request order and interpretation |
| --- | ---: | ---: | --- |
| The `addListener()` is | 1 time | 72 B | List of senders Node 72 B |
| `connect()` for receiver without life condition | 4 times | 200 B | `State` 40 B → `Link` 56 B → receiver list node 32 B → sender list node 72 B |
| Reuse lifetime status. Add one `connect()`. | 3 Times | 160 B | `Link` 56 B → receiver list node 32 B → sender list node 72 B |
| One of the two connections is `disconnect()`. | 0 views | 0 B | No newly requested memory. Unchecked byte count not measured. |
| A `addListener()` listener is called 10,000 times. | 0 views | 0 B | Refresh counters only. |
| A `connect()` listener is called 10,000 times. | 0 views | 0 B | Run the same counter code. |

`sizeof(ExCallback)` is 32 B, `sizeof(ExWidget::Listener)` is 56 B, and `sizeof(ExConnection)` is 16 B. `Listener` already contains the callback value and `binding`, and the item enters the sender list node. So if you add these sizes back to 72 B, it's a duplicate calculation. The request sizes of `State` and `Link` also include the reference management space assigned by `make_shared` in this build.

This size is the value of the host build with the `invoker` field. [`STDCPP_EABI` Build](#52-type-inspection-and-portability) does not have this field, so it is calculated that the 64-bit target is reduced to `ExCallback` 24 B, `Listener` 48 B, and the sender list node 64 B. Unmetered value on target board. `State`, `Link`, and receiver list nodes do not contain callback values, so the size `connect()` requests more per call than `addListener()`.

For example, when you start with a receiver that has no life status yet, the estimated sum of the request sizes is `addListener()`, `8 × 72 = 576 B`, and `connect()`, `40 + 8 × 160 = 1,320 B`. The difference is 744 B. This value is calculated by measuring one by one. If another code has already called `lifetime()`, it will not request 40 B again from the first registration.

The allocator internal management space, free space for sorting, stack, and the directly called `malloc` were not aggregated. The total amount of requests and the actual memory occupied by the process must be distinguished. The fact that the new request was 0 in `disconnect()` does not tell the time to release or the extent of the fragmentation of memory.

### 6.4. List length and time complexity

`N` is **The total number of listeners in the widget**. Include the type and other items to call this time. Below are the worst list processing costs analyzed by the source, except for the user callback body and allocator internal costs.

| Operation | Cost | Basis |
| --- | --- | --- |
| `addListener()`, `connect()` | O(N) | Find the [Priority insertion position](../../../libex2/excu/excallback.cpp#L189-L208). If you have the same priority, you can insert it in front of you. |
| `invokeListener()` | O(N) | [Tour List](../../../libex2/excu/excallback.cpp#L259-L279) checks for types and flags. |
| `connected()` | O(1) | Check the `Link` and receiver status of the handle. |
| Individually `disconnect()` | O(N) | [the Sender List](../../../libex2/excu/excallback.h#L706-L716) `Link` matches. |
| `~Link()`'s Receiver List Summary | O(1) | [Saved Repeaters](../../../libex2/excu/exlink.cpp#L32-L43) deletes that item. |
| `finishInvocation()` | O(1) or O(N) | Returns immediately after a nested call or if nothing changed. Only the outermost call cleans up the full list, and only if the list changed. |

When a receiver has many listeners on the same sender, its destruction triggers repeated removals. For N registrations at the same priority, the receiver removes them in registration order while the sender searches from the most recent entry. Outside traversal, removing these N entries takes `N + (N − 1) + … + 1` comparisons in the worst case, or O(N²). This analysis applies to individual removals. [`disconnect(nullptr)` on the sender](../../../libex2/excu/excallback.h#L706-L716) disconnects the whole list at once. We did not measure bulk removal in this experiment.

---
## 7. Reproduction and regression testing

### 7.1. Measure on host

You need a `ExConnection` and a `534132c` reference source that provides a widget listener at the time. Currently, headers cannot build this measurement code as it is. Run from `extk-1.2/` on a Linux x86-64 host. Requires Bash, GNU Make, GCC, `pkg-config`, and Python 3. [Scripts](../callback/run.sh) uses development packages such as GTK 3, Cairo, FreeType, Pixman, libpng, libjpeg, and Fontconfig. `taskset` is also required when specifying CPUs.

```sh
bash docs/devnote/callback/run.sh 14
```

14 is the logical CPU number used by the measurement host. Other hosts can use the allowed CPU number. If you omit arguments like `bash docs/devnote/callback/run.sh`, the CPU will not be fixed. The script builds the core static library once in the temporary `OUTDIR`, and then compiles the life test and measurement programs respectively. Sends measurement results to standard output and cleans up temporary directories. [Measurement log](../callback/results.txt) is not overwritten.

At output, `n` is the number of listeners, `managed=0` is `addListener()`, and `managed=1` is `connect()`. `min`, `median`, and `max` are the minimum, median, and maximum values for 21 intervals measured in a process. Compare the last four lines of `median of medians` to the last row of [Section 6.2](#62-call-time-and-distribution).

The first measurement results were maintained in the body. In [Retest under the same conditions](../callback/results.txt#L55-L125), it was 10.44 ns and 10.44 ns, and 50.33 ns and 50.51 ns, respectively, when one listener was in the `addListener()` and `connect()` order. However, the median for each execution was 8.14 to 17.64 ns, which was more variable than the initial measurement. The object size, allocation count, and request size matched the original measurement. The processing time will vary depending on the host's execution status, so this number is not used as a fixed passline for regression checks.

### 7.2. Lifespan and reentry test

The same script ran [Life Test](../callback/lifetime.cpp) in a separate process. In all three cases, they passed the affirmation.

| Tests | Observation Results | Judgment |
| --- | --- | --- |
| [Connect your self and external receiver to `Ex_CbDestroyed`](../callback/lifetime.cpp#L63-L80) | Self-receiving 0 times, external receiver 1 times. After the `destroy()` came back, both handles were lost. | Confirmed self-life invalidation, destruction notice, and unlinked order of management remaining. |
| [Return `Ex_Remove` after one nested call from the initial entry](../callback/lifetime.cpp#L48-L60) | It was executed two times, combining the outer and the inner calls. 0 in subsequent calls. | There is no return value for the outer call yet at the beginning of the inner call. |
| [Run `disconnect()` just before nesting calls](../callback/lifetime.cpp#L82-L101) | Only one external call was executed. This is 0 for nested calls and subsequent calls. | The current function runs to the end and does not return to the same register. |

### 7.3. Existing regression checks and validation ranges

In `extk-1.2/` on the same Linux host, we ran a regression check of the fb0 release configuration with the following command: Use a temporary path to distinguish it from an existing output directory.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    make -s -C libex2/exux CONF_X11=n RELEASE_BUILD=y OUTDIR="$work/out" -j10 test
)
```

The result was `libex2 + libextk tests passed`. The tests directly related to this review are as follows.

- [Registration and life](../../../libex2/exux/tests/connection.cpp#L117-L165) checks to copy handles, duplicate registrations, release the next item, cancel the sendreceiver, restart at the same address.
- The [registration during nested calls test](../../../libex2/exux/tests/connection.cpp#L167-L180) checks that both the current and nested calls defer new entries. The [exception test](../../../libex2/exux/tests/connection.cpp#L598-L622) checks cleanup by the shared guard in a standalone `ExCallbackList`.
- [Input Test](../../../libex2/exux/tests/test.cpp#L612-L715) checks the number of iterations, the cancel input where the de-coordinate is not in the button, the normal activation and the destination change during pressing.
- The [message lifetime](../../../libex2/exux/tests/connection.cpp#L657-L681) and [timer lifetime](../../../libex2/exux/tests/connection.cpp#L777-L864) tests check what happens after the receiver is destroyed or its token is invalidated.

So far, this is validation using cores and memory canvas on Linux hosts. Screen and touch input of Windows, X11 windows and actual ARM boards was not included in this measurement. i.MX8 `_a64` build has a different callback path and object size than the host ([Section 5.2](#52-type-inspection-and-portability)), so you need to measure it separately on the target board. When validating on other platforms, you should also record the call protocol, compiler, standard library, pointer size, optimization settings, and CPU conditions.

---
## 8. Findings and priorities

### 8.1. Rating by item

When initializing the screen in the embedded GUI, we registered a small number of listeners and evaluated them based on the situation in which one event loop was repeated. The rating is design judgment. A+ is a particularly useful feature of this usage, A is the strength to maintain, B series is the application or complement, and C+ is the portability problem to review first.

| Item | Rating | Terms and Conditions of Use |
| --- | :---: | --- |
| Architecture | A | Separate callback values, the execution status of a list, and the connection lifetime to share the existing call path. |
| Call Efficiency | A | We have not observed a consistent time increase in life tracking under these two conditions on the host. The direct call path of the target board has not been measured. |
| Object lifetime management | A | Handles either order of destruction. For ordinary objects, the explicit token must track the receiver’s lifetime. |
| Nested calls | A | Traversal distinguishes removal from registration. The guard runs cleanup even when a callback throws. |
| Event Control | A+ | Numeric priority and return value can be used to determine order, removal, and interruption. |
| Easy to use API | B+ | Connecting member functions is simple. You need to know how to determine the final click, and that the listener you register at the same priority will be called first. |
| Memory Efficiency | B | Two additional assignments occur when you register for the same receiver. The size is the value measured by the host build. |
| Type Safety | B− | The inheritance relationship is examined, but the sender and the actual derivative type of event information must be matched by the caller. |
| Platform Portability | C+ | The way you call the converted type is not guaranteed by the standard. The target board build also relies on the call protocol because it calls the member function pointer up to a regular function. |
| Use of thread | B− | You can combine message delivery and lifetime tokens. The delivery method and data life are determined by the app. |

### 8.2. Improvement Priorities

Below is a review proposal, and we have not changed the public API and product implementation.

| Rankings | Improvement Candidates | Check before adoption |
| ---: | --- | --- |
| 1 | `ExPolyFunc` calling method to preserve the original type | Compare results from member functions, general functions, multiple and virtual inheritances, and support compilers. Check callback size and binary compatibility. |
| 2 | Enhanced type checking of actual sender and event information | It rejects the wrong combination of derivative types and tests whether the listener shared by the existing base class argument and multiple widgets can continue to be allowed. |
| 3 | Provides click-only connection to General `ExButton` | In push and repeat, it doesn't run, it ignores undoing, and ensures that keyboard activation is delivered only once. |
| 4 | Reduced allocation count of management connections | The actual board first measures the number of screen creation and destruction, delay and maximum memory. Review lifetime and allocation failure handling when integrating nodes or applying pools. |
| 5 | Shorten the sender list search for individual disconnections | If bulk disconnection from a long list causes measurable delays, consider storing an iterator into the sender’s list. Test removal during traversal, re-registration, and iterator invalidation. |
| 6 | Supports connection receiving capturing lambda | Check the range of the existing `ExBasic::on()`. If you support multiple listeners, specify the storage location, lifetime, and release point of the capture object. |

[The intrusive list experiment in note 10](10_ExListenerList_Intrusive_List_Review.md#71-scope-tested-in-independent-list) tested caller-owned nodes in a standalone `ExListenerList`. Registration cost less, but adjusting the traversal position cost more. This review covers `ExWidget::ListenerList`, so the timings are not directly comparable.

**At the time of the measurements, we recommended connecting widgets with `connect()` and keeping deferred list cleanup and lifetime tracking.** Frequent input alone does not justify switching to ordinary registration. The invocation layer now [restores the type recorded at registration](10_ExListenerList_Intrusive_List_Review.md#12-call-signatures-and-capture-ownership). To evaluate the list structure, measure registration and removal costs separately from invocation costs on the target board.

[Back to Table of Contents](#contents) · [Development notes](README.md)
