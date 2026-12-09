# extk - execunix toolkit

**한국어** | [English](README.en.md)

ExeCUnix Project for the Embedded Unix

C.H Park <execunix@gmail.com>

Welcome to Rectangles and Callbacks World.

extk는 임베디드 Linux와 Windows용 경량 C++ GUI 툴킷입니다. 화면은 사각형 위젯의 트리로, 동작은 콜백으로 표현합니다. **libex2**가 창·렌더링·이벤트 루프를 맡고, **libextk**는 표준 위젯과 XML UI를 제공합니다. **extkbldr**로 화면을 편집하고 C++ 코드를 생성할 수 있습니다.

![appdemo 메인 화면](extk-1.2/doc/images/appdemo-01-main.jpg)

## 특징

- **가벼운 위젯 트리**: 위젯 안에 연결 포인터를 넣은 침입형 원형 리스트. 메모리 할당 없이 O(1)로 붙이고, 떼고, Z 순서를 바꿉니다.
- **콜백 중심 설계**: QNX Photon의 콜백 체인과 Qt Signal/Slot의 멤버 함수 연결을 본떴습니다. 콜백의 반환값(`Ex_Continue`, `Ex_Break`, `Ex_Remove`, `Ex_Halt`)으로 이벤트 흐름을 제어하며, moc나 힙 할당이 필요 없습니다.
- **영역 기반 렌더링**: 바뀐 영역만 다시 그리고, 불투명한 위젯에 가려진 부분은 그리지 않습니다(occlusion culling). 그리기에는 cairo를 씁니다.
- **스레드별 이벤트 루프 (`ExWatch`)**: 타이머, fd/HANDLE 감시, 메시지 처리를 스레드마다 따로 돌리며, Windows와 Linux에서 같은 API로 동작합니다.
- **다양한 출력 대상**: X11 창, Linux 프레임버퍼(`/dev/fb0`), Win32 창
- **교차 컴파일**: i.MX6/8/9 (Yocto), Zynq (PetaLinux), Raspberry Pi 4/5 툴체인 설정이 들어 있습니다.
- **XML UI와 빌더**: 한 화면을 런타임에 읽거나 C++로 생성할 수 있습니다. 프로젝트 XML은 시작 화면과 창 내부 모달 대화상자를 연결하며, Linux X11에서는 빌더에서 생성 앱을 컴파일해 별도 창으로 실행할 수 있습니다.

## 스크린샷

아래는 appdemo를 기본 빌드 환경(x86-64 Linux, X11)에서 실행해 찍은 화면입니다.

| | |
|---|---|
| ![메뉴와 오른쪽 패널](extk-1.2/doc/images/appdemo-02-menu.jpg) | ![모달 설정 대화상자](extk-1.2/doc/images/appdemo-03-setup.jpg) |
| **메뉴와 패널**: 메뉴바와 팝업 메뉴, 버튼으로 켠 오른쪽 패널 | **모달 대화상자**: `ExModalBlock()`으로 띄운 반투명 설정 창 |
| ![다시 그리는 영역 표시](extk-1.2/doc/images/appdemo-04-drawtrap.jpg) | ![메인 화면](extk-1.2/doc/images/appdemo-01-main.jpg) |
| **다시 그리는 영역 표시**: `exDrawFuncTrap`으로 이번 프레임에 다시 그린 영역을 테두리로 표시. 애니메이션이 있는 부분만 다시 그려집니다. | **메인 화면**: 이미지 배경, 반투명 패널과 버튼, 텍스트 애니메이션, 오프스크린 창 합성 |

## 저장소 구성

```
extk-1.2/
├── libex2/          # GUI 라이브러리 (위젯, 창, 콜백, 렌더러, 이벤트 루프, 이미지, cairo 래퍼)
│   ├── target-ar/   #   정적 라이브러리 빌드
│   └── target-so/   #   공유 라이브러리 빌드
├── libextk/         # 표준 위젯, XML 화면·프로젝트, 데스크톱 호스트
├── extkbldr/        # UI 빌더, 명령줄 도구, 예제와 회귀 테스트
├── appdemo/         # 예제 프로그램 (src/, res/ 글꼴과 이미지)
├── appkodi/         # 미디어 센터 예제
├── mkcore/          # 공용 빌드 설정 (config.mk, depend.mk)
├── doc/             # 문서 (HTML)
├── build-vs2026/    # Windows용 Visual Studio 프로젝트
└── Makefile         # 라이브러리와 앱의 빌드 의존성 관리
```

## 빌드 (Linux)

필요한 개발 패키지 예시 (Debian/Ubuntu 패키지 이름):

```sh
sudo apt install build-essential libx11-dev libcairo2-dev libpixman-1-dev \
    libfreetype-dev libfontconfig1-dev libpng-dev libjpeg-dev zlib1g-dev libgtk-3-dev
```

`CONF_SDK`를 생략하면 호스트 컴파일러를 사용합니다. X11 출력을 사용하려면 `CONF_X11=y`를 지정합니다.

```sh
cd extk-1.2
make CONF_X11=y -j$(nproc)                  # 디버그 빌드
make CONF_X11=y RELEASE_BUILD=y -j$(nproc)  # -O2 빌드
make CONF_X11=y clean
```

결과물은 `extk-1.2/out/`에 생깁니다.

| 파일 | 내용 |
|---|---|
| `out/libex2_x11_x64.a` | libex2 정적 라이브러리 |
| `out/libex2_x11_x64.so` | libex2 공유 라이브러리 |
| `out/libextk_x11_x64.a` | libextk 정적 라이브러리 |
| `out/extkbldr_x11_x64.bin` | GUI 빌더와 명령줄 도구 |
| `out/appdemo_x11_x64.bin` | appdemo 실행 파일 |

- `CONF_X11`을 빼면 프레임버퍼(`_fb0`) 빌드가 됩니다. `libex2`의 직접 출력 경로와 별개로 `libextk`의 `EtHost`는 이 구성에서 헤드리스만 지원합니다. extkbldr는 창 없이 문서 검증, PNG 렌더링과 코드 생성을 할 수 있습니다.
- `CONF_SDK=MX6|MX8|MX9|ZYNQ|RPI4|RPI5`로 교차 컴파일합니다.

Windows에서는 `extk-1.2/build-vs2026/extk-1.2-vs2026.sln`을 Visual Studio로 엽니다.

## 실행

appdemo는 현재 폴더를 기준으로 리소스(`res/`)와 설정 파일(`ex2demo.ini`)을 찾으므로 `appdemo` 폴더에서 실행합니다.

```sh
cd extk-1.2/appdemo
../out/appdemo_x11_x64.bin
```

| 조작 | 동작 |
|---|---|
| 방향키, Tab, Enter | 포커스 이동, 버튼 실행 |
| Esc | 종료 (대화상자가 열려 있으면 대화상자 닫기) |
| `btns0-1` | 오른쪽 패널 켜기/끄기 |
| `btns1-1` | 모달 설정 대화상자 |
| `btns1-5` | 다시 그리는 영역 표시 켜기/끄기 |
| 터미널 입력 또는 `echo halt > /tmp/app.fifo` | 실행 중 명령 (`halt`, `enum`, `dp <n>`) |

### XML 프로젝트 빌드와 실행

Linux X11로 빌드한 뒤 저장소 루트에서 다음 명령을 실행합니다. 빌더에서 같은 프로젝트를 열고 **빌드 → 빌드 및 실행**을 선택해도 됩니다. `Ctrl+T`는 컴파일하지 않고 빌더 안에서 테스트합니다.

```sh
cd extk-1.2
out/extkbldr_x11_x64.bin build-run extkbldr/ui/settings-project/settings-demo.xml -o out/settings-demo
```

디스플레이 없이 컴파일만 확인할 때는 `--build-only`를 추가합니다. 출력 경로와 로그, 사용자 코드 보존 규칙은 [extkbldr 사용법](extk-1.2/extkbldr/README.md#빌드-및-실행-linux-x11)을 참고하세요.

## 테스트 결과

2026-12-09에 x86-64 Linux에서 X11·프레임버퍼 구성의 빌드와 각각 `make -C extkbldr CONF_X11=y test`, `make -C extkbldr CONF_X11=n test`를 확인했습니다. X11에서는 `make -C extkbldr CONF_X11=y test-x11`과 실제 설정 예제의 빌드·실행도 확인했습니다. 프레임버퍼 직접 출력과 Windows 실행은 이번 확인에 포함하지 않았습니다.

다음은 2026-12-08에 X11에서 appdemo를 처음부터 빌드하고 실행한 기록입니다.

| 항목 | 결과 |
|---|---|
| 환경 | x86-64 Linux (X11), GCC, `make CONF_X11=y -j16` |
| 빌드 | 성공. libex2 28개 파일 × 2(`.a`, `.so`), appdemo 12개 파일. 약 10초 |
| 경고 | 20개 (쓰지 않는 변수, `this`의 NULL 비교) |
| 실행 | 800×480 X11 창 표시. 메뉴, 패널, 모달 대화상자, 애니메이션, 다시 그리는 영역 표시 동작 확인 |
| 종료 | `halt` 명령으로 정상 종료 (`WatchApp::cleanup` → `fini(0)`) |

## 문서

`extk-1.2/doc/`에 있는 문서는 블로그에도 게시되어 있습니다.

| 문서 | 내용 |
|---|---|
| [libextk 사용법](extk-1.2/libextk/README.md) | 표준 위젯, XML 런타임 로드, 프로젝트 API와 첫 화면 예제 |
| [extkbldr 사용법](extk-1.2/extkbldr/README.md) · [위젯 레퍼런스](extk-1.2/extkbldr/WIDGETS.md) | GUI 편집부터 코드 생성·빌드·실행까지, 위젯별 속성과 이벤트 |
| [임베디드 GUI 툴킷 비교](EMBEDDED_GUI_TOOLKITS.md) | LVGL, MiniGUI, Qt for MCUs와 extk의 설계·배포 흐름 비교 |
| [libex2 API 레퍼런스](http://www.execunix.net/2026/12/libex2-api-extk-12.html) | 앱 골격, 위젯, 창, 콜백, 타이머, 이벤트 루프, 그리기 API |
| [appdemo 예제 사용법](http://www.execunix.net/2026/12/extk-appdemo-extk-12.html) | 빌드, 실행, 화면 구성, 소스 구성, 예제 패턴 |
| [ExCallback 설계](http://www.execunix.net/2026/12/excallback-photon-qt-signalslot-extk-12.html) | Photon 콜백, Qt Signal/Slot과의 비교와 사용법 |
| [ExWatch](http://www.execunix.net/2026/12/exwatch-windows-linux-extk-12.html) | Windows/Linux 공용 스레드 이벤트 루프와 동기화 |
| [ExRender](http://www.execunix.net/2026/12/exrender-opaquetransparent-extk-12.html) | 영역 기반 컬링과 Opaque/Transparent 그리기 최적화 |
| [ExWidget 계층 트리](http://www.execunix.net/2026/12/exwidget-stl-extk-12.html) | 침입형 원형 리스트와 STL 컨테이너 성능 비교 |
| [빌드 시스템](http://www.execunix.net/2026/12/extk-mkcore-confsdk-confx11y-extk-12.html) | mkcore 분석과 기본 빌드 과정 |

## 라이선스

소스 파일은 GPL-2.0-or-later(`SPDX-License-Identifier: GPL-2.0+`)입니다. 저장소의 [LICENSE](LICENSE)에는 GNU GPL v3 전문이 들어 있습니다.
