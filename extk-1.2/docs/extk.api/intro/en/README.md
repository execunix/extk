# Introduction to the embedded GUI toolkit

[한국어](../README.md)

[EXTK.API documentation](../../README.en.md) · [Discussion board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free) · [API index (English)](../../../refdoc/en/api/README.md) · [API index (Korean)](../../../refdoc/ko/api/README.md)

Follow the series in order from [libec2](#libec2) to [appcore](#appcore), [libex2](#libex2), [appdemo](#appdemo), and the [appdemo2 tutorials](#appdemo2-tutorials). The [reference lists](#reference-lists) link to individual API entries and application manuals in both languages.

The first column gives the reading order across all 30 articles. Each series starts at 01, so article 15 is part 01 of `appdemo`. Select a title to read the latest Markdown source. The board and blog columns track publication of the English articles separately. The [Korean index](../README.md) links to all 30 introductory posts on the Korean board and blog.

Posts 01–20 reuse the original blog URLs in publication order. The [development notes](../../../devnote/en/README.md#board-and-blog-posts) list the Korean board and blog posts numbered 31–54.

| Topic | Library | First exercise |
| --- | --- | --- |
| Console, articles 01–08 | [libec2](libec2-01.md) · `<excu2.h>` | Build [appcore](appcore-04.md) and check the replies to two TCP requests. |
| User experience (UX), articles 09–28 | [libex2](libex2-01.md) · `<extk2.h>` | Hold down a button to move a panel in [appdemo](appdemo-01.md), then select a list view row in [appdemo2](appdemo2-01.md). |

`libec2` and `libex2` share the event loop, callback, timer, and communication APIs. [Connect appdemo to appcore](../../../refdoc/en/app/appdemo.md#appcore) to see message counts and round-trip times on screen as the GUI exchanges data with the console server.

## libec2

Use the `libec2` console library to print a line each time a timer fires and send a worker thread’s results to the Main Watch. The articles `libec2-01.md` through `libec2-04.md` cover callbacks, event loops, timers, and threading in both `libec2` and `libex2`.

| No. | Article | Board | Blog |
|---|---|---|---|
| 01 | [[libec2-01] Getting started with libec2 and its core API](libec2-01.md) | Unpublished | Unpublished |
| 02 | [[libec2-02] ExCallback structure and invocation order](libec2-02.md) | Unpublished | Unpublished |
| 03 | [[libec2-03] The ExWatch event loop and platform-specific waits](libec2-03.md) | Unpublished | Unpublished |
| 04 | [[libec2-04] Connecting worker threads with ExTimer and ExEvCnt](libec2-04.md) | Unpublished | Unpublished |

## appcore

[appcore](../../../../appcore/README.en.md) is a console test program built with [libec2](../../../../libex2/CORE.en.md). The first two articles explain its design and communication tests. Part 03 builds a UDP client. To build the executable and run the tests on Linux or Windows, start with [part 04](appcore-04.md).

| No. | Article | Board | Blog |
|---|---|---|---|
| 05 | [[appcore-01] Developing libec2 and appcore](appcore-01.md) | Unpublished | Unpublished |
| 06 | [[appcore-02] Main Watch and the communication test architecture](appcore-02.md) | Unpublished | Unpublished |
| 07 | [[appcore-03] Building a UDP client with the libec2 API](appcore-03.md) | Unpublished | Unpublished |
| 08 | [[appcore-04] Building libec2 and appcore on Linux and Windows](appcore-04.md) | Unpublished | Unpublished |

## libex2

Articles 09–14 trace user input from the `libex2` event loop to a widget and show which regions need redrawing when focus or widget state changes. The source files run from `libex2-01.md` to `libex2-06.md`. Diagram filenames in [img/](img/) include the part and figure numbers, as in `libex2-01-01-x11-loop.svg`. See [Build publication files](../../README.en.md#build-publication-files) to generate a local preview and full-size PNGs.

| No. | Article | Board | Blog |
|---|---|---|---|
| 09 | [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md) | Unpublished | Unpublished |
| 10 | [[libex2-02] ExCallback design compared with Photon callbacks and Qt signals and slots](libex2-02.md) | Unpublished | Unpublished |
| 11 | [[libex2-03] ExWatch event loops and synchronization on Windows and Linux](libex2-03.md) | Unpublished | Unpublished |
| 12 | [[libex2-04] Region culling and opaque and transparent drawing in ExRender](libex2-04.md) | Unpublished | Unpublished |
| 13 | [[libex2-05] The ExWidget tree and a performance comparison with STL containers](libex2-05.md) | Unpublished | Unpublished |
| 14 | [[libex2-06] Configuring CONF_SDK and CONF_X11 in the mkcore build system](libex2-06.md) | Unpublished | Unpublished |

## appdemo

The articles `appdemo-01.md` through `appdemo-03.md` show how to build and operate `appdemo` with `libex2` alone, how its main and GUI threads work together, and how to implement widgets and command handlers. For the appdemo guide, open [article 15](appdemo-01.md). The former appdemo blog URL now leads to [article 02 on ExCallback](libec2-02.md). Diagram names follow the part numbers, as in `appdemo-02-01-watch-threads.svg`. The [appdemo code walkthrough](../../../refdoc/en/app/appdemo.md#implementation-walkthrough) connects each screen action to its implementation.

| No. | Article | Board | Blog |
|---|---|---|---|
| 15 | [[appdemo-01] Using the appdemo example (extk 1.2)](appdemo-01.md) | Unpublished | Unpublished |
| 16 | [[appdemo-02] Starting and stopping two threads](appdemo-02.md) | Unpublished | Unpublished |
| 17 | [[appdemo-03] Building your own app from the example patterns](appdemo-03.md) | Unpublished | Unpublished |

## appdemo2 tutorials

Review the [build and output paths](libex2-06.md) and [appdemo2 build instructions](../../../../appdemo2/README.en.md), then start with [part 01](appdemo2-01.md).
To test Korean text editing, check the [text layout settings](../../../refdoc/en/app/README.md#text-layout-by-build-environment) and run the [Hangul and NFC example](../../../refdoc/en/api/ExTextLayout.md#check-hangul-and-nfc).
The [contents in part 02](appdemo2-02.md#contents) list the topics and examples for all 11 parts.
Articles 18–28 use the filenames `appdemo2-01.md` through `appdemo2-11.md`.

| No. | Article | Board | Blog |
|---|---|---|---|
| 18 | [[appdemo2-01] Introduction and usage](appdemo2-01.md) | Unpublished | Unpublished |
| 19 | [[appdemo2-02] Working with the libex2 API](appdemo2-02.md) | Unpublished | Unpublished |
| 20 | [[appdemo2-03] Program startup and input messages](appdemo2-03.md) | Unpublished | Unpublished |
| 21 | [[appdemo2-04] Widget tree and layout](appdemo2-04.md) | Unpublished | Unpublished |
| 22 | [[appdemo2-05] Widget events and focus](appdemo2-05.md) | Unpublished | Unpublished |
| 23 | [[appdemo2-06] Drawing and partial updates](appdemo2-06.md) | Unpublished | Unpublished |
| 24 | [[appdemo2-07] Resources and timers](appdemo2-07.md) | Unpublished | Unpublished |
| 25 | [[appdemo2-08] Message filters and modal popups](appdemo2-08.md) | Unpublished | Unpublished |
| 26 | [[appdemo2-09] Commands and input automation](appdemo2-09.md) | Unpublished | Unpublished |
| 27 | [[appdemo2-10] Special event handlers](appdemo2-10.md) | Unpublished | Unpublished |
| 28 | [[appdemo2-11] Testing behavior and analyzing performance](appdemo2-11.md) | Unpublished | Unpublished |

The [English image directory](img/) holds SVG diagrams and screenshots specific to this edition. Shared screenshots use the original PNGs in [../img/](../img/). For example, [the architecture diagram](img/appdemo2-02-01-architecture.svg) is the first figure in part 02. Compare the [reset state](../img/appdemo2-01-01-reset.png) in part 01 with the [incremented counter](../img/appdemo2-02-02-counter.png) in part 02 to see which buttons are available at zero and how the gauge changes at 41.

To export the English diagrams at their original dimensions, install PyGObject and the GdkPixbuf SVG loader on Linux. From `extk-1.2/`, run `python3 docs/extk.api/intro/tools/render_diagrams.py --lang en`. The script saves each part’s PNGs in a directory such as `out/extk.api/en/intro/appdemo2-02/`. Use `--lang both` for both languages or omit the option for Korean. The [publication build](../../README.en.md#build-publication-files) also copies the original screenshots, builds the previews, and packages the articles.

## Reference lists

| No. | Article | Board | Blog |
|---|---|---|---|
| 29 | [[EXTK 1.2] API reference](ref-api.md) | Unpublished | Unpublished |
| 30 | [[EXTK 1.2] Application examples](ref-app.md) | Unpublished | Unpublished |
