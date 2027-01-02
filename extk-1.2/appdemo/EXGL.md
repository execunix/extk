# appdemo CPU 렌더러 선택

[English](EXGL.en.md)

Linux의 `make appdemo`와 Visual Studio의 appdemo 프로젝트는 EXGL을 기본으로 사용합니다.
Linux의 `extk-1.2/`에서 `make appdemo CONF_CAIRO=n`은 EXGL 구성을,
`make appdemo CONF_CAIRO=y`는 Cairo 구성을 빌드합니다.
`make -C appdemo both`는 두 구성을 차례로 빌드합니다.
두 구성을 함께 설치하려면 `make -C appdemo both install`을,
두 구성의 산출물을 정리하려면 `make -C appdemo both clean`을 실행해주세요.
Visual Studio 2022·2026의 MSBuild에서도 `CONF_CAIRO`를 사용합니다.
`/p:CONF_CAIRO=n`(기본값)은 EXGL을, `/p:CONF_CAIRO=y`는 Cairo를 선택합니다.
EXGL은 CPU로 ARGB32 픽셀을 직접 그리며 OpenGL 컨텍스트가 필요하지 않습니다.
두 구성은 [비트맵 연산](../libex2/exgl/exglbitmap.cpp)을 공유합니다.

## 빌드와 실행

x86-64 Linux에서 `extk-1.2/`로 이동해 두 구성을 빌드합니다.
EXGL 구성은 앱 오브젝트 디렉터리와 실행 파일 이름에 `_exgl`을 붙입니다.
두 구성은 같은 `libex2`를 사용하며 같은 출력 디렉터리에 보관할 수 있습니다.
GNU Make의 `CONF_CAIRO`는 앱의 그리기 코드와 링크할 외부 라이브러리를 선택합니다.
직접 컴파일할 때는 `CONF_CAIRO`를 생략하거나 `-DCONF_CAIRO=0`으로 지정하면 EXGL을 사용합니다.
Cairo를 사용하려면 `-DCONF_CAIRO=1`을 지정합니다.

```bash
out="$PWD/out/rel"
for mode in n y; do
    make -j6 -C appdemo both RELEASE_BUILD=y CONF_X11="$mode" OUTDIR="$out" \
        CONF_IMM_PNG=y CONF_IMM_JPEG=y CONF_IMM_GIF=y CONF_IMM_TIFF=y
done
# X11, x86-64
(cd appdemo && "$out/appdemo_x11_x64_exgl_a.bin")
```

위 명령은 디코더 비교를 위해 두 렌더러와 PNG·JPEG·GIF·TIFF 디코더를 모두 켭니다.
`CONF_X11=n`은 프레임버퍼용 빌드입니다.
화면을 표시하려면 실제 fb0 장치가 필요합니다.
공유 링크는 `LINK_LIBEX2_AR=n`을 지정하고 장치의 라이브러리 검색 경로를 설정합니다.

## 기본 구성과 배포

Linux에서 `extk-1.2/`를 기준으로 `make appdemo CONF_X11=y`를 실행하면 EXGL만 빌드합니다.
빌드 호스트에 C++17 컴파일러, pkg-config, FreeType과 libpng가 필요합니다.
SDK가 `PKG_CONFIG_SYSROOT_DIR`을 설정하면 팩 생성기는 SDK 검색 경로를 빼고
호스트의 `/usr/bin/pkg-config`를 사용합니다.
호스트 도구를 직접 선택하려면 `HOSTCXX`와 `HOST_PKG_CONFIG`를 지정합니다.
Visual Studio에서는 `exgl_bake` 프로젝트가 저장소의 라이브러리로 생성기를 빌드합니다.

| 옵션 | EXGL 기본값 | 동작 |
| --- | --- | --- |
| `CONF_RTTI`, `CONF_EXCEPTIONS` | `y` | 앱과 라이브러리의 설정을 맞춥니다. |
| `CONF_IMM_PACK` | `y` | 빌드 호스트에서 BMP와 PNG를 하나의 픽셀 팩으로 변환합니다. |
| `CONF_IMM_BMP` | `y` | BMP 읽기입니다. 팩이 있으면 끌 수 있습니다. |
| `CONF_IMM_PNG` | `y` | PNG 읽기와 쓰기입니다. |
| `CONF_IMM_JPEG` | `y` | JPEG 읽기입니다. |
| `CONF_IMM_GIF` | `y` | GIF87a·GIF89a의 첫 프레임만 읽습니다. |
| `CONF_IMM_TIFF` | `y` | Classic TIFF(`.tif`, `.tiff`)의 첫 페이지만 읽습니다. |

EXGL과 Cairo에서 [GIF](../libex2/extk/exim-io-gif.cpp)와
[TIFF](../libex2/extk/exim-io-tiff.cpp) 디코더를 각각 선택할 수 있습니다.
실행 대상에서 제외하려면 GNU Make에 `CONF_IMM_GIF=n` 또는 `CONF_IMM_TIFF=n`을,
MSBuild에 `/p:CONF_IMM_GIF=n` 또는 `/p:CONF_IMM_TIFF=n`을 지정합니다.
호스트의 `exgl_bake`는 설정과 관계없이 GIF 첫 프레임과 TIFF 첫 페이지를 `XGI1` 팩에 넣습니다.
기본 팩은 BMP와 PNG 배경 두 장을 사용합니다.

`CONF_CAIRO=y`에서는 앱이 원본 BMP·PNG 파일을 직접 읽으므로 두 디코더가 필요합니다.
Linux의 `extk-1.2/`에서 `make -C appdemo install CONF_CAIRO=y`를 실행하면 설치 디렉터리의
`res/font/`에 글꼴 4개를, `res/img/`에 `S01090.bmp`와 `S01051.PNG`를 복사합니다.

EXGL에서 이미지 팩을 끈 경우에도 원본 두 장과 두 디코더가 필요합니다.
`make -C appdemo install CONF_CAIRO=n CONF_IMM_PACK=n`은 실행 파일과 글꼴 팩만 설치합니다.
앱을 실행할 디렉터리의 `res/img/`에 `S01090.bmp`와 `S01051.PNG`를 함께 배포해주세요.

Visual Studio에서 EXGL 옵션을 전달할 때는 `/p:CONF_IMM_PNG=y` 형식을 사용합니다.

기본 EXGL 구성에서는 실행 파일 옆에 `.fonts`와 `.images`를 함께 배포합니다.
Linux에서는 실행 파일명에서 `_a.bin` 또는 `.bin`을 뺀 이름에 각 확장자를 붙입니다.
Windows에서는 `appdemo.exe`, `appdemo.fonts`와 `appdemo.images`를 함께 둡니다.
`EXGL_FONTS`와 `EXGL_IMAGES`로 각 파일의 경로를 지정할 수 있습니다.
기본 EXGL 구성은 빌드 호스트에서만 원본 TTF와 배경 파일을 읽습니다.

[이미지 생성기](tools/exgl_images.cpp)는 `ExImage::load()`로 두 배경을 읽습니다.
알파를 미리 곱한 ARGB32 픽셀을 그대로 팩에 저장합니다.
[로더](../libex2/exgl/exglpack.cpp)는 초기화 중에 크기와 체크섬을 검사합니다.
파일을 읽지 못하거나 잘못된 팩을 만나면 초기화가 실패합니다.

## 이미지 합성 경로

[비트맵 함수](../libex2/exgl/exgl.h)로 반투명 색상을 직접 쓸 때는
[`ExImage::premultiplyArgb()`](../docs/refdoc/ko/api/ExImage.md#premultiplyargb)로
일반 ARGB 값을 한 번 변환합니다.
반면 `setSourceRgba()`와 그라데이션 색상 지점에는 알파를 곱하기 전의 값을 전달합니다.

[그라데이션과 글리프](../libex2/exgl/exglraster.cpp)는 원본의 각 색 성분이 알파 이하이면
`exglOverPremultiplied()`로 합성합니다.
그라데이션은 색상 표를 만들 때 이 조건을 충족하며 단색 글리프는 마스크마다 확인합니다.
알파만 따로 바꿀 수 있는 이미지에는 채널별 합을 255로 제한하는 연산을 유지합니다.

`EXGL_SIMD`로 두 구성의 [공통 픽셀 연산](../libex2/exgl/exglblend.h)을 선택합니다.
이 설정은 Cairo 라이브러리 자체의 연산에는 영향을 주지 않습니다.

| 값 | 선택 기준 |
|---|---|
| `auto` | 기본값입니다. 빌드 대상에서 NEON, SSE2, 일반 C++ 순으로 선택합니다. |
| `scalar` | 명시적 SIMD 코드를 제외합니다. 컴파일러의 자동 벡터화는 허용합니다. |
| `packed` | 64비트 정수에 두 픽셀을 담아 처리하는 일반 C++입니다. 32비트 대상은 `scalar`로 동작합니다. |
| `neon` | ARM NEON 코드가 필요합니다. 지원하지 않는 컴파일 옵션이면 오류로 중단합니다. |

`packed`는 자동 벡터화가 어려운 64비트 대상에서 시험하는 옵션입니다.
연속된 두 ARGB32 픽셀을 64비트 정수로 읽고 네 개의 16비트 구간에서 채널별 곱셈과 반올림을
처리합니다.
원본의 픽셀별 알파가 다르면 대상의 가중치를 각각 구합니다.
불투명 원본의 75%와 128/255, 전체 불투명도 255, 가로 보간은 기존 경로를 유지합니다.
조회표나 별도 이미지가 필요하지 않습니다.
자동 벡터화가 잘 되는 대상에서는 `scalar`가 더 빠를 수 있으므로 `auto`는 기존 선택 순서를
유지합니다.

런타임 CPU 검출은 하지 않습니다.
ARMv7은 NEON을 지원하는 프로세서에 맞춰 SDK의 `-mfpu=neon`과 ABI를 확인합니다.
AArch64도 툴체인의 NEON 지원을 확인합니다.
모드를 바꾸면 코어의 `exglraster.o`와 `exglbitmap.o`를 다시 빌드합니다.
파일명에는 모두 `_exgl`이 붙으므로 두 결과를 보관할 때는 서로 다른 `OUTDIR`를 지정합니다.

- 이미지는 각 색 채널에 알파를 미리 곱한 ARGB32 형식입니다.
  원본과 대상의 메모리 영역을 분리합니다.
  읽기 전용 이미지 등록 시 모든 픽셀이 불투명한지 한 번 검사합니다.
- 불투명한 원본의 75% 및 50% 합성은 8비트 가중치 191과 128에 맞춰 곱셈을 줄입니다.
  반 픽셀 이동은 이웃한 두 샘플의 가중치 128과 127을 적용합니다.
  양쪽 경계 밖의 색은 투명으로 취급하며 각 항을 기존과 같은 순서로 반올림합니다.
- 다른 알파값과 픽셀별 알파도 지원합니다.
  행 단위 연산은 기존 버퍼를 바로 갱신합니다.
  별도 힙 버퍼, 지연 초기화, 프레임별 캐시를 사용하지 않습니다.

Linux에서 앱을 시작할 때 `APPDEMO_BG_ALPHA=173`을 지정하면 기본 배경 이미지 위에 `wgtBkgd`가
173/255의 불투명도로 그려집니다.
`initRes()`에서 한 번 읽습니다.
기본 불투명도는 75%입니다.
입력값이 0~255 범위의 십진 정수가 아니면 진단 메시지를 출력하고 기본값을 씁니다.
이 설정은 이동 중인 백버퍼의 불투명도(75%)에는 영향을 주지 않습니다.

```bash
(cd appdemo && APPDEMO_BG_ALPHA=173 "$out/appdemo_x11_x64_exgl_a.bin")
```

## 초기화와 용량

- `tools/exgl_bake.cpp`가 빌드할 때 NanumGothic 12px, NanumGothicBold 16·18px A8 비트맵과 글자 간격
  정보를 생성합니다.
  기본 문자는 인쇄 가능 ASCII 95자와 ‘세계로한글콜백’ 7자입니다.
  다른 글자는 물음표로 대체하고 글꼴별로 준비된 가장 가까운 크기를 사용합니다.
- 배포 시 글꼴과 이미지의 권리·고지 조건을 별도로 확인합니다.
- 글꼴에 문자를 추가하려면 앞서 X11용으로 빌드한 생성기를 사용합니다.

```bash
"$out/appdemo_x11_x64_exgl/tools/exgl_bake" appdemo/res "$out/custom.fonts" "설정 화면 확인 취소"
(cd appdemo && EXGL_FONTS="$out/custom.fonts" "$out/appdemo_x11_x64_exgl_a.bin")
```

- `initRes()`가 팩을 검사하고 이미지를 불러옵니다.
  팩을 검사하거나 이미지를 불러오지 못하면 앱은 메인 루프에 들어가기 전에 종료합니다.
  `ExImage::markReadOnly()`로 등록한 이미지는 `clear()` 전까지 수정하지 않습니다.
  그리기 스레드를 종료하고 `finiRes()`에서 자원을 해제합니다.
- `ExCanvas::init(maxWidth, maxHeight)`로 저장 공간을 준비합니다.
  이후 `resize()`는 피치를 유지하면서 논리 크기만 바꿉니다.
  예약 범위를 벗어나면 `false`를 반환합니다.
  주 화면, 하단 패널 자체 캔버스, 360×240 백버퍼와 출력 버퍼를 먼저 준비합니다.
  Linux의 `WndTest` 타이머 예제는 윈도우를 띄우지 않으며 EXGL에서는 별도의 캔버스도 만들지 않습니다.
- 기본 구성의 `DemoGl`은 `ExglCtx`를 가리킵니다.
  `ExglCtx` API는 경로당 정점 64개, 여러 윤곽선, 감기 수와 홀짝 채우기를 지원합니다.
  선형 그라데이션의 색상 지점은 최대 8개이며 그리기 상태도 8단계까지 저장합니다.
  클립은 좌표축에 평행한 사각형으로 지정합니다.
  선 모서리와 글자 위치의 소수점 처리는 Cairo와 차이가 있습니다.
  한 번의 `ExglCtx::stroke()`에서 선분이 겹치면 픽셀마다 가장 큰 덮임 값을 한 번만 합성합니다.
  이미지를 평행 이동할 때 `OVER`와 `SOURCE` 모두 가로로 보간하고 세로로는 픽셀 단위로 반올림합니다.
  경로, 색상표와 선을 그릴 때 쓰는 256픽셀 단위의 임시 버퍼는 호출 스택을 사용합니다.
- 별도 저장소를 연결하지 않은 `ExRegion`은 단일 사각형을 객체에 직접 저장합니다.
  사각형이 여러 개면 프로세스 안에서 공유하는 60KiB 고정 저장소를 사용합니다.
  12칸 블록 64개, 64칸 블록 16개, 256칸 블록 8개입니다.
  중간 연산도 이 한도에 포함됩니다.
  한도를 넘으면 진단을 기록하며 이후 `ExRegion::poolFailed()`는 계속 `true`를 반환합니다.
  렌더링 중 공용 풀의 용량을 넘으면 그 프레임의 출력을 건너뜁니다.
  다음 `render()`에서 가림 영역과 화면을 다시 만듭니다.
  다른 캔버스의 출력에는 이 진단 기록을 사용하지 않습니다.
  실제 제품에서는 장치의 최대 레이아웃으로 한도를 검증해야 합니다.

### 소유자가 저장소를 제공하는 구성

appdemo는 기본적으로 [initRes()](src/res.cpp)에서 파일 경로를 넘겨 글꼴 팩을 읽습니다.
팩을 미리 메모리에 준비한 앱은 파일 로딩 대신
[exglLoadFonts(data, bytes)](../libex2/exgl/exglfont.h)를 호출할 수 있습니다.
로더는 최대 4 MiB의 팩을 검사한 뒤 원본 데이터를 직접 참조합니다.
한 번에 한 팩만 등록할 수 있습니다.
그리기 스레드를 시작하기 전에 `exglHasGlyphs(text)`로 UTF-8 표시에 필요한 문자를 확인합니다.
스레드를 종료하고 `exglFreeFonts()`를 호출할 때까지 팩의 주소와 내용을 유지해주세요.

[ExImage::Buffer](../docs/refdoc/ko/api/ExImage.md#init)에 픽셀 주소, 전체 바이트 수와
행 간격을 담아 [ExCanvas::init(w, h, buffer)](../docs/refdoc/ko/api/ExCanvas.md#init)에
넘기면 기존 픽셀을 지우지 않습니다.
주소와 행 간격은 4바이트 단위로 정렬하고, 행 간격에 높이를 곱한 크기만큼 확보합니다.
행 간격이 0이면 최소 행 간격을 사용합니다.
예약한 너비와 높이 안에서 `resize()`를 호출할 수 있습니다.
행 끝의 여유 공간은 추가로 그릴 수 있는 너비에 포함하지 않습니다.
앱은 `deleteMemGC()`를 호출하거나 캔버스를 파괴할 때까지 픽셀 주소와 행 간격을 유지합니다.
[ExCanvas::dc](../libex2/extk/excanvas.h)에 그리기 객체를 연결하면 앱이 수명을 관리하고
그릴 때마다 `fbo.bits`와 `fbo.bpl`을 다시 읽습니다.

[ExRegion::bindStorage()](../docs/refdoc/ko/api/ExRegion.md#exregion)로 빈 영역에
`ExRegion::Storage<N>`을 연결합니다.
`N`칸짜리 배열 두 개를 입력과 출력에 번갈아 사용합니다.
용량을 넘으면 영역이 비고 `overflowed()`가 `true`를 반환합니다.
공유 풀은 영향을 받지 않습니다.
[렌더러](../libex2/extk/exrender.cpp)는 `canvas->update`의 용량을 넘기면 전체 영역을 다시 그립니다.
출력용 `painted`의 고정 저장소가 넘치면 렌더러가 전송할 영역을 화면 전체로 바꿉니다.

- `getRects(out, capacity, required)`는 필요한 개수를 알려주고 공간이 부족하면 복사하지 않습니다.
  기존 `getRects(&boxes, &count)`가 힙에 할당한 배열은 호출자가 해제합니다.
- 위젯을 초기화하기 전에 [bindNameBuffer()](../docs/refdoc/ko/api/ExWidget.md#init)로 이름
  버퍼를 연결하면 `setName()`은 버퍼가 작을 때 이전 이름을 유지하고 `false`를 반환합니다.
- 위젯을 만들거나 팝업을 열 때, 이벤트 처리 중이나 Cairo 등 외부 라이브러리 안에서는
  메모리를 할당할 수 있습니다.

## 검증

Linux x86-64에서 위의 fb0 및 X11 릴리스 빌드를 준비한 뒤 `extk-1.2/`에서 실행합니다.
첫 명령은 Cairo로 배경 PNG의 전체 픽셀을 대조합니다.
두 번째 명령은 EXGL에서도 같은 이미지 디코더를 검사합니다.
두 구성에서 [비트맵 검사](tests/image_bitmap.cpp)로 행 간격, 클리핑, 알파와 할당을 확인합니다.
두 검사 모두 PNG의 색상과 투명도, BMP의 행 방향, JPEG 동시 로딩을 확인합니다.
[GIF 검사](tests/image_decode.cpp)는 첫 프레임의 위치와 투명도, 인터레이스, 잘린 입력과
파일 위치 복원을 확인합니다.
TIFF는 두 바이트 순서와 첫 페이지 선택, 스트립별 압축 해제, 방향과 알파 처리를 검사합니다.
끝부분을 잘라 낸 PNG를 읽을 때는 libpng가 읽기 오류를 출력합니다.
EXGL은 [글꼴 시험](tests/render_font.cpp)으로 외부 팩, 글리프와 고정 버퍼 UTF-8 변환을,
[GUI 저장소 시험](tests/gui_storage.cpp)으로 영역 용량 초과 후 전체 갱신, 타입별 콜백 충돌과
위젯 수거를 검사합니다.

```bash
bash appdemo/tests/image_test.sh "$out" cairo
bash appdemo/tests/render_test.sh "$out"
ROUNDS=11 CPU=8 bash appdemo/tests/render_bench.sh "$out" "$out/results"
bash appdemo/tests/render_audit.sh "$out"
(cd appdemo && EXGL_FONTS="$out/appdemo_x11_x64_exgl.fonts" \
    EXGL_IMAGES="$out/appdemo_x11_x64_exgl.images" "$out/audit-exgl")
```

특정 CPU에서 시험하려면 `CPU`에 그 번호를 지정합니다.
비교 시험에는 Linux x86-64 환경과 glibc, Python 3, GNU binutils가 필요합니다.
화면 출력 참조 시험은 호스트 Cairo가 필요합니다.
`render_audit.sh`는 X11 실행 파일을 다시 링크합니다.
실행 후 표준 입력으로 `halt`를 주면 `ExRender::render` 구간의 할당 집계가 출력됩니다.
메인 루프의 다른 처리와 X11 전송은 계측하지 않습니다.

### 임의 알파값 합성 비교

`extk-1.2/`에서 앞서 설명한 fb0 릴리스 빌드 두 개를 준비하고 아래 두 구성을 추가로 빌드합니다.
GCC의 자동 벡터화를 끈 일반 C++ 두 경로를 비교합니다.
기본 EXGL과 Cairo의 최적화 설정은 유지합니다.
컴파일러 옵션을 바꿀 때는 새 `OUTDIR`를 사용합니다.

```bash
for mode in scalar packed; do
    make -j6 appdemo CONF_X11=n RELEASE_BUILD=y CONF_CAIRO=n EXGL_SIMD="$mode" \
        CXX='g++ -fno-tree-vectorize' OUTDIR="$PWD/out/plain-$mode"
done
APPDEMO_BG_ALPHA=173 PROFILE=1 ROUNDS=12 \
    SCALAR_BUILD="$PWD/out/plain-scalar" PACKED_BUILD="$PWD/out/plain-packed" \
    bash appdemo/tests/render_bench.sh "$out" "$out/profile"
```

AArch64 또는 ARMv7 Linux에서 직접 실행할 때는 환경 변수 `MACH=a64` 또는 `MACH=arm`을 추가합니다.
그 장치에서 빌드한 fb0용 정적 코어와 앱 오브젝트가 필요합니다.
다른 EXGL 빌드도 비교하려면 `OLD_BUILD`와 `PRIOR_BUILD`에 경로를 지정합니다.
드라이버와 ABI가 같고 배경 설정도 같은 앱 빌드를 사용합니다.

- `image`는 배경을 복사한 뒤 위젯을 합성합니다.
  `copy`는 배경만 복사합니다.
  전체 장면과 위젯을 그릴 때 `APPDEMO_BG_ALPHA`가 적용됩니다.
  아래 단독 합성 시험은 각각 정해진 가중치를 사용합니다.
- `over75`는 75%이고 `over37`, `over128`, `over173`, `over229`는 이름에 표시한 값을 255로 나눈
  가중치입니다.
  `varying`은 프레임마다 가중치를 변경합니다.
- `mixed`와 `mixed173`은 픽셀마다 알파가 다른 사전 생성 이미지에 각각 75%와 173/255를 적용합니다.
  `scroll`은 불투명한 이미지를 가로 반 픽셀 이동하며 75%로 합성합니다.
- `direct`는 `exglBitmapBlit()`의 `ExglBlitMode::Over` 모드로 이미지를 합성합니다.
  `surface`는 같은 이미지를 `ExglCtx::paint()`로 합성합니다.
  `gray`는 전체 배경을 회색조로 바꾸고 `zoom`은 400×240 영역을 800×480으로 확대합니다.
- 단독 합성 시험은 매회 같은 배경을 복원한 뒤 시간을 잽니다.
  화면 전송 시간은 제외합니다.
  혼합 이미지 한 장은 시험용이므로 메모리 비교는 같은 `PROFILE` 설정에서 합니다.
- `summary.csv`에는 작업별 중앙값과 95백분위, `alloc.csv`에는 할당 횟수가 들어갑니다.
  `alpha_pixels.csv`에는 173/255 합성, 직접·표면 합성, 회색조와 확대 결과의 해시를 기록합니다.
  모든 EXGL 빌드에서 전체 장면과 두 가지 173/255 출력이 바이트 단위로 일치해야 합니다.
