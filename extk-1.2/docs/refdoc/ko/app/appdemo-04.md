# appdemo 04 · 팝업 메뉴와 모달 대화상자

[appdemo](appdemo.md) · [앱 색인](README.md) · [English](../../en/app/appdemo-04.md)

## 개요

팝업이 열려 있을 때는 방향키로 메뉴를 탐색하고, 설정 대화상자가 열려 있을 때는 제목을 끌어 이동할 수 있습니다. 두 경우 모두 메인 윈도우 위에 위젯이 추가됩니다. 입력을 가로채는 방법과 호출한 쪽으로 돌아가는 시점은 서로 다릅니다.

**핵심 요약**

- `Menu` 구조는 `parent`, `child`, `next`, `prev`로 메뉴 트리를 표현하고, 열린 팝업은 `popList`로 관리합니다.
- `Setup`은 `gWatchGui.beginModal()`로 모달 제어 객체를 등록하고 `gWatchGui.runModal()`에서 기다립니다. `close`와 `Esc`는 `beginModal()`이 반환한 핸들로 `gWatchGui.endModal()`을 호출합니다.
- 필터를 초기화할 때 미리 등록하므로 키보드로 열어도 `Esc`는 대화상자만 닫습니다.

## Edit 메뉴에서 명령 번호 찾기

Linux X11에서 `extk-1.2/`의 [실행 절차](appdemo-01.md)를 따라 윈도우를 열어주세요. 메뉴를 클릭한 뒤 마우스를 움직이지 말고 키를 한 번씩 눌러주세요.

| 입력 | 선택 상태와 확인 지점 |
| --- | --- |
| `Edit` 클릭 | 메뉴 아래에 팝업이 열리고 배경이 점차 짙어집니다. |
| `↓` | 첫 항목 `Go To`를 선택하고 오른쪽에 하위 메뉴를 엽니다. |
| `→` | `Go To Line...`에 포커스가 갑니다. |
| `Enter` | 팝업을 닫고 터미널에 `WM_COMMAND: 2002`를 출력합니다. |

[WgtMenu::load()](../../../../appdemo/src/view/wgtmenu.cpp)가 항목별 이름과 명령 번호를 정합니다. 이 예제는 2002를 기록하고 계속 실행합니다. 별도의 줄 이동 대화상자가 열리지는 않습니다. `File → Exit`의 번호 100은 `onHandler()`가 `Ex_Halt`를 반환하므로 실습을 마칠 때 사용해주세요.

## 메뉴 트리와 열려 있는 팝업

[Menu 구조](../../../../appdemo/src/view/wgtmenu.h)의 `parent`와 `child`는 계층을, `next`와 `prev`는 형제 순서를 나타냅니다. `view`는 항목을 그리는 위젯을 가리킵니다. 메뉴바와 팝업 항목은 `setData()`에 메뉴 포인터를 보관하므로 `findMenu()`가 포인터 위치에서 항목을 역으로 찾을 수 있습니다. `WgtMenu::popup()`이 [WndMain::startFade()](../../../../appdemo/src/view/wndmain.cpp)로 팝업마다 타이머를 시작합니다. 메인 스레드가 33ms 간격으로 [경과 시간에 따른 불투명도](../../../../appdemo/src/view/wndmain.h)를 계산하면 GUI 스레드가 팝업에 적용합니다. 660ms 뒤 불투명도가 75%에 이르거나 팝업을 닫으면 갱신이 끝납니다. 팝업을 다시 열면 새 번호를 부여해 이전 팝업의 값을 걸러 냅니다.

팝업은 [`gWatchGui`의 고정 풀](../../../../appdemo/src/watch.h) 212슬롯을 다른 등록과 공유합니다. 팝업 하나의 [등록 묶음](../api/ExCallback.md#excallbackpool)은 리스너 48개까지 받습니다. 항목마다 리스너가 세 개이므로 빈 슬롯이 충분해도 팝업 하나에 최대 16개 항목을 등록할 수 있습니다. 팝업과 항목 위젯은 별도로 동적 할당합니다. 묶음의 한도를 넘거나 풀의 빈 슬롯이 부족하면 새 팝업의 등록을 모두 취소하고 이전 메뉴에서 계속 탐색합니다.

```text
WM_KEYDOWN → WgtMenu::onFilter() → moveMenuFocus()
  → MoveTable::fill() → showPopup() → menuFocus()
Enter → showPopup(NULL) → PostMessage(WM_COMMAND) → onHandler()
```

`MoveTable::fill()`은 활성화된 형제를 순회해 처음과 끝, 이전과 다음 항목을 찾고 양 끝을 연결합니다. `showPopup()`은 `popList` 앞에서 현재 경로에 필요 없는 팝업부터 제거합니다. 첫 팝업은 메뉴 아래에, 그다음 팝업은 부모 항목 오른쪽에 배치합니다. `Esc`로 메뉴를 닫으면 `menuFocus()`가 `oldFocus`에 저장해 둔 기존 포커스를 복원합니다.

## Setup을 열고 닫기

1. 왼쪽 두 번째 버튼 `btns1-1`의 왼쪽 부분을 클릭해주세요. 반투명 뷰어가 버튼 일부를 덮을 수 있습니다. `Setup` 제목을 위로 끌면 윈도우 아래에 잘린 부분까지 볼 수 있습니다.
2. 터미널에 `enum`을 입력해주세요. 기본 트리는 31개에서 46개로 늘어납니다. `WgtPage1`은 보이고 나머지 두 페이지는 숨겨져 있습니다. [탭 위젯](../../../../appdemo/src/view/wgtsetup.cpp)은 이름만 그리며 페이지를 전환하는 리스너가 없습니다.
3. `close`를 누르면 `runModal r:0x3f`가 출력됩니다. 다시 `enum`을 실행해 31개로 돌아왔는지 확인해주세요.

![제목을 위로 끌어 아래쪽까지 보이는 Setup 대화상자와 오른쪽 위 close 버튼](img/appdemo-setup.png)

[WndMain](../../../../appdemo/src/view/wndmain.cpp)은 초기화할 때 `WgtSetup`과 그 자식들을 준비하고 윈도우 필터와 핸들러를 등록합니다. [showModal()](../../../../appdemo/src/view/wgtsetup.cpp)은 매번 지역 `ExModalCtrl`을 등록하고 준비해 둔 위젯을 연결한 뒤 이 윈도우의 대기 중인 마우스 메시지를 걸러 냅니다.

[gWatchGui.runModal()](../api/ExWatch.md#beginmodal)이 입력과 그리기를 처리합니다. 닫기 콜백이 `gWatchGui.endModal()`로 응답하면 루프에서 돌아와 위젯을 숨기고 트리에서 분리합니다. 다음에 열 때는 같은 위젯과 새 핸들을 사용합니다.

## 키보드로 열고 닫기

`Home → ↓ → Enter`로 대화상자를 연 뒤 `Esc`를 눌러주세요. 미리 등록한 필터가 대화상자가 열려 있을 때만 키 입력을 먼저 처리하므로 대화상자가 닫히고 메인 윈도우는 남습니다.

## 마치며

팝업 메뉴와 설정 대화상자는 메인 윈도우 위에 그리는 위젯입니다. 메뉴에서 `Esc`를 누르면 이전 포커스로 돌아갑니다. 설정 대화상자에서 `Esc`를 누르면 모달 루프가 끝나 호출한 코드로 돌아갑니다.

다음 글에서는 타이머와 화면 갱신을 살펴봅니다. 읽어 주셔서 감사합니다.

[이전 · 03](appdemo-03.md) · [앱 목차](appdemo.md) · [다음 · 05](appdemo-05.md)
