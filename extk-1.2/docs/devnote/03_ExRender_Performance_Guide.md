# 전용 캔버스의 성능 측정 가이드

[English](en/03_ExRender_Performance_Guide.md)

[개발 노트 목록](README.md) · [OwnGC 적용과 진단](05_ExRender_Advanced_Guide.md) · [개선 후보와 검증 기준](06_ExRender_Performance_Code_Recommendations.md)

전용 캔버스(OwnGC)에 그린 패널을 옮길 때는 패널 내용을 다시 그리지 않고 저장한 픽셀을 부모에 합성할 수 있습니다. 패널을 다시 그리는 횟수가 줄면 화면 갱신 시간도 짧아질까요? 이 실험에서는 **내용 그리기 횟수, 부모 합성 횟수, 렌더링 시간, 추가 픽셀 버퍼 크기**를 함께 측정합니다. 단색으로 빠르게 채울 수 있는 패널은 저장한 이미지를 합성하는 데 오히려 시간이 더 걸릴 수 있습니다.

---
## 1. 어떤 개선을 측정하나요?

`8eb306e`에서 [ExRender](../../libex2/extk/exrender.cpp)는 전용 캔버스 안에서 그릴 영역과 부모에 합성할 `copyRgn`을 분리했습니다. [ExWindow::render(painted)](../../libex2/extk/exwindow.cpp#L640)로 이번 프레임에서 `ExWindow`에 반영한 영역도 얻을 수 있습니다. 이 예제는 현재 구현에서 같은 패널에 전용 캔버스를 사용할 때와 직접 그릴 때를 비교합니다.

**이동 거리가 같아도 내용이 바뀌면 캐시 재사용 조건이 달라집니다.** `move`와 `color+move`의 윈도우 갱신 면적은 같습니다. 두 경우의 `fills`를 비교하면 내용을 다시 그렸는지 알 수 있습니다. [패널의 재사용 조건](02_ExRender_OwnGC_Analysis.md#4-재사용이-깨지는-조건)과 [겹친 위젯의 예](04_ExRender_Visual_Analysis.md)도 함께 확인하면 됩니다.

---
## 2. 실험 조건

128 × 80픽셀의 검은색 `ExWindow`에 불투명한 48 × 32픽셀 패널 하나를 놓습니다. 처음에는 왼쪽 위 좌표가 (8, 12)인 녹색 패널입니다. 각 조합은 새 위젯 트리에서 시작합니다.

| 입력 | 패널에 적용할 변경 | 매 프레임 검증할 `painted` |
| --- | --- | --- |
| `move` | y는 12로 두고 x를 24와 8 사이에서 번갈아 옮깁니다. | 이전 위치와 새 위치를 합친 `[8, 72) × [12, 44)`, 2,048픽셀입니다. |
| `color` | 위치를 고정하고 빨강과 녹색을 번갈아 지정한 뒤 `damage()`를 호출합니다. | 패널 자체인 `[8, 56) × [12, 44)`, 1,536픽셀입니다. |
| `color+move` | 색상을 바꾸고 `damage()`를 호출한 다음 같은 프레임에 이동합니다. | `move`와 같은 2,048픽셀입니다. 새 위치에 변경된 색이 보여야 합니다. |
| `idle` | 첫 화면을 그린 뒤 아무것도 바꾸지 않습니다. | 빈 영역입니다. 두 방식 모두 패널을 그리거나 합성하지 않습니다. |

`plain`은 윈도우 캔버스에 직접 그리고 `own`은 패널에 `Ex_HasOwnGC`와 전용 캔버스를 추가합니다. 두 경우 모두 같은 [그리기 경로](../../libex2/extk/exrender.cpp)를 사용합니다. `render4MT()`도 `render()`를 호출하는 호환용 진입점입니다.

---
## 3. 빌드와 실행

Linux x86-64 호스트의 `extk-1.2/`에서 실행해주세요. SDK를 활성화하지 않고 기본 `OUTDIR`을 사용합니다. GNU Make, C++17을 지원하는 g++, pkg-config, 프로젝트의 개발 패키지를 준비해주세요. [코어 정적 라이브러리 Makefile](../../libex2/target-ar/Makefile)과 [빌드 설정](../../mkcore/config.mk)에서 확인하면 됩니다.

아래 명령은 이 문서의 첫 번째 C++ 코드 블록을 임시 디렉터리로 추출해 실행합니다. `CONF_X11=y`에 맞춰 예제에도 `-DCONF_X11`을 지정합니다. 네이티브 윈도우를 열지 않으므로 X 서버가 없어도 됩니다.

```sh
(
    set -eu
    make -C libex2/target-ar -j4 CONF_X11=y RELEASE_BUILD=y all
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/03_ExRender_Performance_Guide.md > "$work/bench.cpp"
    g++ -std=c++17 -Wall -O2 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
        -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp \
        "$work/bench.cpp" out/rel/libex2_x11_x64.a \
        $(pkg-config --libs cairo x11 libjpeg libpng freetype2) -pthread \
        -o "$work/bench"
    DISPLAY= "$work/bench"
    rm "$work/bench.cpp" "$work/bench"
    rmdir "$work"
)
```

성공하면 `plain move`부터 `own idle`까지 여덟 줄을 출력합니다. 초기화, 픽셀, 갱신 영역, 그리기·합성 횟수 또는 마지막 빈 프레임 검사에 실패하면 그 조합을 표준 오류로 알리고 0이 아닌 상태로 종료합니다. 실패하면 임시 파일이 남으므로 출력과 함께 확인해주세요.

---
## 4. 측정 예제

첫 렌더링과 준비 구간 32프레임을 제외하고 256프레임을 측정합니다. `steady_clock`으로 [`ExWindow::render(painted)`](../refdoc/ko/api/ExWindow.md#render)를 한 번 호출할 때마다 걸린 시간을 잽니다. 상태 변경과 픽셀 검사는 측정 구간 밖에서 합니다. `painted`는 `window.canvas->update`와 별개의 객체입니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <appgl.h>
#include <cairo/cairo.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>

struct Scene {
    ExWindow window;
    ExWidget panel;
    int fills = 0, copies = 0;

    ~Scene() { window.destroy(); }

    void draw(ExCanvas* target, const ExWgtRes* w, const ExRegion* damage) {
        if (!target->prepare<AppGl>()) return;
        AppGl& gl = target->gc<AppGl>();
        if (!gl.saveDraw()) return;
        cairo_identity_matrix(gl);
        gl.clip(damage);
        if (w == &window) {
            cairo_set_source_rgb(gl, 0, 0, 0);
        } else if (panel.canvas && target != panel.canvas) {
            ++copies;
            const auto r = panel.calcRect();
            cairo_set_source_surface(gl, AppGl::surface(panel.canvas->fbo).get(), r.x, r.y);
        } else {
            ++fills;
            cairo_set_source_rgb(gl, panel.value, 1 - panel.value, 0);
        }
        cairo_paint(gl);
        gl.restoreDraw();
    }

    bool init(bool own) {
        window.init("bench", 128, 80);
        const ExRect r(8, 12, 48, 32);
        panel.init(&window, "panel", &r);
        panel.value = 0;
        window.drawFunc = ExDrawFunc(this, &Scene::draw);
        panel.drawFunc = ExDrawFunc(this, &Scene::draw);
        panel.setOpaque(true);
        window.canvas = new ExCanvas;
        if (!window.canvas->init(&window)) return false;
        if (own) {
            panel.canvas = new ExCanvas;
            if (!panel.canvas->init(&panel)) return false;
            panel.setFlags(Ex_HasOwnGC);
        }
        window.render();
        return true;
    }

    bool check() const {
        const auto& image = window.canvas->fbo;
        const ExBox box(panel.area);
        const uint32 color = panel.value ? 0xffff0000U : 0xff00ff00U;
        for (int y = 0; y < image.height; ++y) {
            const auto* row = reinterpret_cast<const uint32*>(image.bits + y * image.bpl);
            for (int x = 0; x < image.width; ++x) {
                if (row[x] != (box.contain(x, y) ? color : 0xff000000U)) return false;
            }
        }
        return true;
    }
};

struct Scenario {
    const char* name;
    bool recolor;
    bool move;
};

bool run(bool own, const Scenario& action) {
    Scene s;
    if (!s.init(own)) return false;
    using Clock = std::chrono::steady_clock;
    constexpr int warm = 32, count = 256;
    std::array<long long, count> ns{};
    ExRegion painted;
    for (int i = 0; i < warm + count; ++i) {
        if (i == warm) s.fills = s.copies = 0;
        if (action.recolor) {
            s.panel.value ^= 1;
            s.panel.damage();
        }
        if (action.move) s.panel.setPos(ExPoint(i % 2 ? 8 : 24, 12));
        const auto start = Clock::now();
        s.window.render(painted);
        const auto elapsed = Clock::now() - start;
        if (!s.check()) return false;
        if (action.move || action.recolor) {
            if (!(painted == ExBox(8, 12, action.move ? 72 : 56, 44))) return false;
        } else if (!painted.empty()) {
            return false;
        }
        if (i >= warm) {
            ns[i - warm] = std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
        }
    }
    s.window.render(painted);
    const int framesChanged = action.move || action.recolor ? count : 0;
    const int expectedFills = own && !action.recolor ? 0 : framesChanged;
    const int expectedCopies = own ? framesChanged : 0;
    if (!painted.empty() || s.fills != expectedFills || s.copies != expectedCopies) return false;
    std::sort(ns.begin(), ns.end());
    const auto* gc = s.panel.canvas;
    std::printf("%s %s p50=%lld p95=%lld ns fills=%d copies=%d extra=%zu B\n",
                own ? "own" : "plain", action.name,
                ns[(count * 50 + 99) / 100 - 1], ns[(count * 95 + 99) / 100 - 1],
                s.fills, s.copies, gc ? gc->fbo.getBitsSize() : size_t{0});
    return true;
}

int main() {
    constexpr Scenario actions[] = {
        {"move", false, true}, {"color", true, false},
        {"color+move", true, true}, {"idle", false, false}
    };
    for (const auto& action : actions) {
        for (const bool own : {false, true}) {
            if (!run(own, action)) {
                std::fprintf(stderr, "check failed: own=%d action=%s\n", own, action.name);
                return EXIT_FAILURE;
            }
        }
    }
}
```

---
## 5. 결과 읽기

- 측정값 256개를 오름차순으로 정렬했을 때 `p50`은 128번째 값이고 `p95`는 244번째 값입니다. 단위는 호출당 나노초(ns)입니다. 나노초 표기는 시계의 실제 분해능을 보장하지 않습니다.
- `fills`는 패널의 색을 직접 채운 횟수이고 `copies`는 패널의 전용 이미지를 부모에 합성한 횟수입니다. 배경 그리기는 두 카운터에서 제외하지만 렌더링 시간에는 포함됩니다.
- `extra`는 패널 전용 [`ExImage::getBitsSize()`](../../libex2/extk/eximage.h)의 바이트(B) 수입니다. 한 행의 실제 길이 `bpl`에 높이를 곱합니다. 공통으로 쓰는 윈도우 이미지, Cairo 객체, 영역 배열과 할당기 비용은 제외합니다.

### 5.1. 현재 구현의 측정 결과

2026-12-21에 `dev-test`의 `36224a9`를 기준으로 리스너 변경이 포함된 작업 트리에서 측정했습니다. [렌더러 소스](../../libex2/extk/exrender.cpp)는 `8eb306e`와 같습니다. Linux x86-64, Intel Xeon Gold 5420+, g++ 14.2.0, Cairo 1.18.4, C++17, `-O2`, X11용 정적 라이브러리에서 메모리 캔버스만 사용했습니다.

위 빌드 명령의 `DISPLAY= "$work/bench"` 한 줄을 다음 반복문으로 바꾸면 같은 순서로 9회 실행합니다. Linux의 `taskset`으로 이 호스트에서 사용 가능한 논리 CPU 7에 고정했습니다. 다른 환경에서는 `taskset -cp $$`로 사용할 수 있는 CPU 번호를 확인해주세요.

```sh
for run in 1 2 3 4 5 6 7 8 9; do
    DISPLAY= taskset -c 7 "$work/bench"
done
```

표의 p50과 p95는 9회 실행에서 얻은 값을 열별로 정렬해 구한 중앙값입니다. 횟수는 준비 구간을 제외한 한 번의 실행에서 센 합계입니다. 9회 모두 픽셀, 갱신 영역과 횟수 검사를 통과했습니다.

| 조합 | p50 (ns) | p95 (ns) | `fills` (회) | `copies` (회) | `extra` (B) |
| --- | ---: | ---: | ---: | ---: | ---: |
| `plain move` | 2,338 | 2,473 | 256 | 0 | 0 |
| `own move` | 3,238 | 3,713 | 0 | 256 | 6,144 |
| `plain color` | 1,145 | 1,228 | 256 | 0 | 0 |
| `own color` | 3,866 | 4,124 | 256 | 256 | 6,144 |
| `plain color+move` | 2,311 | 2,416 | 256 | 0 | 0 |
| `own color+move` | 5,091 | 5,393 | 256 | 256 | 6,144 |
| `plain idle` | 33 | 40 | 0 | 0 | 0 |
| `own idle` | 34 | 36 | 0 | 0 | 6,144 |

- **위치만 변경** — `own move`에서 패널을 다시 채우는 작업은 256회 모두 생략했습니다. 그래도 부모에 256회 합성하고 이전 자리를 복원합니다. 이 단색 장면에서는 직접 그릴 때보다 p50이 900 ns 길었습니다.
- **색상과 위치를 함께 변경** — [이동 전에 요청한 갱신](../../libex2/extk/exrender.cpp#L105)이 남아 있으면 새 위치에 맞게 전용 캔버스를 다시 그립니다. `own color+move`는 `own move`와 같은 2,048픽셀을 `ExWindow`에 반영하면서 패널도 매번 채웠습니다. 두 행의 차이에는 전용 버퍼 지우기와 그리기 등 여러 작업이 포함됩니다.
- **변경 없음** — [렌더링 진입점](../../libex2/extk/exrender.cpp#L212)에서 가림 재계산과 그리기를 모두 건너뜁니다. 빈 프레임에서도 호출과 시계 읽기 비용이 남으며, 전용 캔버스는 6,144 B의 버퍼를 계속 보유합니다.

이전 기록은 AMD Ryzen 7 PRO 4750G, Linux x86-64, g++ 13.3.0, Cairo 1.18.0, `-O2`, X11 정적 빌드에서 CPU 주파수와 부하를 고정하지 않고 한 번 실행한 값입니다. 이동 시 직접 그리기와 전용 캔버스의 p50/p95는 각각 1,854/1,913 ns, 2,715/3,036 ns였고, 색상 변경 시에는 902/932 ns, 3,156/3,196 ns였습니다. 두 호스트의 시간 차이로 코드 변경에 따른 속도 향상을 계산할 수는 없습니다.

---
## 6. 실제 화면으로 확장하기

1. **측정 순서를 바꿔주세요.** 같은 호스트에서 여러 번 실행하고 `plain`과 `own`의 순서도 바꿔보면 됩니다. CPU, 컴파일러, Cairo 버전, 최적화 옵션, 화면 크기와 실행별 p50·p95를 함께 기록해주세요. 매 프레임 전체 이미지를 읽는 검사도 다음 프레임의 캐시에 영향을 줄 수 있습니다.
2. **비용의 원인을 좁혀주세요.** 이동 경로와 패널 크기는 그대로 두고 단색으로 채우던 자리에 실제 앱의 텍스트와 도형을 그려보면 됩니다. 그때는 `check()`도 새 그림에 맞춰 수정하거나 직접 그린 기준 이미지와 비교해주세요. 측정 기준은 [영역과 그리기 비용을 분리하는 방법](06_ExRender_Performance_Code_Recommendations.md)에서 확인하면 됩니다.
3. **화면 출력 시간은 따로 측정해주세요.** 이 예제에서 측정한 시간은 메모리 캔버스에 그리는 데 걸린 시간입니다. [`LcdOut::onFlush()`](../../appdemo2/src/lcdout.cpp)는 렌더링 뒤 클리핑과 화면별 출력을 처리합니다. 실제 앱에서 이 전체 구간과 `render(painted)`를 따로 재면 전송 비용을 구분할 수 있습니다. 출력 요청이 반환되는 시각과 패널에 표시가 끝나는 시각도 다를 수 있으므로 이 예제의 역수를 기기 FPS로 보고하지 말아주세요.

[ExRender API](../refdoc/ko/api/ExRender.md) · [픽셀 회귀 테스트](../../libex2/exux/tests/render.cpp) · [OwnGC 적용과 진단](05_ExRender_Advanced_Guide.md)
