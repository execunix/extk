# [libex2-02] extk appdemo 예제 사용법 (extk 1.2)

[전체 목록](README.md) · [게시글 02](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=2) · [이전 글](libex2-01.md) · [다음 글](libex2-03.md)

## 개요

**appdemo**는 extk 1.2의 코어 라이브러리 `libex2`만으로 윈도우와 위젯을 구성하는 예제입니다. 아래쪽 `btns0-1`을 눌러 오른쪽 패널을 표시한 뒤 `btns0-2`나 `btns0-3`을 길게 눌러보면 됩니다. 버튼 입력이 반복될 때마다 패널이 10픽셀씩 움직입니다. 8절에서는 이 동작을 콜백에서 처리하는 방법을 살펴봅니다.

`EtButton` 같은 `libextk`의 위젯을 사용하려면 별도 예제인 [appdemo2](appdemo2-01.md)를 참고해주세요. 두 앱은 빌드 대상과 명령이 다릅니다. 이 글의 `appdemo`는 `ex2demo.ini`와 `/tmp/appdemo.fifo`를 사용합니다.

API 자체의 설명은 앞 글 [libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)를 참고해주세요.

**핵심 요약**

- 최상위 Makefile에서 `appdemo`를 빌드하면 libex2의 정적·공유 라이브러리가 먼저 만들어집니다.
- X11 입력은 GUI 스레드가 받고 장치 처리는 보조 `ExWatch`가 맡으며, 보조 스레드의 결과는 수명 토큰을 붙인 메시지로 GUI에 전달합니다.
- 멤버 위젯, 레이아웃 콜백, 드래그, 타이머, 백버퍼 위젯, 모달 대화상자, 콘솔 명령 등 8절의 패턴은 새 앱에 그대로 옮길 수 있습니다.

**목차**

1. [빌드](#1-빌드)
2. [실행](#2-실행)
3. [화면 구성과 조작](#3-화면-구성과-조작)
4. [런타임 명령 (stdin, FIFO)](#4-런타임-명령-stdin-fifo)
5. [소스 구성](#5-소스-구성)
6. [시작과 종료 흐름](#6-시작과-종료-흐름)
7. [스레드 구조](#7-스레드-구조)
8. [예제 패턴](#8-예제-패턴)
9. [내 앱으로 시작하기](#9-내-앱으로-시작하기)

## 1. 빌드

Linux x86-64에서 X11 윈도우로 실행해 보겠습니다. Debian/Ubuntu 계열에서는 다음 개발 패키지를 준비해주세요.

```sh
sudo apt install build-essential libx11-dev libcairo2-dev libpixman-1-dev \
    libfreetype-dev libfontconfig1-dev libpng-dev libjpeg-dev zlib1g-dev \
    libgtk-3-dev libharfbuzz-dev
```

이 글의 빌드 명령은 배포판의 `extk-1.2` 디렉터리에서 실행합니다. [최상위 Makefile](../../../Makefile)에서 `appdemo`를 지정하면 [libex2의 정적·공유 라이브러리](../../../libex2/Makefile)를 모두 만든 뒤 [앱을 C++17로 빌드](../../../appdemo/Makefile)합니다. 처음부터 `make -C appdemo`만 실행하면 필요한 라이브러리가 없을 수 있습니다.

```sh
make -j"$(nproc)" CONF_X11=y appdemo
```

| 빌드 옵션 | 실행 파일과 연결 방식 |
| --- | --- |
| `CONF_X11=y` | `out/dbg/appdemo_x11_x64_a.bin`에 `libex2_x11_x64.a`를 정적 링크합니다. |
| `CONF_X11=y LINK_LIBEX2_AR=n` | `out/dbg/appdemo_x11_x64.bin`이 실행할 때 `libex2_x11_x64.so`를 불러옵니다. |
| `CONF_X11=y RELEASE_BUILD=y` | `out/rel/appdemo_x11_x64_a.bin`을 `-O2`로 빌드합니다. |
| `CONF_X11=n` | 호스트에서 빌드하면 `out/dbg/appdemo_fb0_x64_a.bin`이 생깁니다. |

기본 옵션은 `-O0 -g`입니다. 파일명 끝의 `_a`는 `libex2`의 링크 방식만 나타냅니다. Cairo, GTK 3 등 시스템 라이브러리는 실행 환경에도 필요합니다. `libextk`와 `appdemo2`까지 빌드하려면 ICU 개발 패키지(`libicu-dev`)도 준비해주세요.

`CONF_X11`을 생략하면 일반적으로 프레임버퍼용으로 빌드됩니다. 보드의 CPU에 맞추려면 출력 방식과 별도로 SDK도 지정해야 합니다. 예를 들어 i.MX8용 SDK 환경을 설정하고 `make CONF_SDK=MX8 CONF_X11=n appdemo`를 실행하면 `out/dbg/appdemo_fb0_a64_a.bin`이 생성됩니다.

기본 빌드와 결과물을 분리하려면 [공통 빌드 설정](../../../mkcore/config.mk)의 `OUTDIR`를 지정해주세요. 예를 들어 `make CONF_X11=y OUTDIR=out/demo appdemo`를 실행하면 라이브러리와 실행 파일이 모두 `out/demo/`에 생깁니다. 이때는 디버그용과 릴리스용 경로를 따로 지정해주세요.

Windows에서는 [Visual Studio 2022](../../../build-vs2022/extk-1.2-x64.sln) 또는 [Visual Studio 2026](../../../build-vs2026/extk-1.2-vs2026.sln) 솔루션을 열고 `appdemo`를 시작 프로젝트로 지정해주세요. 아래의 터미널 명령과 FIFO, 장치 경로는 Linux용입니다.

## 2. 실행

X 서버에 접속할 수 있는 터미널에서 실행해주세요. 괄호 안에서 작업 디렉터리를 바꾸면 앱이 끝난 뒤 원래 디렉터리로 돌아옵니다.

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

공유 라이브러리를 사용하려면 아래와 같이 빌드한 뒤 라이브러리 검색 경로를 지정합니다.

```sh
make -j"$(nproc)" CONF_X11=y LINK_LIBEX2_AR=n appdemo
(cd appdemo && LD_LIBRARY_PATH="$PWD/../out/dbg" ../out/dbg/appdemo_x11_x64.bin)
```

릴리스 실행 파일만 설치할 수도 있습니다. 앱의 `install`은 디버그 정보를 제거하고 실행 파일을 복사합니다. 배포할 때는 실행할 디렉터리에 `appdemo/res/`도 `res/`라는 이름으로 따로 복사해주세요. 공유 링크를 선택했다면 같은 설정의 `.so`도 필요합니다.

```sh
make -j"$(nproc)" CONF_X11=y RELEASE_BUILD=y appdemo
make -C appdemo CONF_X11=y RELEASE_BUILD=y install
(cd appdemo && ../pkg/bin_x11_x64/appdemo_x11_x64_a.bin)
```

> 2026년 12월 21일에 배포판 소스를 별도 출력 경로에 빌드하고 Xvfb에서 위 세 가지 실행 방식을 다시 확인했습니다. 기본 설정에서 `enum`은 위젯 31개를 출력했고 `halt`로 정상 종료했습니다. i.MX8 프레임버퍼용은 AArch64 실행 파일 생성까지 확인했습니다. 실제 보드의 화면과 터치 입력은 이번 확인 범위에 포함되지 않습니다.

### 리소스와 ex2demo.ini

Linux에서는 **작업 디렉터리**를 기준으로 `../../res`, `../res`, `res` 순서로 처음 찾은 리소스 경로를 사용합니다. [initEnv()](../../../appdemo/src/env.cpp)가 작업 디렉터리를 64바이트 버퍼로 읽으므로 절대 경로를 63바이트 이내로 둬주세요. 글자나 그림이 보이지 않으면 상위 경로의 다른 `res`가 먼저 선택되는지 확인해주세요. [appdemo/res](../../../appdemo/res/)에는 나눔고딕·나눔스퀘어 글꼴과 `img/S01090.bmp`, `img/S01051.PNG` 등이 있습니다.

Windows에서는 [initRes()](../../../appdemo/src/res.cpp)가 실행 파일의 디렉터리를 기준으로 `../../../../appdemo/res`와 `../../../appdemo/res`를 먼저 확인하고, 이어서 위 세 경로를 검색합니다.

시작할 때 `./ex2demo.ini`를 읽고 정상 종료할 때 같은 파일에 설정을 저장합니다. 파일이 없을 때의 X11 기본값은 다음과 같습니다.

```ini
dp_bit=9
dp_gps=5
dp_isr=999
dp_pkt=3
fb0_rotate=0
tch_rotate=0
tch_flip_h=0
tch_flip_v=0
locale=en_US.UTF-8
wnd.show=1
wnd.x=5
wnd.y=5
wnd.w=800
wnd.h=480
```

윈도우 크기는 `wnd.w`와 `wnd.h`로 지정합니다. X11에서 [WndMain::start()](../../../appdemo/src/view/wndmain.cpp)는 초기 윈도우를 가로 640~1280, 세로 360~720픽셀로 제한하고 위치는 (0, 100)으로 요청합니다. `wnd.x`와 `wnd.y`는 이 위치를 바꾸지 않습니다. 윈도우가 800×480이어도 캔버스와 X11 출력 이미지는 1280×720으로 준비합니다. 윈도우 크기를 바꾸면 `WndMain::onFilter()`가 `WM_SIZE`를 검사하고 허용 범위를 벗어난 축은 `XResizeWindow()`로 다시 조정합니다.

`fb0_rotate`는 화면 회전 각도이고 `tch_rotate`와 `tch_flip_h`, `tch_flip_v`는 터치 좌표 변환에 쓰입니다. [WatchApp::startup()](../../../appdemo/src/watch.cpp)은 설정을 읽은 뒤 `tch_rotate`를 X11에서는 0, fb0에서는 1로 지정합니다. fb0에서는 장치의 축 범위에 따라 반전 설정과 보정 범위도 바뀔 수 있습니다.

### 장치와 파일

| 경로 | 용도 | 빌드 |
| --- | --- | --- |
| `$DISPLAY` | X 서버 연결. 기본 화면의 TrueColor와 깊이 24 또는 32를 사용합니다. | X11 |
| `/dev/fb0` | 32비트 프레임버퍼를 `mmap`합니다. 한 줄의 바이트 수는 드라이버의 `line_length`를 사용합니다. | fb0 |
| `/dev/input/event2` | `ABS_X/Y`를 먼저 조회하고 실패하면 `ABS_MT_POSITION_X/Y`를 확인합니다. 장치를 열거나 유효한 두 축을 확보하지 못하면 초기화가 실패합니다. | fb0 |
| `/dev/watchdog` | 장치를 열고 제한 시간 설정에 성공하면 1초마다 하드웨어 워치독을 갱신합니다. | 공통 |
| `/tmp/appdemo.fifo` | 외부 명령을 받는 FIFO입니다. | 공통 |

### 원격 디버깅

[mkcore/deploy.sh](../../../mkcore/deploy.sh)는 VS Code의 디버그 설정에서 실행 파일을 복사하고 `gdbserver`를 시작하는 공용 스크립트입니다. 로컬에서는 `cp`를, 원격에서는 `scp`와 `ssh`를 사용합니다. 창마다 `EXTK.GDB_PORT`를 다르게 지정하면 여러 VS Code 창에서 동시에 디버깅할 수 있고, 스크립트는 같은 포트로 시작한 `gdbserver`만 종료합니다. 실행 전에 대상 호스트와 디렉터리를 확인하고 리소스를 따로 준비해주세요.

## 3. 화면 구성과 조작

메인 윈도우(`WndMain`, 기본 800×480)은 다음 요소로 이루어집니다.

![800×480 윈도우의 아래쪽 pan0에는 버튼 5개, 왼쪽 pan1과 오른쪽 pan2에는 버튼이 각각 6개 있습니다. 점선은 처음에 숨겨진 pan2입니다.](img/libex2-02-01-panels.svg)

[WndMain::onLayout()](../../../appdemo/src/view/wndmain.cpp)은 제목과 메뉴를 뺀 뒤 네 변에 16픽셀씩 여백을 둡니다. 남은 768×382 영역에서 왼쪽 패널은 (16, 82), 오른쪽 패널은 (645, 82), 아래 패널은 (16, 418)에서 시작합니다. 오른쪽 패널을 표시하고 `btns0-2`를 한 번 짧게 누르면 x가 645에서 635로 바뀝니다.

| 요소 | 위치 | 보여 주는 기능 |
| --- | --- | --- |
| 제목 표시줄 (`WgtTitle`) | 맨 위, 높이 36 | 사용자 위젯 클래스, 텍스트 그리기 |
| 메뉴 (`WgtMenu`) | 제목 아래, 높이 30 | 메뉴바, 다단계 팝업, 키보드 탐색, 팝업 애니메이션 |
| 아래 패널 `pan0` | 아래쪽 | 버튼 5개 가로 배치, 드래그 이동, 부분 불투명 영역 |
| 왼쪽 패널 `pan1` | 왼쪽 | 버튼 6개 세로 배치 |
| 오른쪽 패널 `pan2` | 오른쪽 | 처음에는 숨김. 버튼으로 표시와 이동 |
| 텍스트 애니메이션 `toy` | 가운데 | 타이머(50ms 주기) + Cairo 글리프 애니메이션 |
| 배경 이미지 `res.i.bg1` | (300, 300) | 이미지 위젯 드래그 |
| 백버퍼 뷰어 `wgtBackViewer` | (80, 40), 360×240 | 백버퍼 위젯을 반투명으로 합성, 드래그 이동 |

### 버튼 동작

| 버튼 | 동작 |
| --- | --- |
| `btns0-0` | 위젯 트리를 뒤→앞, 앞→뒤 순서로 열거해 로그에 출력 |
| `btns0-1` | 오른쪽 패널 표시 / 숨김 |
| `btns0-2` / `btns0-3` | 오른쪽 패널을 왼쪽 / 오른쪽으로 10px 이동. 누르고 있으면 반복(`Ex_CbButRepeat`) |
| `btns0-4` | `Ex_Halt`를 반환해 프로그램 종료 |
| `btns1-0` | 왼쪽 패널을 움직이는 타이머를 시작하거나 멈춥니다. 첫 지연은 100ms, 반복 간격은 25ms입니다. |
| `btns1-1` | 설정 대화상자(`WgtSetup`)를 모달로 열기 |
| `btns1-2` | Windows에서 마우스 커서를 주기적으로 흔드는 타이머 |
| `btns1-3` | `WndTest`를 초기화합니다. 별도 윈도우를 표시하는 `showWindow()` 호출은 Windows에서만 실행됩니다. |
| `btns1-4` | 버튼 반복 이벤트 확인 (로그 출력) |
| `btns1-5` | 그리기 추적(`exDrawFuncTrap`) 켜기 / 끄기 |

### 키보드

| 키 | 동작 |
| --- | --- |
| 방향키, Tab, Shift+Tab | [moveFocus()](../../../appdemo/src/view/wndmain.cpp)의 이동 표를 따라 포커스를 옮깁니다. Shift+Tab은 Tab의 반대 방향으로 이동합니다. |
| Home, Backspace | 왼쪽 패널의 첫 번째 버튼 `btns1-0`으로 이동합니다. |
| Enter, Space | 포커스된 위젯에 `Ex_CbActivate` 전달 |
| Esc | 프로그램 종료 (설정 대화상자가 열려 있으면 대화상자 닫기) |

윈도우의 빈 곳을 드래그하면 윈도우 배경 이미지(`bg0`)가 따라 움직입니다. X11에서 백버퍼 뷰어나 `res.i.bg1` 이미지가 버튼을 가리면 오른쪽 버튼으로 가린 위젯을 눌러보면 됩니다. [onRbtnDown()](../../../appdemo/src/view/wndmain.cpp)이 `toBack()`으로 위젯을 형제 중 맨 뒤로 보냅니다.

## 4. 런타임 명령 (stdin, FIFO)

실행한 터미널에서 `enum`, `dp`, `halt`를 한 줄씩 입력해보면 됩니다. 빈 줄을 입력하면 직전 명령을 다시 실행합니다.

| 명령 | 동작 |
| --- | --- |
| `enum` | 메인 윈도우부터 위젯 트리를 들여쓰기로 출력합니다. `*`는 그 위젯의 표시 플래그를 뜻합니다. |
| `dp` 또는 `dprint` | 현재 로그 수준을 조회합니다. `dp 3`처럼 숫자를 지정하면 수준을 바꿉니다. |
| `dp gps n`, `dp pkt n` | `gps`, `pkt` 모듈의 로그 수준을 지정합니다. 숫자를 생략하면 9로 설정합니다. |
| `scrcap` | `WM_COMMAND`로 `CMD_SCREEN_CAPTURE`를 보냅니다. 이 예제에는 이미지를 저장하는 처리기가 없습니다. |
| `halt` | `gWatchApp.setHalt()`로 종료를 요청합니다. |

다른 터미널에서는 이 인스턴스가 `/tmp/appdemo.fifo`를 만들었는지 확인한 뒤 다음 명령을 사용할 수 있습니다. FIFO는 한 번에 최대 511바이트를 읽고 하나의 명령으로 처리하므로 짧은 명령을 한 번에 하나씩 보내주세요.

```sh
[ -p /tmp/appdemo.fifo ] && printf 'dp 3\n' > /tmp/appdemo.fifo
```

앱은 `mkfifo`로 소유자만 읽고 쓸 수 있는 FIFO를 만듭니다. 같은 경로가 이미 있으면 그 파일을 재사용하지 않고 표준 입력은 계속 받습니다. 종료할 때는 앱이 연 FIFO와 경로의 파일이 같은 경우에만 지웁니다.

### 시그널

| 시그널 | 동작 |
| --- | --- |
| SIGTERM, SIGQUIT | `setHalt()`로 종료를 요청하고 정상 정리 절차를 거칩니다. |
| SIGINT (Ctrl+C), SIGABRT | 워치독을 정리하고 `_exit()`로 즉시 종료하므로 설정 저장과 FIFO 정리를 건너뜁니다. |
| SIGSEGV | 백트레이스를 출력하고 종료합니다. |

`_DEBUG` 조건으로 들어가는 `segvtest`는 의도적으로 오류를 일으키는 내부 시험 명령입니다. Linux용 `appdemo`는 릴리스 구성에서도 `_DEBUG`와 `DPRINT`를 정의합니다. 설정을 저장하면서 종료하려면 `halt`를 사용해주세요.

## 5. 소스 구성

| appdemo 기준 경로 | 역할 |
| --- | --- |
| `src/appdemo.cpp` | `main()`, 시작과 종료 순서, 시그널 처리, 콘솔 명령, 콜백 API 시험 코드 |
| `src/watch.h`, `src/watch.cpp` | Watch 스레드 4종. 화면 장치와 입력 장치 열기, 명령 FIFO |
| `src/lcdout.cpp` | 윈도우 캔버스를 실제 화면(X11 XImage 또는 fb0)으로 복사하는 `flushFunc` |
| `src/env.cpp` | `ex2demo.ini` 읽기와 저장 |
| `src/res.cpp` | 글꼴, 색상, 이미지, 문자열 리소스 |
| `src/wdmgr.cpp` | `/dev/watchdog`를 1초마다 갱신하는 타이머 |
| `src/message.h` | 앱 전용 `WM_COMMAND` 명령 번호 |
| `src/tools.cpp` | 보조 함수 |
| `src/view/wndmain.cpp` | 메인 윈도우의 위젯 배치, 버튼, 드래그, 애니메이션, 백버퍼, 키보드 필터 |
| `src/view/wgtmenu.cpp` | 메뉴바와 팝업 메뉴 위젯 |
| `src/view/wgtsetup.cpp` | 탭 3개짜리 모달 설정 대화상자 |
| `src/view/wndtest.cpp` | 두 번째 윈도우 예제 |
| `res/` | 나눔 글꼴, 이미지 |

## 6. 시작과 종료 흐름

Linux에서 `src/appdemo.cpp`의 `main()`과 `app_main_proc()`을 따라가면 초기화 순서를 확인할 수 있습니다.

```text
ExApp::init(&gWatchApp, argc, argv)
  → app_main_proc()
      → poly_test(), init_signal(), initEnv(), initRes()
      → gWatchApp.startup(), gLcdOut.init()
      → gWatchApp.enter(), gWatchDev.init(), gWatchMap.init(), gWatchdog.init()
      → cmdline_callback_list에 명령 처리기 등록
      → WndMain 생성, flushFunc에 LcdOut::onFlush 연결
      → gWndMain->start(), gWndMain->flush(), ExMainLoop()
```

화면 장치를 열고 출력용 표면을 준비한 뒤 보조 스레드를 시작합니다. `gWatchApp.startup()` 또는 `gLcdOut.init()`에 실패하면 그때까지 준비한 장치와 리소스를 정리하고 실패를 반환합니다.

정상 종료 시에는 아직 메인 윈도우가 남아 있으면 `destroy()`와 `ExApp::collect()`를 호출합니다. 이어서 `gWndMain`을 해제하고 터치 기록과 워치독을 중단합니다. `gLcdOut`, `gWatchMap`, `gWatchDev`, `gWatchApp` 순으로 정리한 다음 `finiRes()`와 `saveEnv()`를 호출합니다. `main()`으로 돌아오면 `ExApp::fini(retCode)`로 마칩니다.

## 7. 스레드 구조

![Linux의 gWatchApp이 X11 또는 fb0 입력과 명령을 처리하고 별도 스레드의 gWatchDev와 gWatchMap이 각각 장치 작업과 시험 타이머를 실행합니다.](img/libex2-02-02-watch-threads.svg)

| Watch | 실행 위치 | 역할 |
| --- | --- | --- |
| `gWatchApp` (Gui) | 메인 스레드 | 표준 입력, FIFO, X11 또는 터치 입력, 메시지 처리, 위젯 콜백과 그리기 |
| `gWatchDev` (Dev) | 별도 스레드 | 장치 작업과 워치독 갱신 타이머 |
| `gWatchMap` (Map) | 별도 스레드 | 메인 윈도우의 1초 주기 시험 타이머 등 보조 작업 |
| `gWatchNet` (Net) | 실행 안 함 | 이 예제에서는 객체만 준비합니다. |

X11 입력은 **GUI 스레드**가 받습니다. `WatchApp::startup()`은 `ExWatch::init(16UL, 0UL)`로 현재 스레드에 감시 루프를 준비합니다. `ExApp::initX11(this)`로 X 서버에 연결한 뒤 `ConnectionNumber(ExApp::x11.display)`가 반환하는 파일 디스크립터와 `onXeventSample`을 `ioAdd()`로 등록합니다. 프레임버퍼 구성에서는 `/dev/input/event2`와 `WatchApp::on_ev2dev`를 등록합니다.

[WatchDev::init()](../../../appdemo/src/watch.h)은 `hookStartup`, `hookProcess`, `hookCleanup`을 설정하고 `ExWatch::init(16UL, 32U*1024U*1024UL)`로 보조 스레드를 만듭니다. 보조 스레드에서 작업 결과를 표시할 때는 [수명 토큰을 붙인 ExPostMessage()](libex2-01.md#10-메시지-exmsg-exemitmessage)로 GUI 스레드에 결과를 보내 위젯을 갱신해주세요.

## 8. 예제 패턴

### 8.1 멤버 위젯과 버튼 만들기

[wndmain.cpp](../../../appdemo/src/view/wndmain.cpp)에서 `WndMain::initBtn()`과 `WndMain::onActBtns()`를 함께 보면 됩니다. `panes`와 `btns0`는 윈도우 클래스의 멤버입니다. `init()`으로 부모와 이름을 지정하고 `Ex_FocusRender`, `Ex_Selectable`, `Ex_AutoHighlight`를 설정한 뒤 `drawFunc`와 `Ex_CbActivate` 리스너를 연결합니다.

아래는 오른쪽 패널을 왼쪽으로 옮기는 동작만 따로 뽑은 예입니다. 초기화된 버튼과 패널을 넘겨 주세요. 패널은 버튼의 콜백이 실행되는 동안 유효해야 합니다.

```cpp
#include <ex.h>

void bindMoveLeft(ExWidget& button, ExWidget& panel) {
    button.setFlags(Ex_FocusRender | Ex_Selectable | Ex_AutoHighlight);
    button.addListener([](void* data, ExWidget*, ExCbInfo* info) -> uint32 {
        if (info->type == Ex_CbButRepeat ||
            (info->type == Ex_CbActivate && info->subtype == 0)) {
            auto& target = *static_cast<ExWidget*>(data);
            ExPoint pos(target.area.u.pt);
            pos.x -= 10;
            target.setPos(pos);
        }
        return Ex_Continue;
    }, static_cast<void*>(&panel), Ex_CbActivate);
}
```

누르고 있을 때는 `Ex_CbButRepeat`가 올 때마다 이동합니다. 짧게 누른 경우에는 `Ex_CbActivate`에서 `subtype`이 0일 때만 이동하므로 반복 후 손을 뗄 때 한 번 더 움직이지 않습니다. 원본의 공통 처리기는 `Ex_CbButPress`에서 `giveFocus()`도 호출합니다.

### 8.2 레이아웃 콜백

`WndMain::start()`의 필터가 `WM_CREATE`를 받으면 `window->layout(rc)`를 호출하고 `Ex_Break | Ex_Remove`를 반환해 필터 목록에서 스스로 빠집니다. 윈도우와 패널에는 각각 `Ex_CbLayout` 리스너가 등록되어 있습니다. 윈도우의 `onLayout()`에서 제목 영역과 여백을 빼고 `panes[0].layout()`을 호출하면 패널 쪽 리스너가 아래 버튼 5개를 배치합니다. 배치가 끝나면 `cbinfo->subtype`을 `Ex_LayoutDone`으로 설정합니다.

### 8.3 드래그로 위젯 옮기기

`WndMain::onActBkgd()`에서 `Ex_CbButPress`를 받으면 포인터 위치를 기억하고 `setCapture(&wgtBkgd)`로 캡처합니다. `Ex_CbPtrMove`가 오면 `Ex_ButPressed`를 확인하고 직전 좌표와 현재 좌표의 차이만큼 `setPos()`로 옮깁니다. 이동할 때마다 기준 좌표도 갱신합니다. 아래 패널, 백버퍼 뷰어, 설정 대화상자 제목 표시줄에서도 이 동작을 살펴볼 수 있습니다.

### 8.4 타이머 애니메이션

`timerToy.start(1U, 50U)`는 첫 호출까지 1ms, 이후 호출 간격을 50ms로 지정합니다. `onTimerToy()`에서 `timerToy.u32[0]`을 카운터로 사용해 글자의 불투명도와 크기를 바꾸고 `toy.damage()`를 호출합니다. 다음 그리기 때 `onDrawToy()`가 새 상태로 글자를 그립니다.

### 8.5 백버퍼 위젯

`wndBackBuf`는 360×240 크기의 `ExWindow`에 자체 `ExCanvas`를 붙인 백버퍼 위젯입니다. 화면에 직접 띄우지 않고 다른 위젯에서 그 결과를 합성합니다.

![25ms마다 백버퍼의 버튼이 움직이면 뷰어에 갱신을 요청하고 메인 윈도우가 그 위치에 백버퍼를 불투명도 75%로 합성합니다.](img/libex2-02-03-back-buffer.svg)

[onBackBufUpdater()](../../../appdemo/src/view/wndmain.cpp)는 버튼을 옮긴 뒤 `wndBackBuf.damage()`와 `wndBackBuf.flush()`를 호출합니다. `onFlushBackBuf()`가 `wndBackBuf.render()`를 마치면 `wgtBackViewer.damage()`로 뷰어를 갱신합니다. 메인 윈도우를 그릴 때 `onDrawBackBuf()`가 뷰어의 현재 위치에 표면을 놓고 `cr_paint_with_alpha(cr, .75)`로 합성합니다.

애니메이션의 20Hz와 백버퍼의 40Hz는 타이머 설정에서 계산한 호출 빈도입니다. 실제 초당 화면 갱신 횟수는 그리기 비용과 이벤트 처리 시간에 따라 달라집니다.

### 8.6 모달 대화상자

`btns1-1`을 누르면 `WgtSetup`을 동적으로 생성하고 `Ex_FreeMemory`를 설정합니다. 윈도우에 필터와 핸들러를 등록한 뒤 시험을 위해 500ms 동안 GUI Watch의 잠금을 풀고 기다립니다. X11에서는 [onXeventSample()](../../../libex2/exapp.cpp)로 버퍼에 남은 이벤트를 읽습니다. 이어서 대기 중인 마우스 메시지를 비우고 `ExModalBlock(&setup->ctrl)`을 호출합니다. 대화상자가 닫힐 때까지 모달 루프에서 계속 입력과 그리기를 처리합니다.

`src/view/wgtsetup.cpp`의 닫기 처리기는 `WM_CbRemove`를 게시한 뒤 `destroy()`와 `ExModalUnblock(&ctrl, (void*)0x3f)`를 호출합니다. 필터와 핸들러는 제거 메시지를 받으면 `Ex_Remove`를 반환합니다. 모달 호출이 반환된 뒤에는 해제 대상인 `setup`을 다시 참조하지 말아주세요.

### 8.7 키보드 필터

`WndMain::onFilter()`에서 `WM_KEYDOWN`과 `VK_*`를 확인합니다. 방향키와 Tab은 `moveFocus()`로 포커스를 옮기고 Enter와 Space는 포커스를 받은 위젯에 `invokeListener()`로 `Ex_CbActivate`를 보냅니다. Esc는 `ExQuitMainLoop()`를 호출하고 `Ex_Halt`를 반환합니다. 설정 대화상자가 열려 있으면 대화상자의 필터가 먼저 키를 처리합니다.

### 8.8 화면 출력 (LcdOut)

Linux에서는 `src/lcdout.cpp`의 `LcdOut::onFlush()`가 윈도우 캔버스를 출력 장치로 복사합니다. `render()`가 캔버스의 갱신 영역을 소비하면서 새로 드러난 영역도 그리므로 최종 결과를 `ExRegion`으로 받습니다. 핵심 흐름은 다음과 같습니다.

```text
ExRegion painted
  → window->render(painted)
  → painted.empty()이면 복사 생략
  → Cairo에 회전과 painted.extent 클립 적용
  → 윈도우 캔버스를 XImage 또는 mmap한 프레임버퍼에 복사
```

X11에서는 윈도우가 화면에 매핑된 상태인지 먼저 확인합니다. 회전이 없고 최종 영역의 경계 사각형이 이미지 안에 있으면 그 사각형만, 그 밖에는 전체 이미지를 `XPutImage()` 한 번으로 보냅니다. `XFlush()` 뒤에는 소켓에서 이미 Xlib 버퍼로 넘어온 이벤트가 남지 않도록 `onXeventSample()`도 호출합니다.

### 8.9 콘솔 명령 확장

`src/appdemo.cpp`의 `cmdline_callback_list`는 `ExCallbackList`입니다. 아래 예제의 `registerHello(cmdline_callback_list)`를 기존 명령 등록 코드 옆에서 호출해주세요. `hello a b`를 입력하면 인수 개수에 명령 이름까지 포함해 3을 출력합니다.

```cpp
#include <ex.h>
#include <cstdio>
#include <cstring>

static uint32 hello(void*, const int32* argc, const char** argv) {
    if (*argc == 0 || std::strcmp(argv[0], "hello") != 0)
        return Ex_Continue;
    std::printf("hello, %d args\n", *argc);
    return Ex_Break;
}

void registerHello(ExCallbackList& commands) {
    commands.add(hello, static_cast<void*>(nullptr));
}
```

자신이 처리하지 않는 명령은 `Ex_Continue`로 다음 콜백에 넘기고 처리한 명령은 `Ex_Break`로 전달을 멈춥니다.

## 9. 내 앱으로 시작하기

1. `appdemo`를 `myapp`으로 복사하고 최상위 `Makefile`의 `SUBDIRS`에 `myapp`을 추가해주세요. 병렬 빌드에서도 코어가 먼저 준비되도록 `myapp: libex2` 의존 관계를 지정해주세요.
2. `appdemo.cpp`의 예제 호출을 정리하고 설정 파일 이름, FIFO 경로, 사용할 화면·입력 장치와 리소스를 정해주세요.
3. `WndMain::start()`의 초기화 순서와 `flushFunc` 연결은 유지하면서 필요한 위젯과 레이아웃을 구성해주세요.
4. 통신이나 센서 처리처럼 오래 걸리는 작업은 별도 `ExWatch`에서 실행하고 완료 메시지를 GUI 스레드로 보내주세요.

## 마치며

appdemo는 작은 예제이지만 윈도우 생성, 콜백 연결, 타이머와 스레드 분리까지 실제 앱에 필요한 골격을 갖추고 있습니다. 새 프로젝트를 이 구조에서 시작하면 초기화 순서와 스레드 경계를 처음부터 다시 설계하지 않아도 됩니다.

다음 글에서는 이 예제의 버튼 동작을 처리하는 `ExCallback`의 설계를 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/appdemo`)
- [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)
- 라이선스: GPL-2.0+
