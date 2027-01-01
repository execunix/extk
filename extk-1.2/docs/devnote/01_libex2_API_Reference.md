# libex2 실습과 API 안내

[English](en/01_libex2_API_Reference.md)

[개발 노트 목록](README.md) · [libex2 계층도](../refdoc/ko/api/ClassHierarchy.md#libex2) · [툴킷 계층도](../refdoc/ko/api/ClassHierarchy.md#libexux) · [함수별 레퍼런스](../refdoc/ko/api/README.md) · [한영 API 색인](../refdoc/README.md) · [22편 · 통합 설계](22_Integrated_Design.md)

[libex2](../../libex2/)는 위젯 트리, `ExWindow`, 렌더링과 이벤트 루프를 제공합니다. 첫 예제에서는 위젯을 활성화한 뒤 메모리 캔버스의 색이 바뀌는지 확인합니다. 아래 표에서 실습, 클래스 선언, 빌드 방법으로 바로 이동할 수 있습니다.

| 목적 | 바로 가기 |
| --- | --- |
| 윈도우를 열지 않고 위젯 동작을 확인합니다. | [메모리 캔버스에서 실행하기](#1-메모리-캔버스에서-실행하기) · [위젯의 생성과 파괴](#2-위젯의-생성과-파괴) · [콜백과 수명](#6-콜백과-수명) |
| 그리기와 입력 처리를 살펴봅니다. | [좌표와 영역](#3-좌표와-영역) · [렌더링과 화면 표시](#4-렌더링과-화면-표시) · [색상과 이미지](#5-색상과-이미지) · [메시지, 타이머와 작업 스레드](#7-메시지-타이머와-작업-스레드) |
| 공개 헤더와 선언을 찾습니다. | [API 상세 참조](#9-api-상세-참조) · [절별 목차](#목차) · [헤더 구성](#91-헤더-구성) |
| 예제 앱을 빌드합니다. | [libex2만 사용하는 앱](#9231-libex2만-사용하는-앱) · [툴킷 앱과 PNG 저장](#9232-툴킷으로-x11-윈도우-표시와-png-저장) · [빌드와 실행](#9233-빌드와-실행) |
| 실행 중 문제를 진단합니다. | [문제를 좁히는 순서](#8-문제를-좁히는-순서) · [주의 사항](#924-주의-사항) |

---
## 1. 메모리 캔버스에서 실행하기

초록색 영역에 포커스를 주고 활성화하면 빨간색으로 바뀝니다. 수신자를 파괴한 뒤 같은 입력을 보내면 빨간색이 유지되고 다시 그릴 영역도 생기지 않습니다. 이 동작을 메모리에서 재현하면서 **위젯 트리, 리스너 수명, 갱신 영역**이 어떻게 연결되는지 살펴보겠습니다.

위젯과 이벤트에는 [extk2.h](../../libex2/extk/extk2.h)를, 그리기에는 [appgl.h](../../appcommon/appgl.h)와 `<cairo/cairo.h>`를 포함합니다. [ExFocusScope](../../libex2/extk/exfocus.h)로 선택 가능한 위젯에 포커스를 주고 [ExLink](../../libex2/excu/exlink.h)로 연결 상태를 확인합니다. [회귀 테스트](../../libex2/exux/tests/render.cpp)처럼 윈도우를 띄우지 않고 메모리 캔버스에서 색상과 좌표를 검사합니다.

| 순서 | 조작 | 확인할 결과 |
| --- | --- | --- |
| 1 | 160 × 96픽셀 `ExWindow`에 48 × 24픽셀 위젯을 배치합니다. | 첫 프레임의 (10, 12)는 초록색입니다. |
| 2 | 변경 없이 다시 그립니다. | `painted.empty()`가 참입니다. |
| 3 | `focus.activate(key)`로 `Ex_CbActivate`를 보냅니다. | 수신자가 `value`를 바꾸고 `damage()`를 호출합니다. 위젯 영역만 빨간색으로 바뀝니다. |
| 4 | 수신자를 파괴하고 다시 활성화합니다. | 포커스를 받은 위젯은 남아 있지만 연결이 끊겨 호출 횟수는 1로 유지됩니다. |

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <appgl.h>
#include <cairo/cairo.h>
#include <cassert>
#include <cstdio>

struct Receiver : ExWidget {
    int count = 0;

    uint32 activate(ExWidget* sender, ExCbInfo*) {
        ++count;
        sender->value = 2;
        sender->damage();
        return Ex_Continue;
    }
};

void paint(void*, ExCanvas* target, const ExWgtRes* widget, const ExRegion* clip) {
    if (!target->prepare<AppGl>()) return;
    AppGl& gl = target->gc<AppGl>();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(clip);
    cairo_set_source_rgb(gl, widget->value == 2, widget->value == 1, 0);
    cairo_paint(gl);
    gl.restoreDraw();
}

int main() {
    ExWindow window;
    window.init("example", 160, 96);
    window.canvas = new ExCanvas;
    if (!window.canvas->init(&window)) {
        window.destroy();
        return 1;
    }
    window.drawFunc = ExDrawFunc(paint, static_cast<void*>(nullptr));
    window.setOpaque(true);

    ExWidget field;
    const ExRect area(10, 12, 48, 24);
    field.init(&window, "field", &area);
    field.drawFunc = ExDrawFunc(paint, static_cast<void*>(nullptr));
    field.value = 1;
    field.setOpaque(true);
    field.setFlags(Ex_Selectable);

    Receiver receiver;
    receiver.init(nullptr, "receiver");
    const auto link = field.link(&receiver, &Receiver::activate, Ex_CbActivate);
    ExFocusScope focus(window);
    focus.move(1);
    assert(window.getFocused() == &field && link.linked());

    const auto pixel = [&window](int x, int y) {
        const auto& fbo = window.canvas->fbo;
        return reinterpret_cast<const uint32*>(fbo.bits + y * fbo.bpl)[x];
    };
    ExRegion painted;
    if (window.render(painted) != 0U) return 1;
    assert(painted.contain(10, 12));
    assert(pixel(10, 12) == ExARGB(255, 0, 255, 0));
    if (window.render(painted) != 0U) return 1;
    assert(painted.empty());

    ExMsg key(window.getHwnd(), WM_KEYDOWN, VK_RETURN);
    focus.activate(key);
    if (window.render(painted) != 0U) return 1;
    assert(receiver.count == 1 && painted == ExBox(area));
    assert(pixel(10, 12) == ExARGB(255, 255, 0, 0));
    assert(painted.contain(57, 35) && !painted.contain(58, 36));

    receiver.destroy();
    focus.activate(key);
    if (window.render(painted) != 0U) return 1;
    assert(!link.linked() && receiver.count == 1 && painted.empty());
    std::printf("count=%d linked=%d empty=%d\n",
                receiver.count, link.linked(), painted.empty());
    window.destroy();
}
```

Linux x86-64 호스트의 `extk-1.2/`에서 다음 명령을 실행해주세요. SDK를 활성화하지 않은 셸에서 기본 디버그 경로와 fb0 구성을 사용합니다. `AppGl`로 Cairo 그리기 함수를 호출하는 예제는 `-DCONF_CAIRO=1`을 지정해 `appcommon/appgl.cpp`와 함께 컴파일합니다. `pkg-config`로 Cairo, JPEG, PNG, FreeType 개발 패키지를 찾을 수 있어야 합니다.

```sh
(
    set -eu
    make -C libex2/target-ar CONF_X11=n all
    work=$(mktemp -d)
    awk '/^```cpp$/ {code=1; next} code && /^```$/ {exit} code {print}' \
        docs/devnote/01_libex2_API_Reference.md > "$work/field.cpp"
    g++ -std=c++17 -Wall -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
        -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp \
        "$work/field.cpp" out/dbg/libex2_fb0_x64.a \
        $(pkg-config --libs cairo libjpeg libpng freetype2) -pthread \
        -o "$work/field"
    "$work/field"
    rm "$work/field.cpp" "$work/field"
    rmdir "$work"
)
```

성공하면 `count=1 linked=0 empty=1`을 출력합니다. `assert`로 픽셀과 영역을 검사하므로 컴파일할 때 `NDEBUG`를 정의하지 말아주세요. X11 구성을 확인하려면 `CONF_X11=y`, `-DCONF_X11`, `out/dbg/libex2_x11_x64.a`를 함께 사용하고 링크 라이브러리에 `x11`을 추가해주세요.

이 예제는 키 메시지를 직접 만들어 `activate()`를 호출합니다. 실제 앱에서는 키를 처리할 때 [dispatchKey()](../refdoc/ko/api/ExFocusScope.md#dispatchkey)의 결과를 확인하고, 처리되지 않은 키 중 활성화에 사용할 키를 앱에서 선택해주세요.

---
## 2. 위젯의 생성과 파괴

[ExObject](../../libex2/excu/exobject.h)에서 `ExWgtRes`, [ExWidget](../refdoc/ko/api/ExWidget.md), [ExWindow](../refdoc/ko/api/ExWindow.md) 순으로 파생됩니다. `field`와 `receiver`는 모두 `ExWidget`의 API를 제공하지만 예제에서 `ExWindow`의 자식은 `field` 하나입니다. 리스너를 연결하는 동작은 부모를 바꾸지 않습니다.

| 작업 | 사용 방법과 수명 |
| --- | --- |
| 스택에 위젯을 둡니다. | `init(parent, name, &area)`으로 연결합니다. 지역 객체가 범위를 벗어나기 전에 부모나 그 위젯의 `destroy()`를 호출해 트리에서 분리해주세요. |
| 동적으로 생성합니다. | `ExWidget::create()`가 만든 객체에는 `Ex_FreeMemory`가 설정됩니다. 파괴된 객체는 [ExApp::collect()](../../libex2/extk/exapp.cpp)가 회수하므로 직접 해제하지 말아주세요. |
| 자식 순서를 바꿉니다. | `getChildHead()`와 `getChildTail()`로 양 끝을 찾고 `toFront()` 또는 `toBack()`으로 겹침 순서를 바꿔주세요. |
| 표시와 입력을 설정합니다. | `setVisible()`로 표시를 전환하고 `setFlags(Ex_Selectable)`로 선택을 허용합니다. [available()](../refdoc/ko/api/ExFocusScope.md#available)은 `ExWindow`까지의 경로에서 숨김, `Ex_Ghost`, `Ex_Blocked`, `Ex_Destroyed`도 검사합니다. |
| 객체를 파괴합니다. | [destroy()](../refdoc/ko/api/ExWidget.md#destroy)는 자식부터 수명 토큰을 무효화하고 부모에서 분리합니다. `onWidgetDestroyed()`와 `Ex_CbDestroyed` 통지를 거쳐 연결을 정리합니다. |

예제의 `window.canvas`에는 `ExWindow`가 소유하는 전용 객체를 지정했습니다. [ExWgtRes 소멸자](../../libex2/extk/exwidget.cpp)가 `canvas`를 삭제하므로 지역 변수의 주소를 대입하거나 하나의 포인터를 두 위젯에 함께 대입하지 말아주세요.

---
## 3. 좌표와 영역

[기하 타입](../../libex2/extk/exgeomet.h)의 좌표와 크기는 `int32`입니다. 예제에서 `field`는 원점에 있는 `ExWindow`의 직계 자식이므로 `ExBox(area)`를 그 갱신 영역과 바로 비교할 수 있습니다.

| 타입 | 값의 의미 | 예제에서의 결과 |
| --- | --- | --- |
| `ExPoint(x, y)`, `ExSize(w, h)` | 위치와 크기를 각각 표현합니다. | 위치는 (10, 12), 크기는 48 × 24입니다. |
| `ExRect(x, y, w, h)` | 위젯의 `area`는 부모 기준 위치와 크기입니다. | `ExRect(10, 12, 48, 24)`입니다. |
| `ExBox(l, t, r, b)` | 오른쪽과 아래 경계를 제외합니다. | `ExBox(10, 12, 58, 36)`의 마지막 픽셀은 (57, 35)입니다. |
| [ExRegion](../../libex2/extk/exregion.h) | 여러 사각형을 합치거나 빼서 불연속 영역을 나타냅니다. | 한 사각형이면 `painted == ExBox(area)`로 비교할 수 있습니다. |

- 부모가 (20, 5)에 있는 패널이라면 같은 `field`의 왼쪽 위는 `ExWindow`에서 (30, 17)입니다. [damage(clip)](../refdoc/ko/api/ExWidget.md#damage)에 **윈도우 좌표**를 전달해주세요. 위젯 전체가 바뀌었을 때는 인자 없는 `damage()`로 충분합니다.
- `combine()`은 합집합, `intersect()`는 교집합, `subtract()`는 차집합을 현재 영역에 저장합니다. `contain(x, y)`는 점의 포함 여부를 반환하고 `contain(box)`는 겹침 정도를 반환합니다. 떨어진 영역 사이의 빈 공간은 [외접 사각형](06_ExRender_Performance_Code_Recommendations.md)에만 포함될 수 있습니다.
- 회전이나 반전이 있으면 [ExScreenTransform](../refdoc/ko/api/ExScreenTransform.md)의 `toLogical()`로 입력 픽셀을, `toPhysical()`로 출력 범위를 변환해주세요. 점은 픽셀 인덱스이고 사각형은 경계이므로 각 타입에 맞는 오버로드를 사용해주세요.

---
## 4. 렌더링과 화면 표시

[ExWindow::init()](../refdoc/ko/api/ExWindow.md#init)은 논리 크기를 설정합니다. 네이티브 윈도우를 사용하는 앱에서는 생성 메시지를 받을 필터를 먼저 등록한 다음 `showWindow()`나 [showFullScreen()](../refdoc/ko/api/ExWindow.md#showfullscreen)을 호출해주세요. 위의 메모리 실습은 이 단계를 생략하고 직접 캔버스를 초기화합니다.

| 단계 | 확인할 값 |
| --- | --- |
| 변경 요청 | 내용이 바뀌면 `damage()`를 호출해주세요. 위치나 크기를 바꿀 때는 `setPos()`, `setSize()` 또는 `setArea()`를 사용해주세요. `area`에 직접 쓰면 이동에 필요한 영역 계산을 건너뛸 수 있습니다. |
| 가시 영역 계산 | [Culling4ST](../../libex2/extk/exrender.cpp)가 앞에 있는 위젯의 불투명 영역을 누적합니다. 전체를 불투명하게 채우는 위젯에만 `setOpaque(true)`를 적용해주세요. 부분적으로 가리는 범위는 위젯 기준 `setOpaqueRegion()`으로 지정합니다. |
| 그리기 | `Drawing4ST`가 뒤에서 앞으로 `drawFunc`를 호출합니다. `gl.clip(clip)`으로 콜백의 클립을 적용하면 `cairo_paint()`도 그 영역 안에만 그립니다. |
| 결과 전달 | `window.render(painted)`는 백버퍼를 갱신하고 최종 영역을 `painted`에 기록합니다. [캔버스](../../libex2/extk/excanvas.h)의 `update`와 별개인 `ExRegion`을 넘겨주세요. 실제 표시 경로는 [flush()](../refdoc/ko/api/ExWindow.md#flush)와 앱의 `flushFunc`에서 확인하면 됩니다. |

[ExRender](../refdoc/ko/api/ExRender.md)의 `render4MT()`는 `render()`를 호출하는 호환 함수입니다. 위젯 콜백은 GUI 스레드에서 실행합니다. 내용이 바뀌지 않은 패널을 옮길 때 부모에 합성할 픽셀은 [OwnGC](02_ExRender_OwnGC_Analysis.md)의 `copyRgn`에서 확인하면 됩니다. 작업 스레드에서 다음 이미지를 만들 때는 [ExSurface](../refdoc/ko/api/ExSurface.md)를 사용할 수 있습니다.

### 4.1. 전체 화면을 요청할 때

`bool showFullScreen(ulong type = 0UL, ...)`은 첫 표시와 기존 윈도우 전환에 사용할 수 있습니다. 반환값을 확인하고 `isFullScreen()`으로 요청 상태를 읽어주세요. 실제 표시 크기를 확인하려면 백엔드가 크기 변경을 처리한 뒤 윈도우와 캔버스를 함께 비교해주세요.

| 구성 | 기준 크기와 확인 방법 |
| --- | --- |
| fb0 | `ExApp::smSize`에 지정한 논리 크기를 사용합니다. 미설정 시 초기화한 논리 크기를 유지합니다. |
| X11 | 루트 윈도우 크기를 기준으로 요청합니다. 윈도우 관리자의 비동기 응답까지 고려한 [검사 코드](../../libex2/exux/tests/x11/fullscreen.cpp)에서 확인하면 됩니다. |
| Windows | 대상 모니터 전체 영역에 맞춥니다. 빌드와 실행 환경은 [appdemo2 설명서](../refdoc/ko/app/appdemo2.md)에서 확인하면 됩니다. |

---
## 5. 색상과 이미지

[eximage.h](../../libex2/extk/eximage.h)에서 색상 매크로와 `ExImage`를 함께 제공합니다. 픽셀 한 점을 검사할 때는 정수의 채널 순서, 메모리의 행 간격, 알파 처리 방식을 구분해주세요.

| 목적 | 확인할 API와 주의점 |
| --- | --- |
| 채널 결합 | `ExRGB(255, 0, 0)`은 `0x00ff0000`입니다. 불투명한 빨강은 `ExRGBA(255, 0, 0, 255)` 또는 `ExARGB(255, 255, 0, 0)`으로 만들어주세요. |
| 채널 추출과 변환 | `ExAValue`, `ExRValue`, `ExGValue`, `ExBValue`로 채널을 읽습니다. `Ex8888to565`와 `Ex565to8888`을 거치면 낮은 비트와 알파 정보가 사라집니다. |
| 반투명 색상 | 채널 조합 매크로는 RGB에 알파를 곱하지 않습니다. Cairo ARGB32 버퍼에 직접 기록할 때는 알파를 미리 곱한 값을 써주세요. Cairo로 그릴 때는 `cairo_set_source_rgba()`를 사용할 수 있습니다. |
| 이미지 파일 읽기 | [load(path, true)](../../libex2/extk/eximage.cpp)는 정보 조회에 사용합니다. 픽셀이 필요하면 `load(path)`의 성공 여부와 `bits`를 확인해주세요. 기존 이미지를 다시 불러올 때는 이전 버퍼가 해제될 수 있습니다. |
| 버퍼 접근 | `getBitsSize()`는 `bpl × height` 바이트입니다. `AppGl`이 그리기를 마친 뒤 예제처럼 `bits + y * bpl`에서 행을 찾습니다. EXGL 표면이 필요한 함수에는 `&fbo`를 전달합니다. 별도의 Cairo 표면이 남아 있다면 그 표면에 직접 접근하기 전에 `cairo_surface_flush()`를, 쓴 뒤에 `cairo_surface_mark_dirty()`를 호출합니다. |
| 그리기와 복사 | `ExImage::fill()`은 이미지 전체를 채우고 `clear()`는 이미지 자원을 해제합니다. 상자는 `exglBitmapFill()`로 채우고 테두리는 `exglBitmapDrawBox()`로 그립니다. 픽셀을 복사하거나 합성할 때는 `exglBitmapBlit()`을 사용합니다. |

---
## 6. 콜백과 수명

[link()](../refdoc/ko/api/ExWidget.md#link)는 등록 한 건을 나타내는 `ExLink`를 반환합니다. 같은 이벤트를 여러 번 등록할 수 있습니다. 우선순위 값이 작을수록 먼저 호출되며 동순위에서는 최근에 등록한 리스너가 먼저 실행됩니다.

- 수신자가 위젯이면 `link()`가 `lifetime()`을 호출합니다. 일반 C++ 객체라면 수신자에 [ExLife](../refdoc/ko/api/ExLife.md)를 두고 `weak()`로 얻은 [ExWeakLife](../refdoc/ko/api/ExWeakLife.md)를 `link()`에 전달해주세요. 약한 토큰은 객체의 수명을 연장하지 않습니다.
- [linked()](../refdoc/ko/api/ExLink.md#linked)로 연결 상태를 확인하고, 수신자가 살아 있는 동안 취소하려면 `unlink()`를 호출해주세요. 핸들을 버려도 리스너는 남습니다. 연결과 해제는 소유자의 이벤트 루프에서 처리해주세요.
- [invokeListener()](../refdoc/ko/api/ExWidget.md#invokelistener)는 동기 호출입니다. `Ex_Continue`는 계속 진행하고 `Ex_Remove`는 현재 항목을 제거합니다. `Ex_Break`는 순회를 멈추며 `Ex_End`는 제거와 중단을 함께 합니다. `Ex_Halt`는 `exWatchDisp`가 설정돼 있으면 그 워치의 종료를 요청합니다.

---
## 7. 메시지, 타이머와 작업 스레드

| 목적 | API와 실행 위치 |
| --- | --- |
| 메시지 구성 | [ExMsg](../refdoc/ko/api/ExMsg.md)의 `set()`은 대상과 메시지 번호, 두 인자만 바꿉니다. 이전 좌표와 플래그를 버릴 때는 `clear()`를 먼저 호출해주세요. |
| 다른 스레드에서 알림 | GUI 스레드에서 대상 핸들과 수명 토큰을 확보한 뒤, 작업자는 완성된 값을 [ExPostMessage()](../refdoc/ko/api/Global.md#expostmessage)에 전달합니다. 반환값으로 게시 실패를 처리해주세요. 포인터가 가리키는 데이터의 수명은 별도로 관리해주세요. |
| 큐 조회 | [ExMsgFifo](../refdoc/ko/api/ExMsgFifo.md)는 256칸의 큐입니다. `seekMessage(copy, index)`로 조회하고 `getMessage(copy)`로 꺼냅니다. 두 함수는 메시지를 복사하면 `true`를 반환합니다. |
| 반복 작업 | [ExTimer](../refdoc/ko/api/ExTimer.md)를 `init()` 또는 `initBound()`로 [ExWatch](../../libex2/excu/exwatch.h)에 연결해주세요. `start(100, 20)`은 첫 대기 100 ms, 이후 주기 20 ms를 요청합니다. 반복값이 0이면 한 번만 실행합니다. |
| 작업 종료 | [ExThread](../../libex2/excu/exthread.h)의 `create()` 결과를 확인해주세요. 종료를 요청한 뒤 조인 가능한 작업자는 `join()`의 성공을 확인하고 나서 작업 데이터와 동기화 객체를 해제해주세요. |
| 동기화 | [ExMutex와 ExAutoLock](../../libex2/excu/exthread.h#L56-L94)으로 공유 데이터의 접근 범위를 제한해주세요. Linux와 Windows에서 [ExEvCnt](../refdoc/ko/api/ExEvCnt.md)를 `init()`으로 초기화하면 신호를 누적하고 `getEvent(&count)`로 누적값을 읽을 수 있습니다. |

---
## 8. 문제를 좁히는 순서

| 증상 | 먼저 확인할 사항 |
| --- | --- |
| 윈도우는 열리지만 내용이 없습니다. | 캔버스 초기화 결과와 크기, `drawFunc`, 조상 위젯의 표시 상태, 첫 `painted` 영역을 차례로 확인해주세요. |
| 활성화해도 색이 바뀌지 않습니다. | `getFocused()`와 `link.linked()`, `activate()` 결과, 수신자의 `damage()` 호출을 확인해주세요. |
| 이동 후 잔상이 남습니다. | [갱신 영역 그림](04_ExRender_Visual_Analysis.md)과 비교해 이전 위치가 복원되는지, [불투명 영역](07_ExRender_ShowHide_OpaqueCaching_Analysis.md)을 실제보다 넓게 지정했는지 살펴보면 됩니다. |
| 콜백 호출 횟수가 줄어도 화면 갱신이 느립니다. | [성능 측정 예제](03_ExRender_Performance_Guide.md)로 내용을 그리는 시간과 부모 캔버스에 합성하는 시간을 따로 측정해주세요. 추가 메모리 사용량과 전체 경과 시간도 확인해주세요. |
| 종료할 때 접근 오류가 납니다. | 위젯의 파괴 순서, `Ex_FreeMemory`, 예약된 타이머와 메시지, 작업자 종료 여부를 [수명 테스트](../../libex2/exux/tests/connection.cpp)와 비교해주세요. |

버튼, 레이아웃, XML 위젯에 필요한 헤더는 [툴킷 계층도](../refdoc/ko/api/ClassHierarchy.md#libexux)에서 확인하면 됩니다. [툴킷과 빌더](#922-툴킷과-빌더-exux2h-exbuilderh)에는 선언을, [빌드와 실행](#9233-빌드와-실행)에는 정적 링크 순서를 정리했습니다.

---
## 9. API 상세 참조

- 9.1~9.22절에서는 공개 헤더에서 필요한 멤버와 오버로드만 발췌했습니다. 인라인 구현, 일부 필드와 플랫폼별 분기는 생략했습니다. 실제 클래스의 메모리 배치와 빌드 조건은 연결된 헤더에서 확인하면 됩니다.
- [9.23절](#923-사용-예와-최소-앱-골격)의 두 예제는 각각 별도의 C++17 소스 파일로 빌드합니다. `libex2` 예제에서 `ExWindow`와 타이머의 초기화, 갱신 영역과 종료 처리를 확인하고, 툴킷 앱에서 버튼을 표시하거나 PNG로 저장합니다. 테스트할 구성과 같은 헤더, 전처리 옵션과 라이브러리를 사용해주세요.
- [extk2.h](../../libex2/extk/extk2.h)의 `EXTK2LIBNAME`과 `EXTK2LIBVER`는 각각 `"libextk2"`와 `0x20050101`입니다. 링크할 파일 이름은 [빌드 설정](../../mkcore/config.mk)과 [라이브러리 Makefile](../../libex2/Makefile)에서 확인하면 됩니다. 소스의 SPDX 식별자는 `MPL-2.0`입니다.

### 목차

- [9.1. 헤더 구성](#91-헤더-구성)
- [9.2. 기본 자료형과 공통 상수](#92-기본-자료형과-공통-상수-exconfigh-extypesh-excompath)
- [9.3. ExObject / 런타임 타입 정보](#93-exobject--런타임-타입-정보-exobjecth)
- [9.4. 기하 타입](#94-기하-타입-exgeometh)
- [9.5. ExRegion](#95-exregion-exregionh)
- [9.6. 콜백 시스템](#96-콜백-시스템-excallbackh-excbfunch)
- [9.7. ExWidget](#97-exwidget-exwidgeth)
- [9.8. ExWindow](#98-exwindow-exwindowh)
- [9.9. ExCanvas](#99-excanvas-excanvash)
- [9.10. ExRender](#910-exrender-exrenderh)
- [9.11. ExApp / 메인 루프](#911-exapp--메인-루프-exapph)
- [9.12. ExWatch (이벤트 루프 스레드)](#912-exwatch-exwatchh)
- [9.13. ExTimer](#913-extimer-extimerh)
- [9.14. 메시지 (ExMsg)](#914-메시지-exmessageh)
- [9.15. 스레드와 동기화](#915-스레드와-동기화-exthreadh)
- [9.16. ExImage와 색상 매크로](#916-eximage와-색상-매크로-eximageh)
- [9.17. 그리기 API](#917-그리기-api-appglh)
- [9.18. 메모리 유틸리티](#918-메모리-유틸리티-exmemoryh)
- [9.19. 문자열/인코딩/도구](#919-문자열인코딩도구-exiconvh-extoolsh)
- [9.20. 디버그](#920-디버그-exdebugh)
- [9.21. 기타 (윈도우 프로시저, Win32 GDI)](#921-기타)
- [9.22. 툴킷과 빌더](#922-툴킷과-빌더-exux2h-exbuilderh)
- [9.23. 사용 예와 최소 앱 골격](#923-사용-예와-최소-앱-골격)
- [9.24. 주의 사항](#924-주의-사항)

---
### 9.1. 헤더 구성

기본 위젯만 쓰는 앱은 `#include <extk2.h>`와 `libex2`를 사용합니다. [extk2.h](../../libex2/extk/extk2.h)는 [extools.h](../../libex2/excu/extools.h)를 비롯한 주요 헤더를 모아 제공합니다. [exwproc.h](../../libex2/extk/exwproc.h)처럼 별도 인터페이스가 필요하면 그 헤더를 직접 포함해주세요.

버튼과 버튼 그룹, 대화상자, 레이아웃, 리스트뷰, 텍스트 입력은 [exux2.h](../../libex2/exux/exux2.h)로 사용합니다. 예를 들어 [ExButton](../refdoc/ko/api/ExButton.md)은 [ExWidget](../refdoc/ko/api/ExWidget.md)에서 `ExBasic`을 거쳐 파생된 `ExLabel`을 상속합니다. [ExHost](../../libex2/exux/exhost.h)는 플랫폼별 표시와 입력을 관리합니다. XML 프로젝트와 빌더 API에는 [exbuilder.h](../../libex2/exux/exbuilder.h)를 포함해주세요. 정적 링크 순서는 `libexux`, `libex2`, 시스템 라이브러리입니다.

| 헤더 | 내용 |
|---|---|
| [`extk2.h`](../../libex2/extk/extk2.h) | `libex2` 통합 헤더 |
| [`exconfig.h`](../../libex2/excu/exconfig.h) | 플랫폼 설정, 정수/실수 typedef |
| [`extypes.h`](../../libex2/excu/extypes.h) | 전방 선언, 콜백 반환값/타입 상수, 방향·스크롤 enum, 시간 함수 |
| [`excompat.h`](../../libex2/excu/excompat.h) | Linux용 Win32 호환 typedef(`HWND`, `DWORD` …), `ExIoFd` |
| [`exmacro.h`](../../libex2/excu/exmacro.h) | 문자열화·오프셋 매크로, `_func_`, `_fileline_` |
| [`exobject.h`](../../libex2/excu/exobject.h) | `ExObject`, `ExTypeInfo`, `ExIsBase`, `ExIsType` |
| [`exgeomet.h`](../../libex2/extk/exgeomet.h) | `ExPoint`, `ExSize`, `ExRect`, `ExBox`, `ExArc`, `ExSpan`, `ExTile` |
| [`exregion.h`](../../libex2/extk/exregion.h) | `ExRegion`, `ExOverlap` |
| [`excallback.h`](../../libex2/excu/excallback.h) | `ExCbInfo`, `ExPolyFunc`, `ExCallback`, `ExCallbackList`, `ExListenerList` |
| [`excbfunc.h`](../../libex2/extk/excbfunc.h) | `ExDrawFunc`, `ExFlushFunc` |
| [`exlink.h`](../../libex2/excu/exlink.h) | `ExLife`, `ExWeakLife`, `ExLink` |
| [`exfocus.h`](../../libex2/extk/exfocus.h) | `ExFocusScope`, 포커스 이동과 키 전달 |
| [`exscreen.h`](../../libex2/extk/exscreen.h) | `ExScreenTransform`, 논리 좌표와 물리 좌표 변환 |
| [`exwidget.h`](../../libex2/extk/exwidget.h) | `ExWgtRes`, `ExWidget`, 위젯 플래그 |
| [`exwindow.h`](../../libex2/extk/exwindow.h) | `ExWindow`, 전체 화면 표시, 포커스, 입력과 갱신 |
| [`excanvas.h`](../../libex2/extk/excanvas.h) | `ExCanvas` (Win32 전용 하위 클래스 포함) |
| [`exrender.h`](../../libex2/extk/exrender.h) | `ExRender`, 가림 계산과 그리기, 변경 영역 반환 |
| [`exapp.h`](../../libex2/extk/exapp.h) | `ExApp`, `ExMainLoop`, `ExQuitMainLoop` |
| [`exwatch.h`](../../libex2/excu/exwatch.h) | `ExWatch`, `ExHookProc` |
| [`exmodal.h`](../../libex2/extk/exmodal.h) | `ExModalEnd`, `ExModalCtrl`, `ExModalHandle`, `ExModalResult` |
| [`extimer.h`](../../libex2/excu/extimer.h) | `ExTimer`, 수명 연동과 반복 실행 |
| [`exmessage.h`](../../libex2/extk/exmessage.h) | `ExMsg`, `ExMsgFifo`, Linux용 `WM_*`/`VK_*` 상수 |
| [`exthread.h`](../../libex2/excu/exthread.h) | `ExThread`, `ExEvCnt`, `ExMutex`, `ExAutoLock` |
| [`eximage.h`](../../libex2/extk/eximage.h) | `ExImage`, 색상/픽셀 포맷 매크로 |
| [`appgl.h`](../../appcommon/appgl.h) | 앱의 `AppGl` 클래스와 Cairo API |
| [`exmemory.h`](../../libex2/excu/exmemory.h) | `tmemfifo`, 힙/메모리 함수 |
| [`exiconv.h`](../../libex2/excu/exiconv.h) | 코드페이지 변환, 문자열 분리/trim |
| [`exmodule.h`](../../libex2/excu/exmodule.h) | [`ExModule::max_path`](../refdoc/ko/api/ExModule.md#max_path), [`ExModule::init()`](../refdoc/ko/api/ExModule.md#init), [`ExModule::fini()`](../refdoc/ko/api/ExModule.md#fini), [`ExModule::getName()`](../refdoc/ko/api/ExModule.md#getname), [`ExModule::getPath()`](../refdoc/ko/api/ExModule.md#getpath), [`ExModule::getFullPath()`](../refdoc/ko/api/ExModule.md#getfullpath) |
| [`explat.h`](../../libex2/excu/explat.h) | [`ExPath::join()`](../refdoc/ko/api/ExPath.md#join), [`exFileExists()`](../refdoc/ko/api/Platform.md#exfilestamp) |
| [`extools.h`](../../libex2/excu/extools.h) | `systemf`, `atoi32` 계열, `tstring`, `ttocken` |
| [`exdebug.h`](../../libex2/excu/exdebug.h) | `dprint`, `exassert`, `exerror` |
| [`exwproc.h`](../../libex2/extk/exwproc.h) | `ExWindowMap`, `DefWndProc` |
| [`exgdiobj.h`](../../libex2/extk/exgdiobj.h) | Win32 GDI 래퍼 (Win32 전용) |

---
### 9.2. 기본 자료형과 공통 상수 (exconfig.h, extypes.h, excompat.h)

#### 9.2.1. 정수/실수 typedef

| 이름 | 실제 타입 |
|---|---|
| `int8` `int16` `int32` `int64` | `int8_t` … `int64_t` |
| `sint8` … `sint64` | 위와 같음 (signed 명시) |
| `uint8` … `uint64` | `uint8_t` … `uint64_t` |
| `float32` / `float64` / `float64x` | `float` / `double` / `long double` |
| `ucs2_t` / `ucs4_t` / `wchar` | Linux에서 `uint16_t` / `wchar_t` / `wchar_t` |

`EX2CONF_64BIT`는 64비트 대상 매크로가 정의된 빌드에서 1입니다. `EX2CONF_DISABLE_STDCALL`은 `_MSC_VER` 또는 `STDCPP_EABI`가 정의되면 0이고 그 외에는 1입니다. 값이 1이면 콜백 호출에 `invoker`를 사용합니다. Windows에서 `ucs2_t`는 `wchar_t`, `ucs4_t`는 `uint32_t`입니다.

#### 9.2.2. Linux 호환 타입 (excompat.h)

Linux에서는 Win32 이름을 그대로 쓸 수 있도록 정의합니다.

```text
typedef ulong HWND;
typedef uint16 WORD;
typedef uint32 UINT;
typedef uint32 DWORD;
typedef uint32 WPARAM;
typedef int64 LPARAM;
typedef int64 LRESULT;
typedef void* HANDLE;
typedef void* HDC;
typedef void* HRGN;
typedef void* HINSTANCE;
typedef void* ATOM;
typedef int32 ExIoFd;
```

Linux에서 `HWND`는 X11 윈도우 ID나 fb0 등록 핸들을 담습니다. X11을 사용하지 않는 Linux에서는 `None`이 `0UL`입니다. Windows에서 `ExIoFd`는 `HANDLE`입니다.

`LOWORD`, `HIWORD`, `MAKELONG`, `MAKEWPARAM`, `MAKELPARAM` 매크로도 Linux에서 제공합니다.

#### 9.2.3. 콜백 반환값

필터, 핸들러, 리스너와 타이머 콜백은 `uint32`를 반환합니다. 아래 상수는 `ExCallbackRet` 열거형에 대응합니다.

| 상수 | 값 | 의미 |
|---|---|---|
| `Ex_Continue` | 0x00 | 다음 콜백으로 계속 전달 |
| `Ex_Remove` | 0x01 | 이 콜백을 목록에서 제거 (one-shot) |
| `Ex_Discard` | 0x01 | `Ex_Remove`와 같은 값 |
| `Ex_Break` | 0x02 | 이벤트 소비, 이후 콜백 호출 중단 |
| `Ex_End` | 0x03 | `Ex_Remove`와 `Ex_Break`의 비트 OR |
| `Ex_Halt` | 0x80 | 처리 중인 루프에 중단 요청 |

```text
inline bool ExIsHalt(const uint32 r);
```

`ExIsHalt()`는 `Ex_Halt` 비트가 켜져 있는지 검사합니다. 타이머가 반복을 멈추는 조건은 [9.13절](#913-extimer-extimerh)에서 확인하면 됩니다.

#### 9.2.4. 콜백 타입 (`Ex_Cb*`)

콜백 종류를 나타내는 `ExCallbackType`과 대응하는 `uint32` 상수입니다. 일부는 위젯의 `link()`와 `addListener()`에서 수신 대상을 선택하는 데 사용합니다. 실제로 전달되는 `ExCbInfo::type`은 입력 단계에 따라 달라질 수 있습니다.

| 상수 | 발생 시점 |
|---|---|
| `Ex_CbUnknown` | 미지정 콜백 타입 |
| `Ex_CbDestroyed` | 위젯이 파괴 표시됨 (`destroy()`) |
| `Ex_CbRealized` / `Ex_CbUnrealized` | `realize()` / `unrealize()` (legacy) |
| `Ex_CbBlocked` | `Ex_Blocked` 때문에 이벤트를 무시할 때 |
| `Ex_CbFilter` / `Ex_CbHandler` | 윈도우 메시지 처리 전후의 필터와 핸들러 |
| `Ex_CbHotkey` | 단축키 |
| `Ex_CbDeploy`, `Ex_CbExtent` | 배치·영역 관련 타입 |
| `Ex_CbLayout` | 레이아웃 시작/종료. `subtype`이 `Ex_LayoutInit` / `Ex_LayoutDone` |
| `Ex_CbResize` | 컨테이너 크기 변경 |
| `Ex_CbOutBound` | 버튼을 누른 채 위젯 밖으로 이동 (drag 시작용) |
| `Ex_CbDND` | drag-and-drop |
| `Ex_CbPtrMove` / `Ex_CbPtrEnter` / `Ex_CbPtrLeave` | 포인터 이벤트 (`Ex_Selectable` 필요) |
| `Ex_CbButPress` / `Ex_CbButRepeat` / `Ex_CbButRelease` | 버튼 이벤트 (`Ex_Selectable` 필요) |
| `Ex_CbKeyPress` / `Ex_CbKeyRepeat` / `Ex_CbKeyRelease` | 키 이벤트 (`Ex_Selectable` 필요) |
| `Ex_CbActivate` | 활성화 리스너 목록과 실제 활성화 통지 |
| `Ex_CbGotFocus` / `Ex_CbLostFocus` | 포커스 변화 |
| `Ex_CbEnumEnter` / `Ex_CbEnumLeave` / `Ex_CbException` | 트리 순회 진입·이탈 및 예외 분류 |
| `Ex_CbInput`, `Ex_CbTimer` | 입력, 타이머 |
| `Ex_CbUser` | 0x100. 사용자 정의 타입의 시작 값 |

#### 9.2.5. 기타 enum과 함수

포인터 입력 취소는 `ExMsg::flag`의 [Ex_PtrCancelled](../refdoc/ko/api/Global.md#ex_ptrcancelled) 비트로 확인합니다. 마우스를 눌렀다가 취소한 동작을 선택으로 처리하지 않도록 주의해주세요.

```text
enum ExDirType     { Ex_DirBack, Ex_DirHome, Ex_DirEnd, Ex_DirUp, Ex_DirDown,
                     Ex_DirLeft, Ex_DirRight, Ex_DirTabPrev, Ex_DirTabNext };
enum ExMenuDirType { Ex_MenuDirParent, Ex_MenuDirChild, Ex_MenuDirNext, Ex_MenuDirPrev };
enum ExOrientation { Ex_OrientationHorizontal, Ex_OrientationVertical };
enum ExScrollType  { Ex_ScrollNone, Ex_ScrollJump, Ex_ScrollStepBackward, Ex_ScrollStepForward,
                     Ex_ScrollPageBackward, Ex_ScrollPageForward, Ex_ScrollStepUp, Ex_ScrollStepDown,
                     Ex_ScrollPageUp, Ex_ScrollPageDown, Ex_ScrollStepLeft, Ex_ScrollStepRight,
                     Ex_ScrollPageLeft, Ex_ScrollPageRight, Ex_ScrollStart, Ex_ScrollEnd };
enum ExSortType    { Ex_SortAscending, Ex_SortDescending };

#define Ex_BitFalse (0U)
#define Ex_BitTrue  (0xffffffffU)

template <typename T> inline T& exmin(T& a, T& b);
template <typename T> inline T& exmax(T& a, T& b);
template <typename T> inline void exswap(T& a, T& b);
template <typename T> constexpr ssize_t ssizeof();          // signed sizeof
template <typename T> constexpr ssize_t ssizeof(const T&);

typedef void (*ExDestroyNotify)(void* data);
int32  exmsleep(const uint32 msec);
int32  exusleep(const uint32 usec);
uint64 ExGetTickCount();
```

---
### 9.3. ExObject / 런타임 타입 정보 (exobject.h)

C++ RTTI 없이 타입을 판별하는 가벼운 장치입니다.

```text
class ExObject {
protected:
    virtual ~ExObject() noexcept;
    explicit ExObject() noexcept;
public:
    const char* getTypeName() const;
    virtual const ExTypeInfo* getDynamicTypeInfo() const;
    static const ExTypeInfo* getStaticTypeInfo();
};

template <typename T> inline bool ExIsBase(const ExObject* obj);
template <typename T> inline bool ExIsType(const ExObject* obj);
```

파생 클래스의 공개 영역에 `Ex_DECLARE_TYPEINFO(ClassName, BaseClass)`를 넣으면 정적·동적 타입 정보를 연결합니다. `widget`이 유효한 객체 포인터일 때 `ExIsBase<ExWindow>(widget)`은 파생 클래스까지 허용하고, `ExIsType<ExWindow>(widget)`은 타입이 정확히 일치하는지 확인합니다. `ExTypeInfo::isBase(const ExTypeInfo* type) const noexcept`는 기반 타입을 차례로 검사합니다.

---
### 9.4. 기하 타입 (exgeomet.h)

`#pragma pack(push, 1)` 범위에 정의됩니다. 점·크기·사각형의 기본 생성자는 좌표를 초기화하지 않으므로 `ExPoint(0)`, `ExSize(0)`, `ExRect(0)` 또는 `ExBox(0)`처럼 값을 지정해주세요.

#### 9.4.1. ExPoint / ExSize

```text
struct ExPoint {
    int32 x;
    int32 y;
    ExPoint() noexcept;
    ExPoint(int32 i) noexcept;
    ExPoint(int32 x, int32 y) noexcept;
    void rotccw(ExPoint* dst) const noexcept;
    void rotcw(ExPoint* dst) const noexcept;
    void rotccw() noexcept;
    void rotcw() noexcept;
    void neg() noexcept;
    ExPoint& set(int32 x, int32 y) noexcept;
    bool equal(int32 x, int32 y) const noexcept;
    static int32 dotProduct(const ExPoint& p1, const ExPoint& p2) noexcept;
    static int32 crossPruduct(const ExPoint& p1, const ExPoint& p2) noexcept;
};

struct ExSize {
    int32 w;
    int32 h;
    ExSize() noexcept;
    ExSize(int32 i) noexcept;
    ExSize(int32 w, int32 h) noexcept;
    void clamp() noexcept;
    ExSize& set(int32 w, int32 h) noexcept;
    bool zero() const noexcept;
    bool empty() const noexcept;
    bool equal(int32 w, int32 h) const noexcept;
};
```

`ExPoint`와 `ExSize`에는 비교, 덧셈·뺄셈과 정수 배율 연산이 있습니다. `crossPruduct`는 헤더에 정의된 철자입니다. `clamp()`는 음수인 축을 0으로 바꾸고, `zero()`는 두 축이 모두 0인지, `empty()`는 한 축이라도 0 이하인지 확인합니다.

#### 9.4.2. ExRect (x, y, w, h)

```text
struct ExRect {
    union {
        struct { int32 x, y, w, h; };
        struct { ExPoint pt; ExSize sz; } u;
    };
    ExRect() noexcept;
    ExRect(int32 i) noexcept;
    ExRect(int32 x, int32 y, int32 w, int32 h) noexcept;
    ExRect(const ExPoint& pt, const ExSize& sz) noexcept;
    ExRect(const ExBox& bx) noexcept;
    int32 left() const noexcept;
    int32 top() const noexcept;
    int32 right() const noexcept;
    int32 bottom() const noexcept;
    int32 width() const noexcept;
    int32 height() const noexcept;
    ExPoint center() const noexcept;
    void center(int32* px, int32* py) const noexcept;
    void center(ExPoint& pt) const noexcept;
    void offset(int32 l, int32 t, int32 r, int32 b) noexcept;
    void inset(int32 dx, int32 dy) noexcept;
    void inset(const ExPoint& pt) noexcept;
    void move(int32 dx, int32 dy) noexcept;
    void move(const ExPoint& pt) noexcept;
    void init0() noexcept;
    ExRect& set(int32 x, int32 y, int32 w, int32 h) noexcept;
    ExRect& set(const ExPoint& pt, const ExSize& sz) noexcept;
    bool valid() const noexcept;
    bool empty() const noexcept;
    bool equal(int32 x, int32 y, int32 w, int32 h) const noexcept;
    bool contain(const ExPoint& pt) const noexcept;
    bool contain(const ExRect& rc) const noexcept;
    bool contain(int32 x, int32 y) const noexcept;
    bool contain(int32 x, int32 y, int32 w, int32 h) const noexcept;
};
```

`valid()`는 폭과 높이가 모두 양수일 때 참입니다. `inset()` 이후 폭과 높이가 유효한지 확인해주세요.

#### 9.4.3. ExBox (l, t, r, b)

`r`, `b`는 포함하지 않는 경계(exclusive)입니다. 클리핑과 region 계산은 `ExBox`를 씁니다.

```text
struct ExBox {
    union {
        struct { int32 x1, y1, x2, y2; };
        struct { int32 l, t, r, b; };
        struct { ExPoint ul, lr; } u;
    };
    ExBox() noexcept;
    ExBox(int32 i) noexcept;
    ExBox(int32 l, int32 t, int32 r, int32 b) noexcept;
    ExBox(const ExPoint& ul, const ExPoint& lr) noexcept;
    ExBox(const ExRect& rc) noexcept;
    int32 left() const noexcept;
    int32 top() const noexcept;
    int32 right() const noexcept;
    int32 bottom() const noexcept;
    int32 width() const noexcept;
    int32 height() const noexcept;
    ExSize size() const noexcept;
    ExPoint center() const noexcept;
    void center(int32* px, int32* py) const noexcept;
    void center(ExPoint& pt) const noexcept;
    void offset(int32 l, int32 t, int32 r, int32 b) noexcept;
    void inset(int32 dx, int32 dy) noexcept;
    void inset(const ExPoint& pt) noexcept;
    void move(int32 dx, int32 dy) noexcept;
    void move(const ExPoint& pt) noexcept;
    void init0() noexcept;
    void sort() noexcept;
    ExBox& set(int32 l, int32 t, int32 r, int32 b) noexcept;
    ExBox& set(const ExPoint& ul, const ExPoint& lr) noexcept;
    bool valid() const noexcept;
    bool empty() const noexcept;
    bool equal(int32 l, int32 t, int32 r, int32 b) const noexcept;
    bool contain(const ExPoint& pt) const noexcept;
    bool contain(const ExBox& bx) const noexcept;
    bool contain(int32 x, int32 y) const noexcept;
    bool contain(int32 l, int32 t, int32 r, int32 b) const noexcept;
    static bool isIntersect(const ExBox& b1, const ExBox& b2) noexcept;
    bool intersect(const ExBox& bx) noexcept;
    bool intersect(const ExBox& b1, const ExBox& b2) noexcept;
    bool intersect(int32 l, int32 t, int32 r, int32 b) noexcept;
    void join(const ExBox& bx) noexcept;
    void join(int32 l, int32 t, int32 r, int32 b) noexcept;
};
```

`sort()`는 좌우·상하 경계를 오름차순으로 정리합니다. `intersect()`는 교차 영역을 저장하고, `join()`은 합집합을 감싸는 경계 상자를 구합니다.

#### 9.4.4. 기타

```text
struct ExArc  { int32 x, y; uint32 w, h; int32 angle1, angle2; };
struct ExSpan { int32 x, y, w; };
struct ExTile { ExBox box; ExTile* next; };
```

#### 9.4.5. 화면 좌표 변환 (exscreen.h)

[ExScreenTransform](../refdoc/ko/api/ExScreenTransform.md)은 물리 화면 크기와 회전을 기준으로 입력 좌표와 그리기 영역을 변환합니다. [exscreen.h](../../libex2/extk/exscreen.h)의 공개 멤버입니다.

```text
class ExScreenTransform {
public:
    ExScreenTransform() noexcept = default;
    ExScreenTransform(int32 width, int32 height, int32 degrees = 0) noexcept;
    void setPhysicalSize(int32 width, int32 height) noexcept;
    bool setRotation(int32 degrees) noexcept;
    void setFlip(bool horizontal, bool vertical) noexcept;
    ExSize physicalSize() const noexcept;
    ExSize logicalSize() const noexcept;
    ExPoint toPhysical(const ExPoint& pixel) const noexcept;
    ExPoint toLogical(const ExPoint& pixel) const noexcept;
    ExBox toPhysical(const ExBox& box) const noexcept;
    ExBox toLogical(const ExBox& box) const noexcept;
    ExglMatrix matrix() const noexcept;
};
```

`setRotation()`은 90도의 배수를 시계 방향으로 정규화합니다. 그 외의 값은 기존 각도를 유지하고 `false`를 반환합니다. 90도·270도 회전에서는 논리 폭과 높이가 바뀝니다. `setFlip()`은 회전 후 물리 축을 기준으로 적용합니다.

포인터는 `toLogical(ExPoint)`로 변환하고, 출력할 변경 영역은 `toPhysical(ExBox)`로 변환해주세요. 점은 픽셀 인덱스, 상자와 `matrix()`는 픽셀 경계를 기준으로 계산합니다. 물리 화면이 800×480이고 회전이 90도이면 논리 화면은 480×800이고 논리 픽셀 (0, 0)은 물리 픽셀 (799, 0)입니다.

---
### 9.5. ExRegion (exregion.h)

겹치지 않는 사각형(`ExBox`) 목록으로 표현한 영역입니다. Culling과 damage 계산에 씁니다.
사각형이 하나뿐이면 힙을 쓰지 않고 `extent`를 저장소로 씁니다.

```text
enum ExOverlap {
    Ex_OverlapIn,
    Ex_OverlapOut,
    Ex_OverlapPart,
};
typedef void (*ExSpanFunc)(ExSpan* span, void* data);
struct ExRegion {
    int32 size;
    int32 n_boxes;
    ExBox* boxes;
    ExBox extent;
    ~ExRegion() noexcept;
    explicit ExRegion() noexcept;
    explicit ExRegion(const ExBox& box) noexcept;
    explicit ExRegion(const ExRegion& srcrgn);
    ExRegion& operator = (const ExRegion& srcrgn);
    void clear() noexcept;
    void copy(const ExRegion& srcrgn);
    void getClipRect(ExBox& box) const noexcept;
    void getRects(ExBox** boxes, int32* n_boxes) const;
    template<size_t Count> class Storage;
    template<size_t Count> [[nodiscard]] bool bindStorage(Storage<Count>& buffer) noexcept;
    bool overflowed() const noexcept;
    static bool poolFailed() noexcept;
    [[nodiscard]] bool getRects(ExBox* out, int32 capacity, int32& required) const noexcept;
    void setRect(const ExBox& box) noexcept;
    void setEmpty() noexcept;
    void move(int32 dx, int32 dy) noexcept;
    void move(const ExPoint& pt) noexcept;
    void shrink(int32 dx, int32 dy);
    void shrink(const ExPoint& pt);
    void combine(const ExRegion& srcrgn);
    void combine(const ExBox& box);
    void intersect(const ExRegion& srcrgn);
    void intersect(const ExBox& box);
    void subtract(const ExRegion& srcrgn);
    void subtract(const ExBox& box);
    void x_or(const ExRegion& srcrgn);
    bool empty() const noexcept;
    bool equal(const ExRegion& rgn) const noexcept;
    bool operator == (const ExRegion& rgn) const noexcept;
    bool operator == (const ExBox& box) const noexcept;
    bool contain(int32 x, int32 y) const noexcept;
    ExOverlap contain(const ExBox& box) const noexcept;
    void enumSpansintersect(const ExSpan* spans,
                            int32 n_spans,
                            bool sorted,
                            ExSpanFunc spanfunc,
                            void* data);
};
```

`getRects(&boxes, &n)`로 받은 사본은 `free()`로 해제합니다. 고정 저장소를 사용하려면 빈 영역에 전용 `Storage<N>`을 연결하고 `getRects(out, capacity, required)`로 사각형을 복사합니다. 연산 결과를 사용하기 전에 `overflowed()`를 확인합니다. `setEmpty()`는 오류 상태를 지우고 저장소 연결을 유지합니다.

`move()`는 평행 이동, `shrink()`는 양수일 때 축소, 음수일 때 확장입니다. 합집합·교집합·차집합·대칭차에는 각각 `combine()`, `intersect()`, `subtract()`, `x_or()`를 사용합니다. 점 포함 검사는 `bool`, 상자 포함 검사는 `ExOverlap`을 반환합니다.

복사 생성자가 `explicit`이므로 값으로 넘기거나 `ExRegion r = other;` 형태로 복사할 수 없습니다. `ExRegion r(other);`를 씁니다.

---
### 9.6. 콜백 시스템 (excallback.h, excbfunc.h)

#### 9.6.1. ExCbInfo

위젯 리스너는 송신자 포인터 다음에 `ExCbInfo*`를 받습니다. `ExCbInfo`를 상속해 정보를 추가할 수 있습니다.

```text
struct ExCbInfo {
    uint32 type;
    uint32 subtype;
    ExMsg* exmsg;
    void* data;
    ExCbInfo(uint32 t, uint32 s = 0, ExMsg* e = nullptr, void* d = nullptr) noexcept;
    ExTimer* timer() const noexcept;
    ExCbInfo* set(uint32 t, uint32 s, ExMsg* e, void* d = nullptr);
    ExCbInfo* set(uint32 t, uint32 s);
    ExCbInfo* set(uint32 t);
    ExCbInfo& operator () (uint32 t, uint32 s, ExMsg* e, void* d = nullptr);
    ExCbInfo& operator () (uint32 t, uint32 s);
    ExCbInfo& operator () (uint32 t);
};
```

#### 9.6.2. ExPolyFunc와 콜백 타입

`ExPolyFunc<Signature, Bytes>`는 함수의 호출 형식과 캡처를 저장할 바이트 수를 지정하는 함수 객체입니다.
멤버 함수와 일반 함수는 다음과 같이 지정합니다.

- 멤버 함수는 `(obj, &Class::method)` → `obj->method(args...)`
- 일반 함수는 `(func, data)` → `func(data, args...)`

| 타입 | 시그니처 | 쓰는 곳 |
|---|---|---|
| `ExCallback` | `uint32 f(A*, B*, C*)` | listener, filter, handler, timer |
| `ExDrawFunc` | `void f(A*, ExCanvas*, const ExWgtRes*, const ExRegion*)` | `ExWgtRes::drawFunc` |
| `ExFlushFunc` | `void f(A*, W*, const ExRegion*)` | `ExWindow::flushFunc`, `paintFunc` |
| `ExCallback` | `uint32 f(A*, ExWatch*, const epoll_event*)` | `ExWatch::ioAdd` |
| `ExHookProc` | `uint32 f(A*, uint32)` | `ExWatch::hook*` |

[excallback.h](../../libex2/excu/excallback.h)는 공통 콜백을 정의합니다. GUI 전용 `ExDrawFunc`와 `ExFlushFunc`는 [excbfunc.h](../../libex2/extk/excbfunc.h)에 있습니다. `ExDrawFunc`의 마지막 인자는 그릴 영역입니다. 멤버 함수는 세 인자를 받고, 일반 함수는 첫 번째 인자로 사용자 포인터를 추가로 받습니다.

Draw 콜백에서는 현재 위젯과 다른 위젯의 상태를 읽고 전달받은 영역에만 그립니다. 위젯 생성·삭제, 배치·표시·포커스 변경과 `damage()` 호출은 입력 처리기나 타이머에서 처리합니다.

`ExThread::Proc`은 별도 타입입니다. `uint32 f(A*, B*)`나 멤버 함수 포인터를 원래 타입으로 호출합니다.

`ExCallback cb(this, &MyWnd::onKey)`처럼 호출 대상을 지정합니다. 일반 함수에는 `ExCallback cb(&onKeyFree, userData)`를 사용해주세요. `if (cb)`로 호출 대상이 있는지 확인한 뒤 `cb(object, cbinfo)`로 호출합니다.

`ExCallback`은 `ExPolyFunc`에 포인터 네 개 크기의 캡처 저장 공간을 둡니다. [bind](../refdoc/ko/api/ExCallback.md#bind)로 캡처를 직접 생성하고 `cb`를 목록에 등록합니다. `unbind()`로 등록을 해제한 뒤 `reset()`으로 캡처를 소멸시킵니다. 게이트나 타이머가 캡처를 참조하는 동안에는 `reset()`이 실패합니다.

캡처 없는 람다는 `uint32(*)(void*, ExWidget*, ExCbInfo*)` 형태의 오버로드로 넘길 수 있습니다.

#### 9.6.3. ExCallbackList / ExListenerList

위젯·`ExWindow` 밖에서 독립적으로 쓰는 콜백 목록입니다. 기본 우선순위는 5입니다.

`ExCallbackList`와 윈도우 필터·핸들러는 각각 `ExCallback::List<1>`을 사용합니다. `ExListenerList`와 위젯 리스너는 각각 `ExCallback::List<4>`를 사용합니다. `type & 3U`로 버킷을 고른 뒤 전체 타입을 비교하므로 같은 버킷에 여러 이벤트 타입을 등록할 수 있습니다. 다른 버킷으로 중첩 호출해도 가장 바깥쪽 호출이 끝날 때까지 새 항목의 실행을 보류합니다.

두 목록은 중첩 호출 깊이와 보류 상태를 직접 관리하므로 복사와 이동을 금지합니다. 다른 함수에서 같은 목록을 사용할 때는 참조로 전달해주세요. `ExCallback`도 복사 생성과 이동이 금지되며 한 객체를 한 번만 직접 등록할 수 있습니다. 같은 호출 대상을 여러 번 등록하려면 [고정 풀에 복사하는 방법](10_ExListenerList_Intrusive_List_Review.md#4-고정-풀의-용량과-회수)을 사용합니다. `cb.unbind()`는 호출 대상을 유지하고 그 객체의 목록 등록만 해제합니다. 호출 도중에 해제하면 가장 바깥쪽 호출이 끝난 뒤에 다시 등록할 수 있습니다.

```text
class ExCallbackList {
public:
    ExCallbackList() noexcept;
    ExCallbackList(const ExCallbackList&) = delete;
    ExCallbackList& operator=(const ExCallbackList&) = delete;
    bool add(ExCallback& cb, uint8 prio = 5U) noexcept;
    template <typename A, typename B, typename C>
    void add(uint32 (*f)(A*, B*, C*), A* d, uint8 prio = 5U);
    template <typename A, typename B, typename C>
    void add(A* d, uint32 (A::*f)(B*, C*), uint8 prio = 5U);
    void remove(const ExCallback& cb);
    template <typename B, typename C>
    uint32 invoke(B* object, C* cbinfo);
    size_t size() const;
};

class ExListenerList {
public:
    ExListenerList() noexcept;
    ExListenerList(const ExListenerList&) = delete;
    ExListenerList& operator=(const ExListenerList&) = delete;
    bool add(ExCallback& cb, uint32 type, uint8 prio = 5U) noexcept;
    template <typename A, typename B, typename C>
    void add(uint32 (*f)(A*, B*, C*), A* d, uint32 type, uint8 prio = 5U);
    template <typename A, typename B, typename C>
    void add(A* d, uint32 (A::*f)(B*, C*), uint32 type, uint8 prio = 5U);
    size_t remove();
    size_t remove(uint32 type);
    bool remove(uint32 type, uint8 prio);
    bool remove(uint32 type, const ExCallback& cb);
    template <typename B, typename C>
    uint32 invoke(uint32 type, B* object, C* cbinfo);
    size_t size() const;
};
```

`ExListenerList::remove()`는 전체 등록을, `remove(type)`은 `type`의 등록을 모두 제거하고 건수를 반환합니다. 인자를 두 개 넘기면 호출 순서상 처음 일치하는 한 건을 제거하고 성공 여부를 반환합니다. 이전의 `remove(type)`처럼 우선순위 5인 한 건만 제거하려면 `remove(type, 5U)`를 사용해주세요.

#### 9.6.4. 수명과 연결 (exlink.h)

[exlink.h](../../libex2/excu/exlink.h)와 [exlink.cpp](../../libex2/excu/exlink.cpp)는 위젯, 타이머, 메시지가 함께 사용하는 수명 관리와 리스너 연결을 제공합니다.

```text
class ExWeakLife {
public:
    bool expired() const noexcept;
};

class ExLife {
public:
    ExLife() noexcept = default;
    ExLife(const ExLife&) = delete;
    ExLife& operator=(const ExLife&) = delete;
    ExWeakLife weak() const;
    void invalidate() noexcept;
};

class ExLink {
public:
    ExLink() noexcept = default;
    bool linked() const noexcept;
    bool unlink() const noexcept;
};
```

- [ExLife](../refdoc/ko/api/ExLife.md)를 수신자가 소유하고 [ExWeakLife](../refdoc/ko/api/ExWeakLife.md)를 등록 시 전달합니다. 약한 토큰은 수신자의 수명을 연장하지 않습니다. `invalidate()` 또는 소멸 시 기존 토큰이 만료됩니다. 이후 `weak()`는 새 수명을 시작합니다.
- [ExLink](../refdoc/ko/api/ExLink.md)는 등록 한 건을 가리킵니다. 핸들을 버려도 연결은 유지됩니다. 복사본 중 하나에서 `unlink()`를 호출하면 같은 등록이 해제됩니다. 이미 해제되었으면 `false`를 반환합니다.
- 연결 해제, 수명 무효화, 콜백은 소유자의 이벤트 루프에서 처리해주세요. 위젯은 `lifetime()`을 제공하며, 일반 수신자는 명시적으로 토큰을 전달합니다.

---
### 9.7. ExWidget (exwidget.h)

#### 9.7.1. 클래스 플래그 (`getClassFlags`)

| 상수 | 의미 |
|---|---|
| `Ex_RECTANGULAR` | 사각형 위젯 |
| `Ex_CONTAINER` | 자식을 자기 영역 안에 그림 |
| `Ex_DISJOINT` | 좌표계가 독립된 위젯 (Window, Menu) |

`getClassFlags()`는 파생 클래스에서 재정의하는 보호 멤버입니다. `ExWidget`은 `Ex_RECTANGULAR`와 `Ex_CONTAINER`를, `ExWindow`는 여기에 `Ex_DISJOINT`를 더합니다.

#### 9.7.2. 위젯 플래그 (`Ex_*`)

RO는 라이브러리가 관리하는 값이므로 직접 바꾸지 않습니다.

| 상수 | 비트 | RW | 의미 |
|---|---|---|---|
| `Ex_Destroyed` | 0 | RO | 파괴 표시됨 |
| `Ex_Realized` | 1 | RO | realize됨 (legacy) |
| `Ex_HasOwnGC` | 2 | RW | 자체 canvas 보유 (`ExWindow`는 생성 시 설정) |
| `Ex_AutoHighlight` | 3 | RW | 포인터 진입 시 하이라이트·포커스 |
| `Ex_Highlighted` | 4 | RW | 하이라이트 허용 |
| `Ex_FocusRender` | 5 | RW | 포커스 표시를 그림 |
| `Ex_Focused` | 6 | RO | 포커스 상태 |
| `Ex_Selectable` | 7 | RW | 포인터/키 콜백 수신 |
| `Ex_PtrEntered` | 8 | RO | 포인터가 위에 있음 |
| `Ex_ButPressed` | 9 | RO | 버튼이 눌림 |
| `Ex_Visible` | 10 | RO | `setVisible()`로 변경하는 표시 상태 |
| `Ex_Blocked` | 11 | RW | 자신과 자식의 이벤트 차단 |
| `Ex_Ghost` | 12 | RW | 비활성 표현과 포커스 제외. 원시 입력은 별도로 확인합니다. |
| `Ex_Set` | 13 | RW | set(선택) 상태 |
| `Ex_Toggle` | 14 | RW | 누를 때마다 set/unset 전환 |
| `Ex_Opaque` | 15 | RW | `setOpaque()`로 변경하는 불투명 상태 |
| `Ex_Damaged` | 27 | RO | 다시 그려야 함 |
| `Ex_Exposed` | 28 | RO | 자신과 자식을 재구성해야 함 (show/hide/move) |
| `Ex_Rebuild` | 29 | RO | culling 재계산 필요 |
| `Ex_SkipLayout` | 30 | RO | 레이아웃 생략 표식 |
| `Ex_FreeMemory` | 31 | RW | `destroy()` 후 수거 대상 |

```text
uint32 getFlags(uint32 masks) const noexcept;
uint32 setFlags(uint32 masks, uint32 value = Ex_BitTrue) noexcept;
```

`getFlags()`는 지정한 마스크에 해당하는 비트를 읽습니다. 플래그를 끄려면 `setFlags(Ex_Ghost, 0U)`를 사용해주세요. 표시 상태는 `setVisible()`, 불투명 상태는 `setOpaque()`를 사용해야 변경 영역도 갱신됩니다.

#### 9.7.3. ExWgtRes (위젯 리소스)

`ExWgtRes`는 [ExWidget](../refdoc/ko/api/ExWidget.md)의 기반 클래스입니다. `area`는 부모 기준이며 `calcBox()`와 `calcRect()`는 윈도우 기준 원점과 위젯 크기로 그리기 범위를 계산합니다. [전용 캔버스](02_ExRender_OwnGC_Analysis.md)를 사용할 때는 `AppGl`이 캔버스의 원점을 반영합니다. `userdata`는 256바이트 공용 저장 공간입니다. `userdata_of<T>()`는 참조를 반환하므로 크기, 정렬과 객체 수명을 확인해주세요.

```text
class ExWgtRes : public ExObject {
public:
    ExCanvas* canvas;
    ExDrawFunc drawFunc;
    ExRect area;
    int32 id;
    int32 value;
    int32 shape;
    int32 state;
    void* style;
    union {
        mutable uint64 u64[32];
        mutable uint32 u32[64];
        mutable void* ptr[32];
    } userdata;
    template <typename T> T& userdata_of() const noexcept;
    ~ExWgtRes() noexcept override;
    explicit ExWgtRes() noexcept;
    const char* getName() const noexcept;
    bool setName(const char* text);
    [[nodiscard]] bool bindNameBuffer(char* buffer, size_t capacity) noexcept;
    void* getData() const noexcept;
    void setData(void* p) noexcept;
    bool isOpaque() const noexcept;
    ExBox& calcBox(ExBox& bx) const noexcept;
    ExRect& calcRect(ExRect& rc) const noexcept;
    ExBox calcBox() const noexcept;
    ExRect calcRect() const noexcept;
};
```

이름, 표시 범위, 선택 여백, 좌표 원점, 가시·불투명 영역과 플래그는 보호 멤버입니다. `getName()`, `getData()`, `isOpaque()` 등으로 조회해주세요. 이름이 없으면 `getName()`은 `"(null)"`을 반환합니다. `isOpaque()`는 `Ex_Opaque`가 켜져 있거나 불투명 영역이 비어 있지 않으면 참입니다.

#### 9.7.4. 생성과 파괴

```text
~ExWidget() noexcept override;
explicit ExWidget() noexcept;
uint32 init(ExWidget* parent, const char* name = nullptr, const ExRect* area = nullptr);
static ExWidget* create(ExWidget* parent, const char* name = nullptr, const ExRect* area = nullptr);
using Reclaimer = void (*)(void*, ExWidget*) noexcept;
[[nodiscard]] bool setReclaimer(void* owner, Reclaimer fn) noexcept;
virtual uint32 destroy();
virtual uint32 realize();
virtual uint32 unrealize();
```

새 위젯은 기본적으로 `Ex_Visible`이 설정되어 있습니다. 초기화하기 전에는 `Ex_Destroyed`도 설정되어 있습니다. `init()`은 `Ex_Destroyed`를 해제하고 이름과 전달받은 영역을 설정합니다. 부모가 있으면 `attachTail()`로 앞쪽에 붙입니다. `Ex_Exposed`와 `Ex_Damaged`를 표시하고 가림 계산을 요청합니다.

`destroy()`는 하위 위젯부터 파괴 상태를 표시하고 수명 토큰을 무효화합니다. 입력 참조와 부모 연결을 정리한 뒤 `onWidgetDestroyed()`와 `Ex_CbDestroyed`를 호출합니다. 자신의 파괴 통지를 받아야 하는 경우 수명 연동이 없는 `addListener()`를 사용하고 수신자의 생존을 보장해주세요.

`create()`가 설정한 `Ex_FreeMemory` 플래그가 있으면 [ExApp::collect()](../../libex2/extk/exapp.cpp)에서 객체를 수거합니다. 지역 변수와 멤버 객체에는 이 플래그를 설정하지 말아주세요. 주소를 저장한 채 지연 호출해야 한다면 먼저 `lifetime()`을 받아 두고 접근 전에 만료 여부를 검사해주세요.

고정 이름 버퍼는 초기화 전에 `bindNameBuffer()`로 연결합니다. 이름을 바꿀 때는 `setName()`의 반환값을 확인합니다. 소유자가 관리하는 위젯에는 `setReclaimer()`로 수거 시점에 저장 공간을 풀로 돌려줄 콜백을 지정할 수 있습니다.

#### 9.7.5. 계층 구조

형제 목록은 원형 연결 리스트입니다. head가 가장 뒤(back), tail이 가장 앞(front)입니다.

```text
ExWindow* getWindow() const;
ExWidget* getParent() const noexcept;
void detachAll();
void detachParent();
void attachHead(ExWidget* child);
void attachTail(ExWidget* child);
static ExWidget* seekNext(ExWidget* seek) noexcept;
static ExWidget* seekPrev(ExWidget* seek) noexcept;
static ExWidget* seekLast(ExWidget* seek) noexcept;
ExWidget* next() noexcept;
ExWidget* prev() noexcept;
ExWidget* last() noexcept;
void dumpBackToFront(ExWidget* end = nullptr);
void dumpFrontToBack(ExWidget* end = nullptr);
ExWidget* getChildHead() noexcept;
const ExWidget* getChildHead() const noexcept;
ExWidget* getChildTail() noexcept;
const ExWidget* getChildTail() const noexcept;
ExWidget* getBroPrev() noexcept;
const ExWidget* getBroPrev() const noexcept;
ExWidget* getBroNext() noexcept;
const ExWidget* getBroNext() const noexcept;
void toBack();
void toFront();
static ExWidget* enumBackToFront(ExWidget* begin, ExWidget* end, const ExCallback& cb, ExCbInfo* cbinfo);
static ExWidget* enumFrontToBack(ExWidget* begin, ExWidget* end, const ExCallback& cb, ExCbInfo* cbinfo);
```

뒤에서 앞으로는 `getChildHead()`와 `getBroNext()`, 반대 방향으로는 `getChildTail()`과 `getBroPrev()`를 사용해주세요. 형제의 끝에 도달하거나 부모가 없으면 형제 조회는 `nullptr`을 반환합니다. `const ExWidget`에서 자식과 형제를 조회하면 `const ExWidget*`을 얻습니다.

#### 9.7.6. 영역, 가시성, 다시 그리기

```text
virtual void setVisible(bool show);
bool isVisible() const;
bool isFlagVisible() const noexcept;
bool isClassDisjoint() const;
uint32 vanish(ExWindow* window);
uint32 layout(ExRect& ar);
uint32 damage();
uint32 damage(const ExBox& clip);
bool isExtentContainPoint(const ExPoint& pt) const noexcept;
bool isSelectContainPoint(const ExPoint& pt) const noexcept;
virtual bool isSelectable(const ExPoint& pt);
ExWidget* getPointOwner(const ExPoint& pt);
ExWidget* getSelectable(const ExPoint& pt);
ExBox& getBox(ExBox& bx) const;
ExRect& getRect(ExRect& rc) const;
ExBox getBox() const;
ExRect getRect() const;
void setOpaqueRegion(const ExRegion& op);
void setOpaque(bool set);
void setSelect(const ExBox& box) noexcept;
void setArea(const ExRect& area);
void setSize(const ExSize& size);
void setPos(const ExPoint& pos);
void dumpImage(const ExCanvas* canvas);
```

`isFlagVisible()`은 자신의 표시 비트를 조회합니다. `isVisible()`은 상위 위젯의 표시 상태도 확인합니다. `getBox()`와 `getRect()`는 입력 처리에 쓰는 윈도우 기준 위치를 구합니다.

`damage()`는 변경 영역을 추가하면 0, 이미 변경·노출 상태이거나 가시 영역이 비어 있으면 1, 표시 비트가 꺼졌으면 `static_cast<uint32>(-1)`을 반환합니다. `damage(const ExBox&)`는 유효한 상자만 추가하고 0을 반환합니다. [렌더링](#910-exrender-exrenderh)에서 실제 변경 영역을 확인하면 됩니다.

#### 9.7.7. 리스너 (위젯 콜백)

```text
ExWeakLife lifetime() const;
template <typename A, typename W, typename C>
ExLink link(A* receiver, uint32(A::*method)(W*, C*), uint32 type, uint8 prio = 5U);
template <typename A, typename W, typename C>
ExLink link(const ExWeakLife& life, A* receiver, uint32(A::*method)(W*, C*),
            uint32 type, uint8 prio = 5U);
bool addListener(ExCallback& cb, uint32 type, uint8 prio = 5U) noexcept;
void addListener(uint32(*f)(void*, ExWidget*, ExCbInfo*), void* d, const uint32 type, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addListener(uint32(*f)(A*, W*, C*), A* d, const uint32 type, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addListener(A* d, uint32(A::*f)(W*, C*), const uint32 type, const uint8 prio = 5U);
void removeListener(const uint32 type, const uint8 prio = 5U);
uint32 invokeListener(const uint32 type);
uint32 invokeListener(const uint32 type, const ExCbInfo* cbinfo);
```

[link()](../refdoc/ko/api/ExWidget.md#link)는 수신자의 `lifetime()`을 사용하거나 첫 인자로 [약한 수명 토큰](../refdoc/ko/api/ExWeakLife.md)을 받습니다. 수신자나 메서드가 널이거나 수명이 만료된 경우, 송신자가 파괴된 경우에는 연결되지 않은 핸들을 반환합니다. `W`와 `C`는 각각 `ExWidget`과 `ExCbInfo` 또는 그 파생 타입이어야 합니다.

낮은 우선순위 숫자부터 호출하며, 같은 우선순위에서는 나중에 추가한 등록을 먼저 호출합니다. 호출 중 추가한 등록은 가장 바깥쪽 호출이 끝난 뒤부터 동작합니다. `removeListener()`는 종류와 우선순위로 찾습니다. 여러 등록 중 하나를 정확히 해제하려면 `link()`가 반환한 핸들의 `unlink()`를 사용해주세요.

#### 9.7.8. 포커스 범위 (exfocus.h)

[ExFocusScope](../refdoc/ko/api/ExFocusScope.md)는 한 번의 탐색에 사용할 하위 트리를 빌립니다. 루트는 탐색 경계이며 탭 이동 대상에서 제외됩니다.

```text
class ExFocusScope {
public:
    explicit ExFocusScope(ExWidget& root) noexcept;
    static bool available(const ExWidget& root, const ExWidget* widget,
                          uint32 required = Ex_Selectable);
    ExWidget* move(int32 steps, std::initializer_list<ExWidget*> order = {}) const;
    bool dispatchKey(ExMsg& message) const;
    bool activate(ExMsg& message) const;
};
```

`available()`은 대상에서 `ExWindow`까지 가시성과 비활성 상태를 검사합니다. `required`가 0이면 선택 플래그를 요구하지 않습니다. `move()`는 트리 순서나 전달한 순서를 따라 순환합니다. `dispatchKey()`는 포커스를 가진 위젯부터 상위로 키를 전달합니다. `activate()`는 현재 활성화할 수 있는 대상에 `Ex_CbActivate`를 전달합니다.

---
### 9.8. ExWindow (exwindow.h)

[ExWindow](../refdoc/ko/api/ExWindow.md)는 `ExWidget`을 상속하고 독립 좌표계와 `Ex_HasOwnGC`를 사용합니다. 기본 `flushFunc`는 `onExFlush()`, 기본 `paintFunc`는 `onWmPaint()`입니다. 다음은 윈도우의 생성·표시, 입력 상태와 갱신에 쓰는 공개 멤버입니다.

```text
ExWidget* getCapture() const noexcept;
ExWidget* getEntered() const noexcept;
ExWidget* getPressed() const noexcept;
ExWidget* getFocused() const noexcept;
void setCapture(ExWidget* wgt) noexcept;
void setEntered(ExWidget* wgt) noexcept;
void setPressed(ExWidget* wgt) noexcept;
void setFocused(ExWidget* wgt) noexcept;
ExFlushFunc flushFunc;
ExFlushFunc paintFunc;
ExMsg* exmsg;
ExMsg repeatMsg{None};
~ExWindow() noexcept override;
explicit ExWindow() noexcept;
uint32 init(const char* name, int32 w, int32 h);
static ExWindow* create(const char* name, int32 w, int32 h);
uint32 destroy() override;
bool showFullScreen(ulong type = 0UL, ...);
bool isFullScreen() const noexcept;
#ifdef WIN32
bool showWindow(DWORD dwExStyle, DWORD dwStyle, int32 x = CW_USEDEFAULT, int32 y = CW_USEDEFAULT);
bool showWindow();
bool hideWindow();
#endif
#ifdef __linux__
bool showWindow(ulong type, int32 x = 0, int32 y = 0);
bool showWindow(ulong type, int32 x, int32 y, bool legacyResize);
bool showWindow();
bool hideWindow();
#endif
HWND getHwnd() const noexcept;
void setHwnd(HWND h) noexcept;
ExWidget* giveFocus(ExWidget* newFocus);
ExWidget* moveFocus(uint32 dir);
uint32 render();
uint32 render(ExRegion& painted);
uint32 flush();
uint32 paint();
```

- `init()`에서는 논리 크기를 설정합니다. 일반 표시 전에는 `ExCanvas`를 준비하고, 윈도우를 처음 생성할 때 Linux에서는 `showWindow(0UL)`, Windows에서는 `showWindow(0UL, WS_OVERLAPPEDWINDOW)`를 사용해주세요. 인자 없는 형식은 기존 윈도우를 표시합니다.
- Linux의 기본 생성 경로는 `WM_CREATE` 처리 후 수명 토큰과 함께 최초 `WM_SIZE`를 게시합니다. X11에서 네 번째 인자 `legacyResize`를 `false`로 지정하면 `ResizeRedirectMask`와 최초 `WM_SIZE`가 생략되므로 호스트가 캔버스 초기 크기와 `ConfigureNotify`를 처리해야 합니다.
- `giveFocus()`는 요청 후 실제 포커스를 받은 위젯을 반환합니다. `exmsg`는 메시지 처리 중에만 사용해주세요. `repeatMsg`는 버튼 반복 처리를 위해 `ExWindow`가 보관하는 사본입니다.
- `render(painted)`는 계산한 변경 영역을 별도 `ExRegion`에 기록합니다. `flush()`와 `paint()`는 각각 `flushFunc`와 `paintFunc`를 호출합니다. 호출 전에 캔버스를 준비해주세요.

#### 9.8.1. 메시지 filter / handler

윈도우로 들어오는 `ExMsg`를 처리합니다. 오버로드 구성은 리스너와 같고 `type` 인자가 없습니다.

```text
void addFilter(uint32(*f)(void*, ExWindow*, ExCbInfo*), void* d, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addFilter(uint32(*f)(A*, W*, C*), A* d, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addFilter(A* d, uint32(A::*f)(W*, C*), const uint8 prio = 5U);
bool addFilter(ExCallback& cb, uint8 prio = 5U) noexcept;
void removeFilter(const ExCallback& cb);
uint32 invokeFilter(const ExCbInfo* const cbinfo);
void addHandler(uint32(*f)(void*, ExWindow*, ExCbInfo*), void* d, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addHandler(uint32(*f)(A*, W*, C*), A* d, const uint8 prio = 5U);
template <typename A, class W, typename C>
void addHandler(A* d, uint32(A::*f)(W*, C*), const uint8 prio = 5U);
bool addHandler(ExCallback& cb, uint8 prio = 5U) noexcept;
void removeHandler(const ExCallback& cb);
uint32 invokeHandler(const ExCbInfo* const cbinfo);
```

필터는 기본 처리 전, 핸들러는 처리 후에 사용합니다. 예를 들어 필터에서 `info->exmsg`가 유효하고 `message == WM_KEYDOWN`, `wParam == VK_ESCAPE`이면 `ExQuitMainLoop()`를 호출하고 `Ex_Break`로 그 입력의 추가 전달을 막을 수 있습니다.

#### 9.8.2. 기타

```text
void onExFlush(ExWindow* window, const ExRegion* updateRgn);
void onWmPaint(ExWindow* window, const ExRegion* updateRgn);
uint32 onRepeatBut(ExTimer* timer, ExCbInfo* cbinfo);
uint32 onRepeatKey(ExTimer* timer, ExCbInfo* cbinfo);
#ifdef WIN32
static LPCSTR getClassName();
static ATOM initClass(HINSTANCE hInstance);
#endif
extern ExDrawFunc exDrawFuncTrap;
enum ExRenderFlags {
    Ex_RenderRebuild = 1U << 3,
    Ex_RenderDamaged = 1U << 4,
};
```

#### 9.8.3. 전체 화면 표시

[showFullScreen()](../refdoc/ko/api/ExWindow.md#showfullscreen)은 GUI 환경과 `init()`을 준비한 뒤 호출합니다. `type`은 생략하거나 `0UL`을 전달해주세요. 추가 가변 인자는 사용하지 않습니다. 캔버스가 없으면 초기화하고 윈도우가 없으면 생성합니다. 기존 윈도우나 숨겨 둔 윈도우는 같은 핸들로 표시하며 반복 호출해도 전체 화면을 유지합니다.

| 플랫폼 | 표시 영역과 처리 방식 |
|---|---|
| Windows | 새 윈도우는 기본 모니터, 기존 윈도우는 윈도우가 있는 모니터의 전체 영역을 사용합니다. `WS_POPUP`으로 전환하며 자식 윈도우나 메뉴가 있는 윈도우는 전환할 수 없습니다. |
| X11 | 루트 윈도우 크기와 EWMH `_NET_WM_STATE_FULLSCREEN`을 사용합니다. 윈도우 관리자가 없을 때도 테두리 없이 표시합니다. |
| fb0 | `ExApp::smSize`의 두 축이 양수이면 이 논리 크기를 사용합니다. 그렇지 않으면 기존 논리 크기(처음 표시할 때는 `init()`의 크기)를 유지합니다. 회전 때문에 축을 다시 바꾸지 말아주세요. |

유효하지 않은 윈도우나 생성·표시 요청 실패 시 `false`를 반환합니다. [isFullScreen()](../refdoc/ko/api/ExWindow.md#isfullscreen)은 핸들이 있는 살아 있는 윈도우에 저장된 요청 상태를 반환합니다. 윈도우를 숨겨도 요청 상태는 유지됩니다. X11 윈도우 관리자가 실제 크기 변경을 승인하는 시점은 더 늦을 수 있습니다.

---
### 9.9. ExCanvas (excanvas.h)

그리기 콜백에서 `canvas->gc()`는 `fbo`에 그리는 EXGL 컨텍스트를 반환합니다. 앱은 [`dc`](../refdoc/ko/api/ExCanvas.md#dc)에 앱이 소유한 백엔드를 연결하고 그리기 콜백에서 같은 `fbo`를 공유할 수 있습니다.

```text
class ExCanvas : public ExObject {
public:
    ExPoint origin;
    ExRegion update;
    ExRegion opaque;
    ExRegion copyRgn;
    ExImage fbo;
#ifdef WIN32
    ExMemDC* memDC = nullptr;
#endif
    int32 reservedHeight = 0;
    int32 reservedWidth = 0;
    ExAppGl* dc = nullptr;
public:
    ~ExCanvas() noexcept override;
    explicit ExCanvas() noexcept;
    ExglCtx& gc() noexcept;
    template<class T> T& gc() noexcept;
    template<class T> bool prepare() noexcept;
    bool isReady() const noexcept;
    bool covers(const ExBox& box) const noexcept;
    bool frameFailed() const noexcept;
    bool init(ExWidget* widget);
    bool init(int32 w, int32 h);
    bool init(int32 w, int32 h, ExImage::Buffer buffer);
    bool resize(int32 w, int32 h);
    bool ensureSize(int32 w, int32 h);
    virtual void deleteMemGC();
    virtual bool createMemGC(int32 width, int32 height);
};
```

`init(ExWidget*)`은 위젯 크기를 사용하며 `nullptr`를 전달하면 `ExApp::smSize`를 사용합니다. `resize()`는 [미리 확보한 범위](09_ExRender_With_ExImage_And_EXGL.md) 안에서 너비와 높이를 바꿉니다. `ensureSize()`는 공간이 부족하면 캔버스가 소유한 버퍼를 교체할 수 있습니다. `update`는 그릴 영역, `opaque`는 불투명 영역, `copyRgn`은 합성할 영역을 기록합니다. Windows 전용 `memDC`의 초깃값은 `nullptr`입니다.

---
### 9.10. ExRender (exrender.h)

[ExRender](../refdoc/ko/api/ExRender.md)는 GUI 스레드에서 위젯 트리를 그립니다. `render4MT()`는 같은 `render()`를 호출하는 호환 진입점입니다.

1. `Ex_Rebuild`가 설정되면 앞에서 뒤로 가림 관계를 계산합니다. 새로 노출된 영역과 불투명 영역을 반영합니다.
2. 변경 영역을 윈도우 경계로 자른 뒤 `canvas->update`와 다른 `painted`에 결과를 복사합니다. 호출자가 연결한 `update` 저장소가 넘치면 전체를 다시 그립니다. `painted`의 고정 저장소가 넘치면 출력 영역을 윈도우 전체로 바꿉니다.
3. 변경 영역이 남으면 뒤에서 앞으로 그립니다. 공용 풀 오류, 클리핑 영역의 용량 초과 또는 전용 캔버스 크기 변경 실패로 프레임을 폐기하면 `ExWindow::render()`는 `1`을 반환합니다. 성공하면 `0`을 반환하며 `painted.empty()`로 출력할 내용이 있는지 확인합니다.

```text
struct ExRender {
    static void render4MT(ExCanvas* canvas, ExWidget* widget);
    struct Culling4ST {
        ExRegion exposeAcc;
        ExRegion opaqueAcc;
        bool failed = false;
        void startCull(ExWidget* w, ExCanvas* canvas);
        void visit(ExWidget* w, bool inherited, ExCanvas* target);
        void contents(ExWidget* w, bool changed, ExCanvas* target);
        void layer(ExWidget* w, bool changed, ExBox oldExtent);
        static void hide(ExWidget* w) noexcept;
    };
    struct Drawing4ST {
        ExCanvas* canvas;
        ExRegion damageRgn;
        explicit Drawing4ST(ExCanvas* canvas) noexcept;
        void startDraw(ExWidget* w);
        void drawWidget(ExWidget* w, const ExRegion& visible);
        void drawRecurs(ExWidget* w);
    };
    static void render(ExCanvas* canvas, ExWidget* widget);
    static void render(ExCanvas* canvas, ExWidget* widget, ExRegion* painted);
};
```

자체 캔버스를 가진 위젯은 그 캔버스의 내용 갱신과 부모 캔버스로 합성하는 과정을 구분합니다. [exrender.cpp](../../libex2/extk/exrender.cpp)에서 확인하면 됩니다. 작업 스레드에서 완성한 Cairo 프레임을 게시하려면 툴킷의 [ExSurface](../refdoc/ko/api/ExSurface.md)를 사용할 수 있습니다.

#### 9.10.1. drawFunc 작성

그리기 콜백에서는 `self->calcRect()` 또는 `self->calcBox()`로 윈도우 기준 좌표를 구하고 `gl.clip(damage)`로 그리기 범위를 제한합니다. 위젯 상태는 읽기만 합니다. 배치나 표시 변경과 `damage()` 호출은 입력 처리기나 타이머 등 콜백 밖에서 합니다. [9.23절 예제](#923-사용-예와-최소-앱-골격)에서 `ExDrawFunc`를 멤버 함수와 연결하는 방법을 확인하면 됩니다.

---
### 9.11. ExApp / 메인 루프 (exapp.h)

#### 9.11.1. ExApp (정적 전역 상태)

```text
class ExApp {
public:
    static const char* appName;
    static ExWindow* mainWnd;
#ifdef WIN32
    static HINSTANCE hInstance;
    static HINSTANCE hPrevInstance;
    static LPSTR lpCmdLine;
    static int32 nCmdShow;
#endif
#ifdef __linux__
    static int32 argc;
    static char** argv;
#endif
#ifdef CONF_X11
    enum : int32 {
        WM_PROTOCOLS,
        WM_TAKE_FOCUS,
        WM_SAVE_YOURSELF,
        WM_DELETE_WINDOW,
        WM_MAX
    };
    struct EnvX11 {
        Atom wm_atom[WM_MAX];
        Display* display;
        Visual* visual;
        int32 screen;
        int32 depth;
        Window root;
        XImage* ximg;
    };
    static EnvX11 x11;
#endif
    static ExSize smSize;
    static ExTimer but_timer;
    static ExTimer key_timer;
    static uint64 key_flags;
    static uint32 key_state;
    static int32 button_x[2];
    static int32 button_y[2];
    static uint32 double_click_distance;
    static uint32 double_click_count;
    static uint32 button_react_delay;
    static uint64 button_click_time[2];
    static uint32 double_click_time;
    static uint32 button_number[2];
    static ExWidget* button_widget[2];
    static ExWindow* button_window[2];
#ifdef OSAL_WIN32
    static uint32 regAppMsgIndex;
#endif
    static void addCollectWidget(ExWidget* widget);
    static void addCollectWindow(ExWindow* window);
    static void collect();
    static void fini(int32 retCode);
#ifdef WIN32
    static void init(ExWatch* self, HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int32 nCmdShow);
#endif
#ifdef __linux__
    static void init(ExWatch* self, int argc, char* argv[]);
#endif
    static int32 runGui(ExWatch& gui, int32 (*entry)(void*), void* data = nullptr, size_t maxIomux = 256U);
    static bool initX11(ExWatch* watch);
    static bool finiX11(ExWatch* watch);
    static uint64 btnClickTime();
    static uint32& butRepeatCnt();
    static uint32& keyRepeatCnt();
};
```

버튼·키 반복 시간은 밀리초 단위입니다. `ex_but_timer_default_initial`과 `ex_but_timer_default_repeat`는 버튼의 초기 지연과 반복 주기를 설정합니다. 키는 `ex_key_timer_default_initial`과 `ex_key_timer_default_repeat`를 사용하며 `instant` 계열도 있습니다.

#### 9.11.2. 루프 함수

```text
int32 ExMainLoop();
void ExQuitMainLoop();
#ifdef OSAL_WIN32
inline uint32 ExRegAppMessage();
#endif
```

`ExMainLoop()`는 `exWatchDisp`의 GUI 루프를 실행합니다. `exWatchDisp`를 지정하면 그 워치만 모달 루프에 진입할 수 있습니다. GUI를 별도 스레드에서 실행할 때도 이 규칙이 적용됩니다. `ExQuitMainLoop()`로 종료를 요청해주세요. [`watch.beginModal(ctrl)`](../refdoc/ko/api/ExWatch.md#beginmodal)로 지역 제어 객체를 등록하고 응답자에게 같은 워치와 핸들을 전달합니다. `watch.runModal(ctrl)`은 `watch.endModal(handle)`의 정상 응답과 `watch.cancelModal(handle)`의 취소를 구분합니다. `ExApp::fini(retCode)`는 정리 후 프로세스를 종료하므로 `main()`으로 복귀하는 예제에서는 `ExModule::fini()`로 직접 정리합니다.

#### 9.11.3. 메인 루프에서의 flush

[ExWatch의 GUI 루프](../../libex2/extk/exmodal.cpp)는 한 번 반복할 때 `dispatch()`에서 메시지를 최대 64건 처리하고 만료된 타이머 콜백을 최대 64건 호출합니다. 메인 윈도우가 있으면 `ExApp::mainWnd->flush()`와 `ExApp::collect()`를 호출합니다. 내부 큐에 메시지가 남아 있으면 대기 없이 I/O를 확인합니다. 큐가 비었으면 다음 타이머 기한으로 대기 시간을 다시 계산합니다. 루프가 끝날 때도 `ExApp::collect()`를 호출합니다.

X11의 네이티브 윈도우를 직접 다룰 때는 워치를 초기화한 뒤 `ExApp::initX11(&watch)`로 디스플레이 연결을 준비하고 윈도우를 정리한 뒤 `ExApp::finiX11(&watch)`로 연결을 해제해주세요.

Windows의 기본 `onExFlush()`는 렌더링 후 GDI 출력을 처리합니다. Linux에서 실제 윈도우로 출력할 때는 앱이 `flushFunc`를 지정하고 변경 영역을 X11 또는 프레임버퍼에 전달합니다. [ExHost](../../libex2/exux/exhost.h)를 사용하면 이 작업을 플랫폼별 구현에 맡길 수 있습니다.

---
### 9.12. ExWatch (exwatch.h)

`ExWatch`는 `ExThread`를 상속하고 타이머 집합과 I/O 감시를 관리합니다. Linux에서는 기본적으로 epoll을 사용합니다. `IOMUX_PPOLL` 분기와 Windows의 핸들 대기 경로도 있습니다.

GUI 빌드에서는 [exmodal.h](../../libex2/extk/exmodal.h)에 모달 제어 타입을 정의하고 [exmodal.cpp](../../libex2/extk/exmodal.cpp)에서 GUI 루프와 응답 처리를 구현합니다. `EX_CORE_ONLY`를 정의한 `libec2` 빌드에서는 `ExWatch`의 모달 상태와 GUI 루프를 제외합니다.

```text
static uint64 tickAppLaunch;
ExHookProc hookStartup;
ExHookProc hookProcess;
ExHookProc hookCleanup;
~ExWatch() noexcept override;
#ifdef EX_CORE_ONLY
explicit ExWatch(const char* name) noexcept;
#else
static constexpr size_t DefaultModalLimit = 8U;
explicit ExWatch(const char* name, size_t modalLimit = DefaultModalLimit) noexcept;
#endif
bool fini();
bool init(size_t max_iomux = 256UL, size_t stacksize = 1048576UL);
static constexpr size_t PostCapacity = 64U;
template<size_t IoSlots, size_t Posts = PostCapacity> class Storage;
template<size_t IoSlots, size_t Posts>
bool init(Storage<IoSlots, Posts>& store, size_t stacksize = 1048576UL);
struct Post;
bool post(ExCallback& callback, const void* payload = nullptr);
bool postBatch(const Post* items, size_t count);
bool setPostBudget(size_t limit) noexcept;
size_t getPostBudget() const noexcept;
bool setTimerCheckInterval(size_t count) noexcept;
size_t getTimerCheckInterval() const noexcept;
uint64 postOverflows() const noexcept;
template<typename T> class Latest;
bool leave() const;
bool enter() const;
bool isOwner() const noexcept;
bool wakeup() const;
uint32 setHalt(uint32 r = Ex_Halt);
uint32 getHalt() const;
uint64 getTick() const;
uint32 getTickMs() const;
uint32 onWake(ExWatch*, const epoll_event* ev);
uint32 proc(const ExThread* const self);
uint32 process(uint32 hook = ExHookProc::Process);
#ifndef EX_CORE_ONLY
uint32 guiloop(uint32 hook = ExHookProc::Process);
[[nodiscard]] ExModalHandle beginModal(ExModalCtrl& ctrl);
[[nodiscard]] ExModalResult runModal(ExModalCtrl& ctrl);
[[nodiscard]] bool endModal(ExModalHandle handle, void* value = nullptr);
[[nodiscard]] bool cancelModal(ExModalHandle handle);
size_t modalDepth() const noexcept;
size_t modalLimit() const noexcept;
size_t modalPeak() const noexcept;
#endif
bool ioAdd(ExCallback& callback, ExIoFd mux_fd, uint32 events = EPOLLIN | EPOLLERR);
bool ioMod(ExCallback& callback, ExIoFd mux_fd, uint32 events = EPOLLIN | EPOLLERR);
bool ioDel(const ExIoFd mux_fd);

extern ExWatch* exWatchMain;
extern ExWatch* exWatchLast;
extern ExWatch* exWatchDisp;
#ifndef EX_CORE_ONLY
enum class ExModalEnd : uint8 {
    Pending, Answered, Cancelled, Halted, Invalid, DepthLimit
};
struct ExModalResult { ExModalEnd end; void* value; };
struct ExModalCtrl {
    ExModalCtrl() noexcept;
    ~ExModalCtrl() noexcept;
    ExModalEnd status() const noexcept;
};
#endif
```

`ExHookProc`의 `Startup`, `Process`, `Cleanup`은 각 훅의 단계입니다. `hookProcess`의 기본값은 `ExWatch::process`입니다. `ioAdd()`와 `ioMod()`의 기본 이벤트는 `EPOLLIN | EPOLLERR`입니다. `ioDel()`로 감시 대상을 해제해주세요.

`Storage<IoSlots, Posts>`는 워치 한 개에만 연결하고 `fini()`까지 주소를 유지합니다. `Posts`는 1~64 사이의 2의 거듭제곱입니다. `init()` 전에 한 번에 처리할 게시 건수(기본 64건)와 타이머 확인 간격(기본 8건)을 각각 1~64로 정할 수 있습니다. `postBatch()`는 전체를 등록하거나 거부합니다. `postOverflows()`는 공간 부족으로 거절한 게시 요청 수를 반환합니다. 일괄 게시도 한 건으로 셉니다. 콜백과 데이터는 처리를 마칠 때까지 유지합니다. `Latest<T>`는 최신 값 하나만 저장하며 워치를 깨우지 않습니다.

`ExApp::init()`은 최초 스레드를 Main Watch에 등록합니다. [`ExApp::runGui()`](../refdoc/ko/api/ExApp.md#rungui)를 호출하면 `exWatchMain`은 공통 입출력을 처리하고 `exWatchLast`와 `exWatchDisp`는 GUI 스레드의 워치를 가리킵니다. GUI 진입 함수는 이미 워치 잠금을 보유합니다. [`isOwner()`](../refdoc/ko/api/ExWatch.md#isowner)는 호출 스레드의 잠금 보유 여부를 확인합니다. `getTick()`은 마이크로초, `getTickMs()`는 밀리초 단위입니다.

---
### 9.13. ExTimer (extimer.h)

[ExTimer](../refdoc/ko/api/ExTimer.md)는 `ExWatch`의 이벤트 루프에서 실행합니다. 등록된 타이머의 주소가 유지되어야 하므로 복사와 이동은 금지됩니다.

```text
const void* object;
union {
    mutable uint64 u64[4];
    mutable uint32 u32[8];
    mutable void* ptr[4];
};
template <typename T> T& userdata_of() const;
~ExTimer() noexcept override;
explicit ExTimer() noexcept;
ExTimer(const ExTimer&) = delete;
ExTimer& operator=(const ExTimer&) = delete;
ExTimer(ExTimer&&) = delete;
ExTimer& operator=(ExTimer&&) = delete;
void fini();
void setup(ExWatch* watch, const ExCallback& callback, const void* object = nullptr);
void init(ExWatch* watch, uint32(*f)(void*, ExWidget*, ExCbInfo*), void* d, ExWidget* widget);
void init(ExWatch* watch, uint32(*f)(void*, ExTimer*, ExCbInfo*), void* d);
template <typename A, typename B, typename C>
void init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d);
template <typename A, typename B, typename C>
void init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*));
template <typename A, typename B, typename C>
void init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d, B* obj);
template <typename A, typename B, typename C>
void init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*), B* obj);
template <typename A, typename B, typename C>
void initBound(ExWatch* watch, A* receiver, uint32(A::*method)(B*, C*));
template <typename A, typename B, typename C>
void initBound(ExWatch* watch, const ExWeakLife& life, A* receiver,
               uint32(A::*method)(B*, C*));
bool isActive() const noexcept;
void stop();
void start(uint32 initial, uint32 repeat = 0U);
bool startUs(uint64 initial, uint64 repeat = 0U);
bool startAt(uint64 deadline, uint64 repeat = 0U);
uint64 tick() const;
operator uint64 () const;
```

- `init()`과 `setup()`은 직접 관리하는 콜백을 등록합니다. `watch`가 `nullptr`이면 `exWatchLast`를 사용합니다. `init()`에서 객체를 생략하면 콜백은 `ExTimer*` 또는 `ExObject*`를 받습니다. 객체를 명시하면 콜백의 포인터 형식으로 변환할 수 있어야 하며, 빈 포인터를 넘기면 `fini()`로 등록을 해제합니다. `setup()`은 호출자가 객체의 타입을 맞춰야 합니다.
- `ExCbInfo::timer()`는 `Ex_CbTimer`에서 `data`에 담긴 타이머를 반환하고 다른 이벤트에서는 `nullptr`를 반환합니다. [타이머 회귀 시험](../../appdemo/tests/watch_timer.cpp)은 같은 콜백에 위젯을 전달해도 만료된 타이머를 구별할 수 있는지 확인합니다.
- `initBound()`는 수신자의 `lifetime()` 또는 명시한 약한 토큰을 사용합니다. 콜백은 `ExTimer*`와 `ExCbInfo*`를 받습니다. 수신자가 무효화되면 예약이 취소되며 다시 초기화하기 전에는 `start()`를 호출해도 작동하지 않습니다.
- `start(initial, repeat)`의 인자는 밀리초입니다. `repeat`가 0이면 한 번만 실행합니다. `tick()`은 연결된 워치의 시각, `uint64` 변환은 저장된 만기 시각이며 모두 마이크로초입니다. 워치가 연결된 동안에만 `tick()`을 사용해주세요.
- `startUs()`는 상대 지연, `startAt()`은 `ExGetTickCount()` 기준 절대 만료 시각을 받습니다. 두 함수 모두 마이크로초 단위이며 지난 주기는 건너뛰고 원래 주기를 유지합니다. 첫 만료 시각과 현재 시각의 차이나 반복 주기가 2⁶²µs 이상이면 `false`를 반환하고 기존 예약을 유지합니다.
- `isActive()`는 타이머 집합에 등록되어 있는지 확인합니다. 만기 콜백을 실행하기 직전에 등록이 해제됩니다. 콜백에서 `stop()`, `start()` 또는 `fini()`를 호출하면 기존 반복 예약은 취소됩니다.
- `Ex_Remove`나 `Ex_Break`를 반환하면 자동 반복이 끝나고 `Ex_Halt`는 워치 중단을 요청합니다. 지역 타이머도 워치보다 먼저 정리하면 사용할 수 있습니다. `stop()`은 예약만 취소하고 `fini()`는 수명 연결과 워치 참조도 해제합니다.

---
### 9.14. 메시지 (exmessage.h)

#### 9.14.1. ExMsg

```text
struct ExMsg {
    HWND hwnd;
    int32 message;
    uint32 wParam;
    int64 lParam;
    int64 lResult;
    uint32 time;
    uint32 flag;
    ExPoint pt;
    ExSize sz;
    uint64 u64[2];
    ExObject* emitter;
    ExObject* collector;
    void* data;
    ExMsg() noexcept;
    ExMsg(HWND hwnd, int32 message = 0, uint32 wParam = 0U, int64 lParam = 0LL) noexcept;
    ExMsg(const ExMsg&) noexcept = default;
    ExMsg& operator = (const ExMsg&) noexcept = default;
    ExMsg& set(HWND wnd, int32 msg, int32 wpa, int64 lpa) noexcept;
    void clear() noexcept;
};
```

[ExMsg](../../libex2/extk/exmessage.h#L234-L278)의 `u64` 배열에는 64비트 값 두 개(16바이트)를 저장합니다. `ExMsg()`는 필드를 `None`, 0과 널 포인터로 초기화합니다. `set()`은 대상·종류·`wParam`·`lParam`만 갱신하므로 배열과 포인터까지 초기화하려면 `clear()`를 호출해주세요.

Linux에서는 `WM_CREATE`, `WM_DESTROY`, `WM_SIZE`, `WM_PAINT`, `WM_CLOSE`, `WM_QUIT`, `WM_KEYDOWN`, `WM_KEYUP`, `WM_CHAR`, `WM_MOUSEMOVE`, `WM_LBUTTONDOWN` … `WM_MBUTTONDBLCLK`, `WM_APP`와 `VK_*` 키 코드를 Win32와 같은 값으로 정의합니다. `MSG` 구조체도 정의합니다.

내부 메시지는 `WM_CbRemove`, `WM_ExEvEmit`, `WM_ExEvWake`입니다. `flag`의 `Ex_PtrCancelled`는 포인터 취소를, 포인터 메시지의 `wParam`에 있는 `Ex_PtrModShift`와 `Ex_PtrModCtrl`은 보조 키를 나타냅니다.

#### 9.14.2. 메시지 큐

```text
class ExMsgFifo : private tmemfifo<ExMsg, 256U> {
public:
    bool enter() const;
    bool leave() const;
    size_t capacity() const;
    size_t size() const;
    size_t spare() const;
    bool empty() const;
    bool is_full() const;
    void clear();
    ExMsgFifo() noexcept;
    bool post(const ExMsg& em, bool mergeMoves = false);
    bool post(const ExMsg& em, const ExWeakLife& receiver);
    bool getMessage(ExMsg& em);
    bool seekMessage(ExMsg& em, size_t index = 0) const;
    // Remove matching messages and reclaim expired entries.
    uint32 filter(const int32 msg_min, const int32 msg_max);
    uint32 filter(int32 msg_min, int32 msg_max, HWND hwnd);
};
extern ExMsgFifo exMsgList;
bool ExPostMessage(const ExMsg& em, bool mergeMoves = false);
bool ExPostMessage(const ExMsg& em, const ExWeakLife& receiver);
bool ExEmitMessage(const ExMsg& em);
bool ExEmitMessage(int32 message, uint32 wParam, int64 lParam = 0LL);
bool ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y);
bool ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y, uint32 pointerModifiers);
#ifdef __linux__
bool PostMessage(HWND hwnd, int32 message, uint32 wparam = 0U, int64 lparam = 0LL);
#endif
#ifdef WIN32
bool ExPeekMessage(MSG& msg);
#endif
#ifdef __linux__
bool ExPeekMessage(ExMsg& em);
#endif
```

- [ExMsgFifo](../refdoc/ko/api/ExMsgFifo.md)는 256개 슬롯을 사용합니다. `size()`는 유효한 메시지만 셉니다. 큐가 가득 차면 만료된 수신자 슬롯을 회수한 뒤 빈자리를 확인합니다. `post()`는 메시지를 넣을 수 없거나 수명 토큰이 이미 만료되었으면 `false`를 반환합니다. `post()` 자체는 워치를 깨우지 않습니다.
- [ExPostMessage()](../refdoc/ko/api/Global.md#expostmessage)는 `exWatchDisp`가 비어 있으면 실패합니다. 큐를 비울 때까지 연속 게시는 `exWatchDisp` 알림을 공유합니다. `ExApp::runGui()`를 사용하는 동안에는 GUI 스레드의 워치가 이 알림을 받습니다.
- `mergeMoves`를 허용한 연속 `WM_MOUSEMOVE`만 병합할 수 있습니다. 윈도우·발생원·보조 키와 버튼 상태·플래그가 같고 수명 토큰, 별도 데이터, 수집 대상이 없어야 합니다. 두 번째 `ExPostMessage()` 오버로드는 수명을 확인하며 이동을 병합하지 않습니다.
- `seekMessage(copy, index)`와 `getMessage(copy)`는 잠금 안에서 만료된 항목을 건너뛰고 값을 복사합니다. 유효한 메시지가 없으면 출력값을 유지하고 `false`를 반환합니다.
- `filter()`는 범위 양 끝을 포함하며 일치하는 메시지를 즉시 제거합니다. 메인 윈도우를 지정하면 `None`으로 게시한 메시지도 포함합니다. 만료된 항목은 정리하고 나머지 메시지의 순서를 유지합니다.

---
### 9.15. 스레드와 동기화 (exthread.h)

#### 9.15.1. ExThread

```text
class ExThread : public ExObject {
public:
    const char* name;
    enum Attr { Detached = 0, Joinable = 1 };
    enum Prio { PrioLow, PrioNormal, PrioHigh, PrioUrgent };  // Linux
    class Proc;
    enum class State : uint8 { Idle, Borrowed, Joinable, Detached };
    State getState() const noexcept;

    explicit ExThread(const char* name) noexcept;
    bool create(const Proc& proc, size_t stacksize = 1048576UL, bool joinable = true);
    bool join(uint wait = 4000U);
#ifdef WIN32
    DWORD id() const noexcept;
    static void exit(DWORD dwExitCode);
    int32 getPriority() const noexcept;
    int32 setPriority(int32 priority);
#else
    pthread_t id() const noexcept;
    static void exit(void* retval);
#endif
    static ExThread* self() noexcept;           // TLS에 저장된 현재 스레드
};

void   ExGetCurrentTime(ExTimeVal* result) noexcept;
uint64 ExThreadGetTime() noexcept;
```

`ExThread worker("worker")`를 생성하고 `worker.create(ExThread::Proc(this, &MyObj::run))`으로 시작합니다. `uint32 MyObj::run(const ExThread*)` 콜백이 끝날 때까지 수신자가 살아 있어야 합니다. 조인 가능한 스레드는 `join()` 결과를 확인하고 정리해주세요. `ExThread::self()`는 현재 스레드의 TLS를 조회합니다.

Linux에서 [`ExModule::init()`](../refdoc/ko/api/ExModule.md#init)은 비어 있지 않은 `pathname`을 복사해 초기화와 종료 로그에 사용합니다. [`getName()`](../refdoc/ko/api/ExModule.md#getname), [`getPath()`](../refdoc/ko/api/ExModule.md#getpath), [`getFullPath()`](../refdoc/ko/api/ExModule.md#getfullpath)는 스레드 등록 전에도 호출할 수 있습니다. 처음 조회에 성공하면 실행 파일의 전체 경로를 저장하고 각각 파일명, 디렉터리, 전체 경로를 가리키는 `std::string_view`를 반환합니다. 세 뷰는 [`fini()`](../refdoc/ko/api/ExModule.md#fini) 뒤에도 유효합니다. 경로 버퍼의 크기 [`ExModule::max_path`](../refdoc/ko/api/ExModule.md#max_path)는 종료 널 문자를 포함해 512바이트입니다.

Windows에서 `join()`이 시간 초과로 `false`를 반환하면 핸들을 유지하므로 다시 기다릴 수 있습니다. Linux에서는 `wait`를 무시합니다. [ExThread API](../refdoc/ko/api/ExThread.md)에서 상태 전이를, [ExModule API](../refdoc/ko/api/ExModule.md)에서 프로세스 등록·해제 조건을 확인하면 됩니다.

#### 9.15.2. ExEvCnt / ExMutex / ExAutoLock

```text
class ExEvCnt {
public:
    explicit ExEvCnt() noexcept;
    ~ExEvCnt() noexcept;
    bool init() noexcept;
    void fini() noexcept;
    bool signal() const;                    // setEvent(1)
    bool reset() const;                     // getEvent()
    bool getEvent(uint64* u64 = nullptr) const;
    bool setEvent(uint64 u64 = 1UL) const;
    bool isSignaled() const;
#ifdef WIN32
    operator HANDLE () const;
#else
    operator int32 () const;
#endif
};

class ExMutex {
public:
    explicit ExMutex() noexcept;
    ~ExMutex() noexcept;
    bool lock() const noexcept;
    bool trylock() const noexcept;
    bool unlock() const noexcept;
    bool isowner() const noexcept;
};

class ExAutoLock {         // RAII
public:
    explicit ExAutoLock(const ExMutex& mutex) noexcept;
    ~ExAutoLock() noexcept;
    ExAutoLock(const ExAutoLock&) = delete;
    ExAutoLock& operator = (const ExAutoLock&) = delete;
};
```

[ExEvCnt](../refdoc/ko/api/ExEvCnt.md)는 Linux에서 `eventfd`를, Windows에서 수동 재설정 이벤트와 카운터를 사용합니다. `signal()`은 1을 더하고 `setEvent(n)`은 지정한 값을 더합니다. `isSignaled()`는 신호를 소비하지 않고 상태를 확인합니다. `getEvent(&count)`는 누적값을 읽고 카운터를 비우며 `reset()`은 값을 버립니다. 신호가 없으면 Linux에서는 신호를 기다리고 Windows에서는 신호를 기다리지 않습니다. Linux에서는 읽기 준비를 확인하고 한 소비자가 처리하도록 구성해주세요.

[ExMutex](../refdoc/ko/api/ExMutex.md)는 잠금을 소유한 스레드의 재진입을 허용합니다. 기다리지 않고 잠금을 시도할 때는 `trylock()`을 사용합니다. 범위 기반 잠금에는 `ExAutoLock`을 사용하며 잠금이나 해제에 실패하면 실행을 중단합니다.

---
### 9.16. ExImage와 색상 매크로 (eximage.h)

#### 9.16.1. ExImage

```text
class ExImage : public ExObject {
public:
    uint32 type;
    int32 bpp;
    int32 bpl;
    int32 width;
    int32 height;
    uint32 format;
    uint32 chroma;
    uint32 flags;
    uint8* bits;
    ~ExImage() noexcept override;
    explicit ExImage() noexcept;
    struct Buffer { void* data; size_t bytes; int32 stride = 0; };
    static ExImage* create(int32 width, int32 height, uint32 type);
    bool init(int32 width, int32 height, uint32 type);
    bool init(int32 width, int32 height, uint32 type, Buffer buffer);
    bool load(const char* fname, bool query = false);
    size_t getBitsSize() const noexcept;
    bool loadFd(ExIoFd file, uint32 imageFormat, bool query = false);
    bool savePng(const char* fname) const;
    bool savePngFd(ExIoFd file) const;
    bool getPixel(int32 x, int32 y, uint32& argb) const noexcept;
    bool setPixel(int32 x, int32 y, uint32 argb) noexcept;
    bool fill(uint32 argb) noexcept;
    bool makeTrans(uint32 transColor) noexcept;
    bool applyOpacity(uint8 opacity) noexcept;
    bool grayscale() noexcept;
    bool invert() noexcept;
    bool flip(bool horizontal, bool vertical) noexcept;
    bool scaleFrom(const ExImage& src, const ExBox* area = nullptr) noexcept;
    bool rotateFrom(const ExImage& src, int32 degrees) noexcept;
    void clear();
    static int32 getBitsPerPixel(uint32 type) noexcept;
    static int32 getBytesPerLine(int32 w, int32 bpp) noexcept;
};
```

`bits`는 픽셀 데이터의 시작 주소이고 `bpl`은 32비트 경계에 맞춘 한 행의 바이트 수입니다. `ExglCtx::Surface`는 `ExImage`의 별칭입니다. `getBitsSize()`는 `bpl`과 `height`의 곱을 반환합니다.

`Buffer`를 넘기면 외부 픽셀 저장소를 빌려 씁니다. 이미지 정리가 끝날 때까지 저장소를 유지합니다. 픽셀을 직접 쓴 뒤에는 `ExglSurface::markDirty(&image)`를 호출합니다.

[eximage.cpp](../../libex2/extk/eximage.cpp)의 `load()`는 확장자에 따라 PNG, BMP, GIF, JPEG, TIFF 로더를 선택합니다. `query = true`이면 정보만 조회합니다. GIF87a와 GIF89a는 첫 프레임만 논리 화면 크기로 읽습니다. Classic TIFF는 첫 페이지를 읽습니다. 픽셀을 읽은 뒤 32bpp `Ex_IMAGE_DIRECT_8888` PNG에 알파 사전 곱셈을 적용합니다. `loadFd()`와 `savePngFd()`는 호출자가 연 `ExIoFd`를 사용합니다. `makeTrans()`는 색상 키를 투명하게 만들고 `applyOpacity(128)`은 모든 성분에 128/255를 곱합니다. [ExImage와 EXGL](09_ExRender_With_ExImage_And_EXGL.md)에서 변환과 성능을 비교합니다.

#### 9.16.2. 픽셀 포맷

| 상수 | 값 | 배치 | bpp |
|---|---|---|---|
| `Ex_IMAGE_DIRECT_8888` | 0x20 | AARRGGBB | 32 |
| `Ex_IMAGE_DIRECT_888` | 0x21 | RRGGBB | 24 |
| `Ex_IMAGE_DIRECT_565` | 0x22 | RGB565 | 16 |
| `Ex_IMAGE_DIRECT_555` | 0x23 | xRGB555 | 16 |
| `Ex_IMAGE_DIRECT_444` | 0x24 | xxxxRGB444 | 16 |
| `Ex_IMAGE_DIRECT_4444` | 0x25 | ARGB4444 | 16 |
| `Ex_IMAGE_DIRECT_1555` | 0x26 | ARGB1555 | 16 |

[loadFd()](../refdoc/ko/api/ExImage.md#loadfd)는 기본 빌드에서 `Ex_IMM_BMP`(0), `Ex_IMM_GIF`(1), `Ex_IMM_JPG`(2), `Ex_IMM_PNG`(5), `Ex_IMM_TIFF`(6)을 지원합니다. 나머지 파일 형식 상수는 디코더를 제공하지 않습니다. `Ex_IMM_LOAD`와 `Ex_IMM_QUERY`는 로드 옵션 상수이며 `loadFd()`의 세 번째 인자 `query`는 `bool`입니다.

#### 9.16.3. 색상 매크로 (uint32 = 0xAARRGGBB)

| 분류 | 매크로 |
|---|---|
| 생성 | `ExRGB(r,g,b)`, `ExRGBA(r,g,b,a)`, `ExARGB(a,r,g,b)`, `ExGray(v)`/`ExGrey(v)`, `ExCMY`, `ExCMYK` |
| 분해 | `ExRValue(c)`, `ExGValue(c)`, `ExBValue(c)`, `ExAValue(c)`, `ExGrayValue(c)` |
| 연산 | `ExLighterColor(c)`, `ExDarkerColor(c)`, `ExALighterColor`, `ExADarkerColor`, `ExAverageColor(a,b)` |
| 16비트 변환 | `Ex565to8888`, `Ex8888to565`, `ExRGB565`, `Ex555to8888`, `Ex8888to555`, `ExRGB555`, `Ex1555to8888`, `Ex8888to1555`, `ExRGB1555`, `Ex444to8888`, `Ex8888to444`, `ExRGB444`, `Ex4444to8888`, `Ex8888to4444`, `ExRGB4444` |
| 16비트 분해 | `ExRedValue565` 등 RGB 채널의 `Value565`, `Value555`, `Value1555`, `Value444`, `Value4444` 계열과 `ExAlphaValue1555`, `ExAlphaValue4444` |
| 기타 | `_ExSWAPRGB(c)` (R↔B 교환), `ExCalcPercentage(a,b)` (16.16 고정소수점 a/b 백분율) |

#### 9.16.4. EXGL의 직접 픽셀 연산

EXGL과 Cairo 구성 모두 [EXGL 함수](../../libex2/exgl/exgl.h)에 이미지 참조를 전달합니다. 이미지 좌표를 사용하며 위젯 그리기 콜백에서는 전달받은 손상 영역만 그립니다.

```text
enum class ExglFillMode { Replace, Rgb, Alpha, AlphaOr };
enum class ExglBlitMode { Copy, Alpha, Over };

bool exglBitmapFill(ExImage& dst, const ExBox& box, uint32 value,
                    ExglFillMode mode = ExglFillMode::Replace) noexcept;
bool exglBitmapFill(ExImage& dst, const ExBox& box, uint32 inside, uint32 outside,
                    ExglFillMode mode = ExglFillMode::Replace) noexcept;
void exglBitmapDrawBox(ExImage& dst, const ExBox& box, uint32 argb) noexcept;
void exglBitmapBlit(ExImage& dst, const ExRect& area, const ExImage& src,
                    const ExPoint& from = {0, 0}, ExglBlitMode mode = ExglBlitMode::Copy) noexcept;
```

[`exglBitmapFill()`](../refdoc/ko/api/ExImage.md#exglbitmapfill)은 기본적으로 네 채널을 교체합니다. 값을 두 개 넘기면 상자 바깥까지 채웁니다. [`exglBitmapDrawBox()`](../refdoc/ko/api/ExImage.md#exglbitmapdrawbox)는 잘린 상자 안쪽에 1픽셀 두께로 테두리를 그립니다. 1×1이면 한 픽셀만 찍습니다.

[`exglBitmapBlit()`](../refdoc/ko/api/ExImage.md#exglbitmapblit)은 원본의 `from`을 대상 사각형 `area`의 왼쪽 위에 맞춥니다. `Copy`는 ARGB 전체를, `Alpha`는 알파만 복사합니다. `Over`는 알파를 미리 곱한 픽셀을 합성합니다. 원본과 대상 버퍼는 겹치지 않아야 합니다.

---
### 9.17. 그리기 API (appgl.h)

#### 9.17.1. EXGL과 Cairo

기본 빌드는 [ExglCtx](../../libex2/exgl/exglctx.h)의 멤버 함수를 사용합니다. 선택 구성의 [앱 공용 AppGl](../../appcommon/appgl.h)은 Cairo를 직접 호출합니다. 다음은 EXGL의 사각형 그리기 함수입니다.

```text
static ExglCtx* ExglCtx::create(ExImage* target) noexcept;
void ExglCtx::setSourceRgb(double r, double g, double b) noexcept;
ExglFontExtents ExglCtx::fontExtents() const noexcept;
ExglTextExtents ExglCtx::textExtents(const char* text) const noexcept;
void ExglCtx::rectangle(double x, double y, double w, double h) noexcept;
void ExglCtx::fill() noexcept;
static void ExglCtx::destroy(ExglCtx* gc) noexcept;
```

`FD8V()`는 `int32` 또는 `uint32` 값을 255로 나눕니다. 반환형은 Windows에서 `float32`, Linux에서 `float64`입니다.

#### 9.17.2. AppGl

기본 구성에서 `AppGl`은 `ExglCtx`의 별칭입니다. `CONF_CAIRO=1`로 컴파일하면 [`prepare<AppGl>()`](../../appcommon/appgl.cpp)이 `canvas->fbo`의 픽셀에 재사용할 Cairo 컨텍스트를 연결합니다. `saveDraw()`와 `identityMatrix()` 다음에 `clip(damage)`를 호출하면 캔버스 원점을 보정하고 전달받은 사각형 안에서만 그립니다. `restoreDraw()`는 상태와 경로를 복원하고 표면을 플러시한 뒤 EXGL에 픽셀 변경을 알립니다. `ExCanvas::gc()`는 계속 EXGL 컨텍스트를 반환합니다.

```text
class AppGl {
public:
    struct Face {
        cairo_font_face_t* crf = nullptr;
        struct FT_FaceRec_* ftFace = nullptr;
        static void finiFtLib();
        static void initFtLib();
        bool load(const char* path, const char* name);
        void destroy();
    };
    using Rect = ExglCtx::Rect;
    using Point = ExglCtx::Point;
    using Box = ExglCtx::Box;
    using Color = ExglCtx::Color;
    using Size = ExglCtx::Size;
    using Context = cairo_t;
    using FontFace = cairo_font_face_t;
    using Surface = cairo_surface_t;
    using Pattern = ExglPattern;
    using ImageSurface = std::unique_ptr<cairo_surface_t, decltype(&cairo_surface_destroy)>;
    static ImageSurface surface(const ExImage& image) noexcept;
    ~AppGl() noexcept;
    AppGl(ExCanvas* canvas, const ExRegion* damage) noexcept;
    explicit AppGl(ExglCtx& gl) noexcept;
    [[nodiscard]] bool saveDraw() noexcept;
    void identityMatrix() noexcept;
    void clip(const ExRegion* region) noexcept;
    void restoreDraw() noexcept;
    operator cairo_t* () const noexcept;
    cairo_t* gc() const noexcept;
    void fill_rect_rgba(const Rect& r, const Color& c);
    void fill_rect_rgba(float64 x, float64 y, float64 w, float64 h, const Color& c);
    ExglTextMetrics textMetrics(const char* text) const;
    void set_font(cairo_font_face_t* font, float64 size);
};

void exDrawText(AppGl& gl, const char* text, const ExglColor& color,
                const ExglPoint& point);
void exDrawText(AppGl& gl, const char* text, const ExglColor& color,
                const ExglRect& box, uint32 flags = 0U);
```

`Color` 생성자의 인자 순서는 빨강·초록·파랑·알파입니다. `setv()`는 8비트 채널 값으로 설정합니다.

독립 함수 [`exDrawText()`](../refdoc/ko/api/AppGl.md#exdrawtext)는 첫 인자로 `AppGl`이나 `ExglCtx`를 받습니다. 기준선 시작점을 넘기면 그 위치에서 한 줄을 그립니다. 사각형을 넘기면 `flags`에 `ExglText`의 가로·세로 정렬 상수를 비트 OR로 조합해 정렬합니다. `ExglText::Left | ExglText::VCenter`는 왼쪽 가운데에 정렬합니다. `ExglText::Center`와 `ExglText::VCenter`는 모두 0이므로 인자를 생략하면 가로와 세로 모두 가운데에 정렬합니다.

[`ExglText::align()`](../../libex2/exgl/exgltypes.h)은 `AppGl`과 `ExglCtx`가 공유하는 정렬 함수입니다. 같은 문구를 반복해 그릴 때는 `gl.textMetrics(text)`로 구한 [`ExglTextMetrics`](../../libex2/exgl/exgltypes.h)를 저장합니다. 사각형의 위치나 크기가 바뀌면 `ExglText::align(metrics, rc)`로 기준선 시작점을 계산해 `exDrawText()`에 전달합니다. 이 과정에는 `libexux`가 필요하지 않습니다.

---
### 9.18. 메모리 유틸리티 (exmemory.h)

#### 9.18.1. tmemfifo

고정 크기 원형 FIFO입니다. 동적 할당을 하지 않습니다.

```text
template <typename T, size_t Capacity = 64UL>
class tmemfifo {
public:
    tmemfifo() noexcept;
    size_t size() const;
    size_t capacity() const;
    size_t spare() const;
    bool is_full() const;
    bool empty() const;
    void clear();
    T& at(size_t i);
    T& head();
    T& tail();
    const T& at(size_t i) const;
    const T& head() const;
    const T& tail() const;
    T& pull_head();
    T& push_tail();
    size_t truncat2(size_t len);
    size_t peek(T* const buf, size_t len) const;
    size_t pull(T* const buf, size_t len);
    size_t push(const T* const buf, size_t len);
};
```

`push_tail()`과 `pull_head()`를 호출하기 전에 각각 빈 공간과 데이터가 있는지 확인해주세요. `push()`와 `pull()`은 실제 처리한 개수를 반환합니다. `peek()`는 데이터를 유지하고, `truncat2()`는 앞에서부터 지정한 수만큼 버립니다.

#### 9.18.2. 함수

```text
#ifdef WIN32
void* ExShmemCreate(size_t size, const char* name);
int32 ExShmemDestroy(void* addr);
#endif
void* ExHeapAllocate(size_t size);
void ExHeapDeallocate(void* ptr);
template <typename T> struct ExHeapManager {
    static T* allocate(size_t num_entry);
    static void deallocate(void* ptr);
};
inline void exbcopy(const void* src_ptr, void* dst_ptr, size_t n_bytes);
inline void exmemmove(void* dst_ptr, const void* src_ptr, size_t n_bytes);
inline void* exmemdup(const void* mem, size_t n_bytes);
inline char* exstrdup(const char* mbs);
inline wchar* exwcsdup(const wchar* wcs);
inline void* exmemset4(void* dst_ptr, uint32 set_val, size_t n_bytes);
inline void* exmemcpy4(void* dst_ptr, const void* src_ptr, size_t n_bytes);
inline void* exmemmov4(void* dst_ptr, const void* src_ptr, size_t n_bytes);
inline int32 exmemcmp4(const void* buf1, const void* buf2, size_t n_bytes);
inline uint32 exmemsum4(const void* data, size_t n_bytes);
inline uint8 exmemsum(const void* data, size_t n_bytes);
extern char* exstrcpy(char* __restrict __dest, const char* __restrict __src);
extern char* exstrncpy(char* __restrict __dest, const char* __restrict __src, size_t __n);
extern char* exstrcat(char* __restrict __dest, const char* __restrict __src);
extern char* exstrncat(char* __restrict __dest, const char* __restrict __src, size_t __n);
extern int exstrcmp(const char* __s1, const char* __s2);
extern int exstrncmp(const char* __s1, const char* __s2, size_t __n);
```

`exbcopy()`는 원본, 대상 순서이며 `exmemmove()`는 대상, 원본 순서입니다. `exmemset4()` 등 4바이트 단위 함수에도 바이트 수를 지정합니다.

---
### 9.19. 문자열/인코딩/도구 (exiconv.h, extools.h)

#### 9.19.1. exiconv.h

```text
class ExCPACP0 {
public:
    union {
        char* mbs;
        wchar* wcs;
    };
    ~ExCPACP0();
    ExCPACP0(const char* src);
    ExCPACP0(const wchar* src);
    operator char* ();
    operator wchar* ();
};
class ExCPUTF8 {
public:
    union {
        char* mbs;
        wchar* wcs;
    };
    ~ExCPUTF8();
    ExCPUTF8(const char* src);
    ExCPUTF8(const wchar* src);
    operator char* ();
    operator wchar* ();
};
int32 mbs2wcs(wchar* wcs, int wcslen, const char* src, int srclen, uint codepage);
int32 wcs2mbs(char* mbs, int mbslen, const wchar* src, int srclen, uint codepage);
const char* wcs2utf8(const ucs2_t* wcs);
const char* wcs2utf8(const ucs4_t* wcs);
int32 strsplit(char** const toc, const int tno, char* src, const char del);
char* strltrim(char* src, const char* const tch);
char* strrtrim(char* src, const char* const tch);
char* strtrim(char* const src, const char* const tch);
```

`ExCPACP0`과 `ExCPUTF8`은 각각 시스템 코드 페이지와 UTF-8 변환을 지원합니다. `wcs2utf8()`는 내부 정적 버퍼를 사용하므로 결과를 보관하려면 다음 호출 전에 복사해주세요. `strsplit()`은 원본 문자열을 수정합니다.

#### 9.19.2. extools.h

```text
bool system1(const char* const command);
template <typename... Args>
bool systemf(const char* const fmt, Args&&... arg);
inline int8 atoi8(const char* const str);
inline uint8 atou8(const char* const str);
inline int16 atoi16(const char* const str);
inline uint16 atou16(const char* const str);
inline int32 atoi32(const char* const str);
inline uint32 atou32(const char* const str);
inline int64 atoi64(const char* const str);
inline uint64 atou64(const char* const str);
inline float32 atof32(const char* const str);
inline float64 atof64(const char* const str);
inline float32 absf32(const float32 value);
inline float64 absf64(const float64 value);
inline const char* tstrchr(const char* const sp, const char ch);
inline size_t tstrchrnul_u64(const char* const sp, const char ch);
inline ssize_t tstrchrnul_i64(const char* const sp, const char ch);

template <size_t Size>
class tstring : public std::array<char, Size> {
public:
    operator const char*() const;
    char* ptr() const;
    char* ptr(size_t i);
    int32 ssize() const;
    char& at(const int32 idx);
    const char& at(const int32 idx) const;
};
template <size_t Size=32UL>
class ttocken : public std::array<char*, Size> {
public:
    ttocken() noexcept;
    size_t strsplit(char* src, const char del);
    size_t getTockenCount() const;
    char* get(const int32 i);
    const char* get(const int32 i) const;
    char& get(const int32 i, const int32 j);
    const char& get(const int32 i, const int32 j) const;
};
```

`systemf()`의 명령 버퍼는 1,024바이트입니다. 숫자 변환 함수는 입력 포인터를 `exassert2()`로 확인하므로 유효한 문자열을 전달해주세요. `tstring`과 `ttocken`은 크기가 고정된 버퍼이며, `const` 객체의 `at()`과 `get()`은 읽기 전용 참조 또는 포인터를 반환합니다.

---
### 9.20. 디버그 (exdebug.h)

```text
extern int32 dprint_charset;
extern std::atomic<int32> dprint_verbose;
extern int32 (*ex_dprint_appinfo)(char* const mbs, const int32 len);
extern int32 (*ex_dprint_handler)(const int32 lvl, const char* mbs);
int32 debug_vprintf(int32 lvl, const wchar* fmt, va_list arg);
int32 debug_vprintf(int32 lvl, const char* fmt, va_list arg);
void debug_print(int32 lvl, const wchar* fmt, ...);
void debug_print(int32 lvl, const char* fmt, ...);
void debug_print(const wchar* fmt, ...);
void debug_print(const char* fmt, ...);
inline void exassert2(bool expr, const char* msg = "internal error");
extern int32 (*ex_error_handler)(const char* mbs);
int32 exerror(const wchar* fmt, ...);
int32 exerror(const char* fmt, ...);
const char* exstrerr();
```

[exdebug.h](../../libex2/excu/exdebug.h)에서 로그 수준과 출력 경로를 정합니다. `dprint_charset`의 기본값은 `CP_UTF8`이고 `dprint_verbose`의 기본값은 999입니다. 두 스레드에서 로그 수준을 읽고 쓸 수 있도록 `dprint_verbose`를 원자 타입으로 변경했습니다. 값을 복사하거나 가변 인자로 전달할 때는 `dprint_verbose.load()`를 사용합니다.

| 항목 | 동작 |
|---|---|
| `dprint()` | `DPRINT`가 정의되면 `debug_print()`로 연결합니다. |
| `dprint0()`, `dprint1()` | 각각 호출을 생략하거나 `debug_print()`를 호출합니다. |
| `exassert()` | 조건을 검사하고 실패하면 진단을 출력합니다. |
| `exassert2()` | 실패하면 Linux에서 트랩, Windows에서 디버그 중단을 요청합니다. |
| `exassertstatic()` | 컴파일 시 조건을 검사합니다. |
| `exerror()`, `exstrerr()` | 오류를 기록하거나 오류 문자열을 조회합니다. |

---
### 9.21. 기타

#### 9.21.1. 윈도우 프로시저 (exwproc.h)

```text
struct ExWindowMap : public std::map<const HWND, const ExWindow*> {
    bool detach(const HWND hwnd);
    bool attach(const HWND hwnd, const ExWindow* window);
    ExWindow* search(const HWND hwnd) const;
};
extern ExWindowMap exWndProcMap;
uint32 ProcWndEvent(ExWindow* window, ExCbInfo* cbinfo);
int64 DefWndProc(ExMsg& em);
#ifdef WIN32
LRESULT CALLBACK DefWndProc(HWND, UINT, WPARAM, LPARAM);
#endif
```

`exWndProcMap`은 등록한 핸들을 `ExWindow`와 연결합니다. `search()`가 반환한 포인터를 비동기 작업에 보관할 때는 수명을 별도로 관리해주세요.

#### 9.21.2. Win32 GDI 래퍼 (exgdiobj.h, WIN32 전용)

`ExGdiObj`, `ExGdiBmp`, `ExGdiBrush`, `ExGdiFont`, `ExGdiPen`, `ExGdiDC`, `ExWndDC`와 `ExMemDC`가 있습니다. 핸들 연결과 분리, 객체 생성과 해제, 비트맵 복사 함수 `ExBmpBlt()`의 오버로드는 [exgdiobj.h](../../libex2/extk/exgdiobj.h)에서 확인하면 됩니다.

---
### 9.22. 툴킷과 빌더 (exux2.h, exbuilder.h)

[libexux의 클래스 계층](../refdoc/ko/api/ClassHierarchy.md#libexux)에서 C++ 버튼의 상속 순서는 `ExWidget` → [ExBasic → ExLabel](../../libex2/exux/exbasic.h) → [ExButton](../refdoc/ko/api/ExButton.md)입니다. XML `<Image>`와 `<Label>`은 모두 [ExLabel](../../libex2/exux/exbasic.cpp#L1949-L1951)을 만듭니다. `<Image>`는 `src`로 지정한 이미지만 `fit`에 맞춰 그리고, 이미지가 없으면 빈 이미지 표식을 그립니다. `<Label>`은 이미지 위에 문구를 그리고, `src`가 비어 있으면 문구만 그립니다. `ExButton`은 `ExLabel`의 이미지와 문구 속성을 상속합니다. XML `<Button>`은 `ExBasic`을 직접 상속하는 `ExXmlButton`을 만듭니다.

| 작업 | 헤더와 진입점 |
|---|---|
| 버튼 생성과 선택 | 직접 보유한 버튼은 [ExButton::init()](../../libex2/exux/exbutton.cpp#L30-L39)으로 초기화합니다. [ExButton::create(parent)](../../libex2/exux/exbutton.cpp#L22-L28)는 새 `ExButton`을 초기화해 반환합니다. 그룹에는 [ExButtonGroup::addButton()](../../libex2/exux/exbuttongroup.h)으로 등록합니다. |
| 버튼 이미지 | [ExRes::loadImage()](../../libex2/exux/excore.h#L112-L118)로 등록한 이미지 ID를 [ExLabel::setSrc()](../../libex2/exux/exbasic.h#L212-L218)에 전달합니다. `setFit()`으로 배치 방식을 바꿀 수 있습니다. 기본값 `ExFitContain`은 가로세로 비율을 유지하며 이미지 전체를 버튼 안에 맞춥니다. |
| XML 위젯 이벤트 | [ExBasic::on()](../../libex2/exux/exbasic.h#L86-L88)에 [ExEvent](../../libex2/exux/excore.h#L59-L65) 값과 핸들러를 전달합니다. XML의 `onClick`은 C++의 `ExEvent::Click`에 대응합니다. |
| 화면 배치 | [ExLayout](../refdoc/ko/api/ExLayout.md)은 빌린 위젯을 배치합니다. 가로·세로·격자·스택 배치가 있습니다. |
| 대화상자와 리스트뷰 | [ExDialog](../refdoc/ko/api/ExDialog.md), [ExListView](../refdoc/ko/api/ExListView.md), [ExListModel](../refdoc/ko/api/ExListModel.md)을 사용합니다. |
| 텍스트 입력과 작업 스레드 출력 | [ExTextField](../../libex2/exux/extextfield.h)는 한 줄이나 여러 줄을 편집합니다. [setText()](../refdoc/ko/api/ExTextField.md#settext)로 본문과 취소 시 복원할 값을 지정합니다. [ExSurface](../refdoc/ko/api/ExSurface.md)는 작업 스레드에서 완성한 프레임을 GUI에 전달합니다. |
| XML 검증과 위젯 생성 | [exdoc.h](../../libex2/exux/exdoc.h)의 `ExModel`이 문서를 검사하고 `ExDoc`이 부모 위젯 아래에 화면을 만듭니다. |
| 프로젝트 표시와 코드 생성 | [ExProject](../../libex2/exux/exproject.h)가 프로젝트를 읽고 [ExProjectView](../../libex2/exux/exprojectview.h)가 화면을 구성합니다. [ExCodegen](../../libex2/exux/excodegen.h)으로 C++ 출력 파일을 생성합니다. |

다음은 [exux2.h](../../libex2/exux/exux2.h)에서 제공하는 이미지와 버튼 API 및 [exhost.h](../../libex2/exux/exhost.h)의 호스트 API입니다.

```text
// ExLabel
static ExLabel* create(ExWidget* parent);
static ExLabel* createImage(ExWidget* parent);
const std::string& getSrc() const noexcept;
void setSrc(const std::string& v);
int32 getFit() const noexcept;
void setFit(int32 v);
const std::string& getText() const noexcept;
void setText(std::string_view v);
void setText(const char* text);

// ExButton
static ExButton* create(ExWidget* parent);
uint32 init(ExWidget* parent, const char* name, const char* text, int32 id = 0);
void setEnabled(bool enable);
bool isEnabled() const noexcept;
template <typename A>
ExLink linkGroup(const ExWeakLife& life, A* receiver,
                 uint32(A::*method)(ExWidget*, ExCbInfo*));

// ExButtonGroup
bool addButton(ExButton* button, int32 id);
void setExclusive(bool enabled);
bool setCheckedId(int32 id, bool checked = true);
int32 checkedId() const noexcept;
bool isChecked(int32 id) const noexcept;

// ExHost
bool open(const std::string& title, int32 w, int32 h, uint32 flags = 0U);
ExWindow* window() const noexcept;
bool resizeHeadless(int32 w, int32 h);
bool renderPng(const std::string& path);
int run();
void quit(int rc = 0);
int finish(int rc);
```

일반 앱은 [addButton()](../refdoc/ko/api/ExButtonGroup.md#addbutton)으로 그룹에 등록합니다. 사용자 정의 그룹은 [linkGroup()](../refdoc/ko/api/ExButton.md#linkgroup)을 사용할 수 있습니다. 한 버튼에 유효한 그룹 연결이 있으면 두 번째 등록은 빈 핸들을 반환합니다.

[exbuilder.h](../../libex2/exux/exbuilder.h)는 `exux2.h`와 호스트, XML, 프로젝트, 코드 생성 헤더를 포함합니다. 아래는 화면 로드와 프로젝트 구성에 사용하는 선언입니다.

```text
// ExModel
static bool parseFile(const std::string& path, ExModel& out);
static bool parseString(const std::string& xml, const std::string& baseDir, ExModel& out);
bool ok() const noexcept;
std::string report() const;

// ExDoc
bool load(const std::string& path, ExWidget* parent);
bool build(const ExModel& model, ExWidget* parent);
bool buildIsolated(const ExModel& model, ExWidget* parent);
void unload();
ExScreen* screen() const noexcept;
ExBasic* find(const std::string& id) const;
template <typename T> T* get(const std::string& id) const;

// ExProject
static bool load(const std::string& file, ExProject& out, std::string& err);

// ExProjectView
bool build(const ExProject& project, ExWidget* parent, std::string& err,
           int32 width = 0, int32 height = 0);
bool openDialog(const std::string& id, std::string& err);
void reset();

// ExCodegen
static bool generate(const ExModel& model, const ExCodegenOptions& opt,
                     std::vector<ExCodegenFile>& files, std::string& err);
```

`buildIsolated()`에는 살아 있는 `ExWindow`에 연결된 부모를 전달해주세요. 생성된 화면 트리가 리소스 범위를 관리합니다. 파일 편집과 미리 보기 방법은 [extkbldr 설명서](../refdoc/ko/app/extkbldr.md)에서 확인하면 됩니다.

---
### 9.23. 사용 예와 최소 앱 골격

#### 9.23.1. libex2만 사용하는 앱

이 예제는 메모리 캔버스에서 세 프레임을 그린 뒤 종료합니다. 별도의 X 서버나 프레임버퍼 장치는 필요하지 않습니다. `ExTimer::initBound()`로 `ExWindow`와 타이머를 연결하고 `render(painted)`로 실제 변경 영역이 있는지 확인합니다. 처리 결과를 터미널에 출력하므로 네이티브 윈도우를 생성하거나 `ExApp::mainWnd`를 지정하지 않습니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <extk2.h>
#include <cstdio>

struct Demo : ExWindow {
    ExTimer tick;
    int frames = 0;

    void draw(ExCanvas* target, const ExWgtRes* self, const ExRegion* damage) {
        ExglCtx& gl = target->gc();
        if (!gl.saveDraw()) return;
        gl.identityMatrix();
        gl.clip(damage);
        gl.fill_rect_rgba(self->calcRect(), ExglCtx::Color(0.1, 0.1, frames * 0.2));
        gl.restoreDraw();
    }

    uint32 onTick(ExTimer*, ExCbInfo*) {
        ++frames;
        damage();
        ExRegion painted;
        render(painted);
        std::printf("frame=%d painted=%d\n", frames, !painted.empty());
        if (frames == 3) {
            ExQuitMainLoop();
            return Ex_Remove;
        }
        return Ex_Continue;
    }
};

int main(int argc, char* argv[]) {
    ExWatch watch("demo");
    ExApp::init(&watch, argc, argv);
    if (!watch.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    watch.enter();
    int result = 1;
    {
        Demo window;
        window.init("demo", 320, 180);
        window.canvas = new ExCanvas;
        if (window.canvas->init(&window)) {
            window.drawFunc = ExDrawFunc(&window, &Demo::draw);
            window.tick.initBound(&watch, &window, &Demo::onTick);
            window.tick.start(10, 10);
            result = ExMainLoop();
        }
        window.destroy();
        ExApp::collect();
    }
    watch.leave();
    watch.fini();
    ExModule::fini();
    return result;
}
```

예상 출력입니다. 디버그 빌드에서는 초기화와 종료 로그도 표시될 수 있습니다.

```text
frame=1 painted=1
frame=2 painted=1
frame=3 painted=1
```

#### 9.23.2. 툴킷으로 X11 윈도우 표시와 PNG 저장

[ExHost](../../libex2/exux/exhost.h)가 윈도우의 표시, 입력과 플랫폼별 출력 처리를 담당합니다. 첫 번째 인자로 글꼴 파일의 경로를 넘기면 `ExRes`가 Exit 버튼에 쓸 글꼴을 준비합니다. 버튼을 누르면 `ExWidget::link()`로 등록한 리스너가 종료를 요청합니다. 두 번째 인자로 `--png`를 지정하면 디스플레이 연결 없이 현재 디렉터리에 Exit 글자가 있는 240×96 크기의 `button.png`를 저장합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */
#include <exux2.h>
#include <exhost.h>
#include <cstdio>
#include <cstring>
#include <string>

struct ExitButton : ExButton {
    ExHost& host;
    explicit ExitButton(ExHost& host) : host(host) {}

    uint32 activate(ExWidget*, ExCbInfo* info) {
        if (info->type == Ex_CbActivate && isEnabled()) host.quit();
        return Ex_Continue;
    }
};

int main(int argc, char* argv[]) {
    const bool snapshot = argc == 3 && std::strcmp(argv[2], "--png") == 0;
    if (argc != 2 && !snapshot) {
        std::fprintf(stderr, "Usage: button FONT_FILE [--png]\n");
        return 1;
    }
    ExHost host(argc, argv);
    if (!host.open("Demo", 240, 96, snapshot ? ExHost::Headless : 0U))
        return host.finish(1);

    ExRes& resources = ExRes::get();
    std::string error;
    if (!resources.loadFont("gothic", argv[1], error)) {
        std::fprintf(stderr, "%s\n", error.c_str());
        return host.finish(1);
    }
    resources.setDefaultFont("gothic");

    ExitButton button(host);
    button.init(host.window(), "exit", "Exit");
    ExRect bounds(20, 20, 200, 56);
    button.layout(bounds);
    const auto link = button.link(&button, &ExitButton::activate, Ex_CbActivate);
    if (!link.linked()) return host.finish(1);
    if (snapshot) return host.finish(host.renderPng("button.png") ? 0 : 1);
    return host.run();
}
```

`ExHost(argc, argv)`로 초기화한 호스트는 `run()`이나 `finish()`에서 프로세스를 종료합니다. 이미 초기화한 GUI 환경에 연결할 때는 기본 생성자와 호출자 측 정리 절차를 사용해주세요.

#### 9.23.3. 빌드와 실행

SDK를 설정하지 않은 Linux x86-64 호스트의 `extk-1.2/`에서 실행해주세요. 아래 명령은 9.23.1절과 9.23.2절의 코드를 각각 `core.cpp`와 `button.cpp`로 추출하고 기본 디버그 구성의 정적 라이브러리와 링크합니다. 두 예제 모두 EXGL로 그립니다. 툴킷 예제에는 ICU 개발 패키지도 필요합니다. 소스와 실행 파일, PNG는 `demo` 임시 디렉터리에 저장합니다.

```sh
make CONF_X11=y libexux
demo=$(mktemp -d)
awk -v dir="$demo" '
    /^#### 9[.]23[.]1[.] / {file = dir "/core.cpp"}
    /^#### 9[.]23[.]2[.] / {file = dir "/button.cpp"}
    /^```cpp$/ && file {code = 1; next}
    /^```$/ && code {close(file); file = ""; code = 0; next}
    code {print > file}
' docs/devnote/01_libex2_API_Reference.md
g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    "$demo/core.cpp" out/dbg/libex2_x11_x64.a -lX11 -lpthread -lm -lz -lpng16 -ljpeg \
    -lfreetype -o "$demo/core"
g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
    "$demo/button.cpp" out/dbg/libexux_x11_x64.a out/dbg/libex2_x11_x64.a \
    -lX11 -lpthread -lm -lz -lpng16 -ljpeg -lfreetype -licui18n -licuuc -licudata -o "$demo/button"
font="$PWD/appdemo/res/font/NanumGothic.ttf"
(cd "$demo" && ./core && ./button "$font" --png && file button.png)
```

X 서버가 연결된 환경에서 같은 셸로 `"$demo/button" "$font"` 명령을 실행하면 버튼을 직접 누를 수 있습니다. fb0 호스트 빌드는 `make CONF_X11=n libexux`로 준비하고 컴파일 명령에서 `-DCONF_X11`과 `-lX11`을 빼고 `_x11_x64.a`를 `_fb0_x64.a`로 바꿔주세요. fb0 구성의 툴킷 예제는 `--png`로 실행해주세요.

| 구성 | 선택 방법과 출력 |
|---|---|
| `libex2`만 빌드 | `make CONF_X11=y libex2`로 9.23.1절의 메모리 캔버스 예제에 필요한 라이브러리를 빌드합니다. |
| 디버그·릴리스 | 기본은 `out/dbg/`입니다. `make release`, `RELEASE_BUILD=y`, `BUILD_VARIANT=release` 또는 `VARIANT=release`를 선택하면 `out/rel/`을 사용합니다. `OUTDIR`을 지정하면 그 경로가 우선합니다. |
| i.MX8 | 별도 셸에서 `. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux`로 SDK를 설정한 뒤 `make CONF_SDK=MX8 CONF_X11=n libexux`를 실행해주세요. 아키텍처 접미사는 `_a64`입니다. |
| 앱 링크 | `LINK_LIBEX2_AR`은 대상 Makefile의 설정이나 명시한 값으로 한 가지 방식을 선택합니다. 정적 링크 앱은 `_a.bin`, 공유 링크 앱은 아키텍처 뒤에 `.bin`을 붙입니다. 라이브러리 파일명에는 앱의 `_a` 접미사를 붙이지 않습니다. |

---
### 9.24. 주의 사항

| 항목 | 확인할 내용 |
|---|---|
| 위젯의 수명 | `destroy()` 후 보관한 포인터의 유효성을 보장할 수 없습니다. `lifetime()`, `link()`, `initBound()`와 수명 토큰을 받는 `ExPostMessage()`를 사용해주세요. |
| 트리 조회 | 부모가 없는 위젯에서 `getBroPrev()`와 `getBroNext()`는 `nullptr`을 반환합니다. 윈도우 핸들은 유효한 객체에서만 조회해주세요. |
| 표시와 입력 | `Ex_Visible`과 `Ex_Damaged` 같은 관리 플래그에는 `setVisible()`과 `damage()`를 사용해주세요. [ExButton](../refdoc/ko/api/ExButton.md#setenabled)에 `Ex_Ghost`가 설정돼도 원시 입력이 전달될 수 있으므로 명령을 처리할 때 `isEnabled()`를 확인해주세요. |
| 콜백 반환값 | `Ex_Remove`와 `Ex_Discard`는 모두 `0x01`입니다. 등록 해제와 트리 순회 생략 등 호출 문맥에 따라 의미가 달라집니다. |
| 시간과 이벤트 | `start()`는 밀리초, `startUs()`와 `startAt()` 및 내부 시각은 마이크로초 단위입니다. Linux의 `ExEvCnt::reset()`은 읽기 동작이므로 신호가 없으면 대기합니다. |
| 변경 영역 | `ExRegion`은 명시적 복사 생성자를 사용합니다. `render(painted)`에는 캔버스의 `update`와 별개인 객체를 전달해주세요. |
| 렌더링 | `render4MT()`는 호출한 스레드에서 `render()`를 그대로 실행합니다. Linux에서 실제 윈도우로 출력하려면 표시 콜백이나 호스트를 준비해주세요. |
| 이미지 | `ExImage::load()`는 PNG, BMP, GIF, JPEG, TIFF를 선택합니다. `ExAAverageColor(a,b)`는 알파까지 포함해 두 픽셀의 성분별 평균을 구합니다. |
| 자료형·메모리 | `exmin()`과 `exmax()`는 좌변값 참조를 받습니다. `exbcopy()`의 첫 번째 인자는 원본입니다. `wcs2utf8()`의 정적 버퍼는 동시에 공유하지 말아주세요. |
| 빌드 | 공개 클래스의 데이터 배치나 함수 원형을 변경하면 라이브러리와 이를 사용하는 앱을 동일한 헤더와 설정으로 다시 빌드해주세요. |
