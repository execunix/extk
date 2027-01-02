# appdemo

[앱 색인](README.md) · [API 색인](../api/README.md) · [사용 예제](#examples) · [구현 따라가기](#구현-따라가기) · [English](../../en/app/appdemo.md)

`appdemo`는 `libex2`로 구현한 사용자 경험(UX) 예제입니다. 위젯 사이에서 포커스를 옮기거나 모달 대화상자를 열고 화면이 어떻게 바뀌는지 확인하면 됩니다.

## 구현 따라가기

| 코드 해설 | 주요 함수 |
| --- | --- |
| [01 · 실행 준비와 첫 화면](appdemo-01.md) | `WatchApp::runApp()` · `ExApp::runGui()` · `WatchGui::runGui()` · `WndMain::start()` |
| [02 · 위젯 트리와 패널 배치](appdemo-02.md) | `initBtn()` · `WndMain::onLayout()` |
| [03 · 버튼 입력과 포커스 이동](appdemo-03.md) | `onActBtns()` · `moveFocus()` |
| [04 · 팝업 메뉴와 모달 대화상자](appdemo-04.md) | `showPopup()` · `gWatchGui.runModal()` |
| [05 · 타이머와 화면 갱신](appdemo-05.md) | `sampleToy()` · `onDrawToy()` |
| [06 · 콘솔 명령과 종료 절차](appdemo-06.md) | `WatchApp::on_cmdline()` · `cmdline_coverage()` · `setHalt()` |

## Synopsis

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

Linux x86-64에서 `extk-1.2/`를 기준으로 실행합니다. 기본 GUI 모드에서는 메인 스레드가 공통 I/O를 처리하고 GUI 스레드가 윈도우와 위젯을 관리합니다. 화면 없이 [워치 시험](#watch-pilot)을 실행하려면 `--watch-pilot`을 사용합니다.

## watch-pilot

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin --watch-pilot)
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin --watch-pilot-batch)
```

Linux X11 또는 프레임버퍼 빌드에서 화면 없이 [워치 시험](../../../../appdemo/src/watchpilot.h)을 실행합니다. [ExWatchGroup](../api/ExWatch.md#exwatchgroup)이 입력 8개를 두 워치에 배정합니다. Main Watch의 1 ms 타이머가 이전 응답이 모두 도착한 뒤 다음 입력을 보냅니다. `--watch-pilot`에서 각 워치는 [post()](../api/ExWatch.md#post)로 결과를 전달합니다.

64회 모두 성공하면 `watch-pilot PASS replies=512 loads=14/14`를 출력하고 `0`을 반환합니다. 초기화, 입출력, 게시 또는 결과 검증에 실패하거나 제한 시간을 넘기면 `EXIT_FAILURE`를 반환합니다. `loads`는 두 워치에 각각 배정한 가중치의 합입니다.

`--watch-pilot-batch`에서는 각 워치가 같은 회차의 응답 4개를 모아 `postBatch()`로 전송합니다. 512개의 응답을 128번에 나눠 게시합니다. 성공 시 `watch-pilot-batch PASS replies=512 loads=14/14`를 출력합니다. 첫 응답을 즉시 처리하려면 응답을 하나씩 게시해주세요.

## Description

기본 크기 800 × 480픽셀의 윈도우에 메뉴와 버튼 패널을 표시합니다. 오른쪽 패널은 처음에 숨겨져 있습니다.
[메인 윈도우](../../../../appdemo/src/view/wndmain.cpp)는 글자와 메뉴, 백버퍼, 왼쪽 패널의 [타이머](../api/ExTimer.md#start)를 `gWatchApp`에 등록합니다. 메인 스레드가 경과 시간에 따라 값을 계산하면 GUI 스레드가 위젯에 반영하고 화면을 갱신합니다.
버튼으로 패널을 옮기거나 다시 그린 영역의 경계를 표시해 [화면 갱신](../api/ExWindow.md#render) 범위를 확인할 수 있습니다.

![하단의 Right Panel을 눌러 왼쪽과 오른쪽 패널을 모두 표시한 appdemo 화면](img/appdemo-panels.png)

아래쪽 버튼 줄에서 두 번째 버튼인 `Right Panel`을 누르면 그림처럼 오른쪽 패널이 나타납니다. 오른쪽 패널 `pan2`의 버튼 여섯 개 중 첫 번째가 `Run appcore`, 두 번째가 `Connect 4`입니다. `Right Panel`을 다시 누르면 패널 전체가 숨겨집니다.

`enum`은 버튼에 표시된 문구 대신 `btns0-1`(`Right Panel`), `btns2-0`(`Run appcore`), `btns2-1`(`Connect 4` 또는 `Disconnect`) 같은 위젯 이름을 출력합니다. 일부 코드 해설의 이전 화면에도 이 이름이 표시됩니다.

Linux 예제는 `extk-1.2/appdemo/`에서 실행합니다. 앱은 작업 디렉터리에서 `ex2demo.ini`를 읽고 씁니다.
기본 EXGL 빌드에서 [리소스 로더](../../../../appdemo/src/res.cpp)는 실행 파일과 같은 디렉터리에서 `.fonts`와 `.images` 팩을 찾습니다.
팩을 열지 못해 실행이 중단되면 팩 파일과 `EXGL_FONTS`, `EXGL_IMAGES` 설정을 확인해주세요.
Linux에서 원본 이미지를 읽는 빌드는 [작업 디렉터리](../../../../appdemo/src/env.cpp)를 기준으로 `../../res`, `../res`, `res` 순으로 검색합니다. 처음 찾은 디렉터리가 터미널의 `res.path`에 표시됩니다.

X11 윈도우 크기는 640×360부터 1280×720까지 조절할 수 있습니다. 윈도우가 숨겨지면 이미지 전송을 멈추고 다시 표시될 때 갱신합니다.
[GUI 스레드의 `gWatchGui`](../../../../appdemo/src/watch.cpp)가 [onXeventSample()](../api/Global.md#onxeventsample)으로 키 입력과 확정 문자, 버튼과 휠을 구분합니다.
누른 채 포커스를 잃으면 그 버튼의 동작을 취소합니다. [설계서](../../../../appdemo/SDD.md)에 입력과 표시 순서를 정리했습니다.

### RTTI와 예외

Linux에서는 `extk-1.2/`에서 `make appdemo CONF_RTTI=n CONF_EXCEPTIONS=n`을 실행하면 두 기능을 끕니다. 두 옵션의 기본값은 모두 `y`입니다. 같은 클래스 계층을 쓰는 앱과 라이브러리는 설정을 맞춰 빌드해주세요. Windows의 Visual Studio 2022·2026 프로젝트는 유니코드 문자 집합과 `/utf-8`을 사용합니다. MSBuild에서 `/p:CONF_RTTI=n /p:CONF_EXCEPTIONS=n`을 지정하면 같은 구성을 선택합니다. 일반 문자열은 UTF-8이며 Win32 호출에는 UTF-16을 사용합니다.

### EXGL

Linux의 `make appdemo`와 Visual Studio의 appdemo 프로젝트는 [EXGL](../../../../libex2/exgl/exglctx.cpp)을 기본으로 사용합니다. Linux에서 EXGL용 앱 실행 파일에는 `_exgl`을 붙입니다. `appdemo`의 EXGL 구성과 Cairo 구성은 같은 `libex2`를 사용합니다. Linux에서는 `make -C appdemo both`로 두 구성을 차례로 빌드합니다. MSBuild에서는 `/p:CONF_CAIRO=y`로 Cairo를 선택합니다. EXGL은 CPU로 픽셀을 그리며 [ExglCtx](../api/AppGl.md#exglctx)를 사용합니다. 선의 연결과 텍스트 위치는 Cairo와 다를 수 있습니다.

빌드 호스트에서 [exgl_bake](../../../../appdemo/tools/exgl_bake.cpp)가 FreeType으로 글꼴 비트맵을 만듭니다. 교차 빌드할 때 SDK가 `PKG_CONFIG_SYSROOT_DIR`을 설정하면 SDK 검색 경로를 빼고 호스트의 `/usr/bin/pkg-config`를 사용합니다. 호스트 도구를 직접 선택하려면 `HOSTCXX`와 `HOST_PKG_CONFIG`를 지정합니다. 기본 팩에는 인쇄 가능한 ASCII 95자와 ‘세계로한글콜백’ 7자가 들어 있습니다. 팩에 없는 글자는 `?`로 표시합니다.

앱은 메인 루프에 들어가기 전에 글꼴 팩과 배경 이미지를 읽고 캔버스와 출력 버퍼를 준비합니다. EXGL은 이미지를 알파 합성하거나 픽셀을 그릴 때 메모리를 동적으로 할당하지 않습니다. 위젯 생성, 팝업, 외부 라이브러리 호출에서는 별도 할당이 생길 수 있습니다. 글자 추가 방법과 고정 저장소의 한도는 [EXGL 안내서](../../../../appdemo/EXGL.md)에서 확인하면 됩니다.

소유자가 미리 준비한 팩은 [exglLoadFonts(data, bytes)](../../../../libex2/exgl/exglfont.h)로 연결합니다. 그리기 스레드를 시작하기 전에 `exglHasGlyphs(text)`로 문구에 필요한 글자가 모두 있는지 확인해주세요. 팩의 주소와 내용을 유지하고, 그리기 스레드를 종료하고 글꼴 연결을 해제한 뒤 `exglFreeFonts()`를 호출합니다. 픽셀 메모리도 직접 제공하려면 [ExImage::Buffer](../api/ExImage.md#init)로 [ExCanvas](../api/ExCanvas.md#init)를 초기화하면 됩니다.

자동 벡터화 효과가 작은 64비트 대상에서는 `EXGL_SIMD=packed`를 지정해 [이미지 합성](../../../../libex2/exgl/exglblend.h)을 시험할 수 있습니다. 이 경로는 CPU별 SIMD 내장 함수 없이 C++17의 64비트 정수 하나에 ARGB32 픽셀 두 개를 담아 계산합니다. `auto`는 이 경로를 선택하지 않습니다. 32비트 대상에서 `packed`를 지정하면 `scalar` 경로를 사용합니다.

## Controls

Windows와 X11에서는 메뉴 바로 위에 있는 높이 36픽셀의 [제목 위젯](../../../../appdemo/src/view/wndtitle.cpp)으로 메인 윈도우를 조작합니다. 윈도우가 최대화되어 있으면 먼저 원래 크기로 복원해주세요. fb0에서는 제목 위젯으로 윈도우를 이동하거나 테두리를 전환할 수 없습니다.

| 입력 | 동작 |
| --- | --- |
| 제목 위젯을 마우스 왼쪽 버튼으로 드래그 | 메인 윈도우를 옮깁니다. |
| 제목 위젯을 마우스 왼쪽 버튼으로 두 번 클릭 | 운영체제의 제목 표시줄과 테두리를 표시하거나 숨깁니다. 제목 위젯은 계속 표시됩니다. |
| 방향키, `Tab`, `Shift+Tab` | 메인 윈도우에서 버튼과 패널 사이의 포커스를 이동합니다. |
| `Home`, `Backspace` | 왼쪽 패널의 첫 버튼으로 포커스를 옮깁니다. |
| `Space`, `Enter` | 포커스가 있는 위젯을 활성화합니다. |
| 하단 `List Widgets` | 위젯 트리를 앞뒤 양방향으로 순회하고 결과를 터미널에 출력합니다. |
| 하단 `Right Panel` | 오른쪽 패널을 표시하거나 숨깁니다. |
| 하단 `Move Left`, `Move Right` | 오른쪽 패널을 왼쪽 또는 오른쪽으로 10픽셀씩 이동합니다. 길게 누르면 반복합니다. 4채널 통신 중에는 터미널 왼쪽에서만 이동합니다. |
| 왼쪽 `Animate` | 왼쪽 패널의 자동 이동을 시작하거나 중지합니다. |
| 왼쪽 `Setup` | [Setup](../../../../appdemo/src/view/wgtsetup.cpp) 대화상자를 엽니다. `TCP`에서 [4채널 통신](#connect-4)을 설정하고 [Stress Test](#stress-test)에서 통신과 렌더링 부하를 조절합니다. 제목을 끌어 이동하고 [오른쪽 위 `×` 또는 `Esc`](appdemo-04.md)로 닫아주세요. |
| 왼쪽 `Cursor` | Windows에서 포인터를 1초마다 앞뒤로 움직이는 타이머를 켜거나 끕니다. |
| 왼쪽 `Test Window` | 보조 윈도우 [WndTest](../../../../appdemo/src/view/wndtest.cpp)를 초기화합니다. Windows에서는 윈도우가 열리며 하단의 `Close`로 닫습니다. |
| 왼쪽 `Hold to Log` | 누르고 있으면 반복 입력 횟수를 로그에 출력합니다. |
| 왼쪽 `Draw Trace` | 다시 그리는 사각형의 테두리를 색으로 표시하거나 표시를 끕니다. |
| 오른쪽 `Run appcore` | [appcore 자체 시험](#run-appcore)을 실행하고 메인 윈도우 가운데에 결과를 표시합니다. |
| 오른쪽 `Connect 4` / `Disconnect` | 로컬 서버 한 개에 [TCP 연결 네 개를 열거나 닫습니다](#connect-4). |
| 시험 중 `Stop` 또는 `Esc` | 시험을 중지하고 결과 위젯을 닫습니다. |
| 시험 종료 후 `Close` 또는 `Esc` | 결과 위젯을 닫습니다. |
| [File → Exit](../../../../appdemo/src/view/wgtmenu.cpp), 하단 `Exit`, 메인 윈도우의 `Esc` | 앱을 종료합니다. |

Windows에서 일반 크기로 시작하면 제목 표시줄과 테두리를 숨깁니다. 최대화 상태로 다시 시작하면 복원 버튼이 보이도록 표시합니다. X11에서는 윈도우 관리자가 초기 표시 상태를 정하며, 전환 요청을 지원하지 않을 수도 있습니다. 테두리 표시 상태는 앱을 종료할 때 저장하지 않습니다.

실행 중 터미널의 표준 입력이나 `/tmp/appdemo.fifo`로 한 줄씩 명령을 전달할 수 있습니다. Main Watch가 입력을 읽어 `gWatchGui.post()`로 보내면 GUI 스레드에서 [명령 콜백](appdemo-06.md)을 실행합니다.
`enum`은 위젯 목록과 개수를, `dp`는 디버그 출력 수준을 출력합니다. `halt`로 종료를 요청합니다.
`cov`로 [명령 콜백 시험](appdemo-06.md#입력-버퍼에서-콜백까지)을 실행합니다.
빈 줄을 입력하면 직전 명령을 반복합니다.

## Environment

| 항목 | 설명 |
| --- | --- |
| `DISPLAY` | [X11 초기화](../../../../libex2/extk/exapp.cpp)에 사용할 X 서버를 지정합니다. 설정하지 않으면 `:0.0`에 접속을 시도합니다. 기본 화면은 24비트 또는 32비트 `TrueColor`여야 합니다. |
| `CONF_X11` | [빌드](../../../../appdemo/Makefile)할 때 `make`에 `CONF_X11=y`를 전달하면 X11을 사용합니다. 기본값은 fb0입니다. |
| `CONF_CAIRO` | GNU Make와 MSBuild에서 기본값 `n`은 EXGL을 선택합니다. `y`이면 `appdemo`가 [appgl.cpp](../../../../appcommon/appgl.cpp)를 컴파일하고 Cairo를 링크합니다. |
| `CONF_IMM_PACK` | EXGL 기본값은 `y`입니다. EXGL에서 `n`을 지정하거나 Cairo로 빌드하면 원본 BMP·PNG 파일과 두 디코더가 필요합니다. GNU Make에서는 이때 디코더를 하나라도 끄면 빌드를 중단합니다. |
| `CONF_IMM_BMP`, `CONF_IMM_PNG`, `CONF_IMM_JPEG` | 각 옵션의 기본값은 `y`입니다. PNG 설정은 저장에도 적용합니다. |
| `CONF_IMM_GIF` | 기본값은 `y`입니다. `n`이면 앱에서 GIF를 직접 읽을 수 없습니다. 호스트의 `exgl_bake`는 두 설정 모두에서 [GIF의 첫 프레임](../api/ExImage.md#load)을 팩에 넣을 수 있습니다. |
| `CONF_IMM_TIFF` | 기본값은 `y`입니다. `n`이면 앱에서 TIFF를 직접 읽을 수 없습니다. 호스트의 `exgl_bake`는 두 설정 모두에서 [Classic TIFF의 첫 페이지](../api/ExImage.md#load)를 팩에 넣을 수 있습니다. |
| `EXGL_IMAGES` | 실행할 때 기본 이미지 팩 대신 사용할 `.images` 경로를 지정합니다. |
| `EXGL_SIMD` | 공통 비트맵 연산과 EXGL 이미지 합성 경로를 빌드할 때 선택합니다. `auto`(기본값)는 컴파일 대상에 따라 ARM NEON, x86 SSE2 또는 일반 C++을 사용합니다. `scalar`는 명시적 SIMD 코드를 끕니다. `packed`는 64비트 대상에서 두 픽셀을 함께 처리하고 32비트 대상에서는 `scalar`를 사용합니다. `neon`은 ARM NEON을 지원하는 컴파일 대상과 실행 장치가 필요합니다. |
| `APPDEMO_BG_ALPHA` | Linux에서 시작할 때 배경 위젯의 불투명도를 0부터 255까지의 십진 정수로 설정합니다. 기본값은 75%입니다. 범위를 벗어나면 기본값을 유지합니다. |
| `APPDEMO_APPCORE` | `Run appcore`와 `Connect 4`로 실행할 파일의 경로입니다. 생략하면 [기본 위치](#appcore-연동-방법)에서 찾습니다. |
| `APPDEMO_CORE` | [appcore](appcore.md) TCP 서버의 숫자 IP 주소와 포트를 `127.0.0.1:5000` 형식으로 지정합니다. 비워 두면 제목 위젯에 표시할 연결만 생략합니다. 주소나 포트 형식이 잘못되면 초기화에 실패합니다. [연동 예제](#appcore)에서 확인하면 됩니다. |
| `EXGL_FONTS` | 실행할 때 기본 글꼴 팩 대신 사용할 `.fonts` 파일 경로를 지정합니다. |

## Files

| 경로 | 용도 |
| --- | --- |
| `./ex2demo.ini` | [환경 설정](../../../../appdemo/src/env.cpp)에서 윈도우 크기, 로캘, 화면 회전과 터치 방향 등을 읽습니다. 파일이 없으면 기본값을 사용하고 정상 종료 시 작업 디렉터리에 설정을 다시 씁니다. Linux에서 기존 파일을 읽는 중 오류가 발생하면 파일을 그대로 두고 `EXIT_FAILURE`로 종료합니다. |
| [`appdemo/res/font/`](../../../../appdemo/res/font/), [`appdemo/res/img/`](../../../../appdemo/res/img/) | 기본 EXGL은 빌드 호스트에서, Cairo는 실행할 때 원본 글꼴과 이미지를 읽습니다. |
| `.fonts`, `.images` | 실행 파일 옆에 글꼴 팩과 [이미지 팩](../../../../appdemo/tools/exgl_images.cpp)을 둡니다. Linux에서는 `_a.bin` 또는 `.bin`을, Windows에서는 `.exe`를 각 확장자로 바꿉니다. |
| `/tmp/appdemo.fifo` | [입력 처리기](../../../../appdemo/src/watch.cpp)는 경로가 비어 있으면 사용자 전용 FIFO를 만들고 종료할 때 삭제합니다. 기존 파일이나 FIFO가 있으면 그대로 두고 표준 입력만 사용합니다. |
| `/dev/watchdog` | X11과 fb0 모두에서 [워치독](../../../../appdemo/src/wdmgr.cpp) 장치 열기를 시도합니다. 열기에 실패해도 실행을 계속합니다. 열리면 제한 시간을 설정하고 종료 시 비활성화를 요청합니다. |
| `/dev/fb0`, `/dev/input/event2` | fb0 빌드에서 각각 화면 출력과 터치 입력에 사용합니다. [출력 코드](../../../../appdemo/src/lcdout.cpp)는 32비트 ARGB 형식과 드라이버의 행 간격을 사용합니다. 화면 매핑에 실패하거나 터치 좌표 범위를 읽을 수 없으면 시작을 중단합니다. [터치 처리기](../../../../appdemo/src/watch.cpp)는 큐가 가득 차면 여유가 생긴 뒤 입력을 이어 읽습니다. 입력이 유실되거나 장치가 끊기면 진행 중인 누름을 [취소](../api/Global.md#ex_ptrcancelled)하고 버튼 반복을 멈춥니다. |

## Exit status

[진입점](../../../../appdemo/src/appdemo.cpp)은 정상적으로 정리를 마치면 [ExMainLoop()](../api/Global.md#exmainloop)의 결과를 반환합니다. 콜백 등록이 남아 있으면 `EXIT_FAILURE`를 반환합니다.
정상 종료 시 반환값은 `0`입니다. Main Watch, X11 연결, 출력 표면 또는 메인 윈도우 초기화에 실패하거나 실행 중에 예외를 잡으면 `EXIT_FAILURE`를 반환합니다.
두 렌더러 모두 필수 글꼴이나 배경 이미지를 읽을 수 없거나 GUI 스레드를 시작할 수 없으면 메인 루프에 들어가기 전에 `EXIT_FAILURE`를 반환합니다. 예외 처리를 끄고 빌드하면 진입점에서 `catch`를 제외합니다. 설정 저장 실패는 종료 코드에 영향을 주지 않습니다.

## Examples

각 예제는 `extk-1.2/`에서 실행해주세요.

### X11에서 패널 이동 확인하기

[상위 Makefile](../../../../Makefile)의 `appdemo` 대상과 `make -C appdemo`는 모두 [앱의 빌드 규칙](../../../../appdemo/Makefile)에 따라 링크할 `libex2`를 준비합니다. 기본값은 정적 링크입니다. `LINK_LIBEX2_AR=n`을 지정하면 공유 라이브러리를 사용합니다.

```sh
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

`Right Panel`로 오른쪽 패널을 표시합니다. `Draw Trace`를 누른 뒤 `Move Left`를 길게 눌러 패널이 이동할 때 갱신되는 영역을 확인해주세요. `Esc`로 종료합니다.

### appcore 연동 방법

| 확인할 내용 | 시작 방법 | 결과를 보는 위치 |
| --- | --- | --- |
| 자체 시험 12개 | `Right Panel` → [Run appcore](#run-appcore) | 메인 윈도우 가운데의 판정과 합계 |
| 로컬 서버 한 개와 네 채널로 통신 | `Right Panel` → [Connect 4](#connect-4) | 오른쪽 반투명 터미널 4개 |
| 이미 실행 중인 서버 한 개와 통신 | [`APPDEMO_CORE`에 주소와 포트를 지정](#appcore)하고 `appdemo` 실행 | 제목 위젯의 `TX`, `RX`, `RTT`, `ERR` |

두 버튼은 `appcore`를 직접 시작합니다. 실행 파일이 기본 위치에 없으면 `APPDEMO_APPCORE`에 경로를 지정해주세요. 제목 위젯과 네 터미널은 동시에 사용할 수 있습니다.

X11을 사용하는 Linux x86-64에서 `extk-1.2/`로 이동한 뒤 두 앱을 각각 빌드하고 `appdemo`를 실행해주세요.

```sh
make appcore
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

[실행 파일을 찾는 함수](../../../../appdemo/src/coretest.cpp)는 두 버튼에 공통으로 적용됩니다. `APPDEMO_APPCORE`에 경로를 지정하면 그 파일을 사용합니다. 생략하면 다음 위치에서 찾습니다.

| 빌드 환경 | 기본 위치 |
| --- | --- |
| Linux x86-64 | `appdemo`와 같은 디렉터리의 `appcore_linux_x64_a.bin`을 먼저 찾고, 없으면 `appcore`를 찾습니다. 위 예에서는 `out/dbg/`입니다. |
| Windows | `appdemo`와 같은 디렉터리에서 `appcore.exe`, `appcore_win32_x64_a.exe` 순으로 찾습니다. |
| Visual Studio 2022·2026 | 위 두 파일이 없으면 같은 솔루션의 `appcore/x64/Debug/` 또는 `appcore/x64/Release/`에서 `appcore.exe`를 찾습니다. 두 프로젝트를 같은 x64 구성으로 빌드해주세요. |

### Run appcore

하단의 `Right Panel`을 누른 뒤 오른쪽 맨 위의 `Run appcore`를 눌러주세요. [실행 코드](../../../../appdemo/src/coretest.cpp)는 [appcore](appcore.md#controls)를 인자 없이 시작합니다. 전용 파이프로 자식 프로세스의 표준 입력에 `selftest` 한 줄을 쓰고 쓰기 쪽을 닫아 EOF를 전달합니다. 시험 결과는 표준 출력에서 읽습니다. [반투명 결과 위젯](../../../../appdemo/src/view/wgtcoretest.cpp)의 위쪽에는 통과(`PASS`), 실패(`FAIL`), 건너뜀(`SKIP`)의 합계가 표시됩니다. 그 아래에는 12개 항목의 판정이 두 열로 표시됩니다. 실제로 실행한 항목에는 소요 시간도 표시됩니다.

시험 중에도 다른 위젯을 조작할 수 있습니다. 시험 중에는 `Run appcore`를 다시 눌러도 새 프로세스를 시작하지 않습니다. 시험을 마치거나 중지한 뒤에는 다시 실행할 수 있습니다. 시험이 60초를 넘기면 실행을 중지하고 시간 초과를 알립니다.

자식 프로세스가 종료되면 [CoreReport](../../../../appdemo/src/corereport.h)가 [자체 시험 목록](../../../../appcore/src/protocol.h)의 12개 항목이 각각 한 번씩 나왔는지 검사하고 판정별 합계와 마지막 `SUMMARY` 한 줄, 종료 코드를 대조합니다. `SKIP`은 Windows에서 `local`과 `serial`만 허용합니다. 실패가 있으면 종료 코드 1, 없으면 0을 기대합니다. 결과가 맞지 않으면 `Incomplete report`, 판정이 한 건도 없으면 `No test results`가 표시됩니다.

![X11 EXGL 빌드에서 appcore 자체 시험 12개를 모두 통과한 결과 위젯](img/appdemo-selftest.png)

위 화면은 WSL의 x86-64 Linux에서 Xvfb로 실행한 예입니다. Windows에서는 `local`과 `serial`을 건너뜁니다. 자체 시험에는 `APPDEMO_CORE`나 별도로 실행 중인 TCP 서버가 필요하지 않습니다.

### Connect 4

하단의 `Right Panel`을 누른 뒤 오른쪽 두 번째 버튼 `Connect 4`를 눌러주세요. 메인 윈도우 오른쪽 절반에 반투명 터미널 네 개가 2행 2열로 나타납니다. 터미널 뒤로 애니메이션이 계속 보이고 오른쪽 버튼 패널은 터미널 왼쪽으로 이동합니다.

![애니메이션 위에 2행 2열로 배치한 반투명 터미널과 왼쪽으로 이동한 Disconnect 버튼](img/appdemo-channels.png)

각 [터미널](../../../../appdemo/src/view/wgtchannels.cpp)의 위쪽에는 채널 번호와 연결 상태가 표시됩니다. 연결되면 네 터미널의 `TCP` 옆에 같은 서버 포트 번호가 표시됩니다. 응답 순번(`RX`), 데이터 크기(`B`)와 왕복 시간이 위로 스크롤됩니다. 왕복 시간은 마이크로초(`us`)로 표시하고 10밀리초 이상이면 밀리초(`ms`)로 표시합니다.

아래쪽에는 초당 수신한 응답 수(`pps`)와 오류 수(`ERR`)가 표시됩니다. 응답 순번이 길거나 터미널이 좁아지면 가장 최근의 데이터 크기도 아래쪽에 표시합니다. 각 채널은 최근 응답을 최대 64개까지 보관합니다.

왼쪽 `Setup`을 누르고 첫 탭 `TCP`에서 `−` 또는 `+`를 눌러 미리 정한 값 중 하나를 선택해주세요. 키보드에서는 `Tab`이나 `↑`, `↓`로 항목을 선택하고 `←`, `→`로 값을 바꿉니다. `Home`과 `End`는 각각 최솟값과 최댓값을 선택합니다.

| 일반 모드의 TCP 탭 설정 | 선택할 수 있는 값 | 기본값 |
| --- | --- | --- |
| `Target rate` · 채널당 초당 패킷 수 | 1, 2, 5, 10, 20, 50, 100, 250, 500, 1000 | 10 |
| `Packet size` · 데이터 크기(바이트, [헤더 24바이트](../../../../appcore/src/protocol.h) 제외) | 1, 8, 32, 64, 128, 256, 512, 1024, 2048, 4096 | 256 |

기본 설정에서 `Packet size` 옆의 `+`를 한 번 눌러주세요. 네 채널에서 기존 요청의 응답을 모두 확인하면 `appdemo`가 새 설정을 한 번 보냅니다. 서버가 설정을 확인한 뒤 각 터미널에서 포트 번호는 그대로이고 `RX`가 증가하면서 본문 크기가 `256 B`에서 `512 B`로 바뀝니다.

`Disconnect`를 누르면 `WatchNet`이 네 연결을 정리하고 작업 스레드를 종료합니다. 버튼 패널이 제자리로 돌아가고 GUI 타이머가 서버 프로세스의 종료를 확인합니다.

### Stress Test

왼쪽 `Setup`을 열고 `F2` → `End`를 누르면 부하 시험이 켜집니다. 제목 위젯에 `STRESS`와 실측값이 표시됩니다. 처음에는 꺼져 있으며, `Off` 상태에서 세 항목을 미리 정할 수 있습니다.

![TCP 연결 없이 Stress Test를 켜고 반투명 레이어 네 개와 목표 60 FPS를 선택한 모습](img/appdemo-stress-setup.png)

| [설정](../../../../appdemo/src/view/wgtsetup.cpp) | 선택할 수 있는 값 | 처음 켰을 때 |
| --- | --- | --- |
| `In flight per channel` | 채널당 응답 대기 요청 1, 2, 4, 8, 16, 32, 64개 | 8개 |
| `Target FPS` | 초당 화면 갱신 목표 30, 60, 120회 | 60회 |
| `Blend layers` | 배경 위에 합성할 반투명 레이어 0, 1, 2, 4, 8, 16, 32개 | 4개 |
| `TCP` → `Target rate` | 일반 모드에 2,000, 5,000, 10,000 pps와 `Unlimited` 추가 | 켜기 전 값 |
| `TCP` → `Packet size` | 일반 모드에 8,192, 16,384, 32,768, 65,536바이트 추가 | 켜기 전 값 |

1. 화면 부하만 시험하려면 네 채널을 연결하지 않고 `Target FPS`와 `Blend layers`를 조절해주세요. `0`은 추가 합성을 끕니다.
2. 통신 부하를 더하려면 두 앱을 같은 버전으로 빌드하고 `Right Panel` → `Connect 4`를 눌러주세요. `Setup`에서 `F2`로 동시 요청 수를, `F1`로 전송률과 본문 크기를 조절합니다. `↓`로 다음 항목을 선택하고 `End`로 최댓값을 선택합니다. `Unlimited`에서도 채널당 동시 요청 수와 소켓 버퍼의 한도를 지킵니다.
3. `Esc`는 팝업만 닫습니다. `Disconnect`로 통신을 종료해도 화면 부하 시험은 계속됩니다. `Setup`에서 `F2` → `Home`을 누르면 부하 시험이 꺼지고 이전 TCP 설정과 채널당 동시 요청 한 개가 복원됩니다.

![전송률 무제한, 64 KiB 본문, 채널당 동시 요청 64개, 목표 120 FPS, 레이어 32개로 동작하는 네 터미널과 상단 지표](img/appdemo-stress.png)

두 화면은 WSL의 Linux x86-64에서 Xvfb와 EXGL Release 빌드를 사용한 800×480 예입니다. [상단 지표](../../../../appdemo/src/view/stressmeter.cpp)는 약 1초 간격으로 갱신됩니다. `APPDEMO_CORE`로 연결한 서버가 있으면 연결을 유지하고 그 상태 표시는 부하 시험을 끌 때 복원합니다.

| 표시 | 측정 기준 |
| --- | --- |
| `APP CPU` | `appdemo`의 프로세스 CPU 시간을 경과 시간과 논리 프로세서 수로 나눈 백분율입니다. `appcore` 프로세스는 제외합니다. |
| `FPS` | 예약한 갱신 중 제목 위젯을 그린 초당 횟수와 목표값입니다. 실제 모니터 주사율과는 다릅니다. |
| `RX pps`, `RX MiB/s` | 네 채널에서 검증을 마친 초당 응답 수와 수신 본문 크기의 합계입니다. 송신량과 헤더는 제외합니다. |
| `RTT ms` | 측정 구간에 검증한 모든 응답의 평균 왕복 시간입니다. |
| `ERR` | 네 채널의 누적 통신 오류 수와 클라이언트 초기화 실패 건수의 합계입니다. 공유 서버가 중지되면 1을 더합니다. |

### 4채널 연동 구조

![appdemo의 GUI 스레드는 서버 하나를 파이프로 제어합니다. 두 앱의 WatchNet은 각각 같은 서버 포트로 연결한 소켓 네 개를 감시합니다.](img/appdemo-appcore.svg)

[구조도 원본 보기](img/appdemo-appcore.svg) · [연결과 설정 변경 순서도](appcore.md#4채널-처리-순서)

`Connect 4`는 [실행 파일](#appcore-연동-방법)을 찾아 `appcore` 하나를 인자 없이 시작합니다. 두 앱에서 각각 `WatchNet` 스레드 하나가 소켓을 관리합니다. `appdemo`는 운영체제가 배정한 `127.0.0.1`의 한 포트에 소켓 네 개를 연결합니다. [TCP 서버](appcore.md#tcp-동시-접속)는 수락한 네 소켓을 같은 `IoMux`에 등록하며 동시 연결을 최대 16개까지 처리합니다. `APPDEMO_CORE`로 지정한 [제목 위젯의 TCP 연결](#appcore)은 Main Watch에서 별도로 처리합니다.

`appdemo`는 자식 프로세스의 표준 입력과 표준 출력에 각각 연결한 익명 파이프로 [제어 명령](appcore.md#controls)과 응답을 주고받습니다. 시험 데이터는 TCP로 주고받습니다. Linux의 `/tmp/appdemo.fifo`는 `appdemo` 자체에 명령을 보내는 별도 경로입니다.

| 동작 | 자식의 표준 입력 | 자식의 표준 출력과 처리 |
| --- | --- | --- |
| 서버 시작 | `tcp listen 0` | `READY tcp <port>`에서 서버 포트를 읽습니다. |
| 최초 설정과 설정 변경 | `set <pps> <payload_bytes>` | 같은 값의 `SET tcp <pps> <payload_bytes>`를 확인한 뒤 전송합니다. 기본 응답은 `SET tcp 10 256`입니다. |
| [부하 시험](#stress-test) | `set <pps> <payload_bytes> <window>` | [세 값이 모두 일치](appcore.md#4채널-처리-순서)해야 전송합니다. `0` pps는 무제한입니다. |
| `Disconnect` | `halt` | 공유 서버가 종료됩니다. |

[GUI 스레드](../../../../appdemo/src/view/wgtchannels.cpp)는 일반 모드에서 33 ms 간격으로, 부하 시험 중에는 목표 FPS에 맞춰 상태를 확인합니다. [`WatchNet::syncChannels()`](../../../../appdemo/src/watchnet.h)는 한 번의 잠금으로 네 채널에 공통 설정을 전달하고 최신 응답을 복사합니다. `WatchNet::applyChannels()`가 작업 스레드에서 소켓을 관리합니다. GUI 스레드는 잠금을 풀고 변경된 터미널을 그립니다.

[gWatchNet](../../../../appdemo/src/watch.cpp)은 정적 `WatchNet::Storage`를 사용합니다. [워치 저장소](../api/ExWatch.md#init)는 입출력 슬롯 64개와 게시 큐 64칸을 제공합니다. [네 채널](../../../../appdemo/src/watchnet.h)은 각각 독립된 송수신 링과 [미확인 요청 목록](appcore.md#미확인-요청과-응답-기한)을 사용합니다. 같은 워치에서 한 번에 한 채널씩 처리하므로 프레임 조립 버퍼는 하나를 공유합니다.

[CoreClient](../../../../appdemo/src/coreclient.h)는 일반 모드에서 채널마다 요청 한 건의 응답을 검증한 뒤 다음 요청을 보냅니다. 기본 목표는 합계 40 pps입니다. 서버의 `status`에 나오는 `pps`는 채널당 목표값이고, 터미널 하단의 `pps`는 초당 수신한 유효 응답 수입니다.

설정을 바꿀 때 초기화에 실패했거나 재시도 중인 채널이 있으면 네 채널을 모두 중지합니다. 통신이 끊겨 응답을 검증하지 못한 요청은 재접속 뒤에도 미확인 상태로 남습니다. 이 경우에도 새 설정을 보내지 않습니다. `Disconnect`와 `Connect 4`를 차례로 눌러 새 세션을 시작해주세요.

| 화면 표시 | 확인할 내용 |
| --- | --- |
| `Connecting` | 서버가 준비되고 설정과 TCP 연결을 마칠 때까지 기다립니다. |
| `Retrying` | TCP 연결이나 응답 검증에 실패했습니다. 클라이언트가 1초 뒤 다시 연결합니다. |
| `Stopped` | 한 채널만 중지되면 소켓 초기화 오류를 확인합니다. 네 채널이 모두 중지되면 실행 파일 경로, `WatchNet`과 [서버의 설정 응답](appcore.md#4채널-처리-순서)을 확인합니다. 원인을 해결한 뒤 `Disconnect`와 `Connect 4`를 차례로 누르면 서버가 다시 시작됩니다. |

### appcore

메인 윈도우의 제목 위젯에 `appcore TCP`와 함께 보낸 요청 수(`TX`), 확인한 응답 수(`RX`), 최근 왕복 시간(`RTT`, ms)과 오류 수(`ERR`)가 표시됩니다.
X11을 사용하는 Linux x86-64에서 두 터미널 모두 `extk-1.2/`에서 시작해주세요. 첫 번째 터미널에서 [appcore](appcore.md#examples)를 TCP 서버로 실행합니다.

```sh
make appcore
out/dbg/appcore_linux_x64_a.bin --server --test tcp --port 5000
```

`READY tcp 5000`이 나오면 두 번째 터미널에서 다음 명령으로 실행해주세요.

```sh
make CONF_X11=y appdemo
(cd appdemo && APPDEMO_CORE=127.0.0.1:5000 ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

Main Watch의 [CoreClient](../../../../appdemo/src/coreclient.h)는 본문이 256바이트인 요청을 보내고 응답을 확인한 뒤 100 ms 후에 다음 요청을 보냅니다.
첫 번째 터미널에서 `Ctrl+C`로 서버를 중단하면 `retry`가 표시됩니다. 연결이나 응답을 3초 동안 기다려도 완료되지 않거나 오류가 발생하면 1초 후에 다시 연결합니다.
서버를 다시 실행하면 새 세션에서 순번은 1부터 시작하고 누적 건수는 유지됩니다. [GUI 스레드](../../../../appdemo/src/view/wndmain.cpp)는 최신 상태가 바뀌면 제목 위젯을 갱신합니다.

### 오른쪽 패널의 표시 상태 확인하기

X11 데모를 실행하고 윈도우가 열릴 때까지 기다려주세요. 이 인스턴스가 `/tmp/appdemo.fifo`를 사용 중일 때 다른 터미널에서 다음 명령을 실행합니다. `Right Panel`을 누른 뒤 같은 명령을 한 번 더 실행합니다.

```sh
test -p /tmp/appdemo.fifo && printf 'enum\n' > /tmp/appdemo.fifo
```

앱을 실행한 터미널에서 `[ ] pan2`가 `[*] pan2`로 바뀝니다. 두 번 모두 마지막 줄은 `enum: total 31 widgets`입니다. 패널을 숨겨도 자식 버튼은 트리에 남으므로 화면 표시 여부는 부모 `pan2`의 표시 플래그까지 확인해주세요.

### x86-64 프레임버퍼 장치에서 실행하기

화면과 터치 장치가 위 경로에 연결되어 있고 그 장치에 접근할 수 있는 환경에서 실행합니다.

```sh
make CONF_X11=n appdemo
(cd appdemo && ../out/dbg/appdemo_fb0_x64_exgl_a.bin)
```

### X11에서 EXGL로 실행하기

Linux x86-64의 `extk-1.2/`에서 다음 명령으로 정적 `libex2`를 링크한 데모를 실행해보면 됩니다.

```sh
make CONF_X11=y appdemo CONF_CAIRO=n
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

공유 라이브러리로 시험하려면 `make`에 `LINK_LIBEX2_AR=n`을 추가하고 `out/dbg`를 라이브러리 검색 경로에 넣은 뒤 `appdemo_x11_x64_exgl.bin`을 실행해주세요.

Cairo와 EXGL은 같은 출력 디렉터리를 쓸 수 있습니다. `EXGL_SIMD`를 바꿔도 파일 이름의 `_exgl` 부분은 그대로입니다. NEON을 지원하는 ARM 장치에서 비교할 때는 빌드마다 `EXGL_SIMD=scalar OUTDIR="$PWD/out/scalar"`와 `EXGL_SIMD=neon OUTDIR="$PWD/out/neon"`처럼 서로 다른 출력 디렉터리를 지정해주세요.

### EXGL 합성 성능 비교하기

x86-64 Linux에서 GCC를 사용해 `scalar`와 `packed`의 합성 시간을 비교할 수 있습니다. 두 빌드는 GCC의 자동 벡터화를 끄고, 비교 기준인 Cairo와 기본 EXGL은 기존 최적화 설정을 유지합니다. `extk-1.2/`에서 다음 명령을 실행해주세요.

```sh
out=$(mktemp -d)
out=$(realpath "$out")
make -C appdemo both CONF_X11=n RELEASE_BUILD=y OUTDIR="$out/base"
for mode in scalar packed; do
    make appdemo CONF_X11=n RELEASE_BUILD=y CONF_CAIRO=n EXGL_SIMD="$mode" \
        CXX='g++ -fno-tree-vectorize' OUTDIR="$out/$mode"
done
APPDEMO_BG_ALPHA=173 PROFILE=1 SCALAR_BUILD="$out/scalar" PACKED_BUILD="$out/packed" \
    bash appdemo/tests/render_bench.sh "$out/base" "$out/results"
```

[측정 스크립트](../../../../appdemo/tests/render_bench.sh)는 화면에 출력하지 않고 800×480 버퍼에 그립니다. `$out/results/summary.csv`에서 `over173`의 실행 시간을 마이크로초 단위로 비교하면 됩니다. 이 시험은 불투명 이미지에 173/255의 가중치를 적용해 합성합니다. 그리는 동안 메모리를 할당한 횟수는 `$out/results/alloc.csv`에 기록됩니다. 단독 합성은 매번 배경을 복원한 뒤 시간을 측정합니다. `alpha_pixels.csv`에는 173/255로 불투명 이미지와 픽셀별 알파 이미지를 한 번씩 합성한 결과의 해시가 기록됩니다.

## Classification

Linux와 Windows용 대화형 GUI 예제입니다. C++17과 `libex2`를 사용하며 기본 빌드는 `libex2`를 정적으로 링크합니다.

## See also

[appdemo 빌드와 조작](../../../extk.api/intro/appdemo-01.md) · [두 스레드의 시작과 종료](../../../extk.api/intro/appdemo-02.md) · [예제 패턴](../../../extk.api/intro/appdemo-03.md) · [콜백 설계](../../../extk.api/intro/libex2-02.md) · [이벤트 루프와 스레드](../../../extk.api/intro/libex2-03.md) · [그리기와 부분 갱신](../../../extk.api/intro/libex2-04.md)

[appdemo2](appdemo2.md) · [apptetris](apptetris.md) · [ExWindow::giveFocus()](../api/ExWindow.md#givefocus) · [gWatchGui.runModal()](../api/ExWatch.md#beginmodal) · [ExWidget::damage()](../api/ExWidget.md#damage)
