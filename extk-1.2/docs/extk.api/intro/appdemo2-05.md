# [appdemo2-05] 위젯 이벤트와 포커스

[English](en/appdemo2-05.md)

[전체 목록](README.md) · 게시글 22 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=22) · [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-05.html)

## 개요

위젯 페이지에서 `+`를 짧게 누르면 카운터가 40에서 41로 바뀝니다.
버튼을 누른 채로 있으면 값이 계속 올라갑니다.
같은 버튼을 키보드로 실행하거나 `widget PageWidgets/btn_inc` 명령으로 실행해도 숫자가 바뀝니다.
세 경로가 공유하는 지점은 **버튼에 등록한 리스너**입니다.

이 글에서는 리스너가 어떤 입력 단계에서 호출되는지, 어떤 위젯이 입력을 받는지, 드래그 중에 그 대상이 어떻게 유지되는지 살펴봅니다.
마지막에는 같은 화면을 좌표와 이름으로 각각 조작해 차이를 확인합니다.

**핵심 요약**

- 증가·감소 버튼은 같은 함수를 `Ex_CbActivate` 리스너로 각각 등록합니다. 길게 누르면 250 ms 뒤부터 100 ms 간격으로 반복 콜백이 들어옵니다.
- 버튼의 입력 영역은 그린 모양보다 넓게 잡을 수 있고, 포인터·Tab·명령은 대상을 고를 때 서로 다른 조건을 검사합니다.
- 드래그 중에는 캡처한 위젯이 이동을 계속 받고, 모달이 열려 있으면 포커스 범위가 그 팝업으로 제한됩니다.

## 1. 리스너 등록과 호출 단계 구분하기

[위젯 페이지 초기화](../../../appdemo2/src/view/wgtpages.cpp)에서 감소 버튼과 증가 버튼은 하나의 함수를 공유합니다.

```cpp
const ExCallback activate(this, &WgtPageWidgets::onActivate);
for (WgtButton* button : { &btn_dec, &btn_inc, &btn_reset, &btn_toggle, &hit_target, &filter_button }) {
    if (!button->tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
}
```

버튼마다 [고정 풀](../../../appdemo2/src/watch.h)의 서로 다른 슬롯에 `activate`의 호출 대상을 복사하므로 초기화 함수가 끝나도 각 버튼의 등록은 유지됩니다.
등록에 실패하면 `init()`은 `false`를 반환합니다.
마지막 인자 `Ex_CbActivate`는 libex2가 어떤 리스너 목록을 찾을지 정합니다.
호출된 함수 안에서는 `widget`이 **어느 버튼인지**, `cbinfo->type`이 **어떤 단계인지** 알려 줍니다.
`type`이 `Ex_CbActivate`이면 최종 활성화 단계입니다.

![버튼을 길게 누른 뒤 놓을 때까지의 시간축. 기본 설정에서는 누른 뒤 250 ms가 지나면 첫 반복이 시작됩니다. 이후 100 ms마다 반복되고, 버튼을 놓을 때 조건에 따라 활성화됩니다.](img/appdemo2-05-01-button.svg)

그림처럼 480 ms 동안 누르면 기본 주기에서 250 ms, 350 ms, 450 ms에 세 번 반복됩니다.
같은 버튼 위에서 놓으면 놓기와 최종 활성화가 이어집니다.

윈도우 필터를 통과한 포인터 메시지는 [ProcWndEvent()](../../../libex2/extk/exwproc.cpp)에서 처리합니다.
짧은 클릭에서도 진입, 누름, 놓기, 최종 활성화가 차례로 발생할 수 있습니다.
값을 바꾸는 코드를 넣기 전에 어느 단계에서 실행할지 먼저 정해주세요.

| 콜백의 `type` | 발생 조건 | 리스너가 할 일 |
| --- | --- | --- |
| `Ex_CbPtrEnter`, `Ex_CbPtrLeave` | 포인터가 가리키는 위젯이 달라집니다. | 진입과 이탈에 따른 표시를 바꿉니다. |
| `Ex_CbButPress` | 누른 좌표에서 대상이 선택됩니다. | 드래그 시작 좌표를 저장하거나 캡처를 시작합니다. |
| `Ex_CbPtrMove` | 포인터가 이동하고 대상이 정해집니다. | 캡처 여부를 확인하고 이동량을 계산합니다. |
| `Ex_CbButRepeat` | 타이머가 만료되고 누른 위젯과 진입 위젯이 같습니다. | `subtype`의 반복 횟수와 위젯 상태를 사용합니다. |
| `Ex_CbButRelease` | 누른 대상이 남아 있는 상태에서 버튼을 놓습니다. | 이동을 마무리하고 캡처를 해제합니다. |
| `Ex_CbActivate` | 놓은 지점의 대상이 처음 누른 위젯과 같고 누름이 취소되지 않았습니다. 키보드 입력과 위젯 이름을 지정한 명령도 이 단계에 도달합니다. | 클릭 동작을 실행합니다. |

### 길게 누르면 값이 몇 번 바뀔까요?

[누름 처리기](../../../libex2/extk/exwproc.cpp)는 누름 콜백에서 대상이 유지되면 반복 타이머를 시작합니다.
[기본 지연 시간](../../../libex2/extk/exapp.cpp)은 첫 반복까지 250 ms, 이후 100 ms입니다.
실제 호출 시점은 다른 메시지 처리와 그리기에 걸리는 시간에 따라 달라집니다.

[반복 콜백](../../../libex2/extk/exwindow.cpp)은 `subtype`에 1부터 시작하는 반복 횟수를 넣습니다.
[놓기 처리기](../../../libex2/extk/exwproc.cpp)는 타이머를 멈추고 누른 위젯에 놓기를 전달한 뒤, 놓은 좌표에서 대상을 다시 찾습니다.
최종 활성화까지 이어지면 그동안의 반복 횟수가 `subtype`에 들어갑니다.

| 예제 | 반복 콜백마다 | 같은 버튼 안에서 놓아 최종 활성화될 때 | 반복이 3회였다면 |
| --- | --- | --- | --- |
| 카운터 `+` | 1 증가 | 1 증가 | 40 → 44 |
| 리스트뷰의 아래쪽 스크롤 버튼 | 1행 이동 | `subtype == 0`일 때만 1행 이동 | 3행 이동 |
| 토글 버튼 | 무시 | 한 번 전환 | 한 번 전환 |

위 예는 값이나 스크롤이 상한에 도달하지 않고, 아래 버튼을 끌지 않은 경우입니다.
[카운터 처리](../../../appdemo2/src/view/wgtpages.cpp)와 [리스트뷰 스크롤 버튼 처리](../../../libex2/exux/exlistview.cpp)를 비교하면 됩니다.
리스트뷰에서는 다음 조건으로 자동 반복이 끝난 뒤 한 행을 더 이동하는 일을 막습니다.

```cpp
const bool step = (((cbinfo->type == Ex_CbActivate) && (cbinfo->subtype == 0U)) ||
                   (cbinfo->type == Ex_CbButRepeat));
```

### 반복 콜백에서 메시지의 수명 지키기

[누름 처리기](../../../libex2/extk/exwproc.cpp)는 반복 타이머가 사용할 메시지를 윈도우에 복사합니다.
[onRepeatBut()](../../../libex2/extk/exwindow.cpp)는 이 값을 복사한 지역 변수를 `Ex_CbButRepeat`의 `cbinfo->exmsg`로 전달합니다.
콜백 안에서 누른 좌표를 읽을 수 있습니다. 콜백이 끝난 뒤에도 좌표가 필요하면 `ExPoint` 값을 따로 복사해주세요.

## 2. 화면에 그린 버튼보다 넓은 입력 영역 만들기

[WgtButton::init()](../../../appdemo2/src/view/wgtbutton.cpp)은 [ExButton::init()](../../../libex2/exux/exbutton.cpp)으로 버튼을 초기화한 뒤 앱의 그리기 함수를 등록합니다.
포인터로 대상을 찾을 때, Tab으로 포커스를 옮길 때, 명령으로 포커스를 지정할 때는 검사 조건이 각각 다릅니다.

| 상태 | 포인터로 대상을 찾을 때 | 일반 화면에서 Tab으로 이동할 때 |
| --- | --- | --- |
| `Ex_Selectable` | 좌표가 맞으면 대상이 될 수 있습니다. | 후보에 필요한 플래그입니다. |
| `Ex_AutoHighlight` | 이 플래그만 있어도 좌표 판정에 참여합니다. 진입·이탈 때 표시 갱신을 요청합니다. | 이 플래그만으로는 후보에 들지 않습니다. |
| `Ex_FocusRender` | 좌표 판정에는 쓰지 않습니다. | 포커스가 바뀔 때 다시 그리도록 합니다. |
| `Ex_Ghost` | 리스너까지 입력이 올 수 있어 동작 전에 활성 여부를 확인합니다. | 포커스 후보에서 제외합니다. |
| `Ex_Blocked` | 적중한 위젯이나 조상이 차단되면 대상 없이 끝납니다. | 그 분기를 건너뜁니다. |

[getSelectable()](../../../libex2/extk/exwidget.cpp)은 화면 앞쪽의 자식부터 탐색하며 숨긴 분기를 건너뜁니다.
기본 [isSelectable()](../../../libex2/extk/exwidget.h)은 부모 경계로 잘린 `extent`가 비어 있지 않을 때 [네 방향 여백을 적용한 사각형](../../../libex2/extk/exwidget.h)을 검사합니다.
비활성 버튼을 처리하는 방법은 [초기화 버튼의 isEnabled() 검사](../../../appdemo2/src/view/wgtpages.cpp)에서 확인하면 됩니다.

![가운데 28×22 버튼과 좌우 22픽셀, 상하 10픽셀의 여백. 점선으로 둘러싼 전체 입력 영역은 72×42입니다.](img/appdemo2-05-02-hit-area.svg)

위젯 페이지의 **터치 영역**은 [작은 버튼의 배치](../../../appdemo2/src/view/wgtpages.cpp)와 [입력 여백 설정](../../../appdemo2/src/view/wgtpages.cpp)을 분리합니다.
아래 예제에서 `ExBox`의 네 값은 각각 왼쪽, 위, 오른쪽, 아래로 영역을 얼마나 넓힐지 나타냅니다.

```cpp
(void)hit_target.init(this, "hit_target", "", 0);
hit_target.setSelect(ExBox(hit_margin_x, hit_margin_y, hit_margin_x, hit_margin_y));
```

[여백 상수](../../../appdemo2/src/view/wgtpages.cpp)가 가로 22, 세로 10이므로 전체 너비는 28 + 22 × 2 = 72, 높이는 22 + 10 × 2 = 42입니다.
[점선 그리기](../../../appdemo2/src/view/wgtpages.cpp)에도 같은 값을 사용합니다.
기본 800×480 윈도우에서 [04편의 좌표 계산법](appdemo2-04.md)을 적용하면 다음과 같습니다.

| 사각형 | 왼쪽 위 | 포함되는 x | 포함되는 y |
| --- | --- | --- | --- |
| 그려진 작은 버튼 | (413, 260) | 413~440 | 260~281 |
| 확장된 입력 영역 | (391, 250) | 391~462 | 250~291 |

[ExBox::contain()](../../../libex2/extk/exgeomet.h)은 왼쪽과 위쪽 경계를 포함하고 오른쪽과 아래쪽 경계를 제외합니다.
따라서 `(400, 270)`은 버튼 그림 바깥이면서 입력 영역 안입니다.
이 지점에서 눌렀다 놓으면 `hit_count`가 1 증가합니다.

## 3. 드래그 중에 입력 대상 유지하기

![위젯을 누른 시점에 캡처하고 이동량을 적용한 뒤 놓기나 취소에서 캡처를 해제하는 흐름](img/appdemo2-05-03-drag.svg)

윈도우는 포인터가 진입한 위젯(`getEntered()`), 누르기 시작한 위젯(`getPressed()`), 이동을 계속 받을 위젯(`getCapture()`)을 각각 보관합니다.
[이동 처리기](../../../libex2/extk/exwproc.cpp)는 캡처 대상이 표시되어 있고 누름·진입 대상과 같으면 새 좌표에서 다른 위젯을 찾는 과정을 건너뜁니다.
이 조건이 깨지면 캡처를 풀고 기본 탐색으로 돌아갑니다.

[리스트뷰 행의 누름 처리](../../../libex2/exux/exlistview.cpp)에서는 행을 캡처하고 시작 위치를 기록합니다.

```cpp
ExWindow* const window = getWindow();
if (window != nullptr) {
    window->setCapture(widget);
}
drag_y = cbinfo->exmsg->pt.y;
drag_offset = offset;
drag_moved = false;
```

| 대상 | 이동 계산 | 놓기 또는 전환 처리 |
| --- | --- | --- |
| [팝업 제목](../../../appdemo2/src/view/popupdrag.cpp) | 제목에서 잡은 상대 위치를 유지하고 패널을 윈도우 안에 제한합니다. | 버튼을 놓으면 캡처를 해제합니다. 팝업을 열고 닫을 때 [ExDialog](../../../libex2/exux/exdialog.cpp)가 누름과 진입 상태도 지웁니다. |
| [정보 페이지 이미지](../../../appdemo2/src/view/wgtpages.cpp) | 윈도우 좌표에서 페이지 원점과 잡은 위치를 빼고 [setPos()](../../../appdemo2/src/view/wgtpages.cpp)로 이동합니다. | 놓거나 [다른 페이지로 전환](../../../appdemo2/src/view/wndmain.cpp)할 때 정리합니다. |
| [리스트뷰 행](../../../libex2/exux/exlistview.cpp) | 시작 y에서 현재 y를 빼고 행 높이로 나눈 값을 시작 오프셋에 더합니다. | 한 행 이상 끌었다면 같은 행 위에서 놓아도 새 선택을 만들지 않습니다. |
| [스크롤 트랙](../../../libex2/exux/exlistview.cpp) | 손잡이를 잡은 위치를 유지합니다. 빈 트랙을 누르면 손잡이 중앙을 그 지점으로 옮깁니다. | 캡처를 풀고 취소되지 않은 마지막 y 좌표가 바뀌었으면 이동량을 반영합니다. |
| [아래 버튼](../../../libex2/exux/exlistview.cpp) | 세로 이동이 4픽셀에 도달하면 반복 타이머를 끄고 손잡이 이동으로 전환합니다. | 드래그가 끝날 때 한 행을 더 이동하지 않습니다. |

예를 들어 evdev 입력에서 `SYN_DROPPED`를 받으면 [WatchGui::cancel_touch()](../../../appdemo2/src/watch.cpp)가 터치 상태를 초기화합니다.
누름 메시지를 이미 보냈을 때만 [CancelPtrEvent()](../../../appdemo2/src/message.cpp)를 호출합니다. 이 함수는 놓기 메시지의 좌표를 `(-1, -1)`로 지정하고 [`PTR_CANCELLED`](../../../appdemo2/src/message.h)(`Ex_PtrCancelled`) 플래그를 설정해 보냅니다.
각 드래그 처리기는 취소 좌표로 이동하는 일을 건너뛰고 캡처를 정리합니다.
X11에서 포커스 이동만으로 이 취소 경로를 시험할 수는 없습니다. [appdemo2의 입력 처리기](../../../appdemo2/src/watch.cpp)는 [libex2의 X11 예제](../../../libex2/extk/exapp.cpp)와 달리 `FocusOut`을 `WM_KILLFOCUS`로, `UnmapNotify`를 `WM_SHOWWINDOW`로 변환하지 않습니다.
[ExWindow::setCapture()](../../../libex2/extk/exwindow.h)는 libex2 윈도우 내부의 대상 포인터를 지정합니다.
운영체제가 윈도우 바깥의 입력도 이 윈도우에 전달한다는 보장은 없습니다.

### 리스트뷰에서 행, 선택, 포커스 구분하기

[WgtList](../../../appdemo2/src/view/wgtlist.cpp)는 [ExListView](../../../libex2/exux/exlistview.cpp)를 상속하고 화면에 보이는 7개 행을 만듭니다.
첫 데이터 인덱스가 10이면 `row_0`은 데이터 10을, `row_2`는 데이터 12를 표시합니다.
[setOffset()](../../../libex2/exux/exlistview.cpp)은 첫 인덱스를 범위 안으로 제한한 뒤 [행과 트랙의 갱신](../../../libex2/exux/exlistview.cpp)을 요청합니다.

[setSelect(int32)](../../../libex2/exux/exlistview.cpp)는 데이터 인덱스를 선택합니다.
선택이 바뀌면 `ExListView::CbSelect`의 `subtype`에 새 인덱스를 넣어 알립니다.
앞 절의 `ExWidget::setSelect(ExBox)`와 이름이 같으므로 인자의 타입과 수신 객체를 함께 확인해주세요.

[X11 이벤트 처리기](../../../appdemo2/src/watch.cpp)는 휠을 굴리면 `WM_APP_LIST_WHEEL`에 윈도우 좌표와 이동할 행 수를 담아 게시합니다.
[Windows 입력 필터](../../../appdemo2/src/view/wndmain.cpp)는 리스트뷰 데모나 사용자 리스트뷰가 열려 있고 포인터가 그 리스트뷰 안에 있을 때만 `WM_MOUSEWHEEL`을 이 메시지로 바꿉니다.
[현재 모달의 onWheel()](../../../appdemo2/src/view/wgtlistpopup.cpp)은 포인터가 리스트뷰 안에 있을 때 [ExListView::scrollBy()](../../../libex2/exux/exlistview.cpp)로 한 눈금에 세 행씩 표시 범위를 옮깁니다. 선택은 유지합니다.
두 플랫폼의 좌표 변환과 이벤트 처리 위치는 [10편](appdemo2-10.md)에서 설명합니다.

## 4. 키보드 포커스와 모달 입력 경로 읽기

![윈도우 필터에서 열린 모달을 먼저 검사하고, 일반 화면에서는 포커스 이동과 현재 대상 활성화를 구분하는 키보드 처리 경로](img/appdemo2-05-04-focus.svg)

[WndMain::onFilter()](../../../appdemo2/src/view/wndmain.cpp)는 [ExDialog::active()](../../../libex2/exux/exdialog.cpp)로 현재 모달을 찾습니다.
모달이 열려 있으면 그 팝업으로 포커스 범위를 제한합니다.
[ExFocusScope::dispatchKey()](../../../libex2/extk/exfocus.cpp)는 키 누름과 뗌을 포커스 위젯에 먼저 전달합니다. 처리되지 않으면 포커스 범위의 루트까지 부모를 차례로 찾아갑니다.
그래도 처리되지 않은 키 누름(`WM_KEYDOWN`)은 현재 모달의 `onKeyDown()`이나 메인 윈도우의 키 처리기로 넘어갑니다.

| 입력 | 일반 화면 | 리스트뷰 데모를 열었을 때 |
| --- | --- | --- |
| Tab / Shift+Tab | 포커스를 다음 / 이전 후보로 옮깁니다. | 확인과 취소 사이를 이동합니다. |
| 좌우 방향키 | 이전 / 다음 후보로 옮깁니다. | 확인과 취소 사이를 이동합니다. |
| 위아래 방향키 | 이전 / 다음 후보로 옮깁니다. | 데이터 선택을 이동합니다. |
| Home | 현재 페이지의 메뉴 행으로 이동합니다. | 첫 데이터를 선택합니다. |
| Enter / Space | 포커스 대상의 활성화 리스너를 호출합니다. | 포커스된 버튼에 따라 선택을 확정하거나 취소합니다. |
| Esc | 임시 입력 필터를 해제합니다. 필터가 없으면 종료합니다. | 리스트뷰 팝업을 닫고 선택을 취소합니다. |

일반 화면에서 Tab이나 방향키를 누르면 [moveFocus()](../../../appdemo2/src/view/wndmain.cpp)가 [ExFocusScope::move()](../../../libex2/extk/exfocus.cpp)를 호출합니다.
선택 가능 위젯을 순회하면서 자신이나 조상이 숨겨졌거나 `Ex_Ghost`, `Ex_Blocked`, `Ex_Destroyed` 상태이면 후보에서 제외합니다.
마지막 후보에서 앞으로 이동하면 첫 후보로 돌아갑니다.
Home은 후보를 순회하지 않고 `giveFocus(menu.getPageItem(cur_page))`로 현재 페이지의 메뉴 행에 바로 포커스를 줍니다.
[giveFocus()](../../../libex2/extk/exwindow.cpp)는 이전 경로와 새 경로를 비교해 포커스 플래그와 콜백을 갱신합니다.

[리스트뷰 데모](../../../appdemo2/src/view/wgtlistpopup.cpp)에서는 확인 버튼에 포커스를 둔 채 방향키로 항목을 바꿀 수 있습니다.
[각 행](../../../libex2/exux/exlistview.cpp)은 포인터로 선택할 수 있지만 개별 키보드 포커스를 표시하지 않습니다.
리스트뷰 데모와 설정 팝업을 닫을 때 [ExDialog](../../../libex2/exux/exdialog.cpp)가 이전 포커스 대상의 유효성을 확인하고 복원합니다.

## 5. 실습으로 입력 경로 비교하기

Linux x86-64의 X11 터미널에서 `extk-1.2/appdemo2/`를 기준으로 실행해주세요.
실습용 디렉터리에서 기본 800×480 윈도우를 열어 결과를 PNG로 저장합니다.

```sh
make CONF_X11=y -j"$(nproc)"
lab=$(mktemp -d ../out/events.XXXXXX) && (
    cd "$lab" && ../dbg/appdemo2_x11_x64_a.bin <<'EOF'
click 400 270
capture hit-once.png
widget PageWidgets/hit_target
widget focus PageWidgets/btn_inc
key enter
capture hit-twice.png
quit
EOF
)
printf '%s\n' "$lab"
```

1. `hit-once.png`에서 터치 영역의 횟수가 1이고 카운터가 40인지 확인해주세요. 윈도우 크기가 예제와 다르면 `enum`으로 `PageWidgets`와 `hit_target`의 위치를 확인한 뒤 터치 좌표를 다시 계산해주세요.
2. `hit-twice.png`에서는 터치 횟수가 2이고 카운터가 41입니다. 이름으로 버튼을 활성화할 때는 중앙 좌표를 채워 최종 활성화만 전달합니다. 이 명령으로는 점선 여백의 좌표 판정을 시험할 수 없습니다.
3. `key enter`를 빼고 새 실습 디렉터리에서 다시 실행해주세요. `widget focus`만으로는 카운터가 변하지 않습니다.

| 명령 | 대상 선택 | 확인할 수 있는 동작 |
| --- | --- | --- |
| `click x y` | 포인터 좌표와 `getSelectable()` | 누름·놓기, 확장 영역 판정 |
| `widget 경로` | 활성 범위 안에서 `Ex_Selectable` 검사 | 지정한 대상의 최종 활성화 |
| `widget focus 경로` | 활성 범위 안에서 `Ex_FocusRender` 검사 | 포커스 이동 |
| `key enter` | 윈도우 필터에서 열린 모달 또는 일반 화면의 포커스 검사 | 그 화면의 Enter 동작 |

[합성 입력](../../../appdemo2/src/appdemo2.cpp) · [이름 명령의 사용 가능 조건](../../../appdemo2/src/widgetcommand.cpp) · [활성화 및 포커스 분기](../../../appdemo2/src/widgetcommand.cpp) · [명령과 입력 자동화](appdemo2-09.md)

## 마치며

포인터와 키보드, 위젯 명령이 모두 같은 활성화 리스너를 호출하므로 카운터를 바꾸는 코드는 한 곳에만 작성하면 됩니다.
입력 영역을 넓히면 터치 화면에서도 작은 버튼을 누르기 쉽습니다. 포인터를 캡처하면 드래그 중에 포인터가 위젯 밖으로 나가도 이동이 끊기지 않습니다.
다음 글에서는 리스너가 바꾼 값이 화면에 그려지는 과정과 부분 갱신을 살펴봅니다.
읽어 주셔서 감사합니다.

[이전 · 위젯 트리와 레이아웃](appdemo2-04.md) · [목차](appdemo2-02.md#목차) · [다음 · 그리기와 부분 갱신](appdemo2-06.md)
