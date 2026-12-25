# extk - execunix toolkit

**한국어** | [English](README.en.md)

ExeCUnix Project for the Embedded Unix

C.H Park <execunix@gmail.com>

Welcome to Rectangles and Callbacks World.

extk는 임베디드 Linux 보드와 Windows에서 같은 코드로 동작하는 경량 C++ GUI 툴킷입니다. 화면은 사각형 위젯의 트리로, 동작은 콜백으로 표현합니다. 핵심 라이브러리는 **libex2**이며, 예제로 **appdemo**와 **appdemo2**를 제공합니다.

![appdemo 메인 화면](extk-1.2/docs/extk.api/intro/img/appdemo-01-main.png)

## 특징

- **가벼운 위젯 트리**: 위젯 안에 연결 포인터를 넣은 침입형 원형 리스트. 메모리 할당 없이 O(1)로 붙이고, 떼고, Z 순서를 바꿉니다.
- **콜백 중심 설계**: QNX Photon의 콜백 체인과 Qt Signal/Slot의 멤버 함수 연결을 본떴습니다. 콜백의 반환값(`Ex_Continue`, `Ex_Break`, `Ex_Remove`, `Ex_Halt`)으로 이벤트 흐름을 제어하며, moc 같은 별도의 코드 생성 도구가 필요 없습니다.
- **영역 기반 렌더링**: 바뀐 영역만 다시 그리고, 불투명한 위젯에 가려진 부분은 그리지 않습니다(occlusion culling). 그리기에는 cairo를 씁니다.
- **스레드별 이벤트 루프 (`ExWatch`)**: 타이머, fd/HANDLE 감시, 메시지 처리를 스레드마다 따로 돌리며, Windows와 Linux에서 같은 API로 동작합니다.
- **다양한 출력 대상**: X11 윈도우, Linux 프레임버퍼(`/dev/fb0`), Win32 윈도우
- **교차 컴파일**: i.MX6/8/9 (Yocto), Zynq (PetaLinux), Raspberry Pi 4/5 툴체인 설정이 들어 있습니다.

## 스크린샷

아래는 appdemo를 기본 빌드 환경(x86-64 Linux, X11)에서 실행해 찍은 화면입니다.

| | |
|---|---|
| ![메뉴와 오른쪽 패널](extk-1.2/docs/extk.api/intro/img/appdemo-02-menu.png) | ![모달 설정 대화상자](extk-1.2/docs/extk.api/intro/img/appdemo-03-setup.png) |
| **메뉴와 패널**: 메뉴바와 팝업 메뉴, 버튼으로 켠 오른쪽 패널 | **모달 대화상자**: `ExModalBlock()`으로 띄운 반투명 설정 대화상자 |
| ![다시 그리는 영역 표시](extk-1.2/docs/extk.api/intro/img/appdemo-04-drawtrap.png) | ![메인 화면](extk-1.2/docs/extk.api/intro/img/appdemo-01-main.png) |
| **다시 그리는 영역 표시**: `exDrawFuncTrap`으로 이번 프레임에 다시 그린 영역을 테두리로 표시. 애니메이션이 있는 부분만 다시 그려집니다. | **메인 화면**: 이미지 배경, 반투명 패널과 버튼, 텍스트 애니메이션, 백버퍼 위젯 합성 |

## 저장소 구성

```
extk-1.2/
├── libex2/          # GUI 라이브러리 (위젯, 윈도우, 콜백, 렌더러, 이벤트 루프, 이미지, cairo 래퍼)
│   ├── target-ar/   #   정적 라이브러리 빌드
│   └── target-so/   #   공유 라이브러리 빌드
├── appdemo/         # 기본 예제 프로그램과 공용 글꼴·이미지 (res/)
├── appdemo2/        # 예제 프로그램과 빌드·실행 안내
├── mkcore/          # 공용 빌드 설정 (config.mk, depend.mk)
├── refdoc/          # libex2·libextk 한영 API 레퍼런스와 앱 설명서
├── extk.api/        # api.execunix.net에 게시한 기술 안내 글
│   └── intro/       #   Embedded GUI 툴킷 소개 원고 01~20 (Markdown)
├── build-vs2022/    # Windows용 Visual Studio 2022 프로젝트
├── build-vs2026/    # Windows용 Visual Studio 2026 프로젝트
└── Makefile         # libex2와 예제 프로그램을 빌드
```

## 빌드 (Linux)

필요한 개발 패키지 예시 (Debian/Ubuntu 패키지 이름):

```sh
sudo apt install build-essential libx11-dev libcairo2-dev libpixman-1-dev \
    libfreetype-dev libfontconfig1-dev libpng-dev libjpeg-dev zlib1g-dev libgtk-3-dev
```

아래 명령은 호스트 컴파일러와 X11 출력을 사용합니다.

```sh
cd extk-1.2
make CONF_X11=y -j$(nproc)                  # 디버그 빌드
make CONF_X11=y RELEASE_BUILD=y -j$(nproc)  # -O2 빌드
make CONF_X11=y clean
```

결과물은 `extk-1.2/out/dbg/`에 생깁니다. `RELEASE_BUILD=y`로 빌드하면 `extk-1.2/out/rel/`에 같은 이름으로 생깁니다.

| 파일 | 내용 |
|---|---|
| `out/dbg/libex2_x11_x64.a` | libex2 정적 라이브러리 |
| `out/dbg/libex2_x11_x64.so` | libex2 공유 라이브러리 |
| `out/dbg/appdemo_x11_x64_a.bin` | appdemo 실행 파일 (정적 링크) |
| `out/dbg/appdemo2_x11_x64_a.bin` | appdemo2 실행 파일 (정적 링크) |

- `CONF_X11`을 빼면 프레임버퍼(`_fb0`) 빌드가 됩니다.
- `CONF_SDK=MX6|MX8|MX9|ZYNQ|RPI4|RPI5`로 교차 컴파일합니다.

Windows에서 빌드하려면 `extk-1.2/build-vs2026/extk-1.2-vs2026.sln`(Visual Studio 2026) 또는
`extk-1.2/build-vs2022/extk-1.2-x64.sln`(Visual Studio 2022)을 엽니다. 두 솔루션 모두 `appdemo`와
`appdemo2` 프로젝트를 담고 있습니다.

## 실행

appdemo는 현재 폴더를 기준으로 리소스(`res/`)와 설정 파일(`ex2demo.ini`)을 찾으므로 `appdemo` 폴더에서 실행합니다.

```sh
cd extk-1.2/appdemo
../out/dbg/appdemo_x11_x64_a.bin
```

| 조작 | 동작 |
|---|---|
| 방향키, Tab, Enter | 포커스 이동, 버튼 실행 |
| Esc | 종료 (대화상자가 열려 있으면 대화상자 닫기) |
| `btns0-1` | 오른쪽 패널 켜기/끄기 |
| `btns1-1` | 모달 설정 대화상자 |
| `btns1-5` | 다시 그리는 영역 표시 켜기/끄기 |
| 터미널 입력 또는 `echo halt > /tmp/appdemo.fifo` | 실행 중 명령 (`halt`, `enum`, `dp <n>`) |

### appdemo2

appdemo2에는 토이 애니메이션, 한글 입력을 지원하는 사용자 편집, 스킨·언어 설정과 PNG 캡처가 있습니다. Linux는 FIFO 명령과 입력 녹화·재생을 지원하고, Windows는 명명 파이프 `\\.\pipe\appdemo2`로 명령을 받습니다. 두 플랫폼 모두 표준 입력 리다이렉션을 지원합니다. [appdemo2 사용법](extk-1.2/appdemo2/README.md) · [libex2 사용 유형별 문서](extk-1.2/docs/extk.api/intro/appdemo2-02.md)

Windows에서는 Visual Studio 2022 또는 2026 솔루션의 `appdemo2` 프로젝트를 빌드합니다. 콘솔에서 실행할 때는 사용한 솔루션에 맞춰 `extk-1.2/build-vs2022/appdemo2` 또는 `extk-1.2/build-vs2026/appdemo2`에서 `appdemo2.exe`를 실행하면 로그와 명령 응답을 볼 수 있습니다. [Windows 콘솔 실행 예제](extk-1.2/appdemo2/README.md#windows-콘솔에서-로그-보기)

Linux 예제는 `extk-1.2/appdemo2`에서 빌드하고 실행합니다.

```sh
cd extk-1.2/appdemo2
../out/dbg/appdemo2_x11_x64_a.bin
```

`extk-1.2`에서 아래 명령을 실행하면 `pkg/bin_x11_x64/`에 `appdemo2`와 실행에 필요한 글꼴 두 개 및 About 이미지를 설치합니다. 전체 패키지를 만들려면 `make install CONF_X11=y`를 사용합니다.

```sh
make -C appdemo2 install CONF_X11=y
cd pkg/bin_x11_x64
./appdemo2_x11_x64_a.bin
```

## 테스트 결과

2026-12-08, 기본 빌드 환경에서 appdemo를 처음부터 빌드하고 실행해 확인했습니다.

| 항목 | 결과 |
|---|---|
| 환경 | x86-64 Linux (X11), GCC, `make CONF_X11=y -j16` |
| 빌드 | 성공. libex2 28개 파일 × 2(`.a`, `.so`), appdemo 12개 파일. 약 10초 |
| 경고 | 20개 (쓰지 않는 변수, `this`의 NULL 비교) |
| 실행 | 800×480 X11 윈도우 표시. 메뉴, 패널, 모달 대화상자, 애니메이션, 다시 그리는 영역 표시 동작 확인 |
| 종료 | `halt` 명령으로 정상 종료 (`WatchApp::cleanup` → `fini(0)`) |

## 문서

[한영 레퍼런스](extk-1.2/docs/refdoc/README.md)에서 [API 색인](extk-1.2/docs/refdoc/ko/api/README.md)과 [앱 설명서](extk-1.2/docs/refdoc/ko/app/README.md)를 확인하세요.

[Embedded GUI 툴킷 소개](extk-1.2/docs/extk.api/intro/README.md)에서 20편의 원고와 각 글의 게시판·블로그 링크를 확인하세요. [19번 API 레퍼런스](extk-1.2/docs/extk.api/intro/ref-api.md)와 [20번 APP 예제](extk-1.2/docs/extk.api/intro/ref-app.md)에서 각 문서의 한국어판과 영어판을 열 수 있습니다.

아래 표는 1~7번 글의 블로그 링크입니다.

| 문서 | 내용 |
|---|---|
| [libex2 API 레퍼런스](https://www.execunix.net/2026/12/libex2-api-extk-12.html) | 앱 골격, 위젯, 윈도우, 콜백, 타이머, 이벤트 루프, 그리기 API |
| [appdemo 예제 사용법](https://www.execunix.net/2026/12/extk-appdemo-extk-12.html) | 빌드, 실행, 화면 구성, 소스 구성, 예제 패턴 |
| [ExCallback 설계](https://www.execunix.net/2026/12/excallback-photon-qt-signalslot-extk-12.html) | Photon 콜백, Qt Signal/Slot과의 비교와 사용법 |
| [ExWatch](https://www.execunix.net/2026/12/exwatch-windows-linux-extk-12.html) | Windows/Linux 공용 스레드 이벤트 루프와 동기화 |
| [ExRender](https://www.execunix.net/2026/12/exrender-opaquetransparent-extk-12.html) | 영역 기반 컬링과 Opaque/Transparent 그리기 최적화 |
| [ExWidget 계층 트리](https://www.execunix.net/2026/12/exwidget-stl-extk-12.html) | 침입형 원형 리스트와 STL 컨테이너 성능 비교 |
| [빌드 시스템](https://www.execunix.net/2026/12/extk-mkcore-confsdk-confx11y-extk-12.html) | mkcore 분석과 기본 빌드 과정 |

## 라이선스

소스 파일은 GPL-2.0-or-later(`SPDX-License-Identifier: GPL-2.0+`)입니다. 저장소의 [LICENSE](LICENSE)에는 GNU GPL v3 전문이 들어 있습니다.
