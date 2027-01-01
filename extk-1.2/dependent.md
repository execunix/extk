# extk 1.2 외부 의존성

앱을 빌드할 때는 툴킷과 렌더러에 맞춰 개발 패키지를 선택합니다.
배포할 때는 실행 파일이 직접 참조하는 라이브러리와 그 라이브러리가 불러오는
다른 라이브러리도 확인합니다.

[앱별 구성](#앱별-구성) · [개발 패키지](#빌드할-때-필요한-라이브러리) ·
[미디어 재생](#미디어-재생) · [배포 점검](#배포할-때-확인할-항목) ·
[빌드 설정과 배포 도구](#빌드-설정과-배포-도구)

## 앱별 구성

`CONF_CAIRO=n`은 EXGL을, `CONF_CAIRO=y`는 Cairo를 선택합니다.
기본값은 앱을 개별 빌드할 때 적용되며, 이미지 형식은 모두 켠 상태를 기준으로 합니다.

| 앱 | 툴킷 | 기본 렌더러 | 실행에 필요한 리소스와 선택 기능 |
| --- | --- | --- | --- |
| [appcore](appcore/Makefile) | libec2 | 해당 없음 | 콘솔에서 실행합니다. |
| [appdemo](appdemo/Makefile) | libex2 | EXGL | EXGL용 글꼴·이미지 팩 또는 Cairo용 원본 |
| [appdemo2](appdemo2/Makefile) | libexux, libex2 | Cairo | 나눔고딕 글꼴과 `S01051.PNG` |
| [apptetris](apptetris/Makefile) | libexux, libex2 | EXGL | 점수·버튼 표시용 글꼴 |
| [appcai](appcai/Makefile) | libexux, libex2 | Cairo | 격자 표시용 글꼴, 영상 재생용 FFmpeg |
| [appkodi](appkodi/Makefile) | libexux, libex2 | Cairo | 스킨 XML, 글꼴, 외부 플레이어 |
| [extkbldr](extkbldr/Makefile) | libexux, libex2 | Cairo | PDF 출력용 zlib, 프로젝트 빌드 도구 |

[libex2](libex2/Makefile)와 [libexux](libex2/exux/Makefile)는 Cairo를 직접 링크하지 않습니다.
Cairo를 선택한 앱이 [appgl.cpp](appcommon/appgl.cpp)를 컴파일하고 Cairo를 링크합니다.
`libexux`는 두 렌더러 모두에서 FreeType과 ICU를 사용합니다.

## 빌드할 때 필요한 라이브러리

Linux에서는 시스템 또는 대상 SDK의 헤더와 라이브러리를 사용합니다.
Visual Studio에서는 저장소에 포함된 외부 소스 6개를 정적 라이브러리로 빌드합니다.
표의 버전은 이 소스에만 적용됩니다.

| 라이브러리 | 사용 조건 | Debian·Ubuntu 개발 패키지 | Visual Studio 소스 또는 SDK |
| --- | --- | --- | --- |
| libpng | PNG 읽기·저장, 이미지 팩 생성 | `libpng-dev` | [libpng-1.6.37](libpng-1.6.37/) |
| zlib | PNG 압축·해제, [PDF 출력][pdf] | `zlib1g-dev` | [zlib-1.3.1](zlib-1.3.1/) |
| libjpeg | JPEG 읽기 | `libjpeg-dev` | [jpeg-7](jpeg-7/) |
| FreeType | 글꼴 처리와 팩 생성 | `libfreetype-dev` | [freetype-2.10.1](freetype-2.10.1/) |
| ICU | 문자 경계·정규화·양방향 배치·정규식 | `libicu-dev` | Windows SDK의 `icu.lib` |
| Cairo | `CONF_CAIRO=y` | `libcairo2-dev` | [cairo-1.16.0](cairo-1.16.0/) |
| pixman | Cairo의 픽셀 연산 | `libpixman-1-dev` | [pixman-0.40.0](pixman-0.40.0/) |
| Fontconfig | [Cairo 링크 설정](mkcore/cairo.mk) | `libfontconfig1-dev` | 사용하지 않습니다. |
| X11 | Linux에서 `CONF_X11=y` | `libx11-dev` | Win32를 사용합니다. |

Linux에서 [상위 Makefile](Makefile)의 기본 대상에는 `libexux`가 포함되므로
FreeType과 ICU가 필요합니다.
콘솔 전용 [libec2](libex2/core.mk)와 appcore는 위 그래픽·글꼴 라이브러리를 사용하지 않습니다.

| 빌드 환경 | 도구와 라이브러리 선택 |
| --- | --- |
| Linux 호스트 | C++17 컴파일러, GNU Make, `pkg-config`와 앱별 개발 패키지를 사용합니다. |
| i.MX8 | [대상 SDK](mkcore/config.mk)의 AArch64 라이브러리와 호스트용 팩 생성 도구를 구분합니다. |
| Visual Studio 2022·2026 | x64, [외부 ICU 선택][icu] 시 `ExtkUseExternalIcu=true` |
| MSYS2 MINGW64 | POSIX 스레드를 지원하는 MinGW-w64, 같은 환경의 `pkg-config` 패키지 |

### 이미지와 리소스 팩

| 설정 | 기본값 | 적용 범위와 외부 의존성 |
| --- | --- | --- |
| `CONF_IMM_BMP` | `y` | 내장 BMP 디코더를 사용합니다. |
| `CONF_IMM_PNG` | `y` | GNU Make의 libex2와 appdemo에서 libpng와 zlib를 연결합니다. |
| `CONF_IMM_JPEG` | `y` | GNU Make의 libex2와 appdemo에서 libjpeg를 연결합니다. |
| `CONF_IMM_GIF` | `y` | [내장 GIF 디코더][gif]가 첫 프레임을 읽습니다. |
| `CONF_IMM_TIFF` | `y` | [내장 TIFF 디코더][tiff]가 첫 페이지를 읽습니다. |
| `CONF_IMM_PACK` | `y` | appdemo의 EXGL 구성에서 원본 BMP·PNG 대신 `.images`를 읽습니다. |

appdemo의 EXGL 구성은 호스트에서 [exgl_bake](appdemo/tools/exgl_bake.cpp)로
글꼴 팩(`.fonts`)을 만듭니다.
호스트에는 FreeType이 필요하며, 이미지 팩도 만들면 libpng가 필요합니다.
GIF와 TIFF를 읽을 때는 giflib와 libtiff가 필요하지 않습니다.
대상에서 GIF·TIFF 디코더를 꺼도 호스트의 이미지 팩 생성 도구는 두 형식을 읽습니다.

[GNU Make 이미지 설정](libex2/exgl.mk)과 [Visual Studio 이미지 설정][image]은
적용 범위가 다릅니다.
Visual Studio의 [appdemo 설정][exgl]에서 PNG나 JPEG를 꺼도
libex2는 두 라이브러리 프로젝트를 참조합니다.
GNU Make에서도 libexux를 사용하는 앱은 정적 링크 명령에 libpng, libjpeg, zlib를
따로 지정합니다.

## 미디어 재생

| 대상 | 설정 | 필요한 라이브러리 또는 프로그램 |
| --- | --- | --- |
| appcai · Linux, MSYS2 | `APPCAI_MEDIA=auto` | FFmpeg와 SDL2 개발 패키지를 찾으면 재생을 켭니다. |
| appcai · Linux, MSYS2 | `APPCAI_MEDIA=y` 또는 `n` | `y`는 두 패키지 필수, `n`은 재생 끄기 |
| appcai · Visual Studio | `AppcaiMedia` | FFmpeg DLL 5개와 Windows의 WinMM을 사용합니다. |
| appkodi · Linux | [자동 선택][player] | `mpv` → `ffplay` → `gst-launch-1.0` |

appkodi는 미디어를 재생할 때만 외부 플레이어를 실행합니다.
사용자 명령을 지정할 수도 있습니다.
appcai는 재생 기능을 꺼도 빈 격자를 표시하고 PNG로 저장할 수 있습니다.

[appcai의 GNU Make 빌드](appcai/Makefile)는 `pkg-config`로 다음 최소 버전을 검사합니다.

| libavformat | libavcodec | libavutil | libswscale | libswresample | SDL2 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 59 | 59 | 57.28 | 6 | 4.7 | 2.0.16 |

### Windows 패키지 경로

[Visual Studio 2022](build-vs2022/extk-1.2-vs2022.sln)와
[Visual Studio 2026](build-vs2026/extk-1.2-vs2026.sln)은
[같은 FFmpeg 설정][media]을 사용합니다.
패키지 루트는 `extk-1.2/` 기준입니다.

| 구성 | 패키지 루트 | 루트 아래 헤더 | 루트 아래 임포트 라이브러리·DLL |
| --- | --- | --- | --- |
| Debug | `../../external/ffmpeg-110526/bin/ffmpeg-d/` | `include/` | `bin/` |
| Release | `../../external/ffmpeg-110526/bin/ffmpeg/` | `include/` | `bin/` |

기본 경로 중 하나라도 있으면 재생을 켜고 선택한 구성의 패키지를 검사합니다.
`/p:AppcaiMediaDir`로 패키지 루트를 지정하고 `/p:AppcaiMedia=false`로 재생을 끌 수 있습니다.
빌드할 때 각 FFmpeg 라이브러리에서 버전 번호가 붙은 DLL 하나를 실행 파일 옆에 복사합니다.

[MSYS2 MINGW64](mkcore/extk-win32.mk)는 `pkg-config`로 라이브러리를 찾습니다.
기본 대상은 appcore이며 GUI 앱은 [appdemo2](appdemo2/win32.mk),
[appcai](appcai/win32.mk), [extkbldr](extkbldr/win32.mk)의 `win32.mk`로 빌드합니다.

## 배포할 때 확인할 항목

### 설치 파일과 소스 SDK

`extk-1.2/`에서 실행하는 [GNU Make 명령](Makefile)의 기본 경로는 다음과 같습니다.
`make install`은 선택한 구성의 실행 파일, 라이브러리와 리소스를 설치합니다.
[libec2 소스 SDK](libex2/SDK.md)는 `make sdk-core`로 별도 생성합니다.

| 명령 | 대상 환경 | 기본 경로 |
| --- | --- | --- |
| `make install CONF_X11=y` | Linux x86-64, X11 | `pkg/bin_x11_x64/` |
| `make install CONF_X11=n` | Linux x86-64, fb0 | `pkg/bin_fb0_x64/` |
| `make install CONF_SDK=MX8 CONF_X11=n` | i.MX8, fb0 | `pkg/bin_fb0_a64/` |
| `make install CONF_SDK=MSYS64` | MSYS2 MINGW64, appcore | `pkg/bin_win32_x64/` |
| `make sdk-core` | Linux·Windows 공용 | `pkg/sdk/libec2.zip` |

`make install`의 설치 디렉터리는 `PKGDIR`로 지정합니다.
`make sdk-core`에 `OUTDIR`를 지정하면 그 디렉터리에 `libec2.zip`을 만듭니다.

### 실행에 필요한 파일

Linux의 appdemo와 appdemo2는 기본으로 툴킷을 정적으로 연결합니다.
`LINK_LIBEX2_AR=n`이면 공유 라이브러리를 사용합니다.

| 대상 | 확인 사항 |
| --- | --- |
| Linux 정적 링크 | `_a.bin`도 시스템 공유 라이브러리를 사용할 수 있습니다. |
| Linux 공유 링크 | appdemo는 libex2, appdemo2는 libex2와 libexux의 `.so`가 필요합니다. |
| appdemo | [리소스 설정](appdemo/src/res.cpp)에 따라 팩 또는 원본을 배포합니다. |
| appkodi | [기본 스킨][skin]은 [아이콘 글꼴][icons]이 없으면 홈·뒤로 가기 버튼에 문자를 씁니다. |
| HarfBuzz | 툴킷은 직접 링크하지 않습니다. FreeType이나 FFmpeg가 불러올 수 있습니다. |

### Linux 실행 파일의 직접·간접 의존성

아래 값은 Ubuntu 24.04 x86-64에서 GCC 13.3으로 릴리스 빌드한 결과입니다.
`CONF_X11=n`으로 fb0를 선택하고 툴킷을 정적으로 연결했습니다.
각 칸은 공유 라이브러리 개수를 **직접 참조 / 직접·간접 참조 합계**로 표시합니다.
ELF의 `DT_NEEDED`를 따라 같은 라이브러리는 한 번만 셌습니다.
동적 로더, 기본 런타임(`libc`, `libm`, `libstdc++`, `libgcc_s`, `libpthread`, `libdl`, `librt`)과
별도 실행 프로그램은 제외했습니다.

| 앱과 재생 구성 | EXGL에서 직접 참조하는 라이브러리 | EXGL | Cairo |
| --- | --- | ---: | ---: |
| appdemo | libpng, libjpeg | 2 / 3 | 4 / 21 |
| appdemo2, apptetris, appkodi 각각 | libpng, libjpeg, FreeType, ICU uc | 4 / 9 | 5 / 23 |
| extkbldr | libpng, libjpeg, zlib, FreeType, ICU uc·i18n | 6 / 10 | 7 / 24 |
| appcai · 재생 끔 | libpng, libjpeg, FreeType, ICU uc | 4 / 9 | 5 / 23 |
| appcai · 로컬 재생용 FFmpeg 6.1.2 | 재생을 끈 구성에 FFmpeg 5개와 SDL2 추가 | 10 / 60 | 11 / 65 |
| appcai · Ubuntu FFmpeg 6.1.1 | 재생을 끈 구성에 FFmpeg 5개와 SDL2 추가 | 10 / 154 | 11 / 154 |

appdemo의 EXGL 빌드에서 `CONF_IMM_PACK=y`를 유지하고 `CONF_IMM_PNG=n`과
`CONF_IMM_JPEG=n`을 함께 지정하면 실행 파일에는 기본 런타임만 남습니다.
호스트에서 팩을 만들 때는 여전히 FreeType과 libpng가 필요합니다.

appcai의 두 재생 구성은 같은 실행 파일에서 FFmpeg 공유 라이브러리의 검색 경로만
바꿔 비교했습니다.
Ubuntu 패키지에서는 `libavcodec → librsvg → libpangocairo → libharfbuzz`로 연결됩니다.
[로컬 재생용 FFmpeg][ffmpeg]는 네트워크 입력을 지원하지 않습니다.
대상 환경의 실제 경로는 [배포 검사 안내](docs/TEXT-DEPLOY.md)에서 확인하면 됩니다.

## 빌드 설정과 배포 도구

### GNU Make

[mkcore/](mkcore/)의 공통 설정을 각 앱과 라이브러리의 Makefile에서 불러옵니다.
툴체인과 출력 경로는 `config.mk`에서 정하고, 소스와 컴파일 옵션이 바뀌면
`depend.mk`의 규칙에 따라 필요한 파일을 다시 빌드합니다.

| 파일 | 적용 대상 | 역할 |
| --- | --- | --- |
| [config.mk](mkcore/config.mk) | 앱·라이브러리 | SDK, 컴파일러, 화면 구성과 출력 경로 설정 |
| [depend.mk](mkcore/depend.mk) | 앱·라이브러리 | 헤더·옵션 변경 추적과 GUI의 ABI 정보 관리 |
| [renderer.mk](mkcore/renderer.mk) | libexux 사용 앱 | 렌더러 선택과 FreeType·ICU 링크 설정 |
| [cairo.mk](mkcore/cairo.mk) | Cairo 사용 앱 | `appgl.cpp` 컴파일과 Cairo 링크 설정 |
| [extk-win32.mk](mkcore/extk-win32.mk) | MSYS2 GUI 앱 | 패키지 검색과 툴킷 정적 링크 설정 |

appdemo2, apptetris, appcai, appkodi, extkbldr는 `renderer.mk`에서 `CONF_CAIRO`를 확인합니다.
`y`이면 `cairo.mk`를 불러오고, `n`이면 EXGL을 사용합니다.
libex2만 사용하는 [appdemo](appdemo/Makefile)는 `y`일 때 `cairo.mk`를 직접 불러옵니다.

### Visual Studio

Visual Studio 2022와 2026의 프로젝트는 [mkcore/msvc/](mkcore/msvc/)의 설정을 공유합니다.
아래 표의 위젯 앱은 appdemo2, apptetris, appcai, extkbldr입니다.
appdemo는 각 버전의 프로젝트 파일에서 Cairo 링크를 직접 설정합니다.

| 파일 | 적용 대상 | 역할 |
| --- | --- | --- |
| [core-project.props][core] | libec2, appcore | 콘솔용 소스 목록, `EX_CORE_ONLY`와 Winsock 설정 |
| [extk-cairo.props][cairo] | 위젯 앱 | `CONF_CAIRO` 검사와 Cairo·pixman 링크 설정 |
| [extk-text.props][icu] | libexux, 위젯 앱 | Windows SDK ICU 또는 외부 ICU 선택과 RTTI 설정 |
| [extk-image.props][image] | libex2, appdemo | GIF·TIFF 내장 디코더 사용 여부 설정 |
| [exgl.props][exgl] | appdemo의 EXGL 구성 | 이미지 팩, BMP·PNG·JPEG, RTTI와 예외 처리 설정 |
| [exgl-project.props][baker] | exgl_bake | 팩 생성 도구의 소스와 FreeType·libpng·zlib 설정 |
| [exgl-packs.targets][packs] | appdemo | EXGL 빌드 후 리소스 팩 생성과 Clean 시 삭제 |
| [appcai-media.props][media] | appcai | FFmpeg 패키지 검사, WinMM 링크와 DLL 복사 |

### 빌드 검사와 디버깅

| 파일 | 역할 |
| --- | --- |
| [test-build.sh](mkcore/test-build.sh) | 옵션 전환, 소스 삭제와 `.abi` 파일 복구를 시험합니다. |
| [outdir.sh](mkcore/outdir.sh) | `OUTDIR`와 빌드 구성에 따라 실행 파일이 있는 경로를 찾습니다. |
| [deploy.sh](mkcore/deploy.sh) | 로컬 또는 원격 장치에 파일을 복사하고 `gdbserver`를 시작합니다. |

[VS Code 디버그 설정](.vscode/launch.json)에서 `deploy.sh`를 실행하면
`outdir.sh`로 빌드 결과를 찾습니다.
원격 장치에는 SSH와 SCP를 사용합니다.
appdemo2를 공유 링크로 빌드했다면 `DEPLOY_FILES`에 libexux의 `.so` 경로도 지정합니다.

### HarfBuzz 의존성 검사와 별도 빌드

[tools/](tools/)의 도구는 배포할 라이브러리를 검사하거나 별도로 빌드할 때만 사용합니다.
한영 안내서에는 Linux와 Windows에서 검사할 파일과 결과를 해석하는 방법이 나옵니다.

| 파일 | 용도 |
| --- | --- |
| [check-text-deps.py][checker] | 실행 파일·공유 라이브러리·정적 아카이브에서 HarfBuzz 참조 검사 |
| [build-freetype-no-hb.sh][ft] | HarfBuzz를 제외한 FreeType 공유 라이브러리 빌드 |
| [build-ffmpeg-no-hb.sh][ffmpeg] | appcai의 로컬 파일 재생용 FFmpeg 공유 라이브러리 5개 빌드 |
| [TEXT-DEPLOY.md](docs/TEXT-DEPLOY.md) | 배포 검사와 별도 빌드 안내서 한국어판 |
| [TEXT-DEPLOY.en.md](docs/TEXT-DEPLOY.en.md) | 배포 검사와 별도 빌드 안내서 영어판 |

[pdf]: extkbldr/src/textprint.cpp
[core]: mkcore/msvc/core-project.props
[cairo]: mkcore/msvc/extk-cairo.props
[icu]: mkcore/msvc/extk-text.props
[image]: mkcore/msvc/extk-image.props
[exgl]: mkcore/msvc/exgl.props
[baker]: mkcore/msvc/exgl-project.props
[packs]: mkcore/msvc/exgl-packs.targets
[media]: mkcore/msvc/appcai-media.props
[checker]: tools/check-text-deps.py
[ft]: tools/build-freetype-no-hb.sh
[ffmpeg]: tools/build-ffmpeg-no-hb.sh
[gif]: libex2/extk/exim-io-gif.cpp
[tiff]: libex2/extk/exim-io-tiff.cpp
[player]: appkodi/src/player.cpp
[skin]: appkodi/skin/home.xml
[icons]: freetype-2.10.1/docs/reference/site/assets/fonts/specimen/MaterialIcons-Regular.ttf
