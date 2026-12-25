# appdemo 04 · 팝업 메뉴와 모달 대화상자

[appdemo](appdemo.md) · [앱 색인](README.md) · [English](../../en/app/appdemo-04.md)

## 개요

팝업이 열려 있을 때는 방향키로 메뉴를 탐색하고, 설정 대화상자가 열려 있을 때는 제목을 끌어 이동할 수 있습니다. 두 경우 모두 메인 윈도우 위에 위젯이 추가됩니다. 입력을 가로채는 방법과 호출한 쪽으로 돌아가는 시점은 서로 다릅니다.

**핵심 요약**

- `Menu` 구조는 `parent`, `child`, `next`, `prev`로 메뉴 트리를 표현하고, 열린 팝업은 `popList`로 관리합니다.
- `Setup` 대화상자는 `ExModalBlock()`으로 모달 루프를 시작하며, 닫을 때 `ExModalUnblock()`으로 모달을 끝내고, 필터와 핸들러는 `Ex_Remove`를 반환해 스스로 빠집니다.
- 키보드로 대화상자를 열면 새 필터에 `fHoldOff`가 걸려 있어 `Esc`가 메인 윈도우까지 전달될 수 있습니다.

## Edit 메뉴에서 명령 번호 찾기

Linux X11에서 `extk-1.2/`의 [실행 절차](appdemo-01.md)를 따라 윈도우를 열어주세요. 메뉴를 클릭한 뒤 마우스를 움직이지 말고 키를 한 번씩 눌러주세요.

| 입력 | 선택 상태와 확인 지점 |
| --- | --- |
| `Edit` 클릭 | 메뉴 아래에 팝업이 열립니다. |
| `↓` | 첫 항목 `Go To`를 선택하고 오른쪽에 하위 메뉴를 엽니다. |
| `→` | `Go To Line...`에 포커스가 갑니다. |
| `Enter` | 팝업을 닫고 터미널에 `WM_COMMAND: 2002`를 출력합니다. |

[WgtMenu::load()](../../../../appdemo/src/view/wgtmenu.cpp)가 항목별 이름과 명령 번호를 정합니다. 이 예제는 2002를 기록하고 계속 실행합니다. 별도의 줄 이동 대화상자가 열리지는 않습니다. `File → Exit`의 번호 100은 `onHandler()`가 `Ex_Halt`를 반환하므로 실습을 마칠 때 사용해주세요.

## 메뉴 트리와 열려 있는 팝업

[Menu 구조](../../../../appdemo/src/view/wgtmenu.h)의 `parent`와 `child`는 계층을, `next`와 `prev`는 형제 순서를 나타냅니다. `view`는 항목을 그리는 위젯을 가리킵니다. 메뉴바와 팝업 항목은 `setData()`에 메뉴 포인터를 보관하므로 `findMenu()`가 포인터 위치에서 항목을 역으로 찾을 수 있습니다.

```text
WM_KEYDOWN → WgtMenu::onFilter() → moveMenuFocus()
  → MoveTable::fill() → showPopup() → menuFocus()
Enter → showPopup(NULL) → PostMessage(WM_COMMAND) → onHandler()
```

`MoveTable::fill()`은 활성화된 형제를 순회해 처음과 끝, 이전과 다음 항목을 찾고 양 끝을 연결합니다. `showPopup()`은 `popList` 앞에서 현재 경로에 필요 없는 팝업부터 제거합니다. 첫 팝업은 메뉴 아래에, 그다음 팝업은 부모 항목 오른쪽에 배치합니다. `Esc`로 메뉴를 닫으면 `menuFocus()`가 `oldFocus`에 저장해 둔 기존 포커스를 복원합니다.

## Setup을 열고 닫기

1. 왼쪽 두 번째 버튼 `btns1-1`의 왼쪽 부분을 클릭해주세요. 반투명 뷰어가 버튼 일부를 덮을 수 있습니다. 잠시 기다렸다가 `Setup` 제목을 위로 끌면 윈도우 아래에 잘린 부분까지 볼 수 있습니다.
2. 터미널에 `enum`을 입력해주세요. 기본 트리는 31개에서 46개로 늘어납니다. `WgtPage1`은 보이고 나머지 두 페이지는 숨겨져 있습니다. [탭 위젯](../../../../appdemo/src/view/wgtsetup.cpp)은 이름만 그리며 페이지를 전환하는 리스너가 없습니다.
3. `close`를 누르면 `ExModalBlock r:0x3f`가 출력됩니다. 다시 `enum`을 실행해 31개로 돌아왔는지 확인해주세요.

![제목을 위로 끌어 아래쪽까지 보이는 Setup 대화상자와 오른쪽 위 close 버튼](img/appdemo-setup.png)

버튼을 누른 직후에는 [onActBtns()](../../../../appdemo/src/view/wndmain.cpp)가 500ms 동안 기다렸다가 대기 중인 마우스 메시지를 걸러 냅니다. 대화상자가 그려진 다음 제목을 끌어보면 됩니다.

`WgtSetup`을 생성한 호출부는 입력을 정리한 뒤 [ExModalBlock()](../../../../libex2/exapp.cpp)을 호출합니다. [모달 루프](../../../../libex2/exwatch.cpp)는 입력과 그리기를 계속 처리합니다. 닫기 콜백은 `WM_CbRemove`를 게시하고 `destroy()`와 `ExModalUnblock()`을 호출합니다. 필터와 핸들러는 자신의 제거 메시지에 `Ex_Remove`를 반환합니다.

## Esc로 앱까지 닫히는 경우

마우스로 열면 대화상자의 필터가 `Esc`를 처리합니다. `Home → ↓ → Enter`로 열면 메인 윈도우 필터를 실행하는 중에 대화상자 필터가 추가됩니다. [콜백 목록](../../../../libex2/excallback.cpp)은 바깥 호출이 끝날 때까지 새 항목에 `fHoldOff`를 설정합니다. 이때 `Esc`가 메인 윈도우까지 전달되어 앱이 종료될 수 있습니다. 열었던 방법과 관계없이 실습을 계속하려면 `close`를 눌러주세요.

## 마치며

팝업 메뉴와 모달 대화상자를 모두 메인 윈도우 위의 위젯으로 구현하므로 OS 윈도우를 따로 만들지 않고도 작은 장치에서 같은 방식으로 띄울 수 있습니다. 모달 루프가 입력과 그리기를 계속 처리해 대화상자가 열려 있어도 화면은 멈추지 않습니다.

다음 글에서는 타이머와 화면 갱신을 살펴봅니다. 읽어 주셔서 감사합니다.

[이전 · 03](appdemo-03.md) · [앱 목차](appdemo.md) · [다음 · 05](appdemo-05.md)
