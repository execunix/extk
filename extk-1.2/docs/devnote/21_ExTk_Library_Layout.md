# ExTk 라이브러리 설계 변경안 (검토2안)

[English](en/21_ExTk_Library_Layout.md)

[개발 노트 목록](README.md) · [ExWidget API](../refdoc/ko/api/ExWidget.md) · [ExHost API](../refdoc/ko/api/ExHost.md) · [앞선 글 20편](20_ExTk_Library_Design.md) · [22편 · 통합 설계](22_Integrated_Design.md)

2026-12-28 · `b64aeb92` 기반 작업 트리 · Linux x86-64 호스트에서 GCC 13.3.0으로 시험했습니다.

[검토1안](20_ExTk_Library_Design.md#15-최종-설계-요약)은 경량화 툴킷이라는 목표에 맞지 않아 채택하지 않았습니다. 검토2안의 첫 시험에서는 소스 디렉터리를 네 개로 나눴지만 `appdemo`와 확장 위젯을 쓰는 앱이 여전히 같은 UX 라이브러리를 사용했습니다. 이번에는 **`appdemo`를 확장 계층 없이 빌드할 수 있는가**를 기준으로 기본 라이브러리의 범위를 정합니다.

**현재 적용 결과** — `appcore`는 `libec2`를 정적으로 링크합니다. `appdemo`는 `libex2`만으로 빌드하고 공용 위젯을 쓰는 앱과 빌더는 `libexux`와 `libex2`를 함께 링크합니다. 장치에 기본 툴킷만 배포할 때는 확장 위젯과 XML 런타임을 제외할 수 있습니다.

검토2안의 네 소스 디렉터리와 [공개 헤더](#3-공개-헤더와-배치-경로)를 적용했습니다. [그래픽 설정](#8-렌더러별-빌드-범위)은 앱에서 선택합니다. 검토2안의 `libexcu2`, `libextk2`, `libexux2`와 `Exux` 접두사는 임시 복사본에서 시험한 이름입니다. 현재 표준 위젯의 기반 클래스는 `ExBasic`이고 확장 위젯과 빌더 런타임도 `Ex`와 `ex`를 사용합니다.

- [1. 프로젝트 명칭과 기본 명명 규칙](#1-프로젝트-명칭과-기본-명명-규칙)
- [2. 라이브러리 구성과 링크 방식](#2-라이브러리-구성과-링크-방식)
  - [2.3. 현재 라이브러리의 의존 관계](#23-현재-라이브러리의-의존-관계)
- [3. 공개 헤더와 배치 경로](#3-공개-헤더와-배치-경로)
- [4. 디렉터리 구조](#4-디렉터리-구조)
- [5. Makefile 구성 변경](#5-makefile-구성-변경)
- [6. 산출물 이름과 경로](#6-산출물-이름과-경로)
- [7. 파일명 및 클래스명 변경](#7-파일명-및-클래스명-변경)
- [8. 렌더러별 빌드 범위](#8-렌더러별-빌드-범위)
- [9. ExHost 계열 클래스와 타입 변경](#9-exhost-계열-클래스와-타입-변경)
- [10. 기존 클래스명 충돌 해결](#10-기존-클래스명-충돌-해결)
- [11. 앱별 라이브러리 구성](#11-앱별-라이브러리-구성)
- [12. 기존 호환성 정책](#12-기존-호환성-정책)
- [13. 배포 용량 비교](#13-배포-용량-비교)
- [14. 설계 변경 시 함께 정비할 대상](#14-설계-변경-시-함께-정비할-대상)
- [15. 최종 설계 요약](#15-최종-설계-요약)

---
## 1. 프로젝트 명칭과 기본 명명 규칙

프로젝트 이름은 **ExTk**입니다. `extk-1.2/libex2/` 아래의 네 소스 디렉터리를 유지합니다. 아래 표는 검토2안에서 소스 디렉터리별로 제안한 접두사입니다. 현재 `exux/`의 이름은 [7.2절](#72-확장-위젯과-빌더-런타임)에서 확인하면 됩니다.

| 디렉터리 | 역할 | 타입 | 파일과 독립 함수 | 예 |
| --- | --- | --- | --- | --- |
| `excu/` | 콘솔 유닛과 공통 기반 | `Ex` | `ex` | `ExWatch`, `exwatch.h` |
| `exgl/` | 자체 그래픽 엔진 | `Exgl` | `exgl` | `ExglPattern`, `exglpattern.h` |
| `extk/` | 기본 툴킷 | `Ex` | `ex` | `ExWidget`, `exwidget.h` |
| `exux/` | 확장 위젯과 빌더 런타임 | `Exux` | `exux` | `ExuxWidget`, `exuxwidget.h` |

검토2안에서는 세 라이브러리 이름과 공개 헤더에 버전 번호 `2`를 붙였습니다. 콘솔 코어는 `libec2`, GUI 코어는 `libex2`입니다. 공용 위젯 라이브러리 `libexux`는 `exux/`의 소스를 빌드하고 공개 헤더 `exux2.h`를 제공합니다. EXGL의 C++ 타입은 `Exgl`로 시작하고 표준 위젯과 빌더의 타입은 기본 툴킷과 같이 `Ex`로 시작합니다.

---
## 2. 라이브러리 구성과 링크 방식

### 2.1. 세 라이브러리의 경계

검토2안에서는 아래와 같이 각 앱이 툴킷 라이브러리 하나만 링크하도록 제안했습니다. [11장](#11-앱별-라이브러리-구성)의 표에서 현재 링크 대상과 비교할 수 있습니다.

```text
libexcu2 = excu                              (EX_CORE_ONLY)
libextk2 = excu + exgl + extk                (GUI)
libexux2 = libextk2 + exux                   (GUI + UX)
```

여기서 `+`는 시험 빌드에 포함한 구현의 범위를 뜻합니다. 검토2안에서 각 앱은 ExTk 라이브러리 하나를 선택하고 시스템 라이브러리와 외부 패키지는 구성에 따라 따로 링크했습니다.

| 구분 | `libexcu2` | `libextk2` | `libexux2` |
| --- | --- | --- | --- |
| 기준 앱 | `appcore` | `appdemo` | `appdemo2` 등 |
| 제공 형식 제안 | AR (`.a`) | AR / SO (`.a`, `.so`) | AR / SO (`.a`, `.so`) |
| `EX_CORE_ONLY` | 정의 | 미정의 | 미정의 |
| 그래픽 | 없음 | EXGL 내장, Cairo 선택 | 확장 위젯은 EXGL 기본 |

[ExWatch](../../libex2/excu/exwatch.h)의 GUI 이벤트 루프와 모달 처리 선언은 `EX_CORE_ONLY`에 따라 달라집니다. `excu/`의 공통 소스는 콘솔과 GUI 설정으로 각각 컴파일합니다. GUI 빌드에 콘솔용 `libexcu2.a`를 그대로 넣으면 필요한 선언과 구현이 일치하지 않습니다.

### 2.2. 기본 구현을 공유하는 방법

임시 시험에서는 같은 렌더러와 빌드 설정으로 만든 TK 오브젝트를 두 GUI 라이브러리에 사용했습니다. UX 정적 라이브러리는 TK 오브젝트와 UX 오브젝트를 한 아카이브에 넣습니다. UX 공유 라이브러리도 두 오브젝트 묶음을 함께 링크해 `libextk2.so`를 따로 설치하지 않아도 됩니다.

이 방식에서는 같은 프로세스에 두 GUI 라이브러리를 함께 링크하면 `ExWatch`와 전역 상태의 구현이 겹칩니다. 한 장치에 두 SO를 모두 설치해도 기본 코드가 중복됩니다. 기본 앱과 확장 앱을 함께 배포할 경우에는 [13장의 용량 비교](#13-배포-용량-비교)를 기준으로 배포 구성을 따로 검토합니다.

### 2.3. 현재 라이브러리의 의존 관계

![appcore가 사용하는 libec2와 GUI 앱이 사용하는 libex2, libex2에 의존하는 libexux의 소스 구성](img/21-01-library-links.svg)

[그림 1 원본 보기](img/21-01-library-links.svg)

그림의 가로 화살표는 앱에서 링크 대상과 소스로 이어집니다. 세로 화살표는 `libexux`가 `libex2`에 의존한다는 뜻입니다. `appdemo2`는 `<exux2.h>`를, `extkbldr`는 `<exbuilder.h>`를 사용합니다. 두 앱 모두 GUI 코어는 한 번만 링크합니다.

- **콘솔과 GUI** — [콘솔 코어](../../libex2/core.mk)는 `EX_CORE_ONLY`를 정의해 `excu/`를 빌드합니다. GUI 코어는 이 정의 없이 `excu/`를 다시 빌드하고 `exgl/`과 `extk/`를 추가합니다. [모달 루프](../../libex2/extk/exmodal.cpp)와 [윈도우 메시지 큐](../../libex2/extk/exmessage.h)는 GUI 구성에만 들어갑니다.
- **정적 링크** — [공용 위젯 아카이브](../../libex2/exux/Makefile)는 `exux/`에서 만든 오브젝트만 담습니다. `libex2`는 빌드 선행 조건이자 앱에서 `libexux` 다음에 링크할 라이브러리입니다.
- **공유 링크** — `libexux`의 SO는 같은 화면 구성과 아키텍처의 `libex2` SO를 참조합니다. 기본 위젯만 쓰는 `appdemo`에는 `libex2`만, 공용 위젯도 쓰는 `appdemo2`에는 두 SO를 함께 배포합니다. [13장](#13-배포-용량-비교)의 통합 SO 크기는 당시 임시 구성에서 측정한 값입니다.

---
## 3. 공개 헤더와 배치 경로

| 용도 | 현재 공개 헤더 | 현재 경로 | 앱에서 포함할 헤더 |
| --- | --- | --- | --- |
| CU | [excu2.h](../../libex2/excu/excu2.h) | `extk-1.2/libex2/excu/excu2.h` | `<excu2.h>` |
| TK | [extk2.h](../../libex2/extk/extk2.h) | `extk-1.2/libex2/extk/extk2.h` | `<extk2.h>` |
| UX | [exux2.h](../../libex2/exux/exux2.h) | `extk-1.2/libex2/exux/exux2.h` | `<exux2.h>` |
| 빌더 런타임 | [exbuilder.h](../../libex2/exux/exbuilder.h) | `extk-1.2/libex2/exux/exbuilder.h` | `<exbuilder.h>` |

`extk2.h`는 기본 툴킷의 진입점이며 [excbfunc.h](../../libex2/extk/excbfunc.h)의 `ExDrawFunc`와 `ExFlushFunc`를 제공합니다. `exux2.h`가 `extk2.h`를 포함하고 공용 위젯을 추가합니다. XML 문서, 프로젝트, 코드 생성과 호스트 선언은 `exux2.h`를 포함하는 `exbuilder.h`에서 제공합니다. 기본 헤더에서 `exux2.h`를 포함하지 않습니다.

[공통 설정](../../mkcore/config.mk)은 `EXCU_INCS`에 `excu/`만 지정합니다. `EXTK_INCS`는 여기에 `exgl/`과 `extk/`를, `EXUX_INCS`는 다시 `exux/`를 추가합니다. `appdemo`는 `EXTK_INCS`만 사용하므로 공용 위젯 헤더를 실수로 포함하면 빌드할 때 드러납니다.

---
## 4. 디렉터리 구조

[코어 SDK 목록](../../libex2/core_sdk.py)을 기준으로 콘솔 소스를 `excu/`에, EXGL 그래픽 코드를 `exgl/`에, 나머지 기본 툴킷 소스를 `extk/`에 배치했습니다. 공용 위젯과 빌더 런타임은 `exux/`에 두었습니다. [exgl/exgltypes.h](../../libex2/exgl/exgltypes.h)는 `ExglText` 구조체와 정적 정렬 함수를 정의합니다. [exux/extextlayout.h](../../libex2/exux/extextlayout.h)는 한 줄을 배치하는 `ExTextLayout` 클래스와 글자 경계·NFC 정규화 함수를 선언하고, [exux/extextlayout.cpp](../../libex2/exux/extextlayout.cpp)는 이 클래스와 함수를 구현합니다. [exux/extextblock.cpp](../../libex2/exux/extextblock.cpp)는 `ExTextLayout::Block`의 문단 배치와 양방향 커서 위치 계산을 담당합니다.

| 경로 | `.cpp` | `.h` | 합계 |
| --- | ---: | ---: | ---: |
| `excu/` | 19 | 21 | 40 |
| `exgl/` | 8 | 9 | 17 |
| `extk/` | 19 | 18 | 37 |
| `exux/` | 30 | 38 | 68 |
| **합계** | **76** | **86** | **162** |

검토 당시에는 영역 구현을 통합하고 `expackpush.h`와 `expackpop.h`를 삭제한 뒤 137개 파일을 집계했습니다. 표는 현재 네 소스 디렉터리의 파일 수입니다. 플랫폼별 파일을 포함하고 시험 코드와 빌드 파일은 제외했습니다. 아래 트리는 현재 소스의 배치입니다. `ExEvCnt`, `ExMutex`, `ExAutoLock`은 [exthread.h](../../libex2/excu/exthread.h)에 선언하고 GUI 모달 처리는 [exmodal.cpp](../../libex2/extk/exmodal.cpp)에 둡니다. 현재 공개 헤더는 `excu/excu2.h`, `extk/extk2.h`, `exux/exux2.h`, `exux/exbuilder.h`입니다. 현재 `libexux`의 [Makefile](../../libex2/exux/Makefile), [시험 코드](../../libex2/exux/tests/)와 [안내서](../../libex2/exux/README.md)도 `extk-1.2/libex2/exux/`에 있습니다.

```text
extk-1.2/
└── libex2/
    ├── Makefile
    ├── core.mk
    ├── core_sdk.py
    ├── exgl.mk
    ├── profile.mk
    ├── target-ar/Makefile
    ├── target-so/Makefile
    ├── excu/
    │   ├── excallback.*
    │   ├── excompat.h
    │   ├── exconfig.h
    │   ├── excu2.h
    │   ├── exdebug.*
    │   ├── exiconv.*
    │   ├── exlink.*
    │   ├── exmacro.h
    │   ├── exmemory.*
    │   ├── exmodule.*
    │   ├── exobject.*
    │   ├── exoverlap.*
    │   ├── explat.*
    │   ├── explat_posix.cpp
    │   ├── explat_w32.cpp
    │   ├── exserial.*
    │   ├── exsocket.*
    │   ├── exstream.*
    │   ├── exthread.*
    │   ├── extimer.*
    │   ├── extools.*
    │   ├── extypes.h
    │   ├── exwatch.*
    │   └── exwatch_w32.cpp
    ├── exgl/
    │   ├── exgl.*
    │   ├── exglbitmap.*
    │   ├── exglblend.h
    │   ├── exglctx.*
    │   ├── exglfont.*
    │   ├── exglpack.*
    │   ├── exglpath.cpp
    │   ├── exglpattern.*
    │   ├── exglpixel.h
    │   ├── exglpresent.*
    │   ├── exglraster.cpp
    │   ├── exglsurface.*
    │   └── exgltypes.h
    ├── extk/
    │   ├── exapp.*
    │   ├── excanvas.*
    │   ├── excbfunc.h
    │   ├── exfocus.*
    │   ├── exgdiobj.*
    │   ├── exgeomet.*
    │   ├── exim-io-bmp.cpp
    │   ├── exim-io-gif.cpp
    │   ├── exim-io-jpg.cpp
    │   ├── exim-io-png.cpp
    │   ├── exim-io-tiff.cpp
    │   ├── exim-io.h
    │   ├── exim-lzw.h
    │   ├── eximage.*
    │   ├── exmessage.*
    │   ├── exmodal.*
    │   ├── exregion.*
    │   ├── exrender.*
    │   ├── exscreen.*
    │   ├── extk2.h
    │   ├── exwidget.*
    │   ├── exwindow.*
    │   └── exwproc.*
    └── exux/
        ├── Makefile
        ├── README.md
        ├── tests/
        ├── exbasic.*
        ├── exbasic_p.h
        ├── exbuilder.h
        ├── exbutton.*
        ├── exbuttongroup.*
        ├── exclipboard.*
        ├── exclipboard_p.h
        ├── excodegen.*
        ├── excodegen_p.h
        ├── excore.*
        ├── exdialog.*
        ├── exdoc.*
        ├── exdoc_p.h
        ├── exhangulinput.*
        ├── exhanshape.*
        ├── exhost.*
        ├── exhost_none.cpp
        ├── exhost_p.h
        ├── exhost_w32.cpp
        ├── exhost_x11.cpp
        ├── exlabel_p.h
        ├── exlayout.*
        ├── exlist_p.h
        ├── exlistview.*
        ├── exproject.*
        ├── exproject_p.h
        ├── exprojectview.*
        ├── exsurface.*
        ├── extemplatenotice_p.h
        ├── extextblock.cpp
        ├── extextdocument.*
        ├── extextdraw_p.h
        ├── extexteditor.*
        ├── extextfield.*
        ├── extextinput.*
        ├── extextlayout.*
        ├── extextlayout_p.h
        ├── extextsearch.cpp
        ├── exux2.h
        ├── exxml.*
        ├── exxmldialog.*
        ├── exxmllistview.*
        └── exxmlsurface.*
```

---
## 5. Makefile 구성 변경

검토2안은 [상위 Makefile](../../Makefile)의 `libex2` 대상에서 세 라이브러리를 선택하는 안이었습니다. 아래 표는 당시 제안한 대상과 Linux 호스트의 `extk-1.2/`에서 현재 사용하는 명령을 비교합니다.

`make libex2`는 GUI 코어만 빌드합니다. [라이브러리 디렉터리](../../libex2/Makefile)에서 실행하도록 지정한 `make -C libex2`는 콘솔 코어도 빌드합니다. `make libexux`는 GUI 코어를 먼저 준비합니다.

| 검토2안의 대상 | 현재 명령 | 현재 빌드 범위 |
| --- | --- | --- |
| `libexcu2` | `make libec2` | [core.mk](../../libex2/core.mk)로 콘솔 정적 라이브러리 생성 |
| `libextk2` | `make libex2` | GUI 코어의 [정적](../../libex2/target-ar/Makefile)·[공유](../../libex2/target-so/Makefile) 라이브러리 생성 |
| `libexux2` | `make libexux` | GUI 코어에 의존하는 [공용 위젯](../../libex2/exux/Makefile)의 정적·공유 라이브러리 생성 |

[exgl.mk](../../libex2/exgl.mk)와 [profile.mk](../../libex2/profile.mk)는 그래픽 설정과 컴파일 옵션을 관리합니다. `CONF_X11`, `CONF_SDK`, `RELEASE_BUILD`, `OUTDIR`를 함께 적용합니다. `make -C libex2/exux CONF_X11=n test`로 fb0 위젯을, 같은 설정의 `test-cairo`로 EXGL 라이브러리와 Cairo 앱을 함께 검사합니다.

`make sdk-core`는 [코어 소스 SDK](../../libex2/SDK.md)를 기본 경로 `extk-1.2/pkg/sdk/libec2.zip`에 만듭니다. [생성기](../../libex2/core_sdk.py)는 Linux와 Windows 소스 목록을 `core.mk`와 대조합니다. 파일별 크기, 해시와 고지는 `REVIEW.json`에 기록합니다. 묶음에는 빌드 규칙, 헤드리스 시험과 안내서를 넣고 GUI 소스와 바이너리는 제외합니다.

---
## 6. 산출물 이름과 경로

[공통 설정](../../mkcore/config.mk)에 맞춰 디버그는 `extk-1.2/out/dbg/`, 릴리스는 `extk-1.2/out/rel/`에 둡니다. 아래는 검토2안에서 Cairo와 EXGL별로 GUI 라이브러리를 구분했던 Linux x86-64 시험 예입니다.

```text
extk-1.2/out/dbg/
├── libexcu2_linux_x64.a
├── libextk2_x11_x64_exgl.a
├── libextk2_x11_x64_exgl.so
├── libextk2_x11_x64.a
├── libextk2_x11_x64.so
├── libexux2_x11_x64.a
└── libexux2_x11_x64.so
```

현재 X11 빌드에서는 두 `appdemo` 구성이 같은 `libex2_x11_x64.a` 또는 `libex2_x11_x64.so`를 사용합니다. 앱의 정적 링크 실행 파일은 EXGL에서 `appdemo_x11_x64_exgl_a.bin`, Cairo에서 `appdemo_x11_x64_a.bin`입니다. 공유 링크는 `.bin` 앞의 `_a`를 뺍니다.

공용 위젯의 현재 산출물은 `libexux_x11_x64.a`와 `libexux_x11_x64.so`입니다. 콘솔 코어의 `libec2_linux_x64.a`에는 화면 구분이 없습니다. `OUTDIR`를 지정하면 디버그와 릴리스가 같은 경로를 사용하므로 두 빌드를 함께 보관할 때는 서로 다른 경로를 지정합니다.

---
## 7. 파일명 및 클래스명 변경

### 7.1. 기본 툴킷과 그래픽 엔진

툴킷 타입에는 `Ex`, EXGL 타입에는 `Exgl` 접두사를 사용합니다. 전역 함수와 내부 공통 함수에는 모듈에 따라 `ex` 또는 `exgl`을 붙입니다. 예를 들어 파일이 있는지 확인할 때는 `exFileExists()`를, 이미지 영역을 복사할 때는 `exglBitmapBlit()`을 호출합니다. 소스 파일 하나에서만 쓰는 보조 함수는 익명 네임스페이스에 둡니다.

| 타입 또는 함수 | 파일 |
| --- | --- |
| `ExModule::max_path`, `ExModule::init()`, `ExModule::fini()`, `ExModule::getName()`, `ExModule::getPath()`, `ExModule::getFullPath()` | `excu/exmodule.h` |
| `ExPath::join()`, `exFileExists()` | `excu/explat.h` |
| `ExHost::init()` | `exux/exhost.h` |
| `exWriteTextFile()` | `exux/exproject.h` |
| `ExWidget`, `ExWindow` | `extk/exwidget.h`, `extk/exwindow.h` |
| `ExglCtx` | `exgl/exglctx.h` |
| `ExglMatrix` | `exgl/exglmatrix.h` |
| `ExglPattern` | `exgl/exglpattern.h` |
| `ExglSurface` | `exgl/exglsurface.h` |
| `ExglPoint`, `ExglSize`, `ExglRect`, `ExglBox` | `exgl/exgltypes.h` |
| `ExglText`, `ExglColor`, `ExglState` | `exgl/exgltypes.h` |
| `ExglBitmap`, `exglBlendComposite()` | `exgl/exglbitmap.h`, `exgl/exglblend.h` |
| `ExglFontStrike`, `exglLoadFonts()` | `exgl/exglfont.h` |

### 7.2. 확장 위젯과 빌더 런타임

검토2안에서는 당시 `Et`로 시작하는 타입에 `Exux`를, `et`로 시작하는 파일과 독립 함수에 `exux`를 제안했습니다. 예를 들어 `etFileExists()`는 `exuxFileExists()`가 됩니다. 멤버 함수 이름과 XML 태그는 유지하고 인클루드 가드는 `__exuxwidget_h__`처럼 파일명에 맞추는 방안이었습니다. 현재는 `Ex`와 `ex`를 사용하므로 독립 함수 이름은 [exFileExists()](../../libex2/excu/explat.h)이고 버튼 헤더의 인클루드 가드는 `__exbutton_h__`입니다.

| 변경 전 파일과 타입 | 검토2안 | 현재 파일과 타입 |
| --- | --- | --- |
| `etbutton.*`, `EtButton` | `exuxbutton.*`, `ExuxButton` | `exbutton.*`, `ExButton` |
| `etbuttongroup.*`, `EtButtonGroup` | `exuxbuttongroup.*`, `ExuxButtonGroup` | `exbuttongroup.*`, `ExButtonGroup` |
| `etlayout.*`, `EtLayout` | `exuxlayout.*`, `ExuxLayout` | `exlayout.*`, `ExLayout` |
| `etlistview.*`, `EtListView` | `exuxlistview.*`, `ExuxListView` | `exlistview.*`, `ExListView` |
| `etdialog.*`, `EtDialog` | `exuxdialog.*`, `ExuxDialog` | `exdialog.*`, `ExDialog` |
| `etsurface.*`, `EtSurface` | `exuxsurface.*`, `ExuxSurface` | `exsurface.*`, `ExSurface` |
| `ettextfield.*`, `EtTextField` | `exuxtextfield.*`, `ExuxTextField` | `extextfield.*`, `ExTextField` |
| `etcore.*`, `EtClass`, `EtEvent` | `exuxcore.*`, `ExuxClass`, `ExuxEvent` | `excore.*`, `ExClass`, `ExEvent` |
| `etwidget.*`, `EtWidget`, `EtImage`, `EtXmlButton` | `exuxwidget.*`, `ExuxWidget`, `ExuxImage`, `ExuxXmlButton` | `exbasic.*`, `ExBasic`, `ExLabel`, `ExXmlButton` |
| `etxml.*`, `EtXml` | `exuxxml.*`, `ExuxXml` | `exxml.*`, `ExXml` |
| `etdoc.*`, `EtDoc` | `exuxdoc.*`, `ExuxDoc` | `exdoc.*`, `ExDoc` |
| `etproject.*`, `EtProject` | `exuxproject.*`, `ExuxProject` | `exproject.*`, `ExProject` |
| `etprojectview.*`, `EtProjectView` | `exuxprojectview.*`, `ExuxProjectView` | `exprojectview.*`, `ExProjectView` |
| `etcodegen.*`, `EtCodegen` | `exuxcodegen.*`, `ExuxCodegen` | `excodegen.*`, `ExCodegen` |

현재 위젯 선언은 [EX_DECLARE_CLASS](../../libex2/exux/exbasic.h) 계열의 매크로를 씁니다. 위젯에서 발생할 수 있는 이벤트는 [ExEventBit()](../../libex2/exux/excore.h)으로 비트 마스크를 만듭니다. 기본 글꼴 파일을 지정하는 환경 변수는 [EX_FONT](../../libex2/exux/excore.cpp)입니다. [빌더 헤더](../../libex2/exux/exbuilder.h)는 `EXLIBNAME`을 `"libexux"`로 정의하고 `EXLIBVER`로 라이브러리 버전을 표시합니다.

---
## 8. 렌더러별 빌드 범위

`libex2`와 `libexux`는 EXGL을 사용합니다. `appdemo`의 `CONF_CAIRO`는 앱의 그리기와 출력 경로, 리소스 준비와 링크 항목을 선택합니다. Cairo를 선택한 앱은 [공용 소스](../../appcommon/appgl.cpp)를 컴파일하고 Cairo와 FreeType을 실행 파일에 링크합니다.

| 소스 경로 | 빌드 대상 | 역할 |
| --- | --- | --- |
| `excu/` | `libec2`, `libex2` | 콘솔과 GUI 설정으로 각각 빌드하는 이벤트 루프와 공통 기능 |
| `exgl/` | `libex2` | EXGL 그리기, 이미지와 글꼴 |
| `extk/` | `libex2` | EXGL 캔버스와 기본 위젯 |
| `exux/` | `libexux` | EXGL 확장 위젯과 XML 런타임 |

Linux 호스트의 `extk-1.2/`에서 [appdemo](../../appdemo/Makefile)를 빌드할 때 `make appdemo`는 기본값인 EXGL(`CONF_CAIRO=n`)을 사용합니다. `make appdemo CONF_CAIRO=y`는 Cairo를 선택하고 [`make -C appdemo both`](../../appdemo/Makefile)는 두 구성을 차례로 빌드합니다.

[exglctx.h](../../libex2/exgl/exglctx.h)에 `ExglCtx` API를 선언하고 [exgl.cpp](../../libex2/exgl/exgl.cpp)에서 C++ 인터페이스를 구현합니다. [exglpath.cpp](../../libex2/exgl/exglpath.cpp)에서 경로를 만들고 [exglraster.cpp](../../libex2/exgl/exglraster.cpp)에서 경로를 픽셀로 변환합니다. [`ExglCtx`](../../libex2/exgl/exglctx.h)와 [exglctx.cpp](../../libex2/exgl/exglctx.cpp)는 그리기 상태와 현재 변환을 관리합니다. [ExglMatrix](../../libex2/exgl/exglmatrix.cpp)는 행렬 합성, 역행렬 계산과 좌표 변환을 담당합니다. [ExglPattern](../../libex2/exgl/exglpattern.cpp)은 선형 그라데이션의 두 끝점과 색상 지점을 저장합니다. 호출자가 패턴의 수명을 관리하고 `ExglCtx::setSource()`는 패턴을 그리기 상태에 복사합니다. [ExglSurface](../../libex2/exgl/exglsurface.cpp)는 표면을 생성하고 참조를 관리합니다. `CONF_CAIRO=y`에서는 [앱 공용 AppGl](../../appcommon/appgl.h)이 `cairo_*` 함수를 직접 호출합니다. 같은 캔버스에서 [그리기 콜백](../../libex2/exux/tests/exgl/drawing.h)을 교체해 EXGL도 사용할 수 있습니다.

표준 위젯은 [ExBasic::onDraw()](../../libex2/exux/exbasic.cpp)에서 `canvas->gc()`로 컨텍스트를 빌려 `paint()`를 호출합니다. 앱 전용 그리기 객체가 필요하면 [ExCanvas::dc](../refdoc/ko/api/ExCanvas.md#dc)에 앱이 관리하는 `ExAppGl*`를 연결합니다. [Draw 콜백](../../libex2/extk/excbfunc.h)은 `const ExWgtRes*`로 상태를 읽고 전달받은 영역에만 그립니다. 현재 위젯과 다른 위젯의 생성·파기, 배치·표시·포커스 변경과 `damage()` 호출은 입력 리스너나 타이머에서 처리합니다.

아래 비교는 라이브러리를 EXGL로 통일하기 전에 진행했습니다.

[위젯 갤러리](../../extkbldr/ui/widgets.xml)는 Linux x86-64에서 두 구성의 공유 라이브러리로 각각 메모리 캔버스에 그렸습니다. EXGL 단독 구성에는 `CONF_IMM_PNG=y`와 위젯용 글꼴 팩을 사용했습니다. 글꼴 팩의 크기가 고정되어 있어 제목과 게이지 숫자의 크기가 Cairo와 다릅니다. 13장과 14장의 크기와 시험 결과는 이번 적용 전 임시 구성에서 얻은 값입니다.

---
## 9. ExHost 계열 클래스와 타입 변경

[ExHost](../../libex2/exux/exhost.h) 계열은 `Host`를 유지합니다. 검토2안에서도 `EtHostButton`을 `ExuxButton`으로 줄이면 버튼 위젯과 겹치고 `EtHostKey`를 `ExuxKey`로 줄이면 키 데이터와 겹치므로 `Host`를 유지했습니다.

| 변경 전 이름 | 검토2안 | 현재 이름 | 용도 |
| --- | --- | --- | --- |
| `EtHost`, `EtHost::Platform` | `ExuxHost`, `ExuxHost::Platform` | `ExHost`, `ExHost::Platform` | 호스트와 플랫폼별 상태 |
| `EtHostWindow` | `ExuxHostWindow` | `ExHostWindow` | 호스트 내부의 `ExWindow` 파생 클래스 |
| `EtHostKey`, `EtHostButton` | `ExuxHostKey`, `ExuxHostButton` | `ExHostKey`, `ExHostButton` | 키 처리 결과와 마우스 버튼·휠 입력 |
| `EtHostPoint`, `EtHostClose` | `ExuxHostPoint`, `ExuxHostClose` | `ExHostPoint`, `ExHostClose` | 포인터 위치와 닫기 요청 |
| `EtHostFrame`, `EtHostSize` | `ExuxHostFrame`, `ExuxHostSize` | `ExHostFrame`, `ExHostSize` | 프레임과 크기 변경 알림 |

---
## 10. 기존 클래스명 충돌 해결

검토 당시 툴킷의 위젯 기반 클래스와 이벤트·이미지 타입은 `Et`를 `Ex`로 바꾸면 기본 타입 세 개와 이름이 겹쳤습니다. 검토2안은 확장 타입에 `Exux`를 붙여 이 문제를 피했습니다. 현재 위젯 기반 클래스는 [ExBasic](../../libex2/exux/exbasic.h)입니다. 이벤트 카운터의 이름이 `ExEvCnt`로 바뀌면서 위젯 이벤트 열거형에 [ExEvent](../../libex2/exux/excore.h#L59-L65)를 쓸 수 있게 되었습니다.

| 현재 기본 타입 | 현재 확장 타입 | 검토2안의 확장 타입 | 역할 구분 |
| --- | --- | --- | --- |
| [ExWidget](../../libex2/extk/exwidget.h) | `ExBasic` | `ExuxWidget` | 기본 위젯과 XML 속성·이벤트를 지원하는 파생 위젯 |
| [ExEvCnt](../../libex2/excu/exthread.h#L21-L51) | `ExEvent` | `ExuxEvent` | 스레드 간 알림 횟수를 누적하는 카운터와 위젯 이벤트 열거형 |
| [ExImage](../../libex2/extk/eximage.h) | [ExLabel](../../libex2/exux/exbasic.h#L212-L242) | `ExuxImage` | 이미지 데이터와 이미지를 그리는 위젯 |

검토2안의 상속 관계는 `ExWidget` → `ExuxWidget` → `ExuxImage`였습니다. C++의 버튼 위젯에는 `ExuxButton`, XML `<Button>`에서 만드는 위젯에는 `ExuxXmlButton`, 호스트의 마우스 입력에는 `ExuxHostButton`을 제안했습니다. 이 이름을 적용하려면 [등록표](../../libex2/exux/exbasic.cpp)와 [이벤트 이름을 출력하는 코드](../../libex2/exux/excore.cpp)도 바꿔야 합니다.

현재 XML `<Image>`와 `<Label>`은 모두 `ExLabel`을 만듭니다. C++ [ExButton](../../libex2/exux/exbutton.h)은 `ExLabel`의 `src`와 `fit`을 상속해 이미지 위에 문구를 표시할 수 있습니다. XML `<Button>`의 `ExXmlButton`은 `ExBasic`을 직접 상속합니다.

---
## 11. 앱별 라이브러리 구성

| 앱 | 현재 링크 | 현재 Linux 빌드 | 검토2안 | 임시 빌드에서 확인한 구성 |
| --- | --- | --- | --- | --- |
| [appcore](../../appcore/Makefile) | `libec2` | AR | `libexcu2` | AR |
| [appdemo](../../appdemo/Makefile) | `libex2` | EXGL, Cairo · AR / SO | `libextk2` | EXGL, Cairo · AR / SO |
| [appdemo2](../../appdemo2/Makefile) | `libexux` + `libex2` | EXGL, Cairo · AR / SO | `libexux2` | Cairo · AR / SO |
| [apptetris](../../apptetris/Makefile) | `libexux` + `libex2` | EXGL, Cairo · AR | `libexux2` | EXGL, Cairo · AR / SO |
| [appkodi](../../appkodi/Makefile) | `libexux` + `libex2` | EXGL, Cairo · AR | `libexux2` | Cairo · AR / SO |
| [appcai](../../appcai/Makefile) | `libexux` + `libex2` | EXGL, Cairo · AR | `libexux2` | Cairo · AR / SO · `APPCAI_MEDIA=n` |
| [extkbldr](../../extkbldr/Makefile) | `libexux` + `libex2` | EXGL, Cairo · AR | `libexux2` | Cairo · AR / SO |

현재 Linux 빌드 열의 그래픽 설정은 앱 코드에 적용합니다. `CONF_CAIRO`는 `appdemo`와 `appdemo2`의 그리기, `apptetris`의 보드 배경과 격자, `appkodi`의 PNG 저장, `appcai`의 영상 합성, `extkbldr`의 로고와 아이콘에 적용됩니다. 공용 위젯은 모든 구성에서 EXGL로 그립니다. `appdemo`와 `appdemo2`는 기본값 `LINK_LIBEX2_AR=y`에서 정적 링크를 사용하며 `LINK_LIBEX2_AR=n`으로 공유 링크를 선택합니다. `extkbldr`는 호스트 도구로 따로 빌드합니다. 마지막 열은 검토 당시 임시 복사본에서 링크한 범위입니다.

---
## 12. 기존 호환성 정책

기존 API와 ABI의 호환성을 유지하지 않습니다. 이전 이름의 별칭, 전달용 헤더와 라이브러리 심벌릭 링크를 추가하지 않습니다. 라이브러리와 앱, 생성 코드를 같은 헤더와 설정으로 다시 빌드합니다.

검토2안에서는 생성한 화면에 `<exux2.h>`와 `Exux` 타입을 쓰고 `libexux2` 하나를 링크하도록 제안했습니다. 현재 [화면 코드 생성기](../../libex2/exux/excodegen.cpp)는 `<exbuilder.h>`를 포함하고 [프로젝트 생성기](../../extkbldr/src/projectgen.cpp)가 출력하는 Linux 빌드 규칙은 `libexux`와 `libex2`의 정적 라이브러리를 차례로 링크합니다. 기존 `*_main.cpp`처럼 사용자가 관리하는 파일의 `EtHost`는 `ExHost`로 직접 바꿉니다.

[XML 모델](../../libex2/exux/exdoc.cpp)에서 코드를 다시 생성할 때는 속성 적용 순서와 기존 파일의 처리 방식을 함께 확인합니다.

- 태그마다 `ExClass::cppType`과 `ExClass::cppFactory`를 사용합니다. `<Image>`에는 `ExLabel::createImage()`를, `<Label>`에는 `ExLabel::create()`를 호출합니다. `<RadioButton>`은 XML 속성 순서와 관계없이 `group`을 `checked`보다 먼저 적용합니다. 같은 부모와 같은 그룹에 속한 버튼끼리만 선택을 해제합니다.
- 기본 설정에서 [ExCodegen::write()](../../libex2/exux/excodegen.cpp)는 출력 경로의 중복과 기존 파일의 식별 표시를 검사한 뒤 저장합니다. 이벤트를 삭제하면 생성한 선언에서 `override`를 제거하고, 이벤트를 다시 추가하면 `override`를 복원합니다. 기존 핸들러 구현은 그대로 둡니다. [생성기 시험](../../extkbldr/test/run.sh)은 출력 충돌 뒤의 파일 내용과 이벤트 변경 뒤의 컴파일을 검사합니다.

---
## 13. 배포 용량 비교

아래 수치는 검토2안의 임시 빌드에서 측정했습니다. Linux x86-64 호스트에서 GCC 13.3.0, C++17, X11, `-O2`, `-fPIC`로 빌드했습니다. 렌더러별로 같은 TK 오브젝트를 사용하고 UX 구성에만 확장 오브젝트를 추가했습니다. SO에 `strip --strip-unneeded`를 적용해 파일 크기를 비교했습니다. 앱, 외부 패키지와 실행 중 메모리 사용량은 SO 크기에 포함하지 않았습니다.

| 렌더러 | `libextk2.so` | `libexux2.so` | TK만 배포할 때 UX 대비 절감량 | 두 SO의 합계 |
| --- | ---: | ---: | ---: | ---: |
| EXGL | 342,528바이트 | 371,392바이트 | 28,864바이트 | 713,920바이트 |
| Cairo | 427,600바이트 | 1,161,776바이트 | 734,176바이트 | 1,589,376바이트 |

Cairo에서 `readelf`로 확인한 결과 `libexux2.so`의 직접 의존 목록에는 ICU가 있었고 `libextk2.so`에는 없었습니다. EXGL의 차이가 작은 이유는 UX에 위젯 네 종류만 추가했기 때문입니다.

정적 링크는 같은 `appdemo` 오브젝트를 TK와 UX 아카이브에 각각 링크해 비교했습니다. 실행 파일 크기는 EXGL에서 각각 559,624바이트, Cairo에서 각각 689,624바이트였습니다. 각 렌더러에서 두 실행 파일을 바이트 단위로 비교한 결과도 같았습니다. 이번 시험에서는 SO를 하나만 배포한 경우에 한해 기본 라이브러리 분리로 배포 용량이 줄었습니다.

---
## 14. 설계 변경 시 함께 정비할 대상

### 14.1. 빌드와 배포

| 구분 | 확인할 항목 |
| --- | --- |
| 빌드 | GNU Make의 소스 목록과 의존 파일, [EXGL 설정](../../libex2/exgl.mk), [폰트 변환 도구](../../appdemo/tools/exgl_bake.cpp)의 헤더 경로와 타입 |
| SDK와 배포 | [SDK 생성기](../../libex2/core_sdk.py)의 코어 파일 목록과 [배포 스크립트](../../mkcore/deploy.sh)의 앱별 SO 선택 |
| 개발 환경 | Visual Studio 2022·2026, MSYS2 MINGW64와 VS Code의 소스·헤더 경로 및 링크 설정 |
| 문서 | 한영 README, 설계 문서, API 레퍼런스와 색인, 예제, 빌더 생성 코드 안내 |

### 14.2. 임시 빌드 검증

첫 시험에서는 콘솔 정적 라이브러리와 UX 통합 라이브러리를 만들었습니다. [코어 실행](../../appdemo/tests/core_runtime.cpp), [워치](../../appdemo/tests/watch_common.cpp), [고정 큐](../../appdemo/tests/stream_fixed.cpp), [스트림 저장소](../../appdemo/tests/stream_storage.cpp) 시험과 Cairo·EXGL 위젯 시험을 통과했습니다. 당시 `extk/extkbase.h`는 내부 헤더였고 `exux/extk2.h`는 빌더용 헤더였습니다.

이번 재검토에서는 세 라이브러리와 새 접두사를 적용한 임시 복사본에서 다음 항목을 다시 확인했습니다. GUI는 X11 구성으로 컴파일하고 메모리 캔버스와 헤드리스 환경에서 시험했습니다.

| 시험 | 확인 결과 |
| --- | --- |
| 콘솔 | `appcore`를 `libexcu2.a`에 링크하고 `--selftest` 12개 항목을 모두 통과했습니다. |
| 헤더 경계 | 공개 헤더 세 개를 각각 단독으로 컴파일했습니다. 의존 목록에서 CU에 GUI 헤더가 없고 TK와 `appdemo`에 `exux/` 헤더가 없음을 확인했습니다. |
| 앱 링크 | [11장](#11-앱별-라이브러리-구성)의 모든 앱과 빌더를 링크했습니다. 각 공유 링크 실행 파일의 ExTk 직접 의존성은 TK 또는 UX 한 개였습니다. |
| 위젯 | [Cairo 회귀 시험](../../libex2/exux/tests/test.cpp)과 [EXGL 버튼·리스트뷰·클리핑·채우기 시험](../../libex2/exux/tests/exgl/widgets.cpp)을 AR과 SO에서 모두 통과했습니다. |
| 코드 생성 | `extkbldr`로 코드를 생성하고 `libexux2.a`에 직접 링크해 [단일 화면](../../extkbldr/test/gen_main.cpp)과 [프로젝트](../../extkbldr/test/project_main.cpp) 시험을 통과했습니다. |

검토2안의 임시 시험에서는 새 Makefile과 생성 프로젝트의 독립 빌드, 앱별 실행과 실제 X11 입력, `appcai`의 미디어 재생, fb0, Windows와 i.MX8 빌드, 보드의 화면·터치와 배포 용량을 확인하지 않았습니다.

---
## 15. 최종 설계 요약

다음 표는 검토2안에서 시험한 구성입니다.

| 구분 | CU | TK | UX |
| --- | --- | --- | --- |
| 역할 | 콘솔 기초 | 기본 툴킷 | 확장 라이브러리 |
| 구성 | `excu` | `excu + exgl + extk` | `libextk2 + exux` |
| 라이브러리 | `libexcu2` | `libextk2` | `libexux2` |
| 공개 헤더 | `excu2.h` | `extk2.h` | `exux2.h` |
| 빌드 규칙 | `excu.mk` | `extk.mk` | `exux.mk` |
| 접두사 | `Ex` / `ex` | `Ex` / `ex`, `Exgl` / `exgl` | `Exux` / `exux` |
| 앱 | `appcore` | `appdemo` | 나머지 앱과 `extkbldr` |

**현재 설계** — `appdemo`는 계속 확장 위젯 없이 빌드할 수 있습니다. [빌드 구성 시험](../../appdemo/tests/library_links.sh)은 기본 라이브러리와 공용 위젯의 링크 대상을 검사합니다. 현재 라이브러리와 앱별 구성은 [22편](22_Integrated_Design.md)에서 확인하면 됩니다.
