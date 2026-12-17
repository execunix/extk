# 메시지 필터와 모달 팝업

위젯 페이지에서 **입력 필터 설치**를 누른 뒤 `+`를 누르면 좌표만 기록되고 카운터는 그대로입니다.
이 상태에서 F4로 리스트뷰 데모를 열면 팝업의 버튼은 정상적으로 동작합니다.
창이 어떤 입력을 먼저 가로채고 언제 필터를 해제하는지 알면 두 결과를 설명할 수 있습니다.

`user` 명령으로 사용자 리스트뷰를 열고 **추가**를 누르면 그 위에 사용자 편집기가 열립니다.
편집기와 사용자 리스트뷰 팝업에는 각각 **저장** 버튼이 있습니다.
편집기에서 저장하면 리스트뷰에 새 행이 나타납니다. 사용자 리스트뷰에서 한 번 더 저장하면 설정 파일에 새 프로필이 기록됩니다.
여기서는 메시지 처리부터 중첩 모달의 반환값과 파일 저장까지 순서대로 따라갑니다.

## 1. 한 메시지가 통과하는 세 단계

![작은 우선순위부터 창 필터를 호출하고 Ex_Break 여부에 따라 기본 이벤트 처리와 창 핸들러로 진행하거나 종료하는 경로](img/06-01-filters.svg)

[DefWndProc()](../../libex2/exwproc.cpp#L444)는 일반 창 메시지를 필터, 기본 이벤트 처리기, 핸들러 순서로 전달합니다.
앞 단계의 반환값에 `Ex_Break` 비트가 있으면 해당 메시지의 처리가 거기서 끝납니다.
이어서 도착하는 다른 메시지에는 다시 처음부터 필터를 적용합니다.

| 단계 | 호출 지점 | appdemo2의 예 |
| --- | --- | --- |
| 창 필터 | `window->invokeFilter()` | [키와 이름 명령](../src/view/wndmain.cpp#L299)을 현재 입력 대상에 전달하고, [임시 필터](../src/view/wgtpages.cpp#L255)가 특정 누름을 가로챕니다. |
| 기본 이벤트 처리 | `ProcWndEvent()` | [포인터 좌표로 버튼을 찾고](../../libex2/exwproc.cpp#L161) `Ex_CbButPress` 등의 위젯 콜백을 호출합니다. |
| 창 핸들러 | `window->invokeHandler()` | [WndMain::onHandler()](../src/view/wndmain.cpp#L419)가 페이지 전환, 팝업 열기, PNG 캡처, 종료 요청을 실행합니다. |

**어느 콜백 목록에서 반환했는지 확인하세요.** 예를 들어 포인터를 누를 때 위젯 리스너가 반환한 값과 창 필터가 반환한 값은 서로 다른 호출자가 받습니다.
[누름 처리 코드](../../libex2/exwproc.cpp#L197)는 위젯 리스너의 반환값을 버리고 누름 대상이 유지되는지를 검사합니다.

### 우선순위가 같은 필터의 호출 순서

[ExWindow::addFilter()](../../libex2/exwindow.h#L121)의 기본 우선순위는 5입니다.
[CallbackList::push()](../../libex2/excallback.cpp#L290)는 숫자가 작은 항목을 앞에 넣고, 숫자가 같으면 **나중에 등록한 항목을 먼저** 호출하도록 삽입합니다.
아래 표에는 등록 조건이 다른 항목도 함께 실었습니다.

| 순위 | 필터 | 등록 시점과 처리 결과 |
| --- | --- | --- |
| 0 | [앱 메시지 로그](../src/appdemo2.cpp#L466) | `run_window()`에서 등록합니다. 추적 대상이면 내용을 출력하고 계속 진행합니다. |
| 1 | [X11 창 구성](../src/watch.cpp#L353) | X11에서 `WM_CREATE`를 받으면 입력 마스크와 최소 크기 힌트를 설정하고 `Ex_Remove`를 반환합니다. |
| 1 | [입력 녹화](../src/inputrecording.cpp#L119) | Linux에서 `--record`를 지정한 경우 창을 시작한 뒤 등록합니다. 입력을 기록하고 계속 진행합니다. |
| 2 | [포인터 표시](../src/view/cursorfeedback.cpp#L24) | 포인터 위치를 관찰하고 표시 위젯을 갱신합니다. |
| 3 | [위젯 페이지 임시 필터](../src/view/wgtpages.cpp#L286) | 사용자가 설치한 동안 페이지 안의 일반 누름과 Esc를 처리합니다. |
| 4 | [Windows 리스트뷰 휠 입력](../src/view/wndmain.cpp#L266) | 화면 좌표를 창 내부 좌표로 변환합니다. 열린 리스트뷰 팝업이 휠 입력을 처리하면 `Ex_Break`를 반환합니다. |
| 5 | [최초 배치 필터](../src/view/wndmain.cpp#L683) | 첫 `WM_CREATE`에서 창을 배치하고 `Ex_Break \| Ex_Remove`를 반환합니다. |
| 5 | [메인 필터](../src/view/wndmain.cpp#L641) | 키, 문자, 리스트뷰 휠 입력, 이름 기반 위젯 명령의 처리 대상을 정합니다. |
| 5 | [크기 변경 필터](../src/appdemo2.cpp#L470) | X11과 Windows에서 `WM_SIZE`를 받아 [캔버스 크기](02-widget-tree-layout.md)를 조절합니다. |

우선순위 5의 등록 순서를 소스에서 확인해 보세요.
`run_window()`가 크기 필터를 먼저 등록하고, `WndMain::start()`가 메인 필터와 최초 배치 필터를 차례대로 등록합니다.
세 필터가 모두 살아 있을 때 호출 순서는 **최초 배치 → 메인 → 크기 변경**입니다.
최초 배치가 끝나면 뒤의 두 필터만 남습니다.

### 반환값을 고르는 기준

| 반환값 | 이번 메시지 | 다음 메시지 |
| --- | --- | --- |
| `Ex_Continue` | 다음 필터로 진행합니다. | 등록을 유지합니다. |
| `Ex_Break` | 뒤의 필터와 기본 처리, 창 핸들러를 건너뜁니다. | 등록을 유지합니다. |
| `Ex_Remove` | 현재 필터를 제거 대상으로 표시하고 다음 필터로 진행합니다. | 이 필터를 다시 호출하지 않습니다. |
| `Ex_Break \| Ex_Remove` | 현재 메시지 처리를 끝내고 필터도 제거합니다. | 이 필터를 다시 호출하지 않습니다. |

배치 필터에서 두 플래그를 함께 쓰는 이유는 첫 배치를 한 번만 수행하고 같은 `WM_CREATE`를 다른 단계에서 다시 다루지 않도록 하기 위해서입니다.
X11 구성 필터는 뒤의 배치 필터가 같은 메시지를 받아야 하므로 `Ex_Remove`만 반환합니다.

[반환 플래그 정의](../../libex2/extypes.h#L59) · [제거 표시와 순회 종료](../../libex2/excallback.cpp#L340) · [Linux 창 생성 중 필터 호출](../../libex2/exwindow.cpp#L196)

## 2. 임시 필터로 누름을 가로채고 해제하기

[setInputFilter(true)](../src/view/wgtpages.cpp#L286)는 `getWindow()`로 얻은 창을 `filter_window`에 보관하고 우선순위 3으로 `onInputFilter()`를 등록합니다.
등록 여부를 먼저 검사하므로 이미 설치한 필터를 중복으로 추가하지 않습니다.

[실제 좌표 검사](../src/view/wgtpages.cpp#L268)는 두 사각형을 사용합니다.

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
둘 다 창 기준으로 바꿔 포인터 위치와 비교합니다.
입력 결과를 표시하는 카드만 다시 그리도록 [damage()](04-rendering-damage.md)를 호출합니다.

| 필터가 설치된 동안의 입력 | 반환 및 동작 | 이유 |
| --- | --- | --- |
| 페이지 안에서 `+` 누름 | 좌표를 표시하고 `Ex_Break` | 기본 처리기가 버튼 누름을 시작하지 않습니다. |
| 해제 버튼 누름 | `Ex_Continue` | 버튼의 [활성화 콜백](../src/view/wgtpages.cpp#L236)이 필터를 끌 수 있습니다. |
| 포인터 놓기 | `Ex_Continue` | 페이지 바깥에서 시작된 누름도 정리할 수 있습니다. |
| Esc | 필터를 해제하고 `Ex_Break` | 이 키로 메인 창까지 종료되는 일을 막습니다. |
| 페이지 바깥의 메뉴 누름 | `Ex_Continue` | 메뉴에서 페이지를 바꾸거나 팝업을 열 수 있습니다. |

등록과 해제에는 같은 객체와 멤버 함수를 사용합니다.
해제할 때는 [removeFilter()](../../libex2/exwindow.h#L140)에 `ExCallback(this, &WgtPageWidgets::onInputFilter)`를 넘깁니다.
Esc처럼 필터를 호출하는 도중 제거하면 [remove2()](../../libex2/excallback.cpp#L273)가 제거 표시를 남깁니다.
중첩 호출까지 끝나 순회 중인 호출이 없어지면 필터 목록에서 항목을 지웁니다.

[다른 페이지로 전환](../src/view/wndmain.cpp#L511), [팝업 열기](../src/view/wndmain.cpp#L464), [창 파괴](../src/view/wndmain.cpp#L183)도 [stopInputFilter()](../src/view/wgtpages.cpp#L313)를 호출합니다.
같은 페이지를 다시 선택할 때는 페이지 번호가 바뀌지 않으므로 필터가 유지됩니다.

### 실습 1. 누름을 소비하는 범위 확인하기

Linux x86-64의 X11 터미널에서 `appdemo2/`로 이동해 실행하세요.
Windows에서는 [Visual Studio 실행 절차](../README.md#windows-빌드)에 따라 창을 연 뒤 같은 순서로 조작할 수 있습니다.

```sh
make CONF_X11=y -j"$(nproc)"
../out/appdemo2_x11_x64.bin
```

1. **입력 필터 설치**(Install input filter)를 누르고 `+`를 한 번 누르세요. 포인터 표시와 좌표가 보이고 카운터는 40으로 유지됩니다.
2. Esc를 한 번 누르세요. 필터가 해제되고 창은 유지됩니다. `+`를 누르면 41로 바뀝니다.
3. 필터를 다시 설치한 뒤 F4로 리스트뷰 데모를 여세요. Esc로 팝업을 닫고 `+`를 누르면 42가 됩니다. 팝업을 여는 과정에서 이미 임시 필터가 해제되었기 때문입니다.

## 3. 팝업이 열리는 경로 비교하기

같은 팝업도 어떤 입력으로 열었는지에 따라 호출 순서가 다릅니다.
디버거로 추적할 때는 [WndMain::openPopup()](../src/view/wndmain.cpp#L464)에 중단점을 두고 호출 스택을 비교해 보세요.

| 출발점 | 거치는 경로 |
| --- | --- |
| 설정 메뉴 클릭 또는 키보드로 활성화 | [메뉴 리스너](../src/view/wgtmenu.cpp#L131) → `SendWidgetAction()` → `ExEmitMessage(WM_APP_SHOW, ...)` → 큐에서 전달 → 창 핸들러 |
| `widget menu/menu_6` | `WM_APP_WIDGET_COMMAND` → 메인 필터 → 메뉴 리스너 → [SendWidgetAction()](../src/widgetcommand.cpp#L203)이 후속 `WM_APP_SHOW`로 창 핸들러 직접 호출 |
| `settings` 명령 | [명령 콜백](../src/appdemo2.cpp#L360) → `ExEmitMessage(WM_APP_SHOW, POPUP_SETTINGS)` → 큐에서 전달 → 창 핸들러 |
| F4 | [메인 필터](../src/view/wndmain.cpp#L384)에서 `openPopup(POPUP_LIST)` 직접 호출 → 리스트뷰 데모 |
| `list` 명령 | [명령 콜백](../src/appdemo2.cpp#L354) → `ExEmitMessage(WM_APP_SHOW, POPUP_LIST)` → 큐에서 전달 → 창 핸들러 → [리스트뷰 데모](../src/view/wndmain.cpp#L484) |
| `user` 명령 | [명령 콜백](../src/appdemo2.cpp#L357) → `ExEmitMessage(WM_APP_SHOW, POPUP_USER_EDIT)` → 큐에서 전달 → 창 핸들러 → [사용자 리스트뷰](../src/view/wndmain.cpp#L487) |

이름 명령의 경우에도 처음의 `WM_APP_WIDGET_COMMAND`는 큐를 거칩니다.
후속 동작을 즉시 전달하므로 다음 줄의 `widget`이나 `capture`가 처리될 때는 이미 설정 모달이 열려 있습니다.
[명령 자동화의 실행 순서](07-command-automation.md)를 함께 참고하세요.

### askModal()이 하는 일

[메시지 팝업의 askModal()](../src/view/wgtpopup.cpp#L192)을 기준으로 보면 다음 순서입니다.

1. 창이 유효하고 팝업이 닫혀 있는지 검사한 뒤 기존 포커스를 저장합니다.
2. [PopupDrag::reset()](../src/view/popupdrag.cpp#L32)으로 반복 타이머를 멈추고 누름, 진입, 포인터 캡처를 초기화합니다. 드래그 오프셋도 0으로 되돌립니다.
3. `toFront()`로 오버레이를 올리고 `setVisible(true)`와 `layout()`으로 표시합니다. 확인 버튼에 포커스를 준 다음 갱신을 요청합니다.
4. [exMsgList.filter()](../../libex2/exmessage.cpp#L90)가 이미 대기 중인 `WM_MOUSEFIRST`부터 `WM_MOUSELAST`까지의 메시지를 `WM_NULL`로 표시합니다. Windows에서는 같은 범위의 Win32 대기 메시지도 제거합니다. 팝업을 열었던 조작의 잔여 입력이 새 버튼을 누르는 일을 줄입니다.
5. `ExModalCtrl`을 초기화하고 `ExModalBlock(&ctrl)`로 결과를 기다립니다. [확인·취소 콜백](../src/view/wgtpopup.cpp#L87)이 `ExModalUnblock()`에 이 모달과 결과를 전달합니다.
6. 호출이 돌아오면 포인터 상태를 정리하고 팝업을 숨깁니다. [이전 포커스가 유효할 때](../src/view/wgtpopup.cpp#L227) 복원하고, 숨김·비활성·차단·파괴 상태라면 포커스를 비웁니다.

오버레이는 창 전체와 같은 크기의 선택 가능 위젯입니다.
[메시지 팝업 초기화](../src/view/wgtpopup.cpp#L162)에서 `Ex_Selectable`을 지정하므로 패널 바깥의 어두운 부분도 포인터 입력을 받습니다.
제목을 끌 때는 [3장의 포인터 캡처](03-widget-events-focus.md)를 사용합니다.

## 4. 사용자 리스트뷰 위에 편집기 열기

![같은 GUI watch에서 메인 루프, 사용자 리스트뷰 팝업, 편집기의 모달 제어 객체가 차례로 쌓입니다. 편집기와 팝업이 차례로 닫히면서 이전 포커스가 복원됩니다.](img/06-02-modal.svg)

`ExModalBlock()`을 호출한 함수는 응답을 기다리지만 [GUI watch의 모달 루프](../../libex2/exwatch.cpp#L458)는 계속 메시지, 타이머, 그리기, I/O를 처리합니다.
사용자 리스트뷰를 열어 둔 상태에서 제목 바의 시계가 움직이고 명령을 받아 화면을 캡처할 수 있는 이유입니다.

[openPopup()](../src/view/wndmain.cpp#L464)은 이미 모달이 보이면 새 `WM_APP_SHOW` 요청을 소비합니다.
사용자 리스트뷰에서 **추가**나 **편집**을 누르면 [editProfile()](../src/view/wgtuserlistpopup.cpp#L186)이 편집기의 `askModal()`을 직접 호출합니다.
이때 사용자 리스트뷰 팝업의 `askModal()` 안에서 편집기의 `askModal()`이 실행됩니다.

[위젯 트리](02-widget-tree-layout.md)에서 사용자 리스트뷰 팝업과 편집기는 [`WndMain`을 부모로 둔](../src/view/wndmain.cpp#L669) 형제 위젯입니다.
행을 표시하는 [`WgtList`](../src/view/wgtuserlistpopup.cpp#L371)는 팝업 안의 프레임에 속합니다.
편집기는 [toFront()](../src/view/wgtuseredit.cpp#L716)를 호출해 화면에서 사용자 리스트뷰 팝업 앞으로 이동합니다.

| 시점 | 가장 안쪽에서 응답을 기다리는 대상 | 포커스 및 입력 처리 |
| --- | --- | --- |
| 사용자 리스트뷰 열기 | `WgtUserListPopup` | 항목이 있으면 리스트뷰 프레임에, 비어 있으면 추가 버튼에 포커스를 줍니다. |
| 추가 또는 편집 | `WgtUserEdit` | 편집기가 이름 입력란에 포커스를 줍니다. 사용자 리스트뷰 팝업은 뒤에 남아 있습니다. |
| 편집기 취소 | `WgtUserListPopup` | 해당 프로필을 변경하지 않고 유효한 이전 포커스를 복원합니다. |
| 편집기 저장 | `WgtUserListPopup` | 프로필을 편집본에 반영하고 추가하거나 편집한 행을 선택합니다. |
| 사용자 리스트뷰 닫기 | 메인 창 | 메인 창에서 이전에 사용하던 포커스를 검사해 복원합니다. |

[modalUnblock()](../../libex2/exwatch.cpp#L503)은 전달받은 제어 객체가 현재 스택 맨 앞에 있는지 검사하고 결과를 기록한 뒤 그 객체만 꺼냅니다.
따라서 편집기를 먼저 닫아야 사용자 리스트뷰 팝업을 닫을 수 있습니다.

### 열린 모달이 입력을 받는 조건

[메인 필터](../src/view/wndmain.cpp#L299)는 이름 기반 명령이나 키 입력이 들어오면 편집기가 열려 있는지 먼저 확인합니다.
편집기가 닫혀 있을 때만 그다음 대상인 사용자 리스트뷰 팝업을 검사합니다.
`WM_CHAR`는 편집기가 열린 동안 [onChar()](../src/view/wgtuseredit.cpp#L626)로 전달하며, 이름 입력란에 포커스가 있을 때만 문자 입력으로 반영합니다.
[리스트뷰 휠 입력 전달 함수](../src/view/wndmain.cpp#L254)도 편집기가 열려 있으면 뒤쪽 사용자 리스트뷰로 휠 입력을 보내지 않습니다.

모달마다 반환값의 의미도 다릅니다. 호출하는 쪽에서는 `askModal()`의 반환 자료형과 취소 조건을 함께 확인하세요.

| 모달 | 반환값 | 놓치기 쉬운 조건 |
| --- | --- | --- |
| [메시지](../src/view/wgtpopup.cpp#L113) | 확인 시 `true` | 확인 버튼만 있는 메시지는 Esc도 확인으로 처리합니다. |
| [리스트뷰 데모](../src/view/wgtlistpopup.cpp#L295) | 선택한 인덱스 또는 `-1` | 선택한 항목이 없으면 확인해도 `-1`입니다. |
| [설정](../src/view/wgtsettings.cpp#L216) | 저장 시 `true` | [메인 창](../src/view/wndmain.cpp#L581)이 파일 저장 성공 후 색상과 문구를 갱신합니다. |
| [사용자 편집기](../src/view/wgtuseredit.cpp#L692) | 저장 시 `true` | 전달받은 프로필 한 건만 갱신합니다. |
| [사용자 리스트뷰 팝업](../src/view/wgtuserlistpopup.cpp#L398) | 저장 시 `true` | 편집본을 호출자에게 돌려준 뒤 메인 창이 파일 저장을 시도합니다. |

## 5. 두벌식으로 사용자 이름 입력하기

![사용자 리스트뷰 위에 열린 편집기에서 두벌식 자판으로 ‘한글’을 입력했습니다. 이름, 역할, 입력 모드와 저장·취소 버튼이 보입니다.](img/06-03-user-edit.png)

편집기는 영문 모드로 시작합니다.
두벌식을 선택하고 화면 자판에서 ㅎ, ㅏ, ㄴ, ㄱ, ㅡ, ㄹ을 차례로 누르면 그림처럼 ‘한글’이 표시됩니다.
X11에서 영문 키를 사용할 때는 `gksrmf` 순서입니다.
[키 변환 표](../src/view/wgtuseredit.cpp#L47)와 [문자 입력 함수](../src/view/wgtuseredit.cpp#L285)에서 변환 과정을 확인할 수 있습니다.

| 조작 | 편집기 동작 |
| --- | --- |
| F6 | 영문 → 두벌식 → 천지인 순서로 모드를 바꾸고 이름 입력란에 포커스를 줍니다. |
| Tab / Shift+Tab | 필드와 기능 버튼을 순회합니다. 저장할 수 없는 상태에서는 저장 버튼을 건너뜁니다. |
| Backspace | 조합 중인 자모를 먼저 되돌리고, 남은 조합이 없으면 커서 앞의 문자를 지웁니다. |
| 역할 버튼 | 편집 중인 역할을 Operator와 Observer 사이에서 전환합니다. |
| 저장 | 남은 조합을 확정하고 이름의 양끝 공백을 제거한 뒤 UTF-8로 변환합니다. |

[프로필 정의](../src/env.h#L28)에는 최대 100명, 표시 이름 최대 32자라는 한도가 있습니다.
[이름 검사](../src/view/wgtuseredit.cpp#L208)는 이미 확정된 문자와 조합 중인 미리보기를 합쳐 길이를 확인합니다.
[허용 문자](../src/env.cpp#L126)는 출력 가능한 ASCII, 한글 자모·호환 자모와 완성형 한글입니다.
공백만 있는 이름은 저장할 수 없습니다.

[키 처리](../src/view/wgtuseredit.cpp#L554) · [자모 조합](../src/view/hangulinput.cpp#L368) · [조합 미리보기](../src/view/hangulinput.cpp#L424) · [천지인 입력](../src/view/wgtuseredit.cpp#L264) · [Backspace](../src/view/wgtuseredit.cpp#L321)

> **‘학교’가 ‘하꾜’로 입력되면**
>
> 현재 [받침 결합 규칙](../src/view/hangulinput.cpp#L309)은 연속 입력한 ㄱ 두 개를 ㄲ으로 합칩니다.
> 뒤에 모음이 오면 [ㄲ이 다음 초성으로 이동](../src/view/hangulinput.cpp#L251)해 `gkrry`가 ‘하꾜’로 표시됩니다.
> 빈 이름 입력란에서 ‘학’(`gkr`)을 입력한 뒤 [두벌식 버튼을 한 번 더 누르세요](../src/view/wgtuseredit.cpp#L363).
> 첫 음절이 확정되면 ‘교’(`ry`)를 이어 입력하실 수 있습니다.
> 키보드로는 이름 입력란 끝에서 [End 키](../src/view/wgtuseredit.cpp#L606)를 눌러 같은 결과를 얻을 수 있습니다.

## 6. 편집기와 사용자 리스트뷰의 저장 동작 구분하기

![편집기에서 저장하면 프로필 한 건이 편집본에 반영됩니다. 사용자 리스트뷰에서 저장하면 INI 파일 쓰기를 시도합니다. 취소, 동시 편집 충돌, 파일 오류에 따라 메모리에 남는 사용자 데이터가 달라집니다.](img/06-04-save.svg)

사용자 리스트뷰 팝업을 열면 [사용자 데이터를 `draft`에 복사](../src/view/wgtuserlistpopup.cpp#L405)합니다.
이 편집본에서 [각 행에 표시할 이름](../src/view/wgtuserlistpopup.cpp#L120)을 가져옵니다.
선택한 사용자의 역할은 [팝업 오른쪽 위의 요약 영역](../src/view/wgtuserlistpopup.cpp#L61)에 표시합니다.
[편집기 저장 함수](../src/view/wgtuseredit.cpp#L431)는 조합을 확정할 수 있으면 `ExModalUnblock(&ctrl, this)`를 호출합니다.
[editProfile()](../src/view/wgtuserlistpopup.cpp#L202)은 편집기에서 받은 프로필을 `draft`에 추가하거나 선택한 프로필을 교체합니다.
이때 사용자 리스트뷰에서 **취소**를 누르면 지금까지의 변경을 모두 버릴 수 있습니다.

사용자 리스트뷰에서 **저장**을 누르면 [WgtUserListPopup::askModal()](../src/view/wgtuserlistpopup.cpp#L424)이 `profiles.swap(draft)`를 호출해 편집본을 호출자에게 전달합니다.
다음은 [WndMain::showUserList()](../src/view/wndmain.cpp#L553)가 그 결과를 받아 저장하는 부분입니다.

```cpp
UserProfiles edited = env.users;
if (!userList.askModal(edited, userEdit)) {
    return;
}
env.users.swap(edited);
const EnvSaveResult result = saveEnv(EnvSaveMode::ConfirmUserList);
```

`env.users.swap(edited)`를 실행하면 `env.users`에는 편집본이, `edited`에는 편집 전 사용자 데이터가 들어갑니다.
파일 쓰기에 실패하면 [다시 두 값을 교환](../src/view/wndmain.cpp#L565)해 이전 데이터를 복원합니다.

| 상황 | 메모리에 남는 사용자 데이터 | 설정 파일과 다음 동작 |
| --- | --- | --- |
| 편집기에서 취소 | 편집기를 열기 전의 `draft` | 다른 프로필의 편집을 계속할 수 있습니다. |
| 편집기에서 저장하고 사용자 리스트뷰에서 취소 | 팝업을 열기 전의 `env.users` | 이번 편집 내용을 파일에 쓰지 않습니다. |
| 사용자 리스트뷰에서 저장 성공 | 파일에 기록한 사용자 데이터 | 상태 바에 저장한 인원수가 표시됩니다. |
| `UserConflict` | 다른 인스턴스가 저장한 최신 데이터 | 덮어쓰기를 중단합니다. 사용자 리스트뷰를 다시 열고 최신 데이터를 확인한 뒤 편집하세요. |
| `Error` | `edited`에 보관한 이전 데이터 | 저장 실패가 표시됩니다. 작업 디렉터리의 쓰기 권한과 파일 상태를 확인하세요. |

[saveEnv()](../src/env.cpp#L632)는 `appdemo2.ini.lock`을 잠근 뒤 최신 파일을 다시 읽습니다.
이 인스턴스에서 사용자 데이터를 변경했다면 [충돌 검사](../src/env.cpp#L667)를 수행합니다.
파일에 기록된 최신 데이터가 **편집 전 기준값(`saved_local.users`)과 현재 편집본(`current.users`) 둘 다와 다르면** 충돌로 판정합니다.
[프로필 비교 함수](../src/env.cpp#L500)는 모든 프로필의 순서, 이름, 역할을 확인합니다.
두 인스턴스에서 서로 다른 프로필을 수정했더라도 전체 사용자 데이터를 비교하므로 충돌이 발생할 수 있습니다.

프로필을 바꾸지 않고 사용자 리스트뷰에서 **저장**을 누르면 [파일의 최신 데이터를 `env.users`에 반영](../src/env.cpp#L693)합니다.
이 경로는 예전 단일 사용자 설정을 현재의 `users.count`, `users.0.name`, `users.0.role` 형식으로 다시 기록할 때도 사용합니다.
[파일 잠금](../src/env.cpp#L509)은 Linux에서 `flock`, Windows에서 `LockFileEx`를 사용합니다.
[임시 파일 작성](../src/env.cpp#L452)이 끝나면 [rename 또는 MoveFileExA](../src/env.cpp#L427)로 기존 파일을 교체합니다.

### 실습 2. 한 글자를 입력하고 저장 결과 확인하기

Linux X11에서 `appdemo2/`를 기준으로 실행하세요.
실습 1에서 빌드한 실행 파일을 사용합니다.
매번 새 작업 디렉터리를 만들기 때문에 평소 사용하는 `appdemo2.ini`는 그대로 유지됩니다.

```sh
lab=$(mktemp -d ../out/modal.XXXXXX) && (
    cd "$lab" && ../appdemo2_x11_x64.bin <<'EOF'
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

**취소 동작도 비교해 보세요.** 새 실습 디렉터리에서 `user_profiles_save`를 `user_profiles_cancel`로 바꾸고 실행하세요.
변경한 사용자가 파일에 기록되지 않습니다.
다른 설정 변경도 없다면 INI 파일 자체가 생기지 않아 마지막 `grep`이 파일을 찾을 수 없다고 표시할 수 있습니다.

[이전 · 리소스와 타이머](05-resources-timers.md) · [목차](README.md) · [다음 · 명령과 입력 자동화](07-command-automation.md)
