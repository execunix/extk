# [appdemo2-08] 메시지 필터와 모달 팝업

[English](en/appdemo2-08.md)

[전체 목록](README.md) · 게시글 25 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=25) · [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-08.html)

## 개요

위젯 페이지에서 **입력 필터 설치**를 누른 뒤 `+`를 누르면 좌표만 기록되고 카운터는 그대로입니다.
이 상태에서 F4로 리스트뷰 데모를 열면 팝업의 버튼은 정상적으로 동작합니다.
윈도우가 어떤 입력을 먼저 가로채고 언제 필터를 해제하는지 알면 두 결과를 설명할 수 있습니다.

`user` 명령으로 사용자 리스트뷰를 열고 **추가**를 누르면 그 위에 사용자 편집기가 열립니다.
편집기와 사용자 리스트뷰 팝업에는 각각 **저장** 버튼이 있습니다.
편집기에서 저장하면 리스트뷰의 편집본에 새 행이 나타납니다. 사용자 리스트뷰에서 한 번 더 저장하면 설정 파일에 새 프로필을 저장합니다. 저장 결과는 상태 바에서 확인하면 됩니다.
여기서는 메시지 처리부터 중첩 모달의 반환값과 파일 저장까지 순서대로 따라갑니다.

**핵심 요약**

- 한 메시지는 윈도우 필터, 기본 이벤트 처리기, 윈도우 핸들러를 차례로 거치며, 앞 단계가 `Ex_Break`를 반환하면 그 자리에서 처리가 끝납니다.
- 우선순위가 같은 필터 중에서는 나중에 등록한 필터가 먼저 호출됩니다. 임시 입력 필터는 우선순위 3으로 등록해 누름을 가로챕니다.
- 편집기에서 저장하면 리스트뷰의 편집본에만 반영되고, 사용자 리스트뷰에서 한 번 더 저장해야 설정 파일에 기록됩니다.

## 1. 한 메시지가 통과하는 세 단계

![작은 우선순위부터 윈도우 필터를 호출하고 Ex_Break 여부에 따라 기본 이벤트 처리와 윈도우 핸들러로 진행하거나 종료하는 경로](img/appdemo2-08-01-filters.svg)

[`DefWndProc()`에서 호출하는 `dispatchWindowMessage()`](../../../libex2/extk/exwproc.cpp)는 일반 윈도우 메시지를 필터, 기본 이벤트 처리기, 핸들러 순서로 전달합니다.
앞 단계의 반환값에 `Ex_Break` 비트가 있으면 그 메시지의 처리가 거기서 끝납니다.
콜백 실행 중 윈도우가 파괴되면 다음 단계로 넘어가지 않습니다. 핸들러를 호출하기 전에는 윈도우 핸들이 여전히 메시지의 대상과 같은지도 확인합니다.
이어서 도착하는 다른 메시지에는 다시 처음부터 필터를 적용합니다.

| 단계 | 호출 지점 | appdemo2의 예 |
| --- | --- | --- |
| 윈도우 필터 | `window->invokeFilter()` | [키와 이름 명령](../../../appdemo2/src/view/wndmain.cpp)을 현재 입력 대상에 전달하고, [임시 필터](../../../appdemo2/src/view/wgtpages.cpp)가 특정 누름을 가로챕니다. |
| 기본 이벤트 처리 | `procWndEvent()` | [포인터 좌표로 버튼을 찾고](../../../libex2/extk/exwproc.cpp) `Ex_CbButPress` 등의 위젯 콜백을 호출합니다. |
| 윈도우 핸들러 | `window->invokeHandler()` | [WndMain::onHandler()](../../../appdemo2/src/view/wndmain.cpp)가 페이지 전환, 팝업 열기, PNG 캡처, 종료 요청을 실행합니다. |

**어느 콜백 목록에서 값을 반환했는지 먼저 확인해주세요.** 예를 들어 포인터를 누를 때 위젯 리스너와 윈도우 필터가 같은 값을 반환해도 그 값을 처리하는 호출자가 다릅니다.
[누름 처리 코드](../../../libex2/extk/exwproc.cpp)는 위젯 리스너의 반환값을 버리고 누름 대상이 유지되는지를 검사합니다.

### 우선순위가 같은 필터의 호출 순서

[ExWindow::tryAddFilterCopy()](../../../libex2/extk/exwindow.h)의 기본 우선순위는 5입니다.
[ExCallback::ListBase::insert()](../../../libex2/excu/excallback.cpp)는 숫자가 작은 항목을 앞에 넣고, 숫자가 같으면 **나중에 등록한 항목을 먼저** 호출하도록 삽입합니다.
아래 표에는 등록 조건이 다른 항목도 함께 실었습니다.

| 순위 | 필터 | 등록 시점과 처리 결과 |
| --- | --- | --- |
| 0 | [Windows 입력 변환](../../../appdemo2/src/view/wndmain.cpp) | 녹화 전에 Shift 상태를 반영하고 휠 좌표와 이동량을 윈도우 좌표와 행 수로 변환합니다. |
| 0 | [Windows 표시 갱신](../../../appdemo2/src/view/wndmain.cpp) | `WM_APP_FRAME`의 세션 번호를 확인하고 최신 값으로 화면을 갱신합니다. 이 메시지는 `Ex_Break`로 처리를 끝냅니다. |
| 0 | [앱 메시지 로그](../../../appdemo2/src/appdemo2.cpp) | `run_window()`에서 등록합니다. 추적 대상이면 내용을 출력하고 계속 진행합니다. |
| 1 | [X11 윈도우 구성](../../../appdemo2/src/watch.cpp) | X11에서 `WM_CREATE`를 받으면 입력 마스크와 최소 크기 힌트를 설정하고 `Ex_Remove`를 반환합니다. |
| 1 | [입력 녹화](../../../appdemo2/src/inputrecording.cpp) | Linux와 Windows에서 `--record`를 지정한 경우 윈도우를 시작한 뒤 등록합니다. 입력을 기록하고 계속 진행합니다. |
| 2 | [포인터 표시](../../../appdemo2/src/view/cursorfeedback.cpp) | 포인터 위치를 관찰하고 표시 위젯을 갱신합니다. |
| 3 | [위젯 페이지 임시 필터](../../../appdemo2/src/view/wgtpages.cpp) | 사용자가 설치한 동안 페이지 안의 일반 누름과 Esc를 처리합니다. |
| 5 | [최초 배치 필터](../../../appdemo2/src/view/wndmain.cpp) | 첫 `WM_CREATE`에서 윈도우를 배치하고 `Ex_Break \| Ex_Remove`를 반환합니다. |
| 5 | [메인 필터](../../../appdemo2/src/view/wndmain.cpp) | 키, 문자, 리스트뷰 휠 입력, 이름 기반 위젯 명령의 처리 대상을 정합니다. |
| 5 | [크기 변경 필터](../../../appdemo2/src/appdemo2.cpp) | X11과 Windows에서 `WM_SIZE`를 받아 [캔버스 크기](appdemo2-04.md)를 조절합니다. |

우선순위 5의 등록 순서를 소스에서 확인하면 됩니다.
`run_window()`가 크기 필터를 먼저 등록하고, `WndMain::start()`가 메인 필터와 최초 배치 필터를 차례대로 등록합니다.
세 필터가 모두 살아 있을 때 호출 순서는 **최초 배치 → 메인 → 크기 변경**입니다.
최초 배치가 끝나면 뒤의 두 필터만 남습니다.

### 반환값을 고르는 기준

| 반환값 | 이번 메시지 | 다음 메시지 |
| --- | --- | --- |
| `Ex_Continue` | 다음 필터로 진행합니다. | 등록을 유지합니다. |
| `Ex_Break` | 뒤의 필터와 기본 처리, 윈도우 핸들러를 건너뜁니다. | 등록을 유지합니다. |
| `Ex_Remove` | 현재 필터를 제거 대상으로 표시하고 다음 필터로 진행합니다. | 이 필터를 다시 호출하지 않습니다. |
| `Ex_Break \| Ex_Remove` | 현재 메시지 처리를 끝내고 필터도 제거합니다. | 이 필터를 다시 호출하지 않습니다. |

배치 필터에서 두 플래그를 함께 쓰는 이유는 첫 배치를 한 번만 실행하고 같은 `WM_CREATE`를 다른 단계에서 다시 다루지 않도록 하기 위해서입니다.
X11 구성 필터는 뒤의 배치 필터가 같은 메시지를 받아야 하므로 `Ex_Remove`만 반환합니다.

[반환 플래그 정의](../../../libex2/excu/extypes.h) · [제거 표시와 순회 종료](../../../libex2/excu/excallback.cpp) · [Linux에서 윈도우 생성 중 필터 호출](../../../libex2/extk/exwindow.cpp)

## 2. 임시 필터로 누름을 가로채고 해제하기

[setInputFilter(true)](../../../appdemo2/src/view/wgtpages.cpp)는 `getWindow()`로 얻은 윈도우에 `onInputFilter()`를 우선순위 3으로 등록합니다. 이때 받은 `ExCallbackHandle`을 `inputFilter`에 보관합니다.
등록 여부를 먼저 검사하므로 이미 설치한 필터를 중복으로 추가하지 않습니다.

[실제 좌표 검사](../../../appdemo2/src/view/wgtpages.cpp)는 두 사각형을 사용합니다.

```cpp
if ((event->message == WM_LBUTTONDOWN) && calcRect().contain(event->pt) &&
    !filter_button.calcRect().contain(event->pt)) {
    filter_point = event->pt;
    filter_sampled = true;
    (void)filter_demo.damage();
    return Ex_Break;
}
```

첫 번째 사각형은 위젯 페이지 전체이고 두 번째는 필터 해제 버튼입니다.
둘 다 윈도우 기준으로 바꿔 포인터 위치와 비교합니다.
입력 결과를 표시하는 카드만 다시 그리도록 [damage()](appdemo2-06.md)를 호출합니다.

| 필터가 설치된 동안의 입력 | 반환 및 동작 | 이유 |
| --- | --- | --- |
| 페이지 안에서 `+` 누름 | 좌표를 표시하고 `Ex_Break` | 기본 처리기가 버튼 누름을 시작하지 않습니다. |
| 해제 버튼 누름 | `Ex_Continue` | 버튼의 [활성화 콜백](../../../appdemo2/src/view/wgtpages.cpp)이 필터를 끌 수 있습니다. |
| 포인터 놓기 | `Ex_Continue` | 페이지 바깥에서 시작된 누름도 정리할 수 있습니다. |
| Esc | 필터를 해제하고 `Ex_Break` | 이 키로 메인 윈도우까지 종료되는 일을 막습니다. |
| 페이지 바깥의 메뉴 누름 | `Ex_Continue` | 메뉴에서 페이지를 바꾸거나 팝업을 열 수 있습니다. |

`inputFilter.unbind()`는 등록할 때 받은 핸들로 그 필터 한 건을 해제합니다.
Esc를 처리하는 도중 해제하면 [필터 목록](../../../libex2/excu/excallback.cpp)은 삭제 표시를 남겨 중첩 호출에서 그 필터를 건너뜁니다.
가장 바깥쪽 순회가 끝나면 슬롯을 풀에 돌려줍니다.
같은 슬롯을 다시 사용해도 이전 핸들로 새 필터를 해제할 수 없습니다.

[다른 페이지로 전환](../../../appdemo2/src/view/wndmain.cpp), [팝업 열기](../../../appdemo2/src/view/wndmain.cpp), [윈도우 파괴](../../../appdemo2/src/view/wndmain.cpp)도 [stopInputFilter()](../../../appdemo2/src/view/wgtpages.cpp)를 호출합니다.
같은 페이지를 다시 선택할 때는 페이지 번호가 바뀌지 않으므로 필터가 유지됩니다.

### 실습 1. 누름을 소비하는 범위 확인하기

Linux x86-64의 X11 터미널에서 `extk-1.2/appdemo2/`로 이동해 실행해주세요.

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

1. **입력 필터 설치**(Install input filter)를 누르고 `+`를 한 번 눌러주세요. 포인터 표시와 좌표가 보이고 카운터는 40으로 유지됩니다.
2. Esc를 한 번 눌러주세요. 필터가 해제되고 윈도우는 유지됩니다. `+`를 누르면 41로 바뀝니다.
3. 필터를 다시 설치한 뒤 F4로 리스트뷰 데모를 열어주세요. 팝업이 열리면 임시 필터가 해제됩니다. Esc로 팝업을 닫고 `+`를 누르면 값이 42가 됩니다.

## 3. 팝업이 열리는 경로 비교하기

같은 팝업도 어떤 입력으로 열었는지에 따라 호출 순서가 다릅니다.
디버거로 추적할 때는 [WndMain::openPopup()](../../../appdemo2/src/view/wndmain.cpp)에 중단점을 두고 호출 스택을 비교하면 됩니다.

| 출발점 | 거치는 경로 |
| --- | --- |
| 설정 메뉴 클릭 또는 키보드로 활성화 | [메뉴 리스너](../../../appdemo2/src/view/wgtmenu.cpp) → `SendWidgetAction()` → `ExPostMessage()` → 큐에서 전달 → 윈도우 핸들러 |
| `widget menu/menu_6` | `WM_APP_WIDGET_COMMAND` → 메인 필터 → 메뉴 리스너 → [SendWidgetAction()](../../../appdemo2/src/widgetcommand.cpp)이 후속 `WM_APP_SHOW`로 윈도우 핸들러 직접 호출 |
| `settings` 명령 | [명령 콜백](../../../appdemo2/src/appdemo2.cpp) → `WM_APP_SHOW, POPUP_SETTINGS` → 큐에서 전달 → 윈도우 핸들러 |
| F4 | [메인 필터](../../../appdemo2/src/view/wndmain.cpp)에서 `openPopup(POPUP_LIST)` 직접 호출 → 리스트뷰 데모 |
| `list` 명령 | [명령 콜백](../../../appdemo2/src/appdemo2.cpp) → `WM_APP_SHOW, POPUP_LIST` → 큐에서 전달 → 윈도우 핸들러 → [리스트뷰 데모](../../../appdemo2/src/view/wndmain.cpp) |
| `user` 명령 | [명령 콜백](../../../appdemo2/src/appdemo2.cpp) → `WM_APP_SHOW, POPUP_USER_EDIT` → 큐에서 전달 → 윈도우 핸들러 → [사용자 리스트뷰](../../../appdemo2/src/view/wndmain.cpp) |

이름 명령도 처음의 `WM_APP_WIDGET_COMMAND`는 큐를 거칩니다.
후속 동작을 즉시 전달하므로 다음 줄의 `widget`이나 `capture`가 처리될 때는 이미 설정 모달이 열려 있습니다.
명령 처리 순서는 [09편](appdemo2-09.md)에서 확인하면 됩니다.

### askModal()이 하는 일

[메시지 팝업](../../../appdemo2/src/view/wgtpopup.cpp)은 위치와 표시할 문구를 정한 뒤 [ExDialog::exec(gWatchGui, &btn_ok)](../../../libex2/exux/exdialog.cpp)를 호출합니다.

1. [PopupDrag::reset()](../../../appdemo2/src/view/popupdrag.h)으로 드래그 오프셋을 0으로 되돌립니다.
2. `gWatchGui.beginModal()`로 지역 제어 객체를 등록합니다. `ExDialog::begin()`에서 윈도우와 팝업의 상태를 확인하고 이전 포커스를 기억합니다.
3. `exResetPointer()`로 이전 누름, 진입, 캡처와 버튼 반복을 정리한 뒤 오버레이를 맨 앞으로 가져와 표시합니다.
4. [메시지 큐의 filter()](../../../libex2/extk/exmessage.cpp)로 윈도우에 남은 마우스 메시지를 걸러 냅니다. 팝업을 열었던 입력이 새 버튼에 전달되는 일을 줄입니다.
5. 초기 포커스를 지정합니다. `exec()`는 `gWatchGui.runModal()`으로 응답을 기다립니다. 확인·취소 콜백에서 `accept()` 또는 `reject()`를 호출하면 대기가 끝납니다.
6. 팝업을 숨기고 이전 포커스가 유효하면 복원합니다. 중첩 팝업에서 돌아올 때는 바깥 모달의 포커스 범위도 검사합니다.

오버레이는 윈도우 전체와 같은 크기의 선택 가능 위젯입니다.
[메시지 팝업](../../../appdemo2/src/view/wgtpopup.cpp)이 호출하는 [`ExDialog::initDialog()`](../../../libex2/exux/exdialog.cpp)가 `Ex_Selectable`을 지정하므로 패널 바깥의 어두운 부분도 포인터 입력을 받습니다.
제목을 끌 때는 [05편의 포인터 캡처](appdemo2-05.md)를 사용합니다.

## 4. 사용자 리스트뷰 위에 편집기 열기

![같은 GUI 스레드에서 메인 루프, 사용자 리스트뷰 팝업, 편집기의 모달 제어 객체가 차례로 쌓입니다. 편집기와 팝업이 차례로 닫히면서 이전 포커스가 복원됩니다.](img/appdemo2-08-02-modal.svg)

`gWatchGui.runModal()`을 호출한 함수가 응답을 기다리는 동안에도 [`gWatchGui`의 모달 루프](../../../libex2/extk/exmodal.cpp)는 메시지, 타이머, 그리기, I/O를 계속 처리합니다.
사용자 리스트뷰를 열어 둔 상태에서 제목 바의 시계가 움직이고 명령을 받아 화면을 캡처할 수 있는 이유입니다.

[openPopup()](../../../appdemo2/src/view/wndmain.cpp)은 이미 모달이 보이면 새 `WM_APP_SHOW` 요청을 소비합니다.
사용자 리스트뷰에서 **추가**나 **편집**을 누르면 [editProfile()](../../../appdemo2/src/view/wgtuserlistpopup.cpp)이 편집기의 `askModal()`을 직접 호출합니다.
이때 사용자 리스트뷰 팝업의 `askModal()` 안에서 편집기의 `askModal()`이 실행됩니다.

[위젯 트리](appdemo2-04.md)에서 사용자 리스트뷰 팝업과 편집기는 [`WndMain`을 부모로 둔](../../../appdemo2/src/view/wndmain.cpp) 형제 위젯입니다.
행을 표시하는 [`WgtList`](../../../appdemo2/src/view/wgtuserlistpopup.cpp)는 팝업 안의 프레임에 속합니다.
[ExDialog](../../../libex2/exux/exdialog.cpp)가 `toFront()`로 편집기를 사용자 리스트뷰 팝업 앞으로 옮깁니다.

| 시점 | 가장 안쪽에서 응답을 기다리는 대상 | 포커스 및 입력 처리 |
| --- | --- | --- |
| 사용자 리스트뷰 열기 | `WgtUserListPopup` | 항목이 있으면 리스트뷰 프레임에, 비어 있으면 추가 버튼에 포커스를 줍니다. |
| 추가 또는 편집 | `WgtUserEdit` | 편집기가 이름 입력란에 포커스를 줍니다. 사용자 리스트뷰 팝업은 뒤에 남아 있습니다. |
| 편집기 취소 | `WgtUserListPopup` | 편집하던 프로필을 변경하지 않고 유효한 이전 포커스를 복원합니다. |
| 편집기 저장 | `WgtUserListPopup` | 프로필을 편집본에 반영하고 추가하거나 편집한 행을 선택합니다. |
| 사용자 리스트뷰 닫기 | 메인 윈도우 | 메인 윈도우에서 이전에 사용하던 포커스를 검사해 복원합니다. |

[endModal()](../../../libex2/extk/exmodal.cpp)은 핸들로 대기 중인 호출을 찾아 첫 응답을 기록합니다. `runModal()`이 반환될 때 각 호출이 자신의 제어 객체를 분리합니다.
같은 `ExWindow`에서는 `ExDialog`가 맨 위 대화상자의 입력만 받으므로 편집기를 먼저 닫아야 사용자 리스트뷰 팝업을 닫을 수 있습니다.

### 열린 모달이 입력을 받는 조건

[메인 필터](../../../appdemo2/src/view/wndmain.cpp)는 `ExDialog::active()`로 현재 모달을 찾습니다. 편집기를 열면 이름 명령과 키 입력은 이 팝업 안에서 처리합니다.
영문 키는 [onChar()](../../../appdemo2/src/view/wgtuseredit.cpp)에서 선택한 자판에 맞게 처리합니다. 운영체제에서 확정한 한글은 [공용 입력기](../../../libex2/exux/extextinput.h)를 거쳐 이름 입력란이 포커스를 가진 동안에만 반영합니다.
휠 입력도 현재 모달에만 전달되므로 편집기 뒤의 사용자 리스트뷰는 움직이지 않습니다.

모달마다 반환값의 의미도 다릅니다. 호출하는 쪽에서는 `askModal()`의 반환 자료형과 취소 조건을 함께 확인해주세요.

| 모달 | 반환값 | 놓치기 쉬운 조건 |
| --- | --- | --- |
| [메시지](../../../appdemo2/src/view/wgtpopup.cpp) | 확인 시 `true` | 확인 버튼만 있는 메시지는 Esc도 확인으로 처리합니다. |
| [리스트뷰 데모](../../../appdemo2/src/view/wgtlistpopup.cpp) | 선택한 인덱스 또는 `-1` | 선택한 항목이 없으면 확인해도 `-1`입니다. |
| [설정](../../../appdemo2/src/view/wgtsettings.cpp) | 저장 시 `true` | [메인 윈도우](../../../appdemo2/src/view/wndmain.cpp)가 파일 저장 성공 후 색상과 문구를 갱신합니다. |
| [사용자 편집기](../../../appdemo2/src/view/wgtuseredit.cpp) | 저장 시 `true` | 전달받은 프로필 한 건만 갱신합니다. |
| [사용자 리스트뷰 팝업](../../../appdemo2/src/view/wgtuserlistpopup.cpp) | 저장 시 `true` | 편집본을 호출자에게 돌려준 뒤 메인 윈도우가 파일 저장을 시도합니다. |

## 5. 두벌식으로 사용자 이름 입력하기

![사용자 리스트뷰 위에 열린 편집기에서 두벌식 자판으로 ‘한글’을 입력했습니다. 이름, 역할, 입력 모드와 저장·취소 버튼이 보입니다.](img/appdemo2-08-03-user-edit.png)

편집기는 영문 모드로 시작합니다.
두벌식을 선택하고 화면 자판에서 ㅎ, ㅏ, ㄴ, ㄱ, ㅡ, ㄹ을 차례로 누르면 그림처럼 ‘한글’이 표시됩니다.
X11과 Windows에서 영문 키를 사용할 때는 `gksrmf` 순서입니다.
[키 변환 표](../../../libex2/exux/exhangulinput.cpp)와 [문자 입력 함수](../../../appdemo2/src/view/wgtuseredit.cpp)에서 변환 과정을 확인할 수 있습니다.

| 조작 | 편집기 동작 |
| --- | --- |
| F6 | 영문 → 두벌식 → 천지인 순서로 모드를 바꾸고 이름 입력란에 포커스를 줍니다. |
| Tab / Shift+Tab | 필드와 기능 버튼을 순회합니다. 저장할 수 없는 상태에서는 저장 버튼을 건너뜁니다. |
| Backspace | 조합 중인 자모를 먼저 되돌리고, 남은 조합이 없으면 커서 앞의 문자를 지웁니다. |
| 역할 버튼 | 편집 중인 역할을 Operator와 Observer 사이에서 전환합니다. |
| 저장 | 내장 자판의 남은 조합을 확정하고 이름의 양끝 공백을 제거해 UTF-8로 저장합니다. |

[프로필 정의](../../../appdemo2/src/env.h)에 따라 사용자는 최대 100명까지 등록할 수 있습니다. 표시 이름은 유니코드 코드 포인트 32개까지 허용합니다.
[이름 검사](../../../appdemo2/src/view/wgtuseredit.cpp)는 이미 확정된 문자와 조합 중인 미리보기를 합쳐 길이를 확인합니다.
[허용 문자](../../../appdemo2/src/env.cpp)는 출력 가능한 ASCII, 한글 자모·호환 자모와 완성형 한글입니다.
공백만 있는 이름은 저장할 수 없습니다.

[내장 자판](../../../libex2/exux/exhangulinput.h)은 입력한 자모 중 완성된 부분과 조합 중인 부분을 구분합니다.
`gkrry`를 누르면 먼저 ‘학’을 확정하고, 두 번째 ㄱ을 ‘교’의 초성으로 사용해 ‘학교’가 됩니다.
`gkRy`처럼 Shift와 R로 ㄲ을 입력하면 ‘하꾜’가 됩니다. 천지인은 같은 자음 버튼을 750 ms 안에 다시 눌러 자음을 바꿉니다.

운영체제의 한국어 입력기를 사용할 때는 이름 입력란을 영문 모드에 두고 한영 키로 전환해보면 됩니다.
X11은 XIM을, Windows는 IME를 사용합니다. [이름 입력란](../../../appdemo2/src/view/wgtuseredit.cpp)은 조합 중인 글자를 밑줄로 표시합니다.
입력기가 조합 내용을 제공하지 않으면 확정된 문자열만 전달받습니다.
조합을 확정한 뒤 분해형 한글 `한` 끝에서 Backspace를 한 번 눌러보면 됩니다. [ICU로 구한 글자 경계](../../../libex2/exux/extextlayout.cpp)에 따라 세 자모가 함께 지워집니다.
반면 프로필 길이를 검사할 때는 원문의 코드 포인트 3개로 계산됩니다. [화면에 글자를 배치할 때](appdemo2-07.md#한글의-폭과-위치를-결정하는-설정) 적용하는 정규화는 저장할 이름의 바이트를 바꾸지 않습니다.

## 6. 편집기와 사용자 리스트뷰의 저장 동작 구분하기

![편집기에서 저장하면 프로필 한 건이 편집본에 반영됩니다. 사용자 리스트뷰에서 저장하면 INI 파일 쓰기를 시도합니다. 취소, 동시 편집 충돌, 파일 오류에 따라 메모리에 남는 사용자 데이터가 달라집니다.](img/appdemo2-08-04-save.svg)

사용자 리스트뷰 팝업을 열면 [사용자 데이터를 `draft`에 복사](../../../appdemo2/src/view/wgtuserlistpopup.cpp)합니다.
리스트뷰는 [편집본의 행 수와 각 행의 이름](../../../appdemo2/src/view/wgtuserlistpopup.h)을 읽어 표시합니다. 추가·편집·삭제 뒤에는 [`refreshRows()`](../../../appdemo2/src/view/wgtuserlistpopup.cpp)가 선택한 행과 표시할 범위를 조정합니다.
선택한 사용자의 역할은 [팝업 오른쪽 위의 요약 영역](../../../appdemo2/src/view/wgtuserlistpopup.cpp)에 표시합니다.
[편집기 저장 함수](../../../appdemo2/src/view/wgtuseredit.cpp)는 조합을 확정할 수 있으면 `accept()`를 호출합니다.
[editProfile()](../../../appdemo2/src/view/wgtuserlistpopup.cpp)은 편집기에서 받은 프로필을 `draft`에 추가하거나 선택한 프로필을 교체합니다.
이때 사용자 리스트뷰에서 **취소**를 누르면 지금까지의 변경을 모두 버립니다.

사용자 리스트뷰에서 **저장**을 누르면 [WgtUserListPopup::askModal()](../../../appdemo2/src/view/wgtuserlistpopup.cpp)이 `profiles.swap(draft)`를 호출해 편집본을 호출자에게 전달합니다.
다음은 [WndMain::showUserList()](../../../appdemo2/src/view/wndmain.cpp)가 그 결과를 받아 저장하는 부분입니다.

```cpp
UserProfiles edited = env.users;
if (!userList.askModal(edited, userEdit)) {
    return;
}
env.users.swap(edited);
const EnvSaveResult result = saveEnv(EnvSaveMode::ConfirmUserList);
```

`env.users.swap(edited)`를 실행하면 `env.users`에는 편집본이, `edited`에는 편집 전 사용자 데이터가 들어갑니다.
파일 쓰기에 실패하면 [다시 두 값을 교환](../../../appdemo2/src/view/wndmain.cpp)해 이전 데이터를 복원합니다.

| 상황 | 메모리에 남는 사용자 데이터 | 설정 파일과 다음 동작 |
| --- | --- | --- |
| 편집기에서 취소 | 편집기를 열기 전의 `draft` | 다른 프로필의 편집을 계속할 수 있습니다. |
| 편집기에서 저장하고 사용자 리스트뷰에서 취소 | 팝업을 열기 전의 `env.users` | 이번 편집 내용을 파일에 쓰지 않습니다. |
| 사용자 리스트뷰에서 저장 성공 | 파일에 기록한 사용자 데이터 | 상태 바에 저장한 인원수가 표시됩니다. |
| `UserConflict` | 다른 인스턴스가 저장한 최신 데이터 | 덮어쓰기를 중단합니다. 사용자 리스트뷰를 다시 열고 최신 데이터를 확인한 뒤 편집해주세요. |
| `Error` | `edited`에 보관한 이전 데이터 | 저장 실패가 표시됩니다. 작업 디렉터리의 쓰기 권한과 파일 상태를 확인해주세요. |

[`saveEnv()`](../../../appdemo2/src/env.cpp)는 [07편의 파일 잠금과 병합 절차](appdemo2-07.md#두-인스턴스에서-같은-ini를-수정할-때)에 따라 최신 파일을 다시 읽습니다.
사용자 리스트뷰에서는 `ConfirmUserList`로 저장하므로 프로필을 바꾸지 않았어도 [최신 사용자 데이터를 `env.users`에 반영](../../../appdemo2/src/env.cpp)하고 파일을 씁니다.
이 경로는 예전 단일 사용자 설정을 현재의 `users.count`, `users.0.name`, `users.0.role` 형식으로 다시 기록할 때도 사용합니다.

### 같은 프로필을 두 앱에서 편집했을 때

새 작업 디렉터리 하나를 준비하고 그 안에서 앱 A와 B를 실행해주세요.
두 앱에서 각각 **Edit users**를 열고 `Demo User`를 선택한 뒤 **Edit**을 눌러주세요.
처음에는 두 앱 모두 역할이 운영자(`Operator`)입니다.

| 순서 | 조작 | 결과 |
| --- | --- | --- |
| 1 | A에서 이름 끝에 `a`를 붙이고 편집기에서 저장합니다. | A의 편집본은 `Demo Usera`, 운영자입니다. |
| 2 | B에서 역할만 관찰자(`Observer`)로 바꾸고 편집기에서 저장합니다. | B의 편집본은 `Demo User`, 관찰자입니다. |
| 3 | A의 사용자 리스트뷰에서 저장합니다. | 파일에 `Demo Usera`와 운영자가 기록됩니다. |
| 4 | B의 사용자 리스트뷰에서 저장합니다. | `UserConflict`가 발생해 A가 저장한 프로필이 유지됩니다. |

Linux의 Xvfb에서 앱 명령으로 두 편집본을 저장해보니 B의 상태 바에 `Users changed elsewhere. Reopen to edit.`가 표시됐습니다.
사용자 리스트뷰를 다시 열었을 때 이름은 **Demo Usera**, 오른쪽 위의 역할과 인원수는 **Operator 1 / 100**이었습니다.
B에서 역할 변경을 계속하려면 이 최신 프로필을 편집해 관찰자로 바꾼 뒤 편집기와 사용자 리스트뷰에서 차례로 저장해주세요.

[프로필 비교 함수](../../../appdemo2/src/env.cpp)는 이름, 역할과 행 순서를 포함한 **사용자 목록 전체**를 비교합니다.
이 앱에서 목록을 수정한 경우에만 충돌을 검사합니다. 파일의 최신 목록이 편집 전 목록(`saved_local.users`)과도 다르고 현재 편집본(`current.users`)과도 다르면 `UserConflict`를 반환합니다.
서로 다른 프로필을 수정해도 충돌할 수 있습니다. 두 앱의 편집 결과가 같으면 충돌하지 않습니다.
충돌이 발생하면 [저장 함수](../../../appdemo2/src/env.cpp)가 최신 목록을 `env.users`와 `saved_local.users`에 반영합니다. 리스트뷰를 다시 열면 이 목록부터 편집합니다.

### 실습 2. 한 글자를 입력하고 저장 결과 확인하기

Linux X11에서 `extk-1.2/appdemo2/`를 기준으로 실행해주세요.
실습 1에서 빌드한 실행 파일을 사용합니다.
매번 새 작업 디렉터리를 만들기 때문에 평소 사용하는 `appdemo2.ini`는 그대로 유지됩니다.

```sh
lab=$(mktemp -d ../out/modal.XXXXXX) && (
    cd "$lab" && ../dbg/appdemo2_x11_x64_a.bin <<'EOF'
user
widget user_profiles_add
widget user_mode_dubeolsik
widget user_key_g
widget user_key_k
widget user_key_s
widget user_save
widget user_profiles_save
quit
EOF
)
grep '^users[.]' "$lab/appdemo2.ini"
```

1. `user`로 사용자 리스트뷰를 열고 `user_profiles_add`로 새 프로필을 위한 편집기를 엽니다.
2. 두벌식에서 `g`, `k`, `s`에 해당하는 세 버튼으로 ㅎ, ㅏ, ㄴ을 입력합니다. `user_save`를 실행하면 이름이 ‘한’인 프로필이 편집본에 추가됩니다.
3. `user_profiles_save`로 사용자 데이터를 파일에 저장합니다. 새 디렉터리에서는 기본 프로필 한 건과 새 프로필 한 건이 있어 다음 내용이 출력됩니다.

```ini
users.count=2
users.0.name=Demo User
users.0.role=operator
users.1.name=한
users.1.role=operator
```

**취소 동작도 비교하면 됩니다.** 새 실습 디렉터리에서 `user_profiles_save`를 `user_profiles_cancel`로 바꾸고 실행해주세요.
변경한 사용자가 파일에 기록되지 않습니다.
다른 설정 변경도 없다면 INI 파일 자체가 생기지 않아 마지막 `grep`이 파일을 찾을 수 없다고 표시할 수 있습니다.

## 마치며

임시 필터는 버튼 누름을 가로채 카운터가 바뀌지 않도록 합니다. 모달 대화상자는 사용자가 응답할 때까지 입력과 화면 갱신을 계속 처리합니다.
모달 대화상자를 중첩해 열어도 호출한 쪽에서 `askModal()`의 반환값에 따라 저장과 취소를 구분해 처리할 수 있습니다.
다음 글에서는 명령과 입력 녹화로 이런 조작을 자동화하는 방법을 살펴봅니다.
읽어 주셔서 감사합니다.

[이전 · 리소스와 타이머](appdemo2-07.md) · [목차](appdemo2-02.md#목차) · [다음 · 명령과 입력 자동화](appdemo2-09.md)
