# 전용 캔버스(OwnGC) 적용과 문제 진단

[English](en/05_ExRender_Advanced_Guide.md)

[개발 노트 목록](README.md) · [성능 측정 예제](03_ExRender_Performance_Guide.md) · [개선 후보와 검증 기준](06_ExRender_Performance_Code_Recommendations.md)

패널을 끌면 원래 자리에는 배경이 다시 나타나고 새 자리에는 패널과 자식 위젯이 함께 보여야 합니다. 패널을 숨긴 사이에 자식 위젯의 색을 바꿨다면 패널을 다시 표시할 때 새 색이 보여야 합니다. 전용 캔버스(OwnGC)를 적용할 때 먼저 확인할 두 가지 동작입니다.

여기서는 [`appdemo`의 `panes[0]`](../../appdemo/src/view/wndmain.cpp)과 [렌더링 회귀 테스트의 `Panel`](../../libex2/exux/tests/render.cpp)을 기준으로 일반 패널 하나에 전용 캔버스를 적용하고 오류의 원인을 찾습니다. [`ExRender`](../refdoc/ko/api/ExRender.md)와 [`ExWidget`](../refdoc/ko/api/ExWidget.md)은 `libex2`에 있습니다.

---
## 1. 적용할 패널 고르기

| 화면에서 관찰한 동작 | 먼저 확인할 사항 |
| --- | --- |
| 배경과 여러 자식이 같은 모양을 유지하면서 함께 이동합니다. | 패널 하나를 단위로 묶어 이동 중 내용 그리기를 얼마나 건너뛰는지 비교해주세요. |
| 버튼 한 개가 단색으로 켜지고 꺼집니다. | 윈도우 캔버스에 바로 그린 경우를 기준으로 삼아주세요. 색이 바뀔 때마다 전용 이미지까지 다시 그리면 합성 비용이 추가됩니다. |
| 스크롤하거나 크기를 바꿀 때 새로운 내용이 계속 노출됩니다. | 단순 이동과 분리해 측정해주세요. 새로 드러난 영역과 이미지 크기 변경 때문에 캐시를 다시 그릴 수 있습니다. |
| 영상이나 계산 결과가 작업 스레드에서 도착합니다. | 완성된 이미지만 GUI로 전달하려면 [ExSurface](../refdoc/ko/api/ExSurface.md)를 검토해주세요. |

먼저 같은 화면을 일반 위젯으로 그려 기준 이미지를 보관해주세요. 다음으로 후보 패널 한 곳만 바꾸고 동일한 조작을 재생해주세요. 자식 수나 위젯 깊이만으로 성능을 예측하기는 어렵습니다. [측정 예제](03_ExRender_Performance_Guide.md)는 같은 패널을 두 방식으로 그립니다.

---
## 2. 캔버스의 소유권과 그리기 콜백

[`ExWindow` 생성자](../../libex2/extk/exwindow.cpp)는 `Ex_HasOwnGC`를 설정합니다. 메모리에서 `window.render()`를 직접 호출할 때는 윈도우 캔버스도 초기화해주세요. 자식 패널을 별도 레이어로 다루려면 **전용 캔버스, `Ex_HasOwnGC`, 합성을 처리하는 `drawFunc`**가 함께 필요합니다.

[`appdemo`](../../appdemo/src/view/wndmain.cpp)에서 화면 아래쪽 패널의 버튼 사이를 누른 채 끌어보면 됩니다. 버튼 다섯 개가 패널과 함께 움직입니다. `WndMain::onLayout()`이 `panes[0]`에 캔버스를 마련하고 버튼을 배치합니다. `onActMain()`은 포인터의 이동량만큼 `setPos()`로 패널을 옮깁니다. `onDrawPane()`은 대상에 따라 패널을 그리거나 완성된 이미지를 부모에 합성합니다.

아래 보조 함수는 크기를 미리 정할 수 있는 패널에 사용합니다. 양의 크기로 초기화하고 그리기 콜백을 지정한 자식 패널에 첫 렌더링 전에 한 번만 호출해주세요.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <memory>

bool preparePanel(ExWidget& panel) {
    if (panel.canvas || !panel.drawFunc || panel.area.w <= 0 || panel.area.h <= 0) {
        return false;
    }
    auto buffer = std::make_unique<ExCanvas>();
    if (!buffer->init(&panel)) return false;
    panel.canvas = buffer.release();
    panel.setFlags(Ex_HasOwnGC);
    return true;
}
```

`preparePanel()`은 설명용 함수입니다. `ExCanvas::init(&panel)`이 실패하면 임시 객체가 정리됩니다. 캔버스를 패널에 넘긴 뒤에는 [`ExWgtRes::~ExWgtRes()`](../../libex2/extk/exwidget.cpp)가 `canvas`를 삭제합니다. 같은 포인터를 여러 위젯에 넣거나 스택 객체의 주소를 넘기면 안 됩니다. `destroy()`를 호출한 시점과 C++ 객체가 소멸하는 시점도 구분해주세요.

그리기 콜백에서는 다음 세 경우를 구별해주세요. [실행 가능한 `Scene::draw()`](03_ExRender_Performance_Guide.md#4-측정-예제)가 각 경우의 코드를 보여 줍니다.

| 콜백의 대상 | 처리할 작업 |
| --- | --- |
| 패널에 전용 캔버스가 없습니다. | 인자로 받은 대상에 패널 내용을 그립니다. |
| 대상이 `panel.canvas`입니다. | 전용 이미지에 패널 자체를 그립니다. 자식 순회는 렌더러가 담당합니다. |
| 패널의 전용 캔버스가 있고 대상이 그와 다릅니다. | `const ExRect r = panel.calcRect()`로 위치를 얻고 `cairo_set_source_surface(gl, AppGl::surface(panel.canvas->fbo).get(), r.x, r.y)`와 `cairo_paint(gl)`로 자식까지 그려진 이미지를 합성합니다. |

세 경우 모두 `gl.saveDraw()`와 `cairo_identity_matrix(gl)` 다음에 `gl.clip(damage)`를 호출해주세요. [`AppGl`](../../appcommon/appgl.cpp)이 캔버스 원점을 반영하고 전달받은 영역으로 그리기를 제한합니다. `calcRect()`의 윈도우 좌표에서 패널 원점을 다시 빼면 합성 위치가 어긋납니다.

**자식이 그린 픽셀도 부모에 복사해야 합니다.** [`Culling4ST::layer()`](../../libex2/extk/exrender.cpp)는 패널 배경을 그릴 `visualRgn`과 부모에 합성할 `canvas->copyRgn`을 구분합니다. 불투명한 버튼 자리는 패널 배경에서 빠져도 합성 영역에는 남습니다. 패널 앞의 다른 불투명 위젯에 가린 부분은 합성 영역에서 빠집니다. 합성 분기에서는 콜백이 받은 `damage`를 그대로 사용해주세요. `visualRgn`으로 다시 자르면 버튼 자리가 비게 됩니다.

---
## 3. 캐시를 재사용하는 조건 확인하기

[`ExWidget::setPos()`](../../libex2/extk/exwidget.cpp)는 전용 캔버스가 있는 패널을 옮길 때 부모 위젯에 가림 상태를 다시 계산해 달라고 요청합니다. [`Culling4ST::layer()`](../../libex2/extk/exrender.cpp)는 이전 `extent`를 원점 차이만큼 옮겨 새 `extent`를 포함하는지 확인합니다. 두 범위는 부모 경계로 잘린 윈도우 좌표입니다. 기존 이미지가 새 범위를 덮고 패널 자체에 `Ex_Rebuild`가 없으며 전용 캔버스의 `update`가 비어 있으면 내용을 다시 그리지 않습니다. 부모에는 여전히 이전 자리 복구와 새 자리 합성이 필요할 수 있습니다.

[`exercise()`](../../libex2/exux/tests/render.cpp)처럼 첫 화면을 그린 뒤 조작별로 `window.render(painted)`를 호출해보면 됩니다. `Scene::paneDraws`는 패널의 내용 그리기만 세므로 부모에 복사하는 횟수와 구분할 수 있습니다.

| 조작 | 확인할 결과 |
| --- | --- |
| 패널을 (1, 1)에서 (8, 5)로 옮깁니다. | 전용 캔버스를 쓰면 `paneDraws`는 그대로이고 자식도 새 위치에 보입니다. |
| 패널을 윈도우 왼쪽 밖으로 일부 옮겼다가 다시 안으로 옮깁니다. | 이전 범위에서 빠졌던 부분이 새로 보이면 현재 `extent` 전체를 전용 이미지에 다시 그립니다. |
| 자식 색을 바꾸고 `damage()`를 요청한 뒤 같은 프레임에 패널을 옮깁니다. | 이전 윈도우 좌표에 남은 갱신 요청 때문에 새 위치에서 패널 내용을 다시 그립니다. 패널 자체를 옮긴 직후 그 패널에 `damage()`를 호출해도 재계산을 요청합니다. |
| 부모를 숨기고 자식 색을 바꾼 뒤 렌더링 전에 부모를 다시 표시합니다. | 숨은 동안 자식의 갱신 요청이 조상까지 전달되지 않을 수 있습니다. 조상의 변경을 물려받은 전용 자식은 이전 범위를 비워 재사용을 막으므로 새 색이 보여야 합니다. |
| `setSize()` 또는 `setArea()`로 크기를 바꿉니다. | [`ExCanvas::ensureSize()`](../../libex2/extk/excanvas.cpp)는 먼저 `resize()`로 예약 범위 안에서 크기를 바꿉니다. 공간이 부족하면 캔버스가 직접 소유한 버퍼만 새로 할당합니다. 외부 버퍼의 예약 범위를 넘으면 실패합니다. |

위젯을 숨길 때와 부모에서 분리할 때는 복구 범위를 전달하는 방식이 다릅니다. `setVisible(false)`는 가림을 계산할 때까지 이전 범위를 보존합니다. 불투명한 위젯에 완전히 가려져 있었다면 복구할 픽셀이 없어 `painted`가 비어도 정상입니다. 숨긴 직후 `detachParent()`로 분리하면 다음 순회에서 그 위젯을 방문할 수 없으므로 [`vanish()`](../../libex2/extk/exwidget.cpp)가 이전 범위를 부모에 직접 전달합니다.

### 3.1. 증상별 진단

| 증상 | 확인할 위치와 조치 |
| --- | --- |
| 패널 또는 자식이 보이지 않습니다. | 콜백에서 대상 포인터와 `panel.canvas`를 비교해주세요. `canvas->isReady()`가 유효한지, 부모 합성 분기가 실행되는지 확인해주세요. |
| 전용 캔버스의 크기를 바꾼 뒤 빈 화면이 계속됩니다. | 재할당에 실패하면 렌더러가 전용 캔버스의 `copyRgn`, `update`, `opaque`를 비우고 합성을 건너뜁니다. 원인을 해소한 뒤 보이는 패널에 새 `damage()`를 요청해주세요. [`testResizeRetry()`](../../libex2/exux/tests/render.cpp)는 다음 렌더링에서 `isReady()`와 새 이미지 폭을 확인합니다. |
| 반투명 가장자리가 짙어지거나 배경이 사라집니다. | [`Drawing4ST::drawRecurs()`](../../libex2/extk/exrender.cpp)는 전용 이미지에서 다시 그릴 영역만 `ExglOperator::Clear`로 지웁니다. 패널에는 `setOpaque(false)`를 적용하고 실제 불투명한 내부만 패널 좌표로 `setOpaqueRegion()`에 지정해주세요. [`testTranslucent()`](../../libex2/exux/tests/render.cpp)는 세 번 갱신해도 가장자리와 내부 색이 유지되는지 검사합니다. |
| 윈도우 캔버스는 맞지만 실제 화면에 잔상이 남습니다. | 별도 `ExRegion painted`를 두고 `render(painted)` 뒤 모든 갱신 사각형이 출력 범위에 들어가는지 확인해주세요. 그리기가 끝나면 `canvas->update`는 비워집니다. [두 앱의 출력 방식](06_ExRender_Performance_Code_Recommendations.md#32-한-프레임에-모으기)을 비교해주세요. |
| 메모리가 예상보다 많이 듭니다. | `ExWindow`와 각 전용 캔버스의 `fbo.getBitsSize()`를 따로 합산해주세요. 크기가 다른 화면을 반복해 열고 닫은 후 살아 있는 위젯 수, 이미지 바이트 수, 프로세스 메모리를 구분해 기록해주세요. |

---
## 4. 작업 스레드에서 이미지를 만들 때

[`ExRender::render4MT()`](../../libex2/extk/exrender.cpp)는 호출한 스레드에서 `render()`를 그대로 실행합니다. 위젯 콜백은 병렬로 실행되지 않습니다. 위젯 상태, `damage()`와 렌더링은 GUI 스레드에서 관리해주세요.

별도로 생성할 수 있는 영상에는 [`ExSurface`](../../libex2/exux/exsurface.h)를 사용할 수 있습니다. `libexux`의 [구현](../../libex2/exux/exsurface.cpp)은 작성 중인 `back`, 전달 대기 중인 `middle`, 표시 중인 `front`를 구분합니다. 이 세 슬롯은 OwnGC 패널의 캔버스와 별개입니다.

1. GUI에서 위젯을 초기화하고 `producer()`로 얻은 핸들의 사본만 작업 스레드로 전달해주세요.
2. 작업 스레드의 `publish(width, height, paint)` 콜백 안에서 빌린 ARGB32 이미지 전체를 채워주세요. 콜백이 끝난 뒤 이미지 주소를 보관하지 말아주세요.
3. GUI 타이머에서 `present()`를 호출해주세요. 새 프레임이 있으면 최신 이미지를 가져오고 `damage()`를 요청합니다. 중간 프레임을 건너뛸 수 있으므로 제출 수와 화면 갱신 수를 따로 세어주세요.

[`testSurface()`](../../libex2/exux/tests/surface.cpp)는 `publish()`만 마쳤을 때 갱신 영역이 비어 있고, 작업 스레드가 다음 프레임을 만드는 동안 GUI가 앞서 완성한 이미지를 표시하는지 확인합니다. 다른 작성자가 이미 작업 중이거나 위젯의 `destroy()` 또는 재초기화로 핸들이 만료되면 `publish()`가 `false`를 반환합니다. 재초기화한 뒤에는 새 `producer()` 핸들을 전달해주세요.

---
## 5. 적용 전후 회귀 검사

Linux x86-64 호스트의 `extk-1.2/`에서 SDK와 `OUTDIR`을 지정하지 않고 기본 디버그 설정으로 실행해주세요.

```sh
make -C libex2/exux -j4 CONF_X11=n test
make -C libex2/exux -j4 CONF_X11=y test
```

[`extk-1.2/libex2/exux/Makefile`](../../libex2/exux/Makefile)은 각각 `out/dbg/libexux_fb0_x64/tests.bin`과 `out/dbg/libexux_x11_x64/tests.bin`을 빌드하고 실행합니다. 두 구성 모두 `libex2 + libexux tests passed`를 확인해주세요. [테스트 진입점](../../libex2/exux/tests/test.cpp)에서 `testRender()`와 `testSurface()`를 실행합니다.

[`testRender()`](../../libex2/exux/tests/render.cpp)의 `Scene::check()`는 64 × 40픽셀 `ExWindow`에서 예상 색, 캔버스의 실제 색, `painted`에 포함된 픽셀만 복사한 모의 화면을 대조합니다. 일반 패널, 전용 패널, 중첩 전용 패널에 같은 조작을 적용하며 고정 시드 42로 프레임마다 세 번씩 변경하는 300프레임 검사도 실행합니다. 화면 전체를 매번 복사하면 놓치기 쉬운 갱신 누락을 확인하는 방법입니다.

이 검사로 메모리에 그린 이미지와 갱신 영역을 확인할 수 있습니다. 실제 보드에서는 같은 조작을 반복해 화면 출력과 입력 반응도 확인해주세요. 배포 여부는 [측정 결과](03_ExRender_Performance_Guide.md#5-결과-읽기)와 [후보별 회귀 조건](06_ExRender_Performance_Code_Recommendations.md)을 함께 검토해 결정해주세요.
