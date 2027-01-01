# Development notes for libex2 and libexux

[한국어](../README.md)

[API index](../../refdoc/en/api/README.md) · [libex2 hierarchy](../../refdoc/en/api/ClassHierarchy.md#libex2) · [Toolkit hierarchy](../../refdoc/en/api/ClassHierarchy.md#libexux) · [Change history](../../refdoc/libexux.en.md) · [Board and blog posts (Korean)](#board-and-blog-posts)

The code and measurements in each note reflect the source revision and test conditions listed there. The [API reference](../../refdoc/en/api/README.md) lists current signatures and return values. The [implementation notes](../../../libex2/exux/workmemo.en.md) describe the checks to run when changing the code. See [Writing development notes](00_DevNote.md) for the structure and naming conventions.

## APIs and examples

| What to investigate | Reading |
| --- | --- |
| Choose headers and link order for an app and check widget inheritance, XML factories, event handling, and drawing rules. | [EXTK 1.2 design and migration guide](22_Integrated_Design.md) · [Widget hierarchy](img/22-01-widget-hierarchy.svg) · [GUI message flow](img/22-02-gui-dispatch.svg) |
| Draw a widget on a memory canvas with `<extk2.h>` and `AppGl`, destroy the receiver, and check the connection state. | [Hands-on guide to the libex2 API](01_libex2_API_Reference.md) |
| Find declarations for `ExWindow`, messages, timers, the toolkit, and the builder. Run the `libex2` and `libexux` examples. | [Detailed API reference](01_libex2_API_Reference.md#9-detailed-api-reference) · [Sample apps](01_libex2_API_Reference.md#923-examples-and-a-minimal-app) |
| Review CU and UX linkage and the name collisions in Proposal 1. Compare today’s event counter `ExEvCnt` with the widget event enumeration `ExEvent`. | [ExTk library design changes (Proposal 1 - Rejected)](20_ExTk_Library_Design.md) · [Three name collisions](20_ExTk_Library_Design.md#10-resolving-class-name-collisions) |
| Compare the CU, TK, and UX library boundaries, app linkage, and deployment sizes. | [ExTk library design changes (Proposal 2)](21_ExTk_Library_Layout.md) · [Build verification](21_ExTk_Library_Layout.md#142-build-verification) |
| Choose between direct registration and copying into a pool. Trace nested calls across the four buckets and see how the pool reclaims a slot when popup registration fails. | [Intrusive lists and fixed pools in ExCallback](10_ExListenerList_Intrusive_List_Review.md) · [Replacing a callback target at runtime](10_ExListenerList_Intrusive_List_Review.md#34-replacing-the-callback-target-at-runtime) · [Capacity and warnings](10_ExListenerList_Intrusive_List_Review.md#42-main-watch-pool-capacity-and-warnings) · [Cost comparison](10_ExListenerList_Intrusive_List_Review.md#6-registration-and-invocation-costs) · [Early experiments](10_ExListenerList_Intrusive_List_Review.md#7-initial-experiments-and-rollback-history) |
| Trace a settings button callback and its automatic disconnection. Compare call times and allocations for `addListener()` and `connect()` before the redesign. | [ExCallback design and performance](14_ExCallback_Structure_and_Performance.md) · [Measurements](14_ExCallback_Structure_and_Performance.md#6-invocation-time-and-memory-use) · [Reproducing the results](14_ExCallback_Structure_and_Performance.md#71-measure-on-host) |
| Compare nine callback systems and the cost of dispatching 5,000 event types on one widget or across multiple widgets. | [ExCallback and switch dispatch](19_ExCallback_Dispatch_Comparison.md) · [Nested calls](19_ExCallback_Dispatch_Comparison.md#2-adding-and-removing-listeners-during-dispatch) · [Measurements](19_ExCallback_Dispatch_Comparison.md#4-dispatch-time-and-memory) · [Reproduction](19_ExCallback_Dispatch_Comparison.md#6-test-environment-and-reproduction) |
| Follow the design of a common `ExStream` interface for Linux and Windows, the implementation of the ring buffer, framer, data loss notifications, and wait timer, and the separation of the overlapped I/O engine. | [Designing and adding the exstream communication layer](15_ExStream_Design.md) · [Implementation](15_ExStream_Design.md#2-implementation-history) · [Open issues](15_ExStream_Design.md#4-remaining-work) |
| Find out why `ExGate` replaced `ExSlot` and how much it costs to bind and invoke lambdas for `ExHost` input events. | [ExGate design](16_ExGate_Design.md) · [Design decisions](16_ExGate_Design.md#2-design-history) · [Measurements](16_ExGate_Design.md#4-measuring-costs) |

## Main Watch threads and popups

[How ExTimer schedules callbacks](18_ExTimer_Intrusive_Red_Black_Tree.md) explains why one distant deadline changes the cost of reinserting a repeating timer and how an intrusive red-black tree affected performance. See [callback order](18_ExTimer_Intrusive_Red_Black_Tree.md#2-how-timers-invoke-callbacks), [inserting in the middle of the queue](18_ExTimer_Intrusive_Red_Black_Tree.md#3-reducing-the-cost-of-insertion-in-the-middle), and the [performance comparison](18_ExTimer_Intrusive_Red_Black_Tree.md#4-performance-comparison).

[Thread design for window message handling](11_Window_Message_Thread_Design.md) describes the [two-thread design on Linux and Windows](11_Window_Message_Thread_Design.md#4-implemented-architecture) and the test results. MainThread handles shared I/O and animation calculations. The GUI Thread handles windows, widgets, input, and display output. The [execution diagram](11_Window_Message_Thread_Design.md#61-from-start-to-finish) shows the order of calls to `WatchApp::runApp()` and `WatchGui::runGui()` and when threads start and join. The [animation update diagram](11_Window_Message_Thread_Design.md#51-recommended-structures) compares Windows messages with Linux watch notifications in both apps. The review also tested a [separate Window Thread](11_Window_Message_Thread_Design.md#25-window-thread-separation-test) and [waiting on a helper thread](11_Window_Message_Thread_Design.md#211-waiting-on-a-helper-thread).

[Nested loops and completion in modal dialogs](12_Sync_Popup_Nested_Loop_Design.md) examines the problems that arise when a modal dialog starts a nested loop on `exWatchDisp` and how to address them. See the [ExWatch modal API](../../refdoc/en/api/ExWatch.md#beginmodal) and [ExDialog::exec](../../refdoc/en/api/ExDialog.md#exec) for current usage. The [recommended design](12_Sync_Popup_Nested_Loop_Design.md#31-recommended-design) uses synchronous `exec()` by default and asynchronous completion only when the caller cannot wait for a response.

- [Section 2](12_Sync_Popup_Nested_Loop_Design.md#2-proposed-designs) compares [eight nested event loop implementations with EXTK](12_Sync_Popup_Nested_Loop_Design.md#25-compare-event-loop-implementations-with-extk). The [duplicate response test in GTK 3 and EXTK](12_Sync_Popup_Nested_Loop_Design.md#252-testing-acceptance-of-the-outer-dialog-and-duplicate-responses-to-the-inner-dialog) and the [test combining `ExDialog::exec()` with `ExModalBlock()`](12_Sync_Popup_Nested_Loop_Design.md#253-exdialog-and-exmodalblock-combined) trace the order of exit requests and returns. Other tests cover [modal call depth](12_Sync_Popup_Nested_Loop_Design.md#26-call-depth-of-exmodalblock-and-exmodalunblock) and [cancellation during a call](12_Sync_Popup_Nested_Loop_Design.md#29-canceling-an-intermediate-dialog-and-managing-lifetimes).
- [Section 3](12_Sync_Popup_Nested_Loop_Design.md#3-alternatives) describes how to [retain synchronous `exec()`](12_Sync_Popup_Nested_Loop_Design.md#344-prefer-synchronous-calls-and-use-asynchronous-completion-only-when-needed), [reduce nested waits](12_Sync_Popup_Nested_Loop_Design.md#32-modalize-without-nesting), and [make completion callbacks easier to read](12_Sync_Popup_Nested_Loop_Design.md#34-making-completion-callbacks-easier-to-read). `ExWatch` now uses the [intrusive list of `ExModalCtrl` objects](12_Sync_Popup_Nested_Loop_Design.md#35-intrusive-exmodalctrl-review). Callers respond using the handle returned by `beginModal()`. The default nesting limit is eight levels, including the main loop.

[Handling asynchronous popup completion in one callback](13_Async_Popup_Completion.md) uses an experimental `ExDialog::openNotify()` to pass the completion reason and popup ID in `ExCbInfo`. A listener registered once on the screen uses those two values to decide what to do next. The note includes an [example using `openPopup()` in `appdemo2`](13_Async_Popup_Completion.md#7-the-appdemo2-example-with-openpopup-and-onpopupdone) and [questions to resolve before adoption](13_Async_Popup_Completion.md#9-review-of-completion-notifications). The decision is due at the next release.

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
| Reusing the layout can reduce the time it takes to redraw the same text. | [exDrawText call paths and layout reuse](23_DrawText_Call_Paths.md) |

## Performance and regression testing

1. Run the movement and color change cases separately in the [performance example](03_ExRender_Performance_Guide.md). Compare the number of content draws and parent compositing operations, the extra buffer space, and the distribution of execution times.
2. See [potential optimizations and how to test them](06_ExRender_Performance_Code_Recommendations.md) to compare the cost of updating two disjoint regions with [grouping updates by panel](06_ExRender_Performance_Code_Recommendations.md#321-when-to-group-updates-on-a-complex-screen).
3. Use [quality checks and release preparation](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) to select tests for memory canvases, X11 windows, and physical devices.
4. [Bitmap design and rendering performance in ExImage and EXGL](09_ExRender_With_ExImage_And_EXGL.md) compares direct pixel access with drawing on a surface in terms of execution time, memory, and output. Section 2 illustrates the [class relationships and EXGL architecture](09_ExRender_With_ExImage_And_EXGL.md#2-eximage-api-and-exgl-architecture).

## Following the implementation

- [ExWidget](../../../libex2/extk/exwidget.cpp) reports changes in position and visibility. [ExRender](../../../libex2/extk/exrender.cpp) calculates and draws the visible region on the GUI thread. The [regression tests](../../../libex2/exux/tests/render.cpp) compare the actual pixels with the result of copying only the updated regions.
- [ExSurface](../../../libex2/exux/exsurface.cpp) passes the image a worker thread draws on a separate surface to the GUI. See the [appdemo2 animation](../../../appdemo2/src/view/wgtpages.cpp) for an example.
- Choose a program from the [application manuals](../../refdoc/en/app/README.md) and explore each screen in the [appdemo2 examples](../../extk.api/intro/en/appdemo2-02.md).

## Board and blog posts

The [introductory articles (Korean)](../../extk.api/intro/README.md) cover posts 01–30. The 18 notes below span 24 Korean posts. Each title links to the English source, starting at the matching section for later parts.

| Post | English source | Board (Korean) | Blog (Korean) |
| --- | --- | --- | --- |
| 31 | [Note 01 · Hands-on guide to the libex2 API (1/3)](01_libex2_API_Reference.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=31) | [Blog](https://www.execunix.net/2026/12/extk-devnote-01-1.html) |
| 32 | [Note 01 · Hands-on guide to the libex2 API (2/3)](01_libex2_API_Reference.md#94-geometry-types-exgeometh) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=32) | [Blog](https://www.execunix.net/2026/12/extk-devnote-01-2.html) |
| 33 | [Note 01 · Hands-on guide to the libex2 API (3/3)](01_libex2_API_Reference.md#913-extimer-extimerh) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=33) | [Blog](https://www.execunix.net/2026/12/extk-devnote-01-3.html) |
| 34 | [Note 02 · Dedicated canvases and pixel reuse in ExRender](02_ExRender_OwnGC_Analysis.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=34) | [Blog](https://www.execunix.net/2026/12/extk-devnote-02.html) |
| 35 | [Note 03 · Measuring dedicated canvas performance](03_ExRender_Performance_Guide.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=35) | [Blog](https://www.execunix.net/2026/12/extk-devnote-03.html) |
| 36 | [Note 04 · A visual guide to damage regions in ExRender](04_ExRender_Visual_Analysis.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=36) | [Blog](https://www.execunix.net/2026/12/extk-devnote-04.html) |
| 37 | [Note 05 · Using and troubleshooting dedicated canvases (OwnGC)](05_ExRender_Advanced_Guide.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=37) | [Blog](https://www.execunix.net/2026/12/extk-devnote-05.html) |
| 38 | [Note 06 · Potential ExRender optimizations and how to test them](06_ExRender_Performance_Code_Recommendations.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=38) | [Blog](https://www.execunix.net/2026/12/extk-devnote-06.html) |
| 39 | [Note 07 · Showing and hiding widgets and reusing opaque regions](07_ExRender_ShowHide_OpaqueCaching_Analysis.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=39) | [Blog](https://www.execunix.net/2026/12/extk-devnote-07.html) |
| 40 | [Note 08 · Testing ExRender quality and preparing a release](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=40) | [Blog](https://www.execunix.net/2026/12/extk-devnote-08.html) |
| 41 | [Note 09 · Bitmap design and rendering performance in ExImage and EXGL](09_ExRender_With_ExImage_And_EXGL.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=41) | [Blog](https://www.execunix.net/2026/12/extk-devnote-09.html) |
| 42 | [Note 10 · Intrusive lists and fixed pools in ExCallback (1/2)](10_ExListenerList_Intrusive_List_Review.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=42) | [Blog](https://www.execunix.net/2026/12/extk-devnote-10-1.html) |
| 43 | [Note 10 · Intrusive lists and fixed pools in ExCallback (2/2)](10_ExListenerList_Intrusive_List_Review.md#5-popup-registration-and-failure-recovery) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=43) | [Blog](https://www.execunix.net/2026/12/extk-devnote-10-2.html) |
| 44 | [Note 11 · Thread design for window message handling (1/2)](11_Window_Message_Thread_Design.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=44) | [Blog](https://www.execunix.net/2026/12/extk-devnote-11-1.html) |
| 45 | [Note 11 · Thread design for window message handling (2/2)](11_Window_Message_Thread_Design.md#2114-helper-thread-wait-test-results) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=45) | [Blog](https://www.execunix.net/2026/12/extk-devnote-11-2.html) |
| 46 | [Note 12 · Nested loops and completion in modal dialogs (1/2)](12_Sync_Popup_Nested_Loop_Design.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=46) | [Blog](https://www.execunix.net/2026/12/extk-devnote-12-1.html) |
| 47 | [Note 12 · Nested loops and completion in modal dialogs (2/2)](12_Sync_Popup_Nested_Loop_Design.md#3-alternatives) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=47) | [Blog](https://www.execunix.net/2026/12/extk-devnote-12-2.html) |
| 48 | [Note 13 · Handling asynchronous popup completion in one callback](13_Async_Popup_Completion.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=48) | [Blog](https://www.execunix.net/2026/12/extk-devnote-13.html) |
| 49 | [Note 14 · ExCallback design and performance (1/2)](14_ExCallback_Structure_and_Performance.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=49) | [Blog](https://www.execunix.net/2026/12/extk-devnote-14-1.html) |
| 50 | [Note 14 · ExCallback design and performance (2/2)](14_ExCallback_Structure_and_Performance.md#5-comparing-callback-systems) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=50) | [Blog](https://www.execunix.net/2026/12/extk-devnote-14-2.html) |
| 51 | [Note 15 · Designing and adding the ExStream communication layer](15_ExStream_Design.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=51) | [Blog](https://www.execunix.net/2026/12/extk-devnote-15.html) |
| 52 | [Note 16 · ExGate design, lambda binding with limited type checks, and embedded performance](16_ExGate_Design.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=52) | [Blog](https://www.execunix.net/2026/12/extk-devnote-16.html) |
| 53 | [Note 17 · Comparing embedded GUI toolkits — extk, LVGL, MiniGUI, and Qt for MCUs](17_Embedded_GUI_Toolkit_Comparison.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=53) | [Blog](https://www.execunix.net/2026/12/extk-devnote-17.html) |
| 54 | [Note 18 · How ExTimer schedules callbacks and why it uses an intrusive red-black tree](18_ExTimer_Intrusive_Red_Black_Tree.md) | [Board](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=54) | [Blog](https://www.execunix.net/2026/12/extk-devnote-18.html) |
