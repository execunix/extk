# appcai

[English](README.en.md)

`appcai`는 [libex2](../libex2/extk/extk2.h)와 [libexux](../libex2/exux/exux2.h)로 만든
다채널 영상 모니터입니다.
최대 25개의 영상을 격자에 표시하고 선택한 채널의 소리만 재생합니다.
윈도우를 열지 않고 격자 전체를 PNG로 저장할 수도 있습니다.

각 채널을 표시하는 [CameraTile](src/view/wndmain.cpp)은 `ExXmlButton`을 상속합니다.
`ExEvent::Click` 처리기가 채널을 선택합니다.
영상이나 상태가 바뀌면 `update()`가 `damage()`를 호출합니다.
`paint()`는 EXGL로 테두리와 채널 이름을 그립니다.
영상은 기본값 `CONF_CAIRO=y`에서 Cairo로, `CONF_CAIRO=n`에서 EXGL로 합성합니다.
두 구성 모두 영상의 비율을 유지하고 타일 가운데에 표시합니다.

[한국어 설명서](../docs/refdoc/ko/app/appcai.md) ·
[English manual](../docs/refdoc/en/app/appcai.md) ·
[코드 해설 01편](../docs/refdoc/ko/app/appcai-01.md)

## 빌드와 첫 실행

이 문서의 빌드 명령은 `extk-1.2/`에서 실행합니다.
Linux x86-64에서는 [기본 빌드 환경](../../README.md#빌드-linux)을 준비한 뒤 다음 명령으로
X11용 앱을 빌드하고 실행합니다.

```sh
make -j8 appcai
out/dbg/appcai_x11_x64_a.bin
```

Windows에서는 MSYS2 MINGW64 셸을 열어주세요.
POSIX 스레드를 지원하는 C++17 컴파일러와 같은 환경의 개발 패키지를 사용합니다.
필요한 패키지는 [공용 빌드 설정](../mkcore/extk-win32.mk)에서 확인하면 됩니다.

```sh
make CONF_SDK=MSYS64 -j8 appcai
out/dbg/appcai_win32_x64_a.exe
```

Windows에서는 `make -C appcai -f win32.mk`로도 빌드할 수 있습니다.
현재 디렉터리에 `caminfo.ini`가 없으면 빈 5×5 격자가 나타납니다.
처음에는 0번 채널이 선택됩니다.
다른 칸을 클릭하거나 방향키, Tab, Shift+Tab, Home, End로 채널을 바꿔보면 됩니다.
Esc를 누르거나 윈도우를 닫으면 종료합니다.

Linux에서는 `make CONF_CAIRO=n appcai`로 EXGL을 선택합니다.
MSYS2에서는 `make -C appcai -f win32.mk CONF_CAIRO=n`을 실행합니다.
Visual Studio에서는 MSBuild에 `/p:CONF_CAIRO=n`을 전달합니다.
영상 합성 방식과 재생 기능은 따로 선택합니다.
EXGL 구성도 FFmpeg 등 외부 라이브러리를 통해 Cairo를 간접적으로 불러올 수 있습니다.

## 재생 기능

### Linux와 MSYS2에서 GNU Make로 빌드하기

GNU Make 빌드에서 재생하려면 FFmpeg 5.1 이상과 SDL2 2.0.16 이상의 개발 패키지가 필요합니다.
[Makefile](Makefile)은 `pkg-config`로 `libavformat`, `libavcodec`, `libavutil`, `libswscale`,
`libswresample`과 `sdl2`를 찾습니다.

Ubuntu 24.04에서 기본 빌드 환경에 재생 패키지를 추가하는 예입니다.

```sh
sudo apt install libavformat-dev libavcodec-dev libavutil-dev libswscale-dev \
    libswresample-dev libsdl2-dev
```

Windows의 MSYS2 MINGW64에서 공용 그래픽 패키지와 재생 패키지를 준비하는 예입니다.
이 구성에서는 `sdl2-compat`이 SDL2 API를 제공합니다.

```sh
pacman -S --needed mingw-w64-x86_64-{cairo,freetype,libjpeg-turbo,libpng,icu} \
    mingw-w64-x86_64-{ffmpeg,sdl2-compat}
```

| 빌드 옵션 | 동작 |
| --- | --- |
| `APPCAI_MEDIA=auto` | 기본값입니다. 필요한 패키지가 모두 있으면 재생 기능을 켭니다. |
| `APPCAI_MEDIA=y` | 재생 패키지가 빠져 있으면 빌드를 중단합니다. |
| `APPCAI_MEDIA=n` | 재생 기능을 끕니다. |

재생 기능을 켜면 EXGL에서도 FFmpeg가 librsvg와 Pango를 거쳐 HarfBuzz를 불러올 수 있습니다.
대상 패키지의 [배포 의존성](../docs/TEXT-DEPLOY.md)을 확인해주세요.

재생 기능을 꺼도 빈 격자를 표시하고 PNG로 저장할 수 있습니다.
이때 표시할 채널에 비어 있지 않은 `URL`을 지정하면 오류로 종료합니다.

### Visual Studio에서 빌드하기

[VS2022 솔루션](../build-vs2022/extk-1.2-vs2022.sln)이나
[VS2026 솔루션](../build-vs2026/extk-1.2-vs2026.sln)에서 `appcai`를 시작 프로젝트로
지정하고 x64로 빌드해주세요.
필요한 라이브러리도 함께 빌드합니다.
MSVC 빌드는 FFmpeg로 영상을 디코딩하고 Windows의 WinMM으로 소리를 재생합니다.
SDL2는 필요하지 않습니다.

저장소와 같은 상위 디렉터리에 `external/`을 둡니다.
[MSBuild 설정](../mkcore/msvc/appcai-media.props)은 아래 두 경로 중 하나라도 있으면
재생 기능을 켭니다.
빌드에는 선택한 구성의 패키지만 사용합니다.
아래 경로는 `extk-1.2/` 기준입니다.

| 구성 | 자동으로 찾는 x64 MSVC 패키지 |
| --- | --- |
| Debug | `../../external/ffmpeg-110526/bin/ffmpeg-d/` |
| Release | `../../external/ffmpeg-110526/bin/ffmpeg/` |

각 패키지의 `include/`에는 FFmpeg 헤더를, `bin/`에는 임포트 라이브러리(`.lib`)와 DLL을 둡니다.
예를 들어 Debug 빌드에서는 `ffmpeg-d/include/libavformat/avformat.h`와
`ffmpeg-d/bin/avformat.lib`를 사용합니다.
`avformat`, `avcodec`, `avutil`, `swscale`, `swresample`마다 버전 번호가 붙은 DLL을 하나씩
준비합니다.
빌드할 때 필요한 DLL을 `appcai.exe`와 같은 디렉터리에 복사합니다.

Visual Studio 2026 개발자 명령 프롬프트의 `extk-1.2/`에서 빌드하고 격자를 PNG로 저장합니다.

```bat
msbuild build-vs2026\extk-1.2-vs2026.sln /t:appcai /p:Configuration=Debug /p:Platform=x64
build-vs2026\appcai\x64\Debug\appcai.exe --snapshot grid.png
```

VS2022에서는 `build-vs2022\extk-1.2-vs2022.sln`을 빌드하고
`build-vs2022\appcai\x64\Debug\appcai.exe`를 실행합니다.
릴리스 빌드는 명령과 실행 경로의 `Debug`를 `Release`로 바꾸면 됩니다.

다른 패키지를 사용하려면 빌드 명령에 `/p:AppcaiMediaDir=C:\sdk\ffmpeg`처럼
`include/`와 `bin/`을 담은 디렉터리를 지정합니다.
패키지를 자동으로 찾지 못하고 경로도 지정하지 않으면 빈 격자 표시와 PNG 저장만 지원합니다.
재생 기능이 켜져 있을 때 선택한 구성의 패키지나 필수 파일이 없으면 빌드를 중단합니다.
재생 기능을 명시적으로 끄려면 `/p:AppcaiMedia=false`를 추가합니다.

## 두 채널 설정

다음 예제를 `extk-1.2/caminfo.ini`로 저장하고 `left.mp4`와 `right.mp4`를 같은 디렉터리에
준비해주세요.
신뢰할 수 있는 로컬 설정 파일을 사용하고 실제 접속 정보는 저장소에 올리지 않습니다.

```ini
[VIEW]
COL=2
ROW=1
FPS=30

[CAM-0]
URL=left.mp4

[CAM-1]
URL=right.mp4
```

재생 기능을 켜고 앱을 다시 실행하면 두 영상이 나란히 표시됩니다.
오디오가 있는 영상이라면 오른쪽 칸을 클릭했을 때 소리도 1번 채널로 바뀝니다.
영상을 열지 못하면 그 칸에 오류를 표시합니다.
앱은 설정 파일을 다시 쓰지 않습니다.

## 화면 없이 캡처하기

Linux x86-64에서 앞의 두 영상을 한 장의 PNG로 저장합니다.
이 명령은 `DISPLAY`를 사용하지 않으며 오디오를 재생하지 않습니다.

```sh
make -j8 APPCAI_MEDIA=y appcai
out/dbg/appcai_x11_x64_a.bin --config caminfo.ini --snapshot out/dbg/cameras.png
```

입력을 지정한 모든 칸에서 첫 프레임을 받을 때까지 최대 5초를 기다립니다.
하나라도 받지 못하면 캡처에 실패합니다.
설정을 생략하고 기본 파일도 없으면 빈 격자를 저장합니다.
`make CONF_X11=n appcai`로 빌드하면 캡처 전용 실행 파일
`out/dbg/appcai_fb0_x64_a.bin`을 만듭니다.

## 시험

Linux x86-64에서는 `make -C appcai test`를 실행합니다.
Windows의 MSYS2 MINGW64에서는 `make -C appcai CONF_SDK=MSYS64 test`를 실행합니다.
설정 파일을 읽고 격자를 조작하는 기능을 검사합니다.
재생 기능을 켠 빌드에서는 미디어 시험도 실행합니다.
