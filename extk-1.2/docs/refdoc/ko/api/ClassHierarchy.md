# Class hierarchy

[API 색인](README.md) · [libex2](#libex2) · [툴킷](#libextk) · [사용 예제](#examples) · [English](../../en/api/ClassHierarchy.md)

`ExWindow`와 버튼은 모두 `ExWidget`에서 파생되므로 이벤트 처리 코드를 공유할 수 있습니다. 위젯이 XML 속성을 지원하는지 확인하려면 상속 경로에 `EtWidget`이 있는지 살펴보면 됩니다.

## Synopsis

| 사용 범위 | 포함할 헤더 | 프로젝트 정적 라이브러리의 링크 순서 |
| --- | --- | --- |
| 콘솔 · 이벤트 루프, 타이머와 통신 | [`<ec2.h>`](../../../../libex2/ec2.h) | `libec2` |
| UX · 공통 기능과 `ExWindow`, 위젯 트리, 입력 처리, 렌더링 | [`<ex2.h>`](../../../../libex2/ex2.h) | `libex2` |
| 버튼, 리스트뷰, 표준 위젯, 레이아웃 | [`<extk.h>`](../../../../libextk/extk.h) | `libextk` → `libex2` |
| XML, 프로젝트, 코드 생성, 윈도우 호스트 | [`<etbuilder.h>`](../../../../libextk/etbuilder.h) | `libextk` → `libex2` |

## Description

화살표는 C++ 기반 클래스에서 직접 파생된 클래스로 향합니다. 한 상자에 나란히 적힌 이름은 같은 단계의 타입입니다. 실행 중 부모 위젯을 바꾸면 위젯 트리가 달라지지만 상속 관계는 그대로입니다.

두 그림은 공개 헤더의 상속 관계를 중심으로 구성했습니다. 빌더 내부 윈도우는 별도로 표시했습니다. [윈도우 핸들 표](../../../../libex2/exwproc.h)인 `ExWindowMap`은 `std::map`을 상속하며 `<ex2.h>`에 포함되지 않습니다.

## libex2

그림에서 [ExThread](ExThread.md)와 [ExWatch](ExWatch.md)는 콘솔 앱과 UX 앱이 공유하는 클래스입니다. `ExWidget`과 `ExWindow`는 `libex2`에서 제공합니다.

![ExObject에서 ExWgtRes, ExWidget, ExWindow로 이어지는 코어 계층과 ExThread, ExWatch, 이미지, 캔버스, 콜백 및 메시지 큐의 상속 관계](img/CoreHierarchy.svg)

[코어 계층도 크게 보기](img/CoreHierarchy.svg)

| 경로 | 확인할 동작과 선언 |
| --- | --- |
| `ExObject` → `ExWgtRes` → `ExWidget` → `ExWindow` | [타입 정보](../../../../libex2/exobject.h), [위젯의 영역과 상태](../../../../libex2/exwidget.h), [트리와 리스너](ExWidget.md), [윈도우 핸들과 포커스](ExWindow.md)를 차례로 확인해주세요. |
| `ExObject` → `ExThread` → `ExWatch` | [스레드](ExThread.md)를 확장한 [워치](ExWatch.md)가 입출력과 타이머를 처리합니다. [ExTimer](ExTimer.md)는 `ExObject`에서 직접 파생됩니다. |
| `ExObject` → `ExCanvas` 또는 `ExImage` | [ExCanvas](ExCanvas.md)의 `gc` 멤버가 [ExImage](ExImage.md)입니다. 주황색은 `WIN32` 조건부 선언입니다. [GDI 도우미](../../../../libex2/exgdiobj.h) 중 `ExWndDC`와 `ExMemDC`는 `ExGdiDC`를 상속합니다. |
| `ExPolyFunc<Signature, Bytes>` | [ExCallback](ExCallback.md#expolyfunc), `ExDrawFunc`, `ExFlushFunc`와 `ExHookProc`이 상속합니다. [ExThread::Proc](ExThread.md#create)은 함수 포인터를 자체 보관합니다. |
| `tmemfifo<ExMsg, 256U>` → `ExMsgFifo` | [큐](ExMsgFifo.md)는 [순환 버퍼](../../../../libex2/exmemory.h)를 상속해 [메시지](ExMsg.md)를 값으로 저장합니다. |

[ExRender](ExRender.md)는 캔버스와 위젯을 전달받아 그립니다. [ExFocusScope](ExFocusScope.md)는 위젯 트리를 탐색하고 [ExScreenTransform](ExScreenTransform.md)은 좌표를 변환합니다. 이 세 타입에는 `ExObject` 기반 클래스가 없습니다. [ExLife](ExLife.md), [ExWeakLife](ExWeakLife.md), [ExLink](ExLink.md), [ExGate](ExGate.md)도 [exlink.h](../../../../libex2/exlink.h)에 선언된 독립 타입입니다.

입출력 핸들은 `ExObject`와 별도인 계층을 이루며 그림에는 표시하지 않았습니다. [ExIoHandle](ExIoHandle.md)을 [ExStream](ExStream.md)과 [ExServer](ExServer.md)가 상속하고, [ExIoFifo](ExIoFifo.md), [ExSerial](ExSerial.md), [ExSocket](ExSocket.md), [ExDatagram](ExDatagram.md)은 `ExStream`을 상속합니다. 이 클래스들은 [exstream.h](../../../../libex2/exstream.h), [exserial.h](../../../../libex2/exserial.h), [exsocket.h](../../../../libex2/exsocket.h)에 선언되어 있으며, [ExSockAddr](ExSockAddr.md)는 독립된 값 타입입니다. [exoverlap.h](../../../../libex2/exoverlap.h)의 [ExIoOverlap](ExIoOverlap.md)은 Windows의 `ExStream`이 보유하는 overlapped I/O 엔진이며 핸들이 아닙니다.

## libextk

![ExWidget의 직접 파생 클래스와 EtWidget을 상속하는 EtXmlButton, EtXmlListView, EtXmlSurface, EtContainer를 상속하는 EtXmlDialog 및 별도의 EtLayout 계층](img/ToolkitHierarchy.svg)

[툴킷 계층도 크게 보기](img/ToolkitHierarchy.svg)

| 선택 기준 | 확인할 동작과 선언 |
| --- | --- |
| 기본 위젯의 입력과 그리기 | [EtButton](EtButton.md), [EtDialog](EtDialog.md), [EtListView](EtListView.md), [EtSurface](EtSurface.md), [EtWidget](../../../../libextk/etwidget.h)은 `ExWidget`을 직접 상속합니다. |
| XML 속성과 이벤트 | `EtWidget`은 `setProp()`, `getProp()`, `uiClass()`를 제공합니다. `EtComboPopup`은 콤보 상자가 내부에서 생성합니다. |
| 자식 배치와 텍스트 입력 | `EtContainer`에서 `EtPanel`, `EtGroup`, `EtScreen`, `EtXmlDialog`가 파생됩니다. 한 줄 입력을 받는 [EtTextField](EtTextField.md)는 `EtWidget`을 상속하고 [EtTextInputTarget](EtTextInput.md#ettextinputtarget)을 구현합니다. |
| 레이아웃과 선택 상태 | [EtLayout](EtLayout.md)은 위젯을 빌려 배치하며 [가로](EtHBoxLayout.md), [세로](EtVBoxLayout.md), [격자](EtGridLayout.md), [스택](EtStackLayout.md) 배치의 기반 클래스입니다. [EtButtonGroup](EtButtonGroup.md)은 버튼의 선택을 관리하고 [EtListModel](EtListModel.md)은 리스트뷰에 데이터를 제공합니다. |
| 화면과 네이티브 윈도우 | [EtDoc](../../../../libextk/etdoc.h)은 화면을 구성합니다. `EtDoc`은 루트 위젯의 파괴를 감지하는 콜백을 멤버로 보유하므로 복사할 수 없습니다. [EtProjectView](../../../../libextk/etprojectview.h)는 기존 부모에 프로젝트를 연결합니다. [EtHost](EtHost.md)가 사용하는 [EtHostWindow](../../../../libextk/ethost_p.h)는 `ExWindow`에서 파생된 내부 구현입니다. |

### Palette and XML tags

팔레트에서 추가한 위젯은 XML 화면을 구성할 때 [태그에 등록된 클래스](../../../../libextk/etwidget.cpp)의 객체로 생성됩니다. 아래 클래스는 모두 [`<extk.h>`](../../../../libextk/extk.h)에서 제공합니다. 그림의 화살표는 상속 관계를, 왼쪽 표는 XML 태그와 C++ 위젯의 대응을 보여 줍니다.

| XML 태그 | 생성 클래스 | 직접 기반 클래스 | C++ 위젯과의 관계 |
| --- | --- | --- | --- |
| `<Button>` | [EtXmlButton](../../../../libextk/etwidget.h) | `EtWidget` | XML 버튼은 입력과 그리기를 직접 처리합니다. C++ 텍스트 버튼 [EtButton](EtButton.md)은 별도 클래스입니다. |
| `<ListView>` | [EtXmlListView](../../../../libextk/etxmllistview.h) | `EtWidget` | 항목을 보관하고 `view()`로 내부 [EtListView](EtListView.md)를 제공합니다. |
| `<Surface>` | [EtXmlSurface](../../../../libextk/etxmlsurface.h) | `EtWidget` | `producer()`와 `present()`로 내부 [EtSurface](EtSurface.md)에 프레임을 전달하고 표시합니다. |
| `<Dialog>` | [EtXmlDialog](../../../../libextk/etxmldialog.h) | `EtContainer` | XML 자식 위젯을 담습니다. `open()`을 호출하면 [EtDialog](EtDialog.md)로 모달 세션을 시작합니다. |

## Examples

다음 예제는 상속 관계를 컴파일할 때 검사합니다. 실행하면 같은 패널 아래에 있는 두 버튼의 부모가 같고 타입이 서로 다름을 확인합니다.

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

`ExIsBase<T>()`는 객체의 실제 타입부터 기반 타입까지 검색합니다. `ExIsType<T>()`는 등록된 실제 타입과 정확히 일치하는지 검사합니다. 두 함수에 유효한 객체 포인터를 전달해주세요.

SDK를 설정하지 않은 Linux x86-64 호스트의 `extk-1.2/`에서 다음 명령을 실행해주세요. X11용 디버그 라이브러리를 사용합니다. X 서버 없이 검사할 수 있으며 성공하면 종료 코드는 0입니다. 디버그 로그에 버튼과 패널을 회수한 기록이 표시될 수 있습니다.

```sh
(
    set -eu
    make -C libextk CONF_X11=y target-ar
    demo=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/refdoc/ko/api/ClassHierarchy.md > "$demo/types.cpp"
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

[위젯 트리](ExWidget.md#getparent) · [`ExWindow`와 포커스](ExWindow.md#givefocus) · [XML 위젯 목록](../../../../extkbldr/WIDGETS.md) · [버튼 배치 예제](README.md#examples)
