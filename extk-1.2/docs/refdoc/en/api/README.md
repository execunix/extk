# libec2 · libex2 · libextk API Reference

[Reference home](../../README.en.md) · [Class and member index](#api-index) · [PNG example](#examples) · [Run standalone examples](#run-standalone-examples) · [App index](../app/README.md) · [Building and using the libraries](../../../../libextk/README.en.md) · [Change log](../../libextk.en.md) · [한국어](../../ko/api/README.md)

Console and UX apps share the callback, event loop, timer, and communication APIs. Link console apps with `libec2` and UX apps with `libex2`. Each executable links only one of these libraries.

| App | Public header | Static link order | Features |
| --- | --- | --- | --- |
| Console app | [`<ec2.h>`](../../../../libex2/ec2.h) | `libec2` | Shared APIs without a GUI |
| UX app | [`<ex2.h>`](../../../../libex2/ex2.h) | `libex2` | Shared APIs plus windows, widgets, input handling, and rendering |
| UX app with the toolkit | [`<extk.h>`](../../../../libextk/extk.h) | `libextk` → `libex2` | Additional buttons, list views, layouts, and dialogs |

In a console app, register the main thread with [ExInitProcess](ExThread.md#exinitprocess) and initialize the Main Watch with [ExWatch::init](ExWatch.md#init). See [appcore](../app/appcore.md) for communication test examples.

For UX apps, this reference covers fb0 and X11 on Linux and explains differences in window behavior on Windows.
The entries follow the format of the [QNX C Library Reference](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/summary.html)
and the [Photon callback documentation](https://www.qnx.com/developers/docs/6.4.1/photon/lib_ref/pt/ptaddcallbacks.html).

## Getting started with libex2

1. Register the main thread with [ExApp::init](ExApp.md#init) and initialize the Main Watch with [ExWatch::init](ExWatch.md#init). Run the remaining steps in the [ExApp::runGui](ExApp.md#rungui) or [EtHost::runGui](EtHost.md#rungui) callback.
2. Create the window and child widgets with [ExWindow::create](ExWindow.md#create) and [ExWidget::create](ExWidget.md#create). Use `init()` on objects you own.
3. Assign an [ExDrawFunc](ExCallback.md#exdrawfunc) and connect input with [addListener](ExWidget.md#addlistener). See the [pointer event sequence](ExCallback.md#ex_cbactivate) for the difference between pressing and clicking.
4. Display the window with [showWindow](ExWindow.md#showwindow) and process messages in [ExMainLoop](Global.md#exmainloop). See the [startup and shutdown example](ExApp.md#examples) for cleanup order.

## Class hierarchy

Trace the base classes of `ExWindow` in the [libex2 diagram](ClassHierarchy.md#libex2). The [toolkit diagram](ClassHierarchy.md#libextk) shows where `EtButton` and the XML control `EtXmlButton` diverge. The [C++17 example](ClassHierarchy.md#examples) checks widget parents and base classes separately.
See [Palette and XML tags](ClassHierarchy.md#palette-and-xml-tags) for the mapping from `<ListView>`, `<Surface>`, and `<Dialog>` to `EtXmlListView`, `EtXmlSurface`, and `EtXmlDialog`, respectively.

## Applications

See the [application reference](../app/README.md) for command-line arguments, controls, and examples.

| Program | Features to explore |
| --- | --- |
| [appcore](../app/appcore.md) | Tests for watches, callbacks, timers, and communication in `libec2` |
| [appdemo](../app/appdemo.md) | Widget trees, display updates, menus, popups, and [selecting the EXGL renderer](../app/appdemo.md#exgl) · [Blending benchmark](../app/appdemo.md#compare-exgl-blending-performance) |
| [appdemo2](../app/appdemo2.md) | List views, dialogs, keyboard focus, and command-driven UI tests |
| [apptetris](../app/apptetris.md) | EtHost keyboard input, a drop timer bound to the widget lifetime, and partial redraws |
| [extkbldr](../app/extkbldr.md) | Editing and previewing XML screens, generating C++ code, and running projects |

## Public headers

- [`<ec2.h>`](../../../../libex2/ec2.h) provides the event loop, [listener links](ExLink.md), [lifetime management](ExLife.md), and nonblocking [streams](ExStream.md), [serial ports](ExSerial.md), and [sockets](ExSocket.md). In a console app, include this header before other EXTK headers or define `EX_CORE_ONLY` in every translation unit.
- [`<ex2.h>`](../../../../libex2/ex2.h) provides the shared APIs plus [ExWindow](ExWindow.md), [ExWidget](ExWidget.md), [focus navigation](ExFocusScope.md), [screen coordinate transforms](ExScreenTransform.md), and [rendering](ExRender.md).
- [`<extk.h>`](../../../../libextk/extk.h) provides [buttons](EtButton.md), [button groups](EtButtonGroup.md), [standard widgets](../../../../libextk/etwidget.h), layouts, dialogs, [list views](EtListView.md), and the single-line UTF-8 input field [EtTextField](EtTextField.md). You can use these directly in C++ without an XML document.
- The [EXGL build](../../../../libextk/README.en.md#choosing-a-renderer-for-buttons-and-list-views) exposes [buttons](EtButton.md), [button groups](EtButtonGroup.md), layouts, and [list views](EtListView.md) in `<extk.h>`. Use the default Cairo build for text input and XML.
- [`<etbuilder.h>`](../../../../libextk/etbuilder.h) includes `<extk.h>` and provides [XML screen loading](../../../../libextk/etdoc.h), project management, code generation, and a [window host](EtHost.md). See the [widget reference](../../../../extkbldr/WIDGETS.md) for the properties and events of each XML tag.

## Common tasks

| Task | Call sequence and usage notes |
| --- | --- |
| Show a full-screen window | Call [showFullScreen](ExWindow.md#showfullscreen) after [init](ExWindow.md#init). [isFullScreen](ExWindow.md#isfullscreen) returns the request state stored in the window. |
| Handle button clicks | [init](EtButton.md#init) → [link](ExWidget.md#link) → [unlink](ExLink.md#unlink). Discarding the handle leaves the listener registered. |
| Get a dialog result | Initialize the dialog with [initDialog](EtDialog.md#initdialog) or use [createBackdrop](EtDialog.md#createbackdrop) to create a dialog with a backdrop. After laying out the children, call [open](EtDialog.md#open) with a completion callback or [exec](EtDialog.md#exec) to wait for the result. |
| Save a screen without a display | Pass `Headless` to [EtHost](EtHost.md) when calling `open()`. Resize with `resizeHeadless()` if needed, then call `renderPng()`. [Example](../../../../libextk/README.en.md#saving-a-png-without-a-display) |
| Edit a line of text | Call `setValue()` on [EtTextField](EtTextField.md) to set the initial value. Press Enter or move focus away to commit changes. Press Esc to restore the previous value. |
| Talk to a device or a network peer | Open an [ExSerial](ExSerial.md#open) or [connect](ExSocket.md#connect) an [ExSocket](ExSocket.md), [link](ExIoHandle.md#link) a receiver, then [write](ExStream.md#write) and read on `Readable`. Close handles before the watch. [ExServer](ExServer.md) accepts connections and [ExDatagram](ExDatagram.md) sends datagrams. |
| Search and display Hangul | Compare [NFC-normalized strings](EtTextLayout.md#etnormalizenfc) and navigate the original text by [grapheme byte boundaries](EtTextLayout.md#etgraphemeboundaries). [Cairo and HarfBuzz settings](EtTextLayout.md#shape) · [Hangul and NFC example](EtTextLayout.md#check-hangul-and-nfc) |
| Refresh a list view | Attach the model with [setModel](EtListView.md#setmodel). Call [refresh](EtListView.md#refresh) when the data changes. Detach the model from the list view before destroying it. |
| Display a worker image | Copy the handle from [producer()](EtSurface.md#producer) to the worker and call [publish()](EtSurface.md#producerpublish) there. Call [present()](EtSurface.md#present) from a GUI timer to select the latest frame. |
| Arrange child widgets | Use the dimensions supplied to [layout](ExWidget.md#layout). Register children with [addWidget](EtLayout.md#addwidget), then call [apply](EtHBoxLayout.md#apply). |
| Schedule work | [initBound](ExTimer.md#initbound) → [start](ExTimer.md#start). To notify the GUI from a worker thread, pass a lifetime token to [ExPostMessage](Global.md#expostmessage). |
| Redraw part of a screen | [damage](ExWidget.md#damage) → [render](ExWindow.md#render) → [toPhysical](ExScreenTransform.md#tophysical). Use [toLogical](ExScreenTransform.md#tological) for touch input. |

## Reading an entry

- Class names start with `Ex` in `libec2` and `libex2` and with `Et` in `libextk`. Check **Library** to see which library provides each entry.
- Letters such as `A`, `B`, `C`, and `W` in function and callback signatures denote template parameters.
- **Synopsis** lists the declarations within a class, grouping overloads by name. See [Global](Global.md) for event loop and messaging functions.
- In **Synopsis**, a trailing `const` means you can call the member on a read-only object. A function marked `noexcept` cannot propagate an exception to its caller.
- **Arguments**, **Description**, and **Returns** describe argument lifetimes, call order, and failure conditions. **Value** gives the value of a constant.
- In **Library**, `libec2` / `libex2` means that both libraries provide the API. For shared APIs, include `<ec2.h>` in a console app even when **Synopsis** shows `<ex2.h>`. Use `-Ilibex2` for either header. Arrows indicate static link order.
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

## Examples

[buttons.cpp](../../examples/buttons.cpp) uses [EtHost](EtHost.md) in `Headless` mode to save the same two buttons before and after a resize. It adds a 12-pixel margin on each side of the [EtHBoxLayout example](EtHBoxLayout.md#examples).

| Output file | Window size | Back / Next widths | Rendered output |
| --- | --- | --- | --- |
| `buttons.png` | 232 × 64 | 80 / 120 | ![Back and Next buttons separated by an 8-pixel gap](img/buttons.png) |
| `buttons-wide.png` | 352 × 64 | 120 / 200 | ![Back grows by 40 pixels and Next grows by 80 pixels](img/buttons-wide.png) |

After reserving the margins, the gap, and a minimum width of 40 pixels per button, the layout divides the remaining space in a 1-to-2 ratio. Apply the initial layout explicitly. When `resizeHeadless()` changes the size, the host calls the receiver linked to `onResize`.

```cpp
#include <extk.h>
#include <ethost.h>

int main(int argc, char* argv[]) {
    EtHost host(argc, argv);
    host.setBackdrop(0xffe5edf3U);
    if (!host.open("Buttons", 232, 64, EtHost::Headless)) return host.finish(1);

    EtButton back, next;
    back.init(host.window(), "back", "Back");
    next.init(host.window(), "next", "Next");

    EtHBoxLayout row;
    row.setMargin(12);
    row.setSpacing(8);
    row.addWidget(&back, 1, 40);
    row.addWidget(&next, 2, 40);
    (void)host.onResize.link(host.lifetime(), [&row](EtHost*, const EtHostSize* size) {
        row.apply(ExRect(0, 0, size->width, size->height));
    });
    row.apply(ExRect(0, 0, 232, 64)); // the initial layout

    const bool ok = host.renderPng("buttons.png")
                 && host.resizeHeadless(352, 64)
                 && host.renderPng("buttons-wide.png");
    return host.finish(ok ? 0 : 1);
}
```

Run these commands from `extk-1.2/` on a Linux x86-64 host with the Cairo debug configuration and no cross SDK loaded. The program uses the X11 libraries but needs no X server. Compare the sizes printed by `file` with the table above. Both PNGs remain in `$demo`.

```sh
make CONF_X11=y RENDERER=cairo libextk
demo=$(mktemp -d)
g++ -std=c++17 -DCONF_X11 -Ilibex2 -Ilibextk docs/refdoc/examples/buttons.cpp \
    out/dbg/libextk_x11_x64.a out/dbg/libex2_x11_x64.a \
    -lX11 -lcairo -lpthread -lm -lz -lpng16 -ljpeg -lpixman-1 -lfreetype -lfontconfig \
    -lharfbuzz -licui18n -licuuc -licudata \
    -o "$demo/buttons"
(cd "$demo" && DISPLAY= ./buttons && file buttons.png buttons-wide.png)
```

### Run standalone examples

Run these commands from `extk-1.2/` on a Linux x86-64 host without a cross SDK. The commands extract the first C++ block containing `main()` from the `Examples` section of the selected page, build it with Cairo, and run it. `ExEvent` prints `count=3 pending=0`. Set `example=ExCairo` to write `$demo/marker.png`.

| Topic | Runnable examples |
| --- | --- |
| Startup and input | [ExApp](ExApp.md#examples) · [ExWindow](ExWindow.md#examples) · [ExWidget](ExWidget.md#examples) · [ExCallback](ExCallback.md#examples) · [ExGate](ExGate.md#examples) |
| Threads and events | [ExThread](ExThread.md#examples) · [ExWatch](ExWatch.md#examples) · [ExMutex](ExMutex.md#examples) · [ExEvent](ExEvent.md#examples) · [ExTimer](ExTimer.md#examples) |
| Paths and messages | [ExPath](ExPath.md#examples) · [ExMsg](ExMsg.md#examples) · [ExMsgFifo](ExMsgFifo.md#examples) |
| Streams and sockets | [ExIoHandle](ExIoHandle.md#examples) · [ExStream](ExStream.md#examples) · [ExIoFifo](ExIoFifo.md#examples) · [ExIoOverlap](ExIoOverlap.md#examples) · [ExSerial](ExSerial.md#examples) · [ExSockAddr](ExSockAddr.md#examples) · [ExSocket](ExSocket.md#examples) · [ExServer](ExServer.md#examples) · [ExDatagram](ExDatagram.md#examples) |
| Drawing and coordinates | [ExCanvas](ExCanvas.md#examples) · [ExCairo](ExCairo.md#examples) · [ExImage](ExImage.md#examples) · [ExBox](ExBox.md#examples) · [ExRegion](ExRegion.md#examples) · [ExRender](ExRender.md#examples) |

```sh
make CONF_X11=y RENDERER=cairo libex2
example=ExEvent
demo=$(mktemp -d)
awk '/^## Examples$/ {examples=1}
     examples && /^```cpp$/ {code=1; body=""; next}
     code && /^```$/ {
         if (body ~ /int main\(/) {printf "%s", body; exit}
         code=0
     }
     code {body=body $0 ORS}' "docs/refdoc/en/api/$example.md" > "$demo/$example.cpp"
g++ -std=c++17 -DCONF_X11 -Ilibex2 "$demo/$example.cpp" \
    out/dbg/libex2_x11_x64.a -lX11 -lcairo -lpthread -lm -lz -lpng16 -ljpeg \
    -lpixman-1 -lfreetype -lfontconfig -o "$demo/$example"
(cd "$demo" && DISPLAY= "./$example")
```

## API index

### Widgets and input

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExCallback](ExCallback.md) | `libec2` / `libex2` | Registers callbacks and checks invocation order and return codes. `libex2` handles widget input and drawing. Typed listeners use four buckets. Use `ExCallback::unbind()` to remove one registration.<br>[ExCallback](ExCallback.md#excallback) · [ExPolyFunc](ExCallback.md#expolyfunc) · [ExCallbackPool](ExCallback.md#excallbackpool) · [ExCallback::bind](ExCallback.md#bind) · [ExCallback::rebind](ExCallback.md#rebind) · [ExCallbackList](ExCallback.md#excallbacklist) · [ExListenerList](ExCallback.md#exlistenerlist) · [ExDrawFunc](ExCallback.md#exdrawfunc) · [ExFlushFunc](ExCallback.md#exflushfunc) · [ExCbInfo](ExCallback.md#excbinfo) · [ExCallbackType](ExCallback.md#excallbacktype) · [ExCallbackRet](ExCallback.md#excallbackret) · [ExIsHalt](ExCallback.md#excallbackret) · [Ex_CbActivate](ExCallback.md#ex_cbactivate) |
| [ExWidget](ExWidget.md) | `libex2` | Manages the widget tree, geometry, visibility, and event listeners.<br>[init](ExWidget.md#init) · [create](ExWidget.md#create) · [getParent](ExWidget.md#getparent) · [getWindow](ExWidget.md#getwindow) · [getChildHead](ExWidget.md#getchildhead) · [getChildTail](ExWidget.md#getchildtail) · [getBroPrev](ExWidget.md#getbroprev) · [getBroNext](ExWidget.md#getbronext) · [attachHead](ExWidget.md#attachhead) · [attachTail](ExWidget.md#attachtail) · [detachParent](ExWidget.md#detachparent) · [detachAll](ExWidget.md#detachall) · [toFront](ExWidget.md#tofront) · [toBack](ExWidget.md#toback) · [next](ExWidget.md#next) · [prev](ExWidget.md#prev) · [last](ExWidget.md#last) · [seekNext](ExWidget.md#seeknext) · [seekPrev](ExWidget.md#seekprev) · [seekLast](ExWidget.md#seeklast) · [enumBackToFront](ExWidget.md#enumbacktofront) · [enumFrontToBack](ExWidget.md#enumfronttoback) · [layout](ExWidget.md#layout) · [setArea](ExWidget.md#setarea) · [setPos](ExWidget.md#setpos) · [setSize](ExWidget.md#setsize) · [getBox](ExWidget.md#getbox) · [getRect](ExWidget.md#getrect) · [calcRect](ExWidget.md#calcrect) · [calcBox](ExWidget.md#calcbox) · [damage](ExWidget.md#damage) · [dumpImage](ExWidget.md#dumpimage) · [setOpaque](ExWidget.md#setopaque) · [setOpaqueRegion](ExWidget.md#setopaqueregion) · [setFlags](ExWidget.md#setflags) · [getFlags](ExWidget.md#getflags) · [setSelect](ExWidget.md#setselect) · [isSelectable](ExWidget.md#isselectable) · [getPointOwner](ExWidget.md#getpointowner) · [getSelectable](ExWidget.md#getselectable) · [realize](ExWidget.md#realize) · [unrealize](ExWidget.md#unrealize) · [setVisible](ExWidget.md#setvisible) · [isVisible](ExWidget.md#isvisible) · [isFlagVisible](ExWidget.md#isflagvisible) · [destroy](ExWidget.md#destroy) · [lifetime](ExWidget.md#lifetime) · [link](ExWidget.md#link) · [addListener](ExWidget.md#addlistener) · [removeListener](ExWidget.md#removelistener) · [invokeListener](ExWidget.md#invokelistener) |
| [ExWindow](ExWindow.md) | `libex2` | Manages top-level windows, full-screen mode, pointer capture, keyboard focus, and display updates on X11, fb0, and Windows.<br>[create](ExWindow.md#create) · [init](ExWindow.md#init) · [showWindow](ExWindow.md#showwindow) · [hideWindow](ExWindow.md#hidewindow) · [setTitle](ExWindow.md#settitle) · [showFullScreen](ExWindow.md#showfullscreen) · [isFullScreen](ExWindow.md#isfullscreen) · [getHwnd](ExWindow.md#gethwnd) · [destroy](ExWindow.md#destroy) · [getCapture](ExWindow.md#getcapture) · [setCapture](ExWindow.md#setcapture) · [render](ExWindow.md#render) · [flush](ExWindow.md#flush) · [paint](ExWindow.md#paint) · [addFilter](ExWindow.md#addfilter) · [removeFilter](ExWindow.md#removefilter) · [addHandler](ExWindow.md#addhandler) · [removeHandler](ExWindow.md#removehandler) · [exmsg](ExWindow.md#exmsg) · [repeatMsg](ExWindow.md#repeatmsg) · [onRepeatBut](ExWindow.md#onrepeatbut) · [giveFocus](ExWindow.md#givefocus) · [moveFocus](ExWindow.md#movefocus) · [getFocused](ExWindow.md#getfocused) |
| [EtButton](EtButton.md) | `libextk` | Provides a basic button with a text label and an enabled state.<br>[linkGroup](EtButton.md#linkgroup) · [getText](EtButton.md#gettext) · [init](EtButton.md#init) · [isEnabled](EtButton.md#isenabled) · [setEnabled](EtButton.md#setenabled) · [setText](EtButton.md#settext) |
| [EtButtonGroup](EtButtonGroup.md) | `libextk` | Assigns IDs within a button group and manages single or multiple selections.<br>[addButton](EtButtonGroup.md#addbutton) · [changed](EtButtonGroup.md#changed) · [checkedId](EtButtonGroup.md#checkedid) · [isChecked](EtButtonGroup.md#ischecked) · [setCheckedId](EtButtonGroup.md#setcheckedid) · [setExclusive](EtButtonGroup.md#setexclusive) |
| [ExFocusScope](ExFocusScope.md) | `libex2` | Moves focus and dispatches key events within a specified subtree.<br>[activate](ExFocusScope.md#activate) · [available](ExFocusScope.md#available) · [dispatchKey](ExFocusScope.md#dispatchkey) · [ExFocusScope](ExFocusScope.md#exfocusscope) · [move](ExFocusScope.md#move) |
| [EtDialog](EtDialog.md) | `libextk` | Opens a dialog inside a window and reports whether the user accepted or rejected it.<br>[accept](EtDialog.md#accept) · [active](EtDialog.md#active) · [Completion](EtDialog.md#completion) · [createBackdrop](EtDialog.md#createbackdrop) · [exec](EtDialog.md#exec) · [initDialog](EtDialog.md#initdialog) · [isActive](EtDialog.md#isactive) · [onChar](EtDialog.md#onchar) · [onKeyDown](EtDialog.md#onkeydown) · [onWheel](EtDialog.md#onwheel) · [openInline](EtDialog.md#open) · [open](EtDialog.md#open) · [reject](EtDialog.md#reject) · [setCancelButton](EtDialog.md#setcancelbutton) · [setDefaultButton](EtDialog.md#setdefaultbutton) · [setVisible](EtDialog.md#setvisible) |
| [EtSurface](EtSurface.md) | `libextk` | Displays the latest Cairo frame completed by a worker.<br>[init](EtSurface.md#init) · [producer](EtSurface.md#producer) · [Producer::publish](EtSurface.md#producerpublish) · [present](EtSurface.md#present) · [~EtSurface](EtSurface.md#etsurface) |

### Text and input methods

| Interface | Library | Purpose and entries |
| --- | --- | --- |
| [ExPath](ExPath.md) | `libec2` / `libex2` | Split and join paths and query the executable and current working directory.<br>[isSeparator](ExPath.md#isseparator) · [normalizeSeparators](ExPath.md#isseparator) · [lastSeparator](ExPath.md#isseparator) · [isAbsolute](ExPath.md#isseparator) · [joinSeparator](ExPath.md#isseparator) · [dirName](ExPath.md#dirname) · [baseName](ExPath.md#dirname) · [fileStem](ExPath.md#dirname) · [extension](ExPath.md#dirname) · [join](ExPath.md#join) · [executablePath](ExPath.md#executablepath) · [currentDirectory](ExPath.md#executablepath) |
| [ExIconv](ExIconv.md) | `libec2` / `libex2` | Validates UTF-8 and converts wide text, UTF-32, and Windows paths.<br>[exValidUtf8](ExIconv.md#exvalidutf8) · [exUtf8ToWide](ExIconv.md#exutf8towide) · [exWideToUtf8](ExIconv.md#exwidetoutf8) · [exUtf8ToU32](ExIconv.md#exutf8tou32) · [exU32ToUtf8](ExIconv.md#exu32toutf8) · [exWin32Path](ExIconv.md#exwin32path) · [mbs2wcs](ExIconv.md#mbs2wcs) · [wcs2mbs](ExIconv.md#wcs2mbs) · [wcs2utf8](ExIconv.md#wcs2utf8) |
| [EtHost](EtHost.md) | `libextk` | Manages windows and event loops and routes key and composition events.<br>[runGui](EtHost.md#rungui) · [open](EtHost.md#open) · [renderPng](EtHost.md#renderpng) · [dispatchKey](EtHost.md#dispatchkey) · [dispatchTextInput](EtHost.md#dispatchtextinput) · [Input gates](EtHost.md#input-gates) · [run](EtHost.md#run) |
| [EtTextInput](EtTextInput.md) | `libextk` | Handles composition, commits, cancellation, focus changes, and candidate placement.<br>[EtTextInput](EtTextInput.md#ettextinput) · [EtTextInputTarget](EtTextInput.md#ettextinputtarget) · [EtInputMethod](EtTextInput.md#etinputmethod) · [character](EtTextInput.md#character) |
| [EtHangulInput](EtHangulInput.md) | `libextk` | Composes Hangul from Dubeolsik and Cheonjiin input.<br>[inputJamo](EtHangulInput.md#inputjamo) · [inputCheonjiin](EtHangulInput.md#inputcheonjiin) · [preedit](EtHangulInput.md#preedit) · [dispatch](EtHangulInput.md#dispatch) |
| [EtTextField](EtTextField.md) | `libextk` | Edits a single line and validates the resulting value.<br>[create](EtTextField.md#create) · [setValue](EtTextField.md#setvalue) · [moveCaret](EtTextField.md#movecaret) · [textInput](EtTextField.md#textinput) · [commit](EtTextField.md#commit) |
| [EtTextLayout](EtTextLayout.md) | `libextk` | Finds grapheme boundaries with ICU and lays out a line with Cairo or HarfBuzz.<br>[etGraphemeBoundaries](EtTextLayout.md#etgraphemeboundaries) · [etNormalizeNfc](EtTextLayout.md#etnormalizenfc) · [shape](EtTextLayout.md#shape) · [xAt](EtTextLayout.md#xat) · [draw](EtTextLayout.md#draw) |

### List views and data

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [EtListModel](EtListModel.md) | `libextk` | Supplies the row count and text for each row when the list view requests them.<br>[rowCount](EtListModel.md#rowcount) · [text](EtListModel.md#text) · [~EtListModel](EtListModel.md#etlistmodel) |
| [EtListView](EtListView.md) | `libextk` | Reuses visible rows and handles selection and scrolling.<br>[CbSelect](EtListView.md#cbselect) · [getCount](EtListView.md#getcount) · [getItemText](EtListView.md#getitemtext) · [getOffset](EtListView.md#getoffset) · [getSelect](EtListView.md#getselect) · [init](EtListView.md#init) · [maxOffset](EtListView.md#maxoffset) · [moveSelect](EtListView.md#moveselect) · [onKeyDown](EtListView.md#onkeydown) · [refresh](EtListView.md#refresh) · [scrollBy](EtListView.md#scrollby) · [setItems](EtListView.md#setitems) · [setModel](EtListView.md#setmodel) · [setOffset](EtListView.md#setoffset) · [setSelect](EtListView.md#setselect) |

### Layouts

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [EtLayout](EtLayout.md) | `libextk` | Manages the margins, spacing, and widget list common to all layouts.<br>[addWidget](EtLayout.md#addwidget) · [setMargin](EtLayout.md#setmargin) · [setSpacing](EtLayout.md#setspacing) |
| [EtHBoxLayout](EtHBoxLayout.md) | `libextk` | Arranges items horizontally, allocating widths by minimum width and weight.<br>[apply](EtHBoxLayout.md#apply) |
| [EtVBoxLayout](EtVBoxLayout.md) | `libextk` | Arranges items vertically, allocating heights by minimum height and weight.<br>[apply](EtVBoxLayout.md#apply) |
| [EtGridLayout](EtGridLayout.md) | `libextk` | Places widgets in order in a grid with a specified number of columns.<br>[apply](EtGridLayout.md#apply) · [EtGridLayout](EtGridLayout.md#etgridlayout) · [setRowSpacing](EtGridLayout.md#setrowspacing) |
| [EtStackLayout](EtStackLayout.md) | `libextk` | Assigns the same area to multiple pages and selects which page to display.<br>[apply](EtStackLayout.md#apply) · [setCurrentIndex](EtStackLayout.md#setcurrentindex) |

### Links and lifetimes

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExLink](ExLink.md) | `libec2` / `libex2` | Checks or unlinks a registered listener.<br>[linked](ExLink.md#linked) · [unlink](ExLink.md#unlink) · [ExLink](ExLink.md#exlink) |
| [ExLife](ExLife.md) | `libec2` / `libex2` | Issues lifetime tokens owned by the receiver and invalidates them together.<br>[ExLife](ExLife.md#exlife) · [invalidate](ExLife.md#invalidate) · [weak](ExLife.md#weak) |
| [ExWeakLife](ExWeakLife.md) | `libec2` / `libex2` | Checks whether a token has expired without extending the receiver's lifetime.<br>[ExWeakLife](ExWeakLife.md#exweaklife) · [expired](ExWeakLife.md#expired) |
| [ExGate](ExGate.md) | `libec2` / `libex2` | Passes a sender's calls to its single listener with one callback bound to the receiver's lifetime, and can block them.<br>[ExGate](ExGate.md#exgate) · [link](ExGate.md#link) · [linked](ExGate.md#linked) · [unlink](ExGate.md#unlink) · [block](ExGate.md#block) · [blocked](ExGate.md#block) · [unblock](ExGate.md#block) · [invoke](ExGate.md#invoke) · [ExGateOf](ExGate.md#exgateof) |
| [ExTimer](ExTimer.md) | `libec2` / `libex2` | Schedules a one-shot or recurring callback on the event loop.<br>[ExTimer](ExTimer.md#extimer) · [fini](ExTimer.md#fini) · [init](ExTimer.md#init) · [initBound](ExTimer.md#initbound) · [isActive](ExTimer.md#isactive) · [operator uint64](ExTimer.md#operator-uint64) · [setup](ExTimer.md#setup) · [start](ExTimer.md#start) · [stop](ExTimer.md#stop) · [tick](ExTimer.md#tick) |

### Messages and the event loop

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExApp](ExApp.md) | `libex2` | Registers the main thread, starts the GUI thread, and manages X11 connections and widget lifetimes.<br>[init](ExApp.md#init) · [runGui](ExApp.md#rungui) · [mainWnd](ExApp.md#mainwnd) · [initX11](ExApp.md#initx11) · [finiX11](ExApp.md#finix11) · [collect](ExApp.md#collect) · [fini](ExApp.md#fini) |
| [ExThread](ExThread.md) | `libec2` / `libex2` | Starts a worker and waits for it to finish.<br>[create](ExThread.md#create) · [join](ExThread.md#join) · [self](ExThread.md#self) · [getState](ExThread.md#getstate) · [ExInitProcess](ExThread.md#exinitprocess) · [ExFiniProcess](ExThread.md#exfiniprocess) · [ExGetCurrentTime](ExThread.md#exgetcurrenttime) · [ExThreadGetTime](ExThread.md#exthreadgettime) |
| [ExWatch](ExWatch.md) | `libec2` / `libex2` | Monitors I/O and timers, protects watch state with a lock, and delivers work between watches with a 64-slot queue. Only `libex2` provides modal loops.<br>[init](ExWatch.md#init) · [fini](ExWatch.md#fini) · [ioAdd](ExWatch.md#ioadd) · [ioMod](ExWatch.md#iomod) · [ioDel](ExWatch.md#iodel) · [beginModal](ExWatch.md#beginmodal) · [runModal](ExWatch.md#beginmodal) · [endModal](ExWatch.md#beginmodal) · [cancelModal](ExWatch.md#beginmodal) · [modalDepth](ExWatch.md#beginmodal) · [modalLimit](ExWatch.md#beginmodal) · [modalPeak](ExWatch.md#beginmodal) · [PostCapacity](ExWatch.md#post) · [post](ExWatch.md#post) · [postBatch](ExWatch.md#post) · [ExWatchGroup](ExWatch.md#exwatchgroup) · [enter](ExWatch.md#enter) · [leave](ExWatch.md#leave) · [isOwner](ExWatch.md#isowner) · [wakeup](ExWatch.md#wakeup) · [setHalt](ExWatch.md#sethalt) · [getHalt](ExWatch.md#sethalt) · [getTick](ExWatch.md#gettick) · [getTickMs](ExWatch.md#gettick) · [ExGetTickCount](ExWatch.md#gettick) |
| [ExMutex](ExMutex.md) | `libec2` / `libex2` | Provides recursive locks and scoped guards.<br>[lock](ExMutex.md#lock) · [trylock](ExMutex.md#lock) · [unlock](ExMutex.md#lock) · [isowner](ExMutex.md#lock) · [ExAutoLock](ExMutex.md#exautolock) |
| [ExEvent](ExEvent.md) | `libec2` / `libex2` | Accumulates and reads signals on Linux and Windows.<br>[ExEvent](ExEvent.md#exevent) · [fini](ExEvent.md#fini) · [getEvent](ExEvent.md#getevent) · [init](ExEvent.md#init) · [isSignaled](ExEvent.md#issignaled) · [operator int32](ExEvent.md#operator-int32) · [reset](ExEvent.md#reset) · [setEvent](ExEvent.md#setevent) · [signal](ExEvent.md#signal) |
| [ExMsg](ExMsg.md) | `libex2` | Sets up the arguments and coordinates of a window message.<br>[clear](ExMsg.md#clear) · [ExMsg](ExMsg.md#exmsg) · [set](ExMsg.md#set) |
| [Global](Global.md) | `libex2` | Posts messages and controls the main event loop.<br>[onXeventSample](Global.md#onxeventsample) · [Ex_PtrCancelled](Global.md#ex_ptrcancelled) · [ExMainLoop](Global.md#exmainloop) · [ExQuitMainLoop](Global.md#exquitmainloop) · [ExPostMessage](Global.md#expostmessage) · [ExEmitMessage](Global.md#exemitmessage) · [ExEmitPtrMsg](Global.md#exemitptrmsg) · [PostMessage](Global.md#postmessage) · [ExPeekMessage](Global.md#expeekmessage) |
| [ExMsgFifo](ExMsgFifo.md) | `libex2` | Queues messages in order, checks receiver lifetimes, and merges compatible moves.<br>[filter](ExMsgFifo.md#filter) · [getMessage](ExMsgFifo.md#getmessage) · [post](ExMsgFifo.md#post) · [seekMessage](ExMsgFifo.md#seekmessage) |

### Streams and sockets

| Interface | Library | Purpose and members |
| --- | --- | --- |
| [ExIoHandle](ExIoHandle.md) | `libec2` / `libex2` | Owns a descriptor registered with a watch and reports I/O events to one linked receiver.<br>[ExIoEvent](ExIoHandle.md#exioevent) · [link](ExIoHandle.md#link) · [close](ExIoHandle.md#close) · [isOpen](ExIoHandle.md#isopen) · [getError](ExIoHandle.md#geterror) · [getHandle](ExIoHandle.md#gethandle) · [getWatch](ExIoHandle.md#getwatch) · [lifetime](ExIoHandle.md#lifetime) · [setWaitTimeout](ExIoHandle.md#setwaittimeout) · [getModel](ExIoHandle.md#getmodel) · [Derived handles](ExIoHandle.md#derived-handles) |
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
| [ExRegion](ExRegion.md) | `libex2` | Combines sets of rectangles and queries containment and clipping bounds.<br>[ExRegion](ExRegion.md#exregion) · [combine](ExRegion.md#combine) · [intersect](ExRegion.md#intersect) · [subtract](ExRegion.md#subtract) · [x_or](ExRegion.md#x_or) · [contain](ExRegion.md#contain) · [empty](ExRegion.md#empty) · [equal](ExRegion.md#equal) · [getClipRect](ExRegion.md#getcliprect) · [getRects](ExRegion.md#getrects) · [move](ExRegion.md#move) · [shrink](ExRegion.md#shrink) · [setRect](ExRegion.md#setrect) · [setEmpty](ExRegion.md#setempty) · [copy](ExRegion.md#copy) · [clear](ExRegion.md#clear) |
| [ExCanvas](ExCanvas.md) | `libex2` | Allocates and resizes a window’s drawing buffer.<br>[init](ExCanvas.md#init) · [resize](ExCanvas.md#resize) |
| [ExImage](ExImage.md) | `libex2` ([EXGL / Cairo](../app/appdemo.md#exgl)) | Creates and loads images, fills rectangles, and copies pixels.<br>[create](ExImage.md#create) · [init](ExImage.md#init) · [clear](ExImage.md#clear) · [load](ExImage.md#load) · [loadFd](ExImage.md#loadfd) · [savePng](ExImage.md#savepng) · [savePngFd](ExImage.md#savepngfd) · [getPixel](ExImage.md#getpixel) · [setPixel](ExImage.md#setpixel) · [fill](ExImage.md#fill) · [makeTrans](ExImage.md#maketrans) · [makeGhost](ExImage.md#makeghost) · [applyOpacity](ExImage.md#applyopacity) · [grayscale](ExImage.md#grayscale) · [invert](ExImage.md#invert) · [flip](ExImage.md#flip) · [scaleFrom](ExImage.md#scalefrom) · [rotateFrom](ExImage.md#rotatefrom) · [exglMarkReadOnly](ExImage.md#exglmarkreadonly) · [fillBox](ExImage.md#fillbox) · [fillBoxRgb](ExImage.md#fillboxrgb) · [fillBoxAlpha](ExImage.md#fillboxalpha) · [drawBox](ExImage.md#drawbox) · [blit](ExImage.md#blit) · [blitRgb](ExImage.md#blitrgb) · [blitAlpha](ExImage.md#blitalpha) · [blitAlphaOver](ExImage.md#blitalphaover) |
| [ExCairo](ExCairo.md) | `libex2` | Draws inside the damaged region, edits pixels, and reads or writes PNG data.<br>[ExCairo](ExCairo.md#excairo) · [cr](ExCairo.md#excairo) · [operator cr_t*](ExCairo.md#excairo) · [fill_rect_rgba](ExCairo.md#fill_rect_rgba) · [Face](ExCairo.md#face) · [Face::initFtLib](ExCairo.md#face) · [Face::load](ExCairo.md#face) · [Face::destroy](ExCairo.md#face) · [Face::finiFtLib](ExCairo.md#face) · [set_font](ExCairo.md#set_font) · [show_text](ExCairo.md#show_text) · [text_align](ExCairo.md#text_align) · [text_extent](ExCairo.md#text_extent) · [cr_surface_flush](ExCairo.md#cr_surface_flush) · [cr_surface_write_to_png](ExCairo.md#cr_surface_write_to_png) · [cr_scaled_font_text_to_glyphs](ExCairo.md#cr_scaled_font_text_to_glyphs) |
| [ExRender](ExRender.md) | `libex2` | Computes occluded and damaged regions of a window and draws to the canvas.<br>[render](ExRender.md#render) |
| [ExScreenTransform](ExScreenTransform.md) | `libex2` | Rotates and flips the display and maps touch input back to logical coordinates.<br>[ExScreenTransform](ExScreenTransform.md#exscreentransform) · [logicalSize](ExScreenTransform.md#logicalsize) · [matrix](ExScreenTransform.md#matrix) · [physicalSize](ExScreenTransform.md#physicalsize) · [setFlip](ExScreenTransform.md#setflip) · [setPhysicalSize](ExScreenTransform.md#setphysicalsize) · [setRotation](ExScreenTransform.md#setrotation) · [toLogical](ExScreenTransform.md#tological) · [toPhysical](ExScreenTransform.md#tophysical) |
