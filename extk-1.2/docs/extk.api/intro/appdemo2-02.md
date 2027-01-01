# [appdemo2-02] libex2 API 사용 패턴

[English](en/appdemo2-02.md)

[전체 목록](README.md) · 게시글 19 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=19) · [블로그 원문](https://www.execunix.net/2026/12/extk-12-api-reference.html)

## 개요

앱을 새로 실행해 위젯 화면에서 `+` 버튼을 짧게 한 번 누르면 카운터가 40에서 41로 바뀌고 게이지가 조금 길어집니다.
버튼이 입력을 받은 뒤 숫자와 게이지를 다시 그리기까지 어떤 함수가 실행되고 화면의 어느 부분이 바뀌는지 살펴봅니다.

이 연재에서는 Linux의 X11·fb0 환경과 Windows에서 실행할 수 있는 [appdemo2](../../../appdemo2/README.md)를 예제로 사용합니다. 기본 위젯과 메시지 처리는 libex2가, 리스트뷰와 모달 대화상자 등은 libexux가 담당합니다.
각 편에서 먼저 화면의 동작을 확인한 뒤 표와 도식에 나오는 함수 이름을 소스에서 찾아보면 됩니다.
빌드와 기본 조작은 [appdemo2 소개와 사용법](appdemo2-01.md)에서 안내합니다.
명령으로 버튼을 눌러 화면을 캡처하려면 [첫 실습](#첫-실습)을 따라 해주세요.

**핵심 요약**

- `+` 버튼의 리스너가 `addCounter()`로 값을 바꾸고 `damage()`로 갱신을 요청하면, `flush()`가 모아 둔 변경 사항을 화면에 반영합니다.
- 마우스 클릭과 이름 명령은 서로 다른 경로를 거쳐 같은 활성화 리스너에서 만납니다.
- 위젯 이름으로 버튼을 실행하면 누름과 반복 단계를 건너뜁니다. 길게 누르는 동작을 시험할 때는 포인터 입력이 필요합니다.

## 목차

| 편 | 주제 | 직접 확인할 동작 | 주요 API와 구현 |
| --- | --- | --- | --- |
| 01 | [소개와 사용법](appdemo2-01.md) | 카운터를 0으로 만들고 초기화 버튼을 확인합니다. 리스트뷰에서 02번을 선택한 키 입력을 녹화해 재생합니다. | `appdemo2.ini`, `capture`, `--record`, `--replay` |
| 02 | [libex2 API 사용 패턴](#입력부터-화면-출력까지) | 증가 버튼을 실행하고 카운터가 41로 바뀐 화면을 저장합니다. | `onActivate()`, `addCounter()`, `damage()`, `flush()` |
| 03 | [프로그램 시작과 입력 메시지](appdemo2-03.md) | F4로 리스트뷰 데모를 열고 시계가 계속 움직이는지 확인합니다. | `ExApp`, `ExWatch`, `ioAdd()`, `ExMsg` |
| 04 | [위젯 트리와 레이아웃](appdemo2-04.md) | 메뉴를 펼치고 `enum`에 표시된 위치를 윈도우 좌표로 바꿉니다. | `ExWidget::init()`, `layout()`, `Ex_CbLayout` |
| 05 | [위젯 이벤트와 포커스](appdemo2-05.md) | 짧은 클릭과 길게 누르기를 비교하고 버튼 바깥의 터치 영역을 찾습니다. | `tryAddListenerCopy()`, `setSelect()`, `setCapture()`, `giveFocus()` |
| 06 | [그리기와 부분 갱신](appdemo2-06.md) | 시계와 로봇 무대가 갱신될 때 그리는 영역과 전송하는 범위를 비교합니다. | `damage()`, `ExRender`, `AppGl`, `flush()` |
| 07 | [리소스와 타이머](appdemo2-07.md) | 두 앱에서 따로 저장한 스킨과 언어를 확인하고 로봇을 멈춘 뒤 시계와 커서를 관찰합니다. | `initRes()`, `saveEnv()`, `ExTimer`, `ExSurface` |
| 08 | [메시지 필터와 모달 팝업](appdemo2-08.md) | 필터로 버튼 누름을 가로채고 사용자 편집본을 저장할 때 생긴 충돌을 해결합니다. | `tryAddFilterCopy()`, `unbind()`, `addHandler()`, `ExDialog::exec()` |
| 09 | [명령과 입력 자동화](appdemo2-09.md) | 녹화와 재생 모두 36번을 선택해도 카운터가 0과 40으로 달라지는 이유를 확인합니다. | `WatchApp`, `WatchGui`, `WndMain::handleWidgetCommand()`, `capturePng()` |
| 10 | [특수 이벤트 처리기](appdemo2-10.md) | 휠 한 눈금으로 리스트뷰의 첫 행이 01에서 04로 바뀌어도 선택 항목이 유지되는 이유를 확인합니다. | `on_x11()`, `ExDialog::onWheel()`, `ExListView::scrollBy()`, `on_ev2dev()` |
| 11 | [동작 검증과 성능 분석](appdemo2-11.md) | 클릭 대상이 바뀌는 경계, 다시 실행한 뒤의 사용자 역할, 장면별 전송 면적을 확인합니다. | `dp cbtrk`, `dp fps`, `onFlush()`, `XPutImage()` |

**리스트뷰**는 항목을 행으로 표시하고 선택과 스크롤을 처리하는 위젯입니다.
F4로 여는 **리스트뷰 데모**와 `user` 명령으로 여는 **사용자 리스트뷰**는 모두 [`WgtList`](../../../appdemo2/src/view/wgtlist.h)로 구현합니다.

## 입력부터 화면 출력까지

![X11과 Windows의 키보드·마우스, evdev 터치, 자동화 명령에서 시작한 입력이 위젯 상태 변경과 화면 출력으로 이어지는 과정](img/appdemo2-02-01-architecture.svg)

입력을 받는 방법은 플랫폼마다 다릅니다. 메시지가 윈도우에 도착하면 먼저 **필터가 그 메시지를 소비했는지** 확인해주세요.
필터가 `Ex_Break`를 반환하면 메시지 처리는 그 자리에서 끝납니다.
버튼을 직접 클릭할 때와 이름으로 실행할 때도 리스너에 이르는 경로가 다릅니다.

| 단계 | 소스에서 확인할 동작 |
| --- | --- |
| 마우스로 클릭 | [기본 이벤트 처리기](../../../libex2/extk/exwproc.cpp)가 누른 위젯을 기억합니다. 같은 버튼 안에서 [놓으면](../../../libex2/extk/exwproc.cpp) 취소 여부를 확인하고 활성화합니다. |
| 이름으로 실행 | [위젯 명령 처리기](../../../appdemo2/src/widgetcommand.cpp)는 `PageWidgets/btn_inc` 경로를 보관하고 `WM_APP_WIDGET_COMMAND`에 경로 식별자를 담아 보냅니다. 메시지를 처리할 때 현재 화면에서 버튼을 찾아 누름과 반복 단계를 건너뛰고 활성화 리스너를 직접 호출합니다. |
| 두 경로가 만나는 지점 | [버튼에 등록된 리스너](../../../appdemo2/src/view/wgtpages.cpp)인 [`onActivate()`](../../../appdemo2/src/view/wgtpages.cpp)가 증가 버튼을 식별하고 `addCounter(+1)`을 호출합니다. |
| 값과 화면 갱신 | [`addCounter()`](../../../appdemo2/src/view/wgtpages.cpp)가 0~100 범위에서 값을 바꾸고 게이지와 페이지에 `damage()`를 요청합니다. [`flush()`](../../../libex2/extk/exwindow.cpp)에서 모아 둔 변경 사항을 화면에 반영합니다. |

## 첫 실습

Linux x86-64의 X11 세션에서 `extk-1.2/appdemo2/` 디렉터리로 이동해주세요.
[빌드 안내](../../../appdemo2/README.md#빌드)에 따라 다음 명령으로 실행 파일을 만듭니다.

```sh
make CONF_X11=y -j"$(nproc)"
```

같은 터미널에서 아래 명령을 실행해주세요. 매번 별도의 디렉터리를 만들어 기존 설정과 캡처 파일을 보존합니다.
앱은 증가 버튼을 한 번 실행하고, 화면을 PNG로 저장한 뒤 종료합니다.

```sh
(
    run_dir=$(mktemp -d ./demo-run.XXXXXX) || exit 1
    printf '실습 결과 %s/counter-41.png\n' "$run_dir"
    cd "$run_dir" || exit 1
    printf '%s\n' 'widget PageWidgets/btn_inc' 'capture counter-41.png' 'quit' |
        ../../out/dbg/appdemo2_x11_x64_a.bin
)
```

터미널에 `capture: saved counter-41.png`가 표시되면 위에서 출력한 경로의 파일을 열어보면 됩니다.
기본 설정은 야간 스킨과 영어입니다. **Counter: 41 / 100**과 게이지의 길이를 확인해주세요.

![증가 버튼을 한 번 실행한 뒤 카운터가 41이고 녹색 게이지가 전체의 41퍼센트를 채운 800×480 화면](img/appdemo2-02-02-counter.png)

버튼을 직접 조작하려면 원래 터미널에서 `../out/dbg/appdemo2_x11_x64_a.bin`을 실행해주세요.
새로 연 윈도우에서 `+`를 길게 누르면 버튼을 놓기 전에도 숫자가 올라갑니다.
[05편](appdemo2-05.md)에서는 반복 횟수와 마지막 클릭이 값에 미치는 영향을 계산합니다.

## 실행 환경별 참고 사항

| 환경 | 실습 전에 확인할 사항 | 더 알아보기 |
| --- | --- | --- |
| Linux X11 | 윈도우 크기가 다르면 예제의 클릭 좌표와 갱신 범위도 달라집니다. 좌표 예제는 별도 표기가 없으면 800×480을 기준으로 합니다. | [배치 계산](appdemo2-04.md) · [갱신 로그](appdemo2-06.md) |
| Windows | 배포판은 Visual Studio 2022·2026과 MSYS2 MINGW64를 지원합니다. 명령은 명명된 파이프 또는 리디렉션한 표준 입력으로 전달합니다. | [Windows 빌드와 글자 배치 설정](appdemo2-01.md#windows에서-시작하기) · [명령과 입력 자동화](appdemo2-09.md) |
| Linux fb0 | 터치 장치의 좌표 보정과 프레임버퍼 회전을 확인해주세요. 캡처에는 회전 전 캔버스가 저장됩니다. | [설치와 실행](../../../appdemo2/README.md#빌드) · [터치 입력](appdemo2-10.md) |

[그림 폴더](img/)에서 이름이 `appdemo2-02-01`로 시작하는 파일은 02편의 첫 번째 그림입니다. 01편의 초기화 화면과 이 글의 카운터 증가 화면은 앱을 각각 새로 실행해 캡처했습니다.
저장소에서는 [전체 흐름도](img/appdemo2-02-01-architecture.svg) 같은 도식을 SVG로 제공하므로 확대해도 글자와 선이 선명합니다.
게시판에서 **원본 보기**를 누르면 SVG와 같은 크기인 너비 920픽셀의 PNG가 열립니다. 앱 화면은 캡처한 PNG를 그대로 사용합니다.

## 마치며

카운터가 바뀌지 않으면 먼저 활성화 리스너가 호출됐는지 확인하면 됩니다. 값이 바뀌었는데도 화면이 그대로라면 `damage()`가 갱신을 요청했는지, 이어서 `flush()`가 결과를 출력했는지 살펴보면 됩니다.
각 단계의 동작과 관련 API는 목차 표에서 확인하면 됩니다.
다음 글에서는 프로그램이 시작되어 입력 메시지를 처리하기까지의 과정을 살펴봅니다.
읽어 주셔서 감사합니다.

[appdemo2 실행 안내](../../../appdemo2/README.md#실행) · [이전 · 소개와 사용법](appdemo2-01.md) · [목차](#목차) · [다음 · 프로그램 시작과 입력 메시지](appdemo2-03.md)
