# apptetris 02 · 키보드와 버튼의 입력 경로

[apptetris](apptetris.md) · [앱 색인](README.md) · [English](../../en/app/apptetris-02.md)

## 개요

`Pause` 버튼에 포커스가 있을 때 `Space`를 누르면 블록이 즉시 내려갑니다. 포커스를 그대로 두고 `Enter`를 누르면 게임이 멈춥니다. 입력 처리 순서를 따라가며 한 번의 키 입력에 앱과 버튼이 동시에 반응하지 않는 이유를 확인합니다.

**핵심 요약**

- `ExHost::dispatchKey()`는 앱의 `onKey`를 먼저 호출하고, `handleKey()`가 참을 반환하면 처리를 끝냅니다.
- `handleKey()`가 `Tab`과 `Enter`에 거짓을 반환하면 호스트는 `ExFocusScope`로 포커스 이동과 버튼 활성화를 처리합니다.
- 클릭과 `Enter`는 `ExEvent::Click`을 거치고, `P`와 `R`은 각각 `togglePause()`와 `restart()`를 직접 호출합니다.

## 포커스를 둔 채 두 키 비교하기

Linux x86-64의 X11 데스크톱에서 [01편](apptetris-01.md)의 디버그 빌드를 준비해주세요. `DISPLAY`가 설정된 Bash에서 `extk-1.2/`를 기준으로 실행합니다.

```sh
./out/dbg/apptetris_x11_x64_a.bin --seed 7
```

버튼을 클릭하기 전에 다음 순서로 조작해주세요. 첫 블록이 이미 고정되었다면 새 윈도우에서 다시 시작하면 됩니다.

| 조작 | 화면에서 확인할 결과 |
| --- | --- |
| `Tab`, `Enter` | 첫 버튼이 선택되고 보드에 `PAUSED`가 표시됩니다. 버튼 문구가 `Resume`으로 바뀝니다. |
| `Space`, `←`, `↑` | 일시 정지가 유지됩니다. 블록 위치, 방향, 점수가 그대로입니다. |
| `Enter`, `Space` | 같은 버튼으로 재개한 뒤 현재 블록이 고정되고 `NEXT` 블록이 등장합니다. |
| `Tab`, `Enter` | `Restart` 버튼을 실행해 보드와 점수를 초기화합니다. |
| `Shift+Tab` | 반대 방향으로 이동해 일시 정지 버튼으로 돌아옵니다. |

## 키가 처리되는 순서

[ExHost::dispatchKey()](../../../../libex2/exux/exhost.cpp)는 윈도우가 유효한지 확인하고 `onKey` 게이트를 호출합니다. [GameView::create()](../../../../apptetris/src/gameview.cpp)는 이 게이트에 `GameView::onKey()`를 연결합니다. `Esc`를 누르면 `quit()`을 호출하고, 다른 키는 `handleKey()`에 넘겨 반환값을 `offer->consumed`에 기록합니다.

```text
ExHost::dispatchKey
  ├─ onKey → GameView::handleKey
  │    ├─ Space → descend(true)
  │    └─ P / R → togglePause() / restart()
  └─ dispatchKeyTo → ExFocusScope
       ├─ Tab → move(+1 or -1)
       └─ Enter → activate() → Ex_CbActivate
```

`handleKey()`가 참을 반환하면 앱이 그 키를 처리했다는 뜻입니다. 일시 정지 중 `descend(true)`가 아무 작업도 하지 않아도 `Space` 처리는 여기서 끝납니다. 벽에 막힌 방향키도 마찬가지입니다. `Tab`과 `Enter`에는 `handleKey()`가 거짓을 반환하므로 호스트가 기본 처리를 이어갑니다. [ExFocusScope](../../../../libex2/extk/exfocus.cpp)가 먼저 포커스를 가진 위젯과 그 조상에 키를 전달합니다. 어느 위젯도 키를 처리하지 않으면 호스트가 포커스 이동이나 활성화를 요청합니다.

## 클릭과 키보드가 만나는 지점

[ExXmlButton::onInput()](../../../../libex2/exux/exbasic.cpp)은 누름과 해제를 `Press`, `Release`로 구분하고 `Ex_CbActivate`에서 `ExEvent::Click`을 보냅니다. `GameView::build()`는 `pause`와 `restart`라는 ID의 버튼에 각각 `togglePause()`와 `restart()`를 연결합니다. 마우스로 `Resume`을 클릭해도 키보드로 실행했을 때와 같은 함수가 동작합니다. `GAME OVER`에서는 일시 정지 버튼이 비활성화되고 `R` 또는 `Restart`로 다시 시작할 수 있습니다.

## 입력이 무시되는 경우 확인하기

`Ctrl+P`와 `Alt+R`은 게임 명령에서 제외됩니다. 배포판의 Windows 빌드는 `WM_CHAR`에서 `ch`가 비어 있으면 `text`가 한 바이트일 때만 읽습니다. `P`와 `p`는 모두 허용하고 여러 글자인 `pause`는 거릅니다.

[화면 테스트](../../../../apptetris/tests/view_test.cpp)는 `dispatchKey()` 반환값과 모델 상태를 함께 확인합니다. `click()`은 그린 뒤 버튼의 `calcRect()` 중앙에 누름과 해제 메시지를 보내므로, 윈도우 크기를 바꾼 뒤에도 클릭 대상이 맞는지 검사합니다.

## 마치며

`Pause` 버튼에 포커스가 있어도 `Space`는 게임이 먼저 처리합니다. 버튼을 실행하려면 `Enter`를 누르면 됩니다. `handleKey()`의 반환값으로 호스트가 어떤 키 입력을 버튼에 전달하는지 구분할 수 있습니다.

다음 글에서는 블록 좌표와 충돌·회전 판정을 살펴봅니다. 읽어 주셔서 감사합니다.

[이전 · 01](apptetris-01.md) · [앱 목차](apptetris.md) · [다음 · 03](apptetris-03.md)
