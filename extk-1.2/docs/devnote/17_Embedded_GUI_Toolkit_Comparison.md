# 임베디드 GUI 툴킷 비교 — extk, LVGL, MiniGUI, Qt for MCUs

[English](en/17_Embedded_GUI_Toolkit_Comparison.md)

[개발 노트 목록](README.md) · [libexux 사용법](../../libex2/exux/README.md) · [extkbldr 사용법](../../extkbldr/README.md) · [22편 · 통합 설계](22_Integrated_Design.md)

**외부 제품 조사 기준일** 2026-12-09 · **비교 기준** 저장소의 extk 1.2 작업 트리와 각 프로젝트의 공식 문서·소스

임베디드 Linux에서 **윈도우와 이벤트 처리 구조**가 extk에 가장 가까운 툴킷은 MiniGUI입니다. **XML로 화면을 설계하고 코드를 생성하는 흐름**은 LVGL Pro가 가장 가깝습니다. Qt for MCUs는 설계 결과를 보드용 빌드로 이어 주는 도구 체인의 비교 사례입니다. extk는 **같은 XML을 실행 중에 읽거나 C++ 코드로 변환할 수 있습니다.** 이 장점을 살리려면 빌더에서 검증을 마친 뒤 바로 빌드하고 실행할 수 있어야 합니다. [libexux 사용법](../../libex2/exux/README.md) · [extkbldr 사용법](../../extkbldr/README.md)

각 프로젝트의 공식 문서와 소스를 바탕으로 실행 환경, UI 작성과 배포 방법, 렌더링 경계, 라이선스를 비교했습니다. 동일한 보드에서 RAM 사용량, 플래시 용량, 초당 프레임 수를 측정하는 시험은 비교 범위에서 제외했습니다.

---
## 1. 한눈에 보는 차이

| 비교 항목 | extk 1.2 | LVGL | MiniGUI | Qt for MCUs |
| --- | --- | --- | --- | --- |
| 주 대상 | 임베디드 Linux와 Win32 | 베어메탈 MCU·RTOS·Linux | 임베디드 Linux 및 지원 RTOS | 지원 보드의 베어메탈·RTOS, 일부 Linux MPU |
| UI 표현 | C++ 위젯·콜백 또는 `<Screen>`·`<Project>` XML | C 위젯 API. 별도 LVGL Pro에서 XML 작성 | C 윈도우 프로시저·메시지·컨트롤 | Qt Quick Ultralite의 QML 서브셋과 C++ 로직 |
| 작성 → 배포 | extkbldr → XML 런타임 로드 또는 C++ 생성. Linux X11 프로젝트 빌드·실행 지원 | LVGL Pro 선택 사용 → XML 미리보기·C 내보내기 → 펌웨어 빌드 | C 코드 중심. mGNCS 기반 별도 miniStudio 사례 | Qt Design Studio → `.qmlproject`·CMake → 대상 빌드·실행 |
| 출력과 윈도우 | `libex2`와 `libexux`는 EXGL 내장, `appdemo`는 Cairo 선택 가능. X11·Win32 `ExHost`, 저수준 `/dev/fb0` | 디스플레이별 버퍼·flush. Linux `fbdev`·DRM/KMS 등 | 그래픽·입력 추상화. 프로세스·스레드·단일 태스크 모드 | Ultralite 렌더러와 대상별 플랫폼 포트·버퍼 구성 |
| 라이선스 구분 | 라이브러리·빌더 MPL-2.0, 예제·생성 템플릿 MIT | Open 코어 MIT. Pro 편집 도구는 별도 약관 | Core는 GPLv3 계열과 상용 옵션. 배포본별 확인 | 상용 제품. 기간 제한 평가판은 기기 배포 불가 |

---
## 2. 비교 기준인 extk의 현재 상태

- **라이브러리와 앱의 그리기 경계를 구분합니다.** `libex2`는 위젯 트리와 `ExWatch`를 제공하고 [EXGL](09_ExRender_With_ExImage_And_EXGL.md)을 내장합니다. `libexux`의 공용 위젯도 EXGL로 그립니다. Cairo를 쓰는 앱은 [AppGl](../../appcommon/appgl.h)로 같은 캔버스에 그립니다. XML을 검증하고 위젯을 만들 때, 빌더에서 편집하고 코드를 생성할 때 모두 `libexux`의 속성·이벤트 정의를 사용합니다. `extkbldr`는 `check`, `render`, `gen`과 Linux X11용 `build-run`을 제공하며 생성 파일과 사용자 C++ 코드를 구분합니다. [프로젝트 개요](../../../README.md) · [libexux](../../libex2/exux/README.md) · [extkbldr 명령](../../extkbldr/README.md#명령)
- **프로젝트 모듈은 현재 한 윈도우 안에서 동작합니다.** 시작 `Window`와 `Dialog`를 별도 XML로 두고 `onClick` 링크로 모달을 열고 닫습니다. 빌더 자체의 메뉴바와 생성 앱의 메뉴 모듈은 서로 다른 기능이며, 생성 프로젝트는 아직 네이티브 다중 윈도우나 `Menu` 모듈을 제공하지 않습니다. [프로젝트 예제](../../extkbldr/ui/settings-project/settings-demo.xml) · [제약](../../extkbldr/README.md#현재-제약)
- **프레임버퍼 지원 범위를 구분해야 합니다.** Linux에서 `appdemo`는 `/dev/fb0`에 직접 출력할 수 있습니다. X11을 제외하고 빌드한 `ExHost`는 `Headless` 모드만 지원합니다. 생성된 앱이 추가 작업 없이 프레임버퍼 화면을 띄우는 것은 아닙니다. XML 빌더는 부모 기준 좌표와 앵커를 지원합니다. C++에서는 [가로·세로·격자·스택 레이아웃](../../libex2/exux/exlayout.h)을 사용할 수 있습니다. [libexux 빌드 안내](../../libex2/exux/README.md#빌드와-검증) · [X11을 제외한 ExHost 구현](../../libex2/exux/exhost_none.cpp) · [레이아웃 제약](../../extkbldr/README.md#현재-제약)

---
## 3. LVGL — 디스플레이 이식성과 XML 제작 흐름

**실행과 출력.** LVGL Open은 C 라이브러리이며 OS가 필수는 아닙니다. 베어메탈·RTOS에서 사용할 수 있고 Linux에는 `fbdev`, DRM/KMS 등 디스플레이 드라이버가 있습니다. 디스플레이에 그리기 버퍼와 flush 콜백을 연결하는 구조로, 부분 버퍼를 쓰거나 화면 크기 버퍼에 직접 그리는 등 대상에 맞춰 렌더 모드를 정합니다. extk의 손상 영역 처리는 어느 위젯을 다시 그릴지 결정하는 데 초점이 있으므로, 그것만으로 LVGL의 소형 버퍼 구성과 메모리 사용량이 같다고 볼 수 없습니다. [요구사항](https://lvgl.io/docs/open/introduction/requirements) · [디스플레이 설정](https://lvgl.io/docs/open/main-modules/display/setup) · [Linux fbdev](https://lvgl.io/docs/open/integration/embedded_linux/drivers/fbdev) · [Linux DRM](https://lvgl.io/docs/open/integration/embedded_linux/drivers/drm)

**제작과 배포.** LVGL Pro Editor는 XML 편집, 실시간 미리보기, XML 컴포넌트의 시각 배치를 지원합니다. Editor 또는 CLI가 내보낸 C 코드는 런타임 XML 파일 없이 빌드할 수 있으며, 앱이 디스플레이·입력 드라이버를 초기화합니다. 문서에서 런타임 XML 방식도 설명하지만 **현행 공개 코어의 기능은 아닙니다**. 공식 문서는 그 엔진이 공개되어 있지 않다고 명시합니다. 그러므로 extk의 공개 `ExDoc::load()`와 비교할 때는 **XML로 설계할 수 있는가**와 **기기에서 XML을 직접 교체해 실행할 수 있는가**를 분리해야 합니다. [Pro Editor](https://lvgl.io/docs/pro/editor/overview) · [C 내보내기](https://lvgl.io/docs/pro/integration/using-exported-c-code) · [런타임 XML](https://lvgl.io/docs/pro/integration/loading-xml-files) · [공개 코어 변경](https://github.com/lvgl/lvgl/pull/9565)

**라이선스.** LVGL Open 코어의 MIT와 LVGL Pro 도구의 사용 조건은 별개입니다. Pro를 도입할 경우 편집기·CLI와 제품 개발에 필요한 조건을 따로 확인해야 합니다. [LVGL Open 라이선스](https://lvgl.io/docs/open/introduction/license) · [LVGL Pro 약관](https://lvgl.io/pro/legal/eula)

---
## 4. MiniGUI — 임베디드 Linux의 윈도우·메시지 구조

**실행과 출력.** MiniGUI는 C API로 윈도우와 컨트롤을 생성하고 윈도우 프로시저에서 메시지를 처리합니다. `Processes` 모드는 여러 프로세스가 서버를 거쳐 윈도우 시스템을 공유하고, `Threads` 모드는 한 주소 공간에서 여러 실행 흐름을 다루며, `Standalone`은 단일 태스크에 맞춥니다. 그래픽 계층과 입력 계층을 나눠 대상에 따라 `fbcon`, DRM 등 백엔드를 선택합니다. 여러 독립 프로세스가 각자의 윈도우를 관리해야 한다면, extk의 한 윈도우 안 모달과는 다른 요구이며 MiniGUI의 구조가 직접적인 비교 대상입니다. [C 프로그래밍 가이드](https://github.com/VincentWei/minigui-docs/blob/master/programming-guide/MiniGUIProgGuidePart1Chapter01.md) · [런타임 모드](https://github.com/VincentWei/minigui-docs/blob/master/user-manual/MiniGUIUserManualFeatureList.md#minigui-runtime-modes) · [런타임 설정](https://github.com/VincentWei/minigui-docs/blob/master/user-manual/MiniGUIUserManualRuntimeConfiguration.md#section-system)

**제작과 배포.** Core의 기본 인터페이스는 C API이고, 공식 miniStudio는 별도의 Eclipse 기반 시각 편집·GUI 생성 도구입니다. 공개 제품 설명은 MiniGUI 3.0 및 mGNCS 기반을 명시하므로, 이를 현행 Core에 기본 탑재된 XML 편집·실행 기능으로 볼 수는 없습니다. extk와 비교할 때는 윈도우 시스템은 Core끼리, 시각 편집은 별도 도구끼리 보는 편이 정확합니다. [MiniGUI Core](https://github.com/VincentWei/MiniGUI#whats-minigui) · [FMSoft miniStudio](https://mg.fmsoft.cn/en/ministudio/)

**라이선스.** 현재 Core 저장소는 GPL-3.0-or-later 고지와 FMSoft 상용 라이선스 옵션을 명시합니다. 다른 버전이나 구성 요소에는 별도 조건이 있을 수 있으므로, 실제 배포에 사용하는 코드와 라이선스 고지를 기준으로 확인해야 합니다. [Core 저작권 고지](https://github.com/VincentWei/MiniGUI#authors-and-copying) · [FMSoft 라이선스 정책](https://minigui.fmsoft.cn/blog/minigui-licensing-policy)

---
## 5. Qt for MCUs — 선언형 설계에서 보드 배포까지

**실행과 출력.** 핵심인 Qt Quick Ultralite는 일반 Qt Quick 전체가 아니라 MCU에 맞춘 별도 렌더러와 QML 서브셋입니다. 화면은 QML로, 앱·하드웨어 로직은 C++로 작성할 수 있지만 일반 Qt의 `QObject`, Qt Core·Network API를 그대로 사용할 수는 없습니다. 대상은 보드마다 다르며 베어메탈·FreeRTOS·Zephyr뿐 아니라 문서에 명시된 일부 Linux MPU도 포함합니다. 예를 들어 i.MX 93 EVK가 Linux 대상으로 올라와 있습니다. [Qt와 Ultralite의 차이](https://doc.qt.io/QtForMCUs/qtul-qtquick-differences.html) · [지원 보드와 운영체제](https://doc.qt.io/QtForMCUs/qtul-supported-platforms.html)

**제작과 배포.** Qt Design Studio에서 MCU용 2D 화면을 편집하고, CMake 빌드가 `.qmlproject`에 지정된 QML·이미지·폰트를 처리합니다. `qmltocpp`는 화면 정의를 C++로 바꾸며, 실제 보드 확인은 대상 툴체인으로 빌드·실행하는 단계입니다. Qt Design Studio의 편집기 미리보기는 일반 Qt Quick을 사용하므로 보드 출력과 차이가 날 수 있습니다. extk의 빌더 테스트와 실제 생성 앱 실행을 별도로 표시해야 하는 이유도 같습니다. [MCU용 Design Studio 기능](https://doc.qt.io/qtdesignstudio/studio-features-on-mcu-projects.html) · [Ultralite 빌드 도구](https://doc.qt.io/QtForMCUs/qtul-build-process-overview.html) · [Qt Creator MCU 개발](https://doc.qt.io/qtcreator/creator-developing-mcu.html)

**라이선스.** Qt for MCUs는 상용 제품이며, 기간 제한 평가 라이선스로는 기기를 배포할 수 없습니다. 일반 Qt의 오픈소스 라이선스 옵션을 그대로 적용할 수 있다고 보아서는 안 됩니다. [Qt for MCUs 라이선스](https://doc.qt.io/QtForMCUs/qtul-licensing.html)

---
## 6. extk에 적용할 우선순위

1. **프로젝트 검증에서 빌드·실행까지 연결합니다.** 첫 구현은 Linux X11에서 **검증 → 생성 → 컴파일 → 실행**을 연결한 `build-run` 명령과 빌더의 **빌드 및 실행** 메뉴입니다. 빌더의 테스트 모드와 실제 앱 실행을 구분하며, 각 단계의 실패를 알리고 사용자 C++ 파일과 Makefile을 보존합니다. [extkbldr 빌드 및 실행](../../extkbldr/README.md#빌드-및-실행-linux-x11) · [Qt의 빌드 단계](https://doc.qt.io/QtForMCUs/qtul-build-process-overview.html)
2. **XML 런타임과 생성 앱이 같은 방식으로 동작하는지 검증합니다.** 설정 예제로 빌더의 테스트 모드와 생성 앱에서 모달 열기, 체크 상태 변경, 닫기를 확인했습니다. 생성 앱은 X11 윈도우를 줄였다 늘려도 체크 상태가 유지됐습니다. 이후 반복되는 헤더나 버튼 행을 재사용 컴포넌트로 만들 때는 두 경로의 ID·리소스·콜백 해석을 같은 테스트로 비교해야 합니다. [프로젝트 회귀 테스트](../../extkbldr/test/project_main.cpp) · [X11 크기 조절 회귀 테스트](../../extkbldr/test/x11_resize.cpp) · [LVGL의 XML 컴포넌트 편집](https://lvgl.io/docs/pro/editor/overview)
3. **출력 백엔드와 윈도우 모델은 실제 기기 요구에 따라 확장합니다.** 화면 하나를 직접 출력하는 장치라면 `ExHost`와 기존 프레임버퍼 경로의 연결을 우선 검토합니다. 별개 애플리케이션들이 동시에 윈도우를 관리해야 한다면 그때 프로세스 모델과 네이티브 다중 윈도우를 검토합니다. 새 백엔드를 비교할 때는 같은 보드·해상도·색 깊이·UI를 사용하고, 시작 시간과 메모리, 입력부터 화면 갱신까지의 지연을 측정합니다. [LVGL 디스플레이 구성](https://lvgl.io/docs/open/main-modules/display/setup) · [MiniGUI 런타임 모드](https://github.com/VincentWei/minigui-docs/blob/master/user-manual/MiniGUIUserManualFeatureList.md#minigui-runtime-modes)
