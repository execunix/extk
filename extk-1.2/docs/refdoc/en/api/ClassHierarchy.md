# Class hierarchy

[API index](README.md) · [libex2](#libex2) · [Toolkit](#libextk) · [Examples](#examples) · [한국어](../../ko/api/ClassHierarchy.md)

`ExWindow` and buttons both derive from `ExWidget`, so they can share event handlers. To check whether a widget supports XML properties, look for `EtWidget` in its inheritance chain.

## Synopsis

| Task | Header | Project libraries in static link order |
| --- | --- | --- |
| Console · Event loop, timers, and communication | [`<ec2.h>`](../../../../libex2/ec2.h) | `libec2` |
| UX · Shared features plus `ExWindow`, widget trees, input handling, and rendering | [`<ex2.h>`](../../../../libex2/ex2.h) | `libex2` |
| Buttons, list views, standard widgets, and layouts | [`<extk.h>`](../../../../libextk/extk.h) | `libextk` → `libex2` |
| XML, projects, code generation, and window hosting | [`<etbuilder.h>`](../../../../libextk/etbuilder.h) | `libextk` → `libex2` |

## Description

Arrows point from a C++ base class to its direct subclasses. A box can group several types at the same level. Reparenting a widget changes the widget tree while its inheritance stays the same.

The diagrams focus on inheritance in the public headers. The builder’s internal window is marked separately. The [window handle map](../../../../libex2/exwproc.h), `ExWindowMap`, derives from `std::map` and is declared outside `<ex2.h>`.

## libex2

In the diagram, console and UX apps share [ExThread](ExThread.md) and [ExWatch](ExWatch.md). `libex2` provides `ExWidget` and `ExWindow`.

![The ExObject tree through ExWgtRes, ExWidget, and ExWindow, plus threads, timers, images, canvases, callbacks, and the message queue](img/CoreHierarchy.svg)

[Open the full-size core diagram](img/CoreHierarchy.svg)

| Path | Behavior and declarations |
| --- | --- |
| `ExObject` → `ExWgtRes` → `ExWidget` → `ExWindow` | Follow [type information](../../../../libex2/exobject.h), [geometry and state](../../../../libex2/exwidget.h), [the tree and listeners](ExWidget.md), then [native handles and focus](ExWindow.md). |
| `ExObject` → `ExThread` → `ExWatch` | The [watch](ExWatch.md) extends [thread management](ExThread.md) with I/O and timer processing. [ExTimer](ExTimer.md) derives directly from `ExObject`. |
| `ExObject` → `ExCanvas` or `ExImage` | The `gc` member of [ExCanvas](ExCanvas.md) is an [ExImage](ExImage.md). Amber boxes show declarations guarded by `WIN32`. Among the [GDI helpers](../../../../libex2/exgdiobj.h), `ExWndDC` and `ExMemDC` derive from `ExGdiDC`. |
| `ExPolyFunc<Signature, Bytes>` | [ExCallback](ExCallback.md#expolyfunc), `ExDrawFunc`, `ExFlushFunc`, and `ExHookProc` derive from this template. [ExThread::Proc](ExThread.md#create) stores its own function pointer. |
| `tmemfifo<ExMsg, 256U>` → `ExMsgFifo` | The [queue](ExMsgFifo.md) derives from a [ring buffer](../../../../libex2/exmemory.h) that stores [messages](ExMsg.md) by value. |

[ExRender](ExRender.md) draws a widget on a supplied canvas. [ExFocusScope](ExFocusScope.md) traverses a widget tree and [ExScreenTransform](ExScreenTransform.md) converts coordinates. These types are independent of the `ExObject` hierarchy. [ExLife](ExLife.md), [ExWeakLife](ExWeakLife.md), [ExLink](ExLink.md), and [ExGate](ExGate.md) are also separate types declared in [exlink.h](../../../../libex2/exlink.h).

The I/O handles form their own tree outside `ExObject`, which the diagram does not show. [ExIoHandle](ExIoHandle.md) is the base of [ExStream](ExStream.md) and [ExServer](ExServer.md). [ExIoFifo](ExIoFifo.md), [ExSerial](ExSerial.md), [ExSocket](ExSocket.md), and [ExDatagram](ExDatagram.md) derive from `ExStream`. These are declared in [exstream.h](../../../../libex2/exstream.h), [exserial.h](../../../../libex2/exserial.h), and [exsocket.h](../../../../libex2/exsocket.h), and [ExSockAddr](ExSockAddr.md) is a separate value type. [ExIoOverlap](ExIoOverlap.md) in [exoverlap.h](../../../../libex2/exoverlap.h) is the overlapped I/O engine a Windows `ExStream` holds, not a handle.

## libextk

![Direct ExWidget subclasses; EtXmlButton, EtXmlListView, and EtXmlSurface under EtWidget; EtXmlDialog under EtContainer; and the independent EtLayout tree](img/ToolkitHierarchy.svg)

[Open the full-size toolkit diagram](img/ToolkitHierarchy.svg)

| Task | Behavior and declarations |
| --- | --- |
| Input and drawing | [EtButton](EtButton.md), [EtDialog](EtDialog.md), [EtListView](EtListView.md), [EtSurface](EtSurface.md), and [EtWidget](../../../../libextk/etwidget.h) derive directly from `ExWidget`. |
| XML properties and events | `EtWidget` provides `setProp()`, `getProp()`, and `uiClass()`. The combo box creates `EtComboPopup` internally. |
| Child geometry and text entry | `EtPanel`, `EtGroup`, `EtScreen`, and `EtXmlDialog` derive from `EtContainer`. The single-line editor [EtTextField](EtTextField.md) derives from `EtWidget` and implements [EtTextInputTarget](EtTextInput.md#ettextinputtarget). |
| Layout and selection | [EtLayout](EtLayout.md) borrows widgets and is the base for [horizontal](EtHBoxLayout.md), [vertical](EtVBoxLayout.md), [grid](EtGridLayout.md), and [stack](EtStackLayout.md) layouts. [EtButtonGroup](EtButtonGroup.md) manages selection and [EtListModel](EtListModel.md) supplies data for list views. |
| Screens and native windows | [EtDoc](../../../../libextk/etdoc.h) builds a screen. `EtDoc` owns a callback that tracks root widget destruction and cannot be copied. [EtProjectView](../../../../libextk/etprojectview.h) mounts a project under an existing parent. [EtHost](EtHost.md) uses [EtHostWindow](../../../../libextk/ethost_p.h), an internal subclass of `ExWindow`. |

### Palette and XML tags

When the XML screen is built, each widget added from the palette becomes an instance of the [class registered for its tag](../../../../libextk/etwidget.cpp). [`<extk.h>`](../../../../libextk/extk.h) provides all the classes below. The arrows in the diagram show inheritance. The table on the left pairs XML tags with their C++ counterparts.

| XML tag | Class created | Direct base | Relationship to the C++ widget |
| --- | --- | --- | --- |
| `<Button>` | [EtXmlButton](../../../../libextk/etwidget.h) | `EtWidget` | The XML button handles its own input and drawing. The C++ text button [EtButton](EtButton.md) is a separate class. |
| `<ListView>` | [EtXmlListView](../../../../libextk/etxmllistview.h) | `EtWidget` | Stores the items and exposes its internal [EtListView](EtListView.md) with `view()`. |
| `<Surface>` | [EtXmlSurface](../../../../libextk/etxmlsurface.h) | `EtWidget` | Uses `producer()` and `present()` to publish and display frames with its internal [EtSurface](EtSurface.md). |
| `<Dialog>` | [EtXmlDialog](../../../../libextk/etxmldialog.h) | `EtContainer` | Contains XML child widgets. Calling `open()` starts a modal session with [EtDialog](EtDialog.md). |

## Examples

The example checks inheritance at compile time. At runtime it verifies that two buttons under the same panel have the same parent and different types.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */
#include <extk.h>
#include <cassert>
#include <type_traits>

static_assert(std::is_base_of_v<ExWgtRes, ExWindow>);
static_assert(std::is_base_of_v<ExWidget, EtButton>);
static_assert(!std::is_base_of_v<EtWidget, EtButton>);
static_assert(std::is_base_of_v<EtTextInputTarget, EtTextField>);
static_assert(std::is_base_of_v<EtWidget, EtTextField>);
static_assert(std::is_base_of_v<EtWidget, EtXmlButton>);
static_assert(std::is_base_of_v<EtWidget, EtXmlListView>);
static_assert(std::is_base_of_v<EtWidget, EtXmlSurface>);
static_assert(std::is_base_of_v<EtContainer, EtXmlDialog>);
static_assert(std::is_base_of_v<EtContainer, EtPanel>);
static_assert(!std::is_base_of_v<ExWidget, EtLayout>);

int main() {
    ExWindow window;
    window.init("types", 320, 200);
    auto* panel = EtPanel::create(&window);
    EtButton button;
    button.init(panel, "apply", "Apply");
    auto* xmlButton = EtXmlButton::create(panel);

    assert(button.getParent() == xmlButton->getParent());
    assert(ExIsBase<ExWidget>(&button) && ExIsBase<ExWidget>(xmlButton));
    assert(!ExIsBase<EtWidget>(&button) && ExIsBase<EtWidget>(xmlButton));
    assert(ExIsType<EtButton>(&button) && ExIsType<EtXmlButton>(xmlButton));

    window.destroy();
    ExApp::collect();
}
```

`ExIsBase<T>()` searches from the object's registered type up its base chain. `ExIsType<T>()` tests for an exact match with the registered type. Pass a valid object pointer to both functions.

Run the following commands from `extk-1.2/` on a Linux x86-64 host with no cross SDK loaded. The example uses the X11 debug libraries and runs without an X server. It exits with status 0 on success. The debug log may show the button and panel being collected.

```sh
(
    set -eu
    make -C libextk CONF_X11=y target-ar
    demo=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/refdoc/en/api/ClassHierarchy.md > "$demo/types.cpp"
    g++ -std=c++17 -DCONF_X11 -Ilibex2 -Ilibextk "$demo/types.cpp" \
        out/dbg/libextk_x11_x64.a out/dbg/libex2_x11_x64.a \
        -lX11 -lcairo -lpthread -lm -lz -lpng16 -ljpeg -lpixman-1 -lfreetype -lfontconfig \
        -lharfbuzz -licui18n -licuuc -licudata \
        -o "$demo/types"
    DISPLAY= "$demo/types"
    rm "$demo/types.cpp" "$demo/types"
    rmdir "$demo"
)
```

## See also

[Widget tree](ExWidget.md#getparent) · [Windows and focus](ExWindow.md#givefocus) · [XML widget catalog](../../../../extkbldr/WIDGETS.md) · [Button layout example](README.md#examples)
