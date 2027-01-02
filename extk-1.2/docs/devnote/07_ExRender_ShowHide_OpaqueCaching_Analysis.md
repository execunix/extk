# 위젯 표시·숨김과 불투명 영역의 재사용

[English](en/07_ExRender_ShowHide_OpaqueCaching_Analysis.md)

[개발 노트 목록](README.md) · [전용 캔버스](02_ExRender_OwnGC_Analysis.md) · [그림으로 보는 갱신 영역](04_ExRender_Visual_Analysis.md) · [ExWidget API](../refdoc/ko/api/ExWidget.md)

앞쪽의 불투명한 덮개와 뒤쪽 패널의 위치와 크기를 같게 맞춰주세요. 첫 화면을 그린 뒤 패널만 숨기면
`ExWindow`에서는 한 픽셀도 다시 그리지 않습니다. 덮개를 약간 옆으로 옮기고 같은 동작을 반복하면 패널이 보이던 자리만 배경으로 바뀝니다.
`setVisible(false)`를 호출한 횟수가 같아도 **다시 그릴 면적은 앞쪽 위젯의 위치와 불투명도에 따라 달라집니다.**

![같은 장면에서 형제 순서 변경, 패널 숨김, 이동으로 갱신되는 영역을 비교합니다. 가운데는 덮개를 제외한 200픽셀입니다.](img/04-03-render-frame-damage.svg)

[그림 원본 보기](img/04-03-render-frame-damage.svg)

---
## 1. 숨기는 순간과 다음 프레임

`0c60d2c`에서는 `setVisible(false)`가 `vanish()`를 호출해 보이던 위젯의
이전 `extent`를 곧바로 갱신 목록에 넣었습니다. `8eb306e`에서 입력 해제와 화면 복원을 분리했습니다.
현재 [setVisible(false)](../../libex2/extk/exwidget.cpp)로 숨긴 위젯이 트리에 남아 있으면
[Culling4ST::visit()](../../libex2/extk/exrender.cpp)이 앞쪽 형제의 불투명 영역을 확인한 뒤 복원할 픽셀을 결정합니다.
**분리할 위젯은 다음 순회에서 만날 수 없어 이전 위치를 미리 기록합니다.**

| 시점 | 위젯 상태 | 다음 단계에 필요한 정보 |
| --- | --- | --- |
| 같은 표시 상태를 다시 요청합니다. | `isFlagVisible()`과 요청값이 같으면 바로 반환합니다. | 이 호출로 새 배치 계산을 요청하지 않습니다. |
| 화면에 보이는 위젯을 숨깁니다. | `releaseInput()`으로 입력 상태를 정리하고 `setRebuildFlag()`를 호출한 뒤 `Ex_Visible`을 끕니다. `visualRgn`을 비우고 `Ex_Exposed`를 표시합니다. | 이전 `extent`는 남겨 둡니다. 숨긴 뒤에는 `isVisible()`이 거짓이라 조상 캔버스까지 요청을 전달할 수 없습니다. |
| 숨긴 위젯을 다시 표시합니다. | `Ex_Visible`을 먼저 켜고 재계산을 요청합니다. | 숨겨진 조상이 있으면 그 조상이 다시 나타날 때 하위 트리도 계산합니다. |
| `ExWindow`의 가림 계산을 실행합니다. | `visit()`이 앞쪽 형제부터 확인합니다. 조상에서 이미 처리한 변경은 자식별로 복원 영역을 또 더하지 않습니다. | 직접 바뀐 위젯에서는 이전 영역과 새로 보이는 영역을 합친 뒤 이미 쌓인 `opaqueAcc`를 뺍니다. |
| 숨김이 확정됩니다. | `hide()`가 하위 트리의 `extent`와 `visualRgn`을 비우고 `Ex_Rebuild`, `Ex_Exposed`, `Ex_Damaged`를 끕니다. | 다음 순회에서는 변경이 없고 자기 표시 비트가 꺼져 있으며 이전 영역도 비어 있으면 그 가지를 건너뜁니다. |

`hide()`는 자식의 `Ex_Visible` 비트를 바꾸지 않습니다. 부모만 숨기면 자식의 `isFlagVisible()`은 참이어도
독립 `ExWindow`까지 조상을 확인하는 [isVisible()](../../libex2/extk/exwidget.cpp)은 거짓입니다.
반면 앞쪽 형제에 완전히 가려진 일반 위젯은 두 값이 모두 참이고 `extent`도 유효할 수 있습니다.
이때 `visualRgn`이 비어 있어 그리기 콜백을 호출하지 않습니다.

### 1.1. 복원할 위치와 직접 요청한 갱신

이전 구현의 `stackExpose()`와 `stackOpaque()` 두 순회를 현재는 [visit()과 contents()](../../libex2/extk/exrender.cpp)가
앞에서 뒤로 한 번에 처리합니다. 각 캔버스에서 다음 순서로 영역을 확인하면 됩니다.

1. `getChildTail()`부터 앞쪽 형제를 방문해 `opaqueAcc`에 가림을 누적합니다. 바뀌지 않은 형제는
   기존 `extent`를 사용합니다. 다른 위치에서 요청한 갱신도 가릴 수 있어 복원 영역 밖의 형제까지 확인합니다.
2. 조상의 변경을 물려받지 않고 자체 `Ex_Exposed`가 켜진 위젯에서만 복원 영역을 추가합니다.
   숨기면 이전 `extent`, 표시하면 새 `extent`, 이동하면 두 영역의 합집합에서 `opaqueAcc`를 뺍니다.
   중간에 렌더링하지 않고 숨겼다 표시했다면 마지막 화면의 이전 영역도 남아 있습니다.
3. `startCull()`은 이렇게 모은 `exposeAcc`를 기존 `canvas->update`에 합칩니다.
   [render(painted)](../../libex2/extk/exwindow.cpp)는 윈도우 경계로 자른 결과를 그리기 전에 `painted`에 복사합니다.

따라서 완전히 가려진 패널을 숨겨도 **기존 갱신 요청은 남습니다.** 아래 예제에서 패널을 처음 숨기기 직전에
`pane.damage(ExBox(2, 2, 3, 3))`를 추가하고 첫 검사를 `painted.equal(ExRegion(ExBox(2, 2, 3, 3)))`으로
바꿔보면 됩니다. [damage(const ExBox&)](../../libex2/extk/exwidget.cpp)가 요청한 한 픽셀에는 빨간 덮개를 다시 그립니다.
인자가 없는 `pane.damage()`는 이 장면에서 `visualRgn`이 비어 있어 갱신을 추가하지 않습니다.

---
## 2. 불투명하다고 선언할 수 있는 범위

[calcOpaque()](../../libex2/extk/exwidget.cpp)는 먼저 `extent`에서 앞서 누적한 불투명 영역을 빼
그 위젯의 `visualRgn`을 구합니다. 그런 다음 뒤쪽 위젯을 얼마나 가릴지 결정합니다.

| 그리기 조건 | 뒤쪽 그림을 생략하는 범위 |
| --- | --- |
| `drawFunc`가 없습니다. | 이 위젯 자체가 추가하는 불투명 영역은 없습니다. |
| `drawFunc`가 있고 `setOpaque(true)`를 설정했습니다. | 부모로 잘린 현재 `extent` 전체입니다. 모서리와 테두리까지 매번 완전히 덮을 때만 사용해주세요. |
| `Ex_Opaque`가 꺼져 있고 `setOpaqueRegion()`에 영역을 지정했습니다. | 위젯 로컬 좌표로 옮긴 `extent`와 지정 영역의 교집합입니다. 계산 후 다시 윈도우 좌표로 옮겨 누적합니다. |
| 두 선언이 모두 비어 있습니다. | 뒤쪽 그림을 남겨 두므로 반투명한 색을 배경에 섞을 수 있습니다. |

**전체 불투명에서 부분 불투명으로 바꿀 때는 `setOpaque(false)`도 호출해주세요.**
[setOpaqueRegion()](../../libex2/extk/exwidget.cpp)은 전체 불투명 비트를 끄지 않습니다. 반대로 `setOpaque(false)`도
기존의 부분 영역을 지우지 않습니다. 이전 부분 영역까지 없애려면 `setOpaqueRegion(ExRegion())`을 사용해주세요.
두 함수는 값이 실제로 달라졌을 때 `Ex_Exposed`를 설정하고 재계산을 요청합니다.
그리기 색만 바뀌고 이 두 값이 같다면 별도로 `damage()`를 호출해주세요.

- [appdemo2의 setPaneOpaque()](../../appdemo2/src/view/drawing.cpp)는 반경이 양수인 둥근 사각형에서
  가로와 세로 직사각형을 합쳐 네 모서리를 제외합니다. 채움색이 반투명하거나 반경이 너비 또는 높이의
  절반을 넘으면 빈 영역을 등록합니다.
  [테마 변경 처리](../../appdemo2/src/view/wndmain.cpp)에서도 새 색을 기준으로 영역을 다시 계산합니다.
- [ExBasic::updateOpaque()](../../libex2/exux/exbasic.cpp)는 배경 알파가 `0xFF`이고 반경이 0이면
  위젯 전체를 불투명으로 처리합니다. `ExXmlButton`은 이 판정에서 제외합니다.
- [testTranslucent()](../../libex2/exux/tests/render.cpp)의 패널은 `ExWindow`에서 `(1, 1)`에 있습니다.
  로컬 `ExBox(2, 2, 18, 13)`의 시작점은 `ExWindow`에서 `(3, 3)`입니다.
  검은 배경 위의 `(2, 2)`는 반투명 빨강 `0xff800000`, `(3, 3)`은 불투명 초록 `0xff00ff00`입니다.
  세 번 다시 그려도 두 값이 유지돼야 합니다.

---
## 3. 독립 예제

아래 예제는 완전히 가려진 경우와 일부만 가려진 경우를 한 `ExWindow`에서 비교합니다.
두 위젯을 같은 부모에 순서대로 붙이므로 나중에 붙인 `cover`가 위에 놓입니다.
빌드 명령이 예제를 임시 디렉터리에 추출합니다. Linux x86-64 호스트에서 SDK를 활성화하지 않은 셸과
[기본 디버그 출력 경로](../../mkcore/config.mk)를 사용합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <appgl.h>
#include <cassert>

void fill(void*, ExCanvas* canvas, const ExWgtRes* w, const ExRegion* damage) {
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
    gl.clip(damage);
    cairo_set_source_rgb(gl, w->value == 2, w->value == 1, 0.);
    cairo_paint(gl);
    gl.restoreDraw();
}

int main() {
    ExWindow window;
    window.init("cover", 64, 40);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) return 1;
    window.drawFunc = ExDrawFunc(fill, static_cast<void*>(nullptr));
    window.setOpaque(true);

    ExWidget pane, cover;
    const ExRect box(1, 1, 20, 15);
    pane.init(&window, "pane", &box);
    cover.init(&window, "cover", &box);
    pane.value = 1;
    cover.value = 2;
    pane.drawFunc = ExDrawFunc(fill, static_cast<void*>(nullptr));
    cover.drawFunc = ExDrawFunc(fill, static_cast<void*>(nullptr));
    pane.setOpaque(true);
    cover.setOpaque(true);

    ExRegion painted;
    window.render(painted);
    pane.setVisible(false);
    window.render(painted);
    assert(painted.empty());

    pane.setVisible(true);
    cover.setPos(ExPoint(11, 6));
    window.render(painted);
    pane.setVisible(false);
    window.render(painted);
    ExRegion expected(ExBox(1, 1, 21, 16));
    expected.subtract(ExRegion(ExBox(11, 6, 21, 16)));
    assert(painted.equal(expected));
    assert(painted.contain(10, 6) && !painted.contain(11, 6));
    window.destroy();
}
```

`extk-1.2/`에서 다음 명령을 실행해주세요. 별도 화면 장치는 필요하지 않습니다.

```sh
(
    set -eu
    make -j4 -C libex2/target-ar CONF_X11=n RELEASE_BUILD=n
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/07_ExRender_ShowHide_OpaqueCaching_Analysis.md > "$work/hide-pane.cpp"
    g++ -std=c++17 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
        -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp "$work/hide-pane.cpp" out/dbg/libex2_fb0_x64.a \
        $(pkg-config --cflags --libs cairo libpng freetype2 libjpeg fontconfig pixman-1) \
        -lz -lpthread -lm -o "$work/hide-pane"
    "$work/hide-pane"
    rm "$work/hide-pane.cpp" "$work/hide-pane"
    rmdir "$work"
)
```

`assert`를 켜고 모든 검사를 통과하면 프로그램은 아무것도 출력하지 않고 종료합니다.
두 번째 숨김에서는 패널 300픽셀 중 100픽셀이 덮개에 가려져 있습니다.
`ExBox`는 오른쪽과 아래쪽 경계를 포함하지 않습니다. 따라서 다음 두 사각형에서 복원할 픽셀은 모두 200개입니다.

| 윈도우 좌표 | 면적 | 확인할 경계 |
| --- | ---: | --- |
| `ExBox(1, 1, 21, 6)` | 20 × 5 = 100픽셀 | `y = 5`까지는 패널 너비 전체를 복원합니다. |
| `ExBox(1, 6, 11, 16)` | 10 × 10 = 100픽셀 | `(10, 6)`은 복원하고 `(11, 6)`은 덮개가 가리므로 그대로 둡니다. |

`painted.extent`는 두 사각형과 덮개에 가려진 100픽셀까지 포함하므로 면적이 300픽셀입니다.
실제 복원 범위는 예제처럼 [ExRegion::equal()](../../libex2/extk/exregion.cpp)로 비교해주세요.

---
## 4. 한 프레임 안의 변경

`render()`를 호출하기 전에 여러 동작이 겹치면 마지막 표시 비트만으로는 갱신할 영역을 알 수 없습니다.

| 조작 | 주의할 점 | 검사 위치 |
| --- | --- | --- |
| 패널 숨김, 자식 색 변경, 패널 표시 | 숨겨진 조상 때문에 자식의 `damage()`가 `ExWindow`에 도달하지 않을 수 있습니다. 부모의 변경을 물려받은 전용 캔버스에는 `visit()`이 빈 이전 영역을 넘겨 전체를 다시 그리게 합니다. | [exercise()](../../libex2/exux/tests/render.cpp)의 연속된 `setVisible()` 호출 |
| 덮개 숨김 직후 트리에서 분리 | [vanish()](../../libex2/extk/exwidget.cpp)가 아직 유효한 이전 `extent`를 부모의 갱신 목록에 넣습니다. 이미 표시 비트가 꺼진 덮개를 거치지 않고 부모에서 요청을 시작합니다. | [testRender()](../../libex2/exux/tests/render.cpp)의 `covered.cover.detachParent()` |
| 같은 부모에서 형제 순서만 변경 | [unlinkParent()](../../libex2/extk/exwidget.cpp)가 지나가는 형제들과 이전 `extent`가 겹치는 부분만 모읍니다. 위 그림에서는 `10 × 10`픽셀입니다. 포커스와 포인터 캡처 등 입력 상태를 유지합니다. | [픽셀 검사](../../libex2/exux/tests/render.cpp)와 [포커스 검사](../../libex2/exux/tests/focus.cpp) |
| 같은 사각형을 전용 캔버스에 다시 요청 | 자식의 `update`에 이미 포함된 사각형도 부모에는 없을 수 있습니다. [addUpdateRegion()](../../libex2/extk/exwidget.cpp)은 현재 캔버스에서 합치기를 생략해도 조상까지 계속 확인합니다. | [testRender()](../../libex2/exux/tests/render.cpp)에서 `ExWindow`의 `update`만 비운 뒤 `damage(a)`를 반복하는 검사 |

---
## 5. 추가 캐시를 검토할 때

현재 [렌더러](../../libex2/extk/exrender.cpp)에서 이미 재사용하는 값과 다시 계산하는 값을 구분해주세요.

| 조건 | 재사용하는 값 | 다시 계산하는 값 |
| --- | --- | --- |
| `ExWindow`의 `Ex_Rebuild`가 꺼져 있습니다. | 이전 `visualRgn`과 전용 캔버스의 `copyRgn`을 유지합니다. | 가림 계산을 건너뜁니다. 갱신이 있으면 각 그리기 대상의 `update`와 교차해 콜백 범위를 정합니다. |
| 외부 형제만 바뀌고 전용 캔버스의 `gc`가 유효합니다. | 패널의 `Ex_Exposed`와 `Ex_Rebuild`가 꺼져 있고 조상에서 물려받은 변경도 없으면 `layerCanvas->opaque`를 재사용합니다. | `layer()`는 외부 가림을 반영해 `copyRgn`을 갱신합니다. 패널에 합성 콜백이 있을 때만 `layerCanvas->opaque`를 부모의 `opaqueAcc`에 더합니다. |
| 패널 자체가 이동했습니다. | [이전 그림을 재사용할 조건](02_ExRender_OwnGC_Analysis.md#2-이동하면-어떤-작업을-건너뛰나요)을 만족하면 내부 그리기를 생략합니다. | 원점이 달라져 내부 가림과 자식 위치는 다시 계산합니다. |

특히 `opaqueRgn`은 위젯이 로컬 좌표로 선언한 영역이고 `layerCanvas->opaque`는 내부 자식까지 반영해
윈도우 좌표로 계산한 결과입니다. 외부 형제만 바뀌는 장면에서 별도 캐시를 추가한다면 먼저
`layer()` 안의 `local.contents()`가 실제로 몇 번 호출되는지 확인해주세요.

**실험 제안** · 큰 하위 트리의 불투명 영역을 로컬 좌표로 저장해보면 됩니다.
먼저 아래 세 조건을 같은 위젯 트리와 입력 순서로 비교해주세요. 현재 렌더러에는 표시 빈도에 따라
캐시를 자동으로 켜고 끄는 정책이 없습니다.

1. 위치와 표시 상태를 고정하고 내용만 바꿔주세요. 기존 경로에서 가림 계산이 이미 생략되는지 확인해주세요.
2. 앞쪽 형제만 이동해주세요. 내부 불투명 영역을 재사용해도 외부 클립과 뒤쪽 가시 영역이 새 위치에 맞는지 검사해주세요.
3. 표시·숨김, 크기, 부모, 그리기 함수, 알파와 불투명 영역을 번갈아 바꿔주세요. 같은 프레임에 변경을 모은 경우와
   매번 렌더링한 경우를 구분해주세요. 숨겨진 동안 바뀐 자식과 조상 클립, 파괴 후 같은 주소를 재사용하는 객체도 포함해주세요.

기준 구현과 실험 구현이 그린 전체 픽셀을 비교한 뒤, 부분 전송으로 갱신한 모의 화면도 서로 대조해주세요.
두 결과가 모두 일치하면 가림 계산 호출 수, 캐시 재사용·폐기 횟수, 영역별 사각형 수와 프레임 시간 분포를 비교합니다.
[장면별 검증 방법](04_ExRender_Visual_Analysis.md#5-버퍼-크기와-측정-범위)에 기록 항목을 정리했습니다.
