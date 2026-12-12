# 그리기와 부분 갱신

위젯은 `ExDrawFunc`에 연결한 그리기 함수로 `ExWindow`의 백버퍼인 `ExCanvas`에 그린다. GUI 루프가 `ExWindow::flush()`를 호출하면, 등록된 `LcdOut::onFlush()`가 캔버스 그리기와 화면 출력을 순서대로 처리한다. [콜백 연결](../src/appdemo2.cpp#L465) · [GUI 루프의 flush 호출](../../libex2/exwatch.cpp#L482) · [ExWindow의 flush와 render](../../libex2/exwindow.cpp#L341)

## 변경 영역을 쌓는 방법

값과 모양이 바뀌면 `damage()`로 위젯의 기존 가시 영역을 `canvas->update`에 합친다. 로봇 타이머의 `stage.damage()`가 대표 예다. `damage(box)`는 지정한 캔버스 좌표 영역을 합친다. 제목 바의 시계와 상태 바의 오른쪽 영역은 1초마다 각각 `ExBox`로 지정해 갱신한다. [damage 오버로드](../../libex2/exwidget.cpp#L506) · [로봇 타이머](../src/view/wgtpages.cpp#L594) · [시계 갱신](../src/view/wndmain.cpp#L205)

배치와 표시 상태가 바뀌면 `layout()`, `setPos()`, `setVisible()`가 노출 영역 갱신을 표시한다. 예를 들어 커서가 움직이면 이전 위치의 배경과 새 위치의 커서를 모두 그릴 수 있도록 이전 위치와 새 위치의 범위가 갱신 영역에 합쳐진다. `ExRender::render()`는 `Ex_Rebuild`가 설정된 경우 컬링을 실행하고, 갱신 영역이 있으면 그리기를 진행한다. 컬링은 부모 영역에 맞춰 위젯의 범위를 제한하고 불투명 위젯에 가려진 부분을 가시 영역에서 뺀다. [위치·표시·배치 변경](../../libex2/exwidget.cpp#L423) · [이전·새 노출 범위](../../libex2/exrender.cpp#L131) · [범위와 가시 영역 계산](../../libex2/exwidget.cpp#L537) · [렌더 분기](../../libex2/exrender.cpp#L249)

```mermaid
flowchart TD
    value["값 변경과 damage"] --> update["캔버스 갱신 영역에 합침"]
    geometry["위치 또는 표시 상태 변경"] --> rebuild["Ex_Rebuild와 Ex_Exposed"]
    rebuild --> cull["이전 영역과 새 영역을 계산하고 컬링"]
    cull --> update
    update --> tree["가시 위젯을 그리기 순서대로 순회"]
    tree --> clip["그릴 부분을 위젯별로 계산"]
    clip --> draw["ExDrawFunc가 비어 있지 않은 영역을 그림"]
```

## 그리기 콜백과 알파 합성

`ExRender`는 `Ex_Exposed` 또는 `Ex_Damaged`가 설정된 위젯에 가시 영역을 전달한다. 그 외의 위젯에서는 가시 영역과 캔버스 갱신 영역의 교집합을 전달한다. 예를 들어 반투명 팝업 아래에서 로봇 무대가 바뀌면, 무대와 겹친 부분의 팝업도 다시 합성된다. [위젯별 그리기 영역](../../libex2/exrender.cpp#L207)

그리기 함수는 전달받은 캔버스와 영역으로 `ExCairo cr(canvas, damage)`를 만든다. 생성자는 Cairo 상태를 저장하고 캔버스 원점을 보정한 뒤, 영역의 사각형들로 클립을 설정한다. 소멸자는 Cairo 상태를 복원한다. 함수에서는 `calcRect()`로 그릴 위치를 구하고 공용 그리기 함수를 호출한다. [ExCairo 생성·소멸](../../libex2/excairo.cpp#L1271) · [버튼의 그리기 함수](../src/view/wgtbutton.cpp#L22)

팝업 패널은 불투명도 95%로 그린다. 바깥의 어두운 배경은 불투명도 55%이며 둥근 패널 내부를 비워 두므로, 패널은 그 자리에 있는 화면과 바로 합성된다. libex2는 `Ex_Opaque`나 `opaqueRgn`으로 완전히 덮인 부분을 아래쪽 위젯의 가시 영역에서 뺀다. 반투명 팝업은 배경도 보여 주므로, 아래 레이어와 겹치는 변경 부분을 가시 영역에 포함해 그린다. [알파 값](../src/res.cpp#L86) · [팝업 합성](../src/view/drawing.cpp#L109) · [불투명 영역 계산](../../libex2/exwidget.cpp#L577)

## 전송하는 사각형과 다시 그린 영역

`LcdOut::onFlush()`는 렌더링 전에 갱신 여부를 기억한다. 렌더링이 끝나면 `ExRegion::setEmpty()`가 사각형 수를 0으로 만들고, 전체 경계인 `extent`는 남는다. 위젯이 그리는 클립은 각 갱신 영역의 사각형들로 구성된다. [ExRegion::setEmpty](../../libex2/exregion.h#L93) · [클립 구성](../../libex2/excairo.cpp#L1284)

Linux 출력은 `extent`를 화면 크기로 잘라 한 사각형을 전송한다. 따라서 서로 떨어진 시계와 상태 표시를 한 프레임에 갱신하면, 화면으로 복사하는 사각형에 두 영역 사이의 픽셀도 포함된다. [Linux 전송 경계 계산](../src/lcdout.cpp#L195)

```mermaid
flowchart TD
    dirty["갱신 여부를 저장하고 render 호출"] --> valid{"갱신 요청과 유효한 전송 경계가 있는가"}
    valid -->|아니오| done["출력 완료"]
    valid -->|예| paint["캔버스에서 출력 사각형을 복사"]
    paint --> x11["X11에서 XImage를 XPutImage로 전송"]
    paint --> fb0["fb0에서 매핑된 프레임버퍼를 갱신"]
```

Windows에서는 `LcdOut::onFlush()`가 libex2의 `ExWindow::onExFlush()`에 출력을 맡긴다. 렌더링 뒤 갱신 영역이 비어 있으므로 이 경로에서는 해당 영역으로 GDI 클립을 설정하지 않고, `SetDIBitsToDevice()`에 전체 캔버스 크기를 넘긴다. [Windows flush](../src/lcdout.cpp#L537) · [GDI 전송](../../libex2/exwindow.cpp#L367) · [GDI 클립 생성 조건](../../libex2/excanvas.cpp#L99)

| 화면 이벤트 | 앱의 처리 |
| --- | --- |
| X11 `ConfigureNotify` | 감지한 창 크기를 `WM_SIZE`로 전달한다. 변경이 있으면 새 캔버스와 출력용 `XImage`를 준비해 교체하고, 위젯을 다시 배치한 뒤 창 전체를 갱신한다. [크기 이벤트](../src/watch.cpp#L303) · [버퍼 교체](../src/lcdout.cpp#L140) |
| X11 `Expose` | `WM_PAINT`로 전달한다. 출력 이미지가 준비돼 있으면 마지막 이미지 전체를 재전송하고, 초기 프레임은 `onFlush()`로 처리한다. [노출 이벤트](../src/watch.cpp#L298) · [마지막 프레임 재전송](../src/lcdout.cpp#L71) |
| fb0 출력 | Cairo 출력 표면이 매핑된 프레임버퍼를 감싼다. `onFlush()`의 사각형 복사가 그 메모리에 직접 반영된다. [fb0 출력 표면](../src/lcdout.cpp#L260) · [사각형 복사](../src/lcdout.cpp#L234) |
| Windows `WM_SIZE` | 새 클라이언트 크기에 맞는 캔버스를 확보한 뒤 창을 다시 배치하고 전체 영역을 갱신 대상으로 등록한다. 최소화 시에는 기존 캔버스를 보존한다. [크기 필터](../src/lcdout.cpp#L490) |
| Windows `WM_PAINT` | libex2의 `ExWindow::onWmPaint()`가 `BeginPaint()`와 `EndPaint()` 사이에 캔버스를 전송한다. 이 경로는 `PAINTSTRUCT::rcPaint`를 GDI 클립으로 사용한다. [다시 그리기](../../libex2/exwindow.cpp#L408) |

`onFlush()`는 fb0에서 `fb0_rotate`가 0이 아니면 그 각도로 갱신 사각형과 픽셀을 회전한다. X11의 갱신 사각형은 창 좌표로 `XPutImage()`에 전달한다.

디버그 빌드에서 명령 `dp fps 0`을 보내면 `onFlush: clip` 로그가 표시된다. Linux에서는 화면으로 전송할 사각형을, Windows에서는 렌더링 중 갱신한 영역의 전체 경계를 표시한다. 로봇이 움직일 때는 무대 영역이 주기적으로 갱신되며, 창 크기를 바꾸면 전체 갱신이 보인다. [Linux 로그](../src/lcdout.cpp#L220) · [Windows 로그](../src/lcdout.cpp#L555) · [부분 갱신 측정 결과](../README.md#반투명-위젯의-부분-갱신과-부하)

[유형별 문서 목록](README.md) · [이전 문서 · 위젯 이벤트와 포커스](03-widget-events-focus.md) · [다음 문서 · 리소스와 타이머](05-resources-timers.md)
