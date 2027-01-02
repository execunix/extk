# ExTk library design changes (Proposal 2)

[한국어](../21_ExTk_Library_Layout.md)

[Development notes](README.md) · [ExWidget API](../../refdoc/en/api/ExWidget.md) · [ExHost API](../../refdoc/en/api/ExHost.md) · [Previous · Note 20](20_ExTk_Library_Design.md) · [Note 22 · Integrated design](22_Integrated_Design.md)

2026-12-28 · Working tree based on `b64aeb92` · Tested with GCC 13.3.0 on a Linux x86-64 host.

We rejected [Proposal 1](20_ExTk_Library_Design.md#15-design-summary) because it did not meet the lightweight toolkit goal. The first trial of Proposal 2 split the sources into four directories, but `appdemo` still used the same UX library as apps with extended widgets. This review defines the base library by asking **whether `appdemo` can build without the extension layer**.

**Current implementation** — `appcore` links `libec2` statically. `appdemo` builds with `libex2` alone. Apps using common widgets and the builder link both `libexux` and `libex2`. Devices that need only the base toolkit can omit the extended widgets and XML runtime.

The implementation uses the four source directories and [public headers](#3-public-headers-and-locations) from Proposal 2. Apps select their [drawing configuration](#8-build-scope-by-renderer). The trial copy used the library names `libexcu2`, `libextk2`, and `libexux2` and the `Exux` prefix. The base class for standard widgets is now `ExBasic`. Extended widgets and the builder runtime also use `Ex` and `ex`.

- [1. Project name and naming conventions](#1-project-name-and-naming-conventions)
- [2. Library composition and linkage](#2-library-composition-and-linkage)
  - [2.3. Current library dependencies](#23-current-library-dependencies)
- [3. Public headers and locations](#3-public-headers-and-locations)
- [4. Directory layout](#4-directory-layout)
- [5. Makefile changes](#5-makefile-changes)
- [6. Output names and paths](#6-output-names-and-paths)
- [7. File and class renaming](#7-file-and-class-renaming)
- [8. Build scope by renderer](#8-build-scope-by-renderer)
- [9. Renaming the ExHost family](#9-renaming-the-exhost-family)
- [10. Resolving class name collisions](#10-resolving-class-name-collisions)
- [11. Library selection by app](#11-library-selection-by-app)
- [12. Compatibility policy](#12-compatibility-policy)
- [13. Deployment size comparison](#13-deployment-size-comparison)
- [14. Migration scope and verification](#14-migration-scope-and-verification)
- [15. Design summary](#15-design-summary)

---
## 1. Project name and naming conventions

The project name is **ExTk**. Keep four source directories under `extk-1.2/libex2/`. The table lists the prefixes that Proposal 2 suggested for each directory. See [Section 7.2](#72-extended-widgets-and-builder-runtime) for the current names in `exux/`.

| Directory | Role | Types | Files and free functions | Examples |
| --- | --- | --- | --- | --- |
| `excu/` | Console unit and shared infrastructure | `Ex` | `ex` | `ExWatch`, `exwatch.h` |
| `exgl/` | Graphics engine | `Exgl` | `exgl` | `ExglPattern`, `exglpattern.h` |
| `extk/` | Base toolkit | `Ex` | `ex` | `ExWidget`, `exwidget.h` |
| `exux/` | Extended widgets and builder runtime | `Exux` | `exux` | `ExuxWidget`, `exuxwidget.h` |

Proposal 2 appended the version number `2` to the names of all three libraries and their public headers. The console core is `libec2`, and the GUI core is `libex2`. The common widget library `libexux` uses the sources in `exux/` and provides the public header `exux2.h`. EXGL C++ types start with `Exgl`. The base toolkit, standard widgets, and builder use `Ex` for types.

---
## 2. Library composition and linkage

### 2.1. Boundaries of the three libraries

Proposal 2 called for each app to link a single toolkit library. [Section 11](#11-library-selection-by-app) compares the proposal with the current link targets.

```text
libexcu2 = excu                              (EX_CORE_ONLY)
libextk2 = excu + exgl + extk                (GUI)
libexux2 = libextk2 + exux                   (GUI + UX)
```

Here `+` identifies the implementations included in each trial build. Under Proposal 2, each app selected one ExTk library and linked system libraries and external packages as needed.

| Item | `libexcu2` | `libextk2` | `libexux2` |
| --- | --- | --- | --- |
| Reference apps | `appcore` | `appdemo` | `appdemo2` and others |
| Proposed formats | AR (`.a`) | AR / SO (`.a`, `.so`) | AR / SO (`.a`, `.so`) |
| `EX_CORE_ONLY` | Defined | Undefined | Undefined |
| Graphics | None | Built-in EXGL, optional Cairo | EXGL by default for extended widgets |

The GUI event loop and modal declarations in [ExWatch](../../../libex2/excu/exwatch.h) depend on `EX_CORE_ONLY`. Compile the shared sources in `excu/` separately for console and GUI. Embedding the console archive `libexcu2.a` in a GUI build would give the GUI an incompatible implementation.

### 2.2. Reusing the base implementation

The trial reused the same TK objects in both GUI libraries for a given renderer and build configuration. The UX static library contains the TK and UX objects in one archive. The UX shared library also links both sets of objects, so it can run without a separate installation of `libextk2.so`.

Linking both GUI libraries into one process would duplicate implementations of `ExWatch` and global state. Installing both shared libraries on one device also duplicates the base code on disk. For devices running both base and extended apps, review the deployment options in [Section 13](#13-deployment-size-comparison).

### 2.3. Current library dependencies

![Sources for libec2 in appcore and libex2 in GUI apps, with libexux depending on libex2](img/21-01-library-links.svg)

[View the original figure](img/21-01-library-links.svg)

The horizontal arrows lead from each app to its library and source directories. The vertical arrow shows that `libexux` depends on `libex2`. `appdemo2` includes `<exux2.h>`, and `extkbldr` includes `<exbuilder.h>`. Each app links the GUI core once.

- **Console and GUI** — The [console core](../../../libex2/core.mk) compiles `excu/` with `EX_CORE_ONLY` defined. The GUI core compiles `excu/` again without this definition and adds `exgl/` and `extk/`. Only the GUI build includes the [modal loop](../../../libex2/extk/exmodal.cpp) and [window message queue](../../../libex2/extk/exmessage.h).
- **Static linking** — The [widget archive](../../../libex2/exux/Makefile) contains only objects built from `exux/`. The build requires `libex2` as a prerequisite. The app links it after `libexux`.
- **Shared linking** — The `libexux` SO depends on the `libex2` SO for the same display configuration and architecture. Deploy only `libex2` for `appdemo`, which uses base widgets, and both SOs for `appdemo2`, which also uses common widgets. The combined SO sizes in [Section 13](#13-deployment-size-comparison) came from the temporary build.

---
## 3. Public headers and locations

| Purpose | Current public header | Current path | App include |
| --- | --- | --- | --- |
| CU | [excu2.h](../../../libex2/excu/excu2.h) | `extk-1.2/libex2/excu/excu2.h` | `<excu2.h>` |
| TK | [extk2.h](../../../libex2/extk/extk2.h) | `extk-1.2/libex2/extk/extk2.h` | `<extk2.h>` |
| UX | [exux2.h](../../../libex2/exux/exux2.h) | `extk-1.2/libex2/exux/exux2.h` | `<exux2.h>` |
| Builder runtime | [exbuilder.h](../../../libex2/exux/exbuilder.h) | `extk-1.2/libex2/exux/exbuilder.h` | `<exbuilder.h>` |

The base toolkit header `extk2.h` exposes `ExDrawFunc` and `ExFlushFunc` from [excbfunc.h](../../../libex2/extk/excbfunc.h). The common widget header `exux2.h` includes `extk2.h`. The builder header `exbuilder.h` includes `exux2.h` and adds declarations for XML documents, projects, code generation, and hosting. The base header does not include `exux2.h`.

The [build settings](../../../mkcore/config.mk) put only `excu/` in `EXCU_INCS`. `EXTK_INCS` adds `exgl/` and `extk/`, and `EXUX_INCS` adds `exux/` to that set. Since `appdemo` uses only `EXTK_INCS` for these directories, accidental includes of common widget headers surface at compile time.

---
## 4. Directory layout

We used the [core SDK list](../../../libex2/core_sdk.py) to place console sources in `excu/`, EXGL graphics code in `exgl/`, and the remaining base toolkit sources in `extk/`. We put common widgets and the builder runtime in `exux/`. [exgl/exgltypes.h](../../../libex2/exgl/exgltypes.h) defines the `ExglText` struct and its static alignment functions. [exux/extextlayout.h](../../../libex2/exux/extextlayout.h) declares `ExTextLayout` for single-line layout and the grapheme boundary and NFC normalization functions. [exux/extextlayout.cpp](../../../libex2/exux/extextlayout.cpp) implements this class and the functions. [exux/extextblock.cpp](../../../libex2/exux/extextblock.cpp) implements paragraph layout and bidirectional caret positioning for `ExTextLayout::Block`.

| Directory | `.cpp` | `.h` | Total |
| --- | ---: | ---: | ---: |
| `excu/` | 19 | 21 | 40 |
| `exgl/` | 8 | 9 | 17 |
| `extk/` | 19 | 18 | 37 |
| `exux/` | 30 | 38 | 68 |
| **Total** | **76** | **86** | **162** |

The original review counted 137 files after merging the region implementation and removing `expackpush.h` and `expackpop.h`. The table counts the files now in the four source directories. It includes platform-specific sources and excludes tests and build rules. The tree below shows the current source layout. [exthread.h](../../../libex2/excu/exthread.h) declares `ExEvCnt`, `ExMutex`, and `ExAutoLock`. [exmodal.cpp](../../../libex2/extk/exmodal.cpp) handles GUI modal loops. The current entry headers are `excu/excu2.h`, `extk/extk2.h`, `exux/exux2.h`, and `exux/exbuilder.h`. The `libexux` [Makefile](../../../libex2/exux/Makefile), [tests](../../../libex2/exux/tests/), and [guide](../../../libex2/exux/README.en.md) are now also in `extk-1.2/libex2/exux/`.

```text
extk-1.2/
└── libex2/
    ├── Makefile
    ├── core.mk
    ├── core_sdk.py
    ├── exgl.mk
    ├── profile.mk
    ├── target-ar/Makefile
    ├── target-so/Makefile
    ├── excu/
    │   ├── excallback.*
    │   ├── excompat.h
    │   ├── exconfig.h
    │   ├── excu2.h
    │   ├── exdebug.*
    │   ├── exiconv.*
    │   ├── exlink.*
    │   ├── exmacro.h
    │   ├── exmemory.*
    │   ├── exmodule.*
    │   ├── exobject.*
    │   ├── exoverlap.*
    │   ├── explat.*
    │   ├── explat_posix.cpp
    │   ├── explat_w32.cpp
    │   ├── exserial.*
    │   ├── exsocket.*
    │   ├── exstream.*
    │   ├── exthread.*
    │   ├── extimer.*
    │   ├── extools.*
    │   ├── extypes.h
    │   ├── exwatch.*
    │   └── exwatch_w32.cpp
    ├── exgl/
    │   ├── exgl.*
    │   ├── exglbitmap.*
    │   ├── exglblend.h
    │   ├── exglctx.*
    │   ├── exglfont.*
    │   ├── exglpack.*
    │   ├── exglpath.cpp
    │   ├── exglpattern.*
    │   ├── exglpixel.h
    │   ├── exglpresent.*
    │   ├── exglraster.cpp
    │   ├── exglsurface.*
    │   └── exgltypes.h
    ├── extk/
    │   ├── exapp.*
    │   ├── excanvas.*
    │   ├── excbfunc.h
    │   ├── exfocus.*
    │   ├── exgdiobj.*
    │   ├── exgeomet.*
    │   ├── exim-io-bmp.cpp
    │   ├── exim-io-gif.cpp
    │   ├── exim-io-jpg.cpp
    │   ├── exim-io-png.cpp
    │   ├── exim-io-tiff.cpp
    │   ├── exim-io.h
    │   ├── exim-lzw.h
    │   ├── eximage.*
    │   ├── exmessage.*
    │   ├── exmodal.*
    │   ├── exregion.*
    │   ├── exrender.*
    │   ├── exscreen.*
    │   ├── extk2.h
    │   ├── exwidget.*
    │   ├── exwindow.*
    │   └── exwproc.*
    └── exux/
        ├── Makefile
        ├── README.md
        ├── tests/
        ├── exbasic.*
        ├── exbasic_p.h
        ├── exbuilder.h
        ├── exbutton.*
        ├── exbuttongroup.*
        ├── exclipboard.*
        ├── exclipboard_p.h
        ├── excodegen.*
        ├── excodegen_p.h
        ├── excore.*
        ├── exdialog.*
        ├── exdoc.*
        ├── exdoc_p.h
        ├── exhangulinput.*
        ├── exhanshape.*
        ├── exhost.*
        ├── exhost_none.cpp
        ├── exhost_p.h
        ├── exhost_w32.cpp
        ├── exhost_x11.cpp
        ├── exlabel_p.h
        ├── exlayout.*
        ├── exlist_p.h
        ├── exlistview.*
        ├── exproject.*
        ├── exproject_p.h
        ├── exprojectview.*
        ├── exsurface.*
        ├── extemplatenotice_p.h
        ├── extextblock.cpp
        ├── extextdocument.*
        ├── extextdraw_p.h
        ├── extexteditor.*
        ├── extextfield.*
        ├── extextinput.*
        ├── extextlayout.*
        ├── extextlayout_p.h
        ├── extextsearch.cpp
        ├── exux2.h
        ├── exxml.*
        ├── exxmldialog.*
        ├── exxmllistview.*
        └── exxmlsurface.*
```

---
## 5. Makefile changes

Proposal 2 would have used the `libex2` target in the [top-level Makefile](../../../Makefile) to select among three libraries. The table compares the proposed targets with current commands run from `extk-1.2/` on a Linux host.

`make libex2` builds only the GUI core. Running `make -C libex2` in the [library directory](../../../libex2/Makefile) also builds the console core. `make libexux` builds the GUI core first.

| Proposed target | Current command | Current build scope |
| --- | --- | --- |
| `libexcu2` | `make libec2` | Console archive built with [core.mk](../../../libex2/core.mk) |
| `libextk2` | `make libex2` | [Static](../../../libex2/target-ar/Makefile) and [shared](../../../libex2/target-so/Makefile) GUI core libraries |
| `libexux2` | `make libexux` | Static and shared [widget libraries](../../../libex2/exux/Makefile) that depend on the GUI core |

[exgl.mk](../../../libex2/exgl.mk) and [profile.mk](../../../libex2/profile.mk) manage graphics settings and compiler options. The build also applies `CONF_X11`, `CONF_SDK`, `RELEASE_BUILD`, and `OUTDIR`. Use `make -C libex2/exux CONF_X11=n test` for fb0 widgets and `test-cairo` with the same settings to test a Cairo client alongside the EXGL libraries.

`make sdk-core` creates the [core source SDK](../../../libex2/SDK.en.md) at `extk-1.2/pkg/sdk/libec2.zip` by default. The [generator](../../../libex2/core_sdk.py) checks the Linux and Windows source list against `core.mk` and records file sizes, hashes, and notices in `REVIEW.json`. The package includes build rules, headless tests, and guides. It excludes GUI sources and binaries.

---
## 6. Output names and paths

The [common settings](../../../mkcore/config.mk) place debug builds in `extk-1.2/out/dbg/` and release builds in `extk-1.2/out/rel/`. The following Linux x86-64 example shows the separate Cairo and EXGL GUI libraries tested in Proposal 2.

```text
extk-1.2/out/dbg/
├── libexcu2_linux_x64.a
├── libextk2_x11_x64_exgl.a
├── libextk2_x11_x64_exgl.so
├── libextk2_x11_x64.a
├── libextk2_x11_x64.so
├── libexux2_x11_x64.a
└── libexux2_x11_x64.so
```

Both current X11 builds of `appdemo` use the same `libex2_x11_x64.a` or `libex2_x11_x64.so`. The statically linked executables are `appdemo_x11_x64_exgl_a.bin` for EXGL and `appdemo_x11_x64_a.bin` for Cairo. Shared builds omit `_a` before `.bin`.

The current widget outputs are `libexux_x11_x64.a` and `libexux_x11_x64.so`. The console archive `libec2_linux_x64.a` has no display suffix. Both debug and release builds use the specified `OUTDIR`, so use different paths to retain both builds.

---
## 7. File and class renaming

### 7.1. Base toolkit and graphics engine

Toolkit types use the `Ex` prefix and EXGL types use `Exgl`. Global and shared internal functions use the prefix for their module, such as `exFileExists()` to check whether a file exists and `exglBitmapBlit()` to copy an image region. File-local helpers belong in anonymous namespaces.

| Type or function | File |
| --- | --- |
| `ExModule::max_path`, `ExModule::init()`, `ExModule::fini()`, `ExModule::getName()`, `ExModule::getPath()`, `ExModule::getFullPath()` | `excu/exmodule.h` |
| `ExPath::join()`, `exFileExists()` | `excu/explat.h` |
| `ExHost::init()` | `exux/exhost.h` |
| `exWriteTextFile()` | `exux/exproject.h` |
| `ExWidget`, `ExWindow` | `extk/exwidget.h`, `extk/exwindow.h` |
| `ExglCtx` | `exgl/exglctx.h` |
| `ExglMatrix` | `exgl/exglmatrix.h` |
| `ExglPattern` | `exgl/exglpattern.h` |
| `ExglSurface` | `exgl/exglsurface.h` |
| `ExglPoint`, `ExglSize`, `ExglRect`, `ExglBox` | `exgl/exgltypes.h` |
| `ExglText`, `ExglColor`, `ExglState` | `exgl/exgltypes.h` |
| `ExglBitmap`, `exglBlendComposite()` | `exgl/exglbitmap.h`, `exgl/exglblend.h` |
| `ExglFontStrike`, `exglLoadFonts()` | `exgl/exglfont.h` |

### 7.2. Extended widgets and builder runtime

Proposal 2 suggested replacing the `Et` prefix on types with `Exux` and the `et` prefix on files and free functions with `exux`. For example, `etFileExists()` would become `exuxFileExists()`. The proposal kept member function names and XML tags and matched include guards to filenames, as in `__exuxwidget_h__`. The current implementation uses the `Ex` and `ex` prefixes. The free function is now [exFileExists()](../../../libex2/excu/explat.h), and the button header uses the include guard `__exbutton_h__`.

| Previous files and types | Proposal 2 | Current files and types |
| --- | --- | --- |
| `etbutton.*`, `EtButton` | `exuxbutton.*`, `ExuxButton` | `exbutton.*`, `ExButton` |
| `etbuttongroup.*`, `EtButtonGroup` | `exuxbuttongroup.*`, `ExuxButtonGroup` | `exbuttongroup.*`, `ExButtonGroup` |
| `etlayout.*`, `EtLayout` | `exuxlayout.*`, `ExuxLayout` | `exlayout.*`, `ExLayout` |
| `etlistview.*`, `EtListView` | `exuxlistview.*`, `ExuxListView` | `exlistview.*`, `ExListView` |
| `etdialog.*`, `EtDialog` | `exuxdialog.*`, `ExuxDialog` | `exdialog.*`, `ExDialog` |
| `etsurface.*`, `EtSurface` | `exuxsurface.*`, `ExuxSurface` | `exsurface.*`, `ExSurface` |
| `ettextfield.*`, `EtTextField` | `exuxtextfield.*`, `ExuxTextField` | `extextfield.*`, `ExTextField` |
| `etcore.*`, `EtClass`, `EtEvent` | `exuxcore.*`, `ExuxClass`, `ExuxEvent` | `excore.*`, `ExClass`, `ExEvent` |
| `etwidget.*`, `EtWidget`, `EtImage`, `EtXmlButton` | `exuxwidget.*`, `ExuxWidget`, `ExuxImage`, `ExuxXmlButton` | `exbasic.*`, `ExBasic`, `ExLabel`, `ExXmlButton` |
| `etxml.*`, `EtXml` | `exuxxml.*`, `ExuxXml` | `exxml.*`, `ExXml` |
| `etdoc.*`, `EtDoc` | `exuxdoc.*`, `ExuxDoc` | `exdoc.*`, `ExDoc` |
| `etproject.*`, `EtProject` | `exuxproject.*`, `ExuxProject` | `exproject.*`, `ExProject` |
| `etprojectview.*`, `EtProjectView` | `exuxprojectview.*`, `ExuxProjectView` | `exprojectview.*`, `ExProjectView` |
| `etcodegen.*`, `EtCodegen` | `exuxcodegen.*`, `ExuxCodegen` | `excodegen.*`, `ExCodegen` |

Widget declarations use the [EX_DECLARE_CLASS](../../../libex2/exux/exbasic.h) family of macros. [ExEventBit()](../../../libex2/exux/excore.h) builds the mask of events a widget can emit. The [EX_FONT](../../../libex2/exux/excore.cpp) environment variable selects the default font file. The [builder header](../../../libex2/exux/exbuilder.h) defines `EXLIBNAME` as `"libexux"` and specifies the library version in `EXLIBVER`.

---
## 8. Build scope by renderer

`libex2` and `libexux` use EXGL. In `appdemo`, `CONF_CAIRO` selects the app’s drawing and output paths, resource preparation, and link inputs. Apps using Cairo compile the [shared app source](../../../appcommon/appgl.cpp) and link Cairo and FreeType into the executable.

| Source directory | Build target | Role |
| --- | --- | --- |
| `excu/` | `libec2`, `libex2` | Event loop and shared features compiled separately for console and GUI |
| `exgl/` | `libex2` | EXGL drawing, images, and fonts |
| `extk/` | `libex2` | EXGL canvas and base widgets |
| `exux/` | `libexux` | EXGL extended widgets and XML runtime |

On a Linux host, run `make appdemo` from `extk-1.2/` to build [appdemo](../../../appdemo/Makefile) with the default EXGL configuration (`CONF_CAIRO=n`). Run `make appdemo CONF_CAIRO=y` to select Cairo or [`make -C appdemo both`](../../../appdemo/Makefile) to build both configurations in sequence.

Outside `exgl/`, include [`<exgl.h>`](../../../libex2/exgl/exgl.h) to use the EXGL API. [exglctx.cpp](../../../libex2/exgl/exglctx.cpp) manages drawing state and transforms for `ExglCtx` and implements region clipping and both `exDrawText()` overloads.

[exglpath.cpp](../../../libex2/exgl/exglpath.cpp) builds paths, and [exglraster.cpp](../../../libex2/exgl/exglraster.cpp) rasterizes them. [ExglMatrix](../../../libex2/exgl/exglmatrix.cpp) composes and inverts matrices and transforms coordinates. [ExglPattern](../../../libex2/exgl/exglpattern.cpp) stores the endpoints and color stops of a linear gradient. The caller controls the lifetime of the pattern, and `ExglCtx::setSource()` copies it into the drawing state. [ExglSurface](../../../libex2/exgl/exglsurface.cpp) creates surfaces and manages references.

With `CONF_CAIRO=y`, the app manages Cairo state with [AppGl](../../../appcommon/appgl.h) and draws directly with `cairo_*` functions. A [draw callback](../../../libex2/exux/tests/exgl/drawing.h) can alternate between EXGL and Cairo on the same canvas.

Standard widgets borrow a context with `canvas->gc()` in [ExBasic::onDraw()](../../../libex2/exux/exbasic.cpp) and call `paint()`. An app can bind an app-owned `ExAppGl*` to [ExCanvas::dc](../../refdoc/en/api/ExCanvas.md#dc) for custom drawing. A [draw callback](../../../libex2/extk/excbfunc.h) reads state via `const ExWgtRes*` and draws only within the supplied region. Create or destroy widgets, change layout, visibility, or focus, and call `damage()` from input listeners or timers. The restriction applies to every widget, including the one being drawn.

The following comparison predates the switch to a single EXGL library configuration.

We rendered the [widget gallery](../../../extkbldr/ui/widgets.xml) to a memory canvas with both shared library configurations on Linux x86-64. The EXGL-only build used `CONF_IMM_PNG=y` and a widget font pack. The fixed bitmap sizes produce different title and gauge text sizes from Cairo. The sizes and test results in Sections 13 and 14 describe the earlier temporary configuration.

---
## 9. Renaming the ExHost family

The [ExHost](../../../libex2/exux/exhost.h) family retains `Host`. Proposal 2 also kept `Host` because shortening `EtHostButton` to `ExuxButton` would collide with the button widget and shortening `EtHostKey` to `ExuxKey` would collide with the key data type.

| Previous names | Proposal 2 | Current names | Purpose |
| --- | --- | --- | --- |
| `EtHost`, `EtHost::Platform` | `ExuxHost`, `ExuxHost::Platform` | `ExHost`, `ExHost::Platform` | Host and platform state |
| `EtHostWindow` | `ExuxHostWindow` | `ExHostWindow` | Internal `ExWindow` subclass |
| `EtHostKey`, `EtHostButton` | `ExuxHostKey`, `ExuxHostButton` | `ExHostKey`, `ExHostButton` | Key handling result and mouse button or wheel input |
| `EtHostPoint`, `EtHostClose` | `ExuxHostPoint`, `ExuxHostClose` | `ExHostPoint`, `ExHostClose` | Pointer position and close request |
| `EtHostFrame`, `EtHostSize` | `ExuxHostFrame`, `ExuxHostSize` | `ExHostFrame`, `ExHostSize` | Frame and resize notifications |

---
## 10. Resolving class name collisions

At the time of the review, changing `Et` to `Ex` on the toolkit widget base class and the event and image types would have caused three name collisions. Proposal 2 used `Exux` for extension types to avoid these collisions. The widget base class is now [ExBasic](../../../libex2/exux/exbasic.h). Renaming the event counter to `ExEvCnt` freed the name [ExEvent](../../../libex2/exux/excore.h#L59-L65) for the widget event enumeration.

| Current base type | Current extension type | Extension type in Proposal 2 | Distinction |
| --- | --- | --- | --- |
| [ExWidget](../../../libex2/extk/exwidget.h) | `ExBasic` | `ExuxWidget` | Base widget and derived widget with XML properties and events |
| [ExEvCnt](../../../libex2/excu/exthread.h#L21-L51) | `ExEvent` | `ExuxEvent` | Counter for notifications between threads and widget event enumeration |
| [ExImage](../../../libex2/extk/eximage.h) | [ExLabel](../../../libex2/exux/exbasic.h#L215-L225) | `ExuxImage` | Image data and the widget that displays it |

Proposal 2 used the inheritance chain `ExWidget` → `ExuxWidget` → `ExuxImage`. It proposed `ExuxButton` for the C++ button widget, `ExuxXmlButton` for the widget created from XML `<Button>`, and `ExuxHostButton` for host mouse input. Using the proposed names would also require changes to the [registry](../../../libex2/exux/exbasic.cpp) and [event name generator](../../../libex2/exux/excore.cpp).

Both XML `<Image>` and `<Label>` now create an `ExLabel`. The C++ [ExButton](../../../libex2/exux/exbutton.h) inherits `src` and `fit` from `ExLabel` and can display text over an image. The `ExXmlButton` created by XML `<Button>` derives directly from `ExBasic`.

---
## 11. Library selection by app

| App | Current linkage | Current Linux build | Proposal 2 | Trial configuration |
| --- | --- | --- | --- | --- |
| [appcore](../../../appcore/Makefile) | `libec2` | AR | `libexcu2` | AR |
| [appdemo](../../../appdemo/Makefile) | `libex2` | EXGL, Cairo · AR / SO | `libextk2` | EXGL, Cairo · AR / SO |
| [appdemo2](../../../appdemo2/Makefile) | `libexux` + `libex2` | EXGL, Cairo · AR / SO | `libexux2` | Cairo · AR / SO |
| [apptetris](../../../apptetris/Makefile) | `libexux` + `libex2` | EXGL, Cairo · AR | `libexux2` | EXGL, Cairo · AR / SO |
| [appkodi](../../../appkodi/Makefile) | `libexux` + `libex2` | EXGL, Cairo · AR | `libexux2` | Cairo · AR / SO |
| [appcai](../../../appcai/Makefile) | `libexux` + `libex2` | EXGL, Cairo · AR | `libexux2` | Cairo · AR / SO · `APPCAI_MEDIA=n` |
| [extkbldr](../../../extkbldr/Makefile) | `libexux` + `libex2` | EXGL, Cairo · AR | `libexux2` | Cairo · AR / SO |

Graphics settings in the current Linux build column apply to app code. `CONF_CAIRO` controls drawing in `appdemo` and `appdemo2`, the board background and grid in `apptetris`, PNG output in `appkodi`, video compositing in `appcai`, and the logo and icons in `extkbldr`. Common widgets draw with EXGL in every configuration. `appdemo` and `appdemo2` use static linking by default with `LINK_LIBEX2_AR=y`. Set `LINK_LIBEX2_AR=n` to select shared linking. Build `extkbldr` separately as a host tool. The last column records linkage tested in the temporary copy.

---
## 12. Compatibility policy

The proposal drops compatibility with the old API and ABI. It adds no aliases for old names, forwarding headers, or library symlinks. Rebuild the libraries, apps, and generated code with matching headers and settings.

Proposal 2 would have used `<exux2.h>` and `Exux` types in generated screens and linked only `libexux2`. The current [screen code generator](../../../libex2/exux/excodegen.cpp) emits code that includes `<exbuilder.h>`. The Linux build rules from the [project generator](../../../extkbldr/src/projectgen.cpp) link the `libexux` and `libex2` archives in that order. Replace `EtHost` with `ExHost` in user-maintained files such as existing `*_main.cpp` files.

When regenerating code from the [XML model](../../../libex2/exux/exdoc.cpp), check property order and how the generator handles existing files.

- The generator uses `ExClass::cppType` and `ExClass::cppFactory` for each tag. It calls `ExLabel::createImage()` for `<Image>` and `ExLabel::create()` for `<Label>`. For `<RadioButton>`, the model applies `group` before `checked` regardless of XML attribute order. Selection is exclusive only among buttons with the same parent and group.
- By default, [ExCodegen::write()](../../../libex2/exux/excodegen.cpp) checks for duplicate output paths and verifies markers in existing files before saving. Removing an event drops `override` from the generated declaration. Adding the event back restores `override`. Existing handler implementations remain intact. The [generator tests](../../../extkbldr/test/run.sh) check file contents after an output conflict and compile the code after event changes.

---
## 13. Deployment size comparison

The figures below come from the temporary build of Proposal 2. We built for X11 on a Linux x86-64 host with GCC 13.3.0, C++17, `-O2`, and `-fPIC`. For each renderer, we reused the same TK objects and added extension objects only to UX. We compared SO file sizes after `strip --strip-unneeded`. The SO sizes exclude apps, external packages, and runtime memory.

| Renderer | `libextk2.so` | `libexux2.so` | Savings with TK alone versus UX alone | Both SO files |
| --- | ---: | ---: | ---: | ---: |
| EXGL | 342,528 bytes | 371,392 bytes | 28,864 bytes | 713,920 bytes |
| Cairo | 427,600 bytes | 1,161,776 bytes | 734,176 bytes | 1,589,376 bytes |

For Cairo, `readelf` listed ICU as a direct dependency of `libexux2.so` only. The EXGL difference was smaller because UX added only four widget implementations.

For static linkage, we linked the same `appdemo` objects separately with the TK and UX archives. Both EXGL executables were 559,624 bytes, and both Cairo executables were 689,624 bytes. A byte-by-byte comparison found identical executables within each renderer. In these tests, separating the base library saved space only when we shipped a single SO.

---
## 14. Migration scope and verification

### 14.1. Build and deployment

| Area | Items to check |
| --- | --- |
| Build | GNU Make source lists and dependency files, [EXGL settings](../../../libex2/exgl.mk), and header paths and types in the [font tool](../../../appdemo/tools/exgl_bake.cpp) |
| SDK and deployment | Core file list in the [SDK generator](../../../libex2/core_sdk.py) and per-app SO selection in the [deployment script](../../../mkcore/deploy.sh) |
| Development environment | Source and header paths and linkage settings in Visual Studio 2022 and 2026, MSYS2 MINGW64, and VS Code |
| Documentation | Korean and English READMEs, design documents, API references and indexes, examples, and generated code guides |

### 14.2. Build verification

The first trial built a console archive and a combined UX library. It passed the [core runtime](../../../appdemo/tests/core_runtime.cpp), [watch](../../../appdemo/tests/watch_common.cpp), [fixed queue](../../../appdemo/tests/stream_fixed.cpp), [stream storage](../../../appdemo/tests/stream_storage.cpp), and Cairo and EXGL widget tests. In that trial, `extk/extkbase.h` was an internal header and `exux/extk2.h` was the builder header.

For this review, we ran the following checks on a temporary copy using three libraries and the revised prefixes. We compiled the GUI for X11 and used memory canvases and headless tests.

| Check | Result |
| --- | --- |
| Console | Linked `appcore` with `libexcu2.a` and passed all 12 `--selftest` cases. |
| Header boundaries | Compiled each of the three public headers separately. Dependency lists showed no GUI headers in CU and no `exux/` headers in TK or `appdemo`. |
| App linkage | Linked all apps and the builder in [Section 11](#11-library-selection-by-app). Each dynamically linked executable had one direct ExTk dependency, either TK or UX. |
| Widgets | Passed the [Cairo regression suite](../../../libex2/exux/tests/test.cpp) and [EXGL button, list view, clipping, and fill tests](../../../libex2/exux/tests/exgl/widgets.cpp) with both AR and SO. |
| Code generation | Generated code with `extkbldr`, linked it directly with `libexux2.a`, and passed the [single screen](../../../extkbldr/test/gen_main.cpp) and [project](../../../extkbldr/test/project_main.cpp) tests. |

The Proposal 2 trial did not cover the new Makefiles, standalone generated project builds, app execution and native X11 input, media playback in `appcai`, fb0, Windows and i.MX8 builds, or display, touch input, and storage on the board.

---
## 15. Design summary

The table summarizes the configuration tested in Proposal 2.

| Item | CU | TK | UX |
| --- | --- | --- | --- |
| Role | Console foundation | Base toolkit | Extension library |
| Composition | `excu` | `excu + exgl + extk` | `libextk2 + exux` |
| Library | `libexcu2` | `libextk2` | `libexux2` |
| Public header | `excu2.h` | `extk2.h` | `exux2.h` |
| Build rules | `excu.mk` | `extk.mk` | `exux.mk` |
| Prefixes | `Ex` / `ex` | `Ex` / `ex`, `Exgl` / `exgl` | `Exux` / `exux` |
| Apps | `appcore` | `appdemo` | Other apps and `extkbldr` |

**Current design** — `appdemo` still builds without the extended widgets. The [build configuration test](../../../appdemo/tests/library_links.sh) checks link targets for the base library and common widgets. [Note 22](22_Integrated_Design.md) describes the current libraries and app configurations.
