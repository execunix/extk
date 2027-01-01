# [appdemo-01] extk appdemo 예제 사용법 (extk 1.2)

[English](en/appdemo-01.md)

[전체 목록](README.md) · 게시글 15 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=15) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-06.html) · [이전 글](libex2-06.md) · [다음 글](appdemo-02.md)

## 개요

**appdemo**는 `libex2`만으로 윈도우와 위젯을 구성해 사용자 경험(UX)을 구현한 예제입니다. 아래쪽 `Right Panel`을 눌러 오른쪽 패널을 표시한 뒤 `Move Left`나 `Move Right`를 길게 눌러보면 됩니다. 버튼 입력이 반복될 때마다 패널이 10픽셀씩 움직입니다. 이 동작을 콜백에서 처리하는 방법은 [예제 패턴과 내 앱 만들기](appdemo-03.md#1-멤버-위젯과-버튼-만들기)에서 확인하면 됩니다.

`ExButton` 같은 `libexux` 위젯의 사용법은 [appdemo2](appdemo2-01.md)에서 확인하면 됩니다. 두 앱은 빌드 대상과 명령이 다릅니다. 이 글의 `appdemo`는 `ex2demo.ini`와 `/tmp/appdemo.fifo`를 사용합니다.

함수 원형과 인자는 [libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)에서 확인하면 됩니다.

**핵심 요약**

- `appdemo`의 기본 렌더러는 EXGL입니다. `CONF_CAIRO=y`를 지정하면 `appdemo`가 Cairo를 링크합니다. 두 구성은 같은 `libex2`를 사용합니다.
- Linux에서는 실행한 터미널이나 `/tmp/appdemo.fifo`로 `enum`, `dp`, `halt` 명령을 보내 실행 중인 앱을 조회하고 종료할 수 있습니다.
- 이동 버튼을 길게 누르면 반복 입력이 들어올 때마다 오른쪽 패널이 10픽셀씩 움직입니다.

**목차**

1. [빌드](#1-빌드)
2. [실행](#2-실행)
3. [화면 구성과 조작](#3-화면-구성과-조작)
4. [런타임 명령 (stdin, FIFO)](#4-런타임-명령-stdin-fifo)

## 1. 빌드

### Linux에서 X11용으로 빌드하기

이 예제에서는 x86-64 Linux의 X11 환경에서 Cairo로 빌드해 실행합니다. Debian과 Ubuntu에서는 [libex2 빌드에 필요한 개발 패키지](libex2-06.md#2-기본-빌드-설정)와 `libcairo2-dev`를 설치해주세요. [기본 EXGL 구성](../../../appdemo/EXGL.md)으로 빌드하려면 `make CONF_X11=y appdemo`를 실행하면 됩니다. 실행 파일은 `out/dbg/appdemo_x11_x64_exgl_a.bin`입니다.

이 글의 빌드 명령은 배포판의 `extk-1.2/`에서 실행해주세요. [최상위 Makefile](../../../Makefile)에서 `appdemo`만 지정하거나 `make -C appdemo`로 직접 빌드하면 [앱의 Makefile](../../../appdemo/Makefile)이 선택한 링크 방식에 맞춰 [libex2](../../../libex2/Makefile)를 준비합니다. 출력 디렉터리가 비어 있어도 `-j`로 앱과 라이브러리를 병렬 컴파일하고, 두 작업이 끝나면 실행 파일을 만듭니다. 이 앱은 `libec2`와 `libexux`를 링크하지 않습니다.

```sh
make -j"$(nproc)" CONF_X11=y CONF_CAIRO=y appdemo
```

두 구성을 비교하려면 `make -C appdemo CONF_X11=y both`를 실행해주세요. GNU Make가 두 구성을 차례로 빌드하고 실행 파일 두 개를 같은 출력 디렉터리에 저장합니다.

| `CONF_CAIRO=y`와 함께 지정할 옵션 | 실행 파일과 연결 방식 |
| --- | --- |
| `CONF_X11=y` | `out/dbg/appdemo_x11_x64_a.bin`에 `libex2_x11_x64.a`를 정적으로 링크합니다. |
| `CONF_X11=y LINK_LIBEX2_AR=n` | `out/dbg/appdemo_x11_x64.bin`이 실행할 때 `libex2_x11_x64.so`를 불러옵니다. |
| `CONF_X11=y RELEASE_BUILD=y` | `out/rel/appdemo_x11_x64_a.bin`을 `-O2`로 빌드합니다. |
| `CONF_X11=n` | 호스트에서 빌드하면 `out/dbg/appdemo_fb0_x64_a.bin`이 생깁니다. |

디버그 빌드의 기본 옵션은 `-O0 -g`입니다. `CONF_CAIRO=y`에서는 `libex2`를 정적으로 링크해도 실행 환경에 Cairo와 FreeType 공유 라이브러리가 필요합니다. 다음 그림은 파일명에 설정이 어떻게 반영되는지 보여 줍니다. 두 번째 예는 링크 방식까지 비교할 수 있도록 i.MX8용 릴리스 빌드에서 `LINK_LIBEX2_AR=n`을 지정했습니다.

![Cairo로 빌드한 X11 디버그 실행 파일과 i.MX8 프레임버퍼 릴리스 실행 파일의 경로를 빌드 구성, 대상, 출력 방식, 아키텍처와 링크 방식으로 나눠 비교합니다.](img/appdemo-01-01-build-paths.svg)

앱의 Makefile은 [공통 오브젝트 경로](libex2-06.md#33-출력-이름과-경로)에 `$(RENDER_SUFFIX)`를 붙입니다. X11 디버그 빌드에서는 렌더러별로 오브젝트와 헤더 의존성 파일을 따로 저장합니다. Cairo는 `out/dbg/appdemo_x11_x64/`에, EXGL은 `out/dbg/appdemo_x11_x64_exgl/`에 저장합니다.

기본 빌드와 결과물을 분리하려면 [공통 빌드 설정](../../../mkcore/config.mk)의 `OUTDIR`를 지정해주세요. 예를 들어 `make CONF_X11=y OUTDIR=out/demo CONF_CAIRO=y appdemo`를 실행하면 라이브러리와 실행 파일이 모두 `out/demo/`에 생깁니다. 이때는 디버그용과 릴리스용 경로를 따로 지정해주세요.

### 정적 링크와 공유 링크

[appdemo/Makefile](../../../appdemo/Makefile)은 `appdemo/src/*.cpp`와 `appdemo/src/view/*.cpp`를 C++17로 컴파일합니다. `CONF_CAIRO=y`이면 [cairo.mk](../../../mkcore/cairo.mk)가 [appgl.cpp](../../../appcommon/appgl.cpp)를 추가로 컴파일하고 오브젝트 경로를 `CAIRO_OBJ`에 지정합니다. `-I../libex2/excu -I../libex2/exgl -I../libex2/extk -Isrc`로 헤더를 찾고 `-DEX2DEMO -DLOG_BACKTRACE=1`을 정의합니다. 소스의 하위 디렉터리 구조를 유지하므로 `wndmain.o`의 위치는 `out/dbg/appdemo_x11_x64/src/view/wndmain.o`입니다.

```makefile
$(TARGET): $(COBJS) $(CXXOBJS) $(CAIRO_OBJ) $(EX2_FILE) Makefile
	$(CXX) $(COBJS) $(CXXOBJS) $(CAIRO_OBJ) $(ALIBS) $(LDFLAGS) -o $@
```

- `LINK_LIBEX2_AR=y`이면 `ALIBS`로 정적 코어를 지정하고 Cairo 구성에서는 앱이 Cairo, Pixman, FreeType과 Fontconfig를 링크합니다. `_a.bin`은 `libex2`를 정적으로 포함한다는 뜻입니다.
- `LINK_LIBEX2_AR=n`이면 `EX2_FILE`에 공유 라이브러리 경로를 지정하고 `-L$(OUTDIR) -lex2_x11_x64`로 연결합니다. `Makefile`이 실행 파일의 라이브러리 검색 경로에 `$ORIGIN`을 넣으므로 동적 로더가 실행 파일과 같은 디렉터리에서 `.so`를 찾습니다.

![정적 링크는 필요한 오브젝트를 실행 파일에 넣고 공유 링크는 실행할 때 로더가 libex2_x11_x64.so를 찾습니다.](img/appdemo-01-02-linkage.svg)

X11 빌드에서는 두 방식 모두 앱이 `-lX11`을 직접 지정합니다. 두 빌드는 같은 오브젝트를 쓰고 실행 파일 이름이 달라서 같은 디렉터리에 두 실행 파일을 보관할 수 있습니다.

### i.MX8용 프레임버퍼 빌드

`CONF_X11`을 생략하면 프레임버퍼용으로 빌드합니다. 아래 예에서는 기본값인 정적 링크를 사용합니다. i.MX8용 SDK를 설치했다면 Linux의 별도 셸에서 `extk-1.2/`로 이동한 뒤 다음과 같이 교차 컴파일할 수 있습니다.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make -j"$(nproc)" CONF_SDK=MX8 CONF_X11=n CONF_CAIRO=y appdemo
file out/dbg/appdemo_fb0_a64_a.bin
```

`file`의 출력에서 `appdemo_fb0_a64_a.bin`이 AArch64용 실행 파일인지 확인해주세요.
`CONF_X11=n`이면 앱의 링크 옵션에서 `-lX11`이 빠집니다. SDK의 헤더와 라이브러리 경로, 아키텍처별 컴파일 옵션은 [libex2의 교차 빌드](libex2-06.md#9-다른-설정과의-차이)에서 확인하면 됩니다.

### Windows에서 빌드하기

Windows에서는 [Visual Studio 2022](../../../build-vs2022/extk-1.2-vs2022.sln) 또는 [Visual Studio 2026](../../../build-vs2026/extk-1.2-vs2026.sln) 솔루션을 열고 `appdemo`를 시작 프로젝트로 지정해주세요. Visual Studio의 기본 렌더러도 EXGL입니다. Cairo를 사용하려면 MSBuild에 `/p:CONF_CAIRO=y`를 전달해주세요. 아래 터미널 명령과 FIFO, 장치 경로는 Linux용입니다.

## 2. 실행

Linux에서 X 서버에 접속할 수 있는 터미널을 열고 `extk-1.2/`에서 다음 명령을 실행해주세요. 괄호 안에서 작업 디렉터리를 바꾸면 앱이 끝난 뒤 원래 디렉터리로 돌아옵니다.

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

공유 링크 실행 파일을 추가로 만든 뒤 `readelf`로 두 파일을 비교하면 됩니다. 공유 빌드의 `NEEDED` 항목에만 `libex2_x11_x64.so`가 표시되고 `RUNPATH` 또는 `RPATH`에는 `$ORIGIN`이 표시됩니다. 아래 예처럼 실행 파일과 공유 라이브러리가 `out/dbg/`에 함께 있으면 `LD_LIBRARY_PATH`를 설정하지 않아도 됩니다.

```sh
make -j"$(nproc)" CONF_X11=y LINK_LIBEX2_AR=n CONF_CAIRO=y appdemo
readelf -d out/dbg/appdemo_x11_x64_a.bin | grep NEEDED
readelf -d out/dbg/appdemo_x11_x64.bin | grep -E 'NEEDED|RUNPATH|RPATH'
(cd appdemo && ../out/dbg/appdemo_x11_x64.bin)
```

### 릴리스 빌드와 설치

Linux의 `extk-1.2/`에서 다음 명령으로 Cairo용 `appdemo`의 릴리스 빌드를 설치하고 실행합니다. 첫 번째 명령은 `RELEASE_BUILD=y`로 최적화한 코어와 앱을 `out/rel/`에 빌드합니다. 두 번째 명령은 `strip -d`로 실행 파일의 디버그 정보를 제거한 뒤 실행 파일과 리소스를 `pkg/bin_x11_x64/`에 복사합니다.

```sh
make -j"$(nproc)" CONF_X11=y RELEASE_BUILD=y CONF_CAIRO=y appdemo
make -C appdemo CONF_X11=y RELEASE_BUILD=y CONF_CAIRO=y install
(cd pkg/bin_x11_x64 && ./appdemo_x11_x64_a.bin)
```

Cairo 구성에서 `install`은 [appdemo/res/](../../../appdemo/res/)의 글꼴 4개를 설치 디렉터리의 `res/font/`에, `S01090.bmp`와 `S01051.PNG`를 `res/img/`에 복사합니다. `appdemo2`도 이 중 글꼴 2개와 PNG 이미지를 사용합니다. 기본 EXGL 구성에서는 `install`이 실행 파일과 함께 `.fonts`와 `.images`를 복사합니다.

공유 링크를 선택했다면 같은 설정으로 빌드한 `.so`를 실행 파일과 같은 디렉터리에 배치해주세요. 동적 로더가 검색하지 않는 디렉터리에 `.so`를 두었다면 그 경로를 `LD_LIBRARY_PATH`에 추가하면 됩니다. 공유 링크 실행 파일을 설치하거나 정리할 때는 빌드할 때처럼 `LINK_LIBEX2_AR=n`을 지정해주세요.

> 2026년 12월 21일에 `OUTDIR`와 `PKGDIR`를 각각 지정해 배포판 소스를 빌드하고 Xvfb에서 위 세 가지 실행 방식을 다시 확인했습니다. 기본 설정에서 `enum`은 위젯 31개를 출력했고 앱은 `halt` 명령으로 정상 종료했습니다. i.MX8 프레임버퍼용은 AArch64 실행 파일 생성까지 확인했습니다. 실제 보드에서는 화면과 터치 입력을 확인하지 않았습니다.

### 리소스와 ex2demo.ini

Linux의 Cairo 구성에서는 [initEnv()](../../../appdemo/src/env.cpp)가 읽은 **작업 디렉터리**를 기준으로 `../../res`, `../res`, `res` 순서로 검색합니다. 글자나 그림이 보이지 않으면 `res.path` 로그에서 상위 디렉터리의 다른 `res`가 먼저 선택됐는지 확인하면 됩니다. [appdemo/res](../../../appdemo/res/)에는 나눔고딕·나눔스퀘어 글꼴과 `img/S01090.bmp`, `img/S01051.PNG` 등이 있습니다.

Windows의 Cairo 구성에서는 [initRes()](../../../appdemo/src/res.cpp)가 실행 파일의 디렉터리를 기준으로 `../../../../appdemo/res`와 `../../../appdemo/res`를 먼저 확인하고, 이어서 위 세 경로를 검색합니다. 두 운영체제 모두 기본 EXGL 구성에서는 실행 파일 옆의 `.fonts`와 `.images`를 읽습니다.

메인 스레드는 시작할 때 `./ex2demo.ini`를 읽습니다. 화면 장치와 출력 준비를 마쳤을 때만 GUI 스레드가 종료된 뒤 같은 파일에 설정을 저장합니다. 파일이 없으면 X11에서 다음 기본값을 사용합니다.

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

윈도우 크기는 `wnd.w`와 `wnd.h`로 지정합니다. X11에서 [`gWndMain->start(gWatchApp)`](../../../appdemo/src/view/wndmain.cpp)은 초기 윈도우를 가로 640~1280, 세로 360~720픽셀로 제한하고 위치는 (0, 100)으로 요청합니다. `wnd.x`와 `wnd.y`는 이 위치를 바꾸지 않습니다. 윈도우가 800×480이어도 캔버스와 X11 출력 이미지는 1280×720으로 준비합니다. 윈도우 크기를 바꾸면 `WndMain::onFilter()`가 `WM_SIZE`를 검사하고 허용 범위를 벗어난 축은 `XResizeWindow()`로 다시 조정합니다.

`fb0_rotate`는 화면 회전 각도이고 `tch_rotate`와 `tch_flip_h`, `tch_flip_v`는 터치 좌표 변환에 쓰입니다. 메인 스레드가 설정을 읽은 뒤 GUI 스레드에서 [WatchGui::startup()](../../../appdemo/src/watch.cpp)이 `tch_rotate`를 X11에서는 0, fb0에서는 1로 지정합니다. fb0에서는 장치의 축 범위에 따라 반전 설정과 보정 범위도 바뀔 수 있습니다.

### 장치와 파일

| 경로 | 용도 | 빌드 |
| --- | --- | --- |
| `$DISPLAY` | X 서버 연결. 기본 화면의 TrueColor와 깊이 24 또는 32를 사용합니다. | X11 |
| `/dev/fb0` | 32비트 프레임버퍼를 `mmap`합니다. 한 줄의 바이트 수는 드라이버의 `line_length`를 사용합니다. | fb0 |
| `/dev/input/event2` | `ABS_X/Y`를 먼저 조회하고 실패하면 `ABS_MT_POSITION_X/Y`를 확인합니다. 장치를 열거나 유효한 두 축을 확보하지 못하면 초기화가 실패합니다. [터치 처리기](../../../appdemo/src/watch.cpp)는 큐가 가득 차면 읽기를 미룹니다. `SYN_DROPPED`나 장치 연결 해제로 입력이 끊기면 진행 중인 누름을 취소합니다. | fb0 |
| `/dev/watchdog` | 장치를 열고 제한 시간 설정에 성공하면 1초마다 하드웨어 워치독을 갱신합니다. | 공통 |
| `/tmp/appdemo.fifo` | 외부 명령을 받는 FIFO입니다. | 공통 |

### 원격 디버깅

[mkcore/deploy.sh](../../../mkcore/deploy.sh)는 VS Code의 디버그 설정에서 실행 파일을 복사하고 `gdbserver`를 시작하는 공용 스크립트입니다. 로컬에서는 `cp`를, 원격에서는 `scp`와 `ssh`를 사용합니다. 윈도우마다 `EXTK.GDB_PORT`를 다르게 지정하면 여러 VS Code 윈도우에서 동시에 디버깅할 수 있고, 스크립트는 같은 포트로 시작한 `gdbserver`만 종료합니다. 실행 전에 대상 호스트와 디렉터리를 확인하고 리소스를 따로 준비해주세요.

## 3. 화면 구성과 조작

메인 윈도우(`WndMain`, 기본 800×480)은 다음 요소로 구성됩니다.

![800×480 윈도우의 아래쪽 pan0에는 버튼 5개, 왼쪽 pan1과 오른쪽 pan2에는 버튼이 각각 6개 있습니다. 점선은 처음에 숨겨진 pan2입니다.](img/appdemo-01-03-panels.svg)

[WndMain::onLayout()](../../../appdemo/src/view/wndmain.cpp)은 제목과 메뉴를 뺀 뒤 네 변에 16픽셀씩 여백을 둡니다. 남은 768×382 영역에서 왼쪽 패널은 (16, 82), 오른쪽 패널은 (645, 82), 아래 패널은 (16, 418)에서 시작합니다. 오른쪽 패널을 표시하고 `Move Left`를 한 번 짧게 누르면 x가 645에서 635로 바뀝니다.

| 요소 | 위치 | 보여 주는 기능 |
| --- | --- | --- |
| 제목 위젯 (`WgtTitle`) | 맨 위, 높이 36 | 텍스트 그리기, Windows와 X11에서 메인 윈도우 이동과 테두리 전환 |
| 메뉴 (`WgtMenu`) | 제목 아래, 높이 30 | 메뉴바, 다단계 팝업, 키보드 탐색, 팝업 애니메이션 |
| 아래 패널 `pan0` | 아래쪽 | 버튼 5개 가로 배치, 드래그 이동, 부분 불투명 영역 |
| 왼쪽 패널 `pan1` | 왼쪽 | 버튼 6개 세로 배치 |
| 오른쪽 패널 `pan2` | 오른쪽 | 처음에는 숨김. 버튼으로 표시와 이동 |
| 텍스트 애니메이션 `toy` | 가운데 | 50 ms 간격으로 글자 위치·간격·불투명도와 문자열을 계산하고 EXGL 또는 Cairo로 표시 |
| 배경 이미지 `res.i.bg1` | (300, 300) | 이미지 위젯 드래그 |
| 백버퍼 뷰어 `wgtBackViewer` | (80, 40), 360×240 | 백버퍼 위젯을 반투명으로 합성, 드래그 이동 |

Windows와 X11에서 메뉴 바로 위의 제목 위젯을 마우스 왼쪽 버튼으로 끌면 메인 윈도우가 따라 움직입니다. 같은 위젯을 더블클릭하면 운영체제의 제목 표시줄과 테두리를 표시하거나 숨길 수 있습니다. 제목 위젯은 계속 보이므로 다시 더블클릭하면 원래 상태로 돌아갑니다. X11에서는 윈도우 관리자에 따라 표시 상태가 바뀌지 않을 수도 있습니다. fb0에서는 두 동작을 지원하지 않습니다.

### 버튼 동작

화면에는 버튼의 동작을 표시합니다. `enum`으로 위젯 트리를 출력하면 `Right Panel`은 `btns0-1`, `Run appcore`는 `btns2-0`, `Connect 4`는 `btns2-1`로 표시됩니다.

| 버튼 | 동작 |
| --- | --- |
| `List Widgets` | 위젯 트리를 뒤→앞, 앞→뒤 순서로 열거해 로그에 출력 |
| `Right Panel` | 오른쪽 패널 표시 / 숨김 |
| `Move Left` / `Move Right` | 오른쪽 패널을 왼쪽 / 오른쪽으로 10px 이동. 누르고 있으면 반복(`Ex_CbButRepeat`) |
| `Exit` | `Ex_Halt`를 반환해 프로그램 종료 |
| `Animate` | 왼쪽 패널을 움직이는 타이머를 시작하거나 멈춥니다. 첫 지연은 100 ms, 반복 간격은 25 ms입니다. |
| `Setup` | 모달 설정 대화상자(`WgtSetup`)를 엽니다. 첫 탭 `TCP`에서 4채널 통신 설정을 바꿉니다. |
| `Cursor` | Windows에서 GUI 스레드의 타이머로 마우스 포인터를 1초 간격으로 앞뒤로 이동 |
| `Test Window` | `WndTest`를 초기화합니다. 별도 윈도우를 표시하는 `showWindow()` 호출은 Windows에서만 실행됩니다. 하단의 `Close`로 이 윈도우를 닫습니다. |
| `Hold to Log` | 버튼 반복 이벤트 확인 (로그 출력) |
| `Draw Trace` | 그리기 추적(`exDrawFuncTrap`) 켜기 / 끄기 |
| `Run appcore` | 외부 `appcore`를 실행해 자체 시험 결과를 메인 윈도우 가운데에 표시합니다. |
| `Connect 4` / `Disconnect` | 로컬 서버 하나에 TCP 연결 네 개를 열거나 닫습니다. |

### appcore 연동

Linux에서는 `extk-1.2/`에서 `make appcore`로 콘솔 앱을 따로 빌드해주세요. Visual Studio에서는 `appdemo`와 같은 구성으로 `appcore` 프로젝트를 빌드하면 됩니다. `Right Panel`로 오른쪽 패널을 열고 맨 위의 `Run appcore`를 누르면 [자체 시험 12개](../../refdoc/ko/app/appcore.md#description)의 판정과 합계가 표시됩니다. 실행 파일의 위치와 조작법은 [appcore 연동 방법](../../refdoc/ko/app/appdemo.md#appcore-연동-방법)에서 확인하면 됩니다.

![오른쪽 패널의 Run appcore는 자체 시험 결과를 가운데에, Connect 4는 네 채널의 응답을 오른쪽에 표시합니다. 별도로 지정한 서버와의 통신 상태는 제목 위젯에 표시됩니다.](img/appdemo-01-04-appcore.svg)

[그림 01-04 원본 보기](img/appdemo-01-04-appcore.svg)

오른쪽 두 번째 버튼 [Connect 4](../../refdoc/ko/app/appdemo.md#connect-4)를 누르면 기존 애니메이션 위에 반투명 터미널 네 개가 2행 2열로 나타납니다. `appdemo`가 로컬 `appcore` 서버 하나를 시작하고 같은 포트에 소켓 네 개를 연결합니다. 네 터미널에서 같은 서버 포트와 채널별 응답 순번, 데이터 크기와 왕복 시간을 확인할 수 있습니다.

왼쪽 `Setup`의 첫 탭 `TCP`에서 채널당 목표 전송률과 패킷 본문 크기를 바꿔보면 됩니다. 기본값은 채널당 초당 10개, 패킷당 256바이트입니다. `Packet size`의 `+`를 한 번 누르면 [서버가 설정을 확인한 뒤](appcore-04.md#62-4채널-연결과-설정-변경) 네 터미널의 본문 크기가 `512 B`로 바뀝니다.

터미널 왼쪽으로 이동한 패널에서 `Disconnect`를 누르면 종료 요청과 함께 패널이 제자리로 돌아갑니다. GUI 타이머가 서버 프로세스의 종료를 확인합니다. [`APPDEMO_CORE`](../../refdoc/ko/app/appdemo.md#appcore)로 별도 서버에 연결했다면 제목 위젯의 통신 상태는 계속 갱신됩니다.

### 키보드

| 키 | 동작 |
| --- | --- |
| 방향키, Tab, Shift+Tab | [moveFocus()](../../../appdemo/src/view/wndmain.cpp)의 이동 표를 따라 포커스를 옮깁니다. Shift+Tab은 Tab의 반대 방향으로 이동합니다. |
| Home, Backspace | 왼쪽 패널의 첫 번째 버튼 `Animate`로 이동합니다. |
| Enter, Space | 포커스된 위젯에 `Ex_CbActivate` 전달 |
| Esc | 설정 대화상자나 appcore 결과 위젯을 닫습니다. 시험이 진행 중이면 중지합니다. 메인 화면에서는 프로그램을 종료합니다. |

윈도우의 빈 곳을 드래그하면 윈도우 배경 이미지(`bg0`)가 따라 움직입니다. 처음에는 양쪽 패널이 백버퍼 뷰어 앞에 있습니다. 뷰어를 누르면 맨 앞으로 올라옵니다. X11에서 뷰어나 `res.i.bg1` 이미지가 버튼을 가리면 뷰어나 이미지를 마우스 오른쪽 버튼으로 눌러보면 됩니다. [onRbtnDown()](../../../appdemo/src/view/wndmain.cpp)이 `toBack()`으로 위젯을 형제 중 맨 뒤로 보냅니다.

## 4. 런타임 명령 (stdin, FIFO)

실행한 터미널에서 `enum`, `dp`, `halt`를 한 줄씩 입력해보면 됩니다. 빈 줄을 입력하면 직전 명령을 다시 실행합니다.

| 명령 | 동작 |
| --- | --- |
| `enum` | 메인 윈도우부터 위젯 트리를 들여쓰기로 출력합니다. `*`는 그 위젯의 표시 플래그를 뜻합니다. |
| `dp` 또는 `dprint` | 현재 로그 수준을 조회합니다. `dp 3`처럼 숫자를 지정하면 수준을 바꿉니다. |
| `dp gps n`, `dp pkt n` | `gps`, `pkt` 모듈의 로그 수준을 지정합니다. 숫자를 생략하면 9로 설정합니다. |
| `scrcap` | `WM_COMMAND`로 `CMD_SCREEN_CAPTURE`를 보냅니다. 이 예제에는 이미지를 저장하는 처리기가 없습니다. |
| `halt` | `gWatchGui.setHalt()`로 종료를 요청합니다. |

`/tmp/appdemo.fifo`는 외부에서 `appdemo`를 조작하는 경로입니다. 두 버튼이 `appcore`에 보내는 [제어 명령](../../refdoc/ko/app/appcore.md#controls)은 각 자식 프로세스의 표준 입력에 연결한 전용 파이프를 사용합니다.

다른 터미널에서는 이 인스턴스가 `/tmp/appdemo.fifo`를 만들었는지 확인한 뒤 다음 명령을 사용할 수 있습니다. FIFO는 한 번에 최대 511바이트를 읽고 하나의 명령으로 처리하므로 짧은 명령을 한 번에 하나씩 보내주세요.

```sh
[ -p /tmp/appdemo.fifo ] && printf 'dp 3\n' > /tmp/appdemo.fifo
```

앱은 `mkfifo`로 소유자만 읽고 쓸 수 있는 FIFO를 만듭니다. 같은 경로에 파일이 있으면 그 파일을 재사용하지 않고 표준 입력은 계속 받습니다. 종료할 때는 그 경로가 앱이 연 FIFO를 여전히 가리킬 때만 FIFO를 지웁니다.

### 시그널

| 시그널 | 동작 |
| --- | --- |
| SIGTERM, SIGQUIT | `setHalt()`로 종료를 요청하고 정상 정리 절차를 거칩니다. |
| SIGINT (Ctrl+C), SIGABRT | 워치독을 정리하고 `_exit()`로 즉시 종료하므로 설정 저장과 FIFO 정리를 건너뜁니다. |
| SIGSEGV | 백트레이스를 출력하고 종료합니다. |

`_DEBUG` 조건으로 들어가는 `segvtest`는 의도적으로 오류를 일으키는 내부 시험 명령입니다. Linux용 `appdemo`는 릴리스 구성에서도 `_DEBUG`와 `DPRINT`를 정의합니다. 설정을 저장하면서 종료하려면 `halt`를 사용해주세요.

## 마치며

`CONF_CAIRO=y`로 빌드한 appdemo에서 패널을 옮기고 `enum`으로 위젯 트리를 확인한 뒤 `halt`로 종료했습니다. 패널을 옮기는 동안에도 터미널에서 `enum`을 실행하면 위젯의 표시 상태를 화면과 대조할 수 있습니다.

다음 글에서는 메인 스레드와 GUI 스레드가 이 입력과 명령을 나눠 처리하는 과정을 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/appdemo/`)
- [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)
- [[libex2-06] mkcore 빌드 시스템과 CONF_SDK, CONF_X11 설정](libex2-06.md)
- [[appdemo-02] 두 스레드의 시작과 종료](appdemo-02.md)
- [[appdemo-03] 예제 패턴과 내 앱 만들기](appdemo-03.md)
- 라이선스: MIT
