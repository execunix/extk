# appdemo

[앱 색인](README.md) · [API 색인](../api/README.md) · [사용 예제](#examples) · [구현 따라가기](#구현-따라가기) · [English](../../en/app/appdemo.md)

`appdemo`는 `libex2`로 사용자 경험(UX)을 구현한 예제입니다. 위젯에 입력하면 포커스가 이동하거나 모달 대화상자가 열리고 화면이 갱신됩니다.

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

![appdemo 하단의 btns0-1을 눌러 양쪽에 버튼 패널을 표시한 화면](img/appdemo-panels.png)

하단에서 두 번째 버튼 `btns0-1`을 누른 화면입니다. 오른쪽 패널 `pan2`에는 `btns2-0`부터 `btns2-5`까지 여섯 버튼이 있습니다. `btns0-1`을 다시 누르면 패널 전체가 숨겨집니다.

Linux 예제는 `extk-1.2/appdemo/`에서 실행합니다. 앱은 작업 디렉터리에서 `ex2demo.ini`를 읽고 씁니다.
기본 EXGL 빌드에서 [리소스 로더](../../../../appdemo/src/res.cpp)는 실행 파일과 같은 디렉터리에서 `.fonts`와 `.images` 팩을 찾습니다.
팩을 열지 못해 실행이 중단되면 팩 파일과 `EXGL_FONTS`, `EXGL_IMAGES` 설정을 확인해주세요.
Linux에서 원본 이미지를 읽는 빌드는 [작업 디렉터리](../../../../appdemo/src/env.cpp)를 기준으로 `../../res`, `../res`, `res` 순으로 검색합니다. 처음 찾은 디렉터리가 터미널의 `res.path`에 표시됩니다.

X11 윈도우 크기는 640×360부터 1280×720까지 조절할 수 있습니다. 윈도우가 숨겨지면 이미지 전송을 멈추고 다시 표시될 때 갱신합니다.
[GUI 스레드의 `gWatchGui`](../../../../appdemo/src/watch.cpp)가 [onXeventSample()](../api/Global.md#onxeventsample)으로 키 입력과 확정 문자, 버튼과 휠을 구분합니다.
누른 채 포커스를 잃으면 그 버튼의 동작을 취소합니다. [설계서](../../../../appdemo/SDD.md)에 입력과 표시 순서를 정리했습니다.

### RTTI와 예외

Linux에서는 `extk-1.2/`에서 `make appdemo CONF_RTTI=n CONF_EXCEPTIONS=n`을 실행하면 두 기능을 끕니다. 두 옵션의 기본값은 EXGL에서 `n`, Cairo에서 `y`입니다. 같은 클래스 계층을 쓰는 앱과 라이브러리는 설정을 맞춰 빌드해주세요. Windows의 Visual Studio 2022·2026 프로젝트는 유니코드 문자 집합과 `/utf-8`을 사용합니다. MSBuild에서 `/p:CONF_RTTI=n /p:CONF_EXCEPTIONS=n`을 지정하면 같은 구성을 선택합니다. 일반 문자열은 UTF-8이며 Win32 호출에는 UTF-16을 사용합니다.

### EXGL

Linux의 `make appdemo`와 Visual Studio의 appdemo 프로젝트는 [EXGL](../../../../libex2/exgl.cpp)을 기본으로 사용합니다. Linux에서 EXGL 파일명에는 `_exgl`을 붙입니다. EXGL은 CPU로 픽셀을 그리며 데모에 필요한 [ExCairo](../api/ExCairo.md)와 `cr_*` 기능을 지원합니다. 선의 연결과 텍스트 위치는 Cairo와 다를 수 있습니다.

빌드 호스트에서 [exgl_bake](../../../../appdemo/tools/exgl_bake.cpp)가 FreeType으로 글꼴 비트맵을 만듭니다. 교차 빌드할 때는 `HOSTCXX`와 `HOST_PKG_CONFIG`가 호스트의 C++ 컴파일러와 `pkg-config`를 가리키도록 설정해주세요. 기본 팩에는 인쇄 가능한 ASCII 95자와 ‘세계로한글콜백’ 7자가 들어 있습니다. 팩에 없는 글자는 `?`로 표시합니다.

앱은 메인 루프에 들어가기 전에 글꼴 팩과 배경 이미지를 읽고 캔버스와 출력 버퍼를 준비합니다. EXGL은 이미지를 알파 합성하거나 픽셀을 그릴 때 메모리를 동적으로 할당하지 않습니다. 위젯 생성, 팝업, 외부 라이브러리 호출에서는 별도 할당이 생길 수 있습니다. 글자 추가 방법과 고정 저장소의 한도는 [EXGL 안내서](../../../../appdemo/EXGL.md)에서 확인하면 됩니다.

자동 벡터화 효과가 작은 64비트 대상에서는 `EXGL_SIMD=packed`를 지정해 [이미지 합성](../../../../libex2/exglblend.h)을 시험할 수 있습니다. 이 경로는 CPU별 SIMD 내장 함수 없이 C++17의 64비트 정수 하나에 ARGB32 픽셀 두 개를 담아 계산합니다. `auto`는 이 경로를 선택하지 않습니다. 32비트 대상에서 `packed`를 지정하면 `scalar` 경로를 사용합니다.

## Controls

| 입력 | 동작 |
| --- | --- |
| 방향키, `Tab`, `Shift+Tab` | 메인 윈도우에서 버튼과 패널 사이의 포커스를 이동합니다. |
| `Home`, `Backspace` | 왼쪽 패널의 첫 버튼으로 포커스를 옮깁니다. |
| `Space`, `Enter` | 포커스가 있는 위젯을 활성화합니다. |
| 하단 `btns0-0` | 위젯 트리를 앞뒤 양방향으로 순회하고 결과를 터미널에 출력합니다. |
| 하단 `btns0-1` | 오른쪽 패널을 표시하거나 숨깁니다. |
| 하단 `btns0-2`, `btns0-3` | 오른쪽 패널을 왼쪽 또는 오른쪽으로 10픽셀씩 이동합니다. 길게 누르면 반복합니다. |
| 왼쪽 `btns1-0` | 왼쪽 패널의 자동 이동을 시작하거나 중지합니다. |
| 왼쪽 `btns1-1` | [Setup](../../../../appdemo/src/view/wgtsetup.cpp) 대화상자를 엽니다. 제목을 끌어 이동하고 [`close` 또는 `Esc`](appdemo-04.md)로 닫아주세요. |
| 왼쪽 `btns1-5` | 다시 그리는 사각형의 테두리를 색으로 표시하거나 표시를 끕니다. |
| [File → Exit](../../../../appdemo/src/view/wgtmenu.cpp), 하단 `btns0-4`, 메인 윈도우의 `Esc` | 앱을 종료합니다. |

실행 중 터미널의 표준 입력이나 `/tmp/appdemo.fifo`로 한 줄씩 명령을 전달할 수 있습니다. Main Watch가 입력을 읽어 `gWatchGui.post()`로 보내면 GUI 스레드에서 [명령 콜백](appdemo-06.md)을 실행합니다.
`enum`은 위젯 목록과 개수를, `dp`는 디버그 출력 수준을 출력합니다. `halt`로 종료를 요청합니다.
`cov`로 [명령 콜백 시험](appdemo-06.md#입력-버퍼에서-콜백까지)을 실행합니다.
빈 줄을 입력하면 직전 명령을 반복합니다.

## Environment

| 항목 | 설명 |
| --- | --- |
| `DISPLAY` | [X11 초기화](../../../../libex2/exapp.cpp)에 사용할 X 서버를 지정합니다. 설정하지 않으면 `:0.0`에 접속을 시도합니다. 기본 화면은 24비트 또는 32비트 `TrueColor`여야 합니다. |
| `CONF_X11` | [빌드](../../../../appdemo/Makefile)할 때 `make`에 `CONF_X11=y`를 전달하면 X11을 사용합니다. 기본값은 fb0입니다. |
| `RENDERER` | 기본값은 `exgl`입니다. Linux에서 `both`는 두 구성을 빌드합니다. Cairo를 선택하려면 `RENDERER=cairo`를 지정합니다. MSBuild에서는 `/p:RENDERER=cairo`를 사용합니다. |
| `CONF_IMAGE_PACK` | EXGL 기본값은 `y`입니다. `n`이면 원본 BMP·PNG 파일과 두 디코더가 필요합니다. |
| `CONF_IMAGE_BMP`, `CONF_IMAGE_PNG`, `CONF_IMAGE_JPEG` | 기본 EXGL에서는 BMP만 켜며 Cairo에서는 세 디코더를 모두 켭니다. PNG 설정은 저장에도 적용합니다. |
| `EXGL_IMAGES` | 실행할 때 기본 이미지 팩 대신 사용할 `.images` 경로를 지정합니다. |
| `EXGL_SIMD` | 공통 비트맵 연산과 EXGL 이미지 합성 경로를 빌드할 때 선택합니다. `auto`(기본값)는 컴파일 대상에 따라 ARM NEON, x86 SSE2 또는 일반 C++을 사용합니다. `scalar`는 명시적 SIMD 코드를 끕니다. `packed`는 64비트 대상에서 두 픽셀을 함께 처리하고 32비트 대상에서는 `scalar`를 사용합니다. `neon`은 ARM NEON을 지원하는 컴파일 대상과 실행 장치가 필요합니다. |
| `APPDEMO_BG_ALPHA` | Linux에서 시작할 때 배경 위젯의 불투명도를 0부터 255까지의 십진 정수로 설정합니다. 기본값은 75%입니다. 범위를 벗어나면 기본값을 유지합니다. |
| `APPDEMO_CORE` | [appcore](appcore.md) TCP 서버의 숫자 IP 주소와 포트를 `127.0.0.1:5000` 형식으로 지정합니다. 비워 두면 통신을 시작하지 않습니다. 주소나 포트 형식이 잘못되면 초기화에 실패합니다. [연동 예제](#appcore)에서 확인하면 됩니다. |
| `EXGL_FONTS` | 실행할 때 기본 글꼴 팩 대신 사용할 `.fonts` 파일 경로를 지정합니다. |

## Files

| 경로 | 용도 |
| --- | --- |
| `./ex2demo.ini` | [환경 설정](../../../../appdemo/src/env.cpp)에서 윈도우 크기, 로캘, 화면 회전과 터치 방향 등을 읽습니다. 파일이 없으면 기본값을 사용하고 정상 종료 시 작업 디렉터리에 설정을 다시 씁니다. |
| [`appdemo/res/font/`](../../../../appdemo/res/font/), [`appdemo/res/img/`](../../../../appdemo/res/img/) | 기본 EXGL은 빌드 호스트에서, Cairo는 실행할 때 원본 글꼴과 이미지를 읽습니다. |
| `.fonts`, `.images` | 실행 파일 옆에 글꼴 팩과 [이미지 팩](../../../../appdemo/tools/exgl_images.cpp)을 둡니다. Linux에서는 `_a.bin` 또는 `.bin`을, Windows에서는 `.exe`를 각 확장자로 바꿉니다. |
| `/tmp/appdemo.fifo` | [입력 처리기](../../../../appdemo/src/watch.cpp)는 경로가 비어 있으면 사용자 전용 FIFO를 만들고 종료할 때 삭제합니다. 기존 파일이나 FIFO가 있으면 그대로 두고 표준 입력만 사용합니다. |
| `/dev/watchdog` | X11과 fb0 모두에서 [워치독](../../../../appdemo/src/wdmgr.cpp) 장치 열기를 시도합니다. 열기에 실패해도 실행을 계속합니다. 열리면 제한 시간을 설정하고 종료 시 비활성화를 요청합니다. |
| `/dev/fb0`, `/dev/input/event2` | fb0 빌드에서 각각 화면 출력과 터치 입력에 사용합니다. [출력 코드](../../../../appdemo/src/lcdout.cpp)는 32비트 ARGB 형식과 드라이버의 행 간격을 사용합니다. 화면 매핑에 실패하거나 터치 좌표 범위를 읽을 수 없으면 시작을 중단합니다. |

## Exit status

[진입점](../../../../appdemo/src/appdemo.cpp)은 정상적으로 정리를 마치면 [ExMainLoop()](../api/Global.md#exmainloop)의 결과를 반환합니다. 콜백 등록이 남아 있으면 `EXIT_FAILURE`를 반환합니다.
정상 종료하면 `0`을 반환합니다. Main Watch, X11 연결, 출력 표면 또는 메인 윈도우 초기화에 실패하거나 실행 중 예외를 잡으면 `EXIT_FAILURE`를 반환합니다.
두 렌더러 모두 필요한 글꼴이나 배경 이미지를 읽지 못하거나 GUI 스레드를 시작하지 못하면 메인 루프에 들어가기 전에 `EXIT_FAILURE`를 반환합니다. 예외 처리를 끈 구성에서는 진입점의 `catch`를 제외합니다. 설정 저장 실패는 종료 코드에 반영하지 않습니다.

## Examples

각 예제는 `extk-1.2/`에서 실행해주세요.

### X11에서 패널 이동 확인하기

[상위 Makefile](../../../../Makefile)의 `appdemo` 대상이 같은 구성의 `libex2`를 먼저 빌드합니다.

```sh
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

`btns0-1`로 오른쪽 패널을 표시합니다. `btns1-5`를 누른 뒤 `btns0-2`를 길게 눌러 패널이 이동할 때 갱신되는 영역을 확인해주세요. `Esc`로 종료합니다.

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

Main Watch의 [CoreClient](../../../../appdemo/src/coreclient.h)는 본문이 256바이트인 요청을 보내고 응답을 확인한 뒤 100ms 후에 다음 요청을 보냅니다.
첫 번째 터미널에서 `Ctrl+C`로 서버를 중단하면 `retry`가 표시됩니다. 연결이나 응답을 3초 동안 기다려도 완료되지 않거나 오류가 발생하면 1초 후에 다시 연결합니다.
서버를 다시 실행하면 새 세션에서 순번은 1부터 시작하고 누적 건수는 유지됩니다. [GUI 스레드](../../../../appdemo/src/view/wndmain.cpp)는 최신 상태가 바뀌면 제목 위젯을 갱신합니다.

### 오른쪽 패널의 표시 상태 확인하기

X11 데모를 실행하고 윈도우가 열릴 때까지 기다려주세요. 이 인스턴스가 `/tmp/appdemo.fifo`를 사용 중일 때 다른 터미널에서 다음 명령을 실행합니다. `btns0-1`을 누른 뒤 같은 명령을 한 번 더 실행합니다.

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
make CONF_X11=y appdemo RENDERER=exgl
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

공유 라이브러리로 시험하려면 `make`에 `LINK_LIBEX2_AR=n`을 추가하고 `out/dbg`를 라이브러리 검색 경로에 넣은 뒤 `appdemo_x11_x64_exgl.bin`을 실행해주세요.

Cairo와 EXGL은 같은 출력 디렉터리를 쓸 수 있습니다. `EXGL_SIMD`를 바꿔도 파일 이름의 `_exgl` 부분은 그대로입니다. NEON을 지원하는 ARM 장치에서 비교할 때는 빌드마다 `EXGL_SIMD=scalar OUTDIR="$PWD/out/scalar"`와 `EXGL_SIMD=neon OUTDIR="$PWD/out/neon"`처럼 서로 다른 출력 디렉터리를 지정해주세요.

### EXGL 합성 성능 비교하기

x86-64 Linux에서 GCC를 사용해 `scalar`와 `packed`의 합성 시간을 비교할 수 있습니다. 두 빌드는 GCC의 자동 벡터화를 끄고, 비교 기준인 Cairo와 기본 EXGL은 기존 최적화 설정을 유지합니다. `extk-1.2/`에서 다음 명령을 실행해주세요.

```sh
out=$(mktemp -d)
for renderer in cairo exgl; do
    make appdemo CONF_X11=n RELEASE_BUILD=y RENDERER="$renderer" OUTDIR="$out/base"
done
for mode in scalar packed; do
    make appdemo CONF_X11=n RELEASE_BUILD=y RENDERER=exgl EXGL_SIMD="$mode" \
        CXX='g++ -fno-tree-vectorize' OUTDIR="$out/$mode"
done
APPDEMO_BG_ALPHA=173 PROFILE=1 SCALAR_BUILD="$out/scalar" PACKED_BUILD="$out/packed" \
    bash appdemo/tests/render_bench.sh "$out/base" "$out/results"
```

[측정 스크립트](../../../../appdemo/tests/render_bench.sh)는 화면에 출력하지 않고 800×480 버퍼에 그립니다. `$out/results/summary.csv`에서 불투명 이미지에 173/255 가중치를 적용한 `over173`의 시간을 마이크로초 단위로 비교하면 됩니다. 그리기 중 할당 횟수는 `$out/results/alloc.csv`에서 확인하면 됩니다. 단독 합성은 매번 배경을 복원한 뒤 시간을 측정합니다. `alpha_pixels.csv`에는 173/255로 불투명 이미지와 픽셀별 알파 이미지를 한 번씩 합성한 결과의 해시가 기록됩니다.

## Classification

Linux와 Windows용 대화형 GUI 예제입니다. C++17과 `libex2`를 사용하며 기본 빌드는 `libex2`를 정적으로 링크합니다.

## See also

[appdemo 빌드와 조작](../../../extk.api/intro/appdemo-01.md) · [두 스레드의 시작과 종료](../../../extk.api/intro/appdemo-02.md) · [예제 패턴](../../../extk.api/intro/appdemo-03.md) · [콜백 설계](../../../extk.api/intro/libex2-02.md) · [이벤트 루프와 스레드](../../../extk.api/intro/libex2-03.md) · [그리기와 부분 갱신](../../../extk.api/intro/libex2-04.md)

[appdemo2](appdemo2.md) · [apptetris](apptetris.md) · [ExWindow::giveFocus()](../api/ExWindow.md#givefocus) · [gWatchGui.runModal()](../api/ExWatch.md#beginmodal) · [ExWidget::damage()](../api/ExWidget.md#damage)
