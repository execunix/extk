# appdemo 01 · 실행 준비와 첫 화면

[appdemo](appdemo.md) · [앱 색인](README.md) · [English](../../en/app/appdemo-01.md)

## 개요

Linux x86-64에서 X11 윈도우를 열면 기본 크기인 800 × 480픽셀 화면에 제목과 메뉴, 왼쪽과 아래쪽 버튼, 움직이는 글자와 반투명 뷰어가 나타납니다. 오른쪽 버튼 패널은 처음에 보이지 않습니다. 첫 화면이 나타나기까지의 과정을 터미널 로그와 대조합니다.

**핵심 요약**

- `make appdemo`는 앱에 필요한 `libex2`도 빌드합니다. 실행한 뒤 `enum`을 입력하면 위젯 31개로 된 트리가 출력됩니다.
- GUI 스레드는 `WatchGui::startup()`에서 X11 연결을 `gWatchGui`에 등록합니다. 이어서 `gWndMain->start(gWatchApp)`에서 캔버스를 준비해 `WM_CREATE` 필터에서 첫 배치를 실행합니다.
- 윈도우가 매핑되기 전에는 `flush()`를 호출해도 화면 전송을 미룹니다. `WM_SHOWWINDOW`를 받으면 다시 그리기를 요청합니다.

## 첫 실행과 확인 지점

X11 터미널에서 `extk-1.2/`로 이동해주세요. 기본 EXGL 빌드에는 C++17 컴파일러, GNU Make, pkg-config와 X11·FreeType·libpng [개발 패키지](../../../extk.api/intro/libex2-06.md#2-기본-빌드-설정)가 필요합니다.

```sh
make -j"$(nproc)" CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

[최상위 Makefile](../../../../Makefile)의 `appdemo` 타깃은 [앱의 링크 규칙](../../../../appdemo/Makefile)에 따라 `libex2`를 준비합니다. 파일명 끝의 `_a`는 `libex2`를 정적 링크했다는 뜻입니다. 링크 규칙에 있는 시스템 라이브러리는 실행 환경에도 필요합니다. `libec2`, `libexux`나 `appdemo2`를 빌드할 필요는 없습니다.

1. 윈도우를 연 채 터미널에 `enum`을 입력해주세요. 터미널에 `AppDemoWndMain`으로 시작하는 트리와 `enum: total 31 widgets`가 보입니다.
2. 하단의 `Right Panel`을 눌러 오른쪽 패널을 표시해주세요. 글자와 배경 그림이 함께 보이는지 확인합니다.
3. `halt`로 종료하고 다시 실행해주세요. 정상 종료하면 `appdemo/ex2demo.ini`에 설정이 저장됩니다. 패널을 표시한 상태는 저장 대상에 포함되지 않습니다.

## 실행 파일에서 첫 화면까지

[`WatchApp::runApp()`](../../../../appdemo/src/appdemo.cpp)은 메인 스레드에서 Main Watch를 초기화하고 환경 설정과 리소스를 불러옵니다. `startup()`이 표준 입력과 FIFO를 등록하면 [ExApp::runGui()](../../../../libex2/extk/exapp.cpp)가 새 GUI 스레드에서 `gWatchGui.runGui()`를 실행합니다. 메인 스레드는 `process()`에서 공통 I/O와 타이머를 처리합니다. Linux에서는 다음 순서로 첫 화면을 표시합니다.

| 스레드 | 호출 순서 |
| --- | --- |
| 메인 | `main()` → `ExApp::init(&gWatchApp, ...)` → `gWatchApp.runApp()` |
| 메인 | `init(16U, 0U)` → `initEnv()` → `initRes()` → `startup()` → `ExApp::runGui()` |
| GUI | `gWatchGui.runGui()` → `run_window(*this)` → `startup()` → `gLcdOut.init()` |
| GUI | `WndMain` 생성 → `flushFunc`에 `LcdOut::onFlush` 연결 |
| GUI | `gWndMain->start(gWatchApp)` → `gWndMain->flush()` → `ExMainLoop()` |

[WatchGui::startup()](../../../../appdemo/src/watch.cpp)은 GUI 스레드에서 `ExApp::initX11(this)`로 X11 연결을 엽니다. `ioAdd()`에 연결의 파일 디스크립터와 `x11Handler`를 등록하면 입력이 올 때 `WatchGui::onX11()`이 `onXeventSample()`을 호출합니다. 같은 스레드에서 위젯 콜백도 실행합니다.

[`WndMain::start(WatchApp& app)`](../../../../appdemo/src/view/wndmain.cpp)는 1280 × 720 캔버스를 준비합니다. `WM_CREATE` 필터는 실제 윈도우 크기를 인자로 넘겨 `layout()`을 호출합니다. `start()`는 반환 직전에 `startFrames(app)`을 호출해 Main Watch에서 애니메이션 타이머를 시작합니다. 첫 `flush()` 때 윈도우가 아직 매핑되지 않았다면 [출력 함수](../../../../appdemo/src/lcdout.cpp)는 전송을 미룹니다. `WM_SHOWWINDOW`를 받으면 `x11Mapped`를 바꾸고 `damage()`로 다시 그리기를 요청합니다. 예외를 지원하는 빌드에서 초기화나 콜백이 예외를 던지면 `WatchGui::runGui()`가 GUI 스레드에서 윈도우와 장치를 정리하고 `EXIT_FAILURE`를 반환합니다.

Windows에서는 `gWatchApp.startup()`이 [`WatchApp::initIomux()`](../../../../appdemo/src/watch.cpp)를 호출합니다. 이 예제는 Main Watch에서 이벤트 신호와 디렉터리 변경 알림을 처리합니다. 디버그 빌드로 실행하면 약 5초마다 `hWakeupNoti signaled...`가 출력됩니다. 종료할 때는 `finiIomux()`에서 타이머와 감시 등록을 정리하고 핸들을 닫습니다.

## 로그로 시작 실패 구분하기

| 관찰 결과 | 확인할 경로 |
| --- | --- |
| 윈도우가 열리지 않고 `Cannot start the X11 event reader.`가 나옵니다. | [X11 초기화](../../../../libex2/extk/exapp.cpp) 로그에서 `XOpenDisplay`와 `XDefaultDepth`를 보면 됩니다. `DISPLAY`가 없으면 `:0.0`에 접속하며 기본 화면은 24비트 또는 32비트 TrueColor여야 합니다. |
| `EXGL needs a valid .fonts pack` 또는 `EXGL needs a valid .images pack`이 나옵니다. | [로더](../../../../appdemo/src/res.cpp)가 읽는 `.fonts`와 `.images` 팩이 실행 파일 옆에 있는지 확인해주세요. `EXGL_FONTS`나 `EXGL_IMAGES`를 설정했다면 지정한 경로를 확인해주세요. |
| 실행 위치를 바꾸니 윈도우 크기 설정이 달라집니다. | [initEnv()](../../../../appdemo/src/env.cpp)는 작업 디렉터리의 `ex2demo.ini`를 읽습니다. 같은 설정을 쓰려면 `extk-1.2/appdemo/`에서 다시 실행해주세요. |

초기화가 중단되면 `ExMainLoop()`에 도달하지 못하고 준비한 장치를 정리합니다. 설정 파일이 없는 첫 실행은 기본값으로 계속 진행하므로 파일 열기 경고 다음에 `onLayout(AppDemoWndMain)`이 기록되는지도 확인해주세요.

## 마치며

첫 화면이 보이지 않으면 X11 연결과 리소스 로딩 로그부터 확인하면 됩니다. `onLayout(AppDemoWndMain)`이 기록됐다면 첫 배치 단계까지 도달한 상태입니다. 다음으로 윈도우 매핑과 화면 전송 단계를 확인하면 됩니다.

다음 글에서는 위젯 트리와 패널 배치를 살펴봅니다. 읽어 주셔서 감사합니다.

[앱 색인](README.md) · [앱 목차](appdemo.md) · [다음 · 02](appdemo-02.md)
