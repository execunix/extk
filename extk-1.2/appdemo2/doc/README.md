# appdemo2의 libex2 API 사용 패턴

위젯 화면에서 `+` 버튼을 짧게 한 번 누르면 카운터가 40에서 41로 바뀌고 게이지가 조금 길어집니다.
이때 어느 위젯이 입력을 받는지, 숫자와 게이지를 누가 그리는지, 화면의 어느 부분까지 갱신하는지 살펴보겠습니다.

이 문서는 Linux X11·fb0와 Windows에서 동작하는 [appdemo2](../README.md)를 예제로 사용합니다.
각 장에서 화면을 먼저 확인한 다음 표와 도식에 나오는 함수 이름을 따라 소스를 열어 보세요.
빌드와 기본 조작은 [appdemo2 소개와 사용법](00-intro-usage.md)에서 안내합니다.
명령으로 버튼을 눌러 화면을 캡처하려면 [첫 실습](#첫-실습)을 따라 하세요.

## 목차

| 장 | 주제 | 직접 확인할 동작 | 주요 API와 구현 |
| --- | --- | --- | --- |
| 00 | [appdemo2 소개와 사용법](00-intro-usage.md) | 앱을 빌드하고 버튼과 리스트뷰를 조작한 뒤 입력을 녹화하고 재생합니다. | `appdemo2.ini`, `capture`, `--record`, `--replay` |
| 01 | [프로그램 시작과 입력 메시지](01-app-lifecycle-and-input.md) | F4로 리스트뷰 데모를 열고 시계가 계속 움직이는지 확인합니다. | `ExApp`, `ExWatch`, `ioAdd()`, `ExMsg` |
| 02 | [위젯 트리와 레이아웃](02-widget-tree-layout.md) | 메뉴를 펼치고 `enum`에 표시된 위치를 창 좌표로 바꿉니다. | `ExWidget::init()`, `layout()`, `Ex_CbLayout` |
| 03 | [위젯 이벤트와 포커스](03-widget-events-focus.md) | 짧은 클릭과 길게 누르기를 비교하고 버튼 바깥의 터치 영역을 찾습니다. | `addListener()`, `setSelect()`, `setCapture()`, `giveFocus()` |
| 04 | [그리기와 부분 갱신](04-rendering-damage.md) | 시계와 로봇 무대가 갱신될 때 그리는 영역과 전송하는 범위를 비교합니다. | `damage()`, `ExRender`, `ExCairo`, `flush()` |
| 05 | [리소스와 타이머](05-resources-timers.md) | 한국어 설정을 저장하고 로봇을 멈춘 뒤 시계와 커서의 변화를 관찰합니다. | `initRes()`, `saveEnv()`, `ExTimer` |
| 06 | [메시지 필터와 모달 팝업](06-filters-and-modals.md) | 버튼 누름을 가로채고, 사용자 편집기와 사용자 리스트뷰에서 각각 저장한 결과를 비교합니다. | `addFilter()`, `removeFilter()`, `addHandler()`, `ExModalBlock()` |
| 07 | [명령과 입력 자동화](07-command-automation.md) | 위젯 이름으로 설정을 바꾸고 화면을 캡처합니다. Linux에서는 입력을 녹화하고 재생합니다. | `WatchApp`, `HandleWidgetCommand()`, `capturePng()` |
| 08 | [특수 이벤트 처리기](08-custom-event-handler.md) | 휠 한 눈금으로 리스트뷰의 첫 행이 01에서 04로 바뀌어도 선택 항목이 유지되는 이유를 확인합니다. | `on_x11()`, `onWindowsWheel()`, `scrollWheel()`, `on_ev2dev()` |
| 09 | [동작 검증과 성능 분석](09-behavior-and-performance.md) | 창 너비에 따라 클릭 대상이 바뀌는 경계를 찾고 로봇 재생 속도별 전송 횟수와 CPU 사용률을 비교합니다. | `dp cbtrk`, `dp fps`, `onFlush()`, `XPutImage()` |

**리스트뷰**는 항목을 행으로 표시하고 선택과 스크롤을 처리하는 위젯입니다.
F4로 여는 **리스트뷰 데모**와 `user` 명령으로 여는 **사용자 리스트뷰**는 모두 [`WgtList`](../src/view/wgtlist.h#L32)로 구현합니다.

## 입력부터 화면 출력까지

![Linux 장치 입력과 자동화 명령, Windows 창 메시지가 창의 입력 처리 단계를 거쳐 위젯 상태 변경과 화면 출력으로 이어지는 과정](img/00-01-architecture.svg)

입력을 받는 방법은 플랫폼마다 다릅니다. 창에 도착한 뒤에는 **필터가 메시지를 소비했는지**부터 확인하세요.
필터가 `Ex_Break`를 반환하면 해당 메시지의 처리는 그 자리에서 끝납니다.
버튼을 직접 클릭할 때와 이름으로 실행할 때도 리스너에 이르는 경로가 다릅니다.

| 단계 | 소스에서 확인할 동작 |
| --- | --- |
| 마우스로 클릭 | [기본 이벤트 처리기](../../libex2/exwproc.cpp#L161)가 누른 위젯을 기억합니다. 같은 버튼 안에서 [놓으면](../../libex2/exwproc.cpp#L233) 취소 여부를 확인하고 활성화합니다. |
| 이름으로 실행 | [위젯 명령 처리기](../src/widgetcommand.cpp#L148)가 현재 화면에서 `PageWidgets/btn_inc`를 찾고 활성화 리스너를 직접 호출합니다. 누름과 반복 단계는 생략합니다. |
| 두 경로가 만나는 지점 | [버튼에 등록된 리스너](../src/view/wgtpages.cpp#L380)인 [`onActivate()`](../src/view/wgtpages.cpp#L206)가 증가 버튼을 식별하고 `addCounter(+1)`을 호출합니다. |
| 값과 화면 갱신 | [`addCounter()`](../src/view/wgtpages.cpp#L188)가 0~100 범위에서 값을 바꾸고 게이지와 페이지에 `damage()`를 요청합니다. [`flush()`](../../libex2/exwindow.cpp#L350)에서 모아 둔 변경 사항을 화면에 반영합니다. |

## 첫 실습

Linux x86-64의 X11 세션에서 `extk-1.2/appdemo2` 디렉터리로 이동하세요.
[빌드 안내](../README.md#빌드)에 따라 다음 명령으로 실행 파일을 만듭니다.

```sh
make CONF_X11=y -j"$(nproc)"
```

같은 터미널에서 아래 명령을 실행하세요. 매번 별도의 디렉터리를 만들어 기존 설정과 캡처 파일을 보존합니다.
앱은 증가 버튼을 한 번 실행하고, 화면을 PNG로 저장한 뒤 종료합니다.

```sh
(
    run_dir=$(mktemp -d ./demo-run.XXXXXX) || exit 1
    printf '실습 결과 %s/counter-41.png\n' "$run_dir"
    cd "$run_dir" || exit 1
    printf '%s\n' 'widget PageWidgets/btn_inc' 'capture counter-41.png' 'quit' |
        ../../out/appdemo2_x11_x64.bin
)
```

터미널에 `capture: saved counter-41.png`가 표시되면 위에서 출력한 경로의 파일을 열어 보세요.
기본 설정은 야간 스킨과 영어입니다. **Counter: 41 / 100**과 게이지의 길이를 확인하세요.

![증가 버튼을 한 번 실행한 뒤 카운터가 41이고 녹색 게이지가 전체의 41퍼센트를 채운 800×480 화면](img/00-02-counter.png)

직접 눌러 보시려면 원래 터미널에서 `../out/appdemo2_x11_x64.bin`을 실행하세요.
새로 연 창에서 `+`를 길게 누르면 버튼을 놓기 전에도 숫자가 올라갑니다.
[3장](03-widget-events-focus.md)에서는 반복 횟수와 마지막 클릭이 값에 미치는 영향을 계산합니다.

## 실행 환경별 참고 사항

| 환경 | 실습 전에 확인할 사항 | 더 알아보기 |
| --- | --- | --- |
| Linux X11 | 창 크기가 다르면 예제의 클릭 좌표와 갱신 범위도 달라집니다. 좌표 예제는 별도 표기가 없으면 800×480을 기준으로 합니다. | [배치 계산](02-widget-tree-layout.md) · [갱신 로그](04-rendering-damage.md) |
| Linux fb0 | 터치 장치의 좌표 보정과 프레임버퍼 회전을 확인하세요. 캡처에는 회전 전 캔버스가 저장됩니다. | [설치와 실행](../README.md#패키지-설치) · [터치 입력](08-custom-event-handler.md) |
| Windows | Visual Studio에서 실행한 뒤 명명 파이프로 명령을 보낼 수 있습니다. 휠 좌표는 화면 기준에서 창 기준으로 변환합니다. | [Windows 빌드](../README.md#windows-빌드) · [PowerShell 명령](07-command-automation.md#windows) |

[그림 폴더](img/)의 파일 이름은 장 번호와 그림 순서로 시작합니다.
도식은 확대해서 읽을 수 있는 SVG와 같은 이름의 PNG를 함께 제공합니다.
예를 들어 맨 위의 [전체 흐름도](img/00-01-architecture.svg)는 [PNG로도 열어 보실 수 있습니다](img/00-01-architecture.png).
앱에서 캡처한 화면은 PNG로만 제공합니다.

[appdemo2 실행 안내](../README.md#실행) · [다음 · appdemo2 소개와 사용법](00-intro-usage.md)
