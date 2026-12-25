# appdemo 01 · 실행 준비와 첫 화면

[appdemo](appdemo.md) · [앱 색인](README.md) · [English](../../en/app/appdemo-01.md)

## 개요

Linux x86-64에서 X11 윈도우를 띄우고 첫 화면이 만들어지는 순서를 로그와 대조합니다. 기본 800×480 윈도우에 제목과 메뉴, 왼쪽과 아래쪽 버튼, 움직이는 글자와 반투명한 뷰어가 나타납니다. 오른쪽 버튼 패널은 처음에는 보이지 않습니다.

**핵심 요약**

- 최상위 Makefile의 `appdemo` 타깃은 `libex2`를 먼저 빌드합니다. 실행한 뒤 `enum`을 입력하면 위젯 31개로 된 트리가 출력됩니다.
- `WatchApp::startup()`이 X11 연결을 GUI Watch에 등록하고, `WndMain::start()`가 캔버스를 준비해 `WM_CREATE` 필터에서 첫 배치를 실행합니다.
- 윈도우가 매핑되기 전에는 출력을 미루고 `WM_SHOWWINDOW`를 받으면 다시 그리며, 시작 실패는 로그로 구분합니다.

## 첫 실행과 확인 지점

X11 터미널에서 `extk-1.2/`로 이동해주세요. C++17 컴파일러와 GNU make, X11, GTK 3, Cairo, FreeType, HarfBuzz 등 [개발 패키지](../../../extk.api/intro/libex2-02.md)를 준비합니다.

```sh
make -j"$(nproc)" CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

[최상위 Makefile](../../../../Makefile)의 `appdemo` 타깃은 `libex2`를 먼저 빌드합니다. 파일명 끝의 `_a`는 코어를 정적 링크했다는 뜻입니다. [앱의 링크 규칙](../../../../appdemo/Makefile)에 있는 시스템 라이브러리는 실행 환경에도 필요합니다. `libextk`나 `appdemo2`를 빌드할 필요는 없습니다.

1. 윈도우를 연 채 터미널에 `enum`을 입력해주세요. 터미널에 `AppDemoWndMain`으로 시작하는 트리와 `enum: total 31 widgets`가 보입니다.
2. 하단의 `btns0-1`을 눌러 오른쪽 패널을 표시해주세요. 글자와 배경 그림이 함께 보이는지 확인합니다.
3. `halt`로 종료하고 다시 실행해주세요. 정상 종료하면 `appdemo/ex2demo.ini`에 설정이 저장됩니다. 패널을 표시한 상태는 저장 대상에 포함되지 않습니다.

## 실행 파일에서 첫 화면까지

[main()과 app_main_proc()](../../../../appdemo/src/appdemo.cpp)에서 GUI Watch를 지정하고 장치와 출력 표면을 준비합니다. Linux에서는 다음 순서로 진행합니다.

```text
ExApp::init(&gWatchApp, ...)
  → initEnv() → initRes()
  → gWatchApp.startup() → gLcdOut.init()
  → gWatchApp.enter() → Dev / Map → gWatchdog.init()
  → WndMain → flushFunc = LcdOut::onFlush
  → start() → flush() → ExMainLoop()
```

[WatchApp::startup()](../../../../appdemo/src/watch.cpp)은 `ExWatch::init(16UL, 0UL)`로 메인 스레드에서 입력을 감시합니다. `ExApp::initX11(this)`이 연 연결의 파일 디스크립터를 `ioAdd()`에 넘겨 `onXeventSample()`을 호출하도록 등록합니다. X11 입력과 위젯 처리는 같은 GUI 스레드에서 진행됩니다.

[WndMain::start()](../../../../appdemo/src/view/wndmain.cpp)는 1280×720 캔버스를 준비하고 `WM_CREATE` 필터에서 실제 윈도우 크기로 `layout()`을 호출합니다. 첫 `flush()` 때 윈도우가 아직 매핑되지 않았다면 [출력 함수](../../../../appdemo/src/lcdout.cpp)는 전송을 미룹니다. `WM_SHOWWINDOW`를 받으면 `x11Mapped`를 바꾸고 `damage()`로 다시 그리기를 요청합니다.

## 로그로 시작 실패 구분하기

| 관찰 결과 | 확인할 경로 |
| --- | --- |
| 윈도우가 열리지 않고 `Cannot start the X11 event reader.`가 나옵니다. | [X11 초기화](../../../../libex2/exapp.cpp) 로그에서 `XOpenDisplay`와 `XDefaultDepth`를 보면 됩니다. `DISPLAY`가 없으면 `:0.0`에 접속하며 기본 화면은 24비트 또는 32비트 TrueColor여야 합니다. |
| 버튼은 보이는데 글자나 그림이 비어 있습니다. | [로더](../../../../appdemo/src/res.cpp)의 `res.path`를 확인해주세요. 작업 디렉터리에서 `../../res`, `../res`, `res` 순으로 처음 발견한 경로를 사용합니다. |
| 같은 바이너리가 긴 경로에서만 다르게 보입니다. | [initEnv()](../../../../appdemo/src/env.cpp)가 작업 경로를 읽는 버퍼는 64바이트입니다. 절대 경로가 63바이트 이내인 디렉터리에서 다시 확인해주세요. |

초기화가 중단되면 `ExMainLoop()`에 도달하지 못하고 준비한 장치를 정리합니다. 설정 파일이 없는 첫 실행은 기본값으로 계속 진행하므로 파일 열기 경고 다음에 `onLayout(AppDemoWndMain)`이 기록되는지도 확인해주세요.

## 마치며

첫 화면이 만들어지는 순서를 로그와 대조해 두면 위젯을 추가하거나 장치를 바꿀 때도 어느 단계에서 문제가 생겼는지 빠르게 찾을 수 있습니다. X11 입력과 위젯 처리가 한 GUI 스레드에서 진행되므로 시작 흐름도 단순하게 따라갈 수 있습니다.

다음 글에서는 위젯 트리와 패널 배치를 살펴봅니다. 읽어 주셔서 감사합니다.

[앱 색인](README.md) · [앱 목차](appdemo.md) · [다음 · 02](appdemo-02.md)
