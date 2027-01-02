# [appdemo2-06] 그리기와 부분 갱신

[English](en/appdemo2-06.md)

[전체 목록](README.md) · 게시글 23 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=23) · [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-06.html)

## 개요

시계와 상태 표시가 함께 바뀌면 `dp fps 0` 로그에 두 사각형의 좌표가 표시됩니다.
이 글에서는 캔버스의 갱신 요청이 X11 서버에 전달되는 과정을 따라가며 **전송 면적**을 계산합니다.
태엽 로봇 위에 반투명 팝업을 띄웠을 때 어느 위젯이 다시 그려지는지 소스와 로그로 확인합니다.

**핵심 요약**

- 버튼 콜백이 `damage()`로 갱신을 요청하면 GUI 루프가 메시지와 타이머 콜백을 처리한 뒤 한 프레임을 그립니다.
- `damage()`는 현재 보이는 영역만 갱신 대상으로 추가합니다. `setPos()`로 위젯을 옮기면 이전 위치까지 다시 그립니다.
- 시계와 상태 표시만 바뀌면 X11 서버에 사각형 두 개를 보냅니다. `dp fps 0`의 `clip` 로그에서 두 사각형의 크기를 확인할 수 있습니다.

## 1. 한 프레임이 만들어지는 순서

[05편](appdemo2-05.md)에서 다룬 버튼 콜백이 값이나 모양을 바꾸면
위젯은 `damage()`로 갱신을 요청합니다. GUI 루프는 메시지와 타이머 콜백을 처리한 뒤
`ExWindow::flush()`를 호출합니다. 한 번의 `flush()`에 여러 요청이 모일 수 있습니다.

![값이 바뀌면 damage로 갱신 영역을 모으고, 위치나 크기가 바뀌면 컬링으로 이전·새 영역을 더한 뒤 위젯을 그려 화면에 출력하는 과정](img/appdemo2-06-01-render.svg)

그림에서 두 경로가 만나는 곳은 윈도우의 백버퍼인 `ExCanvas`의 `update`입니다.
`ExRegion` 형태인 이 값은 서로 떨어진 여러 사각형을 보관할 수 있습니다.
`ExRender::render()`는 배치 재계산이 필요하면 먼저 컬링을 실행하고, 그 결과까지
합친 `update`가 비어 있지 않을 때 위젯을 그립니다.

| 단계 | 담당 코드 | 확인할 값 |
| --- | --- | --- |
| 출력 경로 등록 | [`run_window()`](../../../appdemo2/src/appdemo2.cpp) | `window.flushFunc`가 `LcdOut::onFlush`를 가리킵니다. |
| 출력 요청 | [GUI 루프](../../../libex2/extk/exmodal.cpp)와 [`ExWindow::flush()`](../../../libex2/extk/exwindow.cpp) | 콜백에 윈도우와 `&canvas->update`를 전달합니다. |
| 그리기 | [`ExWindow::render(painted)`](../../../libex2/extk/exwindow.cpp)와 [`ExRender::render()`](../../../libex2/extk/exrender.cpp) | `Ex_Rebuild`와 `canvas->update.empty()`를 차례로 검사합니다. |
| 장치 출력 | [LcdOut::onFlush()](../../../appdemo2/src/lcdout.cpp) | X11은 `XImage`, fb0는 매핑한 메모리에 복사합니다. Windows는 갱신할 사각형을 등록합니다. |

최초 화면은 윈도우를 만든 직후 [`window.flush()`](../../../appdemo2/src/appdemo2.cpp)로 한 번 그립니다.
이후의 일반 갱신은 GUI 루프가 처리하므로 버튼이나 타이머 콜백은 상태 변경과 갱신 요청에 집중할 수 있습니다.

## 2. 값이 바뀔 때와 위치가 바뀔 때

### 어떤 API를 호출할까요?

| 변화 | 호출 | 렌더러가 처리할 범위 |
| --- | --- | --- |
| [로봇의 자세가 바뀜](../../../appdemo2/src/view/wgtpages.cpp) | [ExSurface::present()](../../../libex2/exux/exsurface.cpp)와 위치 변경 시 `robot.layout()` | 로봇의 이전 영역과 새 영역을 합친 부분 |
| 작업 스레드의 프레임이 늦거나 무대에 직접 그린 뒤 첫 프레임을 표시함 | `stage.damage()` | 무대의 기존 가시 영역 전체 |
| 시계의 숫자가 바뀜 | `wgtTitle.damage(box)` | 지정한 윈도우 좌표 사각형과 각 위젯의 가시 영역이 겹치는 부분 |
| 커서 표시가 이동함 | `marker.setPos(position)` | 이전 위치에 드러난 배경과 새 위치 |
| 팝업을 열거나 닫음 | `setVisible()` | 새로 보이거나 가려짐이 풀린 영역 |
| 윈도우 크기가 바뀜 | `layout(rect)` | 새 배치에 맞춰 다시 계산한 범위와 이전 범위 |

[`damage()`의 두 구현](../../../libex2/extk/exwidget.cpp)에서 차이를 확인하면 됩니다.

- `damage()`는 위젯에 `Ex_Damaged`를 표시하고 `visualRgn`을 갱신 영역에 합칩니다.
  이미 갱신을 요청했거나 새로 노출된 위젯, 가시 영역이 비어 있는 위젯은 중복 요청을 생략합니다.
- `damage(const ExBox&)`는 `Ex_Damaged`를 설정하지 않고 [지정한 영역을 추가](../../../libex2/extk/exwidget.cpp)합니다.
  따라서 제목 바 전체에 걸친 그리기 함수도 시계 부분에만 픽셀을 쓸 수 있습니다.
  appdemo2의 공용 캔버스에서는 윈도우의 왼쪽 위가 `(0, 0)`입니다.

### 이동 후에 이전 그림이 지워지는 이유

커서 위젯을 오른쪽으로 옮기면 이전 위치에 있던 원의 테두리도 사라져야 합니다.
[`setPos()`와 배치·표시 변경 함수](../../../libex2/extk/exwidget.cpp)는
위젯의 `Ex_Exposed`와 캔버스 소유자의 `Ex_Rebuild`로 재계산을 요청합니다.
컬링은 겹친 위젯 가운데 실제로 그릴 부분을 가려내는 과정입니다.

1. [`Culling4ST::visit()`](../../../libex2/extk/exrender.cpp)가 [`calcExtent()`](../../../libex2/extk/exwidget.cpp)로 새 경계를 계산합니다. 변경된 위젯의 이전 경계와 새 경계에서 앞쪽의 불투명 영역을 뺀 뒤 `exposeAcc`에 더합니다. 조상이 이미 처리한 범위는 다시 더하지 않습니다.
2. `contents()`가 맨 앞의 자식부터 방문하고 [`calcOpaque()`](../../../libex2/extk/exwidget.cpp)가 각 위젯의 가시 영역을 구합니다. 이때 누적한 불투명 영역 `opaqueAcc`가 뒤쪽 위젯의 그리기를 줄입니다.
3. `startCull()`은 `exposeAcc`를 캔버스의 갱신 영역에 합칩니다. `drawRecurs()`가 배경부터 앞쪽으로 그려 이전 위치를 복원하고 새 위치에 커서를 표시합니다.

appdemo2는 윈도우의 캔버스를 함께 사용합니다. 별도 캔버스를 소유한 자식(`Ex_HasOwnGC`)이 있으면 렌더러가 `layer()`에서 두 범위를 구분합니다.
레이어 내부의 가시 영역을 계산할 때는 자식 위젯이 가린 부분까지 고려합니다. 부모로 복사할 `layerCanvas->copyRgn`은 레이어 전체 경계에서 그 앞을 가리는 불투명 영역만 뺍니다. 이렇게 하면 레이어 안의 불투명한 자식도 부모 화면에 함께 복사됩니다.

## 3. 그리기 콜백과 반투명 팝업

### 버튼이 그려질 때 클립이 적용되는 지점

[ExButton::paint()](../../../libex2/exux/exbutton.cpp)는 배경을 그린 뒤 [ExLabel::paintContent()](../../../libex2/exux/exbasic.cpp)를 호출합니다.
버튼은 [ExLabel](../../../libex2/exux/exbasic.h)에서 `src`와 `fit`을 상속합니다. `src`에 이미지 리소스 ID를 지정하면 `fit`에 따라 이미지를 배치하고 그 위에 문구를 그립니다.
`appdemo2`의 [`WgtButton::init()`](../../../appdemo2/src/view/wgtbutton.cpp)은 `drawFunc`를 `ExDrawFunc(this, &WgtButton::onDraw)`로
교체합니다. [앱의 그리기 함수](../../../appdemo2/src/view/wgtbutton.cpp)는 이미지 배치 단계를 건너뜁니다. `getText()`로 받은 문자열을 `.c_str()`로 읽고, 문구와 배치 캐시를 `drawButton()`에 전달합니다.

기본 위젯의 [`ExBasic::onDraw()`](../../../libex2/exux/exbasic.cpp)는 EXGL로 그립니다. `appdemo2`의 버튼은 기본값인 `CONF_CAIRO=y`에서는 Cairo로, `n`에서는 EXGL로 같은 캔버스에 그립니다. 두 경로 모두 Draw 콜백 안에서 위젯 상태를 읽고 `damage` 영역에만 그립니다. 상태 변경과 `damage()` 호출은 그리기 전에 마칩니다.

```cpp
void WgtButton::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    try {
        drawButton(gl, wgtres, getText().c_str(), 15., caption.get());
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}
```

EXGL 구성에서는 `ExglCtx`를 직접 사용합니다. [appgl.h](../../../appcommon/appgl.h)는 Cairo 구성에서만 포함합니다.
Cairo 구성에서 [`prepare<AppGl>()`](../../../appcommon/appgl.cpp)은 캔버스 픽셀을 공유하는 컨텍스트를 준비합니다.
`saveDraw()`로 상태와 경로를 저장한 뒤 `cairo_identity_matrix(gl)` 또는 `gl.identityMatrix()`로 변환을 초기화합니다. 이어서 `gl.clip(damage)`로 원점과 영역을 지정합니다.
[`drawButton()`](../../../appdemo2/src/view/drawing.cpp)은 `calcRect()`로 버튼 위치를 구해 배경과 레이블을 그립니다.
`restoreDraw()`는 이전 상태와 경로를 복원하고 픽셀을 동기화합니다.

| [`drawWidget()`](../../../libex2/extk/exrender.cpp)의 조건 | 콜백에 전달하는 `damage` |
| --- | --- |
| 일반 위젯 그리기 | `visualRgn`과 `canvas->update`의 교집합 |
| 별도 캔버스를 부모로 복사 | `layerCanvas->copyRgn`과 부모 `canvas->update`의 교집합 |
| 그리기 함수가 없거나 그릴 영역이 비어 있음 | 콜백을 건너뜁니다. |

### 팝업 아래 로봇이 움직일 때

![앞 위젯이 불투명 영역을 선언하면 뒤쪽 그리기에서 겹친 곳을 제외하고, 반투명 패널이면 아래 무대를 그린 뒤 겹치는 곳을 다시 합성하는 차이](img/appdemo2-06-02-compositing.svg)

libex2는 [`Ex_Opaque` 또는 `opaqueRgn`](../../../libex2/extk/exwidget.cpp)으로 등록한 불투명 범위를
뒤쪽 위젯의 가시 영역에서 제외합니다. 그리기 함수에서 선택한 색상의 알파 값은
Cairo와 EXGL이 픽셀을 합성할 때 사용합니다. 따라서 패널의 색상만 완전 불투명으로 바꿔도
libex2의 가림 계산에는 그 정보가 자동으로 전달되지 않습니다.

[setPaneOpaque()](../../../appdemo2/src/view/drawing.cpp)는 채우기 색상이 완전히 불투명할 때만 `setOpaqueRegion()`으로 안전하게 가려지는 부분을 등록합니다.
제목 바와 상태 바, 메뉴와 세 페이지, 위젯 페이지의 카드 두 개와 로봇 무대에 적용합니다. 모서리가 둥근 패널에서는 모서리를 제외합니다.
패널이 너무 작거나 반투명하면 빈 영역을 지정해 이전 배치에서 등록한 불투명 영역을 지웁니다.

appdemo2의 [팝업 색상](../../../appdemo2/src/res.cpp)은 패널 불투명도 95%, 바깥의 검은 막 55%입니다.
[`drawModalPane()`](../../../appdemo2/src/view/drawing.cpp)은 짝홀 채우기 규칙으로 막의 중앙에 둥근 구멍을 내고,
그 자리에 패널을 그립니다. 패널 내부에는 로봇 화면의 색이 약 5% 남습니다.
무대가 바뀌면 배경부터 무대를 그린 뒤, 팝업도 무대와 겹친 부분을 다시 합성해야 합니다.

팝업을 처음 띄우거나 닫을 때는 윈도우를 덮는 막 전체가 바뀝니다.
제목을 끌 때도 [윈도우 크기의 오버레이](../../../appdemo2/src/view/wndmain.cpp)를
[다시 배치](../../../appdemo2/src/view/popupdrag.cpp)하므로 전체 윈도우가 갱신될 수 있습니다.

## 4. 시계를 한 번 갱신할 때의 면적 계산

메인 스레드에서 1초마다 보낸 시각을 GUI 스레드의 [`WndMain::onClock()`](../../../appdemo2/src/view/wndmain.cpp)이 시계와 상태 표시에 함께 반영합니다.

```cpp
(void)wgtTitle.damage(ExBox(area.w - 200, 0, area.w, title_h));
(void)wgtStatus.damage(ExBox(area.w - 280, area.h - status_h, area.w, area.h));
```

`ExBox`의 네 인자는 왼쪽, 위쪽, 오른쪽, 아래쪽 경계입니다.
[제목 바는 44px, 상태 바는 30px](../../../appdemo2/src/view/wndmain.cpp)이므로
윈도우가 1142×622일 때 다음과 같이 계산할 수 있습니다.

![1142×622 윈도우에서 시계와 상태 표시의 갱신 영역 합계는 2.42%입니다. X11은 두 사각형을 각각 전송합니다.](img/appdemo2-06-03-damage.svg)

위쪽 시계는 `(942, 0)`에서 시작하고 아래쪽 통계는 `(862, 592)`에서 시작합니다.
X11은 두 사각형을 따로 보내므로 그 사이의 픽셀을 전송하지 않습니다.

| 구분 | 계산 | 픽셀 수 | 윈도우 전체에서 차지하는 비율 |
| --- | ---: | ---: | ---: |
| 전체 윈도우 | 1142 × 622 | 710,324 | 100% |
| 시계 | 200 × 44 | 8,800 | 1.24% |
| 상태 표시 | 280 × 30 | 8,400 | 1.18% |
| X11 전송 합계 | 8,800 + 8,400 | 17,200 | 2.42% |

같은 프레임에 다른 변화가 없을 때의 면적입니다. 여러 위젯이 겹치는 픽셀은 합성 과정에서 여러 번 그릴 수 있으므로 갱신 면적만으로 CPU 사용률을 추정하기는 어렵습니다.

[`window->render(painted)`](../../../appdemo2/src/lcdout.cpp)를 호출하면 [렌더러](../../../libex2/extk/exrender.cpp)가 컬링을 마친 시점의 갱신 영역을 `painted`에 복사합니다.
그리기를 마치면 렌더러가 캔버스의 갱신 영역을 비웁니다. 렌더링에 실패하면 `painted`도 비우고 화면 전송을 건너뜁니다.
출력 코드는 `painted`를 화면 경계로 자릅니다. Linux의 Cairo 구성에서는 각 사각형을 경로에 추가한 뒤 `cairo_clip()`과 `cairo_paint()`를 한 번씩 호출합니다. EXGL 구성에서는 사각형마다 `ExglPresenter::present()`를 호출합니다.
X11에서는 사각형마다 `XPutImage()`를 호출한 다음 `XFlush()`로 모아서 보냅니다.
이때 Xlib가 미리 읽은 입력은 소켓에 남아 있지 않아 `epoll`이 알려 주지 못합니다.
그래서 전송 직후 [`drainBufferedX11Events()`](../../../appdemo2/src/watch.cpp)로 Xlib에 남은 이벤트를 처리합니다.

## 5. X11과 fb0 출력 경로 비교

![X11의 사각형 전송, fb0의 회전 복사, Windows의 WM_PAINT 처리와 PNG 캡처가 공유 캔버스에서 갈라지는 흐름](img/appdemo2-06-04-output.svg)

세 환경 모두 윈도우의 캔버스에 위젯을 그립니다. 아래 표에서 각 환경이 캔버스를 화면에 옮기는 API와
`dp fps 0`의 `clip` 로그가 나타내는 범위를 비교하면 됩니다.

| 환경 | 일반 `flush()`의 동작 | `clip` 로그 해석 |
| --- | --- | --- |
| Linux X11 | [`XImage`의 픽셀 버퍼](../../../appdemo2/src/lcdout.cpp)에 복사하고 [`XPutImage()`](../../../appdemo2/src/lcdout.cpp)로 전송합니다. | 서버에 전송하는 사각형입니다. |
| Windows | [InvalidateRect()](../../../appdemo2/src/lcdout.cpp)로 각 사각형을 등록합니다. `WM_PAINT`에서 `BeginPaint()`의 클립에 맞춰 `SetDIBitsToDevice()`로 전송합니다. | `InvalidateRect()`에 넘기는 갱신 요청 범위입니다. 실제 전송 범위는 `WM_PAINT`에서 결정됩니다. |
| Linux fb0 | [장치의 행 바이트 수를 적용한 버퍼](../../../appdemo2/src/lcdout.cpp)에 [직접 복사합니다](../../../appdemo2/src/lcdout.cpp). | 회전 변환을 적용하기 전의 복사 범위입니다. |

> **fb0 회전 시 주의**
>
> [출력 초기화](../../../appdemo2/src/watch.cpp)에서 읽은 물리 해상도가 800×480이면 90도와 270도에서 논리 캔버스 크기는 480×800입니다.
> [ExScreenTransform](../../../libex2/extk/exscreen.cpp)의 변환 행렬을 클립과 픽셀에 함께 적용하므로 네 모서리까지 갱신할 수 있습니다.
> 터치 좌표에는 역변환을 적용합니다. PNG 캡처에는 회전 전의 논리 캔버스가 저장됩니다.

### 윈도우가 가려졌다가 드러나거나 크기가 바뀌면

X11에서 윈도우 일부가 다시 드러나면 [노출 통지 처리기](appdemo2-10.md#6-윈도우-크기-변경과-화면-노출-처리하기)가 `WM_PAINT`를 보냅니다.
이때 [LcdOut::onPaint()](../../../appdemo2/src/lcdout.cpp)는 **현재 크기의 프레임이 준비됐는지**를 `frame_ready`로 확인합니다.

| 상황 | 화면에 전송하는 내용 |
| --- | --- |
| X11, `frame_ready == true` | [blit_x11()](../../../appdemo2/src/lcdout.cpp)이 마지막 `XImage` 전체를 한 사각형으로 다시 보냅니다. 위젯을 다시 그리는 과정은 생략합니다. |
| X11, 첫 화면 또는 [버퍼 교체](appdemo2-04.md#실행-환경별-크기-변경) 직후 | `frame_ready`가 거짓이면 `onFlush()`로 새 프레임을 그려 전송합니다. |
| Windows [`WM_PAINT`](../../../appdemo2/src/lcdout.cpp) | `BeginPaint()`가 채운 `PAINTSTRUCT::rcPaint`와 캔버스가 겹치는 부분을 전송합니다. 여러 갱신 요청이 하나로 합쳐질 수 있어 `clip` 로그 한 줄이 전송 한 번에 대응한다고 볼 수 없습니다. |

X11의 `clip` 로그는 `onFlush()`에서 출력합니다.
이미 준비된 프레임을 `onPaint()`에서 바로 재전송하면 새 `clip` 로그가 없어도 화면이 복원됩니다.

## 6. 실습 · 로그에서 갱신 범위 찾기

### 1단계. X11 디버그 빌드 실행

[빌드 환경](../../../appdemo2/README.md#빌드)을 확인하고 X11 화면에 연결된 Linux x86-64 터미널에서
`extk-1.2/appdemo2/`로 이동해 실행해주세요.

```sh
make CONF_X11=y -j"$(nproc)"
../out/dbg/appdemo2_x11_x64_a.bin
```

### 2단계. 시계와 무대의 로그 비교

[앱을 시작한 터미널](../../../appdemo2/src/watch.cpp)에 `dp`를 입력해 원래 `dp_fps` 값을 기록해주세요.
이어서 `dp fps 0`을 입력합니다. [Linux 로그](../../../appdemo2/src/lcdout.cpp)의 표기는 `왼쪽,위쪽-너비x높이`입니다.
윈도우 크기를 유지하고 포인터를 윈도우 밖에 둔 상태에서
다음 명령을 한 줄씩 입력해 각 단계의 출력을 2초 정도 관찰해주세요.

| 명령 | 확인할 동작 | 800×480 윈도우의 예상 로그 예시 |
| --- | --- | --- |
| `page 0` | 전환이 끝난 뒤 1초마다 시계와 상태 표시를 갱신합니다. | `onFlush: clip 600,0-200x44`와 `onFlush: clip 520,450-280x30`이 한 쌍으로 나타납니다. |
| `page 1` | 로봇이 약 50 ms마다 움직입니다. | 기본 속도에서 `onFlush: clip 398,143-223x214` 다음에 `onFlush: clip 417,143-223x214`처럼 위치가 달라집니다. |
| `settings` | 팝업이 열린 직후에는 윈도우 전체가 바뀌고, 이후에는 아래 무대가 계속 움직입니다. | `onFlush: clip 0,0-800x480` 이후 로봇 위치에 맞춰 갱신합니다. |
| `key esc` | 열린 설정 팝업을 닫고 무대로 돌아갑니다. | 윈도우 전체를 갱신한 뒤 로봇 주변의 갱신이 이어집니다. |

[애니메이션](appdemo2-07.md)의 첫 화면은 무대에 바로 그립니다. 이후 작업 스레드가 준비한
첫 프레임을 표시할 때는 이전 그림을 지우기 위해 무대 전체(`186,140-586x224`)를 갱신합니다.
다음 프레임부터 로봇의 이동 거리에 따라 갱신 범위가 달라집니다. 위 표는 Xvfb에서 실행한 예입니다.

### 3단계. 윈도우 크기와 여러 갱신 요청의 영향 확인

윈도우 크기를 바꿔보면 됩니다. 전체 갱신 직후부터 무대의 크기도 달라집니다.
시계와 무대가 동시에 바뀌거나 커서가 움직이면 한 프레임에 `clip` 로그가 여러 줄씩 찍히기도 합니다. 따라서 `clip` 로그의 줄 수와 프레임 수가 항상 같지는 않습니다.
`enum` 명령의 위젯 위치는 부모 기준이므로 [04편의 좌표 계산](appdemo2-04.md)을 따라
`PageAnim` 위치와 `stage` 위치를 더해 [무대의 윈도우 좌표](../../../appdemo2/src/view/wgtpages.cpp)를 확인하면 됩니다.

마지막으로 원래 값이 9였다면 `dp fps 9`를 입력하고 `quit`으로 종료해주세요.
앱은 [로그 수준을 INI 파일에 저장합니다](../../../appdemo2/src/env.cpp). 로그가 보이지 않으면 디버그 빌드인지,
명령을 입력한 터미널이 앱의 표준 입력에 연결됐는지 확인해주세요.
파일이나 파이프로 명령을 보내는 방법은 [09편](appdemo2-09.md)에서 다룹니다.

## 마치며

X11 예제에서는 시계의 숫자가 바뀔 때 시계와 상태 표시 영역만 다시 그려 보냅니다. 덕분에 매번 화면 전체를 전송할 필요가 없습니다.
화면 갱신이 느릴 때는 `dp fps` 로그의 사각형을 비교하면 어느 영역에서 전송량이 늘었는지 확인할 수 있습니다.
다음 글에서는 화면이 참조하는 리소스와 타이머를 살펴봅니다.
읽어 주셔서 감사합니다.

[이전 · 위젯 이벤트와 포커스](appdemo2-05.md) · [목차](appdemo2-02.md#목차) · [다음 · 리소스와 타이머](appdemo2-07.md)
