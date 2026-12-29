# 그림으로 보는 ExRender의 갱신 영역

[English](en/04_ExRender_Visual_Analysis.md)

[개발 노트 목록](README.md) · [전용 캔버스](02_ExRender_OwnGC_Analysis.md) · [표시와 가림 처리](07_ExRender_ShowHide_OpaqueCaching_Analysis.md) · [ExRender API](../refdoc/ko/api/ExRender.md) · [22편 · 통합 설계](22_Integrated_Design.md)

초록색 패널을 오른쪽 아래로 옮기면 `ExWindow`는 **219픽셀을 갱신합니다. 이 중 색이 바뀌는 픽셀은 186개입니다.**
`ExWindow`에 직접 그려도 전용 캔버스를 사용해도 갱신 영역은 같습니다. 차이는 패널 배경을 그리는 횟수입니다.
직접 그리면 한 번 더 그리지만, 전용 캔버스에 남아 있는 그림을 재사용하면 이 작업을 건너뜁니다.
[회귀 테스트의 Scene](../../libex2/exux/tests/render.cpp)을 따라가며 그 이유를 살펴보겠습니다.

---
## 1. 첫 화면의 네 가지 색

![64 × 40 ExWindow의 왼쪽 위를 확대한 그림입니다. 검은 ExWindow, 초록 패널, 파란 자식, 빨간 덮개가 두 방식에서 똑같이 보입니다.](img/04-01-render-canvas-path.svg)

[그림 원본 보기](img/04-01-render-canvas-path.svg)

`ExWindow`는 64 × 40픽셀입니다. 그림에서는 위젯이 모인 부분만 확대하고 구분하기 쉽도록 색의 명도를 조정했습니다.
[ExRect](../../libex2/extk/exgeomet.h)는 부모 기준 `(x, y, 너비, 높이)`로 위치를 지정합니다.
아래 표의 윈도우 좌표는 `ExBox(왼쪽, 위, 오른쪽, 아래)`이며 오른쪽과 아래쪽은 포함하지 않습니다.

| 화면 요소 | 부모 기준 `ExRect` | 윈도우 기준 `ExBox` | 그리기 결과 |
| --- | --- | --- | --- |
| 검은 `ExWindow` 객체 `window` | `(0, 0, 64, 40)` | `(0, 0, 64, 40)` | 다른 위젯이 가리지 않는 곳에 배경이 보입니다. |
| 초록 패널 `pane` | `(1, 1, 20, 15)` | `(1, 1, 21, 16)` | `ExWindow`에 먼저 붙인 자식입니다. |
| 파란 자식 `child` | `(2, 2, 6, 6)` | `(3, 3, 9, 9)` | 패널의 원점 `(1, 1)`을 더합니다. |
| 빨간 덮개 `cover` | `(11, 6, 20, 15)` | `(11, 6, 31, 21)` | 패널과 같은 부모에 나중에 붙여 패널의 오른쪽 아래를 가립니다. |

[가림 계산](../../libex2/extk/exrender.cpp)에서는 `getChildTail()`부터 이전 형제 방향으로 방문합니다.
먼저 만난 덮개의 불투명 영역은 뒤에 있는 패널의 가시 영역 계산에 쓰입니다.
그릴 때는 부모 배경을 처리한 후 `getChildHead()`부터 다음 형제 방향으로 진행합니다.
그래서 덮개가 가리는 영역은 가장 먼저 계산하고 덮개 자체는 맨 나중에 그립니다.

---
## 2. 세 클립의 차이

![20 × 15 패널에서 직접 그리는 배경 164픽셀, 전용 캔버스의 배경 264픽셀, 부모로 합성할 200픽셀을 비교합니다.](img/04-02-render-clip-areas.svg)

[그림 원본 보기](img/04-02-render-clip-areas.svg)

첫 프레임은 `ExWindow` 전체가 갱신되므로 각 콜백에서 받는 클립의 면적을 바로 비교할 수 있습니다.
패널은 300픽셀이고, 불투명한 자식 36픽셀과 덮개가 가리는 100픽셀은 서로 겹치지 않습니다.

| [Scene 구성](../../libex2/exux/tests/render.cpp) | 클립을 결정하는 값 | 첫 프레임의 패널 콜백 |
| --- | --- | --- |
| `Scene(false)` | `ExWindow`에서 계산한 `visualRgn` | 자식과 덮개를 모두 뺀 164픽셀에 초록 배경을 그립니다. |
| `Scene(true)`의 내부 그리기 | 패널 전용 캔버스에서 계산한 `visualRgn` | 내부 자식만 뺀 264픽셀에 초록 배경을 그립니다. 그 뒤 자식이 36픽셀을 채웁니다. |
| `Scene(true)`의 부모 합성 | [ExCanvas::copyRgn](../../libex2/extk/excanvas.h) | 외부 덮개만 뺀 200픽셀을 가져옵니다. 이 안에 파란 자식 36픽셀이 포함됩니다. |

이전 구현은 패널 내부를 그릴 때와 `ExWindow`에 합성할 때 모두 `visualRgn`을 사용했습니다.
`8eb306e`에서 [`Culling4ST::layer()`](../../libex2/extk/exrender.cpp)는 외부 덮개를 뺀 영역을 `copyRgn`에 먼저 저장하고,
패널 안의 가림은 별도로 계산하도록 바뀌었습니다. 윈도우 좌표 두 곳을 비교하면 됩니다.

- **`(4, 4)`**는 파란 자식 안에 있습니다. 패널 배경을 칠할 때는 제외하고 `ExWindow`에 합성할 때는 포함해야 파란색이 보입니다.
- **`(12, 7)`**은 빨간 덮개 아래에 있습니다. 전용 캔버스에 초록색을 그려 두면 `pane.toFront()`로 패널을 앞으로 보낼 때 그 픽셀을 바로 가져올 수 있습니다.

[`Drawing4ST::drawWidget()`](../../libex2/extk/exrender.cpp)은 매번 그 클립과 **대상 캔버스의 현재 `update`**를
교차합니다. 위 표는 첫 프레임의 클립 면적을 보여 줍니다. 다음 프레임에 갱신할 픽셀이 없다면 그리기 콜백도 호출되지 않습니다.
실제 클립을 확인하려면 [Panel::draw()](../../libex2/exux/tests/render.cpp)에서 `target == canvas` 여부와
`damage->boxes`를 함께 살펴보면 됩니다. `visualRgn`은 위젯 내부에서 관리하는 가시 영역입니다.

---
## 3. 같은 장면에서 한 가지씩 바꾸기

![형제 순서를 바꿀 때 100픽셀, 패널을 숨길 때 200픽셀, 패널을 옮길 때 219픽셀이 갱신됩니다.](img/04-03-render-frame-damage.svg)

[그림 원본 보기](img/04-03-render-frame-damage.svg)

각 조작은 빨간 덮개가 위에 있는 첫 화면에서 시작합니다. 노란색은 [`render(painted)`](../../libex2/extk/exwindow.cpp)가
출력 인자 `painted`에 기록한 갱신 범위입니다. 같은 색으로 다시 칠한 픽셀도 포함됩니다.

1. **맨 앞으로 보내기** — `pane.toFront()`를 호출하면 두 형제가 겹치던 `ExBox(11, 6, 21, 16)`만
   순서가 바뀝니다. 너비 10, 높이 10이므로 100픽셀입니다.
2. **숨기기** — `pane.setVisible(false)`를 호출하면 300픽셀 중 덮개에 가린 100픽셀은 남습니다.
   자식도 함께 사라지므로 파란 부분을 포함해 200픽셀을 복원합니다.
3. **이동하기** — `pane.setPos(ExPoint(8, 5))`를 호출하면 이전 위치와 새 위치를 합쳐 복원합니다.
   두 패널의 교집합은 `13 × 11 = 143`픽셀입니다. 합집합 457픽셀 중 덮개 아래는 `17 × 14 = 238`픽셀입니다.
   따라서 갱신 범위는 `457 − 238 = 219`픽셀입니다.

`painted.extent`는 겹치지 않는 사각형들을 에워싼 바깥 상자입니다. 이동 예제에서 바깥 상자 전체는
`27 × 19 = 513`픽셀입니다. [ExRegion](../../libex2/extk/exregion.h)의 각 사각형을 다음처럼 합산해야 실제 범위가 나옵니다.

| 행 범위 | 열 범위 | 픽셀 수 |
| --- | --- | ---: |
| `1 ≤ y < 5` | `1 ≤ x < 21` | 80 |
| `5 ≤ y < 6` | `1 ≤ x < 28` | 27 |
| `6 ≤ y < 16` | `1 ≤ x < 11` | 100 |
| `16 ≤ y < 20` | `8 ≤ x < 11` | 12 |
| 합계 | | **219** |

### 3.1. 이동 후 색이 바뀐 곳은 왜 186픽셀인가요?

이전 위치와 새 위치가 겹치는 143픽셀 중 덮개 밖에는 43픽셀이 남습니다.
이 안에서 원래 파란 자식의 오른쪽 가장자리 4픽셀은 초록색으로 바뀝니다.
새 자식의 윈도우 좌표는 `ExBox(10, 7, 16, 13)`이고, 덮개 왼쪽으로 드러난 한 열의 6픽셀은 파란색으로 바뀝니다.
나머지 `43 − 4 − 6 = 33`픽셀은 이동 전후 모두 초록색입니다. 따라서 색이 바뀐 곳은 `219 − 33 = 186`픽셀입니다.

### 3.2. 갱신 영역을 계산하고 출력하는 방식의 변화

아래 표는 `0c60d2c`와 `8eb306e`에서 같은 크기와 배치의 위젯을 `ExWindow`에 직접 그릴 때의 차이입니다.
각 행은 서로 다른 처리 단계입니다. 예를 들어 이동할 때 457픽셀은 변경 전 렌더러가 갱신할 영역이고,
513픽셀은 당시 앱이 출력 범위로 사용한 바깥 상자의 면적입니다.

| 처리 단계 | 변경 전 | 변경 후 |
| --- | --- | --- |
| [형제 순서 변경](../../libex2/extk/exwidget.cpp) | 부모에서 떼었다가 다시 붙이는 과정에서 패널의 이전 영역 300픽셀을 갱신 목록에 넣었습니다. | 같은 부모 안에서는 `unlinkParent()`가 순서를 바꾸며 지나치는 형제와의 교집합만 모읍니다. 이 장면에서는 100픽셀입니다. |
| [이동에 따른 복원](../../libex2/extk/exrender.cpp) | `stackExpose()`가 두 위치의 합집합 457픽셀을 모은 뒤 `stackOpaque()`가 그리기 영역을 계산했습니다. | `visit()`이 앞쪽부터 순회하며 이미 확인한 불투명 영역을 뺍니다. 덮개 아래 238픽셀을 제외한 219픽셀이 남습니다. |
| [앱의 Linux 출력](../../appdemo2/src/lcdout.cpp) | `LcdOut::onFlush()`가 렌더링 후 남은 `update.extent` 한 개로 복사 범위를 지정했습니다. 이동 예제에서는 513픽셀입니다. | `render(painted)`로 받은 사각형들을 클립으로 사용합니다. 이 예제에서는 총 219픽셀입니다. |

Linux x86-64, GCC 14.2.0, fb0 디버그 구성의 메모리 캔버스에서 두 경로를 확인했습니다.
`0c60d2c`의 임시 빌드에서는 가림 계산 직후 그리기 전에 `update`의 각 사각형 면적을 합산했습니다.
형제 순서를 바꾸면 300픽셀, 원래 순서로 복원한 뒤 패널을 옮기면 457픽셀이었고 바깥 상자는 513픽셀이었습니다.
현재 코드에서는 아래 예제로 순서 변경 시 100픽셀, 이동 시 219픽셀을 확인했습니다.
앱의 출력 범위는 `LcdOut::onFlush()`가 지정하는 클립을 기준으로 계산했습니다. 실제 장치의 전송량은 따로 측정해야 합니다.

[`ExRender::render()`](../../libex2/extk/exrender.cpp)는 가림 계산 결과를 기존 손상 영역과 합치고 윈도우 경계로 자른 뒤,
그리기가 `update`를 비우기 전에 `painted`에 복사합니다. [별도의 `ExRegion`](../../libex2/extk/exrender.h)을 전달하고,
출력할 영역이 남았는지는 `painted.empty()`로 확인하면 됩니다. [setEmpty()](../../libex2/extk/exregion.h#L127-L135)는 저장소에 따라 `clear()`를 호출하거나 `n_boxes`만 0으로 바꿉니다.
`extent`에는 이전 값이 남을 수 있습니다.

호출자가 연결한 고정 저장소에 갱신 영역을 다 담지 못하면 [ExRender](../../libex2/extk/exrender.cpp#L145-L185)는 전용 캔버스의 `update`를 그 위젯 전체로, 윈도우 캔버스의 `update`를 윈도우 전체로 바꿉니다. 다른 영역의 용량 초과는 [ExRegion::overflowed()](../../libex2/extk/exregion.h#L37-L71)로 확인합니다.

---
## 4. 테스트 장면으로 재현하기

아래 코드는 테스트 안의 `Scene`을 그대로 사용하기 위해 [render.cpp](../../libex2/exux/tests/render.cpp)를
한 번 포함하는 별도 진단 프로그램입니다. `Scene`은 테스트 파일 내부에만 정의되어 있습니다.
이 테스트는 [drawing.h](../../libex2/exux/tests/exgl/drawing.h)에서 `<exux2.h>`를 포함하고 `ExButton`과 `ExHost`를 사용하므로 `libextk`를 `libex2` 앞에 링크합니다. 앱에서는 [전용 캔버스의 독립 예제](02_ExRender_OwnGC_Analysis.md#3-독립-예제)처럼 `<extk2.h>`를 사용하면 됩니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include "libex2/exux/tests/render.cpp"
#include <cstdio>

int pixels(const ExRegion& r) {
    int count = 0;
    for (int i = 0; i < r.n_boxes; ++i) {
        const ExBox& b = r.boxes[i];
        count += b.width() * b.height();
    }
    return count;
}

int main() {
    for (const bool own : {false, true}) {
        Scene s(own);
        s.check();
        if (own) {
            assert(pixels(s.pane.canvas->copyRgn) == 200);
        }
        s.check();
        assert(s.painted.empty());
        s.pane.toFront();
        s.check();
        assert(s.painted.equal(ExRegion(ExBox(11, 6, 21, 16))));
        s.cover.toFront();
        s.check();
        s.pane.setVisible(false);
        s.check();
        assert(pixels(s.painted) == 200);
        s.pane.setVisible(true);
        s.check();
        const auto previous = s.display;
        const int before = s.paneDraws;
        s.pane.setPos(ExPoint(8, 5));
        s.check();
        int changed = 0;
        for (std::size_t i = 0; i < previous.size(); ++i) {
            if (previous[i] != s.display[i]) ++changed;
        }
        const ExBox& bounds = s.painted.extent;
        assert(bounds.width() * bounds.height() == 513);
        assert(pixels(s.painted) == 219 && changed == 186);
        std::printf("own=%d pixels=%d changed=%d paints=%d\n",
                    own, pixels(s.painted), changed, s.paneDraws - before);
    }
}
```

Linux x86-64 호스트의 `extk-1.2/`에서 실행해주세요.
SDK를 활성화하지 않은 셸과 [기본 디버그 출력 경로](../../mkcore/config.mk)를 사용합니다.
두 백엔드의 라이브러리 테스트를 실행한 뒤 예제를 임시 디렉터리에 추출합니다.
진단 프로그램은 fb0용 정적 라이브러리를 사용해 메모리 캔버스에서 실행됩니다.

```sh
(
    set -eu
    make -j4 -C libex2/exux CONF_X11=n RELEASE_BUILD=n test
    make -j4 -C libex2/exux CONF_X11=y RELEASE_BUILD=n test
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/04_ExRender_Visual_Analysis.md > "$work/frame.cpp"
    g++ -std=c++17 -I. -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
        "$work/frame.cpp" out/dbg/libextk_fb0_x64.a out/dbg/libex2_fb0_x64.a \
        $(pkg-config --libs libpng libjpeg freetype2 icu-uc) -lpthread -lm -lz -o "$work/frame"
    "$work/frame"
    rm "$work/frame.cpp" "$work/frame"
    rmdir "$work"
)
```

진단 프로그램을 실행해 다음 출력을 확인했습니다.

```text
own=0 pixels=219 changed=186 paints=1
own=1 pixels=219 changed=186 paints=0
```

`pixels`는 갱신 범위의 면적이고 `changed`는 이동 전후 모의 화면의 픽셀 값이 달라진 개수입니다.
`paints`는 이동 직전과 직후의 **패널 배경 그리기 횟수 차이**입니다. 부모 합성은 세지 않습니다.
`own=1`에서도 이전 위치에서 드러난 윈도우 배경 157픽셀을 복원하고 새 위치의 패널 62픽셀을 합성합니다.
`Scene::check()`는 위젯 기하와 순서를 기준으로 기대 색을 별도로 계산하고,
`painted`에 든 픽셀만 복사한 모의 화면과 윈도우 캔버스가 일치하는지도 검사합니다.

[`testRender()`](../../libex2/exux/tests/render.cpp)에는 두 가지 경계 사례도 있습니다.
덮개를 `(1, 1)`로 옮겨 패널을 완전히 가린 뒤 패널을 숨기면 `painted`가 비어야 합니다.
반면 덮개까지 숨기고 같은 프레임에 `detachParent()`로 떼면 다음 순회에서 덮개를 방문할 수 없습니다.
이때는 [`vanish()`](../../libex2/extk/exwidget.cpp)가 분리 전에 덮개의 이전 영역을 부모에 알려 검은 배경을 복원합니다.

---
## 5. 버퍼 크기와 측정 범위

[ExCanvas::createMemGC()](../../libex2/extk/excanvas.cpp#L70-L94)는 `Ex_IMAGE_DIRECT_8888` 이미지에 EXGL 그리기 문맥을 연결합니다.
실제 픽셀 버퍼 크기는 `gc.bpl × gc.height`바이트입니다. 아래는 각 행의 바이트 수가 너비의 네 배인
이 테스트 장면의 계산입니다. EXGL 문맥, 영역 목록, 할당 관리 정보와 실제 장치의 출력 버퍼는 제외했습니다.

| 구성 | 픽셀 버퍼 | 합계 |
| --- | --- | ---: |
| `Scene(false)` | `ExWindow` `64 × 40 × 4` | 10,240바이트 |
| `Scene(true)` | `ExWindow`와 패널 `20 × 15 × 4` | 11,440바이트 |
| `Scene(true, true)` | `ExWindow`, 패널과 자식 `6 × 6 × 4` | 11,584바이트 |

큰 `ExWindow`에서도 계산법은 같습니다. 행 패딩이 없는 2,560 × 1,440 ARGB32 `ExWindow`는 `14,745,600`바이트,
약 14.06 MiB입니다. 전용 캔버스를 추가해도 `ExWindow`의 픽셀 버퍼는 유지됩니다.

실제 앱에서 성능을 비교할 때는 다음 조건을 기록해주세요.

- 같은 보드, 빌드 설정, 출력 해상도에서 변경 없는 프레임, 위치 이동, 내용 갱신, 크기 변경을 분리해주세요.
  [exercise()](../../libex2/exux/tests/render.cpp)의 난수 시드 42, 프레임마다 세 조작씩 300회 반복하는 구간은
  같은 컴파일 환경에서 두 경로에 같은 입력을 주는 예입니다.
- 콜백별 클립 면적과 호출 횟수, `painted.n_boxes`, 사각형 면적 합을 기록해주세요.
  [ExWindow::render(painted)](../refdoc/ko/api/ExWindow.md#render)의 실행 시간은 메모리를 처음 할당할 때와 예열이 끝난 뒤에 각각 측정하고
  표본 수, 중앙값과 95백분위수, 시간 단위를 명시해주세요. 픽셀 검증을 포함한 `Scene::check()` 시간은 별도로 측정해주세요.
- [appdemo2의 LcdOut::onFlush()](../../appdemo2/src/lcdout.cpp)는 `render(painted)` 이후에 출력 영역을 제한하고
  장치에 맞춰 복사합니다. fb0에서는 클립과 이미지를 함께 회전합니다. [출력 과정](../extk.api/intro/appdemo2-06.md)까지
  포함한 시간은 메모리 렌더링과 분리해 기록해주세요. 위의 결과만으로 실제 보드의 프레임률을 예측할 수는 없습니다.
