# 특수 이벤트 처리기

목록 휠은 이벤트 처리기를 어디에 연결할지 보여주는 사례다. Windows에서는 창에 들어온
`WM_MOUSEWHEEL`을 앱 전용 필터가 받는다. Linux X11에서는 GUI 이벤트 루프의 X11 연결에
등록하는 메시지 처리기를 libex2의 기본 예제에서 앱 전용 버전으로 교체한다.

## Windows · 창 필터에 커스텀 핸들러 등록

`WndMain::start()`에서 `addFilter(this, &WndMain::onWindowsWheel, 4U)`로 커스텀
핸들러를 등록한다. libex2의 `DefWndProc()`는 `ProcWndEvent()`와 창 핸들러를 호출하기
전에 필터를 순회한다. 이 순서에서 앱 전용 필터가 네이티브 `WM_MOUSEWHEEL`을 받아
목록 팝업에 전달한다. 팝업이 메시지를 소비하면 `Ex_Break`로 처리를 끝낸다.
그 밖의 경우에는 `Ex_Continue`로 배달을 이어간다.
[Windows 필터 등록](../src/view/wndmain.cpp#L639) · [libex2 메시지 배달 순서](../../libex2/exwproc.cpp#L444)

## Linux X11 · 이벤트 루프에서 메시지 처리기 교체

libex2의 `ExApp::initX11()`은 X11 연결을 연다. 기본 예제 처리기 `onXeventSample()`의
`ioAdd()` 등록은 `#if 0`으로 비활성화되어 있다. appdemo2는 메인 창을 만든 뒤
`ExMainLoop()`에 들어가기 전에 `WatchApp::startX11Events()`를 호출한다. 여기서
`ConnectionNumber()`로 얻은 X11 연결 파일 디스크립터를
`ioAdd(this, &WatchApp::on_x11, fd)`로 GUI watch에 등록한다. 등록 직후에는
`on_x11()`을 한 번 호출해 Xlib에 대기 중인 이벤트도 읽는다. 이후 `on_x11()`이 발행한
`ExMsg`를 GUI 루프가 꺼내 창 필터에 전달한다.
[기본 예제 등록](../../libex2/exapp.cpp#L306) · [메인 창 등록 순서](../src/appdemo2.cpp#L485) · [앱 전용 처리기 등록](../src/watch.cpp#L383)

기본 예제는 X11의 버튼 누름과 뗌을 왼쪽 버튼 메시지로 매핑한다. 앱 전용 처리기는
`Button1`과 `Button4`·`Button5`를 구분해 휠을 `WM_APP_LIST_WHEEL`로 발행한다.
[기본 예제의 버튼 처리](../../libex2/exapp.cpp#L370) · [앱의 X11 휠 변환](../src/watch.cpp#L272)

## 목록의 마우스 휠

```mermaid
flowchart LR
    X11["X11 Button4·Button5 누름"] --> XWheel["ioAdd로 등록한 on_x11이 WM_APP_LIST_WHEEL 발행"]
    XWheel --> Main["WndMain::onFilter"]
    Win["Win32 WM_MOUSEWHEEL"] --> WinFilter["addFilter로 등록한 onWindowsWheel에서 좌표 변환"]
    Main --> List["dispatchListWheel로 표시 중인 목록 선택"]
    WinFilter --> List
    List --> Scroll["WgtList::scrollWheel에서 위치 확인 후 행 이동"]
```

- **Linux X11** — `WM_APP_LIST_WHEEL`의 `pt`에는 X11 창 기준 좌표가 들어간다.
  `lParam`은 위로 `-3`행 또는 아래로 `+3`행을 나타낸다. `WndMain::onFilter()`가 이 메시지를
  목록에 전달한다.
  [X11 휠 변환](../src/watch.cpp#L272) · [메인 필터](../src/view/wndmain.cpp#L316)
- **Windows** — `onWindowsWheel()`은 `GET_X_LPARAM()`과 `GET_Y_LPARAM()`으로
  `lParam`의 부호 있는 화면 좌표를 꺼낸다. `ScreenToClient()`로 변환한 창 기준 좌표를
  메시지 복사본의 `pt`에 넣는다. 목록 팝업이 메시지를 소비하면 `lResult`에 `0`을 기록한다.
  [Windows 휠 필터](../src/view/wndmain.cpp#L266)

두 경로 모두 목록 영역 안에서만 스크롤 오프셋을 바꾼다. 사용자 편집창이 열린 동안에는
뒤쪽 사용자 목록에 휠을 전달하지 않는다. Windows 목록은 `wParam`의 상위 16비트에 담긴
부호 있는 델타를 누적한다. `WHEEL_DELTA`에 해당하는 `120` 단위가 모이면 한 눈금당 3행을
이동하며, 양의 델타는 위쪽으로 이동한다. 오프셋 범위는 현재 목록의 길이로 제한한다.
[목록 선택](../src/view/wndmain.cpp#L254) · [오프셋 계산](../src/view/wgtlist.cpp#L485)

## 창 크기 변경과 화면 노출

| 환경 | 이벤트와 처리 경로 |
| --- | --- |
| Linux X11 | `ConfigureNotify`가 연속으로 오면 같은 창의 최신 크기를 취한다. 최소 크기보다 작으면 X 서버에 조정을 요청하고, 유효한 크기는 `ExMsg::sz`에 넣어 `WM_SIZE`를 발행한다. `LcdOut::onSize()`가 새 위젯 캔버스와 X11 출력 이미지를 준비한 뒤 배치와 전체 갱신을 예약한다. [X11 크기 통지](../src/watch.cpp#L303) · [X11 크기 필터](../src/lcdout.cpp#L173) |
| Windows | `DefWndProc()`가 네이티브 `WM_SIZE`의 크기를 `ExMsg::sz`에 넣는다. `LcdOut::onSize()`는 `SIZE_MINIMIZED`에서 기존 캔버스를 보존한다. 그 밖의 크기 변경에서는 새 위젯 캔버스를 확보한 뒤 교체하고, 배치와 전체 갱신을 예약한다. 화면 전송은 libex2의 GDI 경로에서 맡는다. [크기 전달](../../libex2/exwproc.cpp#L438) · [Windows 크기 필터](../src/lcdout.cpp#L490) · [Windows 출력](../src/lcdout.cpp#L537) |

두 크기 필터는 `WM_SIZE`를 처리하면 `Ex_Break`를 반환한다. X11의 창 설정 필터는
`WM_CREATE`에서 크기 통지 마스크와 최소 크기 힌트를 설정한 뒤 `Ex_Remove`로 자신을
제거한다. [X11 창 설정 필터](../src/watch.cpp#L353)

Linux X11은 마지막 `Expose`에서 `WM_PAINT`를 발행한다. 프레임이 준비되었으면
`LcdOut::onPaint()`가 마지막 출력 이미지를 다시 전송하고, 첫 프레임이 필요하면 일반
flush 경로에서 그린다. [Expose 변환](../src/watch.cpp#L298) · [X11 재전송](../src/lcdout.cpp#L71)

Windows의 `WM_PAINT`는 libex2의 기본 그리기 함수 `ExWindow::onWmPaint()`로 이어진다.
이 함수는 `BeginPaint()`와 `EndPaint()` 사이에서 캔버스를 GDI로 전송한다.
[기본 메시지 처리](../../libex2/exwproc.cpp#L69) · [Windows 다시 그리기](../../libex2/exwindow.cpp#L408)

## 장치 입력과 합성 키의 예외 처리

### Linux fb0 터치 보고 누락

evdev 콜백은 축 좌표와 `BTN_TOUCH`를 보관하고 `SYN_REPORT`에서 누름·이동·뗌을
발행한다. `SYN_DROPPED`가 오면 진행 중인 터치에 대해 창 밖 좌표와 `PTR_CANCELLED`를
담은 `WM_LBUTTONUP`을 발행한다. 이 뗌은 누름과 반복 입력을 정리한다. 다음 `SYN_REPORT`에서
장치의 축 값을 다시 읽고 새 누름을 기다린다. 장치 읽기가 중단된 경우에는 진행 중인 터치를
취소한 뒤 해당 장치를 감시 목록에서 제거한다.
[evdev 처리](../src/watch.cpp#L446) · [취소 메시지](../src/message.cpp#L227) · [버튼 뗌 처리](../../libex2/exwproc.cpp#L233)

### Linux와 Windows의 합성 Tab·Space

`key shift+tab`은 `KEY_MOD_SHIFT`를 담아 전달한다. Linux의 `key` 명령은 `WM_KEYDOWN`을
보낸다. Windows에서 명령으로 보낸 Tab과 Space는 `WM_APP_KEYDOWN`을 써서 앱이 전달한
보조키 값을 사용하고, `key space`는 공백 `WM_CHAR`를 한 번 따로 보낸다. 실제 Windows
키보드의 `WM_KEYDOWN`에서는 `WndMain::onFilter()`가 `GetKeyState(VK_SHIFT)`로 Shift 상태를
읽는다. [합성 키 발행](../src/appdemo2.cpp#L265) · [키 필터](../src/view/wndmain.cpp#L323)

## 휠 동작 확인

앱에서 `F4`를 누르거나 `list` 명령을 보내 목록 데모를 연다. 첫 행이 `01`일 때 목록
위에서 아래로 한 눈금 굴리면 `04`부터 표시된다. 목록 밖에서 굴릴 때는 첫 행이 유지된다.

- Linux X11에서 `dp msg 0`을 설정하면 `WM_APP_LIST_WHEEL`이 표시된다. 아래로 한 눈금 굴린 입력의 `lParam`은 `0x3`이다.
- Windows에서 `dp cbtrk 0`을 설정하면 `WndMain::onWindowsWheel`과 목록 콜백에 전달된 `WM_MOUSEWHEEL`이 표시된다.
- 두 환경의 Debug 빌드에서 `dp evt 0`을 설정하면 첫 눈금의 `WgtList::setOffset()` 로그에서 `clamped=3 cur=0`을 확인할 수 있다.

[목록 열기](../src/view/wndmain.cpp#L384) · [오프셋 로그](../src/view/wgtlist.cpp#L472) · [명령 보내는 방법](07-command-automation.md)

[유형별 문서 목록](README.md) · [필터와 모달](06-filters-and-modals.md)
