# [appdemo2-04] 위젯 트리와 레이아웃

[English](en/appdemo2-04.md)

[전체 목록](README.md) · 게시글 21 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=21) · [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-04.html)

## 개요

왼쪽 메뉴의 첫 행을 `enum`으로 확인하면 위치가 `(8, 8)`로 나옵니다.
그런데 윈도우 좌표 `(8, 8)`에 포인터를 놓으면 첫 메뉴 행 위에 있는 제목 바를 가리킵니다.
첫 행의 위치는 **메뉴 안에서** 잰 값이고, 포인터 좌표는 **윈도우 안에서** 잰 값이기 때문입니다.

800×480 화면에서 위젯을 소유하는 객체와 배치를 정하는 콜백을 찾고, 위젯이 그려지는 윈도우 좌표를 계산해봅니다.
마지막에는 메뉴를 펼치고 페이지를 전환하면서 같은 객체의 위치와 표시 상태가 어떻게 바뀌는지 확인합니다.

**핵심 요약**

- 위젯의 `area`는 부모 기준 좌표이므로 윈도우 좌표는 조상의 위치를 차례로 더해 구합니다. 첫 메뉴 행의 `(8, 8)`은 윈도우에서 `(16, 60)`입니다.
- `init()`은 페이지와 버튼을 부모 위젯에 연결합니다. 부모에 등록한 `Ex_CbLayout` 리스너가 자식 위젯을 배치합니다.
- 첫 배치는 일회성 `WM_CREATE` 필터가 맡고, 크기가 바뀌면 새 버퍼를 준비한 뒤 부모가 자식에게 새 사각형을 넘깁니다.

## 1. 화면에서 부모와 자식 찾기

![800×480 Night 스킨의 한국어 위젯 화면. 위쪽 제목 바와 왼쪽 메뉴, 오른쪽 카운터와 터치 실습 영역, 아래쪽 상태 바가 보입니다.](img/appdemo2-04-01-main.png)

그림은 설정에서 한국어를 선택한 화면입니다.
새 설정으로 시작하면 Night 스킨에 영어가 표시됩니다.
언어를 바꿔도 `menu_0`과 `PageWidgets`처럼 코드에 등록한 이름은 그대로입니다.

[WndMain::onLayout()](../../../appdemo2/src/view/wndmain.cpp)은 윈도우 너비를 `W`, 높이를 `H`로 두고 다음과 같이 영역을 나눕니다.
표에서 위치는 윈도우 왼쪽 위를 기준으로 한 픽셀 좌표입니다.

| 영역과 위젯 이름 | 시작점 (x, y) | 너비 × 높이 | 800×480에서의 크기 |
| --- | --- | --- | --- |
| 제목 바 `title` | (0, 0) | W × 44 | 800×44 |
| 왼쪽 메뉴 `menu` | (8, 52) | 150 × (H − 90) | 150×390 |
| 본문 페이지 3개 | (166, 52) | (W − 174) × (H − 90) | 626×390 |
| 상태 바 `status` | (0, H − 30) | W × 30 | 800×30 |
| 팝업 오버레이 5개 | (0, 0) | W × H | 800×480 |

메뉴와 본문의 위쪽은 제목 높이 44에 간격 8을 더한 52입니다.
본문은 왼쪽 여백 8, 메뉴 너비 150, 사이 간격 8을 지나 x=166에서 시작합니다.
오른쪽 여백 8까지 빼면 너비가 626이 됩니다.
[프레임 상수](../../../appdemo2/src/view/wndmain.cpp)와 [본문 사각형 계산](../../../appdemo2/src/view/wndmain.cpp)을 함께 읽으면 됩니다.

### 위젯 트리와 화면의 겹침 순서

![WndMain 아래에 제목, 메뉴와 메뉴 행, 상태 바, 세 페이지, 다섯 팝업, 포인터 표시가 연결됩니다. 사용자 리스트뷰 팝업과 편집기는 형제 위젯입니다.](img/appdemo2-04-02-widget-tree.svg)

화면에서 서로 겹치는 두 위젯도 같은 부모를 가질 수 있습니다.
사용자 리스트뷰에서 **추가**를 누르면 편집기가 리스트뷰 팝업 위에 열립니다.
[윈도우의 멤버 선언](../../../appdemo2/src/view/wndmain.h)과 [자식 초기화](../../../appdemo2/src/view/wndmain.cpp)를 보면 `userList`와 `userEdit`은 모두 `WndMain`을 부모로 받습니다.
두 모달을 여는 순서는 [08편](appdemo2-08.md)에서 다룹니다.

| 화면에서 찾을 대상 | 트리에서의 경로 예 | 확인할 점 |
| --- | --- | --- |
| 첫 메뉴 행 | `menu/menu_0` | 8개 행이 모두 `menu`의 직계 자식입니다. |
| 카운터 증가 버튼 | `PageWidgets/btn_inc` | 페이지가 버튼의 배치와 입력 처리를 맡습니다. |
| 애니메이션 무대와 로봇 | `PageAnim/stage/robot` | [로봇 위젯](../../../appdemo2/src/view/wgtpages.cpp)은 `ExSurface`로 완성된 프레임을 표시합니다. 프레임이 준비되지 않으면 부모인 `stage`가 직접 그립니다. |
| 정보 페이지 이미지 | `PageAbout/about_image` | 본문 안에서 드래그할 수 있습니다. |
| 사용자 리스트뷰의 첫 행 | `WgtUserListPopup/user_profiles_list/WgtList/row_0` | 프레임(`user_profiles_list`) 안에 리스트뷰(`WgtList`)가 있습니다. |
| 이름 입력란 | `WgtUserEdit/user_name` | 편집기가 윈도우의 직계 자식이므로 여기서 경로가 시작됩니다. |

제목 바의 시계는 `title`을 그릴 때 함께 출력합니다.
포인터를 따라다니는 원은 `cursor_feedback`이라는 독립 위젯입니다.
화면에 보이는 요소와 트리 노드가 항상 일대일로 대응하지는 않습니다.

[제목·상태 바 그리기](../../../appdemo2/src/view/wndmain.cpp) · [사용자 리스트뷰와 프레임](../../../appdemo2/src/view/wgtuserlistpopup.cpp) · [이름 입력란](../../../appdemo2/src/view/wgtuseredit.cpp) · [포인터 표시](../../../appdemo2/src/view/cursorfeedback.cpp)

## 2. 위젯을 만들고 배치 책임 나누기

[WndMain::start()](../../../appdemo2/src/view/wndmain.cpp)는 `ExWindow::init()`으로 루트의 이름과 초기 크기를 설정하고 `ExCanvas`를 만듭니다.
이어서 세 페이지를 윈도우에 연결하고, 페이지 전환에 사용할 포인터 배열을 채웁니다. `pageAnim`은 [`WndMain`의 멤버](../../../appdemo2/src/view/wndmain.h)로 생성될 때 이미 윈도우 참조를 받습니다.

```cpp
if (!pageWidgets.init(this)) return -1;
if (!pageAnim.init()) return -1;
if (!pageAbout.init(this)) return -1;
pages[0] = &pageWidgets;
pages[1] = &pageAnim;
pages[2] = &pageAbout;
```

`pages[]`는 이미 만든 세 페이지를 번호로 찾는 배열입니다.
트리의 연결은 각 페이지의 [ExWidget::init()](../../../libex2/extk/exwidget.cpp)이 부모의 `attachTail(this)`를 호출할 때 만들어집니다.
마지막 인자로 `nullptr`을 넘기면 초기 사각형을 생략하고 나중에 `layout()`에서 정할 수 있습니다.

### 증가 버튼 하나를 따라가기

[WgtPageWidgets::init()](../../../appdemo2/src/view/wgtpages.cpp)은 페이지 자신을 윈도우에 연결하고, 그리기 함수와 레이아웃 리스너를 등록합니다.

```cpp
(void)ExWidget::init(parent, "PageWidgets", nullptr);

drawFunc = ExDrawFunc(this, &WgtPageWidgets::onDraw);
if (!tryAddListenerCopy(gWatchGui.cbpool,
        ExCallback(this, &WgtPageWidgets::onLayout), Ex_CbLayout)) return false;
```

이 함수 안에서 `btn_inc.init(this, ...)`의 `this`는 위젯 페이지입니다.
같은 `this`라도 앞에서 본 `WndMain::start()`와 가리키는 객체가 다릅니다.
새 버튼을 추가할 때는 아래 순서로 버튼을 넣을 페이지의 코드를 찾아주세요.

| 작업 | 증가 버튼의 구현 | 결과 |
| --- | --- | --- |
| 수명 정하기 | [멤버 선언](../../../appdemo2/src/view/wgtpages.h) | 페이지가 `WgtButton btn_inc`를 보유합니다. |
| 부모와 이름 정하기 | [버튼 초기화](../../../appdemo2/src/view/wgtpages.cpp) | `PageWidgets/btn_inc`로 찾을 수 있습니다. |
| 크기와 위치 계산 | [페이지 배치](../../../appdemo2/src/view/wgtpages.cpp) | 페이지 너비에 맞춰 네 버튼이 같은 너비를 나눠 갖습니다. |
| 동작 연결 | [리스너 등록](../../../appdemo2/src/view/wgtpages.cpp) · [활성화 처리](../../../appdemo2/src/view/wgtpages.cpp) | `widget == &btn_inc`인 경우 카운터를 올립니다. |
| 변경 표시 | [카운터 갱신](../../../appdemo2/src/view/wgtpages.cpp) | 게이지와 숫자를 그리는 페이지에 `damage()`를 요청합니다. |

버튼 이름과 화면의 레이블을 분리해 두면 표시 언어를 바꿔도 같은 자동화 명령을 사용할 수 있습니다.
이 페이지의 [WgtButton](../../../appdemo2/src/view/wgtbutton.h)까지 이어지는 상속 순서는 `ExWidget` → [ExBasic → ExLabel](../../../libex2/exux/exbasic.h) → [ExButton](../../../libex2/exux/exbutton.h) → `WgtButton`입니다.
XML `<Image>`와 `<Label>`은 모두 `ExLabel`을 만듭니다. XML `<Button>`은 `ExBasic`을 직접 상속하는 `ExXmlButton`을 만듭니다.
[WgtButton::init()](../../../appdemo2/src/view/wgtbutton.cpp)은 [ExButton::init()](../../../libex2/exux/exbutton.cpp)으로 기본 플래그를 설정한 뒤 앱의 그리기 함수를 연결합니다.

## 3. 부모 좌표를 윈도우 좌표로 바꾸기

![메뉴 원점 (8, 52)에 첫 행의 부모 기준 위치 (8, 8)을 더해 윈도우 기준 원점 (16, 60)을 구하는 과정](img/appdemo2-04-03-coordinates.svg)

첫 메뉴 행은 [메뉴 안쪽 여백](../../../appdemo2/src/view/wgtmenu.cpp)만큼 들어간 곳에 있습니다.
기본 크기의 윈도우에서 첫 행의 `area`는 `(8, 8, 134, 39)`이고, 윈도우 기준 사각형은 `(16, 60, 134, 39)`입니다.
좌표가 바뀌어도 너비와 높이는 같습니다.

| 값 또는 API | 기준과 계산 시점 | 용도 |
| --- | --- | --- |
| `area` | `layout()`이 받은 부모 기준 `ExRect(x, y, w, h)` | 컨테이너 안에서 자식 배치 |
| `getRect()`, `getBox()` | 자신과 부모들의 현재 `area` 위치를 윈도우 직전까지 더한 값 | 다음 컬링 전에 자식의 윈도우 기준 위치 확인 |
| `origin` | 컬링 시 부모의 원점에 자신의 `area.x, area.y`를 더한 값 | 윈도우 캔버스의 그리기 원점 |
| `calcRect()` | 계산해 둔 `origin`과 현재 `area.w, area.h` | 그리기, 윈도우 기준 포인터와 비교 |
| `extent` | 윈도우 기준 사각형과 부모 `extent`의 교집합 | 부모 바깥을 잘라 낸 범위 |
| `visualRgn` | `extent`에서 앞쪽 불투명 영역을 뺀 결과 | 실제로 그릴 수 있는 영역 |
| `setSelect(ExBox)` | 비어 있지 않은 `extent`에 적용할 네 방향의 여백 | 표시 크기와 다른 입력 영역 설정 |

[좌표 계산](../../../libex2/extk/exwidget.cpp) · [부모 영역과 교차](../../../libex2/extk/exwidget.cpp) · [불투명 영역 제외](../../../libex2/extk/exwidget.cpp) · [입력 범위 판정](../../../libex2/extk/exwidget.h) · [포인터 비교 사례](../../../appdemo2/src/view/wgtpages.cpp)

**배치 콜백 안에서는 새로 받은 `area`를 기준으로 자식 위젯의 위치를 계산해주세요.** `calcRect()`는 저장된 원점을 사용합니다.
부모를 옮긴 직후 다음 컬링이 실행되기 전까지는 이전 원점이 남아 있을 수 있습니다.
그리기 콜백에서 윈도우 기준 위치를 구할 때는 `calcRect()`가 적합합니다.

## 4. 첫 배치와 윈도우 크기 변경 처리하기

![WM_CREATE의 첫 배치와 X11 크기 변경 경로가 자식 layout과 전체 갱신으로 이어집니다.](img/appdemo2-04-04-layout.svg)

처음 윈도우를 열 때와 크기를 바꿀 때 모두 부모가 자식에게 새 사각형을 넘깁니다. 크기를 바꿀 때는 배치 전에 새 크기로 그릴 버퍼부터 준비합니다.

### 첫 WM_CREATE에서 트리 배치

1. `ExWindow::init()`이 [윈도우의 초기 크기](../../../libex2/extk/exwindow.cpp)를 `area`에 저장합니다.
2. [일회성 필터](../../../appdemo2/src/view/wndmain.cpp)가 `WM_CREATE`에서 `self->area.w`와 `self->area.h`를 읽고 `window->layout(ar)`를 호출합니다. 반환값 `Ex_Break | Ex_Remove`는 현재 메시지 처리를 끝내고 이 필터를 제거합니다.
3. [ExWidget::layout()](../../../libex2/extk/exwidget.cpp)이 새 `area`를 저장한 뒤 `Ex_CbLayout` 리스너를 `Ex_LayoutInit` 상태로 호출합니다. 윈도우에서 메뉴로, 메뉴에서 각 행으로 배치 요청이 이어집니다.
4. 컨테이너는 자식 위젯을 모두 배치하면 `cbinfo->subtype = Ex_LayoutDone`으로 표시합니다. 현재 `layout()`은 이 값을 검사하지 않고 리스너를 호출한 뒤 `Ex_Exposed`를 설정합니다. 가시 트리에서는 [setRebuildFlag()](../../../libex2/extk/exwidget.cpp)가 캔버스를 가진 조상에 재계산을 요청합니다.
5. [다음 렌더의 컬링 단계](../../../libex2/extk/exrender.cpp)에서 이동 전후 영역을 모으고 새 원점과 가시 영역을 계산합니다.

[메인 윈도우](../../../appdemo2/src/view/wndmain.cpp)는 `ExStackLayout`을 사용해 숨겨진 페이지까지 같은 사각형으로 배치합니다.
따라서 페이지를 전환할 때 새 윈도우를 만들거나 본문 크기를 다시 계산할 필요가 없습니다.

```cpp
ExRect content((gap + nav_w) + gap, body_y,
               ((area.w - nav_w) - (gap * 3)), body_h);
ExStackLayout stack;
for (auto* page : pages) {
    stack.addWidget(page);
}
stack.apply(content);
```

### 실행 환경별 크기 변경

| 환경 | 크기를 결정하는 입력 | 배치와 버퍼 처리 |
| --- | --- | --- |
| Linux X11 | [X11 통지 처리기](appdemo2-10.md#6-윈도우-크기-변경과-화면-노출-처리하기)가 `WM_SIZE`에 새 너비와 높이를 담아 보냅니다. | 새 캔버스와 X11 출력 이미지를 모두 확보한 뒤 교체합니다. |
| Windows | `WM_SIZE`에서 클라이언트 영역의 크기를 받습니다. | [크기 변경 필터](../../../appdemo2/src/lcdout.cpp)가 캔버스를 교체합니다. 최소화 중에는 기존 캔버스를 유지합니다. |
| Linux fb0 | 시작 시 `/dev/fb0`에서 물리 해상도를 읽습니다. | 회전이 90도나 270도이면 너비와 높이를 맞바꾼 논리 크기로 윈도우와 캔버스를 만듭니다. |

예를 들어 윈도우 안쪽 크기를 800×480에서 960×600으로 바꾸면 본문 왼쪽 위는 `(166, 52)`에 그대로 있습니다.
[1절의 배치식](#1-화면에서-부모와-자식-찾기)에 따라 본문 너비는 626에서 786픽셀로, 높이는 390에서 510픽셀로 늘어납니다.
상태 바의 위쪽도 y=450에서 y=570으로 내려갑니다.

X11과 Windows에서는 [LcdOut::onSize()](../../../appdemo2/src/lcdout.cpp)가 `WM_SIZE`를 처리한 뒤 `Ex_Break`를 반환합니다. 따라서 코어의 기본 크기 처리기는 같은 메시지를 다시 처리하지 않습니다.
[resizeCanvas()](../../../appdemo2/src/lcdout.cpp)는 윈도우와 캔버스가 모두 요청한 크기와 같으면 기존 버퍼와 배치를 유지합니다. 새 버퍼를 준비하지 못해도 기존 캔버스를 유지합니다.
교체에 성공하면 화면 크기와 입력 좌표의 상한을 갱신합니다. 이어서 `window->layout()`으로 위젯을 다시 배치하고 윈도우 전체를 갱신 영역으로 지정합니다.
팝업은 윈도우 전체를 덮는 오버레이 안에서 패널 크기와 드래그 위치를 제한합니다.

[X11 버퍼 교체](../../../appdemo2/src/lcdout.cpp) · [fb0 초기 크기](../../../appdemo2/src/watch.cpp) · [회전 변환](../../../libex2/extk/exscreen.cpp) · [팝업 위치 제한](../../../appdemo2/src/view/popupdrag.cpp)

## 5. 메뉴와 페이지의 표시 상태 바꾸기

[WgtMenu::entries[]](../../../appdemo2/src/view/wgtmenu.cpp)는 행마다 깊이, 동작, 인자, 레이블을 지정합니다.
[초기화 루프](../../../appdemo2/src/view/wgtmenu.cpp)가 배열 인덱스로 이름과 `id`를 정하고, [활성화 콜백](../../../appdemo2/src/view/wgtmenu.cpp)이 같은 인덱스로 동작을 찾습니다.

| 행 | 동작 | 실행 결과 |
| --- | --- | --- |
| `menu_0` ~ `menu_2` | `NavPage` | `WM_COMMAND`의 `CMD_PAGE_SHOW`와 페이지 번호 0~2를 전달합니다. |
| `menu_3` | `NavGroup` | 데모 그룹을 펼치거나 접습니다. |
| `menu_4` | `NavPopup`, 깊이 1 | 펼쳤을 때만 보입니다. `WM_APP_SHOW`로 리스트뷰 데모를 엽니다. |
| `menu_5` ~ `menu_7` | `NavPopup`, 깊이 0 | 사용자 리스트뷰, 설정, 종료 확인을 각각 엽니다. |

그룹을 펼치면 [applyExpand()](../../../appdemo2/src/view/wgtmenu.cpp)가 하위 행의 가시성을 바꾸고 메뉴를 다시 배치합니다.
[메뉴 배치 루프](../../../appdemo2/src/view/wgtmenu.cpp)는 보이는 행만 세고 간격과 하위 행 높이를 먼저 확보합니다.
800×480에서는 기존 행의 높이 39가 유지되므로 `menu_5`의 y가 하위 행 높이 34와 간격 4만큼 내려갑니다.

[showPage()](../../../appdemo2/src/view/wndmain.cpp)는 0~2 범위의 페이지 한 개만 표시하고 [메뉴의 선택 표시](../../../appdemo2/src/view/wgtmenu.cpp)와 상태 문구를 갱신합니다.
기존 포커스를 계속 사용할 수 있으면 유지합니다.
`Ex_Set`으로 표시된 현재 페이지와 키보드 포커스는 서로 다를 수 있습니다.
[로봇 페이지](../../../appdemo2/src/view/wgtpages.cpp)는 화면에 보이고 사용자가 일시 정지하지 않았을 때만 메인 스레드에 위상 계산을 요청합니다.

## 6. 실습으로 배치 결과 검산하기

Linux x86-64에서 X11 화면에 연결한 터미널을 열고 `extk-1.2/appdemo2/`에서 실행해주세요.
[빌드 안내](../../../appdemo2/README.md#빌드)에 필요한 환경이 정리되어 있습니다.
새 실습 디렉터리에서 실행하면 기존 `appdemo2.ini`와 분리된 기본 크기로 시작합니다.

```sh
make CONF_X11=y -j"$(nproc)"
lab=$(mktemp -d ../out/layout.XXXXXX) && (
    cd "$lab" && ../dbg/appdemo2_x11_x64_a.bin <<'EOF'
enum
widget menu/menu_3
enum
widget menu/menu_1
enum
quit
EOF
)
```

1. 첫 번째 출력에서 `menu`의 `8,52-150x390`과 `menu_0`의 `8,8-134x39`를 찾아주세요. 점으로 표시한 들여쓰기가 부모와 자식의 깊이를 보여 줍니다.
2. 두 번째 출력에서는 `menu_4`가 `[*]`로 바뀌고 `menu_5`의 부모 기준 y가 180에서 218로 바뀝니다. 전체 위젯 개수는 그대로입니다.
3. 세 번째 출력에서는 `PageWidgets`가 숨겨지고 `PageAnim`이 표시됩니다. 두 페이지 모두 `166,52-626x390`으로 배치되어 있습니다.

**출력 해석에 주의해주세요.** [enum 출력 함수](../../../appdemo2/src/appdemo2.cpp)는 각 위젯 자신의 `isFlagVisible()`만 표시합니다.
숨겨진 페이지 안에서도 버튼의 표시 플래그는 켜져 있을 수 있습니다.
조상까지 고려한 가시성은 [isVisible()](../../../libex2/extk/exwidget.cpp)로 검사합니다.
윈도우 관리자가 시작 크기를 바꾼 경우에는 실제 루트 크기를 1절의 식에 대입해주세요.

### 윈도우를 닫을 때 확인할 점

페이지를 숨길 때는 다음 표시를 위해 객체를 유지합니다.
앱을 종료할 때는 [윈도우의 destroy()와 객체 해제](../../../appdemo2/src/appdemo2.cpp)가 이어집니다.
[ExWidget::destroy()](../../../libex2/extk/exwidget.cpp)는 위젯의 수명을 끝내고 트리 연결을 끊은 뒤 `Ex_CbDestroyed`를 전달합니다.
[`WndMain::stopDisplay()`](../../../appdemo2/src/view/wndmain.cpp)는 Main Watch의 잠금을 잡아 실행 중인 콜백이 끝날 때까지 기다리고 표시 타이머와 대기 중인 값을 정리합니다.
[`WndMain::onDestroyed()`](../../../appdemo2/src/view/wndmain.cpp)는 `stopDisplay()`를 호출하고 입력기를 닫은 뒤 포인터 표시와 임시 입력 필터를 정리하고 로봇 재생을 중지합니다. `run_window()`를 벗어나면서 표시 타이머를 이미 해제했다면 `stopDisplay()`는 바로 반환합니다.
새 위젯에 타이머나 윈도우 필터를 등록할 때는 어디에서 해제할지도 정해주세요.

## 마치며

레이아웃 콜백은 자식 위젯을 부모 기준 좌표로 배치합니다. 윈도우 크기가 바뀌어도 각 부모는 직계 자식의 배치만 다시 계산하면 됩니다.
fb0 환경의 보드에서는 시작할 때 화면의 물리 해상도와 회전 방향에 따라 윈도우 크기가 정해집니다. 이때도 같은 배치 코드를 쓸 수 있습니다.
다음 글에서는 위젯이 입력 이벤트와 포커스를 처리하는 방법을 살펴봅니다.
읽어 주셔서 감사합니다.

[이전 · 프로그램 시작과 입력 메시지](appdemo2-03.md) · [목차](appdemo2-02.md#목차) · [다음 · 위젯 이벤트와 포커스](appdemo2-05.md)
