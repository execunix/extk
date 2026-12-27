# Development notes for libex2 and libextk

[한국어](../README.md)

[API index](../../refdoc/en/api/README.md) · [libex2 hierarchy](../../refdoc/en/api/ClassHierarchy.md#libex2) · [Toolkit hierarchy](../../refdoc/en/api/ClassHierarchy.md#libextk) · [Change history](../../refdoc/libextk.en.md)

The code and measurements in each note reflect the source revision and test conditions listed there. See the [API reference](../../refdoc/en/api/README.md) for current signatures and return values, the [implementation notes](../../../libextk/workmemo.en.md) for checks to run when changing the code, and [Writing development notes](00_DevNote.md) for the structure and naming conventions.

## APIs and examples

| What to investigate | Reading |
| --- | --- |
| Draw a widget using only `<ex2.h>`, destroy the receiver, and check the connection state. | [Hands-on guide to the libex2 API](01_libex2_API_Reference.md) |
| Find declarations for `ExWindow`, messages, timers, the toolkit, and the builder. Run the `libex2` and `libextk` examples. | [Detailed API reference](01_libex2_API_Reference.md#9-detailed-api-reference) · [Sample apps](01_libex2_API_Reference.md#923-examples-and-a-minimal-app) |
| Choose between direct registration and copying into a pool. Trace nested calls across the four buckets and see how the pool reclaims a slot when popup registration fails. | [Intrusive lists and fixed pools in ExCallback](10_ExListenerList_Intrusive_List_Review.md) · [Replacing a callback target at runtime](10_ExListenerList_Intrusive_List_Review.md#34-replacing-the-callback-target-at-runtime) · [Capacity and warnings](10_ExListenerList_Intrusive_List_Review.md#42-main-watch-capacity-and-warning) · [Cost comparison](10_ExListenerList_Intrusive_List_Review.md#6-registration-and-invocation-costs) · [Early experiments](10_ExListenerList_Intrusive_List_Review.md#7-initial-experiments-and-rollback-history) |
| Trace a settings button callback and its automatic disconnection. Compare call times and allocations for `addListener()` and `connect()` before the redesign. | [ExCallback design and performance](14_ExCallback_Structure_and_Performance.md) · [Measurements](14_ExCallback_Structure_and_Performance.md#6-invocation-time-and-memory-use) · [Reproducing the results](14_ExCallback_Structure_and_Performance.md#71-measure-on-host) |
| Follow the design of a common `exstream` interface for Linux and Windows, the implementation of the ring buffer, framer, data loss notifications, and wait timer, and the separation of the overlapped I/O engine. | [Designing and adding the exstream communication layer](15_ExStream_Design.md) · [Implementation](15_ExStream_Design.md#2-implementation-history) · [Open issues](15_ExStream_Design.md#4-remaining-work) |
| Find out why `ExGate` replaced `ExSlot` and how much it costs to bind and invoke lambdas for `EtHost` input events. | [ExGate design](16_ExGate_Design.md) · [Design decisions](16_ExGate_Design.md#2-design-history) · [Measurements](16_ExGate_Design.md#4-measuring-costs) |

## Main Watch threads and popups

[How ExTimer schedules callbacks](18_ExTimer_Intrusive_Red_Black_Tree.md) explains why one distant deadline changes the cost of reinserting a repeating timer and how an intrusive red-black tree affected performance. See [callback order](18_ExTimer_Intrusive_Red_Black_Tree.md#2-how-timers-invoke-callbacks), [inserting in the middle of the queue](18_ExTimer_Intrusive_Red_Black_Tree.md#3-reducing-the-cost-of-insertion-in-the-middle), and the [performance comparison](18_ExTimer_Intrusive_Red_Black_Tree.md#4-performance-comparison).

[Thread design for window message handling](11_Window_Message_Thread_Design.md) describes the [two-thread design on Linux and Windows](11_Window_Message_Thread_Design.md#4-implemented-architecture) and the test results. MainThread handles shared I/O and animation calculations. The GUI Thread handles windows, widgets, input, and display output. The [execution diagram](11_Window_Message_Thread_Design.md#61-from-start-to-finish) shows the order of calls to `WatchApp::runApp()` and `WatchGui::runGui()` and when threads start and join. The [animation update diagram](11_Window_Message_Thread_Design.md#51-recommended-structures) compares Windows messages with Linux watch notifications in both apps. The review also tested a [separate Window Thread](11_Window_Message_Thread_Design.md#25-window-thread-separation-test) and [waiting on a helper thread](11_Window_Message_Thread_Design.md#211-always-put-the-standby-on-the-auxiliary-thread).

[Nested loops and completion in modal dialogs](12_Sync_Popup_Nested_Loop_Design.md) examines the problems that arise when a modal dialog starts a nested loop on the Main Watch and how to address them. See the [ExWatch modal API](../../refdoc/en/api/ExWatch.md#beginmodal) and [EtDialog::exec](../../refdoc/en/api/EtDialog.md#exec) for current usage. The [recommended design](12_Sync_Popup_Nested_Loop_Design.md#31-recommended-design) uses synchronous `exec()` by default and asynchronous completion only when the caller cannot wait for a response.

- [Section 2](12_Sync_Popup_Nested_Loop_Design.md#2-proposed-designs) compares [eight nested event loop implementations with EXTK](12_Sync_Popup_Nested_Loop_Design.md#25-compare-event-loop-implementations-with-extk). The [duplicate response test in GTK 3 and EXTK](12_Sync_Popup_Nested_Loop_Design.md#252-external-approval-and-internal-redundancy-response-testing) and the [test combining `EtDialog::exec()` with `ExModalBlock()`](12_Sync_Popup_Nested_Loop_Design.md#253-etdialog-and-exmodalblock-combined) trace the order of exit requests and returns. Other tests cover [modal call depth](12_Sync_Popup_Nested_Loop_Design.md#26-call-depth-of-exmodalblock-and-exmodalunblock) and [cancellation during a call](12_Sync_Popup_Nested_Loop_Design.md#29-intermediate-cancellation-tests-and-life-problems).
- [Section 3](12_Sync_Popup_Nested_Loop_Design.md#3-alternatives) describes how to [retain synchronous `exec()`](12_Sync_Popup_Nested_Loop_Design.md#344-suggestion-motivation-first-asynchronous-completion-only-where-necessary), [reduce nested waits](12_Sync_Popup_Nested_Loop_Design.md#32-modalize-without-nesting), and [make completion callbacks easier to read](12_Sync_Popup_Nested_Loop_Design.md#34-complete-callback-readability-issues-and-improvements). `ExWatch` now uses the [intrusive list of `ExModalCtrl` objects](12_Sync_Popup_Nested_Loop_Design.md#35-intrusive-exmodalctrl-review). Callers respond using the handle returned by `beginModal()`. The default nesting limit is eight levels, including the main loop.

[Handling asynchronous popup completion in one callback](13_Async_Popup_Completion.md) uses an experimental `EtDialog::openNotify()` to pass the completion reason and popup ID in `ExCbInfo`. A listener registered once on the screen uses those two values to decide what to do next. The note includes an [example using `openPopup()` in `appdemo2`](13_Async_Popup_Completion.md#7-the-appdemo2-example-with-openpopup-and-onpopupdone) and [questions to resolve before adoption](13_Async_Popup_Completion.md#9-review-of-completion-notifications). The decision is due at the next release.

## Comparing embedded GUI toolkits

[Comparing embedded GUI toolkits](17_Embedded_GUI_Toolkit_Comparison.md) compares extk, LVGL, MiniGUI, and Qt for MCUs in terms of runtime environments, UI development and deployment, rendering responsibilities, and licensing. The review reflects information available on December 9, 2026. The [priorities for extk](17_Embedded_GUI_Toolkit_Comparison.md#6-priorities-for-extk) call for connecting the builder's validation and build steps first.

## Screen updates and rendering

Start with the region [ExWindow::render()](../../refdoc/en/api/ExWindow.md#render) records in `painted`. Even when a panel's contents stay the same, moving the panel requires restoring the background at its old position and displaying the panel at its new position.

| What you see on screen | Reading |
| --- | --- |
| The area redrawn in `ExWindow` differs from the area the panel recomputes. | [A visual guide to damage regions in ExRender](04_ExRender_Visual_Analysis.md) |
| The renderer skips the content drawing callback while the panel moves. | [Dedicated canvases and pixel reuse in ExRender](02_ExRender_OwnGC_Analysis.md) |
| A hidden child reappears or the background behind a translucent widget changes. | [Showing and hiding widgets and reusing opaque regions](07_ExRender_ShowHide_OpaqueCaching_Analysis.md) |
| A panel uses a dedicated canvas or displays an image prepared by a worker thread. | [Using and troubleshooting dedicated canvases (OwnGC)](05_ExRender_Advanced_Guide.md) |

## Performance and regression testing

1. Run the movement and color change cases separately in the [performance example](03_ExRender_Performance_Guide.md). Compare the number of content draws and parent compositing operations, the extra buffer space, and the distribution of execution times.
2. See [potential optimizations and how to test them](06_ExRender_Performance_Code_Recommendations.md) for the cost of updating two disjoint regions and the conditions under which each proposed change applies.
3. Use [quality checks and release preparation](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) to select tests for memory canvases, X11 windows, and physical devices.
4. [Bitmap design and rendering performance in ExImage and EXGL](09_ExRender_With_ExImage_And_EXGL.md) compares direct pixel access with drawing on a surface in terms of execution time, memory, and output. Section 2 illustrates the [class relationships and EXGL architecture](09_ExRender_With_ExImage_And_EXGL.md#2-eximage-api-and-exgl-architecture).

## Following the implementation

- [ExWidget](../../../libex2/exwidget.cpp) reports changes in position and visibility. [ExRender](../../../libex2/exrender.cpp) calculates and draws the visible region on the GUI thread. The [regression tests](../../../libextk/tests/render.cpp) compare the actual pixels with the result of copying only the updated regions.
- [EtSurface](../../../libextk/etsurface.cpp) passes an image drawn separately by a worker thread to the GUI. See the [appdemo2 animation](../../../appdemo2/src/view/wgtpages.cpp) for an example.
- Choose a program from the [application manuals](../../refdoc/en/app/README.md) and explore each screen in the [appdemo2 examples](../../extk.api/intro/en/appdemo2-02.md).
