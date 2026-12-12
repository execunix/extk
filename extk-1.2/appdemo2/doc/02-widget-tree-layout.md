# 위젯 트리와 레이아웃

`WndMain`은 창 전체의 제목 바, 메뉴, 본문, 상태 바를 배치한다. 메뉴와 페이지, 팝업은 각각 자기 자식의 위치와 크기를 계산한다. 이 구조에서 본문에 새 버튼을 추가할 때는 해당 페이지의 초기화와 레이아웃 콜백에 변경을 모을 수 있다. [창 배치](../src/view/wndmain.cpp#L141) · [위젯 페이지 배치](../src/view/wgtpages.cpp#L144)

## 위젯 생성과 부모 연결

```mermaid
flowchart TB
    Window["WndMain과 공유 ExCanvas"]
    Window --> Title["제목 바와 시계"]
    Window --> Menu["WgtMenu"]
    Menu --> Items["items 배열의 메뉴 행"]
    Window --> Pages["위젯 · 토이 애니메이션 · 정보"]
    Pages --> Controls["페이지별 버튼과 표시 영역"]
    Window --> Modals["메시지 · 리스트 · 사용자 · 설정 팝업"]
    Window --> Status["상태 바"]
    Window --> Marker["포인터 표시 위젯"]
```

1. `WndMain::start()`가 `ExWindow::init()`으로 루트를 준비하고 창 캔버스를 만든다.
2. 자식을 `init(parent, name, nullptr)`로 초기화한다. `ExWidget::init()`은 부모의 자식 목록 끝에 위젯을 붙인다. 이 단계에서는 이름, 그리기 함수, 리스너를 지정하고 위치와 크기는 후속 `layout()`에 맡긴다.
3. 페이지 세 개와 팝업 다섯 개는 같은 창의 자식이다. 자식 위젯을 C++ 멤버나 멤버 배열로 보유하므로 페이지를 전환하거나 대화상자를 다시 열 때 기존 인스턴스를 재사용한다.

[창과 자식 초기화](../src/view/wndmain.cpp#L621) · [부모에 위젯 연결](../../libex2/exwidget.cpp#L296) · [창 멤버 선언](../src/view/wndmain.h#L48)

종료 시 앱은 창의 `destroy()`를 호출한 뒤 C++ 객체를 해제한다. `ExWidget::destroy()`는 트리에서 자식을 분리하고 `Ex_CbDestroyed`를 보낸다. `WndMain::onDestroyed()`는 시계와 애니메이션 타이머를 멈추고 커서 표시와 임시 입력 필터를 정리한다. [종료 흐름](../src/appdemo2.cpp#L568) · [위젯 파괴](../../libex2/exwidget.cpp#L319) · [창의 정리 콜백](../src/view/wndmain.cpp#L183)

## 첫 배치와 자식 레이아웃

```mermaid
flowchart TD
    Create["WM_CREATE"] --> Root["window.layout로 창 크기 전달"]
    Root --> Store["ExWidget::layout가 area 저장"]
    Store --> Notify["Ex_CbLayout과 Ex_LayoutInit"]
    Notify --> Children["컨테이너가 자식마다 layout 호출"]
    Children --> Done["콜백에서 Ex_LayoutDone 설정"]
    Done --> Rebuild["Ex_Exposed 표시와 가시 영역 재계산 예약"]
```

초기 배치 필터는 첫 `WM_CREATE`에서 창의 클라이언트 크기로 `layout()`을 호출한다. `Ex_Break | Ex_Remove`를 반환해 메시지 배달을 끝내고 자신을 제거한다. `layout()`은 부모 기준 `ExRect`를 `area`에 저장하고 `Ex_CbLayout` 콜백을 실행한다. 컨테이너 콜백은 자식에 `layout()`을 호출한 후 `cbinfo->subtype`을 `Ex_LayoutDone`으로 설정한다. 가시 트리에서는 배치에 따른 변경 영역과 새 가시 좌표가 다음 렌더에서 계산된다. [초기 배치 필터](../src/view/wndmain.cpp#L683) · [레이아웃 호출](../../libex2/exwidget.cpp#L488) · [변경 전후 영역 수집](../../libex2/exrender.cpp#L131)

| 값과 API | 사용 위치 |
| --- | --- |
| `area` | 부모 기준 위치와 크기다. 메뉴 안의 행은 메뉴 왼쪽 위를 기준으로 배치한다. [메뉴 행 배치](../src/view/wgtmenu.cpp#L104) |
| `calcRect()` | 배치 결과를 바탕으로 컬링에서 계산한 `origin`과 위젯 크기로 캔버스 좌표를 얻는다. 앱의 공용 창 캔버스에서는 그리기와 포인터 좌표 비교에 쓴다. [좌표 계산](../../libex2/exwidget.cpp#L119) · [포인터 비교](../src/view/wgtpages.cpp#L255) |
| `extent` | 부모 영역으로 잘린 영역이다. 입력 판정은 이 영역에 `setSelect()` 여백을 더해 계산한다. [부모 영역과 교차](../../libex2/exwidget.cpp#L537) · [입력 범위 계산](../../libex2/exwidget.h#L340) |

예를 들어 메뉴의 `area`가 `(8, 52)`에서 시작하고 첫 행을 메뉴의 `(8, 8)`에 배치하면, 행의 그리기 원점은 창 기준 `(16, 60)`이 된다. 부모 기준 배치 좌표와 포인터 메시지의 창 기준 좌표를 비교할 때는 `calcRect()`로 좌표계를 맞춘다. [창 여백과 제목 높이](../src/view/wndmain.cpp#L32) · [메뉴 안쪽 여백](../src/view/wgtmenu.cpp#L27)

## 메뉴와 페이지 전환

- `WgtMenu::entries[]`는 메뉴 표시 문구, 들여쓰기 깊이, 실행 동작을 정의한다. `NavPage`는 `CMD_PAGE_SHOW`를 보내고 `NavPopup`은 `WM_APP_SHOW`를 보낸다. 메뉴 행은 모두 `WgtMenu`의 직접 자식이며, `depth`로 그룹 아래 들여쓰기와 가시성을 결정한다. [메뉴 항목 표](../src/view/wgtmenu.cpp#L16) · [메뉴 활성화 처리](../src/view/wgtmenu.cpp#L131) · [메뉴 자식 초기화](../src/view/wgtmenu.cpp#L235)
- 그룹을 열거나 닫으면 보이는 행만 다시 배치한다. 전체 메뉴 높이에 맞춰 최상위 행의 높이를 계산하고 하위 행을 들여쓴다. [그룹 펼침 처리](../src/view/wgtmenu.cpp#L160) · [메뉴 배치](../src/view/wgtmenu.cpp#L82)
- 창은 세 페이지에 같은 본문 사각형을 미리 준다. `showPage()`는 가시성, 메뉴의 `Ex_Set`, 포커스, 상태 바를 갱신한다. 토이 타이머는 애니메이션 페이지가 표시되고 재생이 허용되는 동안 동작한다. [본문 사각형 계산](../src/view/wndmain.cpp#L158) · [페이지 전환](../src/view/wndmain.cpp#L506) · [재생 조건](../src/view/wgtpages.cpp#L640)

## 창 크기 변경

Linux X11에서는 다음 순서로 창과 캔버스의 크기를 바꾼다.

```mermaid
flowchart LR
    Event["X11 ConfigureNotify"] --> Limit{"640 × 360 이상인가"}
    Limit -->|예| Size["WM_SIZE"]
    Limit -->|아니요| Request["최소 크기로 변경 요청"]
    Request --> Event
    Size --> Buffers["새 캔버스와 X11 출력 버퍼 확보"]
    Buffers --> Layout["창과 팝업의 레이아웃 갱신"]
    Layout --> Repair["전체 창을 다음 갱신 영역으로 등록"]
```

`WatchApp`은 X11 창에 최소 크기 힌트를 설정한다. 실제 크기가 최소값보다 작게 통지되면 `XResizeWindow()`로 다시 요청한다. 크기가 달라진 `WM_SIZE`는 `LcdOut::onSize()`가 받아 새 버퍼 할당에 성공한 뒤 교체한다. 이어 입력 경계와 창 크기를 갱신하고 자식을 재배치한다. 팝업 패널은 주어진 뷰포트에 맞게 크기와 드래그 위치를 제한한다. [X11 크기 힌트](../src/watch.cpp#L353) · [크기 통지](../src/watch.cpp#L303) · [백버퍼 교체와 재배치](../src/lcdout.cpp#L140) · [팝업 패널 위치 계산](../src/view/popupdrag.cpp#L66)

Windows에서는 `LcdOut::onSize()`가 네이티브 `WM_SIZE`의 클라이언트 크기를 받는다. 창을 최소화할 때는 기존 캔버스를 유지한다. 실제로 크기가 달라지면 새 캔버스를 확보한 뒤 창을 재배치하고 전체 영역을 갱신 대상으로 등록한다. [Windows 크기 필터](../src/lcdout.cpp#L490) · [캔버스 교체와 재배치](../src/lcdout.cpp#L454)

Linux fb0에서는 시작할 때 디스플레이 크기를 읽어 캔버스를 구성한다. [fb0 초기 크기](../src/watch.cpp#L757)

[유형별 문서 목록](README.md) · [이전 문서 · 프로그램 시작과 입력 메시지](01-app-lifecycle-and-input.md) · [다음 문서 · 위젯 이벤트와 포커스](03-widget-events-focus.md) · [그리기와 부분 갱신](04-rendering-damage.md)
