# [appdemo2-10] 특수 이벤트 처리기

[English](en/appdemo2-10.md)

[전체 목록](README.md) · 게시글 27 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=27) · [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-10.html)

## 개요

리스트뷰 데모에서 행 위에 포인터를 놓고 휠을 아래로 한 눈금 굴리면 첫 행이 **01에서 04로** 바뀝니다.
X11은 버튼 번호, Windows는 휠 이동량, 입력 재생 파일은 이동할 행 수로 이 동작을 알려 줍니다.
각 입력이 같은 메시지로 변환된 뒤 **어떤 위젯이 이벤트를 처리할지** 결정하는 과정을 살펴봅니다.

**핵심 요약**

- X11과 Windows의 휠 입력, 재생 파일의 스크롤 명령은 모두 `WM_APP_LIST_WHEEL` 메시지에 이동할 행 수를 담아 전달합니다.
- 휠 메시지는 윈도우 필터에서 현재 모달의 `onWheel()`로만 전달되므로 모달 뒤의 위젯은 스크롤되지 않습니다.
- 휠로 스크롤하면 화면에 보이는 첫 행(`offset`)만 바뀌고 선택한 항목(`select`)은 유지됩니다.

## 1. 이벤트 처리기 등록 위치 고르기

![X11 버튼과 재생 파일의 휠 이벤트가 같은 리스트뷰 스크롤 함수에 도착하는 경로](img/appdemo2-10-01-wheel.svg)

| 비교 항목 | X11 | 녹화한 입력 재생 |
| --- | --- | --- |
| 처리기 | [WatchGui::on_x11()](../../../appdemo2/src/watch.cpp) | [InputRecording::onReplay()](../../../appdemo2/src/inputrecording.cpp) |
| 위로 한 눈금 | `Button4` 누름 → −3행 | `wheel`의 `lParam`이 −3 |
| 아래로 한 눈금 | `Button5` 누름 → +3행 | `wheel`의 `lParam`이 +3 |
| 좌표 | `XButtonEvent::x`와 `y` | 녹화한 윈도우 좌표 |

Windows에서는 [WndMain::normalizeInput()](../../../appdemo2/src/view/wndmain.cpp)이 `WM_MOUSEWHEEL`의 화면 좌표를
`ScreenToClient()`로 윈도우 좌표로 바꿉니다. 리스트뷰 데모나 사용자 리스트뷰가 모달로 열려 있고 포인터가 그 안에 있을 때만 휠 이동량을 누적합니다.
한 눈금(`WHEEL_DELTA`)에 이르지 않은 입력은 `Ex_Break`로 처리하므로 녹화 필터에 도달하지 않습니다.
휠을 아래로 한 눈금 굴리면 +3행을, 위로 한 눈금 굴리면 −3행을 녹화 필터에 전달합니다. 한 눈금에 못 미친 나머지는 같은 리스트뷰의 다음 입력에 더합니다. 포인터가 리스트뷰 밖에 있는 상태에서 휠을 굴리거나 모달이 바뀌면 이전 누적값을 사용하지 않습니다.

세 경로 모두 `WM_APP_LIST_WHEEL`의 `pt`와 `lParam`을 사용합니다.

입력 장치를 추가할 때는 윈도우 메시지만으로 이벤트를 구별할 수 있는지 먼저 확인해주세요.
윈도우 메시지로 변환하면서 필요한 정보가 사라진다면 `ioAdd()`로 등록한 장치 콜백에서 변환합니다.
윈도우 메시지에 필요한 정보가 남아 있으면 필터에서 검사할 수 있습니다.

## 2. Linux X11에서 휠을 별도 메시지로 만들기

### X11 연결에 앱 전용 처리기 등록하기

[ExApp::initX11()](../../../libex2/extk/exapp.cpp)이 X 서버 연결을 준비하면 앱이 한 곳에서 이벤트 리더를 등록합니다.
[appdemo](../../../appdemo/src/watch.cpp)는 코어의 [onXeventSample()](../../refdoc/ko/api/Global.md#onxeventsample)을 사용합니다.
appdemo2는 [메인 윈도우를 등록](../../../appdemo2/src/appdemo2.cpp)한 뒤
[WatchGui::startX11Events()](../../../appdemo2/src/watch.cpp)에서 직접 콜백을 연결합니다.

```cpp
const int32 fd = ConnectionNumber(ExApp::x11.display);
if (!ioAdd(x11Handler, fd)) {
    dprint1("%s: cannot register X11 fd %d\n", _func_, fd);
    return false;
}
```

등록 직후 `on_x11(this, nullptr)`을 한 번 호출합니다. 윈도우 생성 중에 Xlib가 읽어 놓은 이벤트는 파일 디스크립터에서
읽기 가능 통지가 다시 오지 않아도 처리해야 합니다. [X11 화면 전송](../../../appdemo2/src/lcdout.cpp)을 마친 뒤나 그릴 영역이 없을 때도
[drainBufferedX11Events()](../../../appdemo2/src/watch.cpp)가 보류한 메시지와 Xlib에 남은 이벤트를 확인합니다.
메시지 큐가 가득 차면 `postX11()`은 현재 이벤트에서 아직 넣지 못한 메시지를 보관합니다. 다음 X11 이벤트를 읽기 전에 이 메시지부터 순서대로 다시 넣습니다.

### 버튼 번호와 누름·뗌 구분하기

[코어 처리기](../../../libex2/extk/exapp.cpp)는 왼쪽·가운데·오른쪽 버튼과 세로·가로 휠을 구분합니다.
세로 휠은 `WM_MOUSEWHEEL`의 `wParam` 상위 16비트에 한 눈금당 ±120을 전달합니다.
리스트뷰 데모는 한 눈금을 세 행으로 바꿔 모달에 전달합니다.
[appdemo2의 처리기](../../../appdemo2/src/watch.cpp)는 `Button1`일 때만 왼쪽 버튼을 발행하고,
`Button4` 또는 `Button5`의 **누름**에서 다음 코드를 실행합니다.

```cpp
const int64 rows = event.xbutton.button == Button4 ? -3LL : 3LL;
ExMsg message(window, WM_APP_LIST_WHEEL, 0U, rows);
message.pt = ExPoint(event.xbutton.x, event.xbutton.y);
postX11(message);
```

휠의 뗌은 무시하므로 같은 눈금을 두 번 세지 않습니다.
[WM_APP_LIST_WHEEL](../../../appdemo2/src/message.h)은 `pt`에 윈도우 기준 좌표를, `lParam`에 부호 있는 행 수를 담습니다.
[WndMain::onFilter()](../../../appdemo2/src/view/wndmain.cpp)가 이 메시지를 받으면 현재 모달에 전달하고 `Ex_Break`를 반환합니다.

## 3. 윈도우 필터에서 휠 메시지 받기

[WndMain::onFilter()](../../../appdemo2/src/view/wndmain.cpp)는 `ExDialog::active(*window)`로 현재 모달을 찾습니다.

```cpp
if (em->message == WM_APP_LIST_WHEEL) {
    if (modal != nullptr) {
        (void)modal->onWheel(*em);
    }
    return Ex_Break;
}
```

모달이 있을 때만 `onWheel()`을 호출합니다. 휠 메시지의 처리는 이 필터에서 끝나므로 모달 뒤의 위젯으로 전달되지 않습니다.

## 4. 스크롤 대상과 이벤트 소비 구분하기

[리스트뷰 데모](../../../appdemo2/src/view/wgtlistpopup.cpp)는 [WgtList::onWheel()](../../../appdemo2/src/view/wgtlist.cpp)에서 `calcRect().contain(message.pt)`로 포인터 위치를 검사합니다.
[사용자 리스트뷰](../../../appdemo2/src/view/wgtuserlistpopup.cpp)는 자신이 표시 중이고 활성 상태인지도 확인합니다.
두 팝업 모두 [ExListView::scrollBy()](../../../libex2/exux/exlistview.cpp)로 리스트뷰를 스크롤합니다.

아래 표는 `WM_APP_LIST_WHEEL`이 윈도우 필터에 도착했을 때의 결과입니다. Windows에서 실제 휠을 리스트뷰 밖에서 굴리면 `normalizeInput()`이 이 메시지로 변환하지 않으므로 모달의 `onWheel()`도 호출되지 않습니다.

| 상황 | 화면 변화 | 모달의 `onWheel()` 결과 |
| --- | --- | --- |
| 리스트뷰 데모의 행 위에서 아래로 한 눈금 | 범위 안에서 최대 3행 아래로 이동 | `true` |
| 리스트뷰 데모 팝업의 제목이나 확인 버튼 위 | 이동 없음 | `false` |
| 활성 사용자 리스트뷰 팝업의 제목이나 저장 버튼 위 | 이동 없음 | `true` |
| 사용자 리스트뷰 위에 편집기가 열려 있음 | 뒤쪽 리스트뷰의 스크롤 위치 유지 | 편집기만 호출합니다. |
| 표시 중인 모달 없음 | 이동 없음 | 호출하지 않습니다. |

### 첫 행을 바꾸고 선택은 그대로 두기

리스트뷰 데모에는 [36개 항목](../../../appdemo2/src/res.cpp)이 있고 화면에는 [일곱 행](../../../appdemo2/src/view/wgtlist.cpp)이 보입니다.
처음 표시할 데이터의 인덱스가 `offset`이고 사용자가 선택한 항목의 인덱스가 `select`입니다.
`maxOffset()`은 `max(0, 항목 수 − 가시 행 수)`로 계산하므로 이 예제의 범위는 0~29입니다.

| 현재 `offset` | 휠 요청 | 반영한 행 수 | 결과 | 보이는 항목 번호 |
| --- | --- | --- | --- | --- |
| 0 | 위로 3행 | 0 | 0 | 01~07 |
| 0 | 아래로 3행 | +3 | 3 | 04~10 |
| 28 | 아래로 3행 | +1 | 29 | 30~36 |

[setOffset()](../../../libex2/exux/exlistview.cpp)은 값이 바뀔 때만 [updateRows()](../../../libex2/exux/exlistview.cpp)를 호출합니다.
행 위젯 일곱 개를 재사용하고, 각 행의 데이터 인덱스를 `offset + 행 번호`로 정합니다. 여기서 행 번호는 0부터 시작합니다.
행과 스크롤 트랙에 `damage()`를 요청해 다음 그리기에서 반영합니다.
휠을 굴려도 `select`는 변하지 않으며 [선택 변경 알림](../../../libex2/exux/exlistview.cpp)도 발생하지 않습니다.

## 5. 실습으로 휠 동작 검증하기

### 화면에서 확인하기

Linux x86-64의 X11 세션에서 `extk-1.2/appdemo2/`로 이동한 뒤 다음 명령을 실행해주세요.

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

앱에서 [F4](../../../appdemo2/src/view/wndmain.cpp)를 누르거나 `list` 명령을 보내주세요. 아래 화면은 800×480 윈도우에서
야간 스킨과 한국어를 적용한 예입니다. 영어 설정에서도 항목 번호와 이동량은 같습니다.

![리스트뷰 데모를 처음 열었을 때 01 시스템 정보부터 07 시간대 선택까지 보이고 선택한 항목은 없습니다.](img/appdemo2-10-02-list-before.png)

첫 화면에서 `offset=0`이고 `select=-1`입니다. 오른쪽의 스크롤 손잡이는 트랙 맨 위에 있습니다.
리스트뷰에서 글자가 표시된 행에 포인터를 놓고 아래로 한 눈금 굴려주세요.

![아래로 한 눈금 굴린 뒤 04 화면 회전부터 10 유선 LAN 주소까지 보이고 선택 없음 상태가 유지됩니다.](img/appdemo2-10-03-list-after.png)

첫 행이 **04 화면 회전**으로 바뀌고 스크롤 손잡이가 아래로 이동합니다. 안내 줄은 여전히 **36개 항목, 선택 없음**입니다.
이제 제목 위로 포인터를 옮겨 휠을 굴려주세요. 첫 행은 04로 유지됩니다. 다시 리스트뷰 안에서 위로 한 눈금 굴리면 01로 돌아옵니다.

### Linux X11에서 마우스 없이 재생하기

다음 예제는 새 실습 디렉터리에서 기본 크기 800×480으로 시작합니다.
첫 입력은 `VK_F4`의 [10진수 값 115](../../../libex2/extk/exmessage.h)이고, 두 번째 입력은 720 ms 뒤
윈도우 좌표 `(360, 200)`에서 아래로 3행 이동하는 `wheel`입니다.

```sh
(
    run_dir=$(mktemp -d ./wheel-run.XXXXXX) || exit 1
    cd "$run_dir" || exit 1
    cat > wheel.inputs <<'EVENTS'
appdemo2-input-v1
0 key_down 115 0 0 0 0
720 wheel 0 3 360 200 0
EVENTS
    printf '%s\n' 'dp msg 0' 'dp cbtrk 0' 'dp evt 0' |
        ../../out/dbg/appdemo2_x11_x64_a.bin --replay wheel.inputs
)
```

재생이 끝나면 리스트뷰의 첫 행과 다음 로그를 확인해주세요. 시간과 스레드 이름 등의 접두어는 생략했습니다.

```text
message: WM_APP_LIST_WHEEL (0x8002) wParam=0x0 lParam=0x3
setOffset: off=3 clamped=3 cur=0 max=29
```

`lParam=0x3`은 아래로 세 행 이동하라는 요청입니다. 디버그 빌드에서 `dp evt 0`으로 확인한 `cur=0`은 이동 전 오프셋이고 `clamped=3`은 이동 후 오프셋입니다. 화면에서 첫 행이 04로 바뀌었는지 확인해주세요.
확인 후 Esc를 두 번 눌러 리스트뷰 팝업과 앱을 차례대로 닫아주세요.

이 재생은 변환을 마친 `WM_APP_LIST_WHEEL`을 [재생 타이머](../../../appdemo2/src/inputrecording.cpp)가 직접 발행합니다.
X11의 버튼 번호 변환을 검증하려면 앞의 실제 마우스 실습도 진행해주세요.

### 로그로 처리 지점 구분하기

| 확인하려는 지점 | 명령 | 기대 결과 |
| --- | --- | --- |
| X11에서 앱 전용 메시지 배달 | `dp msg 0` | 아래로 한 눈금에서 `WM_APP_LIST_WHEEL`과 `lParam=0x3` |
| 윈도우 필터와 리스트뷰 데모의 휠 처리기 호출 | `dp cbtrk 0` | `WndMain::onFilter`와 `WgtListPopup::onWheel`에 `WM_APP_LIST_WHEEL`이 표시됩니다. |

[명령 보내는 방법과 로그 설정](appdemo2-09.md)을 참고해 사용 전 `dp`로 기존 값을 확인하고 실습 후 복원해주세요.

## 6. 윈도우 크기 변경과 화면 노출 처리하기

X11에서 윈도우 가장자리를 끌면 짧은 시간에 여러 크기 통지가 도착할 수 있습니다.
[WatchGui::on_x11()](../../../appdemo2/src/watch.cpp)은 `ConfigureNotify`와 `Expose`에서 마지막 통지를 서로 다른 방법으로 판단합니다.

| 대기 중인 X11 통지 | 윈도우에 보내는 메시지 |
| --- | --- |
| 같은 윈도우의 `ConfigureNotify`가 800×480, 840×500, 900×540 순으로 이어집니다. | `XPeekEvent()`로 다음 통지를 확인하며 같은 윈도우의 크기 통지만 연달아 꺼냅니다. 마지막 크기 900×540을 `WM_SIZE`의 `sz`에 담아 한 번 보냅니다. |
| 800×480과 900×540 사이에 다른 종류의 이벤트나 다른 윈도우의 통지가 있습니다. | 첫 번째 크기에서 묶음을 끝내고 `WM_SIZE`를 보냅니다. 뒤의 크기 통지는 그 차례가 오면 따로 처리합니다. |
| `Expose`의 `count`가 2, 1, 0 순으로 들어옵니다. | `count == 0`인 마지막 통지에서만 `WM_PAINT`를 보냅니다. |

[X11 윈도우 설정 필터](../../../appdemo2/src/watch.cpp)는 `WM_CREATE`에서 크기 통지 마스크와 최소 크기 힌트 640×360을 설정한 뒤 `Ex_Remove`로 자신을 제거합니다.
마지막 통지에서 너비나 높이가 최솟값보다 작으면 `WM_SIZE`를 보내지 않고 부족한 축만 늘려 `XResizeWindow()`로 요청합니다.
예를 들어 620×480이면 640×480을 요청합니다. 직전 요청과 같은 크기는 다시 요청하지 않습니다.
최소 크기를 만족하는 통지가 오면 이전 요청을 지우고 실제 크기를 전달합니다.

`WM_SIZE`를 받은 뒤 [버퍼를 교체하고 위젯을 다시 배치하는 과정](appdemo2-04.md#실행-환경별-크기-변경)은 04편에서 확인하면 됩니다. `WM_PAINT`를 받은 뒤 [프레임을 다시 전송하는 과정](appdemo2-06.md#윈도우가-가려졌다가-드러나거나-크기가-바뀌면)은 06편에서 확인하면 됩니다.

## 7. Linux fb0 터치 보고가 누락되었을 때

![evdev 축과 접촉 상태를 SYN_REPORT에서 반영하고 SYN_DROPPED에서 누름을 취소한 뒤 축을 다시 읽는 상태 전이](img/appdemo2-10-04-touch.svg)

터치 장치는 바뀐 축만 보고할 수 있습니다. 손가락을 떼는 순간에는 좌표가 오지 않을 수도 있습니다.
[WatchGui::on_ev2dev()](../../../appdemo2/src/watch.cpp)는 여러 번의 읽기에 걸쳐 좌표와 접촉 상태를 보관하고
`SYN_REPORT`에서 마지막으로 보고한 상태와 비교합니다.

| 수신한 이벤트 | 보관하거나 비교하는 값 | GUI에 전달하는 동작 |
| --- | --- | --- |
| `EV_ABS` | 현재 축의 `touch_pos.x` 또는 `touch_pos.y`를 갱신합니다. | 다음 보고 경계까지 대기 |
| `BTN_TOUCH` | `touch_down`을 갱신합니다. | 다음 보고 경계까지 대기 |
| `SYN_REPORT`에서 접촉이 바뀜 | `touch_down`과 `reported_touch_down`을 비교합니다. | `WM_LBUTTONDOWN` 또는 `WM_LBUTTONUP` |
| `SYN_REPORT`에서 좌표만 바뀜 | 마지막으로 보고한 좌표와 비교합니다. | `WM_MOUSEMOVE` |
| `SYN_DROPPED` | 전달했던 누름을 취소하고 `touch_sync_lost`를 설정합니다. | 필요한 경우 취소 플래그를 넣은 뗌 |
| 동기화 복구 중 첫 `SYN_REPORT` | 두 축을 다시 읽고 성공한 경우 기준 좌표를 갱신합니다. | 새 누름을 기다림 |

[장치 초기화](../../../appdemo2/src/watch.cpp)는 `ABS_X`·`ABS_Y`를 먼저 조회하고 필요하면 `ABS_MT_POSITION_X`·`ABS_MT_POSITION_Y`를 사용합니다.
이 예제는 한 좌표와 한 접촉 상태를 추적합니다.
[EmitTouchEvent()](../../../appdemo2/src/message.cpp)는 `TouchCalib()`에서 물리 좌표를 회전에 맞춰 논리 좌표로 바꾼 뒤 이동 병합을 끄고 전송합니다.

[취소 함수](../../../appdemo2/src/message.cpp)는 다음과 같이 화면 밖 좌표와 플래그를 함께 보냅니다.

```cpp
ExMsg em(None, WM_LBUTTONUP);
em.pt.set(-1, -1);
em.flag = PTR_CANCELLED;
return queue_pointer_event(em, false);
```

[기본 버튼 처리](../../../libex2/extk/exwproc.cpp)는 반복 타이머를 멈추고 누름 상태를 해제합니다. `PTR_CANCELLED`에 해당하는 `Ex_PtrCancelled` 플래그가 있으면 최종 클릭 콜백을 호출하지 않습니다.
[팝업 드래그](../../../appdemo2/src/view/popupdrag.cpp)는 `PTR_CANCELLED`를 보고 패널을 그 좌표로 옮기지 않고 캡처를 해제합니다.
장치 읽기가 끊겼을 때는 [진행 중인 터치를 취소](../../../appdemo2/src/watch.cpp)한 뒤 그 장치를 감시 목록에서 제거합니다.

## 8. 합성 Tab과 Space를 구분하는 이유

실제 Shift 키를 누르지 않아도 `key shift+tab`으로 Shift+Tab을 보낼 수 있습니다.
[`key` 명령 처리기](../../../appdemo2/src/appdemo2.cpp#L336-L345)는 스크립트가 지정한 Shift 상태를 `lParam`에 담습니다.
Linux에서는 `WM_KEYDOWN`을, Windows에서는 `WM_APP_KEYDOWN`을 보냅니다.
Windows에서는 앱이 `normalizeInput()` 필터를 [우선순위 0으로 등록합니다](../../../appdemo2/src/view/wndmain.cpp#L774-L776).
[이 필터](../../../appdemo2/src/view/wndmain.cpp#L363-L370)는 `WM_APP_KEYDOWN`을 `WM_KEYDOWN`으로 바꾸면서 `lParam`의 Shift 상태를 유지합니다.

| 입력 | 메시지 |
| --- | --- |
| `key shift+tab` | `WM_KEYDOWN`의 `lParam`에 `KEY_MOD_SHIFT`를 넣습니다. |
| `key space` | `WM_KEYDOWN` 뒤에 공백 `WM_CHAR`를 한 번 더 보냅니다. |
| 실제 Shift+Tab | X11에서는 `ShiftMask`와 `XK_ISO_Left_Tab`을 검사하고 Windows에서는 `GetKeyState(VK_SHIFT)`로 확인합니다. |

이름을 편집할 때는 이름 필드에 포커스가 있어야 공백이 입력됩니다. 버튼에 포커스가 있으면 [편집기](../../../appdemo2/src/view/wgtuseredit.cpp)가 [ExDialog::onKeyDown()](../../../libex2/exux/exdialog.cpp)에 키를 넘겨 그 버튼을 활성화합니다.
버튼 동작으로 포커스가 바뀌면 [윈도우 필터](../../../appdemo2/src/view/wndmain.cpp)가 키를 눌렀을 때의 `spaceOwner`와 현재 포커스를 비교해 뒤따르는 공백이 새 입력란에 들어가지 않도록 합니다.

새 처리기를 추가했다면 **입력 좌표의 기준**, **메시지에 담는 값**, **처리 후 반환할 플래그**를 함께 확인해주세요.
화면이 움직이지 않아도 반환값과 로그를 보면 이벤트를 정상적으로 소비했는지 알 수 있습니다.

## 마치며

입력 단계에서 휠 이동량을 행 수로 바꾸면 리스트뷰는 X11과 Windows, 입력 재생에 같은 스크롤 처리기를 쓸 수 있습니다.
첫 행과 선택한 항목을 따로 확인하면 스크롤할 때 선택 상태가 유지되는지 검증할 수 있습니다.
다음 글에서는 지금까지 살펴본 동작을 검증하고 성능을 측정하는 방법을 살펴봅니다.
읽어 주셔서 감사합니다.

[이전 · 명령과 입력 자동화](appdemo2-09.md) · [목차](appdemo2-02.md#목차) · [다음 · 동작 검증과 성능 분석](appdemo2-11.md)
