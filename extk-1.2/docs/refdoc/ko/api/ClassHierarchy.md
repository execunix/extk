# 클래스 계층도

[API 색인](README.md) · [libec2](#libec2) · [libex2](#libex2) · [툴킷](#libexux) · [사용 예제](#examples) · [English](../../en/api/ClassHierarchy.md)

C++의 `ExButton`은 `ExLabel`을 상속하므로 이미지 위에 텍스트를 그릴 수 있습니다. `ExLabel`의 기반 클래스는 `ExBasic`입니다. XML의 `<Button>`에 대응하는 `ExXmlButton`은 `ExBasic`을 직접 상속합니다.

## Synopsis

| 사용 범위 | 포함할 헤더 | 프로젝트 정적 라이브러리의 링크 순서 |
| --- | --- | --- |
| 콘솔 · 이벤트 루프, 타이머와 통신 | [`<excu2.h>`](../../../../libex2/excu/excu2.h) | `libec2` |
| UX · 공통 기능과 `ExWindow`, 위젯 트리, 입력 처리, 렌더링 | [`<extk2.h>`](../../../../libex2/extk/extk2.h) | `libex2` |
| 버튼, 리스트뷰, 표준 위젯, 레이아웃 | [`<exux2.h>`](../../../../libex2/exux/exux2.h) | `libexux` → `libex2` |
| XML, 프로젝트, 코드 생성, 윈도우 호스트 | [`<exbuilder.h>`](../../../../libex2/exux/exbuilder.h) | `libexux` → `libex2` |

## Description

화살표는 C++ 기반 클래스에서 직접 파생된 클래스로 향합니다. 한 상자에 나란히 적힌 이름은 같은 단계의 타입입니다. 실행 중 부모 위젯을 바꾸면 위젯 트리가 달라지지만 상속 관계는 그대로입니다.

세 그림은 공개 헤더의 상속 관계를 중심으로 구성했습니다. 빌더 내부 윈도우는 별도로 표시했습니다. [윈도우 핸들 표](../../../../libex2/extk/exwproc.h)인 `ExWindowMap`은 `std::map`을 상속하며 `<extk2.h>`에 포함되지 않습니다.

## libec2

콘솔 앱은 [`<excu2.h>`](../../../../libex2/excu/excu2.h)를 먼저 포함하고 `libec2`를 링크합니다. 아래 계층은 `libex2`에서도 사용합니다. 두 라이브러리에서 [ExWatch](ExWatch.md)의 메모리 배치가 다르므로 한 실행 파일에는 둘 중 하나만 링크합니다.

![ExObject에서 파생되는 스레드와 타이머, ExIoHandle에서 파생되는 스트림과 서버, 콜백과 게이트의 상속 관계](img/ConsoleHierarchy.svg)

[콘솔 계층도 크게 보기](img/ConsoleHierarchy.svg)

[ExThread](ExThread.md)와 [ExTimer](ExTimer.md)는 [ExObject](ExObject.md)를 직접 상속합니다. [ExWatch](ExWatch.md#process)는 `ExThread`를 상속하며 입출력과 타이머 만료를 처리합니다.

입출력 핸들은 `ExObject`와 별도인 계층을 이룹니다. [ExIoHandle](ExIoHandle.md)을 [ExStream](ExStream.md)과 [ExServer](ExServer.md)가 상속하고, [ExIoFifo](ExIoFifo.md), [ExSerial](ExSerial.md), [ExSocket](ExSocket.md), [ExDatagram](ExDatagram.md)은 `ExStream`을 상속합니다. 이 클래스들은 [exstream.h](../../../../libex2/excu/exstream.h), [exserial.h](../../../../libex2/excu/exserial.h), [exsocket.h](../../../../libex2/excu/exsocket.h)에 선언되어 있으며, [ExSockAddr](ExSockAddr.md)는 독립된 값 타입입니다. [exoverlap.h](../../../../libex2/excu/exoverlap.h)의 [ExIoOverlap](ExIoOverlap.md)은 Windows의 `ExStream`이 보유하는 overlapped I/O 엔진이며 핸들이 아닙니다.

[ExCallback](ExCallback.md#expolyfunc)과 [ExHookProc](ExWatch.md#process)는 서로 다른 함수 원형으로 `ExPolyFunc`를 사용합니다. [ExGateOf](ExGate.md#exgateof)는 [ExGate](ExGate.md)에 송신자와 콜백 인자의 타입을 지정합니다.

## libex2

그림에서 [ExThread](ExThread.md)와 [ExWatch](ExWatch.md)는 콘솔 앱과 UX 앱이 공유하는 클래스입니다. `ExWidget`과 `ExWindow`는 `libex2`에서 제공합니다.

![ExObject에서 ExWgtRes, ExWidget, ExWindow로 이어지는 코어 계층과 ExThread, ExWatch, 이미지, 캔버스, 콜백 및 메시지 큐의 상속 관계](img/CoreHierarchy.svg)

[코어 계층도 크게 보기](img/CoreHierarchy.svg)

| 경로 | 확인할 동작과 선언 |
| --- | --- |
| `ExObject` → `ExWgtRes` → `ExWidget` → `ExWindow` | [타입 정보](../../../../libex2/excu/exobject.h), [위젯의 영역과 상태](../../../../libex2/extk/exwidget.h), [트리와 리스너](ExWidget.md), [윈도우 핸들과 포커스](ExWindow.md)를 차례로 확인해주세요. |
| `ExObject` → `ExThread` → `ExWatch` | [스레드](ExThread.md)를 확장한 [워치](ExWatch.md)가 입출력과 타이머를 처리합니다. [ExTimer](ExTimer.md)는 `ExObject`에서 직접 파생됩니다. |
| `ExObject` → `ExCanvas` 또는 `ExImage` | [ExCanvas](ExCanvas.md)의 `fbo` 멤버가 [ExImage](ExImage.md)입니다. 주황색은 `WIN32` 조건부 선언입니다. [GDI 도우미](../../../../libex2/extk/exgdiobj.h) 중 `ExWndDC`와 `ExMemDC`는 `ExGdiDC`를 상속합니다. |
| `ExPolyFunc<Signature, Bytes>` | [ExCallback](ExCallback.md#expolyfunc), `ExDrawFunc`, `ExFlushFunc`와 `ExHookProc`이 상속합니다. [ExThread::Proc](ExThread.md#create)은 함수 포인터를 자체 보관합니다. |
| `tmemfifo<ExMsg, 256U>` → `ExMsgFifo` (private) | [큐](ExMsgFifo.md)는 [순환 버퍼](../../../../libex2/excu/exmemory.h)를 비공개로 상속하며 [메시지](ExMsg.md)를 값으로 복사합니다. |

[ExRender](ExRender.md)는 캔버스와 위젯을 전달받아 그립니다. [ExFocusScope](ExFocusScope.md)는 위젯 트리를 탐색하고 [ExScreenTransform](ExScreenTransform.md)은 좌표를 변환합니다. 이 세 타입에는 `ExObject` 기반 클래스가 없습니다. [ExLife](ExLife.md), [ExWeakLife](ExWeakLife.md), [ExLink](ExLink.md), [ExGate](ExGate.md)도 [exlink.h](../../../../libex2/excu/exlink.h)에 선언된 독립 타입입니다.

## libexux

[위젯 상속 계층도](../index-api.md#위젯-상속-계층도)에서 각 위젯의 클래스 문서를 열 수 있습니다.

![ExWidget에서 ExBasic, ExLabel, ExButton으로 이어지는 상속 경로와 ExBasic의 직접 파생 클래스 ExXmlButton, 별도의 ExLayout 계층](img/ToolkitHierarchy.svg)

[툴킷 계층도 크게 보기](img/ToolkitHierarchy.svg)

| 선택 기준 | 확인할 동작과 선언 |
| --- | --- |
| 기본 위젯의 입력과 그리기 | [ExDialog](ExDialog.md), [ExListView](ExListView.md), [ExSurface](ExSurface.md), [ExBasic](ExBasic.md)은 `ExWidget`을 직접 상속합니다. |
| 이미지와 텍스트 | `ExWidget` → [ExBasic](ExBasic.md) → [ExLabel](ExLabel.md) → [ExButton](ExButton.md) 순으로 상속합니다. 레이블과 버튼은 [setSrc()](ExLabel.md#setsrc)로 이미지를 지정하고 [setFit()](ExLabel.md#setfit)으로 배치합니다. |
| XML 속성과 이벤트 | `ExBasic`은 [`setProp()`](ExBasic.md#setprop), [`getProp()`](ExBasic.md#setprop), `uiClass()`를 제공합니다. [`ExBasic::on()`](ExBasic.md#on)에 `ExEvent::Click` 같은 [ExEvent](ExBasic.md#exevent) 값과 콜백을 전달합니다. `ExComboPopup`은 콤보 상자가 내부에서 생성합니다. |
| 자식 배치와 텍스트 입력 | [ExContainer](ExContainer.md)에서 [ExPanel](ExPanel.md), [ExGroup](ExGroup.md), [ExScreen](ExScreen.md), [ExXmlDialog](ExXmlDialog.md)가 파생됩니다. [ExTextField](ExTextField.md)와 [ExTextEditor](ExTextEditor.md)는 `ExBasic`을 상속하고 [ExTextInputTarget](ExTextInput.md#extextinputtarget)을 구현합니다. |
| 레이아웃과 선택 상태 | [ExLayout](ExLayout.md)은 위젯을 빌려 배치하며 [가로](ExHBoxLayout.md), [세로](ExVBoxLayout.md), [격자](ExGridLayout.md), [스택](ExStackLayout.md) 배치의 기반 클래스입니다. [ExButtonGroup](ExButtonGroup.md)은 버튼의 선택을 관리하고 [ExListModel](ExListModel.md)은 리스트뷰에 데이터를 제공합니다. |
| 화면과 네이티브 윈도우 | [ExDoc](ExDoc.md)은 화면을 구성합니다. `ExDoc`은 루트 위젯의 [수명 토큰](ExLife.md)을 확인하고 현재 트리에서 ID를 찾습니다. 위젯 트리를 소유하므로 복사할 수 없습니다. [ExProjectView](ExProjectView.md)는 기존 부모에 프로젝트를 연결합니다. [ExHost](ExHost.md)가 사용하는 [ExHostWindow](../../../../libex2/exux/exhost_p.h)는 `ExWindow`에서 파생된 내부 구현입니다. |

[ExBasic](ExBasic.md)의 `bool setId(const std::string& v)`는 위젯 이름과 ID를 함께 바꿉니다. 같은 화면에서 이미 사용 중인 다른 위젯의 ID를 지정하거나, 이름 버퍼가 작거나 문자열 안에 널 문자가 있으면 `false`를 반환하고 이전 값을 유지합니다. [`ExDoc::find()`](ExDoc.md#find)는 빈 ID를 제외하고 루트부터 자식 순서대로 깊이 우선 탐색합니다. 분리했던 위젯을 다시 연결해 같은 ID가 생기면 첫 번째 위젯을 반환합니다. `get<T>()`는 첫 번째 위젯의 타입이 맞지 않으면 `nullptr`를 반환합니다.

### Palette and XML tags

팔레트에서 추가한 위젯은 XML 화면을 구성할 때 [태그에 등록된 클래스](../../../../libex2/exux/exbasic.cpp)의 객체로 생성됩니다. 아래 클래스는 모두 [`<exux2.h>`](../../../../libex2/exux/exux2.h)에서 제공합니다. 그림의 화살표는 상속 관계를, 왼쪽 표는 XML 태그별 생성 클래스와 직접 기반 클래스를 보여 줍니다.

| XML 태그 | 생성 클래스 | 직접 기반 클래스 | C++ 위젯과의 관계 |
| --- | --- | --- | --- |
| `<Image>` | [ExLabel](ExLabel.md) | `ExBasic` | `src`로 이미지 리소스를 선택하고 `fit`으로 배치합니다. 이미지가 없으면 빈 이미지 표식을 그립니다. |
| `<Label>` | [ExLabel](ExLabel.md) | `ExBasic` | 이미지 위에 `text`를 그립니다. `src`를 생략하면 텍스트만 표시합니다. |
| `<Button>` | [ExXmlButton](ExXmlButton.md) | `ExBasic` | XML 버튼은 `onClick`을 지원합니다. 이미지와 텍스트를 함께 표시하는 C++ 버튼은 `ExLabel`을 상속한 [ExButton](ExButton.md)입니다. |
| `<ListView>` | [ExXmlListView](ExXmlListView.md) | `ExBasic` | 항목을 보관하고 `view()`로 내부 [ExListView](ExListView.md)를 제공합니다. |
| `<Surface>` | [ExXmlSurface](ExXmlSurface.md) | `ExBasic` | `producer()`와 `present()`로 내부 [ExSurface](ExSurface.md)에 프레임을 전달하고 표시합니다. |
| `<Dialog>` | [ExXmlDialog](ExXmlDialog.md) | `ExContainer` | XML 자식 위젯을 담습니다. `open()`을 호출하면 [ExDialog](ExDialog.md)로 모달 세션을 시작합니다. |

`<Image>`와 `<Label>`은 모두 `ExLabel`을 생성합니다. `ExLabel::createImage(parent)`는 이미지 전용 위젯을 만들며 공통 속성에 `src`와 `fit`을 추가합니다. `ExLabel::create(parent)`는 여기에 `text`, `align`, `valign`을 더합니다.

## Examples

컴파일할 때 상속 관계와 `getText()`의 반환형을 검사합니다. 실행하면 같은 패널의 두 버튼이 모두 `ExBasic`을 상속하고 `ExButton`만 `ExLabel`을 상속하는지 확인합니다. 두 `ExLabel`의 XML 속성은 `uiClass()`로 구분합니다. 그리기 없이 이미지 ID와 배치 값만 검사하므로 `photo` 리소스는 필요 없습니다.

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

`ExIsBase<T>()`는 객체의 실제 타입부터 기반 타입까지 검색합니다. `ExIsType<T>()`는 등록된 실제 타입과 정확히 일치하는지 검사합니다. 두 함수에 유효한 객체 포인터를 전달해주세요.

SDK를 설정하지 않은 Linux x86-64 호스트의 `extk-1.2/`에서 다음 명령을 실행해주세요. X11용 디버그 라이브러리를 사용합니다. X 서버 없이 검사할 수 있으며 성공하면 종료 코드는 0입니다. 디버그 로그에 위젯을 회수한 기록이 표시될 수 있습니다.

```sh
(
    set -eu
    make -C libex2/exux CONF_X11=y target-ar
    demo=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/refdoc/ko/api/ClassHierarchy.md > "$demo/types.cpp"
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

[위젯 트리](ExWidget.md#getparent) · [`ExWindow`와 포커스](ExWindow.md#givefocus) · [XML 위젯 목록](../../../../extkbldr/WIDGETS.md) · [버튼 배치 예제](README.md#examples)
