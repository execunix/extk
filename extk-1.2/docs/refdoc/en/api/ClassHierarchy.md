# Class hierarchy

[API index](README.md) · [libec2](#libec2) · [libex2](#libex2) · [Toolkit](#libexux) · [Examples](#examples) · [한국어](../../ko/api/ClassHierarchy.md)

The C++ class `ExButton` inherits the ability to draw text over an image from `ExLabel`. The base class of `ExLabel` is `ExBasic`. The XML tag `<Button>` creates an `ExXmlButton`, which derives directly from `ExBasic`.

## Synopsis

| Task | Header | Project libraries in static link order |
| --- | --- | --- |
| Console · Event loop, timers, and communication | [`<excu2.h>`](../../../../libex2/excu/excu2.h) | `libec2` |
| UX · Shared features plus `ExWindow`, widget trees, input handling, and rendering | [`<extk2.h>`](../../../../libex2/extk/extk2.h) | `libex2` |
| Buttons, list views, standard widgets, and layouts | [`<exux2.h>`](../../../../libex2/exux/exux2.h) | `libexux` → `libex2` |
| XML, projects, code generation, and window hosting | [`<exbuilder.h>`](../../../../libex2/exux/exbuilder.h) | `libexux` → `libex2` |

## Description

Arrows point from a C++ base class to its direct subclasses. A box can group several types at the same level. Reparenting a widget changes the widget tree while its inheritance stays the same.

The diagrams focus on inheritance in the public headers. The builder’s internal window is marked separately. The [window handle map](../../../../libex2/extk/exwproc.h), `ExWindowMap`, derives from `std::map` and is declared outside `<extk2.h>`.

## libec2

Console apps include [`<excu2.h>`](../../../../libex2/excu/excu2.h) first and link against `libec2`. The same hierarchies are available in `libex2`. The two libraries use different memory layouts for [ExWatch](ExWatch.md), so link only one of them into each executable.

![Threads and timers derived from ExObject, streams and servers derived from ExIoHandle, and the callback and gate hierarchies](img/ConsoleHierarchy.svg)

[Open the full-size console diagram](img/ConsoleHierarchy.svg)

[ExThread](ExThread.md) and [ExTimer](ExTimer.md) derive directly from [ExObject](ExObject.md). [ExWatch](ExWatch.md#process) derives from `ExThread` and handles I/O and timer expiration.

The I/O handles form a separate hierarchy. [ExIoHandle](ExIoHandle.md) is the base of [ExStream](ExStream.md) and [ExServer](ExServer.md). [ExIoFifo](ExIoFifo.md), [ExSerial](ExSerial.md), [ExSocket](ExSocket.md), and [ExDatagram](ExDatagram.md) derive from `ExStream`. These are declared in [exstream.h](../../../../libex2/excu/exstream.h), [exserial.h](../../../../libex2/excu/exserial.h), and [exsocket.h](../../../../libex2/excu/exsocket.h), and [ExSockAddr](ExSockAddr.md) is a separate value type. [ExIoOverlap](ExIoOverlap.md) in [exoverlap.h](../../../../libex2/excu/exoverlap.h) is the overlapped I/O engine a Windows `ExStream` holds, not a handle.

[ExCallback](ExCallback.md#expolyfunc) and [ExHookProc](ExWatch.md#process) use `ExPolyFunc` with different function signatures. [ExGateOf](ExGate.md#exgateof) specifies the sender and callback argument types for [ExGate](ExGate.md).

## libex2

In the diagram, console and UX apps share [ExThread](ExThread.md) and [ExWatch](ExWatch.md). `libex2` provides `ExWidget` and `ExWindow`.

![The ExObject tree through ExWgtRes, ExWidget, and ExWindow, plus threads, timers, images, canvases, callbacks, and the message queue](img/CoreHierarchy.svg)

[Open the full-size core diagram](img/CoreHierarchy.svg)

| Path | Behavior and declarations |
| --- | --- |
| `ExObject` → `ExWgtRes` → `ExWidget` → `ExWindow` | Follow [type information](../../../../libex2/excu/exobject.h), [geometry and state](../../../../libex2/extk/exwidget.h), [the tree and listeners](ExWidget.md), then [native handles and focus](ExWindow.md). |
| `ExObject` → `ExThread` → `ExWatch` | The [watch](ExWatch.md) extends [thread management](ExThread.md) with I/O and timer processing. [ExTimer](ExTimer.md) derives directly from `ExObject`. |
| `ExObject` → `ExCanvas` or `ExImage` | The `fbo` member of [ExCanvas](ExCanvas.md) is an [ExImage](ExImage.md). Amber boxes show declarations guarded by `WIN32`. Among the [GDI helpers](../../../../libex2/extk/exgdiobj.h), `ExWndDC` and `ExMemDC` derive from `ExGdiDC`. |
| `ExPolyFunc<Signature, Bytes>` | [ExCallback](ExCallback.md#expolyfunc), `ExDrawFunc`, `ExFlushFunc`, and `ExHookProc` derive from this template. [ExThread::Proc](ExThread.md#create) stores its own function pointer. |
| `tmemfifo<ExMsg, 256U>` → `ExMsgFifo` (private) | The [queue](ExMsgFifo.md) privately inherits the [ring buffer](../../../../libex2/excu/exmemory.h) and copies [messages](ExMsg.md) by value. |

[ExRender](ExRender.md) draws a widget on a supplied canvas. [ExFocusScope](ExFocusScope.md) traverses a widget tree and [ExScreenTransform](ExScreenTransform.md) converts coordinates. These types are independent of the `ExObject` hierarchy. [ExLife](ExLife.md), [ExWeakLife](ExWeakLife.md), [ExLink](ExLink.md), and [ExGate](ExGate.md) are also separate types declared in [exlink.h](../../../../libex2/excu/exlink.h).

## libexux

Select a widget in the [widget inheritance diagram](../index-api.md#widget-inheritance) to open its class reference.

![The path from ExWidget to ExBasic, ExLabel, and ExButton, with ExXmlButton directly under ExBasic and a separate ExLayout tree](img/ToolkitHierarchy.svg)

[Open the full-size toolkit diagram](img/ToolkitHierarchy.svg)

| Task | Behavior and declarations |
| --- | --- |
| Input and drawing | [ExDialog](ExDialog.md), [ExListView](ExListView.md), [ExSurface](ExSurface.md), and [ExBasic](ExBasic.md) derive directly from `ExWidget`. |
| Images and text | The inheritance chain is `ExWidget` → [ExBasic](ExBasic.md) → [ExLabel](ExLabel.md) → [ExButton](ExButton.md). Labels and buttons use [setSrc()](ExLabel.md#setsrc) to select an image and [setFit()](ExLabel.md#setfit) to position and scale it. |
| XML properties and events | `ExBasic` provides [`setProp()`](ExBasic.md#setprop), [`getProp()`](ExBasic.md#setprop), and `uiClass()`. [`ExBasic::on()`](ExBasic.md#on) takes an [ExEvent](ExBasic.md#exevent) value such as `ExEvent::Click` and a callback. The combo box creates `ExComboPopup` internally. |
| Child geometry and text entry | [ExPanel](ExPanel.md), [ExGroup](ExGroup.md), [ExScreen](ExScreen.md), and [ExXmlDialog](ExXmlDialog.md) derive from [ExContainer](ExContainer.md). [ExTextField](ExTextField.md) and [ExTextEditor](ExTextEditor.md) derive from `ExBasic` and implement [ExTextInputTarget](ExTextInput.md#extextinputtarget). |
| Layout and selection | [ExLayout](ExLayout.md) borrows widgets and is the base for [horizontal](ExHBoxLayout.md), [vertical](ExVBoxLayout.md), [grid](ExGridLayout.md), and [stack](ExStackLayout.md) layouts. [ExButtonGroup](ExButtonGroup.md) manages selection and [ExListModel](ExListModel.md) supplies data for list views. |
| Screens and native windows | [ExDoc](ExDoc.md) builds a screen. `ExDoc` checks the root widget’s [lifetime token](ExLife.md) and looks up IDs in the current tree. It owns the widget tree and cannot be copied. [ExProjectView](ExProjectView.md) mounts a project under an existing parent. [ExHost](ExHost.md) uses [ExHostWindow](../../../../libex2/exux/exhost_p.h), an internal subclass of `ExWindow`. |

[ExBasic](ExBasic.md) provides `bool setId(const std::string& v)` to update the widget name and ID together. If another widget on the same screen already uses the requested ID, the name buffer is too small, or the string contains a null character, the method returns `false` and preserves both values. [`ExDoc::find()`](ExDoc.md#find) ignores empty IDs and searches depth-first from the root in child order. If reattaching a widget introduces a duplicate ID, the first match wins. `get<T>()` returns `nullptr` if the first match has the wrong type.

### Palette and XML tags

When the XML screen is built, each widget added from the palette becomes an instance of the [class registered for its tag](../../../../libex2/exux/exbasic.cpp). [`<exux2.h>`](../../../../libex2/exux/exux2.h) provides all the classes below. The arrows in the diagram show inheritance. The table on the left lists the class and direct base for each XML tag.

| XML tag | Class created | Direct base | Relationship to the C++ widget |
| --- | --- | --- | --- |
| `<Image>` | [ExLabel](ExLabel.md) | `ExBasic` | Selects an image resource with `src` and positions and scales it with `fit`. Draws a placeholder if the image is missing. |
| `<Label>` | [ExLabel](ExLabel.md) | `ExBasic` | Draws `text` over the image. Omitting `src` displays only the text. |
| `<Button>` | [ExXmlButton](ExXmlButton.md) | `ExBasic` | The XML button supports `onClick`. The C++ button [ExButton](ExButton.md) derives from `ExLabel` and can display both an image and text. |
| `<ListView>` | [ExXmlListView](ExXmlListView.md) | `ExBasic` | Stores the items and exposes its internal [ExListView](ExListView.md) with `view()`. |
| `<Surface>` | [ExXmlSurface](ExXmlSurface.md) | `ExBasic` | Uses `producer()` and `present()` to publish and display frames with its internal [ExSurface](ExSurface.md). |
| `<Dialog>` | [ExXmlDialog](ExXmlDialog.md) | `ExContainer` | Contains XML child widgets. Calling `open()` starts a modal session with [ExDialog](ExDialog.md). |

Both `<Image>` and `<Label>` create an `ExLabel`. `ExLabel::createImage(parent)` creates an image-only widget with `src` and `fit` in addition to the common properties. `ExLabel::create(parent)` also exposes `text`, `align`, and `valign`.

## Examples

The example checks inheritance and the return types of `getText()` at compile time. At runtime, the example verifies that both buttons share a parent and derive from `ExBasic`. Only `ExButton` derives from `ExLabel`. The example uses `uiClass()` to distinguish the XML properties of the two `ExLabel` widgets. The checks for the image ID and fit mode require no drawing or `photo` resource.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <exux2.h>
#include <cassert>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

static_assert(std::is_base_of_v<ExWgtRes, ExWindow>);
static_assert(std::is_base_of_v<ExWidget, ExBasic>);
static_assert(std::is_base_of_v<ExBasic, ExLabel>);
static_assert(std::is_base_of_v<ExLabel, ExButton>);
static_assert(std::is_same_v<decltype(ExButton::create(nullptr)), ExButton*>);
static_assert(!std::is_base_of_v<ExLabel, ExXmlButton>);
static_assert(std::is_same_v<decltype(std::declval<const ExButton&>().getText()), const std::string&>);
static_assert(std::is_same_v<decltype(std::declval<const ExLabel&>().getText()), const std::string&>);
static_assert(std::is_base_of_v<ExTextInputTarget, ExTextField>);
static_assert(std::is_base_of_v<ExBasic, ExTextField>);
static_assert(std::is_base_of_v<ExTextInputTarget, ExTextEditor>);
static_assert(std::is_base_of_v<ExBasic, ExTextEditor>);
static_assert(std::is_base_of_v<ExBasic, ExXmlButton>);
static_assert(std::is_base_of_v<ExBasic, ExXmlListView>);
static_assert(std::is_base_of_v<ExBasic, ExXmlSurface>);
static_assert(std::is_base_of_v<ExContainer, ExXmlDialog>);
static_assert(std::is_base_of_v<ExContainer, ExPanel>);
static_assert(!std::is_base_of_v<ExWidget, ExLayout>);

int main() {
    ExWindow window;
    window.init("types", 320, 200);
    auto* panel = ExPanel::create(&window);
    auto* image = ExLabel::createImage(panel);
    auto* label = ExLabel::create(panel);
    assert(ExIsType<ExLabel>(image) && ExIsType<ExLabel>(label));
    assert(image->uiClass()->findProp("src") && !image->uiClass()->findProp("text"));
    assert(label->uiClass()->findProp("src") && label->uiClass()->findProp("text"));

    ExButton button;
    button.init(panel, "apply", "Apply", 7);
    assert(button.getText() == "Apply");
    button.setText(nullptr);
    assert(button.getText().empty());
    button.setText(std::string_view("Apply now", 5));
    assert(button.getText() == "Apply");
    button.setSrc("photo");
    button.setFit(ExFitCenter);
    auto* xmlButton = ExXmlButton::create(panel);

    assert(button.getParent() == xmlButton->getParent());
    assert(ExIsBase<ExWidget>(&button) && ExIsBase<ExWidget>(xmlButton));
    assert(ExIsBase<ExBasic>(&button) && ExIsBase<ExBasic>(xmlButton));
    assert(ExIsBase<ExLabel>(&button) && !ExIsBase<ExLabel>(xmlButton));
    assert(xmlButton->uiClass()->base == &ExBasic::klass);
    assert(button.uiClass()->base == &ExLabel::klass);
    assert(button.id == 7 && button.getId() == "apply" && button.isEnabled());
    assert(button.getSrc() == "photo" && button.getFit() == ExFitCenter);
    assert(ExIsType<ExButton>(&button) && ExIsType<ExXmlButton>(xmlButton));

    window.destroy();
    ExApp::collect();
}
```

`ExIsBase<T>()` searches from the object's registered type up its base chain. `ExIsType<T>()` tests for an exact match with the registered type. Pass a valid object pointer to both functions.

Run the following commands from `extk-1.2/` on a Linux x86-64 host with no cross SDK loaded. The example uses the X11 debug libraries and runs without an X server. It exits with status 0 on success. The debug log may show the widgets being collected.

```sh
(
    set -eu
    make -C libex2/exux CONF_X11=y target-ar
    demo=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/refdoc/en/api/ClassHierarchy.md > "$demo/types.cpp"
    g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
        -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp "$demo/types.cpp" \
        out/dbg/libexux_x11_x64.a out/dbg/libex2_x11_x64.a \
        -lX11 -lcairo -lpthread -lm -lz -lpng16 -ljpeg -lpixman-1 -lfreetype -lfontconfig \
        -licui18n -licuuc -licudata \
        -o "$demo/types"
    DISPLAY= "$demo/types"
    rm "$demo/types.cpp" "$demo/types"
    rmdir "$demo"
)
```

## See also

[Widget tree](ExWidget.md#getparent) · [Windows and focus](ExWindow.md#givefocus) · [XML widget catalog](../../../../extkbldr/WIDGETS.md) · [Button layout example](README.md#examples)
