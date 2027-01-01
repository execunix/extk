# [libex2-06] mkcore 빌드 시스템과 CONF_SDK, CONF_X11 설정

[English](en/libex2-06.md)

[전체 목록](README.md) · 게시글 14 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=14) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-05.html) · [이전 글](libex2-05.md) · [다음 글](appdemo-01.md)

## 개요

Linux에서 `make CONF_X11=y libex2`를 실행하면 GNU make는 어떤 파일을 어떤 순서로 만들까요? extk 1.2의 `mkcore/config.mk`가 컴파일러와 출력 경로를 정하고, `mkcore/depend.mk`가 헤더 변경을 추적합니다. 두 파일의 규칙을 x86-64 개발 PC에서 따라가며 프레임버퍼와 교차 컴파일 설정까지 살펴봅니다.

**핵심 요약**

- `mkcore/config.mk`는 빌드 설정에 따라 도구와 출력 경로를 정하고, `mkcore/depend.mk`는 헤더가 바뀌면 영향을 받는 소스를 다시 컴파일하도록 합니다.
- Linux에서 `extk-1.2/`로 이동해 `make libex2`를 실행하면 `target-ar`와 `target-so`가 같은 소스를 별도 디렉터리에 컴파일해 정적·공유 라이브러리를 만듭니다.
- `CONF_X11=n`은 X11 헤더와 `-lX11`을 빼고, `CONF_SDK=MX8`은 AArch64 교차 툴체인과 SDK의 sysroot를 선택합니다.

**목차**

1. [빌드 파일 구성](#1-빌드-파일-구성)
2. [기본 빌드 설정](#2-기본-빌드-설정)
3. [config.mk 분석](#3-configmk-분석)
4. [depend.mk 분석](#4-dependmk-분석)
5. [빌드 과정 1: 최상위 make](#5-빌드-과정-1-최상위-make)
6. [빌드 과정 2: libex2 정적 라이브러리](#6-빌드-과정-2-libex2-정적-라이브러리-target-ar)
7. [빌드 과정 3: libex2 공유 라이브러리](#7-빌드-과정-3-libex2-공유-라이브러리-target-so)
8. [결과물과 부가 타깃](#8-결과물과-부가-타깃)
9. [다른 설정과의 차이](#9-다른-설정과의-차이)
10. [주의할 점](#10-주의할-점)

## 1. 빌드 파일 구성

Linux에서 `make libec2`를 실행하면 [core.mk](../../../libex2/core.mk)가 `libex2/excu/`의 콘솔용 소스에 `EX_CORE_ONLY`를 적용해 컴파일합니다. `make libex2`는 공통 소스를 GUI용으로 다시 컴파일하고 [exgl](../../../libex2/exgl/exgl.h)의 그래픽 연산과 [extk](../../../libex2/extk/)의 위젯 트리와 윈도우 처리를 포함합니다. 실행 파일마다 두 라이브러리 중 하나만 링크합니다. 콘솔 빌드 방법은 [appcore 04편](appcore-04.md)에서 확인하면 됩니다.

`extk-1.2/`에서 `make -C libex2`를 실행하면 두 라이브러리를 함께 빌드합니다. `libex2/exux/`의 표준 위젯과 빌더 런타임은 별도 타깃 `libexux`로 빌드합니다. 다음 표는 [config.mk](../../../mkcore/config.mk)의 헤더 검색 경로와 정적 링크 순서를 보여 줍니다. 시스템 라이브러리는 맨 뒤에 둡니다.

| 앱 | 공개 헤더 | 헤더 검색 옵션 | 정적 링크 순서 |
| --- | --- | --- | --- |
| `appcore` | [`<excu2.h>`](../../../libex2/excu/excu2.h) | `$(EXCU_INCS)` | `libec2` |
| `appdemo` | [`<extk2.h>`](../../../libex2/extk/extk2.h) | `$(EXTK_INCS)` | `libex2` |
| `appdemo2`, `apptetris`, `appcai` | [`<exux2.h>`](../../../libex2/exux/exux2.h) | `$(EXUX_INCS)` | `libexux` → `libex2` |
| `appkodi`, `extkbldr` | [`<exbuilder.h>`](../../../libex2/exux/exbuilder.h) | `$(EXUX_INCS)` | `libexux` → `libex2` |

```text
extk-1.2/
├── Makefile                 전체 빌드와 모듈 간 순서
├── mkcore/
│   ├── config.mk            툴체인, 빌드 구성, 출력 경로
│   ├── depend.mk            .o와 .d의 의존 관계
│   ├── cairo.mk             앱의 AppGl 컴파일과 Cairo 링크 옵션
│   └── renderer.mk          libexux를 사용하는 앱의 렌더러 선택
├── libex2/
│   ├── Makefile             콘솔과 UX 빌드 대상 선택
│   ├── core.mk              콘솔용 libec2 정적 라이브러리
│   ├── exgl.mk              이미지 코덱과 EXGL SIMD 설정
│   ├── profile.mk           C++과 이미지 코덱 설정 변경 추적
│   ├── target-ar/Makefile   UX용 libex2 정적 라이브러리
│   ├── target-so/Makefile   UX용 libex2 공유 라이브러리
│   └── exux/Makefile        libexux 공용 위젯, 텍스트 처리와 빌더 런타임
├── appdemo/Makefile         libex2 예제
├── appdemo2/Makefile        libexux와 libex2 예제
├── apptetris/Makefile       X11 전체 빌드에 포함되는 게임 앱
├── extkbldr/Makefile        별도로 빌드하는 호스트용 화면 편집기
├── out/                     빌드 결과
└── pkg/                     설치 결과
```

컴파일을 담당하는 Makefile은 앞에서 `TOPDIR`를 정하고 `$(TOPDIR)/mkcore/config.mk`를 읽습니다. `libex2/exux`와 `libex2/target-ar`에서는 모두 `TOPDIR := ../..`입니다. 그 뒤에 모듈별 소스 목록과 컴파일·링크 규칙을 두고 마지막에 `$(TOPDIR)/mkcore/depend.mk`를 읽습니다.

## 2. 기본 빌드 설정

Linux에서 이 글의 명령은 `extk-1.2/`에서 실행해주세요. `libex2`와 `libexux`는 모두 EXGL로 빌드합니다. Debian과 Ubuntu에서는 다음 개발 패키지를 준비해주세요.

```sh
sudo apt install build-essential pkg-config libx11-dev libpng-dev libjpeg-dev zlib1g-dev
```

기본 빌드에는 `libicu-dev`와 `libfreetype-dev`도 설치해주세요. `CONF_CAIRO=y`로 전체 빌드를 실행하면 `appdemo2`를 포함하므로 `libcairo2-dev`가 더 필요합니다. 먼저 X11용 `libex2`만 빌드해봅니다.

```sh
make -j"$(nproc)" CONF_X11=y libex2
```

| 변수 | 환경과 명령줄에서 생략한 경우 | 이 예제에서의 설정 |
| --- | --- | --- |
| `CONF_SDK` | 호스트 툴체인 | 지정하지 않습니다. |
| `CONF_X11` | 프레임버퍼(`_fb0`) | `y`를 명시해 X11(`_x11`)을 선택합니다. |
| `CONF_CAIRO` | `n`이면 EXGL을 사용하고 `y`이면 앱별 Cairo 기능을 켭니다. | `make libex2`의 결과에는 영향을 주지 않습니다. |
| `RELEASE_BUILD` | 일반 `all` 빌드는 디버그(`out/dbg`) | 기본값을 사용합니다. |

명령줄에서 지정한 변수는 GNU make가 하위 make에 전달합니다. `CONF_X11=y`를 최상위에서 지정하면 정적·공유 라이브러리가 같은 출력 방식을 사용합니다. 환경 변수나 SDK 스크립트가 남아 있다면 호스트 빌드에 영향을 줄 수 있으므로 별도 셸에서 작업해주세요.

## 3. config.mk 분석

### 3.1 SDK별 툴체인

`config.mk`의 앞부분은 `CONF_SDK` 값에 따라 교차 컴파일러를 정합니다.

| CONF_SDK | 대상 | 툴체인 | ARCH |
| --- | --- | --- | --- |
| MX6 | i.MX6 (Cortex-A9, NEON, hard-float) | Yocto kirkstone 5.15 | arm |
| MX8 | i.MX8 (Cortex-A53) | Yocto fslc 3.3 | aarch64 |
| MX9 | i.MX9 (ARMv8-A) | Yocto walnascar 6.12 | arm64 |
| ZYNQ | Zynq-7000 (Cortex-A9) | PetaLinux 2019.2 | arm |
| RPI4 / RPI5 | Cortex-A72 / A76 | `aarch64-linux-gnu-` + `/mnt/rpi4`, `/mnt/rpi5` sysroot | aarch64 |

각 블록은 `SDKTARGETSYSROOT`, CPU 옵션을 포함한 `SDKFLAGS`, 도구 이름의 접두사 `CCPREFIX`, `CC`, `CXX`와 `ARCH`를 정합니다. 예를 들어 `MX8`은 아래와 같이 SDK의 컴파일러와 헤더·라이브러리 경로를 지정합니다.

```makefile
CXX = $(CCPREFIX)g++ $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
CC = $(CCPREFIX)gcc $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
ARCH = aarch64
```

Windows의 MSYS2 MINGW64 셸에서 `make -C libex2 CONF_SDK=MSYS64`를 실행하면 `out/dbg/`에 `libec2_win32_x64.a`와 `libex2_win32_x64.a`를 만듭니다. 이 구성에서는 정적 라이브러리만 빌드합니다. 최상위 `make CONF_SDK=MSYS64`의 기본 대상과 명령은 [appcore의 Windows 빌드](appcore-04.md#2-windows에서-빌드하기)에서 확인하면 됩니다.

`CCPREFIX`가 있으면 정적 라이브러리 도구도 `AR := $(CCPREFIX)ar`로 맞춥니다. `CONF_SDK`가 비어 있고 환경에서도 컴파일러를 지정하지 않으면 GNU make 기본값인 `cc`와 `g++`를 사용합니다.

### 3.2 SDK에서 전달된 최적화 옵션

```makefile
ifneq ($(SDKTARGETSYSROOT),)
CXX := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CXX))
CPP := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CPP))
CC := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CC))
endif
```

`SDKTARGETSYSROOT`가 설정되어 있으면 컴파일러 명령에서 위 두 옵션을 제외합니다. 이후 모듈별 Makefile에서 디버그에는 `-O0 -g -D_FORTIFY_SOURCE=0`, 릴리스에는 `-O2 -D_FORTIFY_SOURCE=2`를 넣습니다.

### 3.3 출력 이름과 경로

`ARCH ?= $(shell uname -m)`는 `ARCH`를 아직 정하지 않았을 때만 호스트 값을 사용합니다. `MACH`는 `x86_64`이면 `_x64`, `i686`이면 `_x86`, `arm`이나 `armv7l`이면 `_arm`, `arm64`나 `aarch64`이면 `_a64`가 됩니다.

```makefile
CONF := $(if $(filter y,$(CONF_X11)),_x11,_fb0)
SRCDIR := $(shell pwd)
OUTDIR ?= $(TOPDIR)/out/$(if $(filter y,$(RELEASE_BUILD)),rel,dbg)
override OUTDIR := $(abspath $(OUTDIR))
TGTDIR := $(shell realpath --relative-to=$(TOPDIR) $(SRCDIR))
OBJDIR := $(OUTDIR)/$(TGTDIR)$(CONF)$(MACH)
PKGDIR := $(TOPDIR)/pkg/bin$(CONF)$(MACH)
```

Linux에서 `_x11`과 `_fb0`는 출력 방식을, `_x64`와 `_a64`는 아키텍처를 나타냅니다. `appdemo`의 EXGL 구성은 실행 파일과 앱 빌드 경로에 `_exgl`을 붙입니다. 다음 표는 x86-64용 X11 디버그 빌드에서 `out/dbg/`에 만드는 실행 파일 이름입니다.

| 앱과 그리기 설정 | 정적 링크(기본값) | 공유 링크(`LINK_LIBEX2_AR=n`) |
| --- | --- | --- |
| `appdemo CONF_CAIRO=n` | `appdemo_x11_x64_exgl_a.bin` | `appdemo_x11_x64_exgl.bin` |
| `appdemo CONF_CAIRO=y` | `appdemo_x11_x64_a.bin` | `appdemo_x11_x64.bin` |
| `appdemo2` | `appdemo2_x11_x64_a.bin` | `appdemo2_x11_x64.bin` |

`libex2/exux`의 Makefile은 `OBJDIR := $(TARGET)`으로 지정합니다. x86-64용 X11 디버그 빌드에서는 오브젝트를 `out/dbg/libexux_x11_x64/`에 두고 정적 라이브러리를 `out/dbg/libexux_x11_x64.a`로 만듭니다.

`OUTDIR`를 절대 경로로 바꾸면 직접 빌드할 때와 최상위에서 재귀 호출할 때 `.d`의 타깃 이름이 일치합니다.

`release` 타깃이나 `BUILD_VARIANT=release`, `VARIANT=release`를 지정하면 경로를 계산하기 전에 `RELEASE_BUILD=y`를 설정해 하위 make에도 전달합니다. `out/rel`과 `out/dbg`가 분리되므로 기본 경로에서 두 구성을 바꿀 때마다 정리할 필요는 없습니다. `PKGDIR`는 두 구성이 공유합니다.

### 3.4 OBJDIR 끝의 `/_`

두 Makefile은 `../excu`, `../exgl`, `../extk`에서 소스를 찾습니다. 예를 들어 `libex2/target-ar`와 `libex2/target-so`에서 본 위젯 소스 경로는 `../extk/exwidget.cpp`입니다. 두 Makefile은 `OBJDIR` 끝에 `/_`를 추가해 소스 경로의 `..`가 이 한 단계만 상쇄하도록 합니다.

```text
컴파일러에 전달하는 경로   out/dbg/libex2/target-ar_x11_x64/_/../extk/exwidget.o
파일이 저장되는 위치       out/dbg/libex2/target-ar_x11_x64/extk/exwidget.o
```

`/_`가 없으면 `..` 때문에 정적·공유 라이브러리의 오브젝트가 같은 디렉터리에 놓일 수 있습니다.

## 4. depend.mk 분석

소스가 같은데도 make가 다시 컴파일하는 이유는 `.d` 파일을 보면 알 수 있습니다.

```makefile
ifneq ($(MAKECMDGOALS),clean)
DEPFILES := $(CSRCS:%.c=$(OBJDIR)/%.d)
DEPFILES += $(CCSRCS:%.cc=$(OBJDIR)/%.d)
DEPFILES += $(CXXSRCS:%.cpp=$(OBJDIR)/%.d)
DEPFLAGS = -MT$@ -MMD -MP -MF $(OBJDIR)/$*.d
$(addprefix $(OBJDIR)/,$(CXXSRCS:%.cpp=%.o)): $(TOPDIR)/mkcore/config.mk
$(DEPFILES):
-include $(wildcard $(DEPFILES))
endif
```

| 옵션 또는 규칙 | 역할 |
| --- | --- |
| `-MT$@` | `.d` 안에 기록할 타깃을 실제 `.o` 경로로 지정합니다. |
| `-MMD` | 컴파일과 함께 의존성을 기록합니다. 컴파일러가 시스템 헤더로 분류한 파일은 제외합니다. |
| `-MP` | 헤더마다 빈 규칙을 만듭니다. 예전 `.d`에 삭제한 헤더가 남아 있어도 make가 그 단계에서 중단되지 않습니다. 소스에서 여전히 그 헤더를 포함하면 컴파일은 실패합니다. |
| `-MF $(OBJDIR)/$*.d` | 오브젝트 옆에 의존성 파일을 만듭니다. |
| `$(addprefix …)` | `mkcore/config.mk`가 바뀌면 `.cpp`에서 생성한 오브젝트를 다시 빌드합니다. |
| `-include $(wildcard …)` | 이미 있는 `.d`만 읽습니다. `clean` 단독 실행 시에는 건너뜁니다. |

[libex2/target-ar/Makefile](../../../libex2/target-ar/Makefile)의 컴파일 규칙은 다음과 같습니다.

```makefile
$(OBJDIR)/%.o: %.cpp
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@
```

첫 빌드 뒤 다음 명령으로 헤더 목록과 다음 빌드의 실행 계획을 확인해주세요.

```sh
head -n 8 out/dbg/libex2/target-ar_x11_x64/extk/exwidget.d
make -n CONF_X11=y libex2
```

앞에서 실행한 X11 디버그 빌드의 출력 폴더를 유지한 채 다음 세 명령을 차례로 실행해주세요. 첫 명령은 변경이 없을 때의 빌드 계획을 보여 줍니다. 이후 두 명령의 `-W`는 파일의 수정 시각을 바꾸지 않고 지정한 파일이 방금 바뀌었다고 가정합니다. `-n`을 함께 쓰면 어떤 소스를 다시 컴파일할지 명령 목록으로 확인할 수 있습니다.

```sh
make -C libex2/target-ar CONF_X11=y -n \
    -o check-cxx-profile -o exgl-check-mode
make -C libex2/target-ar CONF_X11=y -n \
    -o check-cxx-profile -o exgl-check-mode -W ../extk/exwidget.h
make -C libex2/target-ar CONF_X11=y -n \
    -o check-cxx-profile -o exgl-check-mode -W ../../mkcore/config.mk
```

직전 빌드와 컴파일 옵션이 같을 때만 이 방법으로 비교합니다. `-n`은 [C++ 설정](../../../libex2/profile.mk)과 [EXGL 설정](../../../libex2/exgl.mk)의 변경 여부를 각각 검사하는 셸 명령도 실행하지 않으므로 모든 소스의 컴파일 명령이 표시될 수 있습니다. 두 `-o` 옵션은 이번 비교에서만 이 검사 타깃을 건너뜁니다.

![변경이 없을 때 0개, exwidget.h 변경을 가정하면 10개, config.mk 변경을 가정하면 41개를 다시 컴파일합니다.](img/libex2-06-01-dependencies.svg)

2026년 12월 29일 Linux x86-64에서 X11 디버그 정적 라이브러리를 빌드한 뒤 `-c`가 있는 컴파일 명령만 세었습니다. 아카이브 갱신 명령은 제외했습니다. C++ 소스 41개 중 10개가 `exwidget.h`를 직접 또는 간접으로 읽습니다. [depend.mk](../../../mkcore/depend.mk)는 `config.mk`를 모든 C++ 오브젝트의 선행 조건으로 지정합니다. 같은 호스트 구성에서 2026년 12월 21일에는 31개 중 11개가 `exwidget.h`를 읽었습니다. 소스와 헤더 의존성이 바뀌면 재컴파일 대상도 달라집니다.

> 별도의 측정 기록에는 코어 소스가 28개였고, FreeType 헤더 갱신 뒤 `make -n`이 5개 파일의 재컴파일을 예고했다고 적혀 있습니다. 당시 측정 날짜는 기록되어 있지 않습니다. 재컴파일 대상은 실제로 바뀐 헤더와 빌드 환경에 따라 달라집니다.

## 5. 빌드 과정 1: 최상위 make

[최상위 Makefile](../../../Makefile)은 기본적으로 `libex2`, `libexux`와 EXGL 구성의 `appdemo`를 빌드합니다. 다음 그림은 `make CONF_X11=y CONF_CAIRO=y`로 전체 빌드를 실행할 때의 순서입니다.

![libex2의 정적·공유 라이브러리가 완성되면 appdemo와 libexux를 병렬로 만들 수 있고, libexux가 완성되면 appdemo2와 apptetris를 빌드합니다.](img/libex2-06-02-targets.svg)

```makefile
CONF_CAIRO ?= n
SUBGOALS := $(or $(filter all clean release install,$(MAKECMDGOALS)),all)
CLEAN_ONLY := $(if $(filter-out clean,$(SUBGOALS)),,y)
SUBDIRS := libex2 libexux appdemo
ifneq ($(filter y,$(CONF_CAIRO) $(CLEAN_ONLY)),)
SUBDIRS += appdemo2 $(if $(filter y,$(CONF_X11)),apptetris)
endif
all clean release install: $(SUBDIRS)
libex2: private LIB_OPTIONS := LIB_TARGETS=libex2
libexux: libex2
```

최상위 `libex2` 타깃은 [libex2/Makefile](../../../libex2/Makefile)에 `LIB_TARGETS=libex2`를 전달해 UX 구성만 선택합니다. Linux에서는 `target-ar`와 `target-so`가 정적·공유 라이브러리를 만듭니다. `-j`를 지정하면 두 빌드가 병렬로 진행됩니다. 전체 빌드에서 `appdemo`와 `libexux`는 두 파일이 모두 완성된 뒤에 시작합니다. 앱만 요청하면 앱의 Makefile이 링크에 필요한 파일을 준비합니다.

최상위 Makefile은 `$(patsubst libexux,libex2/exux,$@)`로 빌드 디렉터리를 정합니다. `libexux` 타깃은 [libex2/exux/Makefile](../../../libex2/exux/Makefile)을 실행합니다. 공용 위젯의 정적 라이브러리와 그 의존성만 빌드하려면 `extk-1.2/`에서 `make -C libex2/exux CONF_X11=y target-ar`를 실행하면 됩니다.

[appdemo](../../../appdemo/Makefile)는 `CONF_CAIRO=y`일 때만 [cairo.mk](../../../mkcore/cairo.mk)를 읽고 [appgl.cpp](../../../appcommon/appgl.cpp)를 컴파일해 Cairo를 링크합니다. [appdemo2](../../../appdemo2/Makefile)와 [apptetris](../../../apptetris/Makefile) 등 `libexux`를 사용하는 앱은 [renderer.mk](../../../mkcore/renderer.mk)에서 설정을 확인합니다. `n`이면 Cairo를 직접 링크하지 않습니다. `y`이면 `appdemo2`는 화면을 그릴 때, `apptetris`는 보드 배경과 격자를 그릴 때 Cairo를 사용합니다. 공용 위젯은 두 구성 모두 EXGL로 그립니다.

| `extk-1.2/`에서 실행할 명령 | 빌드 범위 |
| --- | --- |
| `make -C libex2 CONF_X11=y` | 콘솔용 `libec2`와 X11용 `libex2`를 함께 빌드합니다. |
| `make libec2` | 렌더러 없이 콘솔용 정적 라이브러리만 만듭니다. |
| `make CONF_X11=y libex2` | EXGL을 포함한 `libex2`의 정적·공유 라이브러리를 빌드합니다. |
| `make CONF_X11=y libexux` | `libex2`를 먼저 빌드한 뒤 `libex2/exux/`에서 `libexux`의 정적·공유 라이브러리를 만듭니다. |
| `make CONF_X11=y appdemo` | 앱이 링크할 `libex2`만 준비합니다. 기본값은 정적 링크이며 `LINK_LIBEX2_AR=n`이면 공유 링크입니다. |
| `make CONF_X11=y CONF_CAIRO=y appdemo` | 같은 `libex2`를 사용해 Cairo 구성의 `appdemo`를 빌드합니다. |
| `make -C appdemo CONF_X11=y both` | `appdemo`의 Cairo 구성과 EXGL 구성을 차례로 빌드합니다. |
| `make CONF_X11=y CONF_CAIRO=y` | `libex2`, `libexux`, Cairo 구성의 `appdemo`, `appdemo2`와 `apptetris`를 빌드합니다. |
| `make CONF_X11=n CONF_CAIRO=y` | 프레임버퍼용 두 라이브러리와 두 데모를 빌드합니다. |
| `make CONF_X11=y appdemo2` | 기본값으로 `libexux`와 `libex2`를 정적 링크합니다. `LINK_LIBEX2_AR=n`이면 두 라이브러리를 공유 링크합니다. |
| `make CONF_X11=y apptetris` | 단독으로 요청하면 두 라이브러리의 정적 버전과 EXGL을 사용합니다. |
| `make CONF_CAIRO=n CONF_X11=y appdemo2 apptetris` | 두 앱을 EXGL로 빌드합니다. `appdemo2`의 단독 빌드 기본값은 `y`입니다. |
| `make CONF_X11=y extkbldr` | 호스트용 편집기를 별도로 빌드합니다. 최상위 `all`과 `install`에는 포함되지 않습니다. |

전체 빌드에서는 `libexux`를 먼저 빌드한 뒤 `appdemo2`와 `apptetris`를 빌드합니다. 이렇게 순서를 정하면 각 모듈의 Makefile이 라이브러리 갱신 여부를 따로 확인해도 같은 라이브러리를 동시에 빌드하지 않습니다.

`make CONF_X11=y appdemo2`처럼 타깃이 하나일 때는 [appdemo2/Makefile](../../../appdemo2/Makefile)이 `LINK_LIBEX2_AR` 값에 따라 `target-ar` 또는 `target-so`를 요청합니다. `make CONF_X11=y libex2 appdemo2`는 최상위에서 `libex2`를 먼저 빌드합니다. `libexux`도 함께 요청하면 `appdemo2`는 `libexux` 빌드까지 기다립니다.

## 6. 빌드 과정 2: libex2 정적 라이브러리 (target-ar)

### 컴파일 옵션

| 옵션 | 출처 | 의미 |
| --- | --- | --- |
| `-MT… -MMD -MP -MF ….d` | depend.mk | 의존성 파일 생성 |
| `-Wall` | Makefile | 경고 |
| `-O0 -g -D_FORTIFY_SOURCE=0` | Makefile (디버그) | 최적화 없음, 디버그 정보 |
| `-D_DEBUG -DDPRINT` | Makefile | 디버그 코드와 로그 출력(`dprint`) 켜기. `exconfig.h`가 `_DEBUG`를 보고 `DEBUG`를 정의 |
| `-DCONF_X11` | Makefile (`CONF_X11=y`) | X11 코드 경로 (`ExApp::initX11`, `showWindow`의 X11 구현 등) |
| `-DLIBEX2 -DGTK3_CFLAGS -DLINUX -DWL_EGL_PLATFORM` | Makefile | 라이브러리 빌드 표시와 플랫폼 정의 |
| `-I/usr/include/X11` | Makefile (`-I$(SDKTARGETSYSROOT)/usr/include/...`) | sysroot가 비어 있으므로 호스트의 `/usr/include`를 가리킴 |
| `$(EXTK_INCS)` | mkcore/config.mk | `libex2/excu`, `libex2/exgl`, `libex2/extk`의 헤더 검색 경로 |
| `-I/usr/include/libpng16` | Makefile | 호스트의 libpng 헤더 검색 경로 |
| `-std=c++17` | Makefile | C++17 |

실제 컴파일 명령과 변수는 다음과 같이 확인할 수 있습니다. `-nB`는 모든 타깃이 갱신 대상이라고 가정해 명령을 출력하고 `-p`는 make의 변수와 규칙도 출력합니다.

```sh
make -nB CONF_X11=y libex2
make -C libex2/target-ar -pn CONF_X11=y |
    grep -E '^(CXX|OBJDIR|OUTDIR|PKGDIR|TARGET) (:=|=)'
```

### 아카이브

다음 규칙은 현재 오브젝트 전체를 임시 파일에 묶은 뒤 `libex2_x11_x64.a`로 교체합니다.

```makefile
$(TARGET): $(COBJS) $(CXXOBJS) ../extk/extk2.h Makefile
	$(RM) $@.tmp
	$(AR) rcs $@.tmp $(filter %.o,$^)
	mv -f $@.tmp $@
```

`$^`는 선행 조건 전체를 나타내고 `filter`는 그중 오브젝트만 고릅니다. 이 규칙을 실행하면 빌드에서 제외한 오브젝트가 아카이브에 남지 않습니다. 소스 파일만 삭제해 make가 변경을 감지하지 못했다면 그 구성을 정리하고 다시 빌드해주세요.

## 7. 빌드 과정 3: libex2 공유 라이브러리 (target-so)

`libex2/target-so/Makefile`은 같은 소스를 `-fPIC`로 따로 컴파일해 `out/dbg/libex2/target-so_x11_x64/`에 둡니다. `-shared`로 링크해 `out/dbg/libex2_x11_x64.so`를 만듭니다.

```makefile
CFLAGS = $(DFLAG) $(INCS) $(CPPFLAGS) -fPIC
SDFLAGS = $(LIBS) -shared
CXXFLAGS = $(CFLAGS) -std=c++17

$(TARGET): $(COBJS) $(CXXOBJS) ../extk/extk2.h Makefile
	$(CXX) $(filter %.o,$^) $(SDFLAGS) -o $@
```

`CONF_X11=y`이면 [공유 라이브러리의 Makefile](../../../libex2/target-so/Makefile)이 `LIBS`에 `-lX11`을 추가합니다. 아래 명령으로 `libX11.so.6` 의존성을 확인할 수 있습니다. X11용 `appdemo`도 [정적 링크와 공유 링크](appdemo-01.md#정적-링크와-공유-링크)에서 모두 `-lX11`을 지정합니다.

```sh
readelf -d out/dbg/libex2_x11_x64.so | grep libX11
```

## 8. 결과물과 부가 타깃

| `make CONF_X11=y libex2`의 결과 | 위치 |
| --- | --- |
| 정적 라이브러리 | `out/dbg/libex2_x11_x64.a` |
| 공유 라이브러리 | `out/dbg/libex2_x11_x64.so` |
| 정적 빌드의 `.o`와 `.d` | `out/dbg/libex2/target-ar_x11_x64/` |
| 공유 빌드의 `.o`와 `.d` | `out/dbg/libex2/target-so_x11_x64/` |

콘솔용 `libec2`와 UX용 `libex2`를 릴리스 구성으로 함께 설치하려면 Linux의 `extk-1.2/`에서 다음 명령을 실행합니다.

```sh
make -C libex2 CONF_X11=y RELEASE_BUILD=y install
```

`core.mk`는 `libec2_linux_x64.a`를 복사합니다. `target-ar`와 `target-so`는 `out/rel/`의 UX 라이브러리에서 `strip -d`로 디버그 정보를 제거한 뒤 복사합니다. 세 파일의 설치 경로는 `pkg/bin_x11_x64/`입니다. 위 명령에 `LIB_TARGETS=libex2`를 추가하면 UX 라이브러리 두 개만 설치합니다.

| 명령 | 적용 범위 |
| --- | --- |
| `make CONF_X11=y RELEASE_BUILD=y libex2` | 두 라이브러리를 `out/rel/`에 빌드합니다. 이 명령 자체는 `strip`을 호출하지 않습니다. |
| `make CONF_X11=y CONF_CAIRO=y release` | 전체 X11 구성을 릴리스로 빌드하고 각 모듈의 `strip`을 실행합니다. |
| `make CONF_X11=y CONF_CAIRO=y RELEASE_BUILD=y install` | 전체 X11 릴리스 구성을 모듈별 설치 규칙에 따라 복사합니다. `install`만으로는 릴리스가 선택되지 않습니다. |
| `make CONF_X11=y clean` | X11 디버그 빌드에서 `appdemo`의 두 구성과 `appdemo2`, `apptetris`까지 정리합니다. 릴리스 정리에는 `RELEASE_BUILD=y`를 추가해주세요. |

최상위에는 독립된 `strip` 타깃이 없습니다. 설치 폴더를 분리하려면 `PKGDIR="$PWD/pkg/release-x11"`처럼 명령줄에서 지정해주세요.

## 9. 다른 설정과의 차이

i.MX8용 SDK를 설치했다면 Linux의 별도 셸에서 `extk-1.2/`로 이동한 뒤 프레임버퍼용으로 교차 컴파일해보면 됩니다.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make -j"$(nproc)" CONF_SDK=MX8 CONF_X11=n libex2
file out/dbg/libex2_fb0_a64.so
```

`CONF_X11=n`을 지정하면 두 라이브러리의 컴파일 옵션에서 `-DCONF_X11`과 X11 헤더 경로가 빠집니다. `CONF_SDK=MX8`은 `ARCH=aarch64`와 `MACH=_a64`를 선택하고 두 Makefile이 `-DSTDCPP_EABI`를 추가합니다. 보드용 개발 헤더와 라이브러리는 SDK의 sysroot에 있어야 합니다.

`file`의 결과에서 공유 라이브러리의 아키텍처가 AArch64인지 확인하면 됩니다. 같은 설정으로 앱을 빌드하는 방법은 [i.MX8용 프레임버퍼 빌드](appdemo-01.md#imx8용-프레임버퍼-빌드)에서 확인하면 됩니다.

## 10. 주의할 점

| 확인할 항목 | 점검 방법 |
| --- | --- |
| SDK와 아키텍처 | `CONF_SDK`의 철자가 틀리면 SDK 규칙을 적용하지 않고 환경 또는 호스트 도구를 쓸 수 있습니다. `make -nB`로 컴파일러와 `--sysroot`를 확인하고 `file`로 공유 라이브러리의 아키텍처를 확인해주세요. |
| 경로 충돌 | `MX8`, `MX9`, `RPI4`, `RPI5`는 모두 `_a64`를 사용합니다. 다른 SDK나 컴파일 옵션으로 전환할 때는 `OUTDIR`를 분리해주세요. 직접 지정한 `OUTDIR`에는 `dbg`와 `rel`도 자동으로 붙지 않습니다. |
| 공개 타입 | 공개 타입의 메모리 배치가 바뀌면 영향받는 라이브러리와 앱을 같은 헤더와 설정으로 다시 빌드합니다. |
| 릴리스의 로그 | `libex2`는 릴리스에도 `-D_DEBUG -DDPRINT`를 유지합니다. `libexux`와 `appdemo2`는 디버그 구성에서만 이 두 옵션을 추가합니다. |

## 마치며

`make -nB`로 컴파일러와 출력 경로를 확인하고, `make -n -W`로 헤더가 바뀌면 어떤 소스를 다시 컴파일할지 미리 살펴볼 수 있습니다. 새 앱을 추가하거나 대상 보드를 바꿀 때도 같은 방법으로 빌드 설정을 점검하면 됩니다.

이것으로 libex2 편을 마칩니다. 다음 글부터는 `libex2`만으로 만든 appdemo 예제를 3편에 걸쳐 살펴봅니다. 지금까지 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/mkcore/`, `Makefile`, `libex2/target-ar/Makefile`, `libex2/target-so/Makefile`)
- [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)
- [[appdemo-01] extk appdemo 예제 사용법 (extk 1.2)](appdemo-01.md)
- 라이선스: MPL-2.0
