# extk - execunix toolkit

**한국어** | [English](README.en.md)

ExeCUnix Project for the Embedded Unix

C.H Park <execunix@gmail.com>

Welcome to Rectangles and Callbacks World.

extk는 임베디드 Linux와 Windows에서 콘솔 앱과 그래픽 앱을 만드는 C++17 툴킷입니다.

| 용도 | 라이브러리와 공개 헤더 | 예제에서 확인할 동작 |
| --- | --- | --- |
| 콘솔 | **libec2** · [`<excore.h>`](extk-1.2/libex2/excore.h) | [appcore](extk-1.2/appcore/README.md)로 통신을 시험하고 송수신 건수와 왕복 시간을 확인합니다. |
| 사용자 경험(UX) | **libex2** · [`<ex.h>`](extk-1.2/libex2/ex.h) | [appdemo](extk-1.2/docs/refdoc/ko/app/appdemo.md)에서 버튼을 길게 눌러 패널을 움직입니다. [appdemo2](extk-1.2/docs/refdoc/ko/app/appdemo2.md)는 libextk를 함께 사용해 리스트뷰와 한글 입력을 제공합니다. |

두 라이브러리는 콜백, 이벤트 루프, 타이머와 통신 API를 공유합니다.
실행 파일마다 `libec2`와 `libex2` 중 하나를 선택해 링크합니다.

![appdemo 메인 화면](extk-1.2/docs/extk.api/intro/img/appdemo-01-main.png)

## 특징

- **가벼운 위젯 트리**는 위젯에 저장한 포인터로 형제들을 원형 이중 연결 리스트로 묶습니다.
  위젯을 붙이거나 떼고 Z 순서를 바꾸는 링크 연산은 추가 할당 없이 O(1)에 끝납니다.
- **콜백**은 QNX Photon의 콜백 체인과 Qt Signal/Slot의 멤버 함수 연결 방식을 따릅니다.
  콜백의 반환값(`Ex_Continue`, `Ex_Break`, `Ex_Remove`, `Ex_Halt`)으로 이벤트 흐름을 제어하며, moc
  같은 별도의 코드 생성 도구가 필요 없습니다.
- **영역 기반 렌더링**으로 바뀐 영역만 다시 그리고, 불투명한 위젯에 가려진 부분은 건너뜁니다.
  appdemo는 기본으로 EXGL을, libextk를 사용하는 앱은 기본으로 Cairo를 씁니다.
- **스레드별 이벤트 루프(`ExWatch`)**는 타이머와 메시지를 처리하고 파일 디스크립터나 핸들을
  감시합니다.
  Windows와 Linux에서 `post()`와 `postBatch()`로 다른 워치의 64칸 큐에 작업을 보냅니다.
  GUI 앱에서는 메인 스레드가 공통 입출력을 처리합니다.
  별도 GUI 스레드가 윈도우, 위젯, 모달 루프와 화면 출력을 맡습니다.
  `appdemo`와 `appdemo2`에서 `WndMain`은 애니메이션 타이머를 `WatchApp`에 등록합니다.
  `WatchGui`는 GUI 스레드에서 최신 값을 위젯에 반영합니다.
- **[콘솔 라이브러리 libec2](extk-1.2/libex2/CORE.md)**는 화면 장치 없이도 동작합니다.
  `extk-1.2/`에서 `make libec2`로 빌드하고 `make test-core`로 시험합니다.
  [appcore](extk-1.2/appcore/README.md)로 장치와 프로세스 사이의 통신도 시험할 수 있습니다.
- **출력 대상**으로 X11 윈도우, Linux 프레임버퍼(`/dev/fb0`), Win32 윈도우를 지원합니다.
- **교차 컴파일**에 필요한 i.MX6/8/9(Yocto), Zynq(PetaLinux), Raspberry Pi 4/5 툴체인 설정을
  제공합니다.

## 스크린샷

x86-64 Linux의 X11 환경에서 appdemo를 실행해 찍은 화면입니다.

| | |
|---|---|
| ![메뉴와 오른쪽 패널](extk-1.2/docs/extk.api/intro/img/appdemo-02-menu.png) | ![모달 설정 대화상자](extk-1.2/docs/extk.api/intro/img/appdemo-03-setup.png) |
| 메뉴 바에서 **팝업 메뉴**를 열고 `btns0-1`로 **오른쪽 패널**을 표시한 모습입니다. | `btns1-1`을 누르면 반투명한 **설정 대화상자**가 모달로 열립니다. |
| ![다시 그리는 영역 표시](extk-1.2/docs/extk.api/intro/img/appdemo-04-drawtrap.png) | ![appdemo의 제목 위젯에 표시된 appcore TCP 통신 상태](extk-1.2/docs/extk.api/intro/img/appdemo-05-appcore.png) |
| `exDrawFuncTrap`이 **다시 그린 영역**에 테두리를 표시합니다. 이 프레임에서는 애니메이션이 있는 부분만 다시 그립니다. | [appcore 서버에 연결](extk-1.2/docs/refdoc/ko/app/appdemo.md#appcore)하면 제목 위젯에 송수신 건수, 왕복 시간과 오류 수가 표시됩니다. WSL의 Linux에서 Xvfb와 TCP 루프백으로 시험한 화면입니다. |

## 저장소 구성

```
./
├── README.md        # 한국어 소개 (영어: README.en.md)
├── LICENSE
├── .vscode/         # 저장소 루트를 연 VS Code의 빌드·디버그 설정
└── extk-1.2/
    ├── libex2/          # libec2와 libex2의 공통 소스와 UX 전용 소스
    │   ├── core.mk      #   콘솔용 libec2 정적 라이브러리 빌드
    │   ├── target-ar/   #   UX용 libex2 정적 라이브러리 빌드
    │   └── target-so/   #   UX용 libex2 공유 라이브러리 빌드
    ├── libextk/         # 툴킷 라이브러리 (버튼, 공용·확장 위젯, 레이아웃, 리스트뷰, 대화상자, 리소스, 빌더 런타임)
    ├── extkbldr/        # 화면 편집기와 명령줄 도구 (호스트 도구, make extkbldr로 별도 빌드)
    ├── appcore/         # libec2의 이벤트 처리와 통신을 시험하는 콘솔 앱
    ├── appdemo/         # libex2로 만든 UX 예제와 공용 글꼴·이미지 (res/)
    ├── appdemo2/        # 카운터, 애니메이션, 리스트뷰와 대화상자 예제
    ├── apptetris/       # 게임 예제
    ├── appkodi/         # 미디어 센터 예제 (make appkodi로 별도 빌드)
    ├── docs/
    │   ├── extk.api/    #   api.execunix.net 기술 안내 원고 (intro/ 01~30)
    │   ├── refdoc/      #   libec2·libex2·libextk 한영 API 레퍼런스와 앱 설명서, 웹페이지 생성기 (web/)
    │   └── devnote/     #   설계 검토, 성능 측정과 시험 결과를 기록한 개발 노트
    ├── mkcore/          # 공용 빌드 설정 (config.mk, depend.mk)과 배포 스크립트 (deploy.sh)
    ├── build-vs2022/    # Windows용 Visual Studio 2022 솔루션
    ├── build-vs2026/    # Windows용 Visual Studio 2026 솔루션
    ├── cairo-*/ pixman-*/ freetype-*/ libpng-*/ zlib-*/ jpeg-7/ tiff-3.8.2/ ffmpeg-110526/
    │                    # 외부 라이브러리 소스 (Visual Studio 빌드는 각 라이브러리의 최신 버전과 jpeg-7, tiff-3.8.2를 사용)
    ├── libex/ appcai/   # 이전 세대 라이브러리와 앱 소스 (현재 빌드 대상 아님)
    ├── pkg/             # make install 결과 (bin_x11_x64/ 등)
    ├── make_app.sh      # i.MX8 교차 빌드와 설치 스크립트
    ├── envldlib         # 공유 라이브러리 실행용 LD_LIBRARY_PATH 설정 (. envldlib)
    └── Makefile         # 라이브러리와 예제 프로그램을 빌드
```

## 빌드 (Linux)

Debian과 Ubuntu에서는 다음 개발 패키지를 설치해주세요.

```sh
sudo apt install build-essential pkg-config libx11-dev libcairo2-dev libpixman-1-dev \
    libfreetype-dev libfontconfig1-dev libpng-dev libjpeg-dev zlib1g-dev \
    libgtk-3-dev libharfbuzz-dev libicu-dev
```

저장소 루트에서 다음 명령을 실행하면 호스트 컴파일러로 X11용 앱을 빌드합니다.

```sh
cd extk-1.2
make CONF_X11=y -j$(nproc)                  # 디버그 빌드
make CONF_X11=y RELEASE_BUILD=y -j$(nproc)  # -O2 빌드
```

디버그 빌드는 `extk-1.2/out/dbg/`에, 릴리스 빌드는 `extk-1.2/out/rel/`에 파일을 만듭니다.
두 구성의 파일명은 같습니다.
`extk-1.2/`에서 `make CONF_X11=y clean`을 실행하면 X11 디버그 빌드의 산출물을 정리합니다.

| 파일 | 내용 |
|---|---|
| `out/dbg/libex2_x11_x64.a` | Cairo용 libex2 정적 라이브러리 |
| `out/dbg/libex2_x11_x64.so` | Cairo용 libex2 공유 라이브러리 |
| `out/dbg/appcore_linux_x64_a.bin` | 선택 대상 appcore 실행 파일 (libec2 정적 링크) |
| `out/dbg/appdemo_x11_x64_a.bin` | Cairo 선택 시 appdemo 실행 파일 (정적 링크) |
| `out/dbg/libex2_x11_x64_exgl.a`, `out/dbg/libex2_x11_x64_exgl.so` | EXGL 정적·공유 라이브러리 |
| `out/dbg/appdemo_x11_x64_exgl_a.bin`, `out/dbg/appdemo_x11_x64_exgl.fonts`, `out/dbg/appdemo_x11_x64_exgl.images` | 기본 EXGL 실행 파일과 글꼴·이미지 팩 |
| `out/dbg/libextk_x11_x64_exgl.a`, `out/dbg/libextk_x11_x64_exgl.so` | 선택형 EXGL 버튼·레이아웃·리스트뷰 라이브러리 |
| `out/dbg/appdemo2_x11_x64_a.bin` | appdemo2 실행 파일 (정적 링크) |

- `CONF_X11`을 빼면 프레임버퍼(`_fb0`) 빌드가 됩니다.
- `CONF_SDK=MX6|MX8|MX9|ZYNQ|RPI4|RPI5`로 교차 컴파일합니다.
- Windows의 MSYS2 셸에서 `make CONF_SDK=MSYS64`는 MinGW-w64의 64비트 GCC를 선택해
  `libec2`와 `out/dbg/appcore_win32_x64_a.exe`를 빌드합니다.
- Linux와 Visual Studio에서 appdemo는 기본으로 EXGL을 사용합니다.
  Linux에서 `make appdemo RENDERER=cairo`로 Cairo를, `RENDERER=both`로 둘 다 빌드합니다.
  Visual Studio에서는 MSBuild에 `/p:RENDERER=cairo`를 전달하면 Cairo를 선택합니다.
- libextk와 이를 사용하는 기존 앱의 기본 렌더러는 Cairo입니다.
  버튼, 버튼 그룹, 레이아웃과 리스트뷰만 쓰는 [EXGL 구성](extk-1.2/libextk/README.md)은
  Linux에서 `make -C libextk RENDERER=exgl CONF_X11=y all test`로 빌드합니다.
  `RENDERER=both`로 두 구성을 함께 빌드할 수 있습니다.
  Visual Studio에서는 `libextk_exgl`과 `libex2_exgl`을 함께 사용합니다.
- EXGL은 RTTI와 예외를 기본으로 끄고 Cairo는 켭니다.
  앱과 코어의 `CONF_RTTI`, `CONF_EXCEPTIONS` 설정을 맞춰주세요.
  Linux 빌드 호스트에는 C++17 컴파일러, pkg-config, FreeType과 libpng가 필요합니다.
  기본 EXGL 앱은 초기화할 때 실행 파일 옆의 `.fonts`와 `.images`를 읽습니다.
  `CONF_IMAGE_PACK=n`이면 원본 BMP와 PNG를 따로 배포해야 합니다.
  [EXGL 빌드와 검증](extk-1.2/appdemo/EXGL.md)에서 일반 C++과 ARM NEON 선택,
  글꼴 팩 배포와 성능 측정 방법을 확인하면 됩니다.

콜백, 위젯, 워치와 스트림의 메모리 배치가 달라졌습니다.
공유 라이브러리의 이름이 같아도 앱과 라이브러리를 같은 버전의 헤더로 다시 빌드해주세요.

Windows에서 빌드하려면 `extk-1.2/build-vs2026/extk-1.2-vs2026.sln`(Visual Studio 2026) 또는
`extk-1.2/build-vs2022/extk-1.2-x64.sln`(Visual Studio 2022)을 엽니다.
두 솔루션 모두 `appdemo`와 `appdemo2` 프로젝트를 포함합니다.

## 실행

Linux에서는 저장소 루트에서 `extk-1.2/appdemo/`로 이동해 앱을 실행합니다.
appdemo는 여기서 `ex2demo.ini`를 읽고, Cairo 구성에서는 `res/`도 찾습니다.

```sh
cd extk-1.2/appdemo
../out/dbg/appdemo_x11_x64_exgl_a.bin
```

| 조작 | 동작 |
|---|---|
| 방향키, Tab, Enter | 포커스 이동, 버튼 실행 |
| Esc | 종료 (대화상자가 열려 있으면 대화상자 닫기) |
| `btns0-1` | 오른쪽 패널 표시 또는 숨기기 |
| `btns1-1` | 모달 설정 대화상자 열기 |
| `btns1-5` | 다시 그리는 영역 표시 켜기/끄기 |
| 터미널 입력 또는 `echo halt > /tmp/appdemo.fifo` | 실행 중 명령 (`halt`, `enum`, `dp <n>`) |

### appcore

Linux x86-64의 `extk-1.2/`에서 `make test-appcore`로 빌드와 자체 시험을 실행합니다.
Windows의 MSYS2 셸에서는 `make CONF_SDK=MSYS64 test-appcore`를 실행합니다.
`appcore`는 화면 장치나 렌더러 없이 독립적으로 실행합니다.

```sh
make test-appcore
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 1000 --reconnect 2
```

Linux에서 TCP 서버와 appdemo를 연결하는 방법은
[appcore 설명서](extk-1.2/docs/refdoc/ko/app/appcore.md)에서 확인하면 됩니다.

### appdemo2

appdemo2에는 토이 애니메이션, 한글 입력을 지원하는 사용자 편집, 스킨·언어 설정과 PNG 캡처가
있습니다.
Linux에서는 FIFO로, Windows에서는 명명 파이프 `\\.\pipe\appdemo2`로 명령을 받습니다.
두 플랫폼 모두 입력 녹화·재생과 표준 입력 리디렉션을 지원합니다.
[appdemo2 사용법](extk-1.2/appdemo2/README.md) ·
[libex2 사용 유형별 문서](extk-1.2/docs/extk.api/intro/appdemo2-02.md)

Windows에서는 Visual Studio 2022 또는 2026 솔루션의 `appdemo2` 프로젝트를 빌드합니다.
콘솔에서 실행할 때는 사용한 솔루션에 맞춰 `extk-1.2/build-vs2022/appdemo2/` 또는
`extk-1.2/build-vs2026/appdemo2/`에서 `appdemo2.exe`를 실행하면 로그와 명령 응답을 볼 수 있습니다.
[Windows 콘솔 실행 예제](extk-1.2/appdemo2/README.md#windows-콘솔에서-로그-보기)

Linux에서 X11용으로 빌드한 appdemo2는 저장소 루트에서 다음 명령으로 실행합니다.

```sh
cd extk-1.2/appdemo2
../out/dbg/appdemo2_x11_x64_a.bin
```

`extk-1.2/`에서 아래 명령을 실행하면 `pkg/bin_x11_x64/`에 appdemo2와 글꼴 두 개, About 이미지를
설치한 뒤 그곳에서 앱을 실행합니다.
전체 패키지를 만들려면 `make install CONF_X11=y`를 사용합니다.

```sh
make -C appdemo2 install CONF_X11=y
cd pkg/bin_x11_x64
./appdemo2_x11_x64_a.bin
```

## 테스트 결과

2026년 12월 8일 당시의 기본 설정으로 appdemo를 처음부터 빌드하고 실행한 결과입니다.

| 항목 | 결과 |
|---|---|
| 환경 | x86-64 Linux (X11), GCC, `make CONF_X11=y -j16` |
| 빌드 | libex2 파일 28개를 `.a`와 `.so`용으로 각각 빌드하고 appdemo 파일 12개를 빌드하는 데 약 10초가 걸렸습니다. |
| 경고 | 20개 (쓰지 않는 변수, `this`의 NULL 비교) |
| 실행 | 800×480 X11 윈도우 표시. 메뉴, 패널, 모달 대화상자, 애니메이션, 다시 그리는 영역 표시 동작 확인 |
| 종료 | `halt` 명령으로 정상 종료 (`WatchGui::cleanup` → `WatchApp::cleanup`) |

## 문서

[한영 레퍼런스](extk-1.2/docs/refdoc/README.md)에서
[API 색인](extk-1.2/docs/refdoc/ko/api/README.md)과
[앱 설명서](extk-1.2/docs/refdoc/ko/app/README.md)를 확인하면 됩니다.

[Embedded GUI 툴킷 소개](extk-1.2/docs/extk.api/intro/README.md)에서 30편의 원고와 게시한 글의
게시판·블로그 링크를 확인하면 됩니다.
게시 순서는 libec2(01~04번), appcore(05~08번), libex2(09~14번), appdemo(15~17번),
appdemo2(18~28번), 한영 레퍼런스 목록(29~30번)입니다.
새 글의 게시판 링크는 등록 후 목록에 추가합니다.
[29번 API 레퍼런스](extk-1.2/docs/extk.api/intro/ref-api.md)와
[30번 APP 예제](extk-1.2/docs/extk.api/intro/ref-app.md)에서 각 문서의 한국어판과 영어판을
열 수 있습니다.

아래 표는 09~15번 글의 블로그 링크입니다.

| 문서 | 내용 |
|---|---|
| [libex2 API 레퍼런스](https://www.execunix.net/2026/12/libex2-api-extk-12.html) | 앱 골격, 위젯, 윈도우, 콜백, 메시지, 그리기 API |
| [ExCallback 설계](https://www.execunix.net/2026/12/excallback-photon-qt-signalslot-extk-12.html) | Photon 콜백, Qt Signal/Slot과의 비교와 사용법 |
| [ExWatch](https://www.execunix.net/2026/12/exwatch-windows-linux-extk-12.html) | Windows와 Linux의 GUI 이벤트 루프와 스레드 간 알림 |
| [ExRender](https://www.execunix.net/2026/12/exrender-opaquetransparent-extk-12.html) | 영역 기반 컬링과 Opaque/Transparent 그리기 최적화 |
| [ExWidget 계층 트리](https://www.execunix.net/2026/12/exwidget-stl-extk-12.html) | 침입형 원형 리스트와 STL 컨테이너 성능 비교 |
| [빌드 시스템](https://www.execunix.net/2026/12/extk-mkcore-confsdk-confx11y-extk-12.html) | mkcore 분석과 기본 빌드 과정 |
| [appdemo 예제 사용법](https://www.execunix.net/2026/12/extk-appdemo-extk-12.html) | 빌드, 실행, 화면 구성, 콘솔 명령 |

## 라이선스

소스 파일은 GPL-2.0-or-later(`SPDX-License-Identifier: GPL-2.0+`)입니다.
저장소의 [LICENSE](LICENSE)에는 GNU GPL v3 전문이 들어 있습니다.
