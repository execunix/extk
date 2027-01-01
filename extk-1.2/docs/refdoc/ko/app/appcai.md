# appcai

[앱 색인](README.md) · [API 색인](../api/README.md) · [채널 설정](#files) · [실행 예제](#examples) · [English](../../en/app/appcai.md)

`appcai`는 여러 영상을 격자로 보여 줍니다. 다른 칸을 선택해도 모든 영상이 계속 재생되고 소리만 선택한 채널로 바뀝니다. 윈도우를 열지 않고도 격자 전체를 PNG 한 장으로 저장할 수 있습니다.

## 구현 따라가기

| 코드 해설 | 주요 함수 |
| --- | --- |
| [01 · 격자 배치와 오디오 채널 선택](appcai-01.md) | `CameraView::setGeometry()` · `CameraView::select()` · `Monitor::select()` |

## Synopsis

```text
appcai [--config FILE] [--snapshot FILE.png]
appcai --help
```

## Description

처음에는 1280×720 화면에서 0번 채널이 선택됩니다. 기본 설정은 5열 5행이며 왼쪽 위부터 가로로 채널 번호를 매깁니다. 입력을 지정하지 않은 칸에는 `No source`를 표시합니다. 영상을 열거나 재생하지 못하면 그 칸에 `Unavailable`을 표시합니다.

다음 그림은 2열 2행에서 1번 채널을 선택한 예입니다. 다른 칸의 영상은 그대로 재생합니다.

![2열 2행 격자에서 CAM-1의 소리만 출력하는 구조](img/appcai.svg)

[원본 보기](img/appcai.svg)

## Options

| 옵션 | 동작 |
| --- | --- |
| `--config FILE` | 지정한 설정 파일을 읽습니다. 파일이 없거나 읽을 수 없으면 오류로 종료합니다. 생략하면 현재 디렉터리의 `caminfo.ini`를 찾고, 없으면 기본값을 사용합니다. |
| `--snapshot FILE.png` | 오디오를 끄고 윈도우 없이 격자 전체를 PNG로 저장한 뒤 종료합니다. |
| `--help`, `-h` | 사용법을 출력하고 종료합니다. |

캡처할 때는 현재 격자에 표시되는 채널 중 `URL`이 비어 있지 않은 채널의 첫 프레임을 기다립니다. 대기 시간은 대상 채널 전체를 합해 최대 5초입니다. 그 안에 한 채널이라도 첫 프레임이 도착하지 않으면 캡처에 실패합니다. 대상 채널이 없으면 빈 격자를 저장합니다.

## Controls

| 입력 | 동작 |
| --- | --- |
| 마우스 클릭 | 클릭한 칸을 선택합니다. |
| Tab, Shift+Tab | 다음 채널 또는 이전 채널을 선택합니다. |
| ←, → | 이전 채널 또는 다음 채널을 선택합니다. 양 끝에서는 반대쪽 끝으로 이동합니다. |
| ↑, ↓ | 같은 열에서 한 행씩 이동합니다. 첫 행과 마지막 행은 서로 이어집니다. |
| Home, End | 첫 채널 또는 마지막 채널을 선택합니다. |
| Esc, `Close` 버튼, 윈도우 닫기 | 앱을 종료합니다. |

## Environment

`CONF_CAIRO=y`(기본값)는 Cairo로, `CONF_CAIRO=n`은 EXGL로 영상을 합성합니다. 테두리와 채널 이름은 항상 EXGL로 그립니다. Linux와 MSYS2에서는 Make에 `CONF_CAIRO=n`을, Visual Studio에서는 MSBuild에 `/p:CONF_CAIRO=n`을 전달하면 앱에서 Cairo를 직접 링크하지 않습니다. 재생 기능은 별도로 선택하며 FFmpeg 등 외부 라이브러리가 Cairo를 불러올 수 있습니다.

Linux에서는 기본값 `CONF_X11=y`로 빌드한 뒤 `DISPLAY`로 지정한 X 서버에서 윈도우를 엽니다. `--snapshot`에는 X 서버가 필요하지 않습니다. `CONF_X11=n`으로 빌드하면 캡처만 지원합니다. Windows에서는 MSYS2 MINGW64의 [공용 빌드 설정](../../../../mkcore/extk-win32.mk)이나 Visual Studio 솔루션의 `appcai` 프로젝트를 사용합니다.

[Visual Studio 2022](../../../../build-vs2022/appcai/appcai.vcxproj)·[2026](../../../../build-vs2026/appcai/appcai.vcxproj)의 x64 빌드는 저장소 옆의 `external/`에서 FFmpeg 패키지를 찾습니다. [MSBuild 설정](../../../../mkcore/msvc/appcai-media.props)은 아래 두 경로 중 하나라도 있으면 재생 기능을 켜고 빌드 구성에 맞는 패키지만 사용합니다. MSVC 빌드는 WinMM으로 소리를 재생하므로 SDL2가 필요하지 않습니다.

| 구성 | 자동으로 찾는 패키지 경로(`extk-1.2/` 기준) |
| --- | --- |
| Debug | `../../external/ffmpeg-110526/bin/ffmpeg-d/` |
| Release | `../../external/ffmpeg-110526/bin/ffmpeg/` |

패키지의 `include/`에 헤더를, `bin/`에 임포트 라이브러리와 DLL을 둡니다. 빌드할 때 필요한 DLL을 실행 파일 옆에 복사합니다. MSBuild에서 `/p:AppcaiMediaDir=C:\sdk\ffmpeg`로 다른 패키지를 지정할 수 있습니다. 재생 기능이 켜져 있을 때 선택한 구성의 패키지나 필수 파일이 없으면 빌드를 중단합니다. 자동으로 찾은 패키지와 별도로 지정한 경로가 모두 없거나 `/p:AppcaiMedia=false`를 지정하면 재생 기능을 끕니다.

윈도우와 캡처에 사용할 글꼴은 환경 변수 `EX_FONT`에 파일 경로로 지정합니다. 생략하면 [ExRes::ensureDefaultFont()](../../../../libex2/exux/excore.cpp)가 `appdemo/res/font/NanumGothic.ttf`와 시스템 글꼴을 차례로 찾습니다.

Linux와 MSYS2의 GNU Make 빌드에서 재생하려면 FFmpeg 5.1 이상과 SDL2 2.0.16 이상이 필요합니다. [Makefile](../../../../appcai/Makefile)은 `pkg-config`로 `libavformat`, `libavcodec`, `libavutil`, `libswscale`, `libswresample`과 `sdl2`를 찾습니다.

| GNU Make 빌드 옵션 | 동작 |
| --- | --- |
| `APPCAI_MEDIA=auto` | 기본값입니다. 필요한 개발 패키지가 모두 있으면 재생 기능을 켭니다. |
| `APPCAI_MEDIA=y` | 필요한 패키지가 빠져 있으면 빌드를 중단합니다. |
| `APPCAI_MEDIA=n` | 재생 기능을 끕니다. |

재생 기능을 켜면 EXGL에서도 FFmpeg가 librsvg와 Pango를 거쳐 HarfBuzz를 불러올 수 있습니다.
대상 패키지의 [배포 의존성](../../../TEXT-DEPLOY.md)을 확인해주세요.

재생 기능을 끈 빌드에서도 빈 격자를 표시하거나 캡처하고 시험을 실행할 수 있습니다. 표시할 채널에 비어 있지 않은 `URL`을 지정하면 오류로 종료합니다.

## Files

`caminfo.ini`는 UTF-8로 작성합니다. 섹션 이름과 키는 대소문자를 구분하지 않습니다. 신뢰할 수 있는 로컬 설정 파일을 사용해주세요. 앱은 설정 파일을 다시 쓰지 않으며 오류 메시지에 입력 주소를 넣지 않습니다.

| 섹션 | 키 | 범위와 기본값 |
| --- | --- | --- |
| `[VIEW]` | `COL`, `ROW` | 열 수와 행 수입니다. 각각 1~5이며 기본값은 5입니다. |
| `[VIEW]` | `FPS` | 초당 화면 갱신 횟수입니다. 1~60이며 기본값은 50입니다. |
| `[CAM-0]`~`[CAM-24]` | `URL` | 동영상 파일 경로나 스트림 주소입니다. 기본값은 빈 문자열입니다. |

아래 설정을 사용하면 첫 행 왼쪽에 `left.mp4`, 오른쪽에 `right.mp4`를 표시하고 둘째 행은 비워 둡니다. 상대 경로는 실행한 디렉터리를 기준으로 합니다.

```ini
[VIEW]
COL=2
ROW=2
FPS=30

[CAM-0]
URL=left.mp4

[CAM-1]
URL=right.mp4
```

## Exit status

성공하면 0을 반환합니다. 잘못된 옵션이나 설정, 초기화 실패 또는 캡처 실패로 종료하면 0이 아닌 값을 반환합니다.

## Examples

Linux x86-64의 `extk-1.2/`에 위 설정을 `caminfo.ini`로 저장하고 영상 두 개를 준비해주세요. 재생 기능을 켜고 X11에서 실행합니다.

```sh
make -j8 APPCAI_MEDIA=y appcai
out/dbg/appcai_x11_x64_a.bin --config caminfo.ini
```

같은 디렉터리에서 화면 없이 캡처하고 시험을 실행합니다.

```sh
out/dbg/appcai_x11_x64_a.bin --config caminfo.ini --snapshot out/dbg/cameras.png
make -C appcai test
```

Windows에서는 MSYS2 MINGW64 셸의 `extk-1.2/`에서 실행합니다. 첫 번째 명령 대신 `make -C appcai -f win32.mk`를 사용할 수도 있습니다.

```sh
make CONF_SDK=MSYS64 -j8 appcai
out/dbg/appcai_win32_x64_a.exe --config caminfo.ini
make -C appcai CONF_SDK=MSYS64 test
```

Windows의 Visual Studio 2026 개발자 명령 프롬프트에서 `extk-1.2/`로 이동해 x64 Debug 구성을 빌드합니다. 위 설정과 영상 두 개를 준비한 뒤 격자를 PNG로 저장합니다.

```bat
msbuild build-vs2026\extk-1.2-vs2026.sln /t:appcai /p:Configuration=Debug /p:Platform=x64
build-vs2026\appcai\x64\Debug\appcai.exe --config caminfo.ini --snapshot grid.png
```

## See also

[appcai 빌드와 첫 실행](../../../../appcai/README.md) · [설정 읽기](../../../../appcai/src/env.cpp) · [ExHost](../api/ExHost.md) · [ExCanvas](../api/ExCanvas.md)
