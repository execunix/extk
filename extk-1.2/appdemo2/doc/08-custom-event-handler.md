# 특수 이벤트 처리기

리스트뷰 데모에서 행 위에 포인터를 놓고 휠을 아래로 한 눈금 굴리면 첫 행이 **01에서 04로** 바뀝니다.
Linux X11은 버튼 번호로, Windows는 부호가 있는 이동량으로 이 동작을 알려 줍니다.
두 환경에서 좌표를 맞추고 스크롤할 행을 계산한 뒤 **어떤 위젯이 이 이벤트를 처리할지** 결정하는 과정을 살펴보겠습니다.

## 1. 이벤트 처리기 등록 위치 고르기

![X11의 Button4·Button5와 Windows의 WM_MOUSEWHEEL이 플랫폼별 처리기를 거쳐 같은 리스트뷰 스크롤 함수에 도착하는 경로](img/08-01-wheel.svg)

X11에서는 연결에서 이벤트를 읽는 시점에 휠과 왼쪽 버튼을 구분해야 합니다.
Windows에서는 운영체제가 이미 휠을 구분해 주므로 창에 들어온 메시지를 필터에서 검사합니다.
두 경로가 합쳐지는 곳은 [WndMain::dispatchListWheel()](../src/view/wndmain.cpp#L254)입니다.

| 비교 항목 | Linux X11 | Windows |
| --- | --- | --- |
| 등록할 곳 | `WatchApp::startX11Events()`의 `ioAdd()` | `WndMain::start()`의 `addFilter()` |
| 입력을 처음 보는 함수 | `WatchApp::on_x11()` | `WndMain::onWindowsWheel()` |
| 위로 한 눈금 | `Button4` 누름 → −3행 | 휠 델타 +120 → −3행 |
| 아래로 한 눈금 | `Button5` 누름 → +3행 | 휠 델타 −120 → +3행 |
| 좌표 | `XButtonEvent::x`와 `y`가 이미 창 기준 | 부호 있는 화면 좌표를 `ScreenToClient()`로 변환 |
| 리스트뷰에 전달하는 값 | `WM_APP_LIST_WHEEL`의 `lParam`에 행 수 | `WM_MOUSEWHEEL`의 `wParam` 상위 16비트에 휠 델타 |
| 공통 처리 | `message.pt`로 영역 확인 후 `scrollWheel()`에서 행 이동 | 같은 영역 검사와 행 이동에 부분 눈금 누적을 추가 |

새 입력을 연결할 때는 이미 창 메시지로 구분할 수 있는지 먼저 확인하세요.
원시 이벤트에서 정보가 사라진다면 `ioAdd()`로 등록한 장치 콜백에서 변환합니다.
창 메시지에 필요한 정보가 남아 있으면 필터에서 검사할 수 있습니다.

## 2. Linux X11에서 휠을 별도 메시지로 만들기

### X11 연결에 앱 전용 처리기 등록하기

[ExApp::initX11()](../../libex2/exapp.cpp#L306)은 X 서버에 연결하지만 기본 예제인 `onXeventSample()`을
등록하는 코드는 `#if 0`으로 꺼져 있습니다. appdemo2는 [메인 창을 등록](../src/appdemo2.cpp#L485)한 뒤
[WatchApp::startX11Events()](../src/watch.cpp#L383)에서 직접 콜백을 연결합니다.

```cpp
const int32 fd = ConnectionNumber(ExApp::x11.display);
if (!ioAdd(this, &WatchApp::on_x11, fd)) {
    dprint1("%s: cannot register X11 fd %d\n", _func_, fd);
    return false;
}
```

등록 직후 `on_x11(nullptr)`을 한 번 호출합니다. 창 생성 중에 Xlib가 읽어 놓은 이벤트는 파일 디스크립터에서
읽기 가능 통지가 다시 오지 않아도 처리해야 합니다. 같은 이유로 [X11 화면 전송](../src/lcdout.cpp#L54)을 마친 뒤에도
[drainBufferedX11Events()](../src/watch.cpp#L405)가 Xlib에 남은 이벤트를 확인합니다.

### 버튼 번호와 누름·뗌 구분하기

[기본 예제](../../libex2/exapp.cpp#L370)는 버튼 번호를 구분하지 않고 누름과 뗌을 왼쪽 버튼 메시지로 보냅니다.
이렇게 변환한 뒤에는 필터에서 원래 휠 입력이었는지 알기 어렵습니다.
[appdemo2의 처리기](../src/watch.cpp#L272)는 `Button1`일 때만 왼쪽 버튼을 발행하고,
`Button4` 또는 `Button5`의 **누름**에서 다음 코드를 실행합니다.

```cpp
const int64 rows = event.xbutton.button == Button4 ? -3LL : 3LL;
ExMsg message(window, WM_APP_LIST_WHEEL, 0U, rows);
message.pt = ExPoint(event.xbutton.x, event.xbutton.y);
(void)ExEmitMessage(&message);
```

휠의 뗌은 무시하므로 같은 눈금을 두 번 세지 않습니다.
[WM_APP_LIST_WHEEL](../src/message.h#L28)은 `pt`에 창 기준 좌표를, `lParam`에 부호 있는 행 수를 담습니다.
[WndMain::onFilter()](../src/view/wndmain.cpp#L316)가 이 메시지를 받아 표시 중인 리스트뷰에 전달하고 `Ex_Break`를 반환합니다.

## 3. Windows에서 창 필터로 휠 받기

[WndMain::start()](../src/view/wndmain.cpp#L639)에서 `addFilter(this, &WndMain::onWindowsWheel, 4U)`로
휠 필터를 등록합니다. `4U`는 필터의 우선순위입니다.
[DefWndProc()](../../libex2/exwproc.cpp#L444)는 필터, `ProcWndEvent()`, 창 핸들러 순으로 진행합니다.
따라서 필터가 `Ex_Break`를 반환하면 뒤 단계는 같은 메시지를 다시 처리하지 않습니다.
[메시지 필터와 모달 팝업](06-filters-and-modals.md)에서 다른 필터와의 호출 순서를 확인할 수 있습니다.

### 화면 좌표를 창 좌표로 변환하기

[onWindowsWheel()](../src/view/wndmain.cpp#L266)은 `WM_MOUSEWHEEL`을 받으면 다음과 같이 처리합니다.

```cpp
const LPARAM position = static_cast<LPARAM>(event->lParam);
POINT point{GET_X_LPARAM(position), GET_Y_LPARAM(position)};
if (!ScreenToClient(window->getHwnd(), &point)) {
    return Ex_Continue;
}
ExMsg wheel(*event);
wheel.pt.set(point.x, point.y);
```

1. `GET_X_LPARAM()`과 `GET_Y_LPARAM()`은 음수일 수도 있는 화면 좌표를 부호 있는 값으로 읽습니다.
2. `ScreenToClient()`가 창의 클라이언트 영역 왼쪽 위를 원점으로 좌표를 바꿉니다. 예를 들어 창 원점이 화면의 `(100, 80)`이면 화면 좌표 `(460, 280)`은 창 좌표 `(360, 200)`이 됩니다.
3. 복사본 `wheel`의 `pt`에 변환 결과를 넣습니다. 리스트뷰 팝업이 휠 입력을 처리하면 원래 메시지의 `lResult`를 `0`으로 설정하고 `Ex_Break`를 반환합니다. 좌표 변환에 실패하거나 대상이 처리하지 않으면 `Ex_Continue`를 반환합니다.

### 반 눈금씩 들어오는 입력 합치기

[WgtList::scrollWheel()](../src/view/wgtlist.cpp#L485)은 포인터가 리스트뷰 안에 있을 때 Windows 휠 델타를 누적합니다.

```cpp
const int32 delta = wheel_delta + GET_WHEEL_DELTA_WPARAM(message.wParam);
wheel_delta = delta % WHEEL_DELTA;
rows = -3 * (delta / WHEEL_DELTA);
```

한 눈금인 `WHEEL_DELTA`는 120입니다. 정수 나눗셈의 몫으로 행 수를 정하고 나머지를 다음 입력에 더합니다.
다음 표는 `offset=0`이고 남은 델타가 0일 때부터 순서대로 입력한 결과입니다.

| 입력 델타 | 누적 델타 | 이번에 이동할 행 | 남은 델타 | 새 `offset` |
| --- | --- | --- | --- | --- |
| −60 | −60 | 0 | −60 | 0 |
| −60 | −120 | +3 | 0 | 3 |
| −180 | −180 | +3 | −60 | 6 |
| +60 | 0 | 0 | 0 | 6 |
| +120 | +120 | −3 | 0 | 3 |

리스트뷰 밖에서 휠 입력이 들어오거나 [setItems()](../src/view/wgtlist.cpp#L435)로 리스트뷰에 표시할 항목을 바꾸면
남은 델타를 0으로 초기화합니다. 포인터를 밖으로 옮기기만 하면 휠 처리기는 호출되지 않습니다.

## 4. 스크롤 대상과 이벤트 소비 구분하기

[dispatchListWheel()](../src/view/wndmain.cpp#L254)은 사용자 리스트뷰가 열려 있고 그 위에 편집창이 없으면 해당 팝업에 휠 입력을 전달합니다.
그 외에는 리스트뷰 데모가 열려 있는지 확인합니다. 두 팝업은 [같은 스크롤 함수](../src/view/wgtlist.cpp#L485)를 사용하지만
포인터가 리스트뷰 바깥에 있을 때는 반환값이 다릅니다.

| 상황 | 화면 변화 | X11의 `onFilter()` | Windows의 `onWindowsWheel()` |
| --- | --- | --- | --- |
| 리스트뷰 데모의 행 위에서 아래로 한 눈금 | 범위 안에서 최대 3행 아래로 이동 | `Ex_Break` | `Ex_Break` |
| 리스트뷰 데모 팝업의 제목이나 확인 버튼 위 | 이동 없음 | `Ex_Break` | `Ex_Continue` |
| 활성 사용자 리스트뷰 팝업의 제목이나 저장 버튼 위 | 이동 없음 | `Ex_Break` | `Ex_Break` |
| 사용자 리스트뷰 위에 편집창이 열려 있음 | 뒤쪽 리스트뷰의 스크롤 위치 유지 | `Ex_Break` | `Ex_Continue` |
| 표시 중인 리스트뷰 없음 | 이동 없음 | `Ex_Break` | `Ex_Continue` |

[WgtListPopup::onWheel()](../src/view/wgtlistpopup.cpp#L218)은 `scrollWheel()`의 반환값을 그대로 돌려줍니다.
[WgtUserListPopup::onWheel()](../src/view/wgtuserlistpopup.cpp#L346)은 사용자 리스트뷰 팝업이 활성 상태라면
포인터가 리스트뷰 바깥에 있어도 휠 메시지를 소비합니다. X11의 앱 전용 메시지는 어느 경우에도 `onFilter()`에서 처리가 끝납니다.

### 첫 행을 바꾸고 선택은 그대로 두기

리스트뷰 데모에는 [36개 항목](../src/res.cpp#L106)이 있고 화면에는 [일곱 행](../src/view/wgtlist.h#L34)이 보입니다.
처음 표시할 데이터의 인덱스가 `offset`이고 사용자가 선택한 항목의 인덱스가 `select`입니다.
`maxOffset()`은 `max(0, 항목 수 − 가시 행 수)`로 계산하므로 이 예제의 범위는 0~29입니다.

| 현재 `offset` | 휠 요청 | 반영한 행 수 | 결과 | 보이는 항목 번호 |
| --- | --- | --- | --- | --- |
| 0 | 위로 3행 | 0 | 0 | 01~07 |
| 0 | 아래로 3행 | +3 | 3 | 04~10 |
| 28 | 아래로 3행 | +1 | 29 | 30~36 |

[setOffset()](../src/view/wgtlist.cpp#L472)은 값이 바뀐 경우에만 [updateRows()](../src/view/wgtlist.cpp#L402)를 호출합니다.
행 위젯 일곱 개를 재사용하고, 각 행의 데이터 인덱스를 `offset + 행 번호`로 정합니다. 여기서 행 번호는 0부터 시작합니다.
행과 스크롤 트랙에 `damage()`를 요청해 다음 그리기에서 반영합니다.
휠을 굴려도 `select`는 변하지 않으며 [선택 변경 알림](../src/view/wgtlist.cpp#L420)도 발생하지 않습니다.

## 5. 실습으로 휠 동작 검증하기

### 화면에서 확인하기

Linux x86-64의 X11 세션에서 `extk-1.2/appdemo2`로 이동한 뒤 다음 명령을 실행하세요.
Windows에서는 [Visual Studio 빌드 안내](../README.md#windows-빌드)를 따라 앱을 시작하면 됩니다.

```sh
make CONF_X11=y -j"$(nproc)"
../out/appdemo2_x11_x64.bin
```

앱에서 [F4](../src/view/wndmain.cpp#L384)를 누르거나 `list` 명령을 보내세요. 아래 화면은 800×480 창에서
야간 스킨과 한국어를 적용한 예입니다. 영어 설정에서도 항목 번호와 이동량은 같습니다.

![리스트뷰 데모를 처음 열었을 때 01 시스템 정보부터 07 시간대 선택까지 보이고 선택한 항목은 없습니다.](img/08-02-list-before.png)

첫 화면에서 `offset=0`이고 `select=-1`입니다. 오른쪽의 스크롤 손잡이는 트랙 맨 위에 있습니다.
리스트뷰에서 글자가 표시된 행에 포인터를 놓고 아래로 한 눈금 굴리세요.

![아래로 한 눈금 굴린 뒤 04 화면 회전부터 10 유선 LAN 주소까지 보이고 선택 없음 상태가 유지됩니다.](img/08-03-list-after.png)

첫 행이 **04 화면 회전**으로 바뀌고 스크롤 손잡이가 아래로 이동합니다. 안내 줄은 여전히 **36개 항목, 선택 없음**입니다.
이제 제목 위로 포인터를 옮겨 휠을 굴리세요. 첫 행은 04로 유지됩니다. 다시 리스트뷰 안에서 위로 한 눈금 굴리면 01로 돌아옵니다.

### Linux X11에서 마우스 없이 재생하기

다음 예제는 새 실습 디렉터리에서 기본 크기 800×480으로 시작합니다.
첫 입력은 `VK_F4`의 [10진수 값 115](../../libex2/exmessage.h#L156)이고, 두 번째 입력은 720ms 뒤
창 좌표 `(360, 200)`에서 아래로 3행 이동하는 `wheel`입니다.

```sh
(
    run_dir=$(mktemp -d ./wheel-run.XXXXXX) || exit 1
    cd "$run_dir" || exit 1
    cat > wheel.inputs <<'EVENTS'
appdemo2-input-v1
0 key_down 115 0 0 0 0
720 wheel 0 3 360 200 0
EVENTS
    printf '%s\n' 'dp msg 0' 'dp evt 0' |
        ../../out/appdemo2_x11_x64.bin --replay wheel.inputs
)
```

재생이 끝나면 리스트뷰의 첫 행과 다음 로그를 확인하세요. 시간과 스레드 이름 등의 접두어는 생략했습니다.

```text
message: WM_APP_LIST_WHEEL (0x8002) wParam=0x0 lParam=0x3
setOffset: off=3 clamped=3 cur=0 max=29
```

첫 줄은 앱 전용 메시지의 이동량이 +3행임을 보여 줍니다. 둘째 줄의 `cur=0`은 [대입 전 오프셋](../src/view/wgtlist.cpp#L472)입니다.
`clamped=3`이 이 호출에서 적용할 값입니다. 확인 후 Esc를 두 번 눌러 리스트뷰 팝업과 앱을 차례대로 닫으세요.

이 재생은 변환을 마친 `WM_APP_LIST_WHEEL`을 [재생 타이머](../src/inputrecording.cpp#L193)가 직접 발행합니다.
X11의 버튼 번호 변환을 검증하려면 앞의 실제 마우스 실습도 진행하세요.

### 로그로 처리 지점 구분하기

| 확인하려는 지점 | 명령 | 기대 결과 |
| --- | --- | --- |
| X11에서 앱 전용 메시지 배달 | `dp msg 0` | 아래로 한 눈금에서 `WM_APP_LIST_WHEEL`과 `lParam=0x3` |
| Windows에서 창 필터와 리스트뷰 데모의 휠 처리기 호출 | `dp cbtrk 0` | `WndMain::onWindowsWheel`과 `WgtListPopup::onWheel`에 `WM_MOUSEWHEEL` 표시 |
| 두 환경의 Debug 빌드에서 오프셋 변경 | `dp evt 0` | 첫 아래 방향 눈금에서 `clamped=3 cur=0` |

[명령 보내는 방법과 로그 설정](07-command-automation.md)을 참고해 사용 전 `dp`로 기존 값을 확인하고 실습 후 복원하세요.
Windows 콜백 추적 중에는 휠 회전만 시험하세요. 자동 반복 콜백에서는 [원래 메시지의 수명](../src/view/wgtbutton.h#L31)이 끝날 수 있습니다.

## 6. 창 크기 변경과 화면 노출 처리하기

휠 처리기와 마찬가지로 창 크기 변경에서도 **입력 해석**과 **화면에 반영할 작업**을 나누어 볼 수 있습니다.
크기 변경 시 새 캔버스를 준비하고, 다른 창에 가려졌던 부분이 드러나면 이미 있는 내용을 다시 표시합니다.

| 상황 | Linux X11 | Windows |
| --- | --- | --- |
| 크기 통지 | [ConfigureNotify](../src/watch.cpp#L303)가 같은 창에서 연속되면 최신 크기를 취해 `WM_SIZE`의 `sz`로 넘깁니다. | [DefWndProc()](../../libex2/exwproc.cpp#L438)가 `WM_SIZE`의 `lParam`에서 너비와 높이를 꺼내 `sz`에 넣습니다. |
| 예외 처리 | 640×360보다 작은 축은 최소 크기로 다시 요청합니다. | `SIZE_MINIMIZED`일 때 기존 캔버스를 유지합니다. |
| 크기 적용 | [onSize()](../src/lcdout.cpp#L173)가 위젯 캔버스와 X11 출력 이미지를 교체합니다. | [onSize()](../src/lcdout.cpp#L490)가 위젯 캔버스를 교체하고 [GDI 전송](../src/lcdout.cpp#L537)을 준비합니다. |
| 다시 표시 | [Expose](../src/watch.cpp#L298)의 `count`가 0이면 `WM_PAINT`를 보냅니다. [onPaint()](../src/lcdout.cpp#L71)는 마지막 프레임을 다시 전송하거나 첫 프레임을 그립니다. | [기본 메시지 처리](../../libex2/exwproc.cpp#L69)를 거쳐 [onWmPaint()](../../libex2/exwindow.cpp#L408)가 `BeginPaint()`와 `EndPaint()` 사이에 캔버스를 전송합니다. |

[X11 창 설정 필터](../src/watch.cpp#L353)는 `WM_CREATE`에서 크기 통지 마스크와 최소 크기 힌트를 설정한 뒤
`Ex_Remove`로 자신을 제거합니다. 두 환경의 크기 필터는 `WM_SIZE`를 처리한 뒤 `Ex_Break`를 반환합니다.
새 버퍼 준비가 성공하면 창을 다시 배치하고 캔버스 전체를 갱신 대상으로 지정합니다.
[그리기와 부분 갱신](04-rendering-damage.md)에서 화면 전송 범위를 더 자세히 살펴볼 수 있습니다.

## 7. Linux fb0 터치 보고가 누락되었을 때

![evdev 축과 접촉 상태를 SYN_REPORT에서 반영하고 SYN_DROPPED에서 누름을 취소한 뒤 축을 다시 읽는 상태 전이](img/08-04-touch.svg)

터치 장치는 바뀐 축만 보고할 수 있습니다. 손가락을 떼는 순간에는 좌표가 오지 않을 수도 있습니다.
[WatchApp::on_ev2dev()](../src/watch.cpp#L446)는 여러 번의 읽기에 걸쳐 좌표와 접촉 상태를 보관하고
`SYN_REPORT`에서 마지막으로 보고한 상태와 비교합니다.

| 수신한 이벤트 | 보관하거나 비교하는 값 | GUI에 전달하는 동작 |
| --- | --- | --- |
| `EV_ABS` | 현재 축의 `touch_pos.x` 또는 `touch_pos.y`를 갱신합니다. | 다음 보고 경계까지 대기 |
| `BTN_TOUCH` | `touch_down`을 갱신합니다. | 다음 보고 경계까지 대기 |
| `SYN_REPORT`에서 접촉이 바뀜 | `touch_down`과 `reported_touch_down`을 비교합니다. | `WM_LBUTTONDOWN` 또는 `WM_LBUTTONUP` |
| `SYN_REPORT`에서 좌표만 바뀜 | 마지막으로 보고한 좌표와 비교합니다. | `WM_MOUSEMOVE` |
| `SYN_DROPPED` | 전달했던 누름을 취소하고 `touch_sync_lost`를 설정합니다. | 필요한 경우 취소 플래그를 넣은 뗌 |
| 동기화 복구 중 첫 `SYN_REPORT` | 두 축을 다시 읽고 성공한 경우 기준 좌표를 갱신합니다. | 새 누름을 기다림 |

[장치 초기화](../src/watch.cpp#L662)는 `ABS_X`·`ABS_Y`를 먼저 조회하고 필요하면 `ABS_MT_POSITION_X`·`ABS_MT_POSITION_Y`를 사용합니다.
이 예제는 한 좌표와 한 접촉 상태를 추적합니다.
[입력 발행](../src/message.cpp#L170) 시 큐에 메시지가 두 개보다 많이 쌓여 있으면 이동 이벤트를 생략할 수 있습니다.

[취소 함수](../src/message.cpp#L227)는 다음과 같이 화면 밖 좌표와 플래그를 함께 보냅니다.

```cpp
ExMsg em(None, WM_LBUTTONUP);
em.pt.set(-1, -1);
em.flag = PTR_CANCELLED;
return queue_pointer_event(em, false);
```

화면 밖에서 떼면 [기본 버튼 처리](../../libex2/exwproc.cpp#L233)가 반복 타이머와 누름 상태를 정리하면서 원래 버튼의 클릭을 피할 수 있습니다.
[팝업 드래그](../src/view/popupdrag.cpp#L128)는 `PTR_CANCELLED`를 보고 패널을 그 좌표로 옮기지 않고 캡처를 해제합니다.
장치 읽기가 끊겼을 때는 [진행 중인 터치를 취소](../src/watch.cpp#L422)한 뒤 해당 장치를 감시 목록에서 제거합니다.

## 8. 합성 Tab과 Space를 구분하는 이유

명령으로 `key shift+tab`을 보낼 때 실제 Shift 키는 눌려 있지 않을 수 있습니다.
앱은 [합성 키 발행](../src/appdemo2.cpp#L265)과 [창 키 필터](../src/view/wndmain.cpp#L323)에서
물리 키와 스크립트의 보조키 상태를 구별합니다.

| 입력 | Linux | Windows |
| --- | --- | --- |
| `key shift+tab` | `WM_KEYDOWN`의 `lParam`에 `KEY_MOD_SHIFT`를 넣습니다. | `WM_APP_KEYDOWN`의 `lParam`에 같은 값을 넣습니다. |
| `key space` | `WM_KEYDOWN` 뒤에 공백 `WM_CHAR`를 한 번 더 보냅니다. | `WM_APP_KEYDOWN` 뒤에 공백 `WM_CHAR`를 한 번 더 보냅니다. |
| 실제 Shift+Tab | X11 키 상태와 `XK_ISO_Left_Tab`을 검사합니다. | `WM_KEYDOWN`에서 `GetKeyState(VK_SHIFT)`를 읽습니다. |

Windows에서 합성 Tab과 Space는 별도 메시지로 보내므로 실제 키보드의 Shift 상태에 영향을 받지 않으며
공백 문자도 명령 코드에서 한 번만 발행합니다. 이름을 편집할 때는 [이름 필드가 포커스를 가질 때](../src/view/wgtuseredit.cpp#L626)만
공백이 입력됩니다. 다른 버튼에 포커스가 있으면 [키 처리기](../src/view/wgtuseredit.cpp#L569)가 그 버튼의 동작을 실행합니다.

새 처리기를 추가했다면 **입력 좌표의 기준**, **메시지에 담는 값**, **처리 후 반환할 플래그**를 함께 확인하세요.
화면이 움직이지 않은 경우에도 이벤트가 정상적으로 소비됐는지는 반환값과 로그에서 구분할 수 있습니다.

[이전 · 명령과 입력 자동화](07-command-automation.md) · [목차](README.md) · [다음 · 동작 검증과 성능 분석](09-behavior-and-performance.md)
