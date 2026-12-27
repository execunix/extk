# Comparing embedded GUI toolkits — extk, LVGL, MiniGUI, and Qt for MCUs

[한국어](../17_Embedded_GUI_Toolkit_Comparison.md)

[Development notes](README.md) · [Using libextk](../../../libextk/README.en.md) · [Using extkbldr](../../../extkbldr/README.en.md)

**Survey date** 2026-12-09 · **Basis for comparison** The extk 1.2 working tree and the official documentation and source code of each project.

On embedded Linux, MiniGUI is closest to extk in **window and event handling**. LVGL Pro has the closest **workflow for designing screens in XML and generating code**. Qt for MCUs illustrates how a toolchain takes a design all the way to a board build. With extk, **the same XML can be read at runtime or converted to C++**. To take advantage of this, developers should be able to build and run a project immediately after validating it in the builder. [Using libextk](../../../libextk/README.en.md) · [Using extkbldr](../../../extkbldr/README.en.md)

The comparison covers runtime environments, UI authoring and deployment, rendering interfaces, and licensing. It draws on each project’s official documentation and source code. We did not benchmark RAM usage, flash requirements, or frames per second on a common board.

---
## 1. Differences at a glance

| Compare | extk 1.2 | LVGL | MiniGUI | Qt for MCUs |
| --- | --- | --- | --- | --- |
| Main Target | Embedded Linux and Win32 | Bare Metal MCU·RTOS·Linux | Embedded Linux and Support RTOS | Supported boards of bare metal/RTOS, some Linux MPU |
| UI Expression | C++ widget·callback or `<Screen>`·`<Project>` XML | C widget API. Write XML in LVGL Pro separately | C Window procedure·message·control | Qt Quick Ultralite's QML Subset and C++ Logic |
| Create → Deploy | extkbldr → XML Runtime Load or C++ generation. Linux X11 Project build and execution support | Use LVGL Pro selection → XML preview·C export → firmware build | C code is central. mGNCS-based separate miniStudio case | Qt Design Studio → `.qmlproject`·CMake → target build·Run |
| Output and Window | The `appdemo` is the EXGL base, the whole toolkit is the Cairo base. X11·Win32 `EtHost`, Low level `/dev/fb0` | buffer/flush by display. Linux `fbdev`·DRM/KMS, etc. | Graphical/input abstraction. process·thread·Single task mode | Ultralite renderer and target platform ports and buffer configurations |
| License Classification | Source header GPL-2.0-or-later | Open Core MIT. Pro Editing Tools | Core is a GPLv3 family and commercial option. Check by distribution | Commercial products. The trial version is not available for device distribution |

---
## 2. The extk baseline

- At the time of the **The engine and builder are separated.** investigation, `libex2` took over the widget tree, `ExWatch`, and Cairo-based drawing. It also supports [EXGL Renderer](09_ExRender_With_ExImage_And_EXGL.md). `libextk`'s attribute and event definitions are common in XML validation, widget generation, builder editing, and code generation. extkbldr provides `check`, `render`, `gen` and `build-run` for Linux X11, distinguishing between the creation file and the user C++ code. [Project Overview](../../../../README.en.md) · [libextk](../../../libextk/README.en.md) · [extkbldr Command](../../../extkbldr/README.en.md#commands)
- **The project module currently operates within a window.** Start `Window` and `Dialog` in separate XML and open and close modals with the `onClick` link. The menu bar of the builder itself and the menu module of the creation app are different functions, and the creation project does not yet provide native multi-windows or `Menu` modules. [Project Example](../../../extkbldr/ui/settings-project/settings-demo.xml) · [Constraints](../../../extkbldr/README.en.md#current-limitations)
- On **Framebuffer Support Range must be distinguished.** Linux, `appdemo` can output directly to `/dev/fb0`. With the exception of X11, the built-in `EtHost` supports only `Headless` mode. The generated app does not display the framebuffer screen without additional action. Layouts support parent-based coordinates and anchors, and automatic Row, Column, Grid, and Flex are not implemented. [libextk Build](../../../libextk/README.en.md#building-and-testing) · [EtHost implementation except X11](../../../libextk/ethost_none.cpp) · [Layout Limitations](../../../extkbldr/README.en.md#current-limitations)

---
## 3. LVGL — Display portability and XML authoring

**Execution and output.** LVGL Open is a C library and does not require an OS. It can be used in bare metal and RTOS, and Linux has display drivers such as `fbdev`, DRM/KMS. The structure that connects the drawing buffer and flush callback to the display, so that the render mode is set to the target, such as writing a partial buffer or drawing directly to the screen size buffer. extk's damage region process is focused on determining which widget to redraw, so it is not the same as LVGL's small buffer configuration and memory usage. [Requirements](https://lvgl.io/docs/open/introduction/requirements) · [Display Settings](https://lvgl.io/docs/open/main-modules/display/setup) · [Linux fbdev](https://lvgl.io/docs/open/integration/embedded_linux/drivers/fbdev) · [Linux DRM](https://lvgl.io/docs/open/integration/embedded_linux/drivers/drm)

The **Production and distribution.** LVGL Pro Editor supports XML editing, real-time previewing, and visual placement of XML components. The C code exported by the Editor or CLI can be built without a runtime XML file, and the app initializes the display and input drivers. The documentation also describes the runtime XML scheme, but **This is not a function of the current public core.**. The official documentation states that the engine is not open. Therefore, when compared to public `EtDoc::load()` in extk, **Can you design with XML?** and **Can I replace XML directly on my device?** must be separated. [Pro Editor](https://lvgl.io/docs/pro/editor/overview) · [C Export](https://lvgl.io/docs/pro/integration/using-exported-c-code) · [Runtime XML](https://lvgl.io/docs/pro/integration/loading-xml-files) · [Public Core Changes](https://github.com/lvgl/lvgl/pull/9565)

The terms of use of the **License.** LVGL Open Core's MIT and LVGL Pro tools are separate. When introducing Pro, you need to check the editor/CLI and product development requirements separately. [LVGL Open License](https://lvgl.io/docs/open/introduction/license) · [LVGL Pro Terms and Conditions](https://lvgl.io/pro/legal/eula)

---
## 4. MiniGUI — Windows and messages on embedded Linux

**Execution and output.** MiniGUI creates windows and controls with the C API and handles messages from the window procedure. `Processes` mode allows multiple processes to share window systems across servers, `Threads` mode handles multiple execution flows in one address space, and `Standalone` aligns with a single task. Divide the graphics layer and input layer to select the backend, such as `fbcon`, DRM, and others, depending on the target. If multiple independent processes need to manage their own windows, it is a different requirement from the one-window modal in extk, and the structure of MiniGUI is directly comparable. [C Programming Guide](https://github.com/VincentWei/minigui-docs/blob/master/programming-guide/MiniGUIProgGuidePart1Chapter01.md) · [Runtime Mode](https://github.com/VincentWei/minigui-docs/blob/master/user-manual/MiniGUIUserManualFeatureList.md#minigui-runtime-modes) · [Runtime Settings](https://github.com/VincentWei/minigui-docs/blob/master/user-manual/MiniGUIUserManualRuntimeConfiguration.md#section-system)

The default interface for **Production and distribution.** Core is the C API, and the official miniStudio is a separate Eclipse-based visual editing and GUI creation tool. The open product description specifies the MiniGUI 3.0 and mGNCS base, so it cannot be viewed as an XML editing and execution feature built into the current Core. Compared to the extk, the window system is accurate to see between Cores, and visual editing between separate tools. [MiniGUI Core](https://github.com/VincentWei/MiniGUI#whats-minigui) · [FMSoft miniStudio](https://mg.fmsoft.cn/en/ministudio/)

**License.** The current Core repository specifies the GPL-3.0-or-later notice and FMSoft commercial license options. Other versions or components may have separate conditions, so you should check based on the code and license notices you use for your actual deployment. [Core Copyright Notice](https://github.com/VincentWei/MiniGUI#authors-and-copying) · [FMSoft License Policy](https://minigui.fmsoft.cn/blog/minigui-licensing-policy)

---
## 5. Qt for MCUs — From declarative design to board deployment

The **Execution and output.** core, Qt Quick Ultralite, is a separate renderer and QML subset tailored to the MCU, not the entire Qt Quick. The screen can be written in QML and the app/hardware logic in C++, but you cannot use the `QObject`, Qt Core, and Network APIs in General Qt. Targets vary from board to board, and include bare metal, FreeRTOS, Zephyr, as well as some Linux MPUs as documented. For example, the i.MX 93 EVK is up for Linux. [Difference between Qt and Ultralite](https://doc.qt.io/QtForMCUs/qtul-qtquick-differences.html) · [Supported Boards and Operating Systems](https://doc.qt.io/QtForMCUs/qtul-supported-platforms.html)

**Production and distribution.** Qt Design Studio edits the 2D screen for MCU and CMake build handles the QML, image, and font specified in `.qmlproject`. `qmltocpp` changes the screen definition to C++, and the actual board verification is the step of building and executing the target toolchain. Qt Design Studio's editor preview uses the regular Qt Quick, so it may differ from the board output. This is also why you need to mark the builder test of extk separately from the actual creation app execution. [Design Studio features for MCU](https://doc.qt.io/qtdesignstudio/studio-features-on-mcu-projects.html) · [Ultralite build tools](https://doc.qt.io/QtForMCUs/qtul-build-process-overview.html) · [Developed Qt Creator MCU](https://doc.qt.io/qtcreator/creator-developing-mcu.html)

**License.** Qt for MCUs is a commercial product and may not be deployed with a period limited evaluation license. You should not assume that you can apply the open source license option of General Qt. [Qt for MCUs License](https://doc.qt.io/QtForMCUs/qtul-licensing.html)

---
## 6. Priorities for extk

1. The first implementation of **Connect from project validation to build/execute.** is the `build-run` command, which connects **Verify → Create → Compile → Run** to Linux X11, and the **Build and Run** menu in builder. It distinguishes between the test mode of the builder and the actual execution of the app, and informs the failure of each step and preserves the user C++ files and Makefiles. [extkbldr Build and Run](../../../extkbldr/README.en.md#build-and-run-on-linux-with-x11) · [Qt's Build Stage](https://doc.qt.io/QtForMCUs/qtul-build-process-overview.html)
2. As an example of the **Validate the behavior match of the XML runtime and the creation app.** setup, we have identified modal open, check status change, and close in builder's test mode and creation app. The creation app has been checked even if the X11 window has been shortened. When making repeated header or button rows as reuse components, the ID, source, and callback interpretation of the two paths should be compared with the same test. [Project regression test](../../../extkbldr/test/project_main.cpp) · [X11 resizing regression test](../../../extkbldr/test/x11_resize.cpp) · [Editing XML components in LVGL](https://lvgl.io/docs/pro/editor/overview)
3. If you are a device that outputs one **The output backend and window models expand to meet actual device needs.** screen directly, first review the connection between `EtHost` and the existing framebuffer path. If separate applications need to manage windows at the same time, then review the process model and native multi-windows. When comparing new backends, use the same board resolution, color depth, and UI, and measure the start time, memory, and delay from input to screen update. [LVGL Display Configuration](https://lvgl.io/docs/open/main-modules/display/setup) · [MiniGUI Runtime Mode](https://github.com/VincentWei/minigui-docs/blob/master/user-manual/MiniGUIUserManualFeatureList.md#minigui-runtime-modes)
