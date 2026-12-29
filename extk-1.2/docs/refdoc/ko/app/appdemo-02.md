# appdemo 02 · 위젯 트리와 패널 배치

[appdemo](appdemo.md) · [앱 색인](README.md) · [English](../../en/app/appdemo-02.md)

## 개요

하단의 `Right Panel`로 오른쪽 패널을 숨기면 버튼 여섯 개가 한꺼번에 사라져도 터미널에 표시되는 위젯 수는 그대로입니다. 패널을 다시 표시하면서 버튼이 위젯 트리에 남아 있는지, 버튼과 조상 위젯의 표시 플래그가 각각 어떻게 바뀌는지 확인합니다.

**핵심 요약**

- 패널을 숨겨도 `enum`의 위젯 수는 31개 그대로이고, 버튼으로 시작한 순회는 숨긴 패널의 자식을 `Ex_Discard`로 건너뜁니다.
- `WndMain::onLayout()`이 800×480 윈도우의 작업 영역을 계산하고, 각 패널이 같은 콜백으로 자식 버튼을 다시 배치합니다.
- 크기를 바꾸면 배치를 다시 계산하므로 수동으로 옮긴 거리는 사라지며, `setVisible(false)`는 입력 상태와 `visualRgn`을 비우고 자식의 표시 플래그는 유지합니다.

## 같은 트리를 두 가지 방법으로 순회하기

Linux X11에서 `extk-1.2/`를 기준으로 [첫 실행](appdemo-01.md)을 마친 뒤 팝업, 대화상자와 appcore 결과 위젯을 모두 닫아주세요. 4채널 통신 중이면 `Disconnect`를 눌러주세요.

1. 오른쪽 패널을 숨긴 상태에서 실행한 터미널에 `enum`을 입력해주세요. `pan2` 옆은 `[ ]`이고 아래의 `btns2-0`부터 `btns2-5`까지는 `[*]`로 표시됩니다.
2. 하단 첫 버튼 `List Widgets`를 눌러주세요. `enumBackToFront`와 `enumFrontToBack` 두 구간에서 `pan2 enter`를 찾아주세요. 숨겨진 패널의 자식과 `pan2 leave`는 출력되지 않습니다.
3. `Right Panel`로 패널을 보인 뒤 두 순회를 반복해주세요. `enum`의 총수는 여전히 31개이고, 버튼으로 시작한 순회에는 `pan2`의 자식이 나타납니다.

[Connect 4](appdemo.md#connect-4)를 누르고 `enum`을 실행하면 위젯 수가 36개로 늘어납니다. [WgtChannels::open()](../../../../appdemo/src/view/wgtchannels.cpp)이 `Channels`와 그 자식 `TCP1`∼`TCP4`를 메인 윈도우에 붙이기 때문입니다. `Disconnect`를 누르면 이 가지를 분리하므로 다시 31개가 됩니다.

[WndMain의 멤버](../../../../appdemo/src/view/wndmain.h)인 `panes[3]`과 버튼 배열 사이의 관계는 `initBtn()`이 호출하는 `init(parent, name, NULL)`에서 정해집니다. 아래는 메인 윈도우의 자식 중 패널 부분만 뽑은 구조입니다.

```text
AppDemoWndMain
├─ pan0  panes[0] ─ btns0[0] … btns0[4]
├─ pan1  panes[1] ─ btns1[0] … btns1[5]
└─ pan2  panes[2] ─ btns2[0] … btns2[5]
```

[터미널의 on_enum()](../../../../appdemo/src/appdemo.cpp)은 `Ex_CbEnumEnter`마다 `subtype`을 하나씩 늘리고 `isFlagVisible()`로 현재 노드의 표시 상태를 출력합니다. [버튼의 onEnum()](../../../../appdemo/src/view/wndmain.cpp)은 표시 플래그가 꺼진 노드를 만나면 `Ex_Discard`를 반환합니다. [순회 함수](../../../../libex2/extk/exwidget.cpp)는 이때 그 노드의 자식과 이탈 콜백을 건너뜁니다. 두 순회 방향은 형제 목록의 어느 끝부터 방문하는지도 다릅니다.

## 800×480 윈도우의 좌표 계산하기

[WndMain::onLayout()](../../../../appdemo/src/view/wndmain.cpp)은 제목 36픽셀과 메뉴 30픽셀을 위에서 빼고 네 변에 16픽셀씩 여백을 둡니다. [ExRect::offset()과 inset()](../../../../libex2/extk/exgeomet.h)을 적용한 작업 영역은 `(16, 82, 768, 382)`입니다. 아래 값은 부모 기준 `(x, y, 너비, 높이)`이며 비율 계산마다 정수 나눗셈을 합니다.

| 대상 | 작업 영역에서의 위치와 크기 | 시작 로그 |
| --- | --- | --- |
| `pan0` | 높이의 88%에서 시작해 12%를 차지합니다. | `(16, 418, 768, 45)` |
| `pan1` | 왼쪽 위에서 너비 18%, 높이 84%를 씁니다. | `(16, 82, 138, 320)` |
| `pan2` | 왼쪽에서 너비의 82%만큼 옮겨 `pan1`과 같은 크기로 놓습니다. | `(645, 82, 138, 320)` |

각 `panes[i].layout()`은 같은 콜백을 패널 기준으로 다시 호출합니다. 아래 패널은 여백과 간격을 뺀 너비를 5열로, 양쪽 패널은 높이를 6행으로 나눕니다. 배치를 마치면 `cbinfo->subtype`에 `Ex_LayoutDone`을 기록합니다.

## 위치 변경과 표시 변경 구분하기

`Move Left`로 패널을 옮긴 뒤 윈도우의 너비를 바꿔보면 됩니다. [WM_SIZE 처리](../../../../libex2/extk/exwproc.cpp)에서 새 크기로 배치를 다시 계산하므로 수동으로 더한 이동량이 초기 위치 계산에 남지 않습니다. 같은 크기로 유지하면 재배치를 건너뜁니다.

`setVisible(false)`는 입력 상태를 해제하고 `visualRgn`을 비운 뒤 영역 재계산을 요청합니다. 자식의 표시 플래그는 유지됩니다. 따라서 `[*]`가 붙은 버튼이 보이지 않으면 부모부터 확인해주세요. `isVisible()`은 독립 `ExWindow`까지 조상의 플래그를 따라가며, 다른 위젯에 가려지는 범위는 이후 그리기 단계에서 결정됩니다.

## 마치며

`enum`에서 `[*]`로 표시된 버튼이 화면에 보이지 않을 때는 부모 패널의 표시 플래그부터 확인합니다. 윈도우 크기를 바꾼 뒤 버튼이 이동했다면 `onLayout()`이 계산한 좌표를 패널의 왼쪽 위 모서리를 기준으로 살펴보면 됩니다.

다음 글에서는 버튼 입력과 포커스 이동을 살펴봅니다. 읽어 주셔서 감사합니다.

[이전 · 01](appdemo-01.md) · [앱 목차](appdemo.md) · [다음 · 03](appdemo-03.md)
