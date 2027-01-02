# extk - execunix toolkit

**한국어** | [English](README.en.md)

ExeCUnix Project for the Embedded Unix

C.H Park <execunix@gmail.com>

Welcome to Rectangles and Callbacks World.

extk는 임베디드 Linux와 Windows에서 콘솔 앱과 그래픽 앱을 만드는 C++17 툴킷입니다.

| 용도 | 라이브러리와 공개 헤더 | 예제에서 확인할 동작 |
| --- | --- | --- |
| 콘솔 | **libec2** · [`<excu2.h>`](extk-1.2/libex2/excu/excu2.h) | [appcore](extk-1.2/docs/refdoc/ko/app/appcore.md)로 통신을 시험하고 송수신 건수와 왕복 시간을 확인합니다. |
| GUI 기반 | **libex2** · [`<extk2.h>`](extk-1.2/libex2/extk/extk2.h) | [appdemo](extk-1.2/docs/refdoc/ko/app/appdemo.md)에서 버튼을 길게 눌러 패널을 움직입니다. |
| 공용 위젯 | **libexux** · [`<exux2.h>`](extk-1.2/libex2/exux/exux2.h) | [appdemo2](extk-1.2/docs/refdoc/ko/app/appdemo2.md)에서 리스트뷰를 스크롤하고 한글을 입력합니다. |
| XML 화면과 코드 생성 | **libexux** · [`<exbuilder.h>`](extk-1.2/libex2/exux/exbuilder.h) | [extkbldr](extk-1.2/extkbldr/README.md)에서 위젯을 배치하고 C++ 코드를 생성합니다. |

`libec2`와 `libex2`는 콜백, 이벤트 루프, 타이머와 통신 코드를 각각 빌드합니다.
실행 파일마다 둘 중 하나만 링크합니다.
공용 위젯이나 XML 화면을 쓰는 앱은 정적 링크 시 `libexux`, `libex2`, 시스템 라이브러리 순으로
지정합니다.

[통합 설계와 이관 안내](extk-1.2/docs/devnote/22_Integrated_Design.md) ·
[위젯 계층도](extk-1.2/docs/devnote/img/22-01-widget-hierarchy.svg)

![appdemo 메인 화면](extk-1.2/docs/extk.api/intro/img/appdemo-01-main.png)

## 특징

- **가벼운 위젯 트리**는 각 위젯에 저장한 포인터로 형제 위젯을 원형 이중 연결 리스트로 묶습니다.
  위젯을 붙이고 떼거나 Z 순서를 바꾸는 링크 연산은 추가 할당 없이 O(1)에 끝납니다.
- **콜백**은 QNX Photon의 콜백 체인과 Qt Signal/Slot의 멤버 함수 연결 방식을 따릅니다.
  콜백의 반환값(`Ex_Continue`, `Ex_Break`, `Ex_Remove`, `Ex_Halt`)으로 이벤트 흐름을 제어합니다.
  콜백에는 moc 같은 별도의 코드 생성 도구가 필요 없습니다.
- **영역 기반 렌더링**으로 바뀐 영역만 다시 그리고, 불투명한 위젯에 가려진 부분은 건너뜁니다.
  libex2와 확장 위젯은 EXGL로 그리며 앱에서 Cairo를 선택할 수 있습니다.
  Draw 콜백에서는 위젯 상태를 읽고 지정된 영역에만 그립니다.
  위젯 조작과 `damage()` 호출은 입력 처리기나 타이머에서 합니다.
  [GUI 저장소](DESIGN.md#35-소유자가-제공하는-gui-저장소)를 준비하면
  영역 연산, 위젯 수거와 화면 갱신에 필요한 메모리를 미리 정할 수 있습니다.
- **[글자 배치](extk-1.2/docs/refdoc/ko/api/ExTextLayout.md#shape)**에는 `libexux`의 HanShape를
  사용합니다.
  현대 한글, 라틴 문자와 숫자를 왼쪽에서 오른쪽으로 배치합니다.
  [여러 줄 배치](extk-1.2/docs/refdoc/ko/api/ExTextLayout.md#block)는 ICU로 줄바꿈 위치와
  문단 방향을 구하고, 글꼴이 지원하는 히브리어와 아랍어를 함께 표시합니다.
  ICU로 원문 글자 경계를 구하므로 분해형 한글도 한 글자씩 선택하고 지울 수 있습니다.
- **[텍스트 편집기](extk-1.2/docs/refdoc/ko/api/ExTextEditor.md)**는 문단별 배치를 재사용하고
  여러 보기에서 [문서](extk-1.2/docs/refdoc/ko/api/ExTextDocument.md)를 공유합니다.
  `extkbldr`에서 여러 텍스트 탭을 열고 저장 전 내용까지 찾아 바꿀 수 있습니다.
  [배포 검사](extk-1.2/docs/TEXT-DEPLOY.md)로 외부 라이브러리의 HarfBuzz 의존성을 확인합니다.
- **스레드별 이벤트 루프(`ExWatch`)**는 타이머와 메시지를 처리하고 파일 디스크립터나 핸들을
  감시합니다.
  Windows와 Linux에서 `post()`와 `postBatch()`로 다른 워치에 작업을 보냅니다.
  기본 큐는 64칸입니다.
  [워치 저장소](extk-1.2/docs/refdoc/ko/api/ExWatch.md#init)를 직접 제공하면
  1~64칸 중 2의 거듭제곱을 선택할 수 있습니다.
  [타이머](extk-1.2/docs/refdoc/ko/api/ExTimer.md)는 기존 밀리초 예약과 함께
  마이크로초 단위 지연과 절대 시각 예약을 지원합니다.
  `runGui()`로 GUI 스레드를 분리하면 메인 스레드가 공통 입출력을 처리합니다.
  GUI 스레드는 윈도우, 위젯과 화면 출력을 맡습니다.
  GUI를 담당하는 워치만 모달 루프에 진입할 수 있습니다.
  `appdemo`와 `appdemo2`에서 `WndMain`은 애니메이션 타이머를 `WatchApp`에 등록합니다.
  `WatchGui`는 GUI 스레드에서 최신 값을 위젯에 반영합니다.
- **[콘솔 라이브러리 libec2](extk-1.2/libex2/CORE.md)**는 화면 장치 없이도 동작합니다.
  `extk-1.2/`에서 `make libec2`로 빌드하고 `make test-core`로 시험합니다.
  `make sdk-core`는 [소스 SDK](extk-1.2/libex2/SDK.md)를 `pkg/sdk/libec2.zip`에 만듭니다.
  [appcore](extk-1.2/docs/refdoc/ko/app/appcore.md)로 프로세스 간 통신과 장치 간 통신도
  시험할 수 있습니다.
- **출력 대상**으로 X11 윈도우, Linux 프레임버퍼(`/dev/fb0`), Win32 윈도우를 지원합니다.
- **교차 컴파일**에 필요한 i.MX6/8/9(Yocto), Zynq(PetaLinux), Raspberry Pi 4/5 툴체인 설정을
  제공합니다.

## 스크린샷

x86-64 Linux의 X11 환경에서 appdemo를 실행해 찍은 화면입니다.

| | |
|---|---|
| ![메뉴와 오른쪽 패널](extk-1.2/docs/extk.api/intro/img/appdemo-02-menu.png) | ![모달 설정 대화상자](extk-1.2/docs/extk.api/intro/img/appdemo-03-setup.png) |
| 메뉴 바에서 **팝업 메뉴**를 열고 `Right Panel`(`btns0-1`)로 **오른쪽 패널**을 표시한 모습입니다. | `Setup`(`btns1-1`)을 누르면 반투명한 **설정 대화상자**가 모달로 열립니다. |
| ![다시 그리는 영역 표시](extk-1.2/docs/extk.api/intro/img/appdemo-04-drawtrap.png) | ![appdemo의 제목 위젯에 표시된 appcore TCP 통신 상태](extk-1.2/docs/extk.api/intro/img/appdemo-05-appcore.png) |
| `exDrawFuncTrap`이 **다시 그린 영역**에 테두리를 표시합니다. 이 프레임에서는 애니메이션이 있는 부분만 다시 그립니다. | [appcore 서버에 연결](extk-1.2/docs/refdoc/ko/app/appdemo.md#appcore)하면 제목 위젯에 송수신 건수, 왕복 시간과 오류 수가 표시됩니다. WSL의 Linux에서 Xvfb와 TCP 루프백으로 시험한 화면입니다. |

## 저장소 구성

```
./
├── README.md        # 한국어 소개 (영어: README.en.md)
├── LICENSE          # MPL-2.0
├── LICENSE-MIT      # MIT
├── NOTICE           # 이전 ExRegion 구현
├── .vscode/         # 저장소 루트를 연 VS Code의 빌드·디버그 설정
└── extk-1.2/
    ├── libex2/          # 라이브러리 소스
    │   ├── excu/        #   콘솔과 공통 코어, excu2.h
    │   ├── exgl/        #   내장 EXGL 렌더러
    │   ├── extk/        #   기본 툴킷, extk2.h
    │   ├── exux/        #   확장 위젯과 빌더 런타임, exux2.h와 exbuilder.h
    │   │   ├── Makefile #     libexux 빌드 규칙
    │   │   ├── tests/   #     위젯과 통합 테스트
    │   │   └── *.md     #     libexux 안내서와 변경 이력
    │   ├── Makefile     #   두 라이브러리를 함께 또는 따로 빌드
    │   ├── core.mk      #   콘솔용 libec2 정적 라이브러리 빌드
    │   ├── target-ar/   #   UX용 libex2 정적 라이브러리 빌드
    │   └── target-so/   #   UX용 libex2 공유 라이브러리 빌드
    ├── appcommon/       # GUI 앱에서 링크하는 Cairo 구현
    ├── extkbldr/        # 화면 편집기와 명령줄 도구 (호스트 도구, make extkbldr로 별도 빌드)
    ├── appcore/         # libec2의 이벤트 처리와 통신을 시험하는 콘솔 앱
    ├── appdemo/         # libex2로 만든 UX 예제와 공용 글꼴·이미지 (res/)
    ├── appdemo2/        # 카운터, 애니메이션, 리스트뷰와 대화상자 예제
    ├── appcai/          # 다채널 영상 모니터 (make appcai로 별도 빌드)
    ├── apptetris/       # 게임 예제
    ├── appkodi/         # 미디어 센터 예제 (make appkodi로 별도 빌드)
    ├── docs/
    │   ├── extk.api/    #   api.execunix.net 기술 안내 원고 (intro/ 01~30)
    │   ├── refdoc/      #   libec2·libex2·libexux 한영 API 레퍼런스와 앱 설명서, 웹페이지 생성기 (web/)
    │   ├── devnote/     #   설계 검토, 성능 측정과 시험 결과를 기록한 개발 노트
    │   └── TEXT-DEPLOY.md     # HarfBuzz 의존성 검사와 배포 안내 (영어판은 TEXT-DEPLOY.en.md)
    ├── mkcore/          # 공용 빌드 설정 (config.mk, depend.mk)과 배포 스크립트 (deploy.sh)
    │   └── msvc/        #   Visual Studio 2022·2026 공통 MSBuild 설정
    ├── tools/           # FreeType·FFmpeg 별도 빌드와 HarfBuzz 의존성 검사
    ├── dependent.md     # 앱별 외부 의존성과 빌드 설정 파일 목록
    ├── build-vs2022/    # Windows용 Visual Studio 2022 솔루션
    ├── build-vs2026/    # Windows용 Visual Studio 2026 솔루션
    ├── cairo-1.16.0/ pixman-0.40.0/ freetype-2.10.1/
    ├── libpng-1.6.37/ zlib-1.3.1/ jpeg-7/
    │                    # Visual Studio 빌드에 사용하는 외부 라이브러리 소스
    ├── pkg/
    │   ├── bin_x11_x64/ #   make install 결과 (x86-64 Linux X11 예시)
    │   └── sdk/         #   make sdk-core로 생성한 libec2.zip
    ├── make_app.sh      # i.MX8 교차 빌드와 설치 스크립트
    ├── envldlib         # 공유 라이브러리 실행용 LD_LIBRARY_PATH 설정 (. envldlib)
    └── Makefile         # 라이브러리와 예제 프로그램을 빌드
```

## 빌드 (Linux)

Debian과 Ubuntu에서 두 구성을 모두 빌드하려면 다음 개발 패키지를 설치해주세요.
`CONF_CAIRO=n`만 사용하면 앱에서 `libcairo2-dev`를 직접 요구하지 않습니다.
`libexux`를 사용하는 앱에는 두 구성 모두 FreeType과 ICU가 필요합니다.
앱별 빌드 조건과 배포 파일은 [외부 의존성 표](extk-1.2/dependent.md)에서 확인하면 됩니다.

```sh
sudo apt install build-essential pkg-config libx11-dev libcairo2-dev libpixman-1-dev \
    libfreetype-dev libfontconfig1-dev libpng-dev libjpeg-dev zlib1g-dev libicu-dev
```

저장소 루트에서 다음 명령을 실행하면 호스트 컴파일러로 X11용 앱을 빌드합니다.

```sh
cd extk-1.2
make CONF_X11=y CONF_CAIRO=y -j$(nproc)     # Cairo 추가
make CONF_X11=y -j$(nproc)                  # 디버그 빌드
make CONF_X11=y RELEASE_BUILD=y -j$(nproc)  # -O2 빌드
```

디버그 빌드는 `extk-1.2/out/dbg/`에, 릴리스 빌드는 `extk-1.2/out/rel/`에 파일을 만듭니다.
두 구성의 파일명은 같습니다.
`extk-1.2/`에서 `make CONF_X11=y clean`을 실행하면 appdemo의 두 구성을 포함해
X11 기본 빌드와 `CONF_CAIRO=y` 빌드의 디버그 산출물을 정리합니다.

Linux에서 앱을 제외하고 라이브러리만 빌드하려면 `extk-1.2/`에서 다음 명령을 사용합니다.

| 빌드 범위 | 명령 | 같은 결과를 내는 명령 |
| --- | --- | --- |
| 콘솔과 GUI 코어 (`libec2`, `libex2`) | `make -C libex2` | `make libec2 libex2` |
| 콘솔 코어 (`libec2`) | `make libec2` | `make -C libex2 libec2` |
| GUI 코어 (`libex2`) | `make libex2` | `make -C libex2 libex2` |
| GUI 코어와 공용 위젯 (`libex2`, `libexux`) | `make libexux` | `make -C libex2/exux` |

`make -C libex2`의 `all`, `release`, `install`, `clean`은 `libec2`와 `libex2`에 적용됩니다.
공용 위젯과 XML 화면을 쓰려면 `make libexux`로 `libex2`와 `libexux`를 함께 빌드해주세요.
`CONF_X11=y`를 추가하면 GUI 라이브러리를 X11용으로 빌드합니다.
화면 설정은 콘솔 라이브러리에 영향을 주지 않습니다.

다음 표는 x86-64 Linux에서 X11용으로 빌드한 디버그 파일과 콘솔용 파일을 보여 줍니다.

| 파일 | 내용 |
|---|---|
| `out/dbg/libec2_linux_x64.a` | 콘솔용 libec2 정적 라이브러리 |
| `out/dbg/libex2_x11_x64.a` | EXGL 기반 libex2 정적 라이브러리 |
| `out/dbg/libex2_x11_x64.so` | EXGL 기반 libex2 공유 라이브러리 |
| `out/dbg/appcore_linux_x64_a.bin` | 선택 대상 appcore 실행 파일 (libec2 정적 링크) |
| `out/dbg/appdemo_x11_x64_a.bin` | Cairo 선택 시 appdemo 실행 파일 (정적 링크) |
| `out/dbg/appdemo_x11_x64_exgl_a.bin`, `out/dbg/appdemo_x11_x64_exgl.fonts`, `out/dbg/appdemo_x11_x64_exgl.images` | 기본 EXGL 실행 파일과 글꼴·이미지 팩 |
| `out/dbg/libexux_x11_x64.a`, `out/dbg/libexux_x11_x64.so` | EXGL 기반 확장 위젯 라이브러리 |
| `out/dbg/appdemo2_x11_x64_a.bin` | appdemo2 실행 파일 (정적 링크) |
| `out/dbg/appcai_x11_x64_a.bin` | 선택 대상 appcai 실행 파일 (libexux·libex2 정적 링크) |

[EXGL](extk-1.2/libex2/exgl/exgl.h)을 사용할 때는 `<exgl.h>`를 포함합니다.
그리기 콜백은 `canvas->gc()`로 캔버스에 내장된 `ExglCtx`를 빌립니다.
`CONF_CAIRO=y`인 앱은 [AppGl](extk-1.2/appcommon/appgl.h)로 같은 픽셀 버퍼에
Cairo 컨텍스트를 연결하고 `cairo_*` 함수를 직접 호출합니다.
이 구성을 Makefile 없이 컴파일할 때는 `-DCONF_CAIRO=1`을 지정해주세요.

Cairo 구성은 [앱 공용 소스](extk-1.2/appcommon/appgl.cpp)를 앱과 함께 컴파일합니다.
툴킷의 정적·공유 링크 모두 실행 파일에 Cairo와 FreeType을 링크합니다.
앱의 Cairo 사용 여부에 따라 libex2와 libexux를 따로 빌드할 필요는 없습니다.
콘솔 앱과 EXGL 전용 앱은 이 소스를 사용하지 않습니다.

### 앱별 Cairo 설정

`CONF_CAIRO=n`은 EXGL을 사용하고 `CONF_CAIRO=y`는 앱에서 아래 기능에 Cairo를 사용합니다.
기본값은 앱을 명시하고 `CONF_CAIRO`를 생략했을 때 적용됩니다.

| 대상 | 기본값 | `n` | `y` |
| --- | --- | --- | --- |
| appdemo | `n` | EXGL 글꼴·이미지 팩 | Cairo 그리기와 원본 리소스 |
| appdemo2 | `y` | EXGL 그리기와 PNG 저장 | Cairo 그리기와 PNG 저장 |
| apptetris | `n` | EXGL 보드 배경과 격자 | Cairo 보드 배경과 격자 |
| appcai | `y` | EXGL 영상 합성 | Cairo 영상 합성 |
| appkodi | `y` | `ExHost::renderPng()`로 스냅샷 저장 | Cairo로 스냅샷 저장 |
| extkbldr | `y` | EXGL 로고와 아이콘 | Cairo 로고와 아이콘 |

Linux의 `extk-1.2/`에서 대상 이름을 지정하면 한 설정을 여러 앱에 적용할 수 있습니다.

```sh
make CONF_CAIRO=n CONF_X11=y appdemo2 apptetris appcai appkodi extkbldr
make CONF_CAIRO=y CONF_X11=y appdemo2 apptetris appcai appkodi extkbldr
```

위 다섯 대상은 설정을 바꿔도 같은 실행 파일명을 사용합니다.
순서대로 빌드하면 마지막 구성만 남으므로 두 버전을 보관하려면 `OUTDIR`을 구분해주세요.
공용 위젯은 두 구성 모두 EXGL로 그리며 `libexux`의 FreeType, HanShape와 ICU를 사용합니다.
빌더가 생성하는 프로젝트는 편집기 설정과 관계없이 EXGL을 사용합니다.

Visual Studio 2022·2026에서는 MSBuild에 `/p:CONF_CAIRO=n` 또는 `/p:CONF_CAIRO=y`를 전달합니다.
Windows용 프로젝트는 appkodi를 제외한 다섯 앱에 제공됩니다.
MSYS2에서는 appdemo2, appcai와 extkbldr의 `win32.mk`에 같은 Make 설정을 사용합니다.

### 빌드 옵션과 기본 대상

- 기본 빌드에서 `CONF_X11`을 빼면 프레임버퍼(`_fb0`) 빌드가 됩니다.
- `CONF_IMM_GIF=y`(기본값)이면 [ExImage](extk-1.2/docs/refdoc/ko/api/ExImage.md#load)가
  GIF87a·GIF89a의 첫 프레임을 정지 이미지로 읽습니다.
  EXGL과 Cairo 모두 같은 내장 디코더를 사용하며 애니메이션 재생과 GIF 저장은 지원하지 않습니다.
  실행 시 GIF를 읽지 않으면 GNU Make에서는 `CONF_IMM_GIF=n`으로, MSBuild에서는
  `/p:CONF_IMM_GIF=n`으로 디코더를 제외할 수 있습니다.
- `CONF_IMM_TIFF=y`(기본값)이면 Classic TIFF(`.tif`, `.tiff`)의 첫 페이지를 읽습니다.
  EXGL과 Cairo는 같은 내장 TIFF 디코더를 사용하며 추가 라이브러리가 필요하지 않습니다.
  GNU Make에서는 `CONF_IMM_TIFF=n`으로, MSBuild에서는 `/p:CONF_IMM_TIFF=n`으로
  실행 시 사용하는 디코더를 제외할 수 있습니다.
  호스트의 `exgl_bake`는 이 설정과 관계없이 TIFF를 이미지 팩에 넣을 수 있습니다.
- `CONF_SDK=MX6|MX8|MX9|ZYNQ|RPI4|RPI5`로 교차 컴파일합니다.
- Windows의 MSYS2 셸에서 `make CONF_SDK=MSYS64`는 MinGW-w64의 64비트 GCC를 선택해
  `libec2`와 `out/dbg/appcore_win32_x64_a.exe`를 빌드합니다.
  같은 `extk-1.2/`에서 `make -C libex2 CONF_SDK=MSYS64`를 실행하면
  `out/dbg/libec2_win32_x64.a`와 `out/dbg/libex2_win32_x64.a`를 만듭니다.
  MSYS64에서는 정적 라이브러리만 만듭니다.
- Linux와 Visual Studio에서 appdemo는 기본으로 EXGL을 사용합니다.
  Linux의 `extk-1.2/`에서 `make appdemo CONF_CAIRO=n`은 EXGL 구성을,
  `make appdemo CONF_CAIRO=y`는 Cairo 구성을 빌드합니다.
  `make -C appdemo both`는 두 구성을 차례로 빌드합니다.
  Visual Studio에서는 MSBuild에 `/p:CONF_CAIRO=y`를 전달하면 Cairo를 선택합니다.
- Linux에서 기본 빌드는 EXGL을 내장한 libex2와 libexux, appdemo를 만듭니다.
  [확장 위젯](extk-1.2/libex2/exux/README.md)도 EXGL로 그리며 글자 경계 처리에 ICU를 씁니다.
  타깃을 생략하고 `make CONF_CAIRO=y`를 실행하면 appdemo가 Cairo를 사용하고
  appdemo2도 빌드합니다.
  여기에 `CONF_X11=y`를 추가하면 apptetris도 빌드합니다.
  Visual Studio에서도 같은 `libexux`와 `libex2` 프로젝트를 사용합니다.
- Linux에서 `CPPFLAGS=-DIOMUX_PPOLL`을 지정하면 앱과 라이브러리가 함께 PPOLL을 사용합니다.
  `EX_CORE_ONLY`는 콘솔 빌드에서만 사용합니다.
  GNU Make는 컴파일 조건이 바뀌면 오브젝트를 다시 만들고, 소스만 삭제하면 나머지 소스를
  다시 컴파일하지 않고 라이브러리를 갱신합니다.
  Linux에서 정적 `libex2`와 `libexux`를 옮길 때는 파일명 뒤에 `.abi`를 붙인 설정 파일도
  함께 복사해주세요.
  [빌더가 만든 Makefile](extk-1.2/extkbldr/README.md)은 두 라이브러리의 설정을 확인합니다.
  Linux의 `extk-1.2/`에서 `bash mkcore/test-build.sh`로 옵션 전환과 소스 삭제를 시험합니다.
- RTTI와 예외는 기본으로 켭니다.
  앱과 코어의 `CONF_RTTI` 설정을 맞춰주세요.
  `CONF_EXCEPTIONS=n`은 라이브러리와 appdemo의 예외 처리를 끕니다.
  appdemo2와 extkbldr는 예외를 직접 처리하므로 앱 코드에서는 예외 처리를 유지합니다.
  Linux 빌드 호스트에는 C++17 컴파일러, pkg-config, FreeType과 libpng가 필요합니다.
  기본 EXGL 앱은 초기화할 때 실행 파일 옆의 `.fonts`와 `.images`를 읽습니다.
  `CONF_IMM_PACK=n`이면 원본 BMP와 PNG를 따로 배포해야 합니다.
  [EXGL 빌드와 검증](extk-1.2/appdemo/EXGL.md)에서 일반 C++과 ARM NEON 선택,
  글꼴 팩 배포와 성능 측정 방법을 확인하면 됩니다.

콜백, 위젯, 워치와 스트림의 메모리 배치가 달라졌습니다.
공유 라이브러리의 이름이 같아도 앱과 라이브러리를 같은 버전의 헤더로 다시 빌드해주세요.

Windows에서는 설치한 Visual Studio 버전에 맞는 솔루션을 열어주세요.

| Visual Studio | 솔루션 |
| --- | --- |
| 2022 | [`extk-1.2/build-vs2022/extk-1.2-vs2022.sln`](extk-1.2/build-vs2022/extk-1.2-vs2022.sln) |
| 2026 | [`extk-1.2/build-vs2026/extk-1.2-vs2026.sln`](extk-1.2/build-vs2026/extk-1.2-vs2026.sln) |

두 솔루션 모두 `appcore`, `appdemo`, `appdemo2`, `appcai` 프로젝트를 포함합니다.
`appcore`를 선택해 빌드하면 `libec2` 정적 라이브러리와 Windows 콘솔 앱을 만듭니다.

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
| Esc | 대화상자나 시험 결과를 닫습니다. 둘 다 열려 있지 않으면 앱을 종료합니다. |
| `Right Panel` | 오른쪽 패널 표시 또는 숨기기 |
| `Run appcore` | 외부 appcore의 자체 시험 12개를 실행하고 항목별 결과와 합계 표시 |
| `Connect 4` / `Disconnect` | 로컬 `appcore` 서버 한 개와 TCP 연결 네 개를 열거나 닫기 |
| `Setup` → `TCP` | 채널당 목표 전송률과 패킷 본문 크기 선택 |
| `Setup` → [Stress Test](extk-1.2/docs/refdoc/ko/app/appdemo.md#stress-test) | 동시 요청 수, 목표 FPS와 반투명 레이어 수 조절 |
| `Draw Trace` | 다시 그리는 영역의 윤곽선 표시 또는 숨기기 |
| 터미널 입력 또는 `echo halt > /tmp/appdemo.fifo` | 실행 중 명령 (`halt`, `enum`, `dp <n>`) |

Linux에서 VS Code로 `appdemo`를 디버깅할 때 F5를 누르면 `appcore`도 함께 빌드합니다.
Linux 터미널에서 빌드할 때는 `extk-1.2/`에서 `make appcore`도 실행해주세요.
Windows에서는 Visual Studio에서 `appdemo`와 같은 구성으로 `appcore`를 빌드해주세요.

화면 아래쪽에서 `Right Panel`을 눌러주세요.
오른쪽 패널이 열리면 첫 번째 버튼에 `Run appcore`가, 두 번째 버튼에
[`Connect 4`](extk-1.2/docs/refdoc/ko/app/appdemo.md#connect-4)가 표시됩니다.
`appcore` 실행 파일이 다른 위치에 있으면
[`APPDEMO_APPCORE`](extk-1.2/docs/refdoc/ko/app/appdemo.md#appcore-연동-방법)에 경로를 지정해주세요.

두 버튼은 각각 `appcore`를 인자 없이 실행하고 전용 파이프로
[표준 입력 명령](extk-1.2/docs/refdoc/ko/app/appcore.md#controls)을 보냅니다.
`Run appcore`는 `selftest`를, `Connect 4`는 `tcp listen 0`과 `set`을 보냅니다.
서버가 설정을 확인하면 네 채널이 같은 서버 포트에 각각 연결합니다.
각 채널은 세션과 순번으로 응답을 구분합니다.
설정을 바꾸기 전에 네 채널 모두 이전 요청의 응답을 확인합니다.
다시 연결하면 이전 세션에서 늦게 도착한 응답은 거절합니다.
`appcore`의 `WatchNet`은 `IoMux`에 연결 소켓을 최대 16개까지 등록합니다.
[4채널 구조도](extk-1.2/docs/refdoc/ko/app/appdemo.md#4채널-연동-구조)에서 통신 경로를,
[순서도](extk-1.2/docs/refdoc/ko/app/appcore.md#4채널-처리-순서)에서 설정 변경 과정을
확인하면 됩니다.

`Setup`에서 `F2` → `End`를 누르면 부하 시험을 켭니다.
상단에 `appdemo`의 CPU 사용률, FPS, 수신량, 평균 왕복 시간과 오류 수가 표시됩니다.
`F1`로 돌아가면 무제한 전송과 최대 64 KiB의 본문을 선택할 수 있습니다.
`F2` → `Home`을 누르면 이전 TCP 설정으로 돌아갑니다.

### appcore

`appcore`는 화면 장치나 렌더러 없이 독립적으로 실행합니다.

Visual Studio에서는 `appcore`를 시작 프로젝트로 지정하고 x64로 실행합니다.
인자 없이 실행하면 `appcore>`에서 명령을 입력할 수 있습니다.
Windows PowerShell에서 `extk-1.2/`로 이동해 VS2026 Release 빌드를 시험하는 예입니다.
VS2022에서는 경로의 `build-vs2026`을 `build-vs2022`로 바꾸면 됩니다.

```powershell
.\build-vs2026\appcore\x64\Release\appcore.exe --selftest
```

Windows의 MSYS2 셸에서는 `extk-1.2/`에서 `make CONF_SDK=MSYS64 test-appcore`를 실행합니다.
Linux x86-64에서는 같은 디렉터리에서 다음 명령으로 빌드와 자체 시험, TCP 재접속 시험을 실행합니다.

```sh
make test-appcore
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 1000 --reconnect 2
```

Linux에서 TCP 서버와 appdemo를 연결하는 방법은
[appcore 설명서](extk-1.2/docs/refdoc/ko/app/appcore.md)에서 확인하면 됩니다.

### appcai

[appcai](extk-1.2/appcai/README.md)는 최대 25개 영상을 격자에 표시하고 선택한 채널의 소리를
재생합니다.
현재 디렉터리에 `caminfo.ini`가 없으면 빈 5×5 격자로 시작합니다.

Linux x86-64의 `extk-1.2/`에서 X11용으로 빌드하고 실행합니다.

```sh
make -j8 appcai
out/dbg/appcai_x11_x64_a.bin
```

Windows의 MSYS2 MINGW64에서는 같은 경로에서 `make CONF_SDK=MSYS64 -j8 appcai`를 실행한 뒤
`out/dbg/appcai_win32_x64_a.exe`를 실행합니다.
Linux와 MSYS2의 GNU Make 빌드에서 재생하려면 FFmpeg 5.1 이상과 SDL2 2.0.16 이상이 필요합니다.

Visual Studio 2022·2026 솔루션에서는 `appcai` 프로젝트를 x64로 빌드합니다.
[MSBuild 설정](extk-1.2/mkcore/msvc/appcai-media.props)은 저장소 옆의 `external/`에서
빌드 구성에 맞는 FFmpeg 패키지를 찾습니다.
`extk-1.2/` 기준으로 Debug는 `../../external/ffmpeg-110526/bin/ffmpeg-d/`,
Release는 `../../external/ffmpeg-110526/bin/ffmpeg/`를 사용합니다.
패키지 경로는 `/p:AppcaiMediaDir=C:\sdk\ffmpeg`로 지정하고, 재생 기능은
`/p:AppcaiMedia=false`로 끌 수 있습니다.
오디오 출력은 Windows의 WinMM을 사용합니다.
VS2026 Debug 실행 파일은 `extk-1.2/build-vs2026/appcai/x64/Debug/appcai.exe`입니다.

채널 설정과 화면 없이 PNG를 저장하는 방법은
[appcai 설명서](extk-1.2/docs/refdoc/ko/app/appcai.md)에서 확인하면 됩니다.

### appdemo2

appdemo2에는 토이 애니메이션, 한글 입력을 지원하는 사용자 편집, 스킨·언어 설정과 PNG 캡처가
있습니다.
Linux에서는 FIFO로, Windows에서는 명명 파이프 `\\.\pipe\appdemo2`로 명령을 받습니다.
두 플랫폼 모두 입력 녹화·재생과 표준 입력 리디렉션을 지원합니다.
[appdemo2 사용법](extk-1.2/appdemo2/README.md) ·
[libex2 사용 유형별 문서](extk-1.2/docs/extk.api/intro/appdemo2-02.md)

Windows에서는 Visual Studio 2022 또는 2026 솔루션의 `appdemo2` 프로젝트를 빌드합니다.
빌드에 사용한 솔루션에 맞춰 콘솔에서 `extk-1.2/build-vs2022/appdemo2/` 또는
`extk-1.2/build-vs2026/appdemo2/`로 이동합니다.
빌드 구성에 맞춰 `.\x64\Debug\appdemo2.exe` 또는 `.\x64\Release\appdemo2.exe`를 실행하면
로그와 명령 응답을 볼 수 있습니다.
[Windows 콘솔 실행 예제](extk-1.2/appdemo2/README.md#windows-콘솔에서-로그-보기)

Linux에서 X11용으로 빌드한 appdemo2는 저장소 루트에서 다음 명령으로 실행합니다.

```sh
cd extk-1.2/appdemo2
../out/dbg/appdemo2_x11_x64_a.bin
```

`extk-1.2/`에서 아래 명령을 실행하면 appdemo2와 글꼴 두 개, About 이미지를
`pkg/bin_x11_x64/`에 설치한 뒤 그 디렉터리에서 앱을 실행합니다.

```sh
make -C appdemo2 install CONF_X11=y
cd pkg/bin_x11_x64
./appdemo2_x11_x64_a.bin
```

X11용 앱과 라이브러리를 설치하려면 `extk-1.2/`에서
`make install CONF_X11=y CONF_CAIRO=y`를 실행합니다.
소스 SDK가 필요하면 `make sdk-core`를 별도로 실행합니다.
Cairo용 appdemo는 `pkg/bin_x11_x64/res/font/`에 글꼴 4개를, `pkg/bin_x11_x64/res/img/`에
이미지 2개를 설치합니다.
appdemo2도 이 중 글꼴 2개와 About 이미지를 사용합니다.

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

[개발 노트](extk-1.2/docs/devnote/README.md)와 [설계 변경 기록](DESIGN.md)에서 설계 근거와
측정 결과를 확인할 수 있습니다.
[appcore 설계서](extk-1.2/appcore/SDD.md)와 [appdemo 설계서](extk-1.2/appdemo/SDD.md)는
각 앱의 구조와 데이터 흐름을 설명합니다.
문서 상단의 **English** 링크를 누르면 같은 문서의 영어판이 열립니다.

[한영 레퍼런스](extk-1.2/docs/refdoc/README.md)에서
[API 색인](extk-1.2/docs/refdoc/ko/api/README.md)과
[앱 설명서](extk-1.2/docs/refdoc/ko/app/README.md)를 확인하면 됩니다.

[Embedded GUI 툴킷 소개](extk-1.2/docs/extk.api/intro/README.md)에서 30편의 원고와 게시한 글의
게시판·블로그 링크를 확인하면 됩니다.
게시 순서는 libec2(01~04번), appcore(05~08번), libex2(09~14번), appdemo(15~17번),
appdemo2(18~28번), 한영 레퍼런스 목록(29~30번)입니다.
게시판과 블로그 54개 글의 주소는
[소개 글 01~30번](extk-1.2/docs/extk.api/intro/README.md)과
[개발 노트 31~54번](extk-1.2/docs/devnote/README.md#게시판과-블로그)에서 확인하면 됩니다.
[29번 API 레퍼런스](extk-1.2/docs/extk.api/intro/ref-api.md)와
[30번 APP 예제](extk-1.2/docs/extk.api/intro/ref-app.md)에서 각 문서의 한국어판과 영어판을
열 수 있습니다.

아래 표는 09~15번 글의 블로그 링크입니다.

| 문서 | 내용 |
|---|---|
| [libex2 API 레퍼런스](https://www.execunix.net/2026/12/appdemo2-libex2-api.html) | 앱 구조, 위젯, 윈도우, 콜백, 메시지, 그리기 API |
| [ExCallback 설계](https://www.execunix.net/2026/12/appdemo2-api-01.html) | ExCallback 사용법과 Photon 콜백, Qt 시그널·슬롯과의 차이 |
| [ExWatch](https://www.execunix.net/2026/12/appdemo2-api-02.html) | Windows와 Linux의 GUI 이벤트 루프와 스레드 간 알림 |
| [ExRender](https://www.execunix.net/2026/12/appdemo2-api-03.html) | 영역 기반 컬링과 Opaque/Transparent 그리기 최적화 |
| [ExWidget 계층 트리](https://www.execunix.net/2026/12/appdemo2-api-04.html) | 침입형 원형 리스트와 STL 컨테이너 성능 비교 |
| [빌드 시스템](https://www.execunix.net/2026/12/appdemo2-api-05.html) | mkcore 분석과 기본 빌드 과정 |
| [appdemo 예제 사용법](https://www.execunix.net/2026/12/appdemo2-api-06.html) | 빌드, 실행, 화면 구성, 콘솔 명령 |

## 라이선스

| ExTk 자체 코드 | 라이선스 |
| --- | --- |
| `libex2`(`libec2`와 EXGL 포함), `libexux`, `extkbldr`, `appcommon`, 공통 빌드 규칙 | [MPL-2.0](LICENSE) |
| `appcore`, `appdemo`, `appdemo2`, `apptetris`, `appcai`, `appkodi`, 문서 예제 | [MIT](LICENSE-MIT) |
| `extkbldr`가 생성하는 C++ 파일과 Makefile의 ExTk 템플릿 부분 | [MIT](LICENSE-MIT) |

템플릿의 MIT 라이선스는 사용자 코드, 입력 데이터와 링크한 라이브러리에는 적용되지 않습니다.
외부 코드, 글꼴, 이미지와 기타 리소스는 원래 이용 조건을 따릅니다.
이전 ExRegion 구현의 외부 코드 고지는 [NOTICE](NOTICE)에 보관합니다.
