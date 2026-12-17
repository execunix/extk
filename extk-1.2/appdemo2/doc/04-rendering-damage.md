# 그리기와 부분 갱신

시계와 상태 표시 두 곳만 바뀌었는데 `dp fps 0` 로그에는 왜 창 높이 전체가 찍힐까요?
appdemo2가 캔버스에 **다시 그리는 영역**과 X11 서버에 **전송하는 사각형**을
따로 계산하기 때문입니다. 이 장에서는 두 영역을 직접 계산하고, 태엽 로봇 위에
반투명 팝업을 띄웠을 때 어느 위젯이 다시 그려지는지 소스와 로그로 확인합니다.

## 1. 한 프레임이 만들어지는 순서

[3장](03-widget-events-focus.md)에서 다룬 버튼 콜백이 값이나 모양을 바꾸면
위젯은 `damage()`로 갱신을 요청합니다. GUI 루프는 메시지와 타이머 콜백을 처리한 뒤
`ExWindow::flush()`를 호출합니다. 한 번의 `flush()`에 여러 요청이 모일 수 있습니다.

![값이 바뀌면 damage로 갱신 영역을 모으고, 위치나 크기가 바뀌면 컬링으로 이전·새 영역을 더한 뒤 위젯을 그려 화면에 출력하는 과정](img/04-01-render.svg)

그림에서 두 경로가 만나는 곳은 창의 백버퍼인 `ExCanvas`의 `update`입니다.
`ExRegion` 형태인 이 값은 서로 떨어진 여러 사각형을 보관할 수 있습니다.
`ExRender::render()`는 배치 재계산이 필요하면 먼저 컬링을 수행하고, 그 결과까지
합친 `update`가 비어 있지 않을 때 위젯을 그립니다.

| 단계 | 담당 코드 | 확인할 값 |
| --- | --- | --- |
| 출력 경로 등록 | [`run_window()`](../src/appdemo2.cpp#L465) | `window.flushFunc`가 `LcdOut::onFlush`를 가리킵니다. |
| 출력 요청 | [GUI 루프](../../libex2/exwatch.cpp#L482)와 [`ExWindow::flush()`](../../libex2/exwindow.cpp#L350) | 콜백에 창과 `&canvas->update`를 전달합니다. |
| 그리기 | [`ExWindow::render()`](../../libex2/exwindow.cpp#L341)와 [`ExRender::render()`](../../libex2/exrender.cpp#L249) | `Ex_Rebuild`와 `canvas->update.empty()`를 차례로 검사합니다. |
| 장치 출력 | [Linux](../src/lcdout.cpp#L195)와 [Windows](../src/lcdout.cpp#L537)의 `onFlush()` | X11은 `XImage`, fb0는 매핑한 메모리, Windows는 GDI를 사용합니다. |

최초 화면은 창을 만든 직후 [`window.flush()`](../src/appdemo2.cpp#L496)로 한 번 그립니다.
이후의 일반 갱신은 GUI 루프가 처리하므로 버튼이나 타이머 콜백은 상태 변경과 갱신 요청에 집중할 수 있습니다.

## 2. 값이 바뀔 때와 위치가 바뀔 때

### 어떤 API를 호출할까요?

| 변화 | 호출 | 렌더러가 처리할 범위 |
| --- | --- | --- |
| [로봇의 자세가 바뀜](../src/view/wgtpages.cpp#L594) | `stage.damage()` | 무대의 기존 가시 영역 전체 |
| 시계의 숫자가 바뀜 | `wgtTitle.damage(box)` | 지정한 창 좌표 사각형과 각 위젯의 가시 영역이 겹치는 부분 |
| 커서 표시가 이동함 | `marker.setPos(position)` | 이전 위치에 드러난 배경과 새 위치 |
| 팝업을 열거나 닫음 | `setVisible()` | 새로 보이거나 가려짐이 풀린 영역 |
| 창 크기가 바뀜 | `layout(rect)` | 새 배치에 맞춰 다시 계산한 범위와 이전 범위 |

[`damage()`의 두 구현](../../libex2/exwidget.cpp#L506)에서 차이를 확인해 보세요.

- `damage()`는 위젯에 `Ex_Damaged`를 표시하고 `visualRgn`을 갱신 영역에 합칩니다.
  이미 갱신을 요청했거나 새로 노출된 위젯, 가시 영역이 비어 있는 위젯은 중복 요청을 생략합니다.
- `damage(const ExBox&)`는 `Ex_Damaged`를 설정하지 않고 [지정한 영역을 추가](../../libex2/exwidget.cpp#L393)합니다.
  따라서 제목 바 전체에 걸친 그리기 함수도 시계 부분에만 픽셀을 쓸 수 있습니다.
  appdemo2의 공용 캔버스에서는 창의 왼쪽 위가 `(0, 0)`입니다.

### 이동 후에 이전 그림이 지워지는 이유

커서 위젯을 오른쪽으로 옮기면 이전 위치에 있던 원의 테두리도 사라져야 합니다.
[`setPos()`와 배치·표시 변경 함수](../../libex2/exwidget.cpp#L423)는
위젯의 `Ex_Exposed`와 캔버스 소유자의 `Ex_Rebuild`를 통해 재계산을 요청합니다.
컬링은 겹친 위젯 가운데 실제로 그릴 부분을 가려내는 과정입니다.

1. [`stackExpose()`](../../libex2/exrender.cpp#L131)가 이전 `extent`를 모읍니다.
   계속 보이는 위젯은 [`calcExtent()`](../../libex2/exwidget.cpp#L537)로 부모의 범위 안에서 새 경계를 구해 더합니다.
2. [`stackOpaque()`](../../libex2/exrender.cpp#L182)가 앞쪽 위젯부터 뒤쪽으로 순회하면서
   완전히 가려진 부분을 각 위젯의 가시 영역에서 뺍니다.
3. [`drawRecurs()`](../../libex2/exrender.cpp#L225)가 배경부터 앞쪽으로 그립니다.
   이전 위치에는 배경이 복원되고 새 위치에는 커서가 배경 위에 그려집니다.

## 3. 그리기 콜백과 반투명 팝업

### 버튼이 그려질 때 클립이 적용되는 지점

[`WgtButton::init()`](../src/view/wgtbutton.cpp#L82)은 `drawFunc`에 `ExDrawFunc(this, &WgtButton::onDraw)`를
등록합니다. [버튼 그리기 함수](../src/view/wgtbutton.cpp#L22)는 다음 두 줄로 작업을 나눕니다.

```cpp
void WgtButton::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    drawButton(cr, wgtres, &text[0], 15.);
}
```

[`ExCairo` 생성자](../../libex2/excairo.cpp#L1271)는 Cairo 상태를 저장하고 캔버스 원점을 보정합니다.
그다음 [`set_region()`](../../libex2/excairo.cpp#L1284)이 전달받은 사각형들로 경로를 만들고
`cairo_clip()`이 그릴 수 있는 영역을 제한합니다. [`drawButton()`](../src/view/drawing.cpp#L137)은
`calcRect()`로 버튼의 전체 위치를 구해 배경과 라벨을 그립니다. 함수가 끝나면
`ExCairo` 소멸자가 상태를 복원하므로 다음 위젯에 버튼의 클립이 남지 않습니다.

| [`drawWidget()`](../../libex2/exrender.cpp#L207)의 조건 | 콜백에 전달하는 `damage` |
| --- | --- |
| `Ex_Exposed` 또는 `Ex_Damaged` 설정 | 해당 위젯의 `visualRgn` 전체 |
| 두 플래그 모두 없음 | `visualRgn`과 `canvas->update`의 교집합 |
| 그리기 함수가 없거나 그릴 영역이 비어 있음 | 콜백을 건너뜁니다. |

### 팝업 아래 로봇이 움직일 때

![앞 위젯이 불투명 영역을 선언하면 뒤쪽 그리기에서 겹친 곳을 제외하고, 반투명 패널이면 아래 무대를 그린 뒤 겹치는 곳을 다시 합성하는 차이](img/04-02-compositing.svg)

libex2는 [`Ex_Opaque` 또는 `opaqueRgn`](../../libex2/exwidget.cpp#L577)으로 등록한 불투명 범위를
뒤쪽 위젯의 가시 영역에서 제외합니다. 그리기 함수에서 선택한 색상의 알파 값은
Cairo가 픽셀을 합성할 때 사용합니다. 따라서 패널의 색상만 완전 불투명으로 바꿔도
libex2의 가림 계산에는 그 정보가 자동으로 전달되지 않습니다.

appdemo2의 [팝업 색상](../src/res.cpp#L86)은 패널 불투명도 95%, 바깥의 검은 막 55%입니다.
[`drawModalPane()`](../src/view/drawing.cpp#L109)은 짝홀 채우기 규칙으로 막의 중앙에 둥근 구멍을 내고,
그 자리에 패널을 그립니다. 패널 내부에는 로봇 화면의 색이 약 5% 남습니다.
무대가 바뀌면 배경부터 무대를 그린 뒤, 팝업도 무대와 겹친 부분을 다시 합성해야 합니다.

팝업을 처음 띄우거나 닫을 때는 창을 덮는 막 전체가 바뀝니다.
제목을 끌 때도 [창 크기의 오버레이](../src/view/wndmain.cpp#L163)를
[다시 배치](../src/view/popupdrag.cpp#L89)하므로 전체 창이 갱신될 수 있습니다.

## 4. 시계를 한 번 갱신할 때의 면적 계산

[`WndMain::onClock()`](../src/view/wndmain.cpp#L205)은 시계와 상태 표시를 1초마다 함께 갱신합니다.

```cpp
(void)wgtTitle.damage(ExBox(area.w - 200, 0, area.w, title_h));
(void)wgtStatus.damage(ExBox(area.w - 280, area.h - status_h, area.w, area.h));
```

`ExBox`의 네 인자는 왼쪽, 위쪽, 오른쪽, 아래쪽 경계입니다.
[제목 바는 44px, 상태 바는 30px](../src/view/wndmain.cpp#L32)이므로
창이 1142×622일 때 다음과 같이 계산할 수 있습니다.

![1142×622 창에서 시계와 상태 표시의 갱신 영역 합계는 2.42%이고 두 곳을 감싼 X11 전송 사각형은 24.52%인 비교 그림](img/04-03-damage.svg)

위쪽 시계는 `(942, 0)`에서 시작하고 아래쪽 통계는 `(862, 592)`에서 시작합니다.
두 사각형을 모두 포함하는 가장 작은 사각형은 `(862, 0)`에서 시작해 창 맨 아래까지 이어집니다.

| 구분 | 계산 | 픽셀 수 | 창 전체에서 차지하는 비율 |
| --- | ---: | ---: | ---: |
| 전체 창 | 1142 × 622 | 710,324 | 100% |
| 그리기 갱신 영역 | 200 × 44 + 280 × 30 | 17,200 | 2.42% |
| X11 전송 경계 | 280 × 622 | 174,160 | 24.52% |

표의 기준은 [커서 표시 기능을 추가하기 전 Xvfb 측정](../README.md#x11-갱신-면적-측정)입니다.
같은 프레임에 다른 변화가 없을 때의 면적입니다. 여러 위젯이 겹친 픽셀은 합성 과정에서
여러 번 그릴 수 있으므로 갱신 면적만으로 CPU 사용률을 추정하기는 어렵습니다.

[그리기를 마치면](../../libex2/exrender.cpp#L200) `ExRegion::setEmpty()`가
[사각형 수만 0으로 바꿉니다](../../libex2/exregion.h#L93). 전체 경계 `extent`는 남습니다.
그래서 Linux의 [`LcdOut::onFlush()`](../src/lcdout.cpp#L195)는 렌더링 전에 갱신 요청을 확인하고,
렌더링 뒤 남은 `extent`를 화면 크기로 잘라 출력에 사용합니다.
빈 영역의 `extent`에 이전 값이 남을 수 있으므로 갱신 여부를 판정할 때는 이 순서가 중요합니다.

## 5. X11·fb0·Windows 출력 경로 비교

![창 캔버스에서 X11은 XImage와 XPutImage를 거치고, fb0는 매핑된 메모리에 복사하며, Windows는 GDI에 전체 캔버스 크기를 전달하는 흐름](img/04-04-output.svg)

세 환경 모두 창의 캔버스에 위젯을 그립니다. 아래 표에서 각 환경이 캔버스를 화면에 옮기는 API와
`dp fps 0`의 `clip` 로그가 나타내는 범위를 비교해 보세요.

| 환경 | 일반 `flush()`의 동작 | `clip` 로그 해석 |
| --- | --- | --- |
| Linux X11 | [`XImage`와 메모리를 공유하는 Cairo 표면](../src/lcdout.cpp#L89)에 복사하고 [`XPutImage()`](../src/lcdout.cpp#L54)로 전송합니다. | 서버에 전송하는 사각형입니다. |
| Linux fb0 | [장치의 행 바이트 수를 적용한 표면](../src/lcdout.cpp#L260)에 [직접 복사합니다](../src/lcdout.cpp#L235). | 회전 변환을 적용하기 전의 복사 범위입니다. |
| Windows GDI | [`ExWindow::onExFlush()`](../../libex2/exwindow.cpp#L367)가 `SetDIBitsToDevice()`에 전체 캔버스 크기를 전달합니다. | 렌더링 뒤 남은 갱신 영역의 경계입니다. |

Windows에서는 `render()` 뒤에 [`ExRegionToGdi()`](../../libex2/excanvas.cpp#L99)가 빈 영역을 받아
갱신 영역에 따른 GDI 클립을 설정하지 않습니다. 또 [`LcdOut::onFlush()`](../src/lcdout.cpp#L546)가
`onExFlush()`를 먼저 호출한 다음 `is_dirty`로 로그와 프레임 통계 기록 여부를 결정합니다.
따라서 로그의 줄 수와 GDI 호출 횟수가 다를 수 있습니다.

> **fb0 회전 시 주의**
>
> [초기화 코드](../src/watch.cpp#L760)는 90°와 270°에서도 캔버스의 폭과 높이를 유지합니다.
> [화면 중심을 기준으로 회전](../src/lcdout.cpp#L215)하므로 800×480 화면에서는 전체를 갱신해도
> 중앙 480×480만 화면과 겹칩니다. 이때 양쪽 160px씩은 갱신되지 않습니다.
> [PNG 캡처](../src/lcdout.cpp#L388)는 회전 전의 캔버스를 저장합니다.

### 창이 가려졌다가 드러나거나 크기가 바뀌면

| 이벤트 | 앱에서 확인할 동작 |
| --- | --- |
| X11 [`ConfigureNotify`](../src/watch.cpp#L303) | `WM_SIZE`로 전달합니다. 크기가 바뀌면 [캔버스와 `XImage`를 교체](../src/lcdout.cpp#L140)하고 창을 다시 배치한 뒤 전체 갱신을 요청합니다. |
| X11 [`Expose`](../src/watch.cpp#L298) | `WM_PAINT`로 전달합니다. [`onPaint()`](../src/lcdout.cpp#L71)가 마지막 이미지 전체를 재전송합니다. 첫 프레임을 준비하기 전에는 `onFlush()`를 호출합니다. |
| Windows [`WM_SIZE`](../src/lcdout.cpp#L490) | 새 클라이언트 크기로 캔버스를 준비한 뒤 교체합니다. 최소화할 때는 기존 캔버스를 유지합니다. |
| Windows [`WM_PAINT`](../../libex2/exwindow.cpp#L408) | `BeginPaint()`와 `EndPaint()` 사이에 `PAINTSTRUCT::rcPaint`로 GDI 클립을 설정하고 캔버스를 전송합니다. |

## 6. 실습 · 로그에서 갱신 범위 찾기

### 1단계. X11 디버그 빌드 실행

[빌드 환경](../README.md#빌드)을 확인하고 X11 화면에 연결된 Linux x86-64 터미널에서
`extk-1.2/appdemo2`로 이동해 실행하세요.

```sh
make CONF_X11=y -j"$(nproc)"
../out/appdemo2_x11_x64.bin
```

### 2단계. 시계와 무대의 로그 비교

[앱을 시작한 터미널](../src/watch.cpp#L778)에 `dp`를 입력해 원래 `dp_fps` 값을 기록하세요.
이어서 `dp fps 0`을 입력합니다. [Linux 로그](../src/lcdout.cpp#L220)의 표기는 `왼쪽,위쪽-너비x높이`입니다.
창 크기를 유지하고 포인터를 창 밖에 둔 상태에서
다음 명령을 한 줄씩 입력해 각 단계의 출력을 2초 정도 관찰하세요.

| 명령 | 확인할 동작 | 800×480 창의 예상 로그 예시 |
| --- | --- | --- |
| `page 0` | 전환이 끝난 뒤 1초마다 시계와 상태 표시를 갱신합니다. | `onFlush: clip 520,0-280x480` |
| `page 1` | 로봇 무대가 약 50ms마다 바뀝니다. | `onFlush: clip 186,140-586x224` |
| `settings` | 팝업이 열린 직후에는 창 전체가 바뀌고, 이후에는 아래 무대가 계속 움직입니다. | `onFlush: clip 0,0-800x480` 이후 무대 범위가 반복됩니다. |
| `key esc` | 열린 설정 팝업을 닫고 무대로 돌아갑니다. | 창 전체를 갱신한 뒤 무대 범위가 반복됩니다. |

### 3단계. 창 크기와 여러 갱신 요청의 영향 확인

창 크기를 바꿔 보세요. 전체 갱신 직후부터 무대의 크기도 달라집니다.
시계와 무대가 같은 프레임에 바뀌거나 커서가 움직인 경우에는 두 영역을 포함하는 더 큰 사각형이 찍힙니다.
`enum` 명령의 위젯 위치는 부모 기준이므로 [2장의 좌표 계산](02-widget-tree-layout.md)을 따라
`PageAnim` 위치와 `stage` 위치를 더해 [무대의 창 좌표](../src/view/wgtpages.cpp#L562)를 확인해 보세요.

마지막으로 원래 값이 9였다면 `dp fps 9`를 입력하고 `quit`으로 종료하세요.
로그 수준은 [INI 저장 대상](../src/env.cpp#L35)입니다. 로그가 보이지 않으면 디버그 빌드인지,
명령을 입력한 터미널이 앱의 표준 입력에 연결됐는지 확인하세요.
파일이나 파이프로 명령을 보내는 방법은 [7장](07-command-automation.md)에서 다룹니다.

[이전 · 위젯 이벤트와 포커스](03-widget-events-focus.md) · [목차](README.md) · [다음 · 리소스와 타이머](05-resources-timers.md)
