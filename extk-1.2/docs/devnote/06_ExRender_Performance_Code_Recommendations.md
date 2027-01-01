# ExRender 성능 개선 후보와 검증 기준

[English](en/06_ExRender_Performance_Code_Recommendations.md)

[개발 노트 목록](README.md) · [성능 측정 가이드](03_ExRender_Performance_Guide.md) · [OwnGC 적용과 진단](05_ExRender_Advanced_Guide.md)

서로 떨어진 두 표시등이 바뀌었을 때 배경까지 넓게 다시 그린다면, 먼저 갱신 영역이 어디에서 커졌는지 확인해주세요. 아래 예에서는 실제 갱신 영역이 24픽셀이고 두 영역을 감싼 사각형은 364픽셀입니다. 사각형을 하나로 줄이는 것만으로는 비용을 판단하기 어렵습니다.

[현재 렌더러의 최적화](#2-현재-구현에서-이미-하는-일)를 기준으로 [앱에서 바로 적용할 방법](#3-앱에서-먼저-시도할-변경)과 [추가 실험이 필요한 변경](#4-렌더러-변경을-검토할-때)을 구분합니다.

---
## 1. 갱신 영역을 직접 확인하기

다음 예제는 위치가 고정된 패널에서 4 × 3픽셀 영역 두 개를 지정합니다. 첫 번째 영역을 한 번 더 요청하고 한 프레임에서 처리합니다. [`ExWidget::damage(const ExBox&)`](../../libex2/extk/exwidget.cpp)는 넘겨받은 좌표를 윈도우 기준으로 사용하므로 예제의 `markLocal()`이 패널 내부 좌표를 변환합니다. `ExBox`의 마지막 두 인자는 오른쪽·아래쪽 경계이며 경계 자체는 포함하지 않습니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <cstdio>

void markLocal(ExWidget& panel, ExBox clip) {
    const ExBox limits = panel.getBox();
    clip.move(limits.l, limits.t);
    if (clip.intersect(limits)) panel.damage(clip);
}

int main() {
    ExWindow window;
    window.init("damage", 64, 40);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) return 1;
    ExWidget panel;
    const ExRect rect(10, 6, 32, 20);
    panel.init(&window, "panel", &rect);
    window.render();

    markLocal(panel, ExBox(1, 1, 5, 4));
    markLocal(panel, ExBox(25, 11, 29, 14));
    markLocal(panel, ExBox(1, 1, 5, 4));
    ExRegion painted;
    window.render(painted);
    long long pixels = 0;
    for (int32 i = 0; i < painted.n_boxes; ++i) {
        const ExBox& b = painted.boxes[i];
        pixels += static_cast<long long>(b.width()) * b.height();
    }
    const auto& bounds = painted.extent;
    const auto total = static_cast<long long>(bounds.width()) * bounds.height();
    std::printf("boxes=%d pixels=%lld bounds=%lld\n", painted.n_boxes, pixels, total);
    const bool ok = painted.n_boxes == 2 && pixels == 24 && total == 364 &&
                    painted.contain(11, 7) && painted.contain(35, 17) &&
                    !painted.contain(20, 10);
    window.render(painted);
    window.destroy();
    return ok && painted.empty() ? 0 : 2;
}
```

Linux x86-64 호스트의 `extk-1.2/`에서 실행해주세요. [성능 측정 예제와 같은 환경](03_ExRender_Performance_Guide.md#3-빌드와-실행)을 사용합니다.

```sh
(
    set -eu
    make -C libex2/target-ar -j4 CONF_X11=y RELEASE_BUILD=y all
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/06_ExRender_Performance_Code_Recommendations.md > "$work/damage.cpp"
    g++ -std=c++17 -O2 -Wall -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
        -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp \
        "$work/damage.cpp" out/rel/libex2_x11_x64.a \
        $(pkg-config --libs cairo x11 libjpeg libpng freetype2) -pthread \
        -o "$work/damage"
    DISPLAY= "$work/damage"
    rm "$work/damage.cpp" "$work/damage"
    rmdir "$work"
)
```

정상 출력은 `boxes=2 pixels=24 bounds=364`입니다. `boxes`는 사각형 수입니다. `pixels`는 [`ExRegion::boxes`](../../libex2/extk/exregion.h)의 각 면적을 더한 값이고 `bounds`는 바깥 경계 `extent`의 면적입니다. 두 면적의 단위는 픽셀입니다. 예제는 윈도우 좌표 (20, 10)이 실제 갱신 영역에 들어가지 않고 다음 프레임이 비었는지도 검사합니다.

이 예제는 **영역 누적**을 검증합니다. 실제 콘텐츠를 변경하거나 출력 장치로 전송하지 않습니다. `markLocal()`은 패널 경계까지만 자릅니다. 이동하거나 크기가 변한 패널에는 이전 위치 복구도 필요하므로 [`setPos()`와 `setSize()`의 처리 경로](05_ExRender_Advanced_Guide.md#3-캐시를-재사용하는-조건-확인하기)를 사용해주세요.

---
## 2. 현재 구현에서 이미 하는 일

**구현 완료** · `8eb306e`에서 [`ExRender`](../../libex2/extk/exrender.cpp)는 노출 영역과 불투명 영역을 따로 계산하던 `stackExpose()`와 `stackOpaque()`를 앞쪽부터 한 번 순회하는 `visit()`으로 통합했습니다. [`ExWidget`](../../libex2/extk/exwidget.cpp)은 변경 종류에 따라 복구할 범위를 정합니다. 아래 동작은 현재 코드와 [렌더링 회귀 테스트](../../libex2/exux/tests/render.cpp)에서 확인하면 됩니다.

| 위치 | 현재 동작 | 변경 시 지켜야 할 조건 |
| --- | --- | --- |
| `ExRender::render()` | 루트의 `Ex_Rebuild`가 켜졌을 때 가림을 계산합니다. 매 프레임 최종 갱신 영역을 윈도우 경계로 제한하고 요청 시 별도 `painted`에 복사합니다. | 처음에 `update`가 비어 있어도 이동이나 숨김으로 복구할 영역이 생길 수 있습니다. 가림 계산과 경계 처리가 끝난 뒤 빈 영역이면 그리기를 생략합니다. |
| `Culling4ST::visit()`과 `contents()` | 변경된 위젯의 이전·현재 범위를 합쳐 앞쪽의 불투명 영역을 뺍니다. 변경된 조상이 이미 포함한 자식의 복구 영역은 중복해서 더하지 않습니다. | 내용이 그대로인 앞쪽 위젯도 다른 위젯을 가릴 수 있습니다. `drawFunc`가 없는 위젯 자체는 불투명 영역에 기여하지 않습니다. |
| `setVisible()`과 `vanish()` | 숨길 때는 이전 범위를 보존해 실제 드러난 부분만 복구합니다. 숨긴 하위 트리에 변경이 없고 이전 범위도 비어 있으면 그 트리를 건너뜁니다. | 완전히 덮인 패널을 숨기면 `painted`가 비어도 됩니다. 숨기자마자 분리하면 이전 범위를 부모에 직접 전달해야 합니다. |
| `unlinkParent()` | 같은 부모 안에서 `toFront()`·`toBack()`으로 순서를 바꾸면 순위가 뒤바뀐 형제와 겹친 부분만 갱신 요청에 더합니다. | `exercise()`에서 순서만 바꾼 프레임은 두 패널이 겹친 10 × 10픽셀만 갱신합니다. 다른 변경도 있다면 그 영역까지 보존해야 합니다. |
| `setPos()`와 `Culling4ST::layer()` | 상대 위치와 계산된 원점이 모두 같으면 자식의 이동 처리를 생략합니다. 전용 패널을 옮겨도 기존 이미지가 새 범위를 덮고 자체 재계산이나 미처리 갱신이 없으면 픽셀을 재사용합니다. | [전용 이미지 안의 배경과 부모에 합성할 영역](05_ExRender_Advanced_Guide.md#2-캔버스의-소유권과-그리기-콜백)을 구분해주세요. 부모에 복사할 `copyRgn`에는 불투명한 자식이 그린 부분도 들어갑니다. |
| `Drawing4ST` | 전용 이미지에서 바뀐 부분을 먼저 투명하게 지웁니다. `drawWidget()`은 바깥 경계가 겹칠 때만 실제 교집합을 구하고 비어 있지 않아야 콜백을 실행합니다. | `testTranslucent()`처럼 같은 반투명 영역을 반복해서 그려도 이전 프레임의 색이 누적되지 않아야 합니다. |
| `addUpdateRegion()` | 대상 캔버스에 사각형이 두 개 이상 있고 새 사각형 하나가 그 영역에 완전히 포함되면 결합을 생략합니다. 대상이 한 개일 때는 [`ExRegion::combine()`](../../libex2/extk/exregion.cpp)이 포함 관계를 처리합니다. | 자식의 중복 판정 뒤에도 조상 캔버스를 계속 확인합니다. `testRender()` 마지막 검사는 자식의 사각형 두 개를 유지하면서 부모에 누락된 한 개를 복원합니다. |

위 [두 표시등 예제](#1-갱신-영역을-직접-확인하기)의 세 번째 요청이 마지막 행에 해당합니다. `damage(clip)`은 유효한 윈도우 좌표 영역을 전달하며 `Ex_Damaged`를 설정하지 않습니다. 따라서 두 번째 표시등도 같은 프레임에 추가할 수 있고, 첫 번째 표시등을 다시 요청해도 면적은 늘지 않습니다.

---
## 3. 앱에서 먼저 시도할 변경

### 3.1. 내용 변경과 배치 변경 구분

색이나 텍스트만 바뀌면 [`damage()`](../refdoc/ko/api/ExWidget.md#damage)를 사용해주세요. 변경 범위를 알면 이전 그림이 차지하던 부분까지 `damage(clip)`으로 지정해주세요. 다음 두 앱에서 실제 범위를 정하는 방법을 볼 수 있습니다.

- [`appdemo2`의 `WndMain::onClock()`](../../appdemo2/src/view/wndmain.cpp)은 제목 표시줄 오른쪽 200픽셀과 상태 표시줄 오른쪽 280픽셀의 갱신을 요청합니다. 두 영역 사이의 본문은 이 요청에 포함되지 않습니다.
- [`apptetris`의 `GameView::handleKey()`](../../apptetris/src/gameview.cpp)는 좌우 이동이나 회전에 성공하면 블록과 착지 표시의 이전 칸과 새 칸을 모두 갱신합니다. `invalidate()`는 배율을 적용한 왼쪽·위쪽을 내림하고 오른쪽·아래쪽을 올림합니다. [`checkRedraw()`](../../apptetris/tests/view_test.cpp)는 부분 갱신 뒤의 픽셀과 전체를 다시 그린 결과를 비교합니다.

배치를 바꿀 때는 `setPos()`, `setArea()`, `layout()` 등 그 변경을 표현하는 API를 사용해주세요. 단순히 `Ex_Rebuild`를 매번 켜면 가림 계산이 다시 실행되고 어떤 위치가 바뀌었는지는 전달되지 않습니다.

### 3.2. 한 프레임에 모으기

동시에 보여야 하는 여러 변경은 GUI 스레드에서 함께 처리한 뒤 앱의 기존 출력 시점에 렌더링해주세요. 변경할 때마다 `flush()`를 호출하면 같은 영역을 여러 번 처리할 수 있습니다. 반대로 중간 상태를 꼭 보여야 하는 애니메이션에는 무조건 합치기를 적용하지 말아주세요. 콜백 수와 함께 입력부터 첫 화면 반영까지의 지연도 비교해주세요.

[`ExWindow::flush()`](../../libex2/extk/exwindow.cpp)는 콜백에 `canvas->update`의 주소를 넘깁니다. 이 영역은 렌더링 중에 바뀌고 그리기가 끝나면 비워집니다. 두 앱의 `LcdOut::onFlush()`는 `window->render(painted)`로 이동·숨김까지 반영한 최종 영역을 별도로 받아 사용합니다.

| 앱 | 일반 출력 시 갱신 범위 |
| --- | --- |
| [`appdemo`](../../appdemo/src/lcdout.cpp) | Linux에서 `painted.extent`를 사용합니다. EXGL의 X11 출력은 `present()`가 반환한 영역을 전송합니다. Cairo의 X11 출력은 회전이 없고 경계 안에 있을 때 이 사각형을 전송하고, 그 밖에는 전체 이미지를 전송합니다. |
| [`appdemo2`](../../appdemo2/src/lcdout.cpp) | Linux에서 `painted.boxes`로 클립을 만들고 한 번에 그립니다. X11은 `blit_x11()`에서 사각형마다 `XPutImage()`를 호출합니다. Windows에서는 사각형마다 `InvalidateRect()`를 호출합니다. |

위 예제에서 픽셀당 4바이트를 복사하면 두 사각형을 따로 보낼 때 96바이트가 필요합니다. 두 영역을 감싸는 사각형 하나를 보내면 1,456바이트가 필요합니다. 실제 전송량과 호출 시간은 장치별로 측정해주세요.

#### 3.2.1. 복잡한 화면에서 갱신 영역을 묶는 기준

`extkbldr`에서 메뉴의 강조 표시를 한 줄 내리면 이전 행과 새 행만 바뀝니다. 설계 탭에서 `Ctrl++`로 빌더 글자를 키우면 도구 모음과 좌우 패널의 버튼, 레이블, 입력란이 함께 바뀝니다. 두 동작 모두 한 프레임에 처리하지만 갱신을 요청할 범위는 다릅니다.

| 화면에서 바뀌는 부분 | 갱신을 요청하는 방법 | 이유 |
| --- | --- | --- |
| [메뉴의 강조 표시](../../extkbldr/src/editwin.cpp) | `EditorMenuBar::setFocusRow()`에서 이전 행과 새 행을 각각 지정합니다. | `Home`이나 `End`로 멀리 이동해도 중간 행을 다시 그릴 필요가 없습니다. |
| [패널 안의 글자 크기](../../extkbldr/src/workbench.cpp) | `EditorView::changeFontSize()`에서 표시 중인 각 패널에 `child->damage(child->getBox())`를 먼저 요청한 뒤 `shiftFonts()`로 자식의 글자 크기를 바꿉니다. | 작은 갱신 요청을 패널 안에 묶고 문서의 글자 크기를 유지하는 미리보기는 제외합니다. |
| [팝업의 위치](../../appdemo2/src/view/popupdrag.cpp) | `PopupDrag::movePane()`에서 테두리를 포함한 이동 전후의 영역이 겹치면 두 영역을 감싸는 사각형 하나를 지정하고, 떨어져 있으면 각각 지정합니다. 여러 갱신 영역이 패널 전체를 덮으면 [`drawModalPane()`](../../appdemo2/src/view/drawing.cpp)은 글자를 그릴 때 패널 사각형 하나로 클립합니다. | 한 프레임에 여러 번 옮길 때도 제목 글자가 잘리지 않습니다. 멀리 옮길 때는 두 영역 사이의 배경을 다시 그리지 않습니다. |

[`ExRegion`](../refdoc/ko/api/ExRegion.md#exregion)은 여러 갱신 요청을 합쳐 서로 겹치지 않는 사각형으로 보관합니다. 높이와 간격이 다른 레이블을 하나씩 갱신하면 사각형이 여러 가로 띠로 나뉩니다. 그때마다 기존 영역과 새 요청을 합치고 중간 결과를 보관해야 합니다. 마지막에 패널 전체를 추가해도 앞선 연산에는 이미 시간과 공간을 썼습니다.

위치가 고정된 패널에서 많은 자식이 함께 바뀐다면 **패널 범위를 먼저 등록합니다**. [`panel.damage(panel.getBox())`](../refdoc/ko/api/ExWidget.md#damage)를 호출하면 윈도우 좌표로 패널 사각형을 지정할 수 있습니다. 이후 같은 캔버스에서 그 안에 완전히 들어오는 자식의 사각형은 갱신 영역을 더 나누지 않습니다. 자식의 속성 변경과 자체 갱신 처리는 그대로 둡니다. [Draw 콜백](../refdoc/ko/api/ExCallback.md#exdrawfunc) 밖에서 이 순서를 적용합니다.

현재 공용 풀의 가장 큰 블록은 사각형 256개를 담습니다. 입력과 중간 결과를 동시에 저장하므로 최종 사각형 수가 256개보다 적어도 공간이 부족할 수 있습니다. [`testFrameRecovery()`](../../libex2/exux/tests/render.cpp)는 서로 떨어진 1픽셀 영역 257개를 요청합니다. 공용 풀에서 공간을 확보하지 못하면 그 프레임을 폐기하고 다음 렌더링에서 전체 화면을 복구하는지 확인합니다. 별도로 연결한 고정 저장소가 넘칠 때의 처리는 [영역의 용도](../refdoc/ko/api/ExRender.md#render)에 따라 다릅니다.

묶을 범위를 정할 때는 같은 입력으로 [`render(painted)`](../refdoc/ko/api/ExWindow.md#render)를 실행해보면 됩니다. 반환값이 0인 프레임에서 `painted.n_boxes`, 각 사각형의 면적 합과 그리기 시간을 함께 비교합니다. [1장의 두 표시등](#1-갱신-영역을-직접-확인하기)처럼 사이에 빈 공간이 크면 두 영역을 그대로 두는 편이 복사할 픽셀 수를 줄입니다.

### 3.3. 그리기 순서와 투명도 유지

[`AppGl::clip(damage)`](../../appcommon/appgl.cpp)은 캔버스 원점과 갱신 영역에 맞춰 클립을 적용합니다. 한 콜백에서 서로 겹치지 않는 도형 중 색과 연산자가 같은 것만 묶어 그려보면 됩니다. 위젯 전체를 색상별로 다시 정렬하면 앞뒤 순서가 달라집니다. 반투명 도형의 겹친 부분은 같은 색이라도 두 번 합성할 때와 한 번 채울 때 결과가 다릅니다.

### 3.4. 영상 생성과 GUI 합성 분리

영상 생성이 오래 걸리면 [`ExSurface::Producer`](../../libex2/exux/exsurface.h)를 사용해 작업 스레드에서 이미지를 생성해보면 됩니다. 이때 위젯과 무관한 작업만 옮깁니다. `render4MT()`도 현재 `render()`와 같은 경로를 사용합니다. [작업 스레드와 GUI의 역할](05_ExRender_Advanced_Guide.md#4-작업-스레드에서-이미지를-만들-때)을 구분하고 제출한 프레임 수와 실제 표시 횟수를 따로 측정해주세요.

---
## 4. 렌더러 변경을 검토할 때

**남은 개선 후보** · 측정 결과에서 비용이 큰 항목부터 실험해주세요. 한 번에 한 조건만 바꾸고 현재 구현과 비교합니다.

| 측정에서 나타난 현상 | 분리해 볼 실험 | 결과를 채택하기 전에 확인할 사항 |
| --- | --- | --- |
| 가림 계산에서 변하지 않은 일반 위젯의 하위 트리를 반복 방문합니다. | 전용 캔버스가 없는 하위 트리의 불투명 영역을 저장해 재사용할 때 `startCull()` 시간, `visit()` 방문 수와 추가 메모리를 비교해주세요. | 부모 이동·클립, 형제 순서, 자식 표시와 불투명 영역이 바뀌면 저장한 값이 유효한지 확인해주세요. 새로 가려지는 뒤쪽 위젯의 가시 영역도 갱신해야 합니다. |
| 작은 사각형이 많아 출력 호출이 늘어납니다. | 앱의 출력 단계에서만 가까운 사각형을 묶어 원래 목록, 한 개의 외접 사각형과 비교해주세요. 호출 수와 추가 픽셀 수를 함께 기록해주세요. | 렌더러의 `painted`는 보존해주세요. 합친 영역의 빈틈에도 유효한 최종 이미지가 있어야 합니다. 회전과 화면 경계도 검사해주세요. |
| 패널 크기가 자주 바뀌며 재할당이 반복됩니다. | 최대 크기를 미리 확보하고 [`ExCanvas::resize()`](../../libex2/extk/excanvas.cpp)로 버퍼를 재사용할 때와 `ensureSize()`로 필요할 때 확장할 때의 할당 횟수, 이미지별 `bpl × height` 바이트와 최대 상주 메모리를 비교해주세요. | 이미지 크기와 행 간격, 투명 픽셀 초기화, 해제 시점과 `testResizeRetry()`의 실패 후 복구를 검증해주세요. |

---
## 5. 변경안 판단 순서

1. **화면 정확성**을 먼저 검증해주세요. [`testRender()`](../../libex2/exux/tests/render.cpp)에서 `painted`만 복사한 화면과 전체 캔버스의 픽셀이 일치해야 합니다. 전용 이미지 재할당 실패와 반투명 영역도 확인해주세요.
2. **한 번에 한 조건**을 바꿔주세요. 가림 계산에는 `startCull()`, 그리기에는 `Drawing4ST::startDraw()`를 기준으로 삼을 수 있습니다. 전용 레이어의 `startDraw()`는 상위 호출에 포함되므로 중첩 시간을 중복 합산하지 말아주세요. 프레임마다 로그를 출력하면 입출력 비용까지 측정됩니다.
3. **같은 입력으로 결과를 비교해주세요.** [측정 예제](03_ExRender_Performance_Guide.md#4-측정-예제)의 호출당 p50·p95, 갱신 픽셀 수, 추가 메모리와 실제 앱의 출력 지연을 함께 기록해주세요. 성능 목표는 대상 기기와 앱의 프레임·메모리 예산에 맞춰 정해주세요.

[검증 명령과 회귀 사례](05_ExRender_Advanced_Guide.md#5-적용-전후-회귀-검사) · [ExRender API](../refdoc/ko/api/ExRender.md) · [개발 노트 목록](README.md)
