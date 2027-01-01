# ExTk 라이브러리 설계 변경안 (검토1안 - 부적합 판정)

[English](en/20_ExTk_Library_Design.md)

[개발 노트 목록](README.md) · [ExWidget API](../refdoc/ko/api/ExWidget.md) · [ExHost API](../refdoc/ko/api/ExHost.md) · [앞선 글 19편](19_ExCallback_Dispatch_Comparison.md) · [다음 글 21편](21_ExTk_Library_Layout.md) · [링크 방식별 측정 기록](library/libexcu2-appcore-linux-x64.csv) · [22편 · 통합 설계](22_Integrated_Design.md)

2026-12-28 · `b64aeb92` 기반 작업 트리 · Linux x86-64 호스트에서 GCC 13.3.0으로 시험했습니다.

**변경 취지** — 처음 ExTk를 만들 때의 목표는 임베디드 장치에서 통신을 처리하고 화면을 그릴 수 있는 작은 라이브러리였습니다. Qt만큼 큰 라이브러리를 만들 계획은 없었습니다. 공용 위젯과 XML 문서 처리, 화면 편집기와 코드 생성 기능까지 빠르게 추가하다 보니 처음 예상한 것보다 규모가 커졌습니다.

이번 개편의 목표는 앱 개발자가 필요한 헤더와 링크 대상을 쉽게 고르도록 하는 것입니다. 유지보수자는 기능별 소스를 쉽게 찾고, 배포 담당자는 장치에 필요한 코드와 외부 라이브러리를 확인할 수 있어야 합니다.

현재 [appcore](../../appcore/Makefile)는 `libec2`를, [appdemo](../../appdemo/Makefile)는 `libex2`를 링크합니다. [appdemo2](../../appdemo2/Makefile)는 공용 위젯을 사용하므로 `libexux`와 `libex2`를 함께 링크합니다. 같은 UX 앱이라도 위젯을 추가하면 링크할 라이브러리와 순서까지 확인해야 합니다.

**검토1안의 설계** — 프로젝트 이름은 **ExTk**로 표기합니다. 콘솔 앱은 `libexcu2`를, UX 앱은 툴킷과 빌더 런타임을 포함한 `libexux2`를 링크합니다. 검토 당시 이름 충돌을 피하려고 `ExTkWidget`, `ExTkEvent`, `ExImageView`를 제안했습니다. 기본 위젯과 이벤트 카운터, 이미지 데이터 타입은 당시 이름과 역할을 유지하는 안이었습니다.

이 글은 검토 당시의 설계와 시험 결과를 기록합니다. [15장](#15-최종-설계-요약)에 최종 판정을 남겼습니다. [4.1. Qt 디렉터리 구조와 비교](#41-qt-디렉터리-구조와-비교)와 [4.2. 코드 생성기를 호스트에서만 링크한 시험](#42-코드-생성기를-호스트에서만-링크한-시험)에서는 검토1안에서 더 단순화할 수 있는 부분을 검토합니다. 소스 링크는 같은 역할을 맡는 현재 파일을 가리킵니다. 13장의 통신 API는 작업 트리에 반영했습니다. 라이브러리 통합은 임시 복사본에서 시험했습니다. 현재는 공용 위젯과 빌더 런타임의 타입에 `Ex`, 파일과 독립 함수에 `ex`를 씁니다.

- [1. 프로젝트 명칭과 기본 명명 규칙](#1-프로젝트-명칭과-기본-명명-규칙)
- [2. 라이브러리 통합](#2-라이브러리-통합)
- [3. 공개 헤더와 배치 경로](#3-공개-헤더와-배치-경로)
- [4. 최종 디렉터리 구조](#4-최종-디렉터리-구조)
- [5. Makefile 구성 변경](#5-makefile-구성-변경)
- [6. 산출물 이름과 경로](#6-산출물-이름과-경로)
- [7. 파일명 및 클래스명 변경](#7-파일명-및-클래스명-변경)
- [8. 툴킷 기반 기능의 extk 그룹화](#8-툴킷-기반-기능의-extk-그룹화)
- [9. ExHost 계열 클래스와 타입 변경](#9-exhost-계열-클래스와-타입-변경)
- [10. 기존 클래스명 충돌 해결](#10-기존-클래스명-충돌-해결)
- [11. 앱별 라이브러리 구성](#11-앱별-라이브러리-구성)
- [12. 기존 호환성 정책](#12-기존-호환성-정책)
- [13. ExIoHandle 만료 이벤트 변경](#13-exiohandle-만료-이벤트-변경)
- [14. 설계 변경 시 함께 정비할 대상](#14-설계-변경-시-함께-정비할-대상)
- [15. 최종 설계 요약](#15-최종-설계-요약)

---
## 1. 프로젝트 명칭과 기본 명명 규칙

| 구분 | 명칭 및 규칙 |
| --- | --- |
| 프로젝트 이름 | **ExTk** |
| 라이브러리 소스 경로 | `extk-1.2/libex2/` |
| Core Unit (CU) | `libexcu2` |
| User Experience (UX) | `libexux2` |
| Toolkit (TK) | `libexux2`에 통합합니다. |
| 일반 클래스와 타입 | `Et` → `Ex` |
| 독립 함수, 소스와 헤더 | `et` → `ex` |
| 그래픽 그룹 | `Exgl` / `exgl` |
| 툴킷 기반 그룹 | `ExTk` / `extk` |
| 기존 API와 ABI | 호환성을 유지하지 않습니다. |

검토1안은 `extk-1.2/libex2/` 아래의 소스와 빌드 규칙을 `excu`와 `exux`로 나누고 공개 헤더와 라이브러리에 버전 번호 `2`를 붙이는 안이었습니다.

---
## 2. 라이브러리 통합

검토1안에서는 `libec2`를 `libexcu2`로 바꾸고, `libex2`의 GUI 기능과 `libexux`의 공용 위젯 및 빌더 런타임을 `libexux2`에 통합하려고 했습니다. `libex2`는 소스 디렉터리와 전체 빌드 대상의 이름으로만 남기는 안이었습니다. 현재는 [세 라이브러리를 분리한 구성](21_ExTk_Library_Layout.md#23-현재-라이브러리의-의존-관계)을 사용합니다.

### 2.1. 소스 공유와 링크 방식

| 구분 | libexcu2 | libexux2 |
| --- | --- | --- |
| 용도 | 콘솔, 통신, 제어 | 화면, 그래픽, 위젯 |
| 제공 형식 | AR (`.a`) | AR (`.a`), SO (`.so`) |
| 앱 기본 링크 | AR | AR |
| 컴파일할 소스 | `excu/` | `excu/` + `exux/` |
| `EX_CORE_ONLY` | 정의합니다. | 정의하지 않습니다. |
| `-fPIC` | 기본 빌드에서 생략합니다. | SO 빌드에 적용합니다. |
| 렌더러 | 없음 | Cairo / EXGL |

[ExWatch](../../libex2/excu/exwatch.h)는 `EX_CORE_ONLY`에 따라 GUI 이벤트 루프와 모달 처리 API의 선언이 달라집니다. GUI 빌드에만 모달 상태를 두고 [GUI 루프](../../libex2/extk/exmodal.cpp)를 컴파일합니다. 따라서 UX 빌드에서도 공통 소스를 UX 설정으로 다시 컴파일합니다. `libexcu2.a`를 UX 라이브러리에 넣으면 이 구분을 잃습니다.

CU는 AR만 제공합니다. 코어 코드를 실행 파일 하나에 담아 배포할 수 있고, 정적 라이브러리의 호출도 [할당 계측](../../appdemo/tests/watch_alloc.h)에 포함할 수 있습니다. UX는 여러 앱이 함께 쓸 수 있는 SO도 제공합니다. Cairo 공유 라이브러리에 툴킷을 통합하면 기존 `libex2`만 사용하던 앱도 배포할 때 ICU 의존성을 확인해야 합니다.

### 2.2. 정적 링크와 공유 링크의 측정 결과

Linux x86-64에서 `appcore`의 같은 오브젝트를 검토 당시 코어의 AR과 시험용 SO에 각각 링크했습니다. GCC 13.3.0의 `-O2`를 사용하고 LTO와 할당 계측을 껐습니다. SO에만 `-fPIC`를 추가했습니다. 실행 범위를 논리 CPU 2번부터 4번까지로 제한하고 [비교 도구](../../appcore/tests/compare.py)의 다섯 항목을 사용했습니다. 시간 측정용 복사본에서는 할당·해제 계측값 검사를 제외했습니다. 항목마다 한 쌍을 예열한 후 순서를 번갈아 바꾸며 11쌍을 측정했습니다.

| 항목 | AR 처리량 중앙값(건/초) | SO 처리량 중앙값(건/초) |
| --- | ---: | ---: |
| 워치 간 개별 게시 | 494,225 | 475,941 |
| 워치 간 일괄 게시 | 963,503 | 958,543 |
| 같은 워치 일괄 게시 | 25,374,142 | 22,434,905 |
| TCP 자체 시험 | 45,083 | 45,584 |
| UDP 자체 시험 | 81,627 | 79,582 |

[측정 기록](library/libexcu2-appcore-linux-x64.csv)에서 같은 워치 일괄 게시의 AR 처리량이 11쌍 모두 높았고 중앙값은 SO보다 13.1% 높았습니다. TCP에서는 SO의 중앙값이 조금 더 높았습니다. 이 결과만으로 모든 통신이나 i.MX8에서도 AR이 더 빠르다고 판단할 수는 없습니다.

---
## 3. 공개 헤더와 배치 경로

| 용도 | 현재 공개 헤더 | 검토1안의 헤더 경로 | 검토1안의 인클루드 지시문 | 검토1안의 라이브러리 |
| --- | --- | --- | --- | --- |
| Core Unit(CU) · 콘솔과 통신 | [excu2.h](../../libex2/excu/excu2.h) | `extk-1.2/libex2/excu/excu2.h` | `#include <excu2.h>` | `libexcu2` |
| User Experience(UX) · 화면과 공용 위젯 | [extk2.h](../../libex2/extk/extk2.h), [exux2.h](../../libex2/exux/exux2.h) | `extk-1.2/libex2/exux/exux2.h` | `#include <exux2.h>` | `libexux2` |
| Toolkit(TK) · XML 문서, 프로젝트, 코드 생성과 호스트 | [exbuilder.h](../../libex2/exux/exbuilder.h) | `extk-1.2/libex2/exux/extk2.h` | `#include <extk2.h>` | `libexux2` |

검토1안에서는 콘솔 앱이 `<excu2.h>`를, 일반 UX 앱이 `<exux2.h>`를 사용하고 빌더용 `extk2.h`가 `exux2.h`를 포함하도록 제안했습니다. 현재 `extk2.h`는 기본 툴킷 헤더입니다. 공용 위젯용 `exux2.h`가 `extk2.h`를 포함하며, 빌더용 `exbuilder.h`가 `exux2.h`를 포함합니다.

검토1안은 콘솔용 `excu/`와 GUI용 `exux/` 두 디렉터리를 사용했습니다. 현재 [공통 빌드 설정](../../mkcore/config.mk#L6-L9)은 `EXCU_INCS`에 `excu/`를 두고, `EXTK_INCS`에 `exgl/`과 `extk/`를 추가하며, `EXUX_INCS`에 `exux/`까지 추가합니다.

다음은 검토1안의 Linux 시험에서 `extk-1.2/appcore/`와 `extk-1.2/appdemo/`에 각각 적용한 헤더 검색 경로입니다.

```makefile
# CU
INCS += -I../libex2/excu

# UX / TK
INCS += -I../libex2/excu -I../libex2/exux
```

---
## 4. 최종 디렉터리 구조

| 경로 | 구성 |
| --- | --- |
| `extk-1.2/libex2/excu/` | 콜백, 연결, 메모리, 스레드, 워치, 타이머, 스트림, 직렬 포트와 소켓을 둡니다. |
| `extk-1.2/libex2/exux/` | 윈도우, 위젯, 포커스, 렌더링과 기존 `libexux`의 공용 위젯 및 빌더 런타임을 둡니다. |
| `extk-1.2/libex2/tests/excu/`, `extk-1.2/libex2/tests/exux/` | 라이브러리 시험을 구성별로 나눕니다. |
| `extk-1.2/extkbldr/src/` | 편집기 전용 코드를 유지합니다. |

다음은 검토1안에서 제안한 주요 파일입니다. `.*`는 같은 이름의 소스와 헤더를 묶어 표시합니다. 검토 당시 별도 파일에 있던 이벤트 카운터와 잠금 코드는 현재 배치에 맞춰 `exthread.*`에 포함했습니다.

```text
extk-1.2/
├── Makefile
├── mkcore/
├── libex2/
│   ├── Makefile
│   ├── excu.mk
│   ├── exux.mk
│   ├── exgl.mk
│   ├── profile.mk
│   ├── excu/
│   │   ├── excu2.h
│   │   ├── excallback.*
│   │   ├── exconfig.h
│   │   ├── exdebug.*
│   │   ├── exiconv.*
│   │   ├── exlink.*
│   │   ├── exmemory.*
│   │   ├── exmodule.*
│   │   ├── exobject.*
│   │   ├── exoverlap.*
│   │   ├── explat.*
│   │   ├── explat_posix.cpp
│   │   ├── explat_w32.cpp
│   │   ├── exserial.*
│   │   ├── exsocket.*
│   │   ├── exstream.*
│   │   ├── exthread.*
│   │   ├── extimer.*
│   │   ├── extools.*
│   │   ├── exwatch.*
│   │   └── exwatch_w32.cpp
│   ├── exux/
│   │   ├── exux2.h
│   │   ├── extk2.h
│   │   ├── exapp.*
│   │   ├── exwidget.*
│   │   ├── exwindow.*
│   │   ├── exfocus.*
│   │   ├── exscreen.*
│   │   ├── excanvas.*
│   │   ├── eximage.*
│   │   ├── exrender.*
│   │   ├── excairo.*
│   │   ├── exglctx.*
│   │   ├── exgl.*
│   │   ├── exglbitmap.*
│   │   ├── exglfont.*
│   │   ├── exgltypes.h
│   │   ├── exglpack.*
│   │   ├── exglpresent.*
│   │   ├── exregion.*
│   │   ├── exbutton.*
│   │   ├── exbuttongroup.*
│   │   ├── exlayout.*
│   │   ├── exlistview.*
│   │   ├── exdialog.*
│   │   ├── exsurface.*
│   │   ├── extextfield.*
│   │   ├── extextinput.*
│   │   ├── extextlayout.*
│   │   ├── exhangulinput.*
│   │   ├── extkcore.*
│   │   ├── extkwidget.*
│   │   ├── extkwidget_p.h
│   │   ├── extkhost.*
│   │   ├── extkhost_p.h
│   │   ├── extkhost_x11.cpp
│   │   ├── extkhost_w32.cpp
│   │   ├── extkhost_none.cpp
│   │   ├── exxml.*
│   │   ├── exdoc.*
│   │   ├── exproject.*
│   │   ├── exprojectview.*
│   │   └── excodegen.*
│   └── tests/
│       ├── excu/
│       └── exux/
├── appcore/
├── appdemo/
├── appdemo2/
├── apptetris/
├── appkodi/
├── appcai/
└── extkbldr/
```

### 4.1. Qt 디렉터리 구조와 비교

Qt 6.8.0의 [qtbase/src](https://github.com/qt/qtbase/blob/v6.8.0/src/CMakeLists.txt)와 [qttools/src](https://github.com/qt/qttools/blob/v6.8.0/src/CMakeLists.txt)에서 소스 디렉터리가 어떤 라이브러리와 도구로 빌드되는지 비교했습니다. Qt는 한 라이브러리 안에서도 기능에 따라 소스를 나눕니다. ExTk도 앱이 링크할 라이브러리 수와 개발자가 소스를 찾는 디렉터리 수를 따로 정할 수 있습니다.

| 비교 항목 | Qt 6.8.0 | ExTk 검토 의견 |
| --- | --- | --- |
| 코어와 화면 | `qtbase/src/` 아래 `corelib/`, `gui/`, `widgets/`에서 각각 Core, Gui, Widgets를 빌드합니다. | `excu/`와 `exux/`의 경계를 유지합니다. 콘솔 빌드에 화면 의존성이 들어가지 않고 UX 앱은 라이브러리 하나만 선택하면 됩니다. |
| 위젯 소스 | [Widgets](https://github.com/qt/qtbase/blob/v6.8.0/src/widgets/CMakeLists.txt)는 `kernel/`의 레이아웃, `widgets/`의 버튼, `itemviews/`의 리스트뷰를 같은 모듈에 넣습니다. | 공개 헤더는 `exux/`에 두고, 내부 소스는 그리기(`render/`), 공용 위젯(`widgets/`), XML 문서와 프로젝트(`xml/`)처럼 함께 수정하는 기능별로 한 단계만 나누는 방안을 검토합니다. |
| 개발 도구와 실행 코드 | `qtbase/src/tools/`의 [uic](https://github.com/qt/qtbase/blob/v6.8.0/src/tools/uic/CMakeLists.txt)는 코드를 생성합니다. `qttools/src/`는 편집기 `designer/`와 실행 중 UI를 읽는 [UiTools](https://github.com/qt/qttools/blob/v6.8.0/src/uitools/CMakeLists.txt)를 구분합니다. | 장치에서 XML을 읽고 화면을 전환하는 [ExDoc](../../libex2/exux/exdoc.h)와 [ExProjectView](../../libex2/exux/exprojectview.h)는 UX에 유지합니다. C++ 소스를 만드는 [excodegen.cpp](../../libex2/exux/excodegen.cpp)를 장치에도 배포할 필요가 있는지는 별도로 판단합니다. |

검토 당시 `extk-1.2/` 아래에 따로 있던 `libex2`와 `libexux` 소스 디렉터리의 최상위 `.cpp`와 `.h` 파일은 각각 87개와 55개였습니다. 하위 디렉터리와 시험 코드는 제외했습니다. 당시 CU 파일 36개를 빼면 UX 쪽에 106개가 남았습니다. 이벤트 카운터와 잠금 코드를 `exthread.*`로 통합한 뒤 현재 [SDK 파일 목록](../../libex2/core_sdk.py)에 남은 CU 소스와 헤더는 34개입니다. 당시 기본 위젯과 공용 위젯의 헤더를 합쳐도 약 100개가 한 디렉터리에 모입니다. 공개 라이브러리 두 개로 통합하는 안은 적절합니다. 내부 소스는 한 기능을 고칠 때 함께 살펴보는 파일끼리 묶어 두는 편이 좋습니다.

### 4.2. 코드 생성기를 호스트에서만 링크한 시험

Linux x86-64 호스트에서 GCC 13.3.0으로 X11·Cairo 릴리스 구성(`-O2`, `-fPIC`)을 빌드했습니다. 이름 변경 전의 같은 오브젝트로 공유 라이브러리를 구성하고 `strip --strip-unneeded`를 적용한 뒤 파일 크기를 비교했습니다. 아래 값은 ExTk 공유 라이브러리만 합산한 값입니다. 앱, 시스템 라이브러리와 실행 중 메모리 사용량은 포함하지 않습니다.

| 구성 | 장치에 배포할 ExTk 공유 라이브러리 크기 |
| --- | ---: |
| 기존 `libex2`만 사용하는 앱 | 431,808바이트 |
| 기존 `libex2`와 `libexux`를 함께 사용하는 앱 | 1,202,384바이트 |
| 두 라이브러리의 오브젝트를 모두 통합한 SO | 1,161,792바이트 |
| 통합 SO에서 `etcodegen.o`를 빼고 `extkbldr`에만 링크한 경우 | 1,100,096바이트 |

두 라이브러리를 모두 쓰던 앱은 통합으로 40,592바이트를 줄일 수 있었습니다. 반면 `libex2`만 쓰던 앱에 같은 통합 SO를 배포하면 729,984바이트가 늘어납니다. 링크할 파일 수만으로 장치에 필요한 용량을 판단하기 어려운 이유입니다.

`etcodegen.o`를 호스트에만 링크하면 통합 SO에서 61,696바이트가 더 줄었습니다. 이 구성의 `extkbldr`로 [demo.xml](../../extkbldr/ui/demo.xml)과 [settings-demo.xml](../../extkbldr/ui/settings-project/settings-demo.xml)에서 코드를 생성했습니다. 생성한 코드와 생성기 오브젝트를 뺀 SO를 함께 링크했습니다. [화면 시험](../../extkbldr/test/gen_main.cpp)과 [프로젝트 시험](../../extkbldr/test/project_main.cpp)은 모두 헤드리스 환경에서 통과했습니다. ICU 의존성은 그대로였습니다.

검토1안에서는 장치에서 C++ 코드를 생성하지 않을 때 `extkbldr`에만 생성기를 링크하는 방안을 검토했습니다. 현재 [excodegen.cpp](../../libex2/exux/excodegen.cpp)는 `libexux`에 포함되며 빌더 API는 [exbuilder.h](../../libex2/exux/exbuilder.h)에서 제공합니다. 이 시험은 생성기 오브젝트 한 개를 분리한 결과이며 실제 보드의 배포 용량은 앱별로 다시 확인해야 합니다.

---
## 5. Makefile 구성 변경

검토1안에서는 [라이브러리 Makefile](../../libex2/Makefile)이 두 구성을 선택하고 [core.mk](../../libex2/core.mk)는 `excu.mk`로 바꾸도록 제안했습니다. [target-ar](../../libex2/target-ar/Makefile), [target-so](../../libex2/target-so/Makefile), [libexux](../../libex2/exux/Makefile)의 빌드 규칙을 `exux.mk`에 통합하고 세 빌드 디렉터리를 제거하는 안이었습니다. [exgl.mk](../../libex2/exgl.mk)와 [profile.mk](../../libex2/profile.mk)는 유지하는 조건이었습니다. 현재는 `target-ar/`와 `target-so/`를 유지하고 `libexux`의 빌드 규칙과 시험 코드를 `extk-1.2/libex2/exux/`에 둡니다.

아래 표는 검토1안에서 Linux 호스트의 `extk-1.2/`에 제안했던 GNU Make 대상입니다. 앱의 기본 링크 방식은 정적 링크였습니다. 현재 빌드 방법은 [appdemo 빌드 안내](../../appdemo/EXGL.md)에서 확인하면 됩니다.

| 명령 | 빌드 범위 |
| --- | --- |
| `make libex2` | CU와 UX를 함께 빌드합니다. |
| `make libexcu2` | CU 정적 라이브러리만 빌드합니다. |
| `make libexux2` | UX 정적·공유 라이브러리를 빌드합니다. |
| `make libexux2-ar`, `make libexux2-so` | UX 정적 또는 공유 라이브러리만 선택합니다. |

검토1안에서는 fb0(`CONF_X11=n`)와 X11(`CONF_X11=y`)에서 각각 Cairo와 EXGL 중 하나 또는 둘 다 빌드하도록 제안했습니다. 당시 EXGL 구성은 버튼, 버튼 그룹, 레이아웃과 리스트뷰를 지원했고 XML과 빌더 런타임은 Cairo 구성에서 사용했습니다.

---
## 6. 산출물 이름과 경로

[공통 빌드 설정](../../mkcore/config.mk)의 `CONF_SDK`, `RELEASE_BUILD`, `OUTDIR`를 유지합니다. 기본 출력 경로는 디버그에서 `extk-1.2/out/dbg/`, 릴리스에서 `extk-1.2/out/rel/`입니다. 검토1안의 Linux x86-64 산출물은 `libexcu2_linux_x64.a`, `libexux2_fb0_x64.a`, `libexux2_x11_x64.so`, `libexux2_x11_x64_exgl.so`처럼 구분했습니다. 앱은 정적 링크에 `_a.bin`, 공유 링크에 `.bin`을 사용합니다.

검토1안은 CU와 UX, 화면 구성, 렌더러, 링크 방식에 따라 오브젝트를 분리했습니다. 아래는 당시 Linux x86-64 디버그 빌드의 X11 구성입니다. 현재 산출물과 앱별 접미사는 [21편 6장](21_ExTk_Library_Layout.md#6-산출물-이름과-경로)에서 확인하면 됩니다.

```text
extk-1.2/out/dbg/
├── libex2/
│   ├── excu_linux_x64/
│   ├── exux_x11_x64_ar/
│   ├── exux_x11_x64_so/
│   ├── exux_x11_x64_exgl_ar/
│   └── exux_x11_x64_exgl_so/
├── libexcu2_linux_x64.a
├── libexux2_fb0_x64.a
├── libexux2_fb0_x64.so
├── libexux2_fb0_x64_exgl.a
├── libexux2_fb0_x64_exgl.so
├── libexux2_x11_x64.a
├── libexux2_x11_x64.so
├── libexux2_x11_x64_exgl.a
└── libexux2_x11_x64_exgl.so
```

---
## 7. 파일명 및 클래스명 변경

검토1안은 파일과 독립 함수에 `ex`, 클래스와 타입에 `Ex`를 쓰고 그래픽 모듈에는 `exgl`과 `Exgl`, 툴킷 기반 모듈에는 `extk`와 `ExTk`를 쓰도록 제안했습니다.

아래 표는 실제로 변경한 이름을 정리합니다. `.*`는 소스와 헤더를 함께 가리킵니다. 8~10장에서는 검토1안과 현재 이름이 다른 항목을 비교합니다.

### 7.1. 일반 위젯

| 변경 전 파일 | 현재 파일 | 변경 전 타입 | 현재 타입 |
| --- | --- | --- | --- |
| `etbutton.*` | `exbutton.*` | `EtButton` | `ExButton` |
| `etbuttongroup.*` | `exbuttongroup.*` | `EtButtonGroup` | `ExButtonGroup` |
| `etlayout.*` | `exlayout.*` | `EtLayout` | `ExLayout` |
| `etlistview.*` | `exlistview.*` | `EtListView` | `ExListView` |
| `etdialog.*` | `exdialog.*` | `EtDialog` | `ExDialog` |
| `etsurface.*` | `exsurface.*` | `EtSurface` | `ExSurface` |
| `ettextfield.*` | `extextfield.*` | `EtTextField` | `ExTextField` |
| `ettextinput.*` | `extextinput.*` | `EtTextInput` | `ExTextInput` |
| `ettextlayout.*` | `extextlayout.*` | `EtTextLayout` | `ExTextLayout` |
| `ethangulinput.*` | `exhangulinput.*` | `EtHangulInput` | `ExHangulInput` |

내부 헤더 `etlabel_p.h`와 `etlist_p.h`는 각각 `exlabel_p.h`와 `exlist_p.h`로 바꿨습니다.

### 7.2. XML 및 빌더 런타임

| 변경 전 파일 | 현재 파일 | 변경 전 타입 | 현재 타입 |
| --- | --- | --- | --- |
| `etxml.*` | `exxml.*` | `EtXml` | `ExXml` |
| `etxmlsurface.*` | `exxmlsurface.*` | `EtXmlSurface` | `ExXmlSurface` |
| `etxmldialog.*` | `exxmldialog.*` | `EtXmlDialog` | `ExXmlDialog` |
| `etxmllistview.*` | `exxmllistview.*` | `EtXmlListView` | `ExXmlListView` |
| `etdoc.*` | `exdoc.*` | `EtDoc` | `ExDoc` |
| `etproject.*` | `exproject.*` | `EtProject` | `ExProject` |
| `etprojectview.*` | `exprojectview.*` | `EtProjectView` | `ExProjectView` |
| `etcodegen.*` | `excodegen.*` | `EtCodegen` | `ExCodegen` |

C++에서 직접 만드는 버튼은 `ExButton`, XML `<Button>`에서 생성하는 위젯은 `ExXmlButton`입니다. `ExHostButton`은 호스트의 마우스 버튼과 휠 입력을 전달합니다.

### 7.3. 기타 타입과 독립 함수

| 변경 전 이름 | 현재 이름 |
| --- | --- |
| `EtKey` | `ExKey` |
| `EtKeyCode` | `ExKeyCode` |
| `EtClass` | `ExClass` |
| `EtType` | `ExType` |
| `EtValue` | `ExValue` |
| `EtProp` | `ExProp` |
| `EtTheme` | `ExTheme` |
| `EtRes` | `ExRes` |
| `EtRegistry` | `ExRegistry` |
| `EtXmlButton` | `ExXmlButton` |
| `etFileExists()` | `exFileExists()` |
| `etJoinPath()` | `ExPath::join()` |
| `etAppInit()` | `ExHost::init()` |

콘솔과 GUI 앱은 [explat.h](../../libex2/excu/explat.h)에 선언한 경로와 파일 함수를 공유합니다. `excu/`의 `explat.cpp`가 공통 동작을 구현하며 운영체제에 따라 `explat_posix.cpp` 또는 `explat_w32.cpp`를 함께 빌드합니다. [ExHost::init()](../../libex2/exux/exhost.h)은 운영체제별 인자로 앱을 초기화하고 [exWriteTextFile()](../../libex2/exux/exproject.h)은 파일 하나를 저장합니다.

---
## 8. 툴킷 기반 기능의 extk 그룹화

검토1안은 툴킷 기반 기능을 `extk`로 묶는 방안이었습니다. 현재는 이 모듈도 `ex`로 시작하며, 인클루드 가드는 `__exhost_h__`처럼 파일명에 맞춥니다. 기존 `exwidget.*`는 그대로 둡니다.

| 변경 전 파일 | 검토1안의 파일 | 현재 파일 | 역할 |
| --- | --- | --- | --- |
| `etcore.*` | `extkcore.*` | `excore.*` | 타입, 속성, 클래스 등록, 리소스와 테마 |
| `etwidget.*` | `extkwidget.*` | `exbasic.*` | 툴킷 위젯 기반 클래스와 표준 위젯 |
| `etwidget_p.h` | `extkwidget_p.h` | `exbasic_p.h` | 위젯 내부 구현 |
| `ethost.*` | `extkhost.*` | `exhost.*` | 실행 환경, 윈도우와 이벤트 루프 |
| `ethost_p.h` | `extkhost_p.h` | `exhost_p.h` | 호스트 내부 구현 |
| `ethost_x11.cpp` | `extkhost_x11.cpp` | `exhost_x11.cpp` | X11 |
| `ethost_w32.cpp` | `extkhost_w32.cpp` | `exhost_w32.cpp` | Win32 |
| `ethost_none.cpp` | `extkhost_none.cpp` | `exhost_none.cpp` | 헤드리스 |

---
## 9. ExHost 계열 클래스와 타입 변경

[ExHost](../../libex2/exux/exhost.h)는 앱 초기화, 윈도우와 캔버스, GUI 이벤트 루프를 관리합니다. XML 문서의 루트 위젯은 [ExScreen](../../libex2/exux/exbasic.h)입니다. 검토1안은 `EtHost`를 `ExTkHost`로 바꾸고 `EtHostXXX`를 `ExTkXXX`로 줄였습니다. 현재는 `Host`를 유지합니다.

| 변경 전 이름 | 검토1안 | 현재 이름 | 용도 |
| --- | --- | --- | --- |
| `EtHost`, `EtHost::Platform` | `ExTkHost`, `ExTkHost::Platform` | `ExHost`, `ExHost::Platform` | 호스트와 플랫폼별 상태 |
| `EtHostWindow` | `ExTkWindow` | `ExHostWindow` | 호스트 내부의 `ExWindow` 파생 클래스 |
| `EtHostKey`, `EtHostButton` | `ExTkKey`, `ExTkButton` | `ExHostKey`, `ExHostButton` | `onKey`, `onButton` |
| `EtHostPoint`, `EtHostClose` | `ExTkPoint`, `ExTkClose` | `ExHostPoint`, `ExHostClose` | `onPointerDown`, `onCloseRequest` |
| `EtHostFrame`, `EtHostSize` | `ExTkFrame`, `ExTkSize` | `ExHostFrame`, `ExHostSize` | `onFrame`, `onResize` |

`EtKey`는 `ExKey`로 바꿨습니다. 검토1안의 `ExTkKey`에 해당하는 `ExHostKey`는 `ExKey`의 읽기 전용 참조와 키 처리 여부를 나타내는 `consumed`를 함께 전달합니다.

| 일반 타입 | 검토1안의 호스트 타입 | 역할 구분 |
| --- | --- | --- |
| `ExButton` | `ExTkButton` | 버튼 위젯과 마우스 버튼·휠 입력 |
| `ExKey` | `ExTkKey` | 키 데이터와 처리 여부를 포함하는 입력 인자 |
| `ExPoint` | `ExTkPoint` | 좌표와 포인터 누름 위치 |
| `ExSize` | `ExTkSize` | 크기와 크기 변경 알림 |
| `ExWindow` | `ExTkWindow` | 기본 윈도우 클래스와 호스트 전용 파생 클래스 |

---
## 10. 기존 클래스명 충돌 해결

검토 당시 툴킷은 `Et` 뒤에 각각 `Widget`, `Event`, `Image`를 붙여 세 타입의 이름을 지었습니다. 접두사만 `Ex`로 바꾸면 기본 위젯, 이벤트 카운터, 이미지 데이터 타입과 이름이 겹쳤습니다. 당시 `ExEvent`는 이벤트 카운터의 이름이었습니다. 현재는 스레드 간 알림을 누적하는 카운터에 `ExEvCnt`, 위젯 이벤트 열거형에 `ExEvent`를 씁니다.

| 현재 툴킷 타입 | 현재 기본 타입 | 검토1안의 툴킷 이름 | 역할 구분 |
| --- | --- | --- | --- |
| [ExBasic](../../libex2/exux/exbasic.h) | [ExWidget](../../libex2/extk/exwidget.h) | **`ExTkWidget`** | `ExWidget`을 상속해 속성 조회, ID 검색과 이름이 있는 이벤트를 지원합니다. |
| [ExEvent](../../libex2/exux/excore.h#L59-L65) | [ExEvCnt](../../libex2/excu/exthread.h#L21-L51) | **`ExTkEvent`** | `Click`, `Change`, `Press`, `Release`를 구분하는 열거형입니다. `ExEvCnt`는 스레드 간 알림 횟수를 누적합니다. |
| [ExLabel](../../libex2/exux/exbasic.h#L212-L242) | [ExImage](../../libex2/extk/eximage.h) | **`ExImageView`** | `ExImage`는 이미지 데이터를 관리합니다. `ExLabel`은 이미지와 문구를 그리며 `ExButton`은 이 두 기능을 상속합니다. |

검토1안에서는 XML 태그 `<Image>`를 유지하고 생성 코드에 `ExImageView`와 `ExTkEvent::Click`을 쓰도록 제안했습니다. 현재 위젯 등록표는 `<Image>`에 [ExLabel::createImage()](../../libex2/exux/exbasic.cpp#L566-L578)를, `<Label>`에 [ExLabel::create()](../../libex2/exux/exbasic.cpp#L628-L634)를 연결합니다. XML 속성 `onClick`은 그대로 사용하고 [코드 생성기](../../libex2/exux/excodegen.cpp#L121-L124)는 [exEventCpp()](../../libex2/exux/excore.cpp#L36-L47)가 반환한 `ExEvent::Click`을 출력합니다.

검토1안의 상속 관계는 `ExWidget` → `ExTkWidget` → `ExImageView`였습니다. [현재 구현](../../libex2/exux/exbasic.h)에서 C++ 버튼의 상속 관계는 `ExWidget` → `ExBasic` → `ExLabel` → [ExButton](../../libex2/exux/exbutton.h)입니다. XML `<Button>`이 만드는 `ExXmlButton`은 `ExBasic`을 직접 상속합니다.

---
## 11. 앱별 라이브러리 구성

| 앱 | 현재 링크 | 검토1안의 링크 |
| --- | --- | --- |
| [appcore](../../appcore/Makefile) | `libec2` | `libexcu2` |
| [appdemo](../../appdemo/Makefile) | `libex2` | `libexux2` |
| [appdemo2](../../appdemo2/Makefile) | `libexux` + `libex2` | `libexux2` |
| [apptetris](../../apptetris/Makefile) | `libexux` + `libex2` | `libexux2` |
| [appkodi](../../appkodi/Makefile) | `libexux` + `libex2` | `libexux2` |
| [appcai](../../appcai/Makefile) | `libexux` + `libex2` | `libexux2` |
| [extkbldr](../../extkbldr/Makefile) | `libexux` + `libex2` | `libexux2` |

---
## 12. 기존 호환성 정책

기존 API와 ABI의 호환성은 유지하지 않습니다. 이전 이름의 타입 별칭, 전달용 헤더, 래퍼 함수, 라이브러리 심벌릭 링크와 호환 빌드 대상은 두지 않습니다. 앱과 라이브러리를 같은 헤더와 설정으로 다시 빌드합니다. [화면 코드 생성기](../../libex2/exux/excodegen.cpp)와 [프로젝트 생성기](../../extkbldr/src/projectgen.cpp)의 헤더 탐색, 출력할 타입명과 링크 규칙도 함께 바꿉니다. 빌더가 덮어쓰지 않는 사용자 작성 코드에는 새 이름을 직접 반영합니다.

---
## 13. ExIoHandle 만료 이벤트 변경

이 변경은 [ExIoHandle](../refdoc/ko/api/ExIoHandle.md#setexpiretime)과 [스트림 시험](../../appdemo/tests/stream_fixed.cpp)에 반영했습니다. 이벤트 값 `0x80U`와 타이머 동작은 유지합니다.

| 이전 이름 | 변경한 이름 |
| --- | --- |
| `ReceiveTimeout` | `Expired` |
| `setReceiveTimeout()` | `setExpireTime()` |
| `getReceiveTimeout()` | `getExpireTime()` |
| `markValidReceive()` | `refresh()` |

| 구분 | 입출력 감시 | 유효 기간 감시 |
| --- | --- | --- |
| 설정 | `setWaitTimeout()` | `setExpireTime()` |
| 조회 | `getWaitTimeout()` | `getExpireTime()` |
| 갱신 | `touch()` | `refresh()` |
| 이벤트 | `Timeout` | `Expired` |

실제로 데이터를 주고받거나 연결을 맺으면 내부에서 `touch()`를 호출합니다. 앱은 수신 데이터를 검증한 뒤 `refresh()`를 호출해 유효 기간만 다시 셉니다. 송수신이 계속돼도 갱신하지 않으면 `Expired`가 같은 간격으로 반복됩니다. 두 설정은 핸들을 다시 열어도 유지하며 각각 0을 지정하면 그 감시만 끕니다.

[ExIoHandle::dispatchWait()](../../libex2/excu/exstream.cpp)는 두 기한을 타이머 하나로 감시합니다. 두 기한이 같고 이미 지났으면 `Expired`를 먼저 전달합니다. 한 번에 이벤트 하나만 처리하며, 수신자가 핸들을 닫거나 객체를 파기할 수 있으므로 콜백을 호출하기 전에 다음 기한을 예약합니다.

---
## 14. 설계 변경 시 함께 정비할 대상

### 14.1. 구성과 문서 정비

| 구분 | 확인할 항목 |
| --- | --- |
| 빌드 규칙 | GNU Make, `mkcore/`, Linux fb0·X11과 i.MX8 교차 빌드 |
| Windows | Visual Studio 2022·2026 프로젝트와 MSYS2 MINGW64 빌드 |
| 개발 환경 | VS Code 빌드와 디버깅 설정 |
| 배포와 SDK | [배포 스크립트](../../mkcore/deploy.sh)와 [SDK 생성기](../../libex2/core_sdk.py)의 입력 경로와 산출물 이름 |
| 앱과 빌더 | 코드 생성, 생성 프로젝트의 Makefile, 앱과 라이브러리 회귀 시험 |
| 문서 | 한영 README, 설계 문서, API 레퍼런스와 색인, 개발 노트, 소개 게시글, 저장소의 개발 및 문서 작성 지침 |

### 14.2. 검증 결과와 남은 작업

| 구분 | 확인 결과와 남은 작업 |
| --- | --- |
| 라이브러리 통합 시험 | 이름 변경에 앞서 Linux 호스트에서 기존 오브젝트를 통합했습니다. fb0와 X11 구성에서 Cairo와 EXGL 각각의 AR·SO 링크와 위젯 시험을 통과했습니다. |
| 타입 변경 시험 | 임시 복사본에서 세 충돌 해결안과 호스트 및 일반 타입 이름을 적용했습니다. Cairo 정적 링크로 fb0와 X11 구성의 라이브러리 회귀 시험, [단일 화면](../../extkbldr/test/gen_main.cpp), [위젯](../../extkbldr/test/widgets_main.cpp), [프로젝트](../../extkbldr/test/project_main.cpp) 생성 코드 시험을 통과했습니다. |

검토1안에서 시험한 통합 라이브러리와 현재 빌드는 링크 대상이 다릅니다. 현재 링크 구성은 [라이브러리 경계 시험](../../appdemo/tests/library_links.sh)에서, 생성 프로젝트의 빌드 절차는 [편집기 시험](../../extkbldr/Makefile)에서 확인하면 됩니다.

검토1안의 시험 범위는 Linux 호스트의 메모리 캔버스와 헤드리스 실행입니다. 실제 X11 윈도우 입력, Windows 실행, i.MX8 교차 빌드와 보드의 화면·터치는 이 시험 범위에서 제외했습니다.

---
## 15. 최종 설계 요약

아래 표는 검토1안의 제안입니다. 현재 앱별 링크 대상은 [11장](#11-앱별-라이브러리-구성)과 [22편](22_Integrated_Design.md)에서 확인하면 됩니다.

| 구분 | CU | UX | TK |
| --- | --- | --- | --- |
| 의미 | Core Unit | User Experience | Toolkit |
| 프로젝트 | ExTk | ExTk | ExTk |
| 라이브러리 | `libexcu2` | `libexux2` | `libexux2` |
| 공개 헤더 | `excu2.h` | `exux2.h` | `extk2.h` |
| 소스 경로 | `excu/` | `exux/` | `exux/` |
| 빌드 규칙 | `excu.mk` | `exux.mk` | `exux.mk` |
| 클래스 접두사 | `Ex` | `Ex`, `Exgl` | `Ex`, `ExTk` |
| 파일 접두사 | `ex` | `ex`, `exgl` | `ex`, `extk` |
| 링크 방식 | AR | AR / SO | AR / SO |
| 기존 호환성 | 없음 | 없음 | 없음 |

**최종 판정** — 경량화 툴킷이라는 목표에 맞지 않아 검토1안의 라이브러리 통합은 채택하지 않았습니다. 현재 `appdemo`는 `libex2`만 링크하며 공용 위젯을 쓰는 앱은 `libexux`와 `libex2`를 함께 링크합니다.
