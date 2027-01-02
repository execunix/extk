# appdemo 05 · 타이머와 화면 갱신

[appdemo](appdemo.md) · [앱 색인](README.md) · [English](../../en/app/appdemo-05.md)

## 개요

왼쪽 맨 아래 `Draw Trace`를 누르면 다시 그린 위젯 영역에 색 테두리가 나타납니다. 이 영역을 모두 감싸는 사각형과 실제로 화면에 전송하는 범위를 비교합니다.

**핵심 요약**

- `Draw Trace`로 표시한 테두리는 다시 그린 영역입니다. X11에서 `painted`의 경계 사각형을 전송하면 테두리 사이의 픽셀도 포함될 수 있습니다.
- 글자 위치와 불투명도는 경과 시간에 따라 달라집니다. 화면 갱신이 늦어져도 메인 스레드가 현재 단계의 값을 계산해 GUI 스레드에 전달합니다.
- 360×240 백버퍼 위젯(`ExWindow`)에 그린 결과를 메인 윈도우의 뷰어가 불투명도 75%로 합성합니다.

## 화면의 세 가지 움직임 비교하기

Linux X11에서 `extk-1.2/`의 [실행 절차](appdemo-01.md)를 따라 윈도우를 열고 테두리 표시를 켜주세요.

1. 포인터를 멈추고 가운데 글자와 반투명 뷰어를 관찰해주세요. 글자가 잠시 멈춰 있어도 뷰어의 버튼은 계속 움직입니다.
2. 뷰어 안을 누른 채 오른쪽으로 끌어주세요. 기존 위치에 가려졌던 배경이 다시 나타나고 새 위치에서 움직임이 이어집니다.
3. 왼쪽 위의 `Animate` 버튼을 눌러 패널을 움직여주세요. `Home`으로 같은 버튼에 포커스를 맞추고 `Space`를 누르면 움직이는 버튼을 따라가지 않고도 멈출 수 있습니다.

[WndMain](../../../../appdemo/src/view/wndmain.h)은 애니메이션 타이머와 최신 값을 보관합니다. [WatchApp](../../../../appdemo/src/watch.h) 인스턴스인 `gWatchApp`을 각 타이머의 `init()`에 전달하므로 메인 스레드에서 값을 계산합니다. GUI 스레드는 위젯을 움직이고 그립니다. 아래 표는 [startFrames()와 setPanelMotion()](../../../../appdemo/src/view/wndmain.cpp)의 설정입니다. 실제 화면 갱신 횟수는 시스템 부하에 따라 달라집니다.

| 객체 | 최초 대기 / 반복 간격 | 콜백이 바꾸는 상태 |
| --- | --- | --- |
| `toyTimer` | 1 ms / 50 ms | 글자 위치와 간격, 불투명도, 표시할 문자열 |
| `backBufUpdater` | 1 ms / 25 ms | 별도 캔버스의 버튼 위치와 배경 오프셋 |
| `panelTimer` | 100 ms / 25 ms | 왼쪽 패널의 x, y 좌표를 한 번에 각각 2픽셀, 1픽셀씩 변경 |

## 글자가 멈추는 구간 찾기

`gWndMain->start(gWatchApp)`에서 윈도우를 표시하고 마지막에 `startFrames(app)`로 글자와 백버퍼 타이머를 시작합니다. [WndMain::updateFrame()](../../../../appdemo/src/view/wndmain.cpp)은 경과 시간을 [sampleToy()](../../../../appdemo/src/view/wndmain.h)에 전달하고 최신 `ToyFrame`을 보관합니다. Linux에서는 `gWatchGui.post()`로, Windows에서는 `PostMessageW()`로 세션 번호를 보냅니다. 대기 중인 알림은 한 건만 유지하고 게시에 실패하면 1 ms 뒤에 재시도합니다.

GUI 스레드의 `presentFrame()`은 글자 상태가 바뀔 때만 `toy.damage()`를 호출합니다. 시작할 때는 0단계이고 1 ms 뒤에 1단계가 됩니다. 이후 50 ms마다 한 단계씩 진행합니다. 1~40단계에서는 불투명도를 0.2에서 1로 높이면서 글자별 상하 변위를 줄입니다. 41~60단계에서는 40단계의 모습을 유지합니다. GUI 스레드가 40단계를 건너뛰어도 이 구간에 처음 받은 값만으로 멈춘 모습을 그릴 수 있습니다.

61~100단계에서 `n = 단계 - 60`이면 불투명도는 `1 - n/40`, 가로 배율은 `1 + n/20`입니다. `onDrawToy()`는 이 배율로 글자 사이를 벌립니다. 기본 EXGL에서는 `exglAdvance16()`이 반환한 글자별 이동 거리에 배율을 곱하고, Cairo에서는 각 글리프의 x 좌표에 곱합니다. 100단계 다음에는 0단계로 돌아가 다른 문자열을 표시합니다.

## 백버퍼가 뷰어로 전달되는 과정

```text
updateFrame() → postFrame() → presentFrame() → wgtBackBtn.setArea()
  → wndBackBuf.damage() → wndBackBuf.flush()
  → onFlushBackBuf() → wndBackBuf.render()
  → wgtBackViewer.damage() → onDrawBackBuf()
```

`wndBackBuf`는 별도의 `ExWindow`와 360×240 크기의 `ExCanvas`를 사용합니다. 메인 스레드는 버튼 위치와 배경 오프셋을 계산합니다. GUI 스레드가 버튼을 옮기고 백버퍼에 그리는 데 성공하면 메인 윈도우의 뷰어가 EXGL의 `gl.paintWithAlpha(.75)` 또는 Cairo의 `cairo_paint_with_alpha(gl, .75)`로 결과를 불투명도 75%로 합성합니다. 그리기에 실패한 백버퍼는 합성하지 않습니다. `onBackViewMove()`는 포인터를 캡처하고 직전 좌표와 현재 좌표의 차이만큼 뷰어를 옮깁니다.

## 테두리와 실제 전송 영역 대조하기

[`onDrawTrap()`](../../../../appdemo/src/view/wndmain.cpp)은 `damage->boxes`의 각 사각형에서 캔버스 원점을 뺀 뒤 알파가 255인 색으로 테두리를 그립니다. [ExRender::render()](../../../../libex2/extk/exrender.cpp)는 필요할 때 가림 영역을 다시 계산하고 `canvas->update`를 비우기 전에 최종 갱신 영역을 `painted`에 복사합니다.

[LcdOut::onFlush()](../../../../appdemo/src/lcdout.cpp)는 `painted`가 비어 있으면 복사를 건너뜁니다. 기본 EXGL에서는 [ExglPresenter::present()](../../../../libex2/exgl/exglpresent.cpp)가 `painted.extent`를 캔버스와 출력 범위에 맞게 자르고 회전을 반영합니다. X11에서는 반환된 사각형이 비어 있지 않으면 `XPutImage()`로 전송합니다. Cairo 빌드에서는 회전이 없고 경계 사각형이 이미지 안에 있으면 그 사각형만 전송합니다. 그 밖에는 이미지 전체를 전송합니다. `Draw Trace`를 다시 누르면 추적 함수를 해제하고 윈도우에 `damage()`를 요청해 테두리를 지웁니다.

## 마치며

서로 떨어진 두 영역을 다시 그리면 X11로 전송하는 사각형에 두 영역 사이의 빈 공간도 포함될 수 있습니다. 화면 갱신 범위는 색 테두리와 `painted.extent`를 비교하면 알 수 있습니다.

다음 글에서는 콘솔 명령과 종료 절차를 살펴봅니다. 읽어 주셔서 감사합니다.

[이전 · 04](appdemo-04.md) · [앱 목차](appdemo.md) · [다음 · 06](appdemo-06.md)
