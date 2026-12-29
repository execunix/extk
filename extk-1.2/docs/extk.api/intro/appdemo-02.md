# [appdemo-02] 두 스레드의 시작과 종료

[English](en/appdemo-02.md)

[전체 목록](README.md) · 게시글 16 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=16) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-07.html) · [이전 글](appdemo-01.md) · [다음 글](appdemo-03.md)

## 개요

Linux 터미널에서 `enum`을 입력하면 메인 스레드가 읽은 명령을 GUI 스레드가 실행해 위젯 트리를 출력합니다. `halt`를 입력하면 GUI 스레드가 윈도우를 정리한 뒤 메인 스레드가 설정을 저장하고 종료합니다. 이 글에서는 두 스레드가 일을 나누는 방법과 시작부터 종료까지의 순서를 살펴봅니다. `Connect 4`를 누르면 통신용 작업 스레드가 하나 더 시작됩니다.

빌드와 조작 방법은 앞 글 [extk appdemo 예제 사용법](appdemo-01.md)에서, `ExWatch`의 루프와 잠금은 [ExWatch의 Windows와 Linux 이벤트 루프 및 동기화](libex2-03.md)에서 확인하면 됩니다.

**핵심 요약**

- 메인 스레드는 공통 I/O와 애니메이션 계산을 맡고 GUI 스레드는 윈도우 입력과 그리기를 처리합니다.
- 메인 스레드는 명령이 담긴 버퍼를 `gWatchGui.post()`로 넘깁니다. GUI 스레드가 처리를 마칠 때까지 같은 입력원에서 새 명령을 읽지 않습니다.
- GUI 스레드가 윈도우와 화면 장치를 정리하고 끝난 뒤에 메인 스레드가 공통 I/O와 리소스를 정리합니다.

**목차**

1. [소스 구성](#1-소스-구성)
2. [스레드별 역할](#2-스레드별-역할)
3. [시작 순서](#3-시작-순서)
4. [플랫폼별 감시 대상](#4-플랫폼별-감시-대상)
5. [명령 전달과 입력 감시 재개](#5-명령-전달과-입력-감시-재개)
6. [종료 순서](#6-종료-순서)

## 1. 소스 구성

| appdemo 기준 경로 | 역할 |
| --- | --- |
| `src/appdemo.cpp` | `main()`과 `wWinMain()`, `WatchApp::runApp()`과 `WatchGui::runGui()`의 시작과 종료 순서, 시그널 처리, 콘솔 명령, 콜백 API 시험 코드 |
| `src/watch.h`, `src/watch.cpp` | 공통 I/O와 GUI 입력을 담당하는 두 Watch, 화면 장치와 명령 FIFO, 별도 시험용 Watch |
| `src/lcdout.cpp` | 윈도우 캔버스를 실제 화면(X11 XImage 또는 fb0)으로 복사하는 `flushFunc` |
| `src/env.cpp` | `ex2demo.ini` 읽기와 저장 |
| `src/res.cpp` | 글꼴, 색상, 이미지, 문자열 리소스 |
| `src/wdmgr.cpp` | `/dev/watchdog`를 1초마다 갱신하는 타이머 |
| `src/message.h` | 앱 전용 `WM_COMMAND` 명령 번호 |
| `src/tools.cpp` | 보조 함수 |
| [`src/coretest.cpp`](../../../appdemo/src/coretest.cpp) | `appcore` 실행, 표준 입력으로 명령 전달, 표준 출력에서 시험 결과·포트·설정 확인, 자식 프로세스 종료 확인 |
| [`src/coreclient.h`](../../../appdemo/src/coreclient.h) | TCP 요청 전송과 응답 검증, 최근 응답 기록 |
| [`src/watchnet.h`](../../../appdemo/src/watchnet.h) | `Connect 4`로 시작하는 작업 스레드에서 네 TCP 소켓 감시와 전송 설정 변경 |
| `src/view/wndmain.cpp` | 메인 윈도우의 위젯 배치, 버튼, 드래그, 애니메이션, 백버퍼, 키보드 필터 |
| [`src/view/wndtitle.cpp`](../../../appdemo/src/view/wndtitle.cpp) | Windows와 X11에서 제목 위젯을 끌어 메인 윈도우 이동, 더블클릭으로 제목 표시줄과 테두리 전환 |
| `src/view/wgtmenu.cpp` | 메뉴바와 팝업 메뉴 위젯 |
| [`src/view/wgtsetup.cpp`](../../../appdemo/src/view/wgtsetup.cpp) | 모달 설정 대화상자, 첫 탭 `TCP`의 목표 전송률과 데이터 크기 조절 |
| [`src/view/wgtcoretest.cpp`](../../../appdemo/src/view/wgtcoretest.cpp) | appcore의 항목별 시험 결과와 합계를 보여 주는 비모달 위젯 |
| [`src/view/wgtchannels.cpp`](../../../appdemo/src/view/wgtchannels.cpp) | 서버 하나와 `WatchNet`의 시작과 종료, 채널별 터미널 배치와 갱신 |
| `src/view/wndtest.cpp` | 두 번째 윈도우 예제 |
| `res/` | 나눔 글꼴, 이미지 |

## 2. 스레드별 역할

![메인 스레드는 명령 입력과 애니메이션 계산을, GUI 스레드는 명령 실행과 그리기를 맡습니다. Connect 4를 누르면 WatchNet이 TCP 소켓 네 개를 감시하고 GUI 스레드가 터미널을 갱신합니다.](img/appdemo-02-01-watch-threads.svg)

GUI 모드에서는 [WatchApp과 WatchGui](../../../appdemo/src/watch.h)가 각각 메인 스레드와 GUI 스레드에서 실행됩니다. 메인 스레드의 Main Watch는 `gWatchApp`입니다. `ExApp::runGui()`가 시작한 GUI 스레드에서는 `gWatchGui`가 위젯 콜백과 그리기를 처리합니다.

| Watch | 실행 위치 | 역할 |
| --- | --- | --- |
| `gWatchApp` (Main) | 메인 스레드 | `APPDEMO_CORE`로 지정한 제목 위젯의 TCP 통신, `timerTest`, 글자, 메뉴 배경, 백버퍼와 왼쪽 패널의 애니메이션 계산, Linux의 표준 입력·FIFO·워치독, Windows의 이벤트와 디렉터리 변경 알림 |
| `gWatchGui` (Gui) | GUI 스레드 | 윈도우 메시지, X11 또는 터치 입력, 명령 처리, 위젯 콜백, 애니메이션 반영과 그리기, `appcore` 프로세스 관리와 터미널 갱신 |
| `gWatchDev`, `gWatchMap` (Dev, Map) | Linux의 [워치 시험](../../refdoc/ko/app/appdemo.md#watch-pilot)에서만 두 작업 스레드 시작 | 입력 8개의 처리를 두 작업 스레드에 나눠 응답 전달 시험 |
| `gWatchNet` (Net) | `Connect 4`를 눌렀을 때 시작하는 작업 스레드 하나 | `IoMux`에 소켓 네 개를 등록하고 채널마다 요청을 전송하고 응답을 검증합니다. |

GUI 스레드는 [CoreTest](../../../appdemo/src/coretest.cpp)로 `appcore`를 인자 없이 실행합니다. 자식마다 표준 입력과 표준 출력에 전용 파이프를 연결합니다. [Run appcore](../../refdoc/ko/app/appdemo.md#run-appcore)를 누르면 `selftest` 한 줄을 쓰고 쓰기 쪽을 닫습니다. GUI 스레드는 표준 출력에서 시험 결과를 읽습니다.

[Connect 4](../../refdoc/ko/app/appdemo.md#connect-4)를 누르면 GUI 스레드가 `appcore` 하나를 실행하고 `tcp listen 0`을 보냅니다. `READY tcp <port>`로 포트 번호를 받고 `set`으로 보낸 설정을 `SET tcp`로 확인합니다. 이어서 `appdemo`의 [WatchNet](../../../appdemo/src/watchnet.h)에서 [CoreClient](../../../appdemo/src/coreclient.h) 네 개가 한 서버 포트에 연결합니다. 서버인 `appcore`에서도 `WatchNet` 하나가 수락한 네 소켓을 처리합니다.

GUI 스레드는 일반 모드에서는 [33밀리초 간격의 타이머](../../../appdemo/src/view/wgtchannels.cpp)로, [부하 시험](../../refdoc/ko/app/appdemo.md#stress-test)에서는 목표 FPS에 맞춰 터미널을 갱신합니다. [WatchNet::syncChannels()](../../../appdemo/src/watchnet.h)는 한 번의 잠금으로 네 채널에 공통 설정을 전달하고 응답 기록을 복사합니다. 작업 스레드에서 `applyChannels()`가 TCP 클라이언트에 설정을 적용합니다. GUI 스레드는 잠금을 풀고 파이프 입출력과 그리기를 처리합니다.

[`WatchNet::Storage`](../../../appdemo/src/watchnet.h)는 워치 저장소, 채널별 입출력 원형 버퍼와 네 클라이언트가 공유하는 프레임 한 개를 담습니다. 워커는 클라이언트를 순서대로 처리합니다. 다음 클라이언트가 프레임을 다시 쓰기 전에 각 소켓이 보내지 못한 바이트를 자체 버퍼로 복사합니다. 설정을 바꾸면 `pauseStatus()`가 새 요청을 멈추고 네 채널의 응답을 모두 검증할 때까지 기다립니다. 검증하지 못한 요청이 남으면 연결을 끊고 다시 연결한 뒤 설정을 바꿔주세요.

`Disconnect`를 누르면 `WatchNet`이 네 소켓을 정리하고 작업 스레드를 종료합니다. 메인 스레드와 GUI 스레드는 계속 동작합니다. [4채널 구조도](../../refdoc/ko/app/appdemo.md#4채널-연동-구조)와 [설정 변경 예제](appcore-04.md#62-4채널-연결과-설정-변경)에서 제어 명령과 응답을 확인하면 됩니다.

### 2.1. 워치 시험의 시작과 종료 훅

Linux에서 `--watch-pilot`이나 `--watch-pilot-batch`를 지정하면 [main()](../../../appdemo/src/appdemo.cpp)은 GUI를 시작하지 않고 [WatchPilot::init()](../../../appdemo/src/watchpilot.h)에서 두 작업 스레드를 시작합니다. 이때 `worker.watch`의 타입이 `ExWatch*`이므로 `worker.watch->init(16)`은 두 워치 모두에서 `ExWatch::init()`을 호출합니다. 두 작업 스레드는 기본 훅을 사용합니다.

작업 스레드에 별도 준비와 정리 절차가 필요할 때는 [WatchDev::init()](../../../appdemo/src/watch.h)처럼 훅을 등록할 수 있습니다. 아래는 `gWatchDev.init()`을 직접 호출했을 때 실행하는 함수 본문입니다.

```cpp
hookStartup = ExHookProc(this, &WatchDev::startup);
hookProcess = ExHookProc(this, &WatchDev::process);
hookCleanup = ExHookProc(this, &WatchDev::cleanup);
return ExWatch::init(16UL, 32U*1024U*1024UL);
```

[ExWatch::proc()](../../../libex2/excu/exwatch.cpp)는 작업 스레드에서 시작, 처리, 종료 훅을 차례로 호출합니다. [WatchDev::process()](../../../appdemo/src/watch.cpp)는 `ExWatch::process()`를 호출하므로 준비와 정리 과정만 바꿔도 기본 이벤트 루프를 그대로 사용할 수 있습니다.

## 3. 시작 순서

Linux의 GUI 모드에서 [main()](../../../appdemo/src/appdemo.cpp)은 `ExApp::init()`으로 Main Watch를 지정하고 `gWatchApp.runApp()`을 호출합니다. 메인 스레드가 환경과 리소스를 준비하고 `ExApp::runGui()`를 호출하면 새 GUI 스레드에서 `gWatchGui.runGui()`가 실행됩니다.

```text
Main  ExApp::init(&gWatchApp, argc, argv) → gWatchApp.runApp()
        → poly_test(), init_signal(), gWatchApp.init(16U, 0U)
        → initEnv(), initRes(), gWatchApp.startup() → ExApp::runGui(gWatchGui, …)
Gui   gWatchGui.runGui() → run_window(*this)
        → gWatchGui.startup(), gLcdOut.init()
        → cmdline_callback_list에 명령 처리기 등록
        → WndMain 생성, flushFunc에 LcdOut::onFlush 연결
        → gWndMain->start(gWatchApp), gWndMain->flush(), ExMainLoop()
```

`initEnv()`나 `initRes()`가 실패하면 GUI 스레드를 시작하지 않습니다. 두 함수가 성공하면 `gWatchApp.startup()`에서 표준 입력, 명령 FIFO와 타이머를 준비합니다. GUI 스레드는 `gWatchGui.startup()`에서 화면 장치를 열고 `gLcdOut.init()`에서 출력 표면을 준비합니다. 두 단계가 모두 끝나면 `gWatchGui.ready`를 `true`로 설정합니다.

메인 스레드는 Main Watch의 잠금을 잡지 않은 상태에서 `ExApp::runGui()`를 호출합니다. GUI 스레드는 `gWatchGui`의 잠금을 잡고 `WatchGui::runGui()`에 들어갑니다.

### 3.1. Linux 워치독 갱신 타이머

[WatchApp::startup()](../../../appdemo/src/watch.cpp)은 Linux에서 `gWatchdog.init()`을 호출합니다. [Watchdog::init()](../../../appdemo/src/wdmgr.cpp)이 `/dev/watchdog`를 열고 `WDIOC_SETTIMEOUT`으로 장치의 제한 시간을 설정하는 데 성공하면 다음 두 줄로 Main Watch에 타이머를 등록합니다.

```cpp
wdtimer.init(exWatchMain, this, &Watchdog::on_alive);
wdtimer.start(1000U, 1000U);
```

1초 뒤부터 1초마다 `on_alive()`가 `keep()`을 호출해 장치에 `WDIOC_KEEPALIVE`를 보냅니다. 워치독이 없는 개발 PC에서는 타이머를 시작하지 않고 앱의 나머지 초기화를 계속합니다.

## 4. 플랫폼별 감시 대상

[ioAdd()](../../../libex2/excu/exwatch.h)는 Linux에서 파일 디스크립터(fd)를, Windows에서 핸들(`HANDLE`)을 감시합니다. `appdemo`는 아래와 같이 입력을 처리할 스레드의 워치에 콜백을 등록합니다.

| 환경과 입력 | 등록하는 워치 | 처리 함수 |
| --- | --- | --- |
| Linux의 X11 연결 | `gWatchGui` | `onX11()` |
| Linux의 프레임버퍼 구성에서 터치 장치 | `gWatchGui` | `on_ev2dev()` |
| Linux의 [표준 입력과 명령 FIFO](#5-명령-전달과-입력-감시-재개) | `gWatchApp` | `on_cmdline()` |
| Windows의 이벤트와 디렉터리 변경 알림 | `gWatchApp` | `onWakeEvent()`, `onStorageEvent()` |

### 4.1. Linux의 X11 연결과 터치 장치

X11 입력은 **GUI 스레드**가 받습니다. `WatchGui::startup()`은 `ExApp::initX11(this)`로 X 서버에 연결한 뒤 `ioAdd()`로 연결 파일 디스크립터에 `x11Handler`를 등록합니다. [WatchGui::onX11()](../../../appdemo/src/watch.cpp)이 `onXeventSample()`을 호출합니다.

```cpp
#ifdef CONF_X11
if (!ExApp::initX11(this) ||
    !ioAdd(x11Handler, ConnectionNumber(ExApp::x11.display))) {
    return false;
}
#endif
```

Xlib가 이미 읽어 둔 이벤트는 연결 fd에 새 신호가 없어도 남아 있을 수 있습니다. [LcdOut::onFlush()](../../../appdemo/src/lcdout.cpp)에서는 갱신 영역이 비었을 때도 `onXeventSample(exWatchDisp, nullptr)`을 호출해 버퍼를 확인합니다.

프레임버퍼 구성에서는 `WatchGui::startup()`이 `/dev/input/event2`를 열고 터치 장치의 좌표축 범위를 확인합니다. 일반 좌표축을 읽을 수 없으면 멀티터치 좌표축을 확인합니다. 둘 중 한 쌍의 좌표축이 유효하면 `inputHandler`를 등록하고 이후 입력을 `WatchGui::on_ev2dev()`에서 처리합니다.

```cpp
ev2dev_fd = open(EV2DEV_NAME, O_RDONLY | O_NONBLOCK);
if (ev2dev_fd < 0) return false;
struct input_absinfo x{}, y{};
const auto readAxes = [&](int axisX, int axisY) {
    return ioctl(ev2dev_fd, EVIOCGABS(axisX), &x) == 0 &&
           ioctl(ev2dev_fd, EVIOCGABS(axisY), &y) == 0 &&
           x.maximum > x.minimum && y.maximum > y.minimum;
};
if (!readAxes(ABS_X, ABS_Y) && !readAxes(ABS_MT_POSITION_X, ABS_MT_POSITION_Y))
    return false;
env.abs_x_min = x.minimum;
env.abs_x_max = x.maximum;
env.abs_y_min = y.minimum;
env.abs_y_max = y.maximum;
if (!ioAdd(inputHandler, ev2dev_fd)) return false;
```

### 4.2. Windows의 이벤트와 디렉터리 변경 알림

Windows에서 `appdemo`를 디버그 빌드로 실행하면 약 5초마다 Visual Studio의 디버그 출력에 `hWakeupNoti signaled...`가 표시됩니다. 현재 드라이브에 디렉터리를 만들거나 이름을 바꾸면 `hStorageNoti root fs changed...`도 확인할 수 있습니다.

[`WatchApp::initIomux()`](../../../appdemo/src/watch.cpp)는 `startup()`에서 호출하는 Windows I/O 예제입니다. 1초 뒤 `launchInput()`이 자동 리셋 이벤트와 디렉터리 변경 알림을 Main Watch에 등록합니다. `signalInput()`은 1초 주기 타이머가 다섯 번 호출될 때마다 `SetEvent()`로 외부 신호를 흉내 냅니다.

```cpp
void WatchApp::initIomux()
{
    launchInputTimer.init(this, this, &WatchApp::launchInput);
    launchInputTimer.start(1000U);
}

uint32 WatchApp::launchInput(ExTimer*, ExCbInfo*)
{
    dprint("launchInputTimer: %" PRIu64 "\n", getTick());
    wakeEvent = CreateEventW(nullptr, FALSE, FALSE, L"AppDemo");
    if (wakeEvent) {
        if (ioAdd(wakeHandler, wakeEvent)) {
            signalInputTimer.init(this, this, &WatchApp::signalInput);
            signalInputTimer.u32[0] = 0U;
            signalInputTimer.start(1U, 1000U);
        } else {
            (void)CloseHandle(wakeEvent);
            wakeEvent = nullptr;
        }
    }

    storageEvent = FindFirstChangeNotificationW(L"\\", TRUE, FILE_NOTIFY_CHANGE_DIR_NAME);
    if (storageEvent != INVALID_HANDLE_VALUE && !ioAdd(storageHandler, storageEvent)) {
        (void)FindCloseChangeNotification(storageEvent);
        storageEvent = INVALID_HANDLE_VALUE;
    }
    return Ex_Continue;
}

uint32 WatchApp::signalInput(ExTimer* timer, ExCbInfo*)
{
    if (++timer->u32[0] % 5U == 0U) (void)SetEvent(wakeEvent);
    return Ex_Continue;
}

uint32 WatchApp::onWakeEvent(ExWatch*, const epoll_event*)
{
    dprint("hWakeupNoti signaled...\n");
    return Ex_Continue;
}

uint32 WatchApp::onStorageEvent(ExWatch*, const epoll_event*)
{
    dprint("hStorageNoti root fs changed...\n");
    return FindNextChangeNotification(storageEvent) ? Ex_Continue : Ex_Remove;
}
```

`ioAdd()`는 콜백의 주소를 보관하므로 [`WatchApp`](../../../appdemo/src/watch.h)의 멤버인 `wakeHandler`와 `storageHandler`를 사용합니다. 디렉터리 변경을 통지받으면 `FindNextChangeNotification()`으로 다음 알림을 요청합니다. 종료할 때 `finiIomux()`는 두 타이머를 정리하고 `ioDel()`로 감시를 해제한 뒤 `CloseHandle()`과 `FindCloseChangeNotification()`으로 각 핸들을 닫습니다.

## 5. 명령 전달과 입력 감시 재개

Linux에서 `WatchApp::startup()`은 `open_fifo()`로 명령 FIFO를 준비합니다. [WatchApp::startCommands()](../../../appdemo/src/watch.cpp)는 두 방향의 전달 큐를 초기화하고 표준 입력과 열린 FIFO에 같은 콜백을 등록합니다. `on_cmdline()`은 `ev->data.fd`로 어느 입력에서 읽을지 결정합니다.

```cpp
void WatchApp::startCommands(int terminalFd, int fifoFd)
{
    deliveries.init(*this, gWatchGui, delivery);
    acknowledgments.init(gWatchGui, *this, rearm);
    terminal.fd = terminalFd;
    fifo.fd = fifoFd;
    (void)ioAdd(commandHandler, terminal.fd, EPOLLIN);
    if (fifo.fd >= 0 && !ioAdd(commandHandler, fifo.fd, EPOLLIN)) fini_fifo();
}

uint32 WatchApp::on_cmdline(ExWatch*, const epoll_event* ev)
{
    CommandInput& input = ev->data.fd == fifo.fd ? fifo : terminal;
    const ssize_t n = read(input.fd, input.bytes, sizeof(input.bytes) - 1U);
    if (n < 0) {
        if (errno == EINTR || errno == EAGAIN) return Ex_Continue;
        return Ex_Remove;
    }
    input.size = static_cast<size_t>(n);
    input.bytes[n] = '\0';
    deliveries.send(input);
    return Ex_Remove;
}
```

메인 스레드의 `deliveries.send(input)`은 `gWatchGui.post()`로 GUI 스레드에 처리를 요청합니다. `post()`는 버퍼의 주소만 전달하므로 메인 스레드는 `Ex_Remove`로 그 입력의 감시를 잠시 해제합니다. GUI 스레드가 명령 콜백을 마치고 `post()`로 알리면 메인 스레드의 `WatchApp::resume()`이 감시를 다시 등록합니다. 양방향 모두 수신 큐가 가득 차면 보낸 쪽의 타이머가 1ms마다 대기 순서대로 `post()`를 재시도합니다. 입력이 끝나면 마지막 명령까지 처리하고 그 입력은 다시 등록하지 않습니다.

두 입력이 한 명령 기록을 공유하는 과정은 [appdemo 코드 해설 06편](../../refdoc/ko/app/appdemo-06.md)에서 확인하면 됩니다.

## 6. 종료 순서

GUI 루프가 끝나면 GUI 스레드는 `gWndMain->stopFrames()`로 애니메이션 타이머를 해제합니다. 메인 윈도우의 `destroy()`를 호출한 뒤 `ExApp::collect()`로 지연 해제 대상을 정리하고 `gWndMain`을 해제합니다. 명령 콜백과 터치 기록, 출력 표면과 화면 장치까지 정리하면 `gWatchGui.runGui()`가 반환됩니다. GUI 스레드가 종료된 뒤 메인 스레드는 `gWatchApp.cleanup()`으로 공통 I/O와 타이머를 정리하고 `finiRes()`로 리소스를 해제합니다. `gWatchGui.ready`가 `true`일 때만 `saveEnv()`와 `sync()`를 호출합니다. 마지막으로 `gWatchApp.fini()`와 `ExApp::fini(retCode)`를 차례로 호출합니다.

```text
Gui   ExMainLoop() 반환
        → gWndMain->stopFrames(), 윈도우 파괴, ExApp::collect(), gWndMain 해제
        → 명령 콜백 해제, stopTouchRecord()
        → gLcdOut.fini(), gWatchGui.cleanup()
        → gWatchGui.runGui() 반환
Main  Main Watch의 process() 종료
        → GUI 스레드 종료 대기 후 ExApp::runGui() 반환
        → gWatchApp.cleanup()에서 입력 감시, FIFO, 워치독 정리
        → finiRes(), saveEnv(), sync()
        → gWatchApp.fini() 후 gWatchApp.runApp() 반환
        → ExApp::fini(retCode)
```

위 순서는 Linux에서 `halt` 명령으로 GUI 루프를 끝냈을 때의 예입니다. `gWatchGui.startup()`이나 `gLcdOut.init()`이 실패하면 메인 스레드는 `saveEnv()`와 `sync()`를 건너뜁니다. `LOG_BACKTRACE`를 켠 빌드에서 `SIGTERM`을 받으면 `exWatchMain->setHalt()`가 메인 스레드를 깨웁니다. [ExApp::runGui()](../../../libex2/extk/exapp.cpp)는 메인 스레드가 잠금을 푼 뒤 GUI 스레드에 정지를 요청하고 종료를 기다립니다.

## 마치며

두 스레드가 `post()`로 명령과 처리 완료를 주고받으므로 표준 입력이 한 줄에 못 미쳐도 화면 입력과 그리기를 계속 처리할 수 있습니다. 종료할 때도 윈도우를 만든 GUI 스레드가 먼저 정리를 마치므로 메인 스레드는 그 뒤에 공용 리소스를 해제할 수 있습니다.

다음 글에서는 [appdemo의 위젯과 명령 처리기](appdemo-03.md)에서 내 앱에 가져다 쓸 수 있는 패턴을 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/appdemo/src/appdemo.cpp`, `watch.h`, `watch.cpp`)
- [[appdemo-01] extk appdemo 예제 사용법 (extk 1.2)](appdemo-01.md)
- [[libex2-03] ExWatch의 Windows와 Linux 이벤트 루프 및 동기화](libex2-03.md)
- 라이선스: MIT
