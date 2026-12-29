# libec2 · libex2 · libextk API Reference

[Reference home](../../README.en.md) · [Class and member index](#api-index) · [PNG example](#examples) · [Run standalone examples](#run-standalone-examples) · [App index](../app/README.md) · [Building and using the libraries](../../../../libex2/exux/README.en.md) · [Change log](../../libextk.en.md) · [한국어](../../ko/api/README.md)

Console and UX apps share the callback, event loop, timer, and communication APIs. Link console apps with `libec2` and UX apps with `libex2`. Each executable links only one of these libraries.

| App | Public header | Static link order | Features |
| --- | --- | --- | --- |
| Console app | [`<excu2.h>`](../../../../libex2/excu/excu2.h) | `libec2` | Shared APIs without a GUI |
| UX app | [`<extk2.h>`](../../../../libex2/extk/extk2.h) | `libex2` | Shared APIs plus windows, widgets, input handling, and rendering |
| UX app with the toolkit | [`<exux2.h>`](../../../../libex2/exux/exux2.h) | `libextk` → `libex2` | Additional buttons, list views, layouts, and dialogs |
| UX app with XML screens | [`<exbuilder.h>`](../../../../libex2/exux/exbuilder.h) | `libextk` → `libex2` | Load screens and projects and generate C++ code. |

In a console app, register the main thread with [ExInitProcess](ExThread.md#exinitprocess) and initialize the Main Watch with [ExWatch::init](ExWatch.md#init). See [appcore](../app/appcore.md) for communication test examples.

For UX apps, this reference covers fb0 and X11 on Linux and explains differences in window behavior on Windows.
The entries follow the format of the [QNX C Library Reference](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/summary.html)
and the [Photon callback documentation](https://www.qnx.com/developers/docs/6.4.1/photon/lib_ref/pt/ptaddcallbacks.html).

## Getting started with libex2

1. Register the main thread with [ExApp::init](ExApp.md#init) and initialize the Main Watch with [ExWatch::init](ExWatch.md#init). Run the remaining steps in the [ExApp::runGui](ExApp.md#rungui) or [ExHost::runGui](ExHost.md#rungui) callback.
2. Create the window and child widgets with [ExWindow::create](ExWindow.md#create) and [ExWidget::create](ExWidget.md#create). Use `init()` on objects you own.
3. Assign an [ExDrawFunc](ExCallback.md#exdrawfunc) and connect input with [addListener](ExWidget.md#addlistener). See the [pointer event sequence](ExCallback.md#ex_cbactivate) for the difference between pressing and clicking.
4. Display the window with [showWindow](ExWindow.md#showwindow) and process messages in [ExMainLoop](Global.md#exmainloop). See the [startup and shutdown example](ExApp.md#examples) for cleanup order.

## Class hierarchy

Trace the base classes of `ExWindow` in the [libex2 diagram](ClassHierarchy.md#libex2). In the [toolkit diagram](ClassHierarchy.md#libextk), the C++ button follows the path `ExWidget` → `ExBasic` → `ExLabel` → `ExButton`. The XML button `ExXmlButton` derives directly from `ExBasic`. The [C++17 example](ClassHierarchy.md#examples) checks widget parents and base classes separately.
See [widget IDs and lifetimes](ClassHierarchy.md#libextk) for the return value of `setId()` and the search order of `ExDoc::find()`.
See [Palette and XML tags](ClassHierarchy.md#palette-and-xml-tags) for the mapping from `<ListView>`, `<Surface>`, and `<Dialog>` to `ExXmlListView`, `ExXmlSurface`, and `ExXmlDialog`, respectively.

## Applications

See the [application reference](../app/README.md) for command-line arguments, controls, and examples.

| Program | Features to explore |
| --- | --- |
| [appcore](../app/appcore.md) | Tests for watches, callbacks, timers, and communication in `libec2` |
| [appdemo](../app/appdemo.md) | Widget trees, display updates, menus, popups, and [selecting the EXGL renderer](../app/appdemo.md#exgl) · [Blending benchmark](../app/appdemo.md#compare-exgl-blending-performance) |
| [appdemo2](../app/appdemo2.md) | List views, dialogs, keyboard focus, and command-driven UI tests |
| [appcai](../app/appcai.md) | Video grid layout, audio playback from the selected channel, and PNG output |
| [apptetris](../app/apptetris.md) | ExHost keyboard input, a drop timer bound to the widget lifetime, and partial redraws |
| [extkbldr](../app/extkbldr.md) | Editing and previewing XML screens, generating C++ code, and running projects |

## Public headers

- [`<excu2.h>`](../../../../libex2/excu/excu2.h) provides the event loop, [listener links](ExLink.md), [lifetime management](ExLife.md), and nonblocking [streams](ExStream.md), [serial ports](ExSerial.md), and [sockets](ExSocket.md). In a console app, include this header before other EXTK headers or define `EX_CORE_ONLY` in every translation unit.
- [`<extk2.h>`](../../../../libex2/extk/extk2.h) provides the shared APIs plus [ExWindow](ExWindow.md), [ExWidget](ExWidget.md), [focus navigation](ExFocusScope.md), [screen coordinate transforms](ExScreenTransform.md), and [rendering](ExRender.md).
- [`<exux2.h>`](../../../../libex2/exux/exux2.h) provides [buttons](ExButton.md), [button groups](ExButtonGroup.md), [standard widgets](../../../../libex2/exux/exbasic.h), layouts, dialogs, [list views](ExListView.md), and the single-line UTF-8 input field [ExTextField](ExTextField.md). You can use these directly in C++ without an XML document.
- [Shared widgets](../../../../libex2/exux/README.en.md#choosing-a-renderer-for-buttons-and-list-views) draw with [EXGL](AppCr.md#exgl). With `CONF_CAIRO=y`, [appdemo](../app/appdemo.md#exgl) uses the Cairo implementation of [AppCr](AppCr.md). Both configurations use the same `libex2` and `libextk` builds.
- [`<exbuilder.h>`](../../../../libex2/exux/exbuilder.h) includes `<exux2.h>` and provides [XML screen loading](../../../../libex2/exux/exdoc.h), project management, code generation, and a [window host](ExHost.md). See the [widget reference](../../../../extkbldr/WIDGETS.md) for the properties and events of each XML tag.

## Common tasks

| Task | Call sequence and usage notes |
| --- | --- |
| Show a full-screen window | Call [showFullScreen](ExWindow.md#showfullscreen) after [init](ExWindow.md#init). [isFullScreen](ExWindow.md#isfullscreen) returns the request state stored in the window. |
| Handle button clicks | [init](ExButton.md#init) → [link](ExWidget.md#link) → [unlink](ExLink.md#unlink). Discarding the handle leaves the listener registered. |
| Draw text over an image | Use [setSrc](ExButton.md#setsrc) to select an image resource by ID and [setFit](ExButton.md#setfit) to position and scale it on an `ExLabel` or `ExButton`. |
| Get a dialog result | Initialize the dialog with [initDialog](ExDialog.md#initdialog) or use [createBackdrop](ExDialog.md#createbackdrop) to create a dialog with a backdrop. After laying out the children, call [open](ExDialog.md#open) with a completion callback or [exec](ExDialog.md#exec) to wait for the result. |
| Save a screen without a display | Pass `Headless` to [ExHost](ExHost.md) when calling `open()`. Resize with `resizeHeadless()` if needed, then call `renderPng()`. [Example](../../../../libex2/exux/README.en.md#saving-a-png-without-a-display) |
| Edit a line of text | Call `setValue()` on [ExTextField](ExTextField.md) to set the initial value. Press Enter or move focus away to commit changes. Press Esc to restore the previous value. |
| Talk to a device or a network peer | Open an [ExSerial](ExSerial.md#open) or [connect](ExSocket.md#connect) an [ExSocket](ExSocket.md), [link](ExIoHandle.md#link) a receiver, then [write](ExStream.md#write) and read on `Readable`. Close handles before the watch. [ExServer](ExServer.md) accepts connections and [ExDatagram](ExDatagram.md) sends datagrams. |
| Search and display Hangul | Compare [NFC-normalized strings](ExTextLayout.md#exnormalizenfc) and navigate the original text by [grapheme byte boundaries](ExTextLayout.md#exgraphemeboundaries). [EXGL text layout](ExTextLayout.md#shape) · [Hangul and NFC example](ExTextLayout.md#check-hangul-and-nfc) |
| Refresh a list view | Attach the model with [setModel](ExListView.md#setmodel). Call [refresh](ExListView.md#refresh) when the data changes. Detach the model from the list view before destroying it. |
| List view font | When a [list view](ExListView.md) has document-specific resources, its rows and [scroll buttons](ExButton.md#init) use the document’s default font. |
| Display a worker image | Copy the handle from [producer()](ExSurface.md#producer) to the worker and call [publish()](ExSurface.md#producerpublish) there. Call [present()](ExSurface.md#present) from a GUI timer to select the latest frame. |
| Arrange child widgets | Use the dimensions supplied to [layout](ExWidget.md#layout). Register children with [addWidget](ExLayout.md#addwidget), then call [apply](ExHBoxLayout.md#apply). |
| Schedule work | [initBound](ExTimer.md#initbound) → [start](ExTimer.md#start). To notify the GUI from a worker thread, pass a lifetime token to [ExPostMessage](Global.md#expostmessage). |
| Redraw part of a screen | [damage](ExWidget.md#damage) → [render](ExWindow.md#render) → [toPhysical](ExScreenTransform.md#tophysical). Use [toLogical](ExScreenTransform.md#tological) for touch input. |

## Reading an entry

- Class names in `libec2`, `libex2`, and `libextk` start with `Ex`. `libextk` provides [ExBasic](../../../../libex2/exux/exbasic.h), the base class for standard widgets, [ExLabel](ClassHierarchy.md#palette-and-xml-tags), the widget for images and text, and [ExEvent](../../../../libex2/exux/excore.h), the enum for widget events. [ExEvCnt](ExEvCnt.md) counts signals between threads. Check **Library** to see which library provides each entry.
- Letters such as `A`, `B`, `C`, and `W` in function and callback signatures denote template parameters.
- **Synopsis** lists the declarations within a class, grouping overloads by name. See [Global](Global.md) for event loop and messaging functions.
- In **Synopsis**, a trailing `const` means you can call the member on a read-only object. A function marked `noexcept` cannot propagate an exception to its caller.
- **Arguments**, **Description**, and **Returns** describe argument lifetimes, call order, and failure conditions. **Value** gives the value of a constant.
- In **Library**, `libec2` / `libex2` means that both libraries provide the API. For shared APIs, include `<excu2.h>` in a console app even when **Synopsis** shows `<extk2.h>`. Use `-Ilibex2/excu` for console apps and add `-Ilibex2/exgl -Ilibex2/extk` for GUI apps. Add `-Ilibex2/exux` when using `<exux2.h>` or `<exbuilder.h>`. Arrows indicate static link order.
- **Classification** identifies the execution environment and calling requirements. Assume concurrent access is unsafe unless the entry explicitly permits it.
- **See also** links to related entries and the **Examples** section of the page. C++17 examples with `main()` run independently. Call the other examples from an application at the point indicated.

## Callback conventions

In [ExCbInfo](ExCallback.md#excbinfo), `type` identifies the event, and `subtype` gives a more specific category.
Use [`ExCbInfo::timer()`](ExCallback.md#excbinfo) to identify the timer that fired.
The `exmsg` field points to the original message, and `data` carries event-specific information. Either field can be null.
Copy any values you need after the callback returns. Widget listeners use the following [return codes](ExCallback.md#excallbackret).

| Code | Effect on [invokeListener](ExWidget.md#invokelistener) |
| --- | --- |
| `Ex_Continue` | Call the next listener. |
| `Ex_Remove` | Remove the current listener and continue. |
| `Ex_Break` | Skip the remaining listeners. |
| `Ex_End` | Remove the current listener and skip the remaining listeners. |
| `Ex_Halt` | Set the exit status of the watch. |

Change widget state and request a redraw with [damage()](ExWidget.md#damage) in an input listener or timer callback. A [Draw callback](ExCallback.md#exdrawfunc) reads state and paints only the supplied region. It must never modify any widget or call `damage()`.

## Examples

[buttons.cpp](../../examples/buttons.cpp) uses [ExHost](ExHost.md) in `Headless` mode to save the same two buttons before and after resizing the canvas. It adds a 12-pixel margin on each side of the [ExHBoxLayout example](ExHBoxLayout.md#examples).

| Output file | Canvas size | Back / Next widths | Rendered output |
| --- | --- | --- | --- |
| `buttons.png` | 232 × 64 | 80 / 120 | ![Back and Next buttons separated by an 8-pixel gap](img/buttons.png) |
| `buttons-wide.png` | 352 × 64 | 120 / 200 | ![Back grows by 40 pixels and Next grows by 80 pixels](img/buttons-wide.png) |

After reserving the margins, the gap, and a minimum width of 40 pixels per button, the layout divides the remaining space in a 1-to-2 ratio. Apply the initial layout explicitly. When `resizeHeadless()` changes the size, the host calls the receiver linked to `onResize`.

```cpp
#include <exux2.h>
#include <exhost.h>
#include <cstdio>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::fprintf(stderr, "Usage: buttons FONT_FILE\n");
        return 1;
    }
    ExHost host(argc, argv);
    host.setBackdrop(0xffe5edf3U);
    if (!host.open("Buttons", 232, 64, ExHost::Headless)) return host.finish(1);

    ExRes& resources = ExRes::get();
    std::string error;
    if (!resources.loadFont("gothic", argv[1], error)) {
        std::fprintf(stderr, "%s\n", error.c_str());
        return host.finish(1);
    }
    resources.setDefaultFont("gothic");

    ExButton back, next;
    back.init(host.window(), "back", "Back");
    next.init(host.window(), "next", "Next");

    ExHBoxLayout row;
    row.setMargin(12);
    row.setSpacing(8);
    row.addWidget(&back, 1, 40);
    row.addWidget(&next, 2, 40);
    (void)host.onResize.link(host.lifetime(), [&row](ExHost*, const ExHostSize* size) {
        row.apply(ExRect(0, 0, size->width, size->height));
    });
    row.apply(ExRect(0, 0, 232, 64)); // the initial layout

    const bool ok = host.renderPng("buttons.png")
                 && host.resizeHeadless(352, 64)
                 && host.renderPng("buttons-wide.png");
    return host.finish(ok ? 0 : 1);
}
```

Run these commands from `extk-1.2/` on a Linux x86-64 host with the EXGL debug configuration and no cross SDK loaded. The program uses the X11 libraries but needs no X server. Pass the absolute path to [NanumGothic](../../../../appdemo/res/font/NanumGothic.ttf) because the program runs in a temporary directory. The example loads the font with `ExRes::loadFont()` and selects it as the default for the buttons with `setDefaultFont()`. If loading fails, the program prints an error and exits with status 1.

Compare the sizes printed by `file` with the table above. Open both PNGs in `$demo` and check that each shows Back and Next.

```sh
make CONF_X11=y libextk
demo=$(mktemp -d)
g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
    docs/refdoc/examples/buttons.cpp \
    out/dbg/libextk_x11_x64.a out/dbg/libex2_x11_x64.a \
    -lX11 -lpthread -lm -lz -lpng16 -ljpeg -lfreetype -licuuc \
    -o "$demo/buttons"
font="$PWD/appdemo/res/font/NanumGothic.ttf"
(cd "$demo" && DISPLAY= ./buttons "$font" && file buttons.png buttons-wide.png)
```

### Run standalone examples

Run these commands from `extk-1.2/` on a Linux x86-64 host without a cross SDK. The commands extract the first C++ block containing `main()` from the `Examples` section of the selected page, build it with Cairo, and run it. `ExEvCnt` prints `count=3 pending=0`. Set `example=AppCr` to write `$demo/marker.png`.

| Topic | Runnable examples |
| --- | --- |
| Startup and input | [ExApp](ExApp.md#examples) · [ExWindow](ExWindow.md#examples) · [ExWidget](ExWidget.md#examples) · [ExCallback](ExCallback.md#examples) · [ExGate](ExGate.md#examples) |
| Threads and events | [ExThread](ExThread.md#examples) · [ExWatch](ExWatch.md#examples) · [ExMutex](ExMutex.md#examples) · [ExEvCnt](ExEvCnt.md#examples) · [ExTimer](ExTimer.md#examples) |
| Paths and messages | [ExPath](ExPath.md#examples) · [ExMsg](ExMsg.md#examples) · [ExMsgFifo](ExMsgFifo.md#examples) |
| Streams and sockets | [ExIoHandle](ExIoHandle.md#examples) · [ExStream](ExStream.md#examples) · [ExIoFifo](ExIoFifo.md#examples) · [ExIoOverlap](ExIoOverlap.md#examples) · [ExSerial](ExSerial.md#examples) · [ExSockAddr](ExSockAddr.md#examples) · [ExSocket](ExSocket.md#examples) · [ExServer](ExServer.md#examples) · [ExDatagram](ExDatagram.md#examples) |
| Drawing and coordinates | [ExCanvas](ExCanvas.md#examples) · [AppCr](AppCr.md#examples) · [ExImage](ExImage.md#examples) · [ExBox](ExBox.md#examples) · [ExRegion](ExRegion.md#examples) · [ExRender](ExRender.md#examples) |

```sh
make CONF_X11=y libex2
example=ExEvCnt
demo=$(mktemp -d)
awk '/^## Examples$/ {examples=1}
     examples && /^```cpp$/ {code=1; body=""; next}
     code && /^```$/ {
         if (body ~ /int main\(/) {printf "%s", body; exit}
         code=0
     }
     code {body=body $0 ORS}' "docs/refdoc/en/api/$example.md" > "$demo/$example.cpp"
g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appcr.cpp "$demo/$example.cpp" \
    out/dbg/libex2_x11_x64.a -lX11 -lcairo -lpthread -lm -lz -lpng16 -ljpeg \
    -lpixman-1 -lfreetype -lfontconfig -o "$demo/$example"
(cd "$demo" && DISPLAY= "./$example")
```

## API index

### Widgets and input

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExCallback](ExCallback.md) | `libec2` / `libex2` | Registers callbacks and checks invocation order and return codes. `libex2` handles widget input and drawing. Typed listeners use four buckets. Use `ExCallback::unbind()` to remove one registration.<br>[ExCallback](ExCallback.md#excallback) · [ExPolyFunc](ExCallback.md#expolyfunc) · [ExCallbackPool](ExCallback.md#excallbackpool) · [ExCallback::bind](ExCallback.md#bind) · [ExCallback::rebind](ExCallback.md#rebind) · [ExCallbackList](ExCallback.md#excallbacklist) · [ExListenerList](ExCallback.md#exlistenerlist) · [ExDrawFunc](ExCallback.md#exdrawfunc) · [ExFlushFunc](ExCallback.md#exflushfunc) · [ExCbInfo](ExCallback.md#excbinfo) · [ExCallbackType](ExCallback.md#excallbacktype) · [ExCallbackRet](ExCallback.md#excallbackret) · [ExIsHalt](ExCallback.md#excallbackret) · [Ex_CbActivate](ExCallback.md#ex_cbactivate) |
| [ExWidget](ExWidget.md) | `libex2` | Manages the widget tree, geometry, visibility, and event listeners.<br>[bindNameBuffer](ExWidget.md#init) · [setName](ExWidget.md#init) · [setReclaimer](ExWidget.md#destroy) · [init](ExWidget.md#init) · [create](ExWidget.md#create) · [getParent](ExWidget.md#getparent) · [getWindow](ExWidget.md#getwindow) · [getChildHead](ExWidget.md#getchildhead) · [getChildTail](ExWidget.md#getchildtail) · [getBroPrev](ExWidget.md#getbroprev) · [getBroNext](ExWidget.md#getbronext) · [attachHead](ExWidget.md#attachhead) · [attachTail](ExWidget.md#attachtail) · [detachParent](ExWidget.md#detachparent) · [detachAll](ExWidget.md#detachall) · [toFront](ExWidget.md#tofront) · [toBack](ExWidget.md#toback) · [next](ExWidget.md#next) · [prev](ExWidget.md#prev) · [last](ExWidget.md#last) · [seekNext](ExWidget.md#seeknext) · [seekPrev](ExWidget.md#seekprev) · [seekLast](ExWidget.md#seeklast) · [enumBackToFront](ExWidget.md#enumbacktofront) · [enumFrontToBack](ExWidget.md#enumfronttoback) · [layout](ExWidget.md#layout) · [setArea](ExWidget.md#setarea) · [setPos](ExWidget.md#setpos) · [setSize](ExWidget.md#setsize) · [getBox](ExWidget.md#getbox) · [getRect](ExWidget.md#getrect) · [calcRect](ExWidget.md#calcrect) · [calcBox](ExWidget.md#calcbox) · [damage](ExWidget.md#damage) · [dumpImage](ExWidget.md#dumpimage) · [setOpaque](ExWidget.md#setopaque) · [setOpaqueRegion](ExWidget.md#setopaqueregion) · [setFlags](ExWidget.md#setflags) · [getFlags](ExWidget.md#getflags) · [setSelect](ExWidget.md#setselect) · [isSelectable](ExWidget.md#isselectable) · [getPointOwner](ExWidget.md#getpointowner) · [getSelectable](ExWidget.md#getselectable) · [realize](ExWidget.md#realize) · [unrealize](ExWidget.md#unrealize) · [setVisible](ExWidget.md#setvisible) · [isVisible](ExWidget.md#isvisible) · [isFlagVisible](ExWidget.md#isflagvisible) · [destroy](ExWidget.md#destroy) · [lifetime](ExWidget.md#lifetime) · [link](ExWidget.md#link) · [addListener](ExWidget.md#addlistener) · [removeListener](ExWidget.md#removelistener) · [invokeListener](ExWidget.md#invokelistener) |
| [ExWindow](ExWindow.md) | `libex2` | Manages top-level windows, full-screen mode, pointer capture, keyboard focus, and display updates on X11, fb0, and Windows.<br>[create](ExWindow.md#create) · [init](ExWindow.md#init) · [showWindow](ExWindow.md#showwindow) · [hideWindow](ExWindow.md#hidewindow) · [setTitle](ExWindow.md#settitle) · [showFullScreen](ExWindow.md#showfullscreen) · [isFullScreen](ExWindow.md#isfullscreen) · [getHwnd](ExWindow.md#gethwnd) · [destroy](ExWindow.md#destroy) · [getCapture](ExWindow.md#getcapture) · [setCapture](ExWindow.md#setcapture) · [render](ExWindow.md#render) · [flush](ExWindow.md#flush) · [paint](ExWindow.md#paint) · [addFilter](ExWindow.md#addfilter) · [removeFilter](ExWindow.md#removefilter) · [addHandler](ExWindow.md#addhandler) · [removeHandler](ExWindow.md#removehandler) · [exmsg](ExWindow.md#exmsg) · [repeatMsg](ExWindow.md#repeatmsg) · [onRepeatBut](ExWindow.md#onrepeatbut) · [giveFocus](ExWindow.md#givefocus) · [moveFocus](ExWindow.md#movefocus) · [getFocused](ExWindow.md#getfocused) |
| [ExButton](ExButton.md) | `libextk` | A C++ button that can draw text over an image.<br>[create](ExButton.md#create) · [getFit](ExButton.md#getfit) · [getSrc](ExButton.md#getsrc) · [getText](ExButton.md#gettext) · [init](ExButton.md#init) · [isEnabled](ExButton.md#isenabled) · [linkGroup](ExButton.md#linkgroup) · [setEnabled](ExButton.md#setenabled) · [setFit](ExButton.md#setfit) · [setSrc](ExButton.md#setsrc) · [setText](ExButton.md#settext) |
| [ExButtonGroup](ExButtonGroup.md) | `libextk` | Assigns IDs within a button group and manages single or multiple selections.<br>[addButton](ExButtonGroup.md#addbutton) · [changed](ExButtonGroup.md#changed) · [checkedId](ExButtonGroup.md#checkedid) · [isChecked](ExButtonGroup.md#ischecked) · [setCheckedId](ExButtonGroup.md#setcheckedid) · [setExclusive](ExButtonGroup.md#setexclusive) |
| [ExFocusScope](ExFocusScope.md) | `libex2` | Moves focus and dispatches key events within a specified subtree.<br>[activate](ExFocusScope.md#activate) · [available](ExFocusScope.md#available) · [dispatchKey](ExFocusScope.md#dispatchkey) · [ExFocusScope](ExFocusScope.md#exfocusscope) · [move](ExFocusScope.md#move) |
| [ExDialog](ExDialog.md) | `libextk` | Opens a dialog inside a window and reports whether the user accepted or rejected it.<br>[accept](ExDialog.md#accept) · [active](ExDialog.md#active) · [Completion](ExDialog.md#completion) · [createBackdrop](ExDialog.md#createbackdrop) · [exec](ExDialog.md#exec) · [initDialog](ExDialog.md#initdialog) · [isActive](ExDialog.md#isactive) · [onChar](ExDialog.md#onchar) · [onKeyDown](ExDialog.md#onkeydown) · [onWheel](ExDialog.md#onwheel) · [openInline](ExDialog.md#open) · [open](ExDialog.md#open) · [reject](ExDialog.md#reject) · [setCancelButton](ExDialog.md#setcancelbutton) · [setDefaultButton](ExDialog.md#setdefaultbutton) · [setVisible](ExDialog.md#setvisible) |
| [ExSurface](ExSurface.md) | `libextk` | Displays the latest ARGB32 frame completed by a worker.<br>[init](ExSurface.md#init) · [producer](ExSurface.md#producer) · [Producer::publish](ExSurface.md#producerpublish) · [present](ExSurface.md#present) · [~ExSurface](ExSurface.md#exsurface) |

### Text and input methods

| Interface | Library | Purpose and entries |
| --- | --- | --- |
| [ExPath](ExPath.md) | `libec2` / `libex2` | Split and join paths and query the executable and current working directory.<br>[isSeparator](ExPath.md#isseparator) · [normalizeSeparators](ExPath.md#isseparator) · [lastSeparator](ExPath.md#isseparator) · [isAbsolute](ExPath.md#isseparator) · [joinSeparator](ExPath.md#isseparator) · [dirName](ExPath.md#dirname) · [baseName](ExPath.md#dirname) · [fileStem](ExPath.md#dirname) · [extension](ExPath.md#dirname) · [join](ExPath.md#join) · [executablePath](ExPath.md#executablepath) · [currentDirectory](ExPath.md#executablepath) |
| [ExIconv](ExIconv.md) | `libec2` / `libex2` | Validates UTF-8 and converts wide text, UTF-32, and Windows paths.<br>[exValidUtf8](ExIconv.md#exvalidutf8) · [exUtf8ToWide](ExIconv.md#exutf8towide) · [exWideToUtf8](ExIconv.md#exwidetoutf8) · [exUtf8ToU32](ExIconv.md#exutf8tou32) · [exU32ToUtf8](ExIconv.md#exu32toutf8) · [exWin32Path](ExIconv.md#exwin32path) · [mbs2wcs](ExIconv.md#mbs2wcs) · [wcs2mbs](ExIconv.md#wcs2mbs) · [wcs2utf8](ExIconv.md#wcs2utf8) |
| [ExHost](ExHost.md) | `libextk` | Manages windows and event loops and routes key and composition events.<br>[runGui](ExHost.md#rungui) · [open](ExHost.md#open) · [setBackdrop](ExHost.md#open) · [resizeHeadless](ExHost.md#renderpng) · [renderPng](ExHost.md#renderpng) · [dispatchKey](ExHost.md#dispatchkey) · [dispatchTextInput](ExHost.md#dispatchtextinput) · [Input gates](ExHost.md#input-gates) · [run](ExHost.md#run) |
| [ExTextInput](ExTextInput.md) | `libextk` | Handles composition, commits, cancellation, focus changes, and candidate placement.<br>[ExTextInput](ExTextInput.md#extextinput) · [ExTextInputTarget](ExTextInput.md#extextinputtarget) · [ExInputMethod](ExTextInput.md#exinputmethod) · [character](ExTextInput.md#character) |
| [ExHangulInput](ExHangulInput.md) | `libextk` | Composes Hangul from Dubeolsik and Cheonjiin input.<br>[inputJamo](ExHangulInput.md#inputjamo) · [inputCheonjiin](ExHangulInput.md#inputcheonjiin) · [preedit](ExHangulInput.md#preedit) · [dispatch](ExHangulInput.md#dispatch) |
| [ExTextField](ExTextField.md) | `libextk` | Edits a single line and validates the resulting value.<br>[create](ExTextField.md#create) · [setValue](ExTextField.md#setvalue) · [moveCaret](ExTextField.md#movecaret) · [textInput](ExTextField.md#textinput) · [commit](ExTextField.md#commit) |
| [ExTextLayout](ExTextLayout.md) | `libextk` | Finds grapheme boundaries with ICU and lays out a line with EXGL.<br>[exGraphemeBoundaries](ExTextLayout.md#exgraphemeboundaries) · [exNormalizeNfc](ExTextLayout.md#exnormalizenfc) · [shape](ExTextLayout.md#shape) · [xAt](ExTextLayout.md#xat) · [draw](ExTextLayout.md#draw) |

### List views and data

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExListModel](ExListModel.md) | `libextk` | Supplies the row count and text for each row when the list view requests them.<br>[rowCount](ExListModel.md#rowcount) · [text](ExListModel.md#text) · [~ExListModel](ExListModel.md#exlistmodel) |
| [ExListView](ExListView.md) | `libextk` | Reuses visible rows and handles selection and scrolling.<br>[CbSelect](ExListView.md#cbselect) · [getCount](ExListView.md#getcount) · [getItemText](ExListView.md#getitemtext) · [getOffset](ExListView.md#getoffset) · [getSelect](ExListView.md#getselect) · [init](ExListView.md#init) · [maxOffset](ExListView.md#maxoffset) · [moveSelect](ExListView.md#moveselect) · [onKeyDown](ExListView.md#onkeydown) · [refresh](ExListView.md#refresh) · [scrollBy](ExListView.md#scrollby) · [setItems](ExListView.md#setitems) · [setModel](ExListView.md#setmodel) · [setOffset](ExListView.md#setoffset) · [setSelect](ExListView.md#setselect) |

### Layouts

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExLayout](ExLayout.md) | `libextk` | Manages the margins, spacing, and widget list common to all layouts.<br>[addWidget](ExLayout.md#addwidget) · [setMargin](ExLayout.md#setmargin) · [setSpacing](ExLayout.md#setspacing) |
| [ExHBoxLayout](ExHBoxLayout.md) | `libextk` | Arranges items horizontally, allocating widths by minimum width and weight.<br>[apply](ExHBoxLayout.md#apply) |
| [ExVBoxLayout](ExVBoxLayout.md) | `libextk` | Arranges items vertically, allocating heights by minimum height and weight.<br>[apply](ExVBoxLayout.md#apply) |
| [ExGridLayout](ExGridLayout.md) | `libextk` | Places widgets in order in a grid with a specified number of columns.<br>[apply](ExGridLayout.md#apply) · [ExGridLayout](ExGridLayout.md#exgridlayout) · [setRowSpacing](ExGridLayout.md#setrowspacing) |
| [ExStackLayout](ExStackLayout.md) | `libextk` | Assigns the same area to multiple pages and selects which page to display.<br>[apply](ExStackLayout.md#apply) · [setCurrentIndex](ExStackLayout.md#setcurrentindex) |

### Links and lifetimes

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExLink](ExLink.md) | `libec2` / `libex2` | Checks or unlinks a registered listener.<br>[linked](ExLink.md#linked) · [unlink](ExLink.md#unlink) · [ExLink](ExLink.md#exlink) |
| [ExLife](ExLife.md) | `libec2` / `libex2` | Issues lifetime tokens owned by the receiver and invalidates them together.<br>[ExLife](ExLife.md#exlife) · [invalidate](ExLife.md#invalidate) · [weak](ExLife.md#weak) |
| [ExWeakLife](ExWeakLife.md) | `libec2` / `libex2` | Checks whether a token has expired without extending the receiver's lifetime.<br>[ExWeakLife](ExWeakLife.md#exweaklife) · [expired](ExWeakLife.md#expired) |
| [ExGate](ExGate.md) | `libec2` / `libex2` | Passes a sender's calls to its single listener with one callback bound to the receiver's lifetime, and can block them.<br>[ExGate](ExGate.md#exgate) · [link](ExGate.md#link) · [linked](ExGate.md#linked) · [unlink](ExGate.md#unlink) · [block](ExGate.md#block) · [blocked](ExGate.md#block) · [unblock](ExGate.md#block) · [invoke](ExGate.md#invoke) · [ExGateOf](ExGate.md#exgateof) |
| [ExTimer](ExTimer.md) | `libec2` / `libex2` | Schedules a one-shot or recurring callback on the event loop.<br>[ExTimer](ExTimer.md#extimer) · [fini](ExTimer.md#fini) · [init](ExTimer.md#init) · [initBound](ExTimer.md#initbound) · [isActive](ExTimer.md#isactive) · [operator uint64](ExTimer.md#operator-uint64) · [setup](ExTimer.md#setup) · [start](ExTimer.md#start) · [startUs](ExTimer.md#startus) · [startAt](ExTimer.md#startat) · [stop](ExTimer.md#stop) · [tick](ExTimer.md#tick) |

### Messages and the event loop

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExApp](ExApp.md) | `libex2` | Registers the main thread, starts the GUI thread, and manages X11 connections and widget lifetimes.<br>[init](ExApp.md#init) · [runGui](ExApp.md#rungui) · [mainWnd](ExApp.md#mainwnd) · [initX11](ExApp.md#initx11) · [finiX11](ExApp.md#finix11) · [collect](ExApp.md#collect) · [fini](ExApp.md#fini) |
| [ExThread](ExThread.md) | `libec2` / `libex2` | Starts a worker and waits for it to finish.<br>[create](ExThread.md#create) · [join](ExThread.md#join) · [self](ExThread.md#self) · [getState](ExThread.md#getstate) · [ExInitProcess](ExThread.md#exinitprocess) · [ExFiniProcess](ExThread.md#exfiniprocess) · [ExGetCurrentTime](ExThread.md#exgetcurrenttime) · [ExThreadGetTime](ExThread.md#exthreadgettime) |
| [ExWatch](ExWatch.md) | `libec2` / `libex2` | Monitors I/O and timers, protects watch state with a lock, and delivers work between watches with a fixed queue. The default is 64 slots. The caller can supply a smaller queue. The `libec2` constructor takes only a name. With `libex2`, you can also set the maximum modal depth. When `exWatchDisp` is set, only that watch can enter a modal loop.<br>[init](ExWatch.md#init) · [Storage](ExWatch.md#init) · [fini](ExWatch.md#fini) · [ioAdd](ExWatch.md#ioadd) · [ioMod](ExWatch.md#iomod) · [ioDel](ExWatch.md#iodel) · [guiloop](ExWatch.md#beginmodal) · [beginModal](ExWatch.md#beginmodal) · [runModal](ExWatch.md#beginmodal) · [endModal](ExWatch.md#beginmodal) · [cancelModal](ExWatch.md#beginmodal) · [modalDepth](ExWatch.md#beginmodal) · [modalLimit](ExWatch.md#beginmodal) · [modalPeak](ExWatch.md#beginmodal) · [PostCapacity](ExWatch.md#post) · [setPostBudget](ExWatch.md#post) · [getPostBudget](ExWatch.md#post) · [setTimerCheckInterval](ExWatch.md#post) · [getTimerCheckInterval](ExWatch.md#post) · [postOverflows](ExWatch.md#post) · [Latest](ExWatch.md#post) · [post](ExWatch.md#post) · [postBatch](ExWatch.md#post) · [ExWatchGroup](ExWatch.md#exwatchgroup) · [enter](ExWatch.md#enter) · [leave](ExWatch.md#leave) · [isOwner](ExWatch.md#isowner) · [wakeup](ExWatch.md#wakeup) · [setHalt](ExWatch.md#sethalt) · [getHalt](ExWatch.md#sethalt) · [getTick](ExWatch.md#gettick) · [getTickMs](ExWatch.md#gettick) · [ExGetTickCount](ExWatch.md#gettick) |
| [ExMutex](ExMutex.md) | `libec2` / `libex2` | Provides recursive locks and scoped guards.<br>[lock](ExMutex.md#lock) · [trylock](ExMutex.md#lock) · [unlock](ExMutex.md#lock) · [isowner](ExMutex.md#lock) · [ExAutoLock](ExMutex.md#exautolock) |
| [ExEvCnt](ExEvCnt.md) | `libec2` / `libex2` | Adds signal values to an event counter and reads the total on Linux and Windows.<br>[ExEvCnt](ExEvCnt.md#exevcnt) · [fini](ExEvCnt.md#fini) · [getEvent](ExEvCnt.md#getevent) · [init](ExEvCnt.md#init) · [isSignaled](ExEvCnt.md#issignaled) · [operator int32](ExEvCnt.md#operator-int32) · [operator HANDLE](ExEvCnt.md#operator-int32) · [reset](ExEvCnt.md#reset) · [setEvent](ExEvCnt.md#setevent) · [signal](ExEvCnt.md#signal) |
| [ExMsg](ExMsg.md) | `libex2` | Sets up the arguments and coordinates of a window message.<br>[clear](ExMsg.md#clear) · [ExMsg](ExMsg.md#exmsg) · [set](ExMsg.md#set) |
| [Global](Global.md) | `libex2` | Posts messages and controls the main event loop.<br>[onXeventSample](Global.md#onxeventsample) · [Ex_PtrCancelled](Global.md#ex_ptrcancelled) · [ExMainLoop](Global.md#exmainloop) · [ExQuitMainLoop](Global.md#exquitmainloop) · [ExPostMessage](Global.md#expostmessage) · [ExEmitMessage](Global.md#exemitmessage) · [ExEmitPtrMsg](Global.md#exemitptrmsg) · [PostMessage](Global.md#postmessage) · [ExPeekMessage](Global.md#expeekmessage) |
| [ExMsgFifo](ExMsgFifo.md) | `libex2` | Copies messages by value and reclaims slots from expired messages.<br>[filter](ExMsgFifo.md#filter) · [getMessage](ExMsgFifo.md#getmessage) · [post](ExMsgFifo.md#post) · [seekMessage](ExMsgFifo.md#seekmessage) |

### Streams and sockets

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExIoHandle](ExIoHandle.md) | `libec2` / `libex2` | Owns a descriptor registered with a watch and reports I/O events to one linked receiver.<br>[ExIoEvent](ExIoHandle.md#exioevent) · [link](ExIoHandle.md#link) · [close](ExIoHandle.md#close) · [isOpen](ExIoHandle.md#isopen) · [getError](ExIoHandle.md#geterror) · [getHandle](ExIoHandle.md#gethandle) · [getWatch](ExIoHandle.md#getwatch) · [lifetime](ExIoHandle.md#lifetime) · [setWaitTimeout](ExIoHandle.md#setwaittimeout) · [setExpireTime](ExIoHandle.md#setexpiretime) · [getExpireTime](ExIoHandle.md#setexpiretime) · [refresh](ExIoHandle.md#setexpiretime) · [getModel](ExIoHandle.md#getmodel) · [Derived handles](ExIoHandle.md#derived-handles) |
| [ExStream](ExStream.md) | `libec2` / `libex2` | Reads and writes a nonblocking byte stream with bounded input and output buffers, and splits it into packets with a framer.<br>[adopt](ExStream.md#adopt) · [open](ExStream.md#open) · [write](ExStream.md#write) · [prepareBuffers](ExStream.md#preparebuffers) · [linkFramer](ExStream.md#linkframer) · [ExIoPacket](ExStream.md#linkframer) · [read](ExStream.md#read) · [readAll](ExStream.md#readall) · [skip](ExStream.md#skip) · [peek](ExStream.md#peek) · [available](ExStream.md#available) · [pending](ExStream.md#pending) · [flushAndClose](ExStream.md#flushandclose) · [close](ExStream.md#close) · [getState](ExStream.md#getstate) · [isPacket](ExStream.md#ispacket) · [setBufferLimits](ExStream.md#setbufferlimits) |
| [ExIoFifo](ExIoFifo.md) | `libec2` / `libex2` | Connects two processes with a named FIFO: a POSIX FIFO on Linux and a named pipe on Windows.<br>[create](ExIoFifo.md#create) · [open](ExIoFifo.md#open) · [close](ExIoFifo.md#close) · [path](ExIoFifo.md#path) · [Reference for derived streams](ExIoFifo.md#reference-for-derived-streams) |
| [ExIoOverlap](ExIoOverlap.md) | `libec2` / `libex2` | Reads and writes without blocking over completion-based I/O, as `ExStream` does for Windows files, pipes, and serial ports, with a replaceable OS port.<br>[ExIoOverlap](ExIoOverlap.md#exiooverlap) · [Port](ExIoOverlap.md#port) · [wake](ExIoOverlap.md#wake) · [read](ExIoOverlap.md#read) · [write](ExIoOverlap.md#write) · [cancel](ExIoOverlap.md#cancel) · [isReading](ExIoOverlap.md#isreading) · [ExIoOverlapWin32](ExIoOverlap.md#exiooverlapwin32) |
| [ExSerial](ExSerial.md) | `libec2` / `libex2` | Opens a serial port in raw mode and applies line settings.<br>[ExSerialConfig](ExSerial.md#exserialconfig) · [open](ExSerial.md#open) · [configure](ExSerial.md#configure) |
| [ExSockAddr](ExSockAddr.md) | `libec2` / `libex2` | Holds an IPv4, IPv6, or local socket address.<br>[parse](ExSockAddr.md#parse) · [resolve](ExSockAddr.md#resolve) · [local](ExSockAddr.md#local) · [loopback](ExSockAddr.md#loopback) · [anyIPv4](ExSockAddr.md#anyipv4) · [isValid](ExSockAddr.md#isvalid) · [getFamily](ExSockAddr.md#getfamily) · [getPort](ExSockAddr.md#getport) · [toString](ExSockAddr.md#tostring) · [data](ExSockAddr.md#data) |
| [ExSocket](ExSocket.md) | `libec2` / `libex2` | Connects a nonblocking TCP or local stream socket.<br>[connect](ExSocket.md#connect) · [adopt](ExSocket.md#adopt) · [localAddress](ExSocket.md#localaddress) · [peerAddress](ExSocket.md#peeraddress) · [setNoDelay](ExSocket.md#setnodelay) · [setKeepAlive](ExSocket.md#setkeepalive) |
| [ExServer](ExServer.md) | `libec2` / `libex2` | Listens on an address and hands incoming connections to sockets.<br>[listen](ExServer.md#listen) · [accept](ExServer.md#accept) · [localAddress](ExServer.md#localaddress) |
| [ExDatagram](ExDatagram.md) | `libec2` / `libex2` | Sends and receives UDP or local datagrams, also with the `ExStream` interface.<br>[open](ExDatagram.md#open) · [setPeer](ExDatagram.md#setpeer) · [getPeer](ExDatagram.md#setpeer) · [getSender](ExDatagram.md#setpeer) · [sendTo](ExDatagram.md#sendto) · [receiveFrom](ExDatagram.md#receivefrom) · [localAddress](ExDatagram.md#localaddress) |

### Rendering and coordinates

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExBox](ExBox.md) | `libex2` | Represents points, sizes, and rectangles and computes intersections and bounds.<br>[ExPoint](ExBox.md#expoint) · [ExSize](ExBox.md#exsize) · [ExRect](ExBox.md#exrect) · [ExBox](ExBox.md#exbox) · [set](ExBox.md#set) · [move](ExBox.md#move) · [inset](ExBox.md#inset) · [offset](ExBox.md#offset) · [center](ExBox.md#center) · [contain](ExBox.md#contain) · [valid](ExBox.md#valid) · [empty](ExBox.md#empty) · [intersect](ExBox.md#intersect) · [isIntersect](ExBox.md#isintersect) · [join](ExBox.md#join) |
| [ExRegion](ExRegion.md) | `libex2` | Combines sets of rectangles and queries containment and clipping bounds.<br>[bindStorage](ExRegion.md#exregion) · [overflowed](ExRegion.md#exregion) · [poolFailed](ExRegion.md#exregion) · [ExRegion](ExRegion.md#exregion) · [combine](ExRegion.md#combine) · [intersect](ExRegion.md#intersect) · [subtract](ExRegion.md#subtract) · [x_or](ExRegion.md#x_or) · [contain](ExRegion.md#contain) · [empty](ExRegion.md#empty) · [equal](ExRegion.md#equal) · [getClipRect](ExRegion.md#getcliprect) · [getRects](ExRegion.md#getrects) · [move](ExRegion.md#move) · [shrink](ExRegion.md#shrink) · [setRect](ExRegion.md#setrect) · [setEmpty](ExRegion.md#setempty) · [copy](ExRegion.md#copy) · [clear](ExRegion.md#clear) |
| [ExCanvas](ExCanvas.md) | `libex2` | Initializes and resizes a window’s drawing buffer.<br>[dc (ExAppGdc*)](ExCanvas.md#dc) · [init (ExImage::Buffer)](ExCanvas.md#init) · [init](ExCanvas.md#init) · [resize](ExCanvas.md#resize) · [ensureSize](ExCanvas.md#resize) · [frameFailed](ExCanvas.md#framefailed) |
| [ExImage](ExImage.md) | `libex2` | Creates and loads images, fills rectangles, and copies pixels.<br>[init (ExImage::Buffer)](ExImage.md#init) · [create](ExImage.md#create) · [init](ExImage.md#init) · [clear](ExImage.md#clear) · [load](ExImage.md#load) · [loadFd](ExImage.md#loadfd) · [savePng](ExImage.md#savepng) · [savePngFd](ExImage.md#savepngfd) · [getPixel](ExImage.md#getpixel) · [setPixel](ExImage.md#setpixel) · [fill](ExImage.md#fill) · [makeTrans](ExImage.md#maketrans) · [makeGhost](ExImage.md#makeghost) · [applyOpacity](ExImage.md#applyopacity) · [grayscale](ExImage.md#grayscale) · [invert](ExImage.md#invert) · [flip](ExImage.md#flip) · [scaleFrom](ExImage.md#scalefrom) · [rotateFrom](ExImage.md#rotatefrom) · [exglMarkReadOnly](ExImage.md#exglmarkreadonly) · [fillBox](ExImage.md#fillbox) · [fillBoxRgb](ExImage.md#fillboxrgb) · [fillBoxAlpha](ExImage.md#fillboxalpha) · [drawBox](ExImage.md#drawbox) · [blit](ExImage.md#blit) · [blitRgb](ExImage.md#blitrgb) · [blitAlpha](ExImage.md#blitalpha) · [blitAlphaOver](ExImage.md#blitalphaover) |
| [Exgl](AppCr.md#exgl) · [ExglCtx](AppCr.md#exgl) · [exgl_create](AppCr.md#exgl_create) · [AppCr](AppCr.md) | `libex2` · `appcommon` | Draws inside the damaged region, edits pixels, and reads or writes PNG data.<br>[ExglPoint](AppCr.md#exgl) · [ExglSize](AppCr.md#exgl) · [ExglRect](AppCr.md#exgl) · [ExglBox](AppCr.md#exgl) · [ExglColor](AppCr.md#exgl) · [AppCr](AppCr.md#appcr) · [cr](AppCr.md#appcr) · [operator cairo_t*](AppCr.md#appcr) · [fill_rect_rgba](AppCr.md#fill_rect_rgba) · [Face](AppCr.md#face) · [Face::initFtLib](AppCr.md#face) · [Face::load](AppCr.md#face) · [Face::destroy](AppCr.md#face) · [Face::finiFtLib](AppCr.md#face) · [set_font](AppCr.md#set_font) · [show_text](AppCr.md#show_text) · [text_align](AppCr.md#text_align) · [text_extent](AppCr.md#text_extent) · [cairo_surface_flush](AppCr.md#cairo_surface_flush) · [cairo_surface_write_to_png](AppCr.md#cairo_surface_write_to_png) · [cairo_scaled_font_text_to_glyphs](AppCr.md#cairo_scaled_font_text_to_glyphs) |
| [ExRender](ExRender.md) | `libex2` | Computes occluded and damaged regions of a window and draws to the canvas.<br>[render](ExRender.md#render) |
| [ExScreenTransform](ExScreenTransform.md) | `libex2` | Rotates and flips the display and maps touch input back to logical coordinates.<br>[ExScreenTransform](ExScreenTransform.md#exscreentransform) · [logicalSize](ExScreenTransform.md#logicalsize) · [matrix](ExScreenTransform.md#matrix) · [physicalSize](ExScreenTransform.md#physicalsize) · [setFlip](ExScreenTransform.md#setflip) · [setPhysicalSize](ExScreenTransform.md#setphysicalsize) · [setRotation](ExScreenTransform.md#setrotation) · [toLogical](ExScreenTransform.md#tological) · [toPhysical](ExScreenTransform.md#tophysical) |
