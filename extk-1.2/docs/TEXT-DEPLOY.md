# Linux와 Windows에서 HarfBuzz 의존성 확인

[English](TEXT-DEPLOY.en.md)

`CONF_CAIRO`는 앱의 렌더러를 선택합니다.
EXGL에서도 외부 FreeType이나 미디어 라이브러리가 HarfBuzz를 불러올 수 있습니다.
배포할 실행 파일과 함께 제공하는 라이브러리를 모두 확인해주세요.
필요한 DLL을 지우거나 시스템 라이브러리를 교체하면 다른 프로그램도 실행하지 못할 수 있습니다.

## Linux

x86-64 Linux의 `extk-1.2/`에서 재생 기능을 끈 [appcai](../appcai/README.md)를 검사합니다.

```sh
make -C appcai CONF_X11=y CONF_CAIRO=n APPCAI_MEDIA=n
python3 -B tools/check-text-deps.py -v out/dbg/appcai_x11_x64_a.bin
```

`APPCAI_MEDIA=n`은 GNU Make에서 FFmpeg와 SDL2 재생 경로를 제외합니다.
재생이 필요하면 `APPCAI_MEDIA=y`로 빌드해 같은 검사를 반복해주세요.
FFmpeg 구성에 따라 `libavcodec → librsvg → libpangocairo → libharfbuzz`로 이어질 수 있습니다.
이 경우 FreeType만 바꿔도 미디어 쪽의 의존성은 남습니다.

기본 검사는 `-L`로 지정한 경로, ELF의 `RUNPATH` 또는 `RPATH`와 호스트의 `ldconfig` 캐시를
차례로 살펴봅니다.
다른 장치용 배포본이라면 `--isolated`로 호스트 캐시와 외부 경로를 제외하고
`-L`을 여러 번 써서 대상 라이브러리 디렉터리를 지정해주세요.

### 별도로 빌드한 FFmpeg로 로컬 파일 재생

`FFMPEG_SRC`에 `configure`가 있는 깨끗한 FFmpeg 릴리스 소스 디렉터리를 지정해주세요.
[빌드 스크립트](../tools/build-ffmpeg-no-hb.sh)는 새 경로에 공유 라이브러리 5개를 설치합니다.
파일 프로토콜과 일부 역다중화기와 디코더만 켭니다.
H.264와 AAC를 담은 MP4, VP8 또는 VP9을 담은 Matroska, Y4M, PPM 등을 읽습니다.
네트워크 스트림, 인코더, 글꼴 라이브러리와 SVG 지원은 끕니다.
SDL2 개발 패키지와 x86용 NASM을 준비하고 별도 셸에서 `extk-1.2/`로 이동해주세요.
NASM 없이 시험할 때는 스크립트 명령 끝에 `--disable-x86asm`을 추가합니다.
`pkg-config`가 새 경로를 출력하는지 확인한 뒤 두 렌더러를 시험합니다.

```sh
mkdir -p out
prefix="$PWD/out/ffmpeg-local"
bash tools/build-ffmpeg-no-hb.sh "$FFMPEG_SRC" "$prefix"
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export LD_LIBRARY_PATH="$prefix/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
pkg-config --variable=prefix libavcodec
for mode in n y; do
    dest="$PWD/out/camera-$mode"
    make -C appcai CONF_X11=y CONF_CAIRO="$mode" APPCAI_MEDIA=y OUTDIR="$dest" test
    python3 -B tools/check-text-deps.py -L "$prefix/lib" "$dest/appcai_x11_x64_a.bin"
done
```

appcai 시험은 Y4M 영상을 재생하고 PPM 입력을 PNG로 캡처합니다.
앱을 실행할 때도 이 라이브러리 디렉터리를 검색 경로에 포함해주세요.
배포 환경에서 사용할 입력 형식은 각각 따로 시험합니다.

## Windows

MSYS2 MINGW64에서 FreeType DLL이 HarfBuzz를 불러오면 별도 경로에 FreeType을 빌드할 수 있습니다.
`FT_SRC`에는 `configure`를 포함한 FreeType 릴리스 소스 디렉터리를 지정해주세요.
설치한 패키지와 같은 버전을 사용하고 Cairo 등과 아키텍처, ABI, 압축 형식 지원을 맞춰주세요.
[빌드 스크립트](../tools/build-freetype-no-hb.sh)는 새 디렉터리에만 설치하고
`--without-harfbuzz`로 설정한 결과와 DLL의 직접 의존성을 검사합니다.

[appdemo2의 도구와 패키지](../appdemo2/README.md)를 준비한 뒤 MSYS2 MINGW64 셸에서
`extk-1.2/`로 이동합니다.
빌드 전에 `pkg-config`가 새 경로를 출력하는지 확인해주세요.
다른 구성에서 생성한 파일이 없는 출력 경로를 사용합니다.

```sh
mkdir -p out
prefix="$PWD/out/ft-local"
bash tools/build-freetype-no-hb.sh "$FT_SRC" "$prefix"
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
pkg-config --variable=prefix freetype2
make -C appdemo2 -f win32.mk CONF_CAIRO=n OUTDIR="$PWD/out/nohb"
cp "$prefix/bin/libfreetype-6.dll" out/nohb/
python3 -B tools/check-text-deps.py -v -L /mingw64/bin out/nohb/appdemo2_win32_x64_a.exe
```

검사기는 실행 파일과 같은 디렉터리의 DLL을 먼저 찾고 그다음 `-L` 경로에서 찾습니다.
배포에 필요한 DLL을 실행 파일 옆에 모은 뒤 `-L /mingw64/bin`을 빼고 다시 검사해주세요.
Visual Studio 빌드는 프로젝트에 포함된 FreeType 설정을 사용합니다.
실제 MSVC 배포본의 실행 파일과 외부 DLL을 검사해주세요.

## 결과 해석

[검사기](../tools/check-text-deps.py)는 Python 3.9 이상과 GNU Binutils를 사용합니다.
검사 대상은 실행하지 않습니다.
`readelf`로 ELF 공유 라이브러리와 동적 심볼을, `objdump`로 PE 가져오기 목록을,
`nm`으로 정적 아카이브의 미정의 심볼을 확인합니다.
도구 경로는 `READELF`, `OBJDUMP`, `NM`으로 지정할 수 있습니다.

| 종료 상태 | 의미 |
| --- | --- |
| `0` | 검사한 범위에서 HarfBuzz 라이브러리나 `hb_` 심볼을 찾지 못했습니다. |
| `1` | HarfBuzz를 발견했습니다. 출력된 의존 경로를 확인해주세요. |
| `2` | 파일, 라이브러리 또는 분석 도구를 찾지 못했거나 형식을 읽지 못했습니다. |

이 검사는 운영체제의 로더를 모두 재현하지 않습니다.
Windows 시스템 구성 요소는 재귀 검사에서 제외합니다.
동적으로 불러오는 플러그인과 심볼이 제거된 정적 링크는 별도로 확인해주세요.
배포 환경에서 한글, 대체 글꼴, 미디어 재생 등 실제로 쓰는 기능도 시험합니다.
