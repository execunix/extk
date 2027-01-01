# ExTk library design changes (Proposal 1 - Rejected)

[한국어](../20_ExTk_Library_Design.md)

[Development notes](README.md) · [ExWidget API](../../refdoc/en/api/ExWidget.md) · [ExHost API](../../refdoc/en/api/ExHost.md) · [Previous · Note 19](19_ExCallback_Dispatch_Comparison.md) · [Next · Note 21](21_ExTk_Library_Layout.md) · [Linkage measurements](../library/libexcu2-appcore-linux-x64.csv) · [Note 22 · Integrated design](22_Integrated_Design.md)

2026-12-28 · Working tree based on `b64aeb92` · Tested with GCC 13.3.0 on a Linux x86-64 host.

**Why I am changing the design** — When I started ExTk, my goal was a small library for communications and graphics on embedded devices. I had no plans to build a library on the scale of Qt. As I rapidly added common widgets, XML document handling, a screen editor, and code generation, the project grew beyond what I had expected.

The redesign should help app developers select the headers and libraries they need. Maintainers should be able to locate the code for each feature, and deployment teams should be able to identify the code and external libraries required on the device.

Today [appcore](../../../appcore/Makefile) links `libec2`, and [appdemo](../../../appdemo/Makefile) links `libex2`. [appdemo2](../../../appdemo2/Makefile) uses common widgets and links both `libexux` and `libex2`. Adding a widget to a UX app can change which libraries the app needs and the order in which it links them.

**Design of Proposal 1** — The project name is **ExTk**. Console apps link `libexcu2`. UX apps link `libexux2`, which includes the toolkit and builder runtime. To avoid name collisions, Proposal 1 suggested `ExTkWidget`, `ExTkEvent`, and `ExImageView`. The proposal kept the names and roles that the base widget, event counter, and image data type had at the time.

This note records the proposed design and test results. [Section 15](#15-design-summary) gives the final decision. [4.1. Comparison with the Qt directory layout](#41-comparison-with-the-qt-directory-layout) and [4.2. Linking the code generator only into the host tool](#42-linking-the-code-generator-only-into-the-host-tool) evaluate options for simplifying Proposal 1. Source links point to the corresponding files in the current tree. The working tree includes the communication API changes in Section 13. We tested library consolidation in a temporary copy. Common widgets and the builder runtime now use `Ex` for types and `ex` for files and free functions.

- [1. Project name and naming conventions](#1-project-name-and-naming-conventions)
- [2. Library consolidation](#2-library-consolidation)
- [3. Public headers and locations](#3-public-headers-and-locations)
- [4. Target directory layout](#4-target-directory-layout)
- [5. Makefile changes](#5-makefile-changes)
- [6. Output names and paths](#6-output-names-and-paths)
- [7. File and class renaming](#7-file-and-class-renaming)
- [8. Grouping toolkit infrastructure under extk](#8-grouping-toolkit-infrastructure-under-extk)
- [9. Renaming the ExHost family](#9-renaming-the-exhost-family)
- [10. Resolving class name collisions](#10-resolving-class-name-collisions)
- [11. Library selection by app](#11-library-selection-by-app)
- [12. Compatibility policy](#12-compatibility-policy)
- [13. ExIoHandle expiration events](#13-exiohandle-expiration-events)
- [14. Migration scope and verification](#14-migration-scope-and-verification)
- [15. Design summary](#15-design-summary)

---
## 1. Project name and naming conventions

| Item | Name or convention |
| --- | --- |
| Project name | **ExTk** |
| Library source path | `extk-1.2/libex2/` |
| Core Unit (CU) | `libexcu2` |
| User Experience (UX) | `libexux2` |
| Toolkit (TK) | Included in `libexux2`. |
| General classes and types | `Et` → `Ex` |
| Free functions, sources, and headers | `et` → `ex` |
| Graphics group | `Exgl` / `exgl` |
| Toolkit infrastructure | `ExTk` / `extk` |
| Previous API and ABI | Compatibility is not retained. |

Proposal 1 grouped sources and build rules under `excu` and `exux` in `extk-1.2/libex2/` and appended the version number `2` to public headers and libraries.

---
## 2. Library consolidation

Proposal 1 would rename `libec2` to `libexcu2` and combine the GUI features of `libex2` with the common widgets and builder runtime of `libexux` in `libexux2`. Only the source directory and aggregate build target would keep the name `libex2`. The [current build keeps three separate libraries](21_ExTk_Library_Layout.md#23-current-library-dependencies).

### 2.1. Shared sources and linkage

| Item | libexcu2 | libexux2 |
| --- | --- | --- |
| Purpose | Console, communications, and control | Display, graphics, and widgets |
| Formats | AR (`.a`) | AR (`.a`), SO (`.so`) |
| Default app linkage | AR | AR |
| Sources | `excu/` | `excu/` + `exux/` |
| `EX_CORE_ONLY` | Defined. | Undefined. |
| `-fPIC` | Omitted by default. | Enabled for SO builds. |
| Renderer | None | Cairo / EXGL |

In [ExWatch](../../../libex2/excu/exwatch.h), `EX_CORE_ONLY` controls the declarations for the GUI event loop and modal APIs. Only GUI builds store modal state and compile the [GUI loop](../../../libex2/extk/exmodal.cpp). The UX build therefore recompiles the common sources with its own settings. Embedding `libexcu2.a` in the UX library would lose that distinction.

CU ships as an archive only. This lets an executable include the core code and lets [allocation instrumentation](../../../appdemo/tests/watch_alloc.h) cover calls from the linked archive. UX also offers a shared library for use by multiple apps. When the Cairo shared library incorporates the toolkit, apps that previously used `libex2` alone must also check the ICU dependency during deployment.

### 2.2. Static and shared linkage measurements

On Linux x86-64, we linked the same `appcore` objects against a static archive and an experimental shared build of the core at the time of the review. We used GCC 13.3.0 with `-O2`, disabled LTO and allocation instrumentation, and added `-fPIC` only for the shared build. We restricted execution to logical CPUs 2–4 and used the five cases from the [comparison tool](../../../appcore/tests/compare.py). The copy used for timing skipped checks for allocation and deallocation counts. For each case, we ran one warm-up pair and measured 11 pairs, alternating the order.

| Case | Median AR throughput (items/s) | Median SO throughput (items/s) |
| --- | ---: | ---: |
| Individual posts across watches | 494,225 | 475,941 |
| Batch posts across watches | 963,503 | 958,543 |
| Batch posts on one watch | 25,374,142 | 22,434,905 |
| TCP self-test | 45,083 | 45,584 |
| UDP self-test | 81,627 | 79,582 |

The [measurements](../library/libexcu2-appcore-linux-x64.csv) show higher AR throughput in all 11 pairs for batch posts on one watch. The AR median was 13.1% higher. The SO median was slightly higher for TCP. These results do not establish an AR advantage for all communications or on i.MX8.

---
## 3. Public headers and locations

| Purpose | Current public headers | Proposed path | Proposed include directive | Proposed library |
| --- | --- | --- | --- | --- |
| Core Unit (CU) · console and communications | [excu2.h](../../../libex2/excu/excu2.h) | `extk-1.2/libex2/excu/excu2.h` | `#include <excu2.h>` | `libexcu2` |
| User Experience (UX) · display and common widgets | [extk2.h](../../../libex2/extk/extk2.h), [exux2.h](../../../libex2/exux/exux2.h) | `extk-1.2/libex2/exux/exux2.h` | `#include <exux2.h>` | `libexux2` |
| Toolkit (TK) · XML documents, projects, code generation, and hosting | [exbuilder.h](../../../libex2/exux/exbuilder.h) | `extk-1.2/libex2/exux/extk2.h` | `#include <extk2.h>` | `libexux2` |

Proposal 1 specified `<excu2.h>` for console apps, `<exux2.h>` for general UX apps, and a builder header named `extk2.h` that included `exux2.h`. The current `extk2.h` is the base toolkit header. The common widget header `exux2.h` includes `extk2.h`, and the builder header `exbuilder.h` includes `exux2.h`.

Proposal 1 used two directories, `excu/` for the console and `exux/` for the GUI. The current [build settings](../../../mkcore/config.mk#L6-L9) put `excu/` in `EXCU_INCS`, add `exgl/` and `extk/` in `EXTK_INCS`, and add `exux/` in `EXUX_INCS`.

The Linux trial of Proposal 1 used the following header search paths for `extk-1.2/appcore/` and `extk-1.2/appdemo/`, respectively.

```makefile
# CU
INCS += -I../libex2/excu

# UX / TK
INCS += -I../libex2/excu -I../libex2/exux
```

---
## 4. Target directory layout

| Path | Contents |
| --- | --- |
| `extk-1.2/libex2/excu/` | Callbacks, connections, memory, threads, watches, timers, streams, serial ports, and sockets. |
| `extk-1.2/libex2/exux/` | Windows, widgets, focus, rendering, and the common widgets and builder runtime from `libexux`. |
| `extk-1.2/libex2/tests/excu/`, `extk-1.2/libex2/tests/exux/` | Library tests for each configuration. |
| `extk-1.2/extkbldr/src/` | Editor-specific code stays here. |

The following tree shows the main files proposed in Proposal 1. The suffix `.*` groups a source file and header with the same base name. The event counter and locking code were in separate files at the time of the review. The tree groups them under `exthread.*` to match the current layout.

```text
extk-1.2/
├── Makefile
├── mkcore/
├── libex2/
│   ├── Makefile
│   ├── excu.mk
│   ├── exux.mk
│   ├── exgl.mk
│   ├── profile.mk
│   ├── excu/
│   │   ├── excu2.h
│   │   ├── excallback.*
│   │   ├── exconfig.h
│   │   ├── exdebug.*
│   │   ├── exiconv.*
│   │   ├── exlink.*
│   │   ├── exmemory.*
│   │   ├── exmodule.*
│   │   ├── exobject.*
│   │   ├── exoverlap.*
│   │   ├── explat.*
│   │   ├── explat_posix.cpp
│   │   ├── explat_w32.cpp
│   │   ├── exserial.*
│   │   ├── exsocket.*
│   │   ├── exstream.*
│   │   ├── exthread.*
│   │   ├── extimer.*
│   │   ├── extools.*
│   │   ├── exwatch.*
│   │   └── exwatch_w32.cpp
│   ├── exux/
│   │   ├── exux2.h
│   │   ├── extk2.h
│   │   ├── exapp.*
│   │   ├── exwidget.*
│   │   ├── exwindow.*
│   │   ├── exfocus.*
│   │   ├── exscreen.*
│   │   ├── excanvas.*
│   │   ├── eximage.*
│   │   ├── exrender.*
│   │   ├── excairo.*
│   │   ├── exglctx.*
│   │   ├── exgl.*
│   │   ├── exglbitmap.*
│   │   ├── exglfont.*
│   │   ├── exgltypes.h
│   │   ├── exglpack.*
│   │   ├── exglpresent.*
│   │   ├── exregion.*
│   │   ├── exbutton.*
│   │   ├── exbuttongroup.*
│   │   ├── exlayout.*
│   │   ├── exlistview.*
│   │   ├── exdialog.*
│   │   ├── exsurface.*
│   │   ├── extextfield.*
│   │   ├── extextinput.*
│   │   ├── extextlayout.*
│   │   ├── exhangulinput.*
│   │   ├── extkcore.*
│   │   ├── extkwidget.*
│   │   ├── extkwidget_p.h
│   │   ├── extkhost.*
│   │   ├── extkhost_p.h
│   │   ├── extkhost_x11.cpp
│   │   ├── extkhost_w32.cpp
│   │   ├── extkhost_none.cpp
│   │   ├── exxml.*
│   │   ├── exdoc.*
│   │   ├── exproject.*
│   │   ├── exprojectview.*
│   │   └── excodegen.*
│   └── tests/
│       ├── excu/
│       └── exux/
├── appcore/
├── appdemo/
├── appdemo2/
├── apptetris/
├── appkodi/
├── appcai/
└── extkbldr/
```

### 4.1. Comparison with the Qt directory layout

We compared the libraries and tools built from the source directories in [qtbase/src](https://github.com/qt/qtbase/blob/v6.8.0/src/CMakeLists.txt) and [qttools/src](https://github.com/qt/qttools/blob/v6.8.0/src/CMakeLists.txt) at Qt 6.8.0. Qt groups related sources even within a single library. ExTk can likewise choose the number of libraries an app links independently of the number of directories a maintainer uses to find a feature.

| Area | Qt 6.8.0 | Assessment for ExTk |
| --- | --- | --- |
| Core and display | Under `qtbase/src/`, `corelib/`, `gui/`, and `widgets/` build Core, Gui, and Widgets, respectively. | Keep the boundary between `excu/` and `exux/`. Console builds stay free of display dependencies, and a UX app selects one library. |
| Widget sources | [Widgets](https://github.com/qt/qtbase/blob/v6.8.0/src/widgets/CMakeLists.txt) builds layouts from `kernel/`, buttons from `widgets/`, and list views from `itemviews/` into one module. | Keep public headers in `exux/`. Consider one level of internal directories for files that change together, such as drawing (`render/`), common widgets (`widgets/`), and XML documents and projects (`xml/`). |
| Development tools and runtime code | Under `qtbase/src/tools/`, [uic](https://github.com/qt/qtbase/blob/v6.8.0/src/tools/uic/CMakeLists.txt) generates code. Under `qttools/src/`, the `designer/` editor and [UiTools](https://github.com/qt/qttools/blob/v6.8.0/src/uitools/CMakeLists.txt), which loads UIs at runtime, have separate directories. | Keep [ExDoc](../../../libex2/exux/exdoc.h) and [ExProjectView](../../../libex2/exux/exprojectview.h) in UX so devices can load XML and switch screens. Decide separately whether devices need [excodegen.cpp](../../../libex2/exux/excodegen.cpp), which generates C++ source. |

At the time of the review, the separate `libex2` and `libexux` source directories under `extk-1.2/` contained 87 and 55 top-level `.cpp` and `.h` files, respectively. The count excludes subdirectories and tests. Subtracting the 36 CU files at the time left 106 files on the UX side. With the event counter and locking code now in `exthread.*`, the [SDK file list](../../../libex2/core_sdk.py) contains 34 CU source and header files. Even after combining the original base and common widget headers, about 100 files would share one directory. The two-library design fits ExTk. We recommend grouping the internal files that maintainers consult together when changing a feature.

### 4.2. Linking the code generator only into the host tool

We built the X11 Cairo release configuration (`-O2`, `-fPIC`) with GCC 13.3.0 on a Linux x86-64 host. We used the same object files from before the rename and compared file sizes after `strip --strip-unneeded`. The totals cover only the ExTk shared libraries. They exclude the app, system libraries, and memory used at runtime.

| Configuration | Size of ExTk shared libraries deployed to the device |
| --- | ---: |
| App using only the original `libex2` | 431,808 bytes |
| App using both `libex2` and `libexux` | 1,202,384 bytes |
| Combined SO with all objects from both libraries | 1,161,792 bytes |
| Combined SO with `etcodegen.o` linked only into `extkbldr` | 1,100,096 bytes |

For apps that previously used both libraries, consolidation saved 40,592 bytes. For apps that used only `libex2`, deploying the same combined SO added 729,984 bytes. Counting the files an app links gives an incomplete picture of the storage it needs.

Linking `etcodegen.o` only into the host tool saved another 61,696 bytes in the combined SO. We used this build of `extkbldr` to generate code from [demo.xml](../../../extkbldr/ui/demo.xml) and [settings-demo.xml](../../../extkbldr/ui/settings-project/settings-demo.xml). We linked the generated code against the SO without the generator object. Both the [screen test](../../../extkbldr/test/gen_main.cpp) and the [project test](../../../extkbldr/test/project_main.cpp) passed in a headless environment. The ICU dependency remained unchanged.

The trial considered linking the generator only into `extkbldr` for devices that do not generate C++ code. In the current build, [excodegen.cpp](../../../libex2/exux/excodegen.cpp) is part of `libexux`. The builder API is available from [exbuilder.h](../../../libex2/exux/exbuilder.h). The measurements isolated one generator object. Deployment sizes still need verification for each app on the target board.

---
## 5. Makefile changes

Proposal 1 would have the [library Makefile](../../../libex2/Makefile) select the two configurations and rename [core.mk](../../../libex2/core.mk) to `excu.mk`. It would combine the build rules from [target-ar](../../../libex2/target-ar/Makefile), [target-so](../../../libex2/target-so/Makefile), and [libexux](../../../libex2/exux/Makefile) in `exux.mk`, remove the three build directories, and keep [exgl.mk](../../../libex2/exgl.mk) and [profile.mk](../../../libex2/profile.mk). The current layout retains `target-ar/` and `target-so/` and places the `libexux` build rules and tests in `extk-1.2/libex2/exux/`.

The first proposal listed the following GNU Make targets for `extk-1.2/` on a Linux host. Apps used static linking by default. See the [appdemo build guide](../../../appdemo/EXGL.en.md) for current build instructions.

| Command | Build scope |
| --- | --- |
| `make libex2` | Build CU and UX together. |
| `make libexcu2` | Build only the CU static archive. |
| `make libexux2` | Build the UX static archive and shared library. |
| `make libexux2-ar`, `make libexux2-so` | Select only the static or shared UX library. |

The first proposal allowed builds with Cairo, EXGL, or both for fb0 (`CONF_X11=n`) and X11 (`CONF_X11=y`). At the time, EXGL supported buttons, button groups, layouts, and list views. XML and the builder runtime used the Cairo configuration.

---
## 6. Output names and paths

The [common build settings](../../../mkcore/config.mk) retain `CONF_SDK`, `RELEASE_BUILD`, and `OUTDIR`. The default output directories are `extk-1.2/out/dbg/` for debug builds and `extk-1.2/out/rel/` for release builds. Linux x86-64 examples from Proposal 1 include `libexcu2_linux_x64.a`, `libexux2_fb0_x64.a`, `libexux2_x11_x64.so`, and `libexux2_x11_x64_exgl.so`. App filenames end in `_a.bin` for static linking and `.bin` for shared linking.

Proposal 1 separated objects by CU or UX, display configuration, renderer, and linkage. The example shows the X11 configuration from the Linux x86-64 debug build at the time. See [Note 21, Section 6](21_ExTk_Library_Layout.md#6-output-names-and-paths) for current outputs and app suffixes.

```text
extk-1.2/out/dbg/
├── libex2/
│   ├── excu_linux_x64/
│   ├── exux_x11_x64_ar/
│   ├── exux_x11_x64_so/
│   ├── exux_x11_x64_exgl_ar/
│   └── exux_x11_x64_exgl_so/
├── libexcu2_linux_x64.a
├── libexux2_fb0_x64.a
├── libexux2_fb0_x64.so
├── libexux2_fb0_x64_exgl.a
├── libexux2_fb0_x64_exgl.so
├── libexux2_x11_x64.a
├── libexux2_x11_x64.so
├── libexux2_x11_x64_exgl.a
└── libexux2_x11_x64_exgl.so
```

---
## 7. File and class renaming

Proposal 1 specified `ex` for files and free functions, `Ex` for classes and types, `exgl` and `Exgl` for graphics modules, and `extk` and `ExTk` for toolkit infrastructure.

The tables below show the names before and after the change. The suffix `.*` covers both the source and header. Sections 8–10 compare the proposed names with the current names where they differ.

### 7.1. General widgets

| Previous files | Current files | Previous type | Current type |
| --- | --- | --- | --- |
| `etbutton.*` | `exbutton.*` | `EtButton` | `ExButton` |
| `etbuttongroup.*` | `exbuttongroup.*` | `EtButtonGroup` | `ExButtonGroup` |
| `etlayout.*` | `exlayout.*` | `EtLayout` | `ExLayout` |
| `etlistview.*` | `exlistview.*` | `EtListView` | `ExListView` |
| `etdialog.*` | `exdialog.*` | `EtDialog` | `ExDialog` |
| `etsurface.*` | `exsurface.*` | `EtSurface` | `ExSurface` |
| `ettextfield.*` | `extextfield.*` | `EtTextField` | `ExTextField` |
| `ettextinput.*` | `extextinput.*` | `EtTextInput` | `ExTextInput` |
| `ettextlayout.*` | `extextlayout.*` | `EtTextLayout` | `ExTextLayout` |
| `ethangulinput.*` | `exhangulinput.*` | `EtHangulInput` | `ExHangulInput` |

The private headers `etlabel_p.h` and `etlist_p.h` are now `exlabel_p.h` and `exlist_p.h`, respectively.

### 7.2. XML and the builder runtime

| Previous files | Current files | Previous type | Current type |
| --- | --- | --- | --- |
| `etxml.*` | `exxml.*` | `EtXml` | `ExXml` |
| `etxmlsurface.*` | `exxmlsurface.*` | `EtXmlSurface` | `ExXmlSurface` |
| `etxmldialog.*` | `exxmldialog.*` | `EtXmlDialog` | `ExXmlDialog` |
| `etxmllistview.*` | `exxmllistview.*` | `EtXmlListView` | `ExXmlListView` |
| `etdoc.*` | `exdoc.*` | `EtDoc` | `ExDoc` |
| `etproject.*` | `exproject.*` | `EtProject` | `ExProject` |
| `etprojectview.*` | `exprojectview.*` | `EtProjectView` | `ExProjectView` |
| `etcodegen.*` | `excodegen.*` | `EtCodegen` | `ExCodegen` |

A button created directly in C++ uses `ExButton`. The XML `<Button>` tag creates an `ExXmlButton`. The host passes mouse button and wheel input in `ExHostButton`.

### 7.3. Other types and free functions

| Previous name | Current name |
| --- | --- |
| `EtKey` | `ExKey` |
| `EtKeyCode` | `ExKeyCode` |
| `EtClass` | `ExClass` |
| `EtType` | `ExType` |
| `EtValue` | `ExValue` |
| `EtProp` | `ExProp` |
| `EtTheme` | `ExTheme` |
| `EtRes` | `ExRes` |
| `EtRegistry` | `ExRegistry` |
| `EtXmlButton` | `ExXmlButton` |
| `etFileExists()` | `exFileExists()` |
| `etJoinPath()` | `ExPath::join()` |
| `etAppInit()` | `ExHost::init()` |

Console and GUI apps share the path and file functions declared in [explat.h](../../../libex2/excu/explat.h). In `excu/`, `explat.cpp` implements the shared logic. The build adds `explat_posix.cpp` or `explat_w32.cpp` according to the operating system. [ExHost::init()](../../../libex2/exux/exhost.h) initializes the app with platform-specific arguments, and [exWriteTextFile()](../../../libex2/exux/exproject.h) saves a single file.

---
## 8. Grouping toolkit infrastructure under extk

Proposal 1 grouped toolkit infrastructure under `extk`. These files now start with `ex` and use include guards that match the filename, as in `__exhost_h__`. The `exwidget.*` files retain their names.

| Previous files | Files in Proposal 1 | Current files | Role |
| --- | --- | --- | --- |
| `etcore.*` | `extkcore.*` | `excore.*` | Types, properties, class registration, resources, and themes |
| `etwidget.*` | `extkwidget.*` | `exbasic.*` | Toolkit widget base class and standard widgets |
| `etwidget_p.h` | `extkwidget_p.h` | `exbasic_p.h` | Private widget implementation |
| `ethost.*` | `extkhost.*` | `exhost.*` | Runtime, windows, and event loop |
| `ethost_p.h` | `extkhost_p.h` | `exhost_p.h` | Private host implementation |
| `ethost_x11.cpp` | `extkhost_x11.cpp` | `exhost_x11.cpp` | X11 |
| `ethost_w32.cpp` | `extkhost_w32.cpp` | `exhost_w32.cpp` | Win32 |
| `ethost_none.cpp` | `extkhost_none.cpp` | `exhost_none.cpp` | Headless |

---
## 9. Renaming the ExHost family

[ExHost](../../../libex2/exux/exhost.h) manages application startup, the window and canvas, and the GUI event loop. [ExScreen](../../../libex2/exux/exbasic.h) is the root widget of an XML document. Proposal 1 renamed `EtHost` to `ExTkHost` and shortened `EtHostXXX` to `ExTkXXX`. The current names retain `Host`.

| Previous names | Proposal 1 | Current names | Purpose |
| --- | --- | --- | --- |
| `EtHost`, `EtHost::Platform` | `ExTkHost`, `ExTkHost::Platform` | `ExHost`, `ExHost::Platform` | Host and platform-specific state |
| `EtHostWindow` | `ExTkWindow` | `ExHostWindow` | Internal subclass of `ExWindow` |
| `EtHostKey`, `EtHostButton` | `ExTkKey`, `ExTkButton` | `ExHostKey`, `ExHostButton` | `onKey`, `onButton` |
| `EtHostPoint`, `EtHostClose` | `ExTkPoint`, `ExTkClose` | `ExHostPoint`, `ExHostClose` | `onPointerDown`, `onCloseRequest` |
| `EtHostFrame`, `EtHostSize` | `ExTkFrame`, `ExTkSize` | `ExHostFrame`, `ExHostSize` | `onFrame`, `onResize` |

We renamed `EtKey` to `ExKey`. The current `ExHostKey`, called `ExTkKey` in Proposal 1, carries a read-only reference to `ExKey` and a `consumed` flag indicating whether the receiver handled the key.

| General type | Host type in Proposal 1 | Distinct roles |
| --- | --- | --- |
| `ExButton` | `ExTkButton` | Button widget and mouse button or wheel input |
| `ExKey` | `ExTkKey` | Key data and an input argument that tracks consumption |
| `ExPoint` | `ExTkPoint` | Coordinates and the pointer-down position |
| `ExSize` | `ExTkSize` | Dimensions and a resize notification |
| `ExWindow` | `ExTkWindow` | Base window class and the host-specific subclass |

---
## 10. Resolving class name collisions

At the time of the review, the toolkit used the prefix `Et` followed by `Widget`, `Event`, or `Image`. Changing the prefix to `Ex` would have caused collisions with the base widget, event counter, and image data type. At the time, `ExEvent` named the event counter. Today `ExEvCnt` counts notifications between threads, and `ExEvent` identifies the widget event enumeration.

| Current toolkit type | Current base type | Toolkit name in Proposal 1 | Distinct roles |
| --- | --- | --- | --- |
| [ExBasic](../../../libex2/exux/exbasic.h) | [ExWidget](../../../libex2/extk/exwidget.h) | **`ExTkWidget`** | Derives from `ExWidget` and adds property queries, ID lookup, and named events. |
| [ExEvent](../../../libex2/exux/excore.h#L59-L65) | [ExEvCnt](../../../libex2/excu/exthread.h#L21-L51) | **`ExTkEvent`** | Enumerates `Click`, `Change`, `Press`, and `Release`. `ExEvCnt` counts notifications between threads. |
| [ExLabel](../../../libex2/exux/exbasic.h#L212-L242) | [ExImage](../../../libex2/extk/eximage.h) | **`ExImageView`** | `ExImage` manages image data. `ExLabel` draws images and text, and `ExButton` inherits both features. |

Proposal 1 kept the XML tag `<Image>` and proposed `ExImageView` and `ExTkEvent::Click` for generated code. The current registry maps `<Image>` to [ExLabel::createImage()](../../../libex2/exux/exbasic.cpp#L566-L578) and `<Label>` to [ExLabel::create()](../../../libex2/exux/exbasic.cpp#L628-L634). The XML attribute remains `onClick`. The [code generator](../../../libex2/exux/excodegen.cpp#L121-L124) writes the string `ExEvent::Click` returned by [exEventCpp()](../../../libex2/exux/excore.cpp#L36-L47).

Proposal 1 used the inheritance chain `ExWidget` → `ExTkWidget` → `ExImageView`. In the [current implementation](../../../libex2/exux/exbasic.h), the C++ button follows `ExWidget` → `ExBasic` → `ExLabel` → [ExButton](../../../libex2/exux/exbutton.h). XML `<Button>` creates an `ExXmlButton` that derives directly from `ExBasic`.

---
## 11. Library selection by app

| App | Current linkage | Linkage in Proposal 1 |
| --- | --- | --- |
| [appcore](../../../appcore/Makefile) | `libec2` | `libexcu2` |
| [appdemo](../../../appdemo/Makefile) | `libex2` | `libexux2` |
| [appdemo2](../../../appdemo2/Makefile) | `libexux` + `libex2` | `libexux2` |
| [apptetris](../../../apptetris/Makefile) | `libexux` + `libex2` | `libexux2` |
| [appkodi](../../../appkodi/Makefile) | `libexux` + `libex2` | `libexux2` |
| [appcai](../../../appcai/Makefile) | `libexux` + `libex2` | `libexux2` |
| [extkbldr](../../../extkbldr/Makefile) | `libexux` + `libex2` | `libexux2` |

---
## 12. Compatibility policy

The migration drops compatibility with the previous API and ABI. It provides no aliases for old types, forwarding headers, wrapper functions, library symlinks, or legacy build targets. Rebuild apps and libraries with the same headers and settings. Update header discovery, emitted type names, and link rules in the [screen code generator](../../../libex2/exux/excodegen.cpp) and [project generator](../../../extkbldr/src/projectgen.cpp). Update names directly in user code that the builder preserves.

---
## 13. ExIoHandle expiration events

The working tree includes these changes in [ExIoHandle](../../refdoc/en/api/ExIoHandle.md#setexpiretime) and the [stream tests](../../../appdemo/tests/stream_fixed.cpp). The event value `0x80U` and timer behavior stay the same.

| Previous name | New name |
| --- | --- |
| `ReceiveTimeout` | `Expired` |
| `setReceiveTimeout()` | `setExpireTime()` |
| `getReceiveTimeout()` | `getExpireTime()` |
| `markValidReceive()` | `refresh()` |

| Operation | I/O inactivity | Expiration |
| --- | --- | --- |
| Set | `setWaitTimeout()` | `setExpireTime()` |
| Query | `getWaitTimeout()` | `getExpireTime()` |
| Restart | `touch()` | `refresh()` |
| Event | `Timeout` | `Expired` |

The library calls `touch()` on actual I/O or a connection. After validating input, the app calls `refresh()` to restart only the expiration interval. Without a refresh, `Expired` repeats at the same interval even while data moves. Both settings survive reopening the handle. Setting either interval to zero disables only that check.

[ExIoHandle::dispatchWait()](../../../libex2/excu/exstream.cpp) uses one timer for both deadlines. If the deadlines coincide and both are due, it delivers `Expired` first. Each invocation handles one event and schedules the next deadline before invoking the callback, since the receiver may close the handle or destroy the object.

---
## 14. Migration scope and verification

### 14.1. Build and documentation updates

| Area | Items to check |
| --- | --- |
| Build rules | GNU Make, `mkcore/`, Linux fb0 and X11 builds, and i.MX8 cross-builds |
| Windows | Visual Studio 2022 and 2026 projects and MSYS2 MINGW64 builds |
| Development environment | VS Code build and debug settings |
| Deployment and SDK | Input paths and output names in the [deployment script](../../../mkcore/deploy.sh) and [SDK generator](../../../libex2/core_sdk.py) |
| Apps and builder | Code generation, generated project Makefiles, and app and library regression tests |
| Documentation | Korean and English READMEs, design documents, API references and indexes, development notes, introductory articles, and repository development and writing guidelines |

### 14.2. Test results and remaining work

| Area | Results and remaining work |
| --- | --- |
| Library consolidation test | Before renaming types, we combined existing object files on the Linux host. Cairo and EXGL passed static and shared linking and widget tests in both fb0 and X11 configurations. |
| Type migration test | In a temporary copy, we applied the three collision resolutions and renamed the host and general types. Static Cairo builds for fb0 and X11 passed library regression tests and generated code tests for a [single screen](../../../extkbldr/test/gen_main.cpp), [widgets](../../../extkbldr/test/widgets_main.cpp), and a [project](../../../extkbldr/test/project_main.cpp). |

The combined library in Proposal 1 and the current build use different link targets. See the [library boundary tests](../../../appdemo/tests/library_links.sh) for current linkage and the [editor tests](../../../extkbldr/Makefile) for the generated project build procedure.

The Proposal 1 tests used memory canvases and headless execution on the Linux host. They excluded native X11 window input, Windows execution, i.MX8 cross-compilation, and display and touch input on the board.

---
## 15. Design summary

The table summarizes Proposal 1. See [Section 11](#11-library-selection-by-app) and [Note 22](22_Integrated_Design.md) for the current libraries linked by each app.

| Item | CU | UX | TK |
| --- | --- | --- | --- |
| Meaning | Core Unit | User Experience | Toolkit |
| Project | ExTk | ExTk | ExTk |
| Library | `libexcu2` | `libexux2` | `libexux2` |
| Public header | `excu2.h` | `exux2.h` | `extk2.h` |
| Source directory | `excu/` | `exux/` | `exux/` |
| Build rules | `excu.mk` | `exux.mk` | `exux.mk` |
| Class prefix | `Ex` | `Ex`, `Exgl` | `Ex`, `ExTk` |
| File prefix | `ex` | `ex`, `exgl` | `ex`, `extk` |
| Linkage | AR | AR / SO | AR / SO |
| Legacy compatibility | None | None | None |

**Final decision** — We rejected the library merger in Proposal 1 because it conflicted with the goal of keeping the toolkit lightweight. Today `appdemo` links only `libex2`, and apps that use common widgets link both `libexux` and `libex2`.
