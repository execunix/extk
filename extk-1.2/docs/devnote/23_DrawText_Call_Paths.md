# exDrawText 호출 경로와 배치 재사용

[English](en/23_DrawText_Call_Paths.md)

[개발 노트 목록](README.md) · [앞선 글 22편](22_Integrated_Design.md) · [AppGl](../refdoc/ko/api/AppGl.md#exdrawtext) · [ExglText](../refdoc/ko/api/ExglText.md) · [ExTextLayout](../refdoc/ko/api/ExTextLayout.md) · [측정 코드](text/bench.cpp) · [실행 스크립트](text/run.sh) · [측정 기록](text/results.csv)

2027-01-01 · `3ffb223f` 기반 EXTK 1.2 작업 트리 · Ubuntu 24.04 x86-64 가상 머신, GCC 13.3, X11 릴리스 빌드

`appdemo`의 제목에는 글자 오른쪽 아래로 그림자가 드리워집니다. 두 번 그리지만 시작점은 한 번만 계산합니다. `appdemo2`의 버튼은 위치나 색상이 바뀌어도 같은 제목의 글리프 배치를 다시 씁니다.

**설계 결론** — 사각형이나 기준선 시작점에 한 줄을 직접 그릴 때는 `exDrawText()`를 사용합니다. 글리프 배치가 필요한 위젯은 비공개 `exDrawText<Layout>()`에서 이미 만든 배치를 재사용합니다. 두 경로는 `ExglText::align()`을 공유합니다. 여러 줄을 편집할 때는 문단 배치와 원문 위치의 대응을 함께 보관합니다.

---
## 1. 화면에 글자가 나타나기까지

![직접 출력, 위젯의 한 줄 배치와 여러 줄 출력 순서](img/23-01-draw-text-paths.svg)

[그림 원본 보기](img/23-01-draw-text-paths.svg)

### 1.1. 직접 출력

`CONF_CAIRO=n`이면 앱은 `ExglCtx`를 직접 사용합니다. `CONF_CAIRO=y`이면 [appgl.h](../../appcommon/appgl.h)를 포함하고 `AppGl`로 Cairo 컨텍스트를 사용합니다. [EXGL 구현](../../libex2/exgl/exglctx.cpp#L366-L382)과 [Cairo 구현](../../appcommon/appgl.cpp#L295-L314)은 사각형을 받으면 `textMetrics()`로 잉크 경계와 글꼴 높이를 구합니다. [ExglText::align()](../../libex2/exgl/exgltypes.h)으로 기준선의 시작점을 계산한 뒤 그 점을 받는 `exDrawText()`를 호출합니다.

| `appdemo`의 호출 위치 | 출력 방법 |
| --- | --- |
| [채널 표시](../../appdemo/src/view/wgtchannels.cpp) 등 30곳 | 사각형과 정렬값을 넘깁니다. 정렬값을 생략하면 가로세로 중앙에 맞춥니다. |
| [메뉴](../../appdemo/src/view/wgtmenu.cpp) 2곳과 [부하 표시](../../appdemo/src/view/stressmeter.cpp) 2곳 | 고정 문구의 측정값으로 현재 사각형 안에서 시작점을 계산합니다. 부하 표시에서 계속 바뀌는 숫자는 매번 측정합니다. |
| [메인 윈도우](../../appdemo/src/view/wndmain.cpp) 4곳 | 제목과 상태 문구마다 한 번씩 정렬하고 그림자만 조금 옮겨 그립니다. |

[ExglCtx::drawText()](../../libex2/exgl/exglraster.cpp)는 좌표를 변환한 뒤 [exglDrawText()](../../libex2/exgl/exglfont.cpp)를 호출합니다. `walk()`가 글꼴 팩이나 글꼴 콜백에서 마스크를 얻고 `mask()`가 픽셀을 합성합니다. Cairo에서는 `cairo_move_to()`와 `cairo_show_text()`를 호출합니다. `appdemo`의 직접 출력에는 `libexux`가 필요하지 않습니다.

### 1.2. 글리프를 배치하는 한 줄

[ExBasic::drawText()](../../libex2/exux/exbasic.cpp)는 `std::string_view`로 본문을 받고 위젯 정렬값을 `ExglText`의 플래그로 변환합니다. [demo2::drawText()](../../appdemo2/src/view/drawing.cpp)는 앱의 글꼴과 크기를 선택합니다. 두 함수는 [비공개 한 줄 출력 함수](../../libex2/exux/extextdraw_p.h)를 공유합니다.

1. 준비된 배치를 넘기면 바로 정렬합니다. 캐시를 넘기면 글꼴, 크기, 글꼴 변경 번호와 본문을 비교합니다. 재사용할 배치가 없으면 `shape()`를 호출합니다.
2. `align()`으로 현재 사각형 안의 시작점을 계산하고 색상을 설정한 뒤 `draw()`로 그립니다. 위치, 정렬과 색상이 바뀌어도 한 줄을 다시 배치할 필요가 없습니다.
3. [EXGL](../../libex2/exux/extextlayout.cpp)은 지원하는 FreeType 글꼴을 HanShape로 배치하고 `ExglCtx::blitGlyph()`로 그립니다. 글꼴 팩은 글자 묶음별로 `ExglCtx::drawText()`를 호출합니다. [AppTextLayout](../../appdemo2/src/view/drawing.h)은 EXGL에서 `ExTextLayout`의 별칭이며 Cairo에서는 글리프를 글꼴별로 묶어 `cairo_show_glyphs()`로 출력합니다.

### 1.3. 문단 배치와 편집

[ExTextField](../../libex2/exux/extextfield.cpp)는 한 줄이라도 양방향 처리가 필요하면 `Block`을 사용합니다. [ExTextEditor](../../libex2/exux/extexteditor.cpp)는 선택 영역, 조합 문자와 구문 색상을 표시할 때 같은 문단의 배치를 사용합니다. [EXGL 문단](../../libex2/exux/extextblock.cpp)과 [Cairo 팝업 본문](../../appdemo2/src/view/drawing.cpp)은 `ExTextPlan::layout()`으로 줄과 표시 순서를 정합니다. `Block::draw()`의 마지막 인자로 스타일 목록을 넘길 수 있으며 기본값은 빈 목록입니다.

두 렌더러의 한 줄 배치는 [문자 경계 검색](../../libex2/exux/extextlayout_p.h)을 공유합니다. UTF-8 바이트가 글자 묶음 안에 있으면 `xAt()`은 앞 경계, `xAfter()`는 뒤 경계의 좌표를 반환합니다. `byteAt()`은 좌표에 가장 가까운 경계의 바이트 위치를 반환합니다. [이름 편집기](../../appdemo2/src/view/wgtuseredit.cpp)는 조합 미리보기가 있을 때만 본문과 조합 문자를 합칩니다.

---
## 2. 직접 출력의 동작

| 항목 | 동작 |
| --- | --- |
| 색상 | `exDrawText()`는 RGB만 사용하므로 `ExglColor(0.)`도 검은색으로 그립니다. 위젯의 한 줄 출력은 지정한 알파를 적용합니다. 문단 스타일에는 일반 ARGB 값을 전달하면 [글자 배치 코드](../../libex2/exux/extextlayout.cpp)가 `ExImage::premultiplyArgb()`로 변환합니다. |
| 현재 점 | EXGL은 현재 점을 유지합니다. Cairo는 시작점에서 글자 이동 폭만큼 전진합니다. [ExglCtx::showText()](../../libex2/exgl/exglctx.cpp)는 현재 소스와 현재 점으로 그리고 현재 점을 옮기는 저수준 함수입니다. |
| 정렬 | 직접 출력은 가로 잉크 경계로 정렬합니다. `ExTextLayout`은 공백을 포함한 이동 폭을 사용합니다. Cairo 한 줄 배치는 양 끝 공백이나 글꼴 혼용 등에 잉크 경계를 사용합니다. |
| 출력 범위 | 사각형은 정렬에만 씁니다. 줄바꿈, 말줄임과 클립은 호출부에서 선택합니다. |

---
## 3. 배치를 재사용하는 방법

### 3.1. 기준선 시작점을 공유하는 제목

[EXGL 공개 헤더](../../libex2/exgl/exgl.h)에 선언한 두 형식은 그리기 객체를 첫 인자로 받습니다. 다음 예제는 글꼴과 크기를 선택한 뒤 호출합니다. 제목은 기준점을 공유하고 상태 문구는 별도의 사각형에 오른쪽으로 맞춥니다.

```cpp
#include <extk2.h>

void drawHeader(ExglCtx& gl, const char* title, const char* status,
                const ExglRect& heading, const ExglRect& info) {
    const auto pt = ExglText::align(gl.textMetrics(title), heading);
    const ExglColor white(1., 1., 1.);
    exDrawText(gl, title, ExglColor(0.), ExglPoint(pt.x + 2., pt.y + 2.));
    exDrawText(gl, title, white, pt);
    exDrawText(gl, status, white, info, ExglText::Right);
}
```

### 3.2. 반복 출력을 줄이는 위치

| 대상 | 재사용 범위 |
| --- | --- |
| [ExButton](../../libex2/exux/exbutton.cpp)과 [ExLabel](../../libex2/exux/exbasic.cpp) | 한 줄을 처음 그릴 때 캐시를 만듭니다. 자체 그리기 콜백을 사용하는 [appdemo2 버튼](../../appdemo2/src/view/wgtbutton.cpp)은 제목 캐시 하나만 사용합니다. |
| [빌더 탭 제목](../../extkbldr/src/workbench.cpp)과 [appkodi](../../appkodi/src/gui.cpp) | 폭을 넘으면 글자 묶음 경계에서 자르고 말줄임 기호를 붙인 최종 폭을 확인합니다. 탭 제목은 폭을 확인한 배치로 바로 그립니다. |
| 긴 한 줄 | EXGL은 FreeType 글리프나 팩의 글자 묶음이 128개 이상이면 클립과 글리프가 뻗어 나오는 여백을 고려해 출력 구간을 좁힙니다. 회전이나 배율 변환이 있으면 구간을 줄이지 않습니다. |
| [입력 필드](../../libex2/exux/extextfield.cpp) | 입력과 출력을 위해 마지막으로 성공한 배치 하나를 공유합니다. 포커스를 잃어도 본문, 자리표시자, 조합 문자열, 여러 줄 설정, 글꼴과 배치 영역이 같으면 이 배치를 사용합니다. |
| [ExListBox](../../libex2/exux/exbasic.cpp), [ExListView](../../libex2/exux/exlistview.cpp)와 [WgtList](../../appdemo2/src/view/wgtlist.cpp) | 화면에 보이는 행 수에 맞춰 슬롯을 두고 데이터 인덱스로 찾습니다. 픽셀 단위로 스크롤하는 `ExListBox`는 일부만 보이는 행을 위해 한 칸 더 둡니다. 4,096바이트를 넘는 본문도 끝까지 배치하되 결과를 보관하지 않습니다. |
| 문단과 편집기 | 문단은 구간별 경계와 이동 폭을 한 벌만 보관합니다. 조합 문자열이 같고 커서만 움직이면 문단을 다시 배치하지 않습니다. 공백 표시, 선택과 조합 밑줄은 줄과 양방향 구간의 화면 위치로 출력 범위를 좁힙니다. |
| 문자 경계 | 스레드마다 ICU 문자 경계 분석기 하나를 재사용합니다. 분석기를 반환하기 전에 UTF-8 원문과의 연결을 끊습니다. |
| FreeType 글리프 | 문자표를 사용하는 직접 출력과 배치 출력이 글꼴별로 최대 256개의 마스크를 공유합니다. 마스크가 4,096바이트를 넘거나 캐시 메모리가 부족하면 현재 글리프 비트맵으로 그립니다. |

---
## 4. 측정과 배치를 재사용하는 효과

### 4.1. 직접 출력과 한 줄 배치 비교

다음 값은 한 번 출력할 때 걸린 스레드 CPU 시간입니다. 기준점 열은 미리 계산한 위치를 사용합니다. 한 줄 배치 두 열은 `demo2::drawText()`에 캐시를 주지 않은 경우와 같은 문구의 캐시를 넘긴 경우입니다. 네 경우 모두 글꼴 선택과 색상 설정을 포함합니다.

| 렌더러와 입력 | 사각형 | 기준점 | 매번 배치 | 배치 재사용 |
| --- | ---: | ---: | ---: | ---: |
| EXGL 글꼴 팩, 영문 | 1.45 µs | 1.41 µs | 1.77 µs | 1.57 µs |
| EXGL FreeType, 영문 | 10.28 µs | 2.12 µs | 3.14 µs | 2.07 µs |
| EXGL FreeType, 한영 혼합 | 24.68 µs | 5.23 µs | 8.64 µs | 5.13 µs |
| Cairo, 영문 | 2.61 µs | 2.17 µs | 3.72 µs | 2.25 µs |
| Cairo, 한영 혼합 | 4.91 µs | 3.82 µs | 8.53 µs | 4.20 µs |

`appdemo`의 EXGL 구성은 글꼴 팩을 사용합니다. 비교용 EXGL FreeType 구성에서 혼합 문장을 가운데 정렬했을 때 직접 출력의 시작점은 87.50px, 배치 출력의 시작점은 88.94px였습니다. 잉크 경계와 이동 폭의 차이 때문에 두 경로의 시작점은 다를 수 있습니다. 같은 문구에 그림자를 넣을 때는 한 경로에서 계산한 기준점을 함께 씁니다.

### 4.2. 실행 방법과 측정 범위

Linux x86-64의 `extk-1.2/`에서 GCC, GNU Make, X11, Cairo, FreeType, ICU, PNG와 JPEG 개발 패키지를 준비합니다. 아래 명령은 지정한 빌드 디렉터리에서 측정 도구를 빌드하고 표준 출력에 CSV를 씁니다. 논리 CPU 6을 사용할 수 없으면 `CPU=6`을 빼거나 다른 번호로 바꿉니다.

```sh
CPU=6 bash docs/devnote/text/run.sh out/text-bench
```

Ryzen 7 5700G 가상 환경의 논리 CPU 6에서 C++17 `-O2`와 정적 툴킷 라이브러리를 사용했습니다. 360×44px 메모리 캔버스에 나눔고딕 16px 또는 글꼴 팩의 대응 크기로 “Move Left”와 “가격 12,500원 (VAT 포함)”을 그렸습니다. 팩에 글리프가 없는 혼합 문장은 제외했습니다. 각 경로를 300회 예열하고 500회씩 11묶음의 중앙값을 구한 뒤 5회 실행의 중앙값을 기록했습니다. 첫 글꼴 로딩과 화면 전송 시간은 포함하지 않습니다.

### 4.3. 긴 줄과 숫자 출력

같은 메모리 캔버스에서 나눔고딕 16px로 W 8,000개의 중간 부분을 표시했습니다. 그리기 시작점은 전체 폭의 −45%입니다. 줄 번호는 13px로 1234부터 1265까지 32개를 연속해서 그렸습니다. [긴 줄과 숫자 측정](text/redraw.csv)은 4.2절의 한 줄 측정과 별도로 진행했습니다.

| EXGL FreeType 작업 | 최적화 전 | 최적화 적용 |
| --- | ---: | ---: |
| 배치만 계산 | 1,279.83 µs | 1,191.64 µs |
| 새로 배치하고 한 번 그리기 | 1,322.29 µs | 1,111.53 µs |
| 배치한 줄 다시 그리기 | 232.79 µs | 10.60 µs |
| 줄 번호 32개 그리기 | 307.46 µs | 29.37 µs |

비교 기준은 긴 줄의 모든 글리프를 순회하고 줄 번호의 마스크를 매번 만드는 구성입니다. 긴 줄을 배치할 때는 글리프가 경계 밖으로 뻗는 거리를 확인합니다. 같은 줄을 다시 그릴 때는 클립 주변의 글리프만 처리해 출력 시간이 95.4% 줄었습니다. 이 수치는 메모리 캔버스에 보이는 일부 구간을 다시 그린 결과입니다.

각 작업을 5회 예열하고 9묶음씩 측정했습니다. 묶음마다 배치와 최초 출력은 각각 3회, 재출력은 4회, 줄 번호 출력은 45회 반복했습니다. 9묶음의 중앙값을 구하고 두 구성의 실행 순서를 번갈아 21회 실행한 중앙값을 기록했습니다.

---
## 5. 검증 범위

[출력 검사](../../libex2/exux/tests/appdemo2/x11.cpp)는 문자열 5개, 가로·세로 정렬 9개 조합, 색상 2개와 출력 형식 2개를 조합합니다. 렌더러마다 180건의 픽셀을 직접 호출한 저수준 함수의 결과와 비교하고 출력 뒤 현재 점을 확인합니다. [배치 검사](../../libex2/exux/tests/layout.cpp)는 긴 줄의 일부를 표시할 때 클립과 변환에 따라 글리프가 누락되는지 확인합니다. [위젯 검사](../../libex2/exux/tests/exgl/widgets.cpp)는 입력 필드와 리스트뷰의 배치 재사용 조건을 확인합니다. [편집기 검사](../../libex2/exux/tests/editor.cpp)는 공백과 선택 영역, 조합 밑줄을 부분 갱신한 결과를 전체 화면의 같은 영역과 비교합니다.

Linux 호스트의 메모리 캔버스와 Xvfb에서 검사했습니다. `CONF_CAIRO=n/y`로 `appdemo`, `appdemo2`, `apptetris`, `appcai`, `appkodi`와 `extkbldr`를 빌드했습니다. `appcai`는 `APPCAI_MEDIA=n`을 사용했습니다. 실제 Windows와 i.MX8 보드의 화면과 입력은 이 측정 범위에 포함하지 않습니다.
