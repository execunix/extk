# appdemo

[App 색인](README.md) · [API 색인](../api/README.md) · [사용 예제](#examples) · [구현 따라가기](#구현-따라가기) · [English](../../en/app/appdemo.md)

`libex2`의 위젯 입력, 포커스 이동, 모달 대화상자와 화면 갱신을 확인하는 데모를 실행합니다.

## 구현 따라가기

| 코드 해설 | 주요 함수 |
| --- | --- |
| [01 · 실행 준비와 첫 화면](appdemo-01.md) | `app_main_proc()` · `WndMain::start()` |
| [02 · 위젯 트리와 패널 배치](appdemo-02.md) | `initBtn()` · `WndMain::onLayout()` |
| [03 · 버튼 입력과 포커스 이동](appdemo-03.md) | `onActBtns()` · `moveFocus()` |
| [04 · 팝업 메뉴와 모달 대화상자](appdemo-04.md) | `showPopup()` · `ExModalBlock()` |
| [05 · 타이머와 화면 갱신](appdemo-05.md) | `onTimerToy()` · `onDrawToy()` |
| [06 · 콘솔 명령과 종료 절차](appdemo-06.md) | `WatchApp::on_cmdline()` · `setHalt()` |

## Synopsis

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

Linux x86-64에서 `extk-1.2`를 기준으로 실행합니다. 앱 전용 명령줄 옵션이나 파일 인자는 없습니다.

## Description

기본 크기 800 × 480픽셀의 윈도우에 메뉴와 버튼 패널을 표시합니다. 오른쪽 패널은 처음에 숨겨져 있습니다.
[메인 윈도우](../../../../appdemo/src/view/wndmain.cpp)는 [타이머](../api/ExTimer.md#start)로 움직이는 글자와, 별도 캔버스에 그린 화면을 갱신합니다.
버튼으로 패널을 옮기거나 다시 그린 영역의 경계를 표시해 [화면 갱신](../api/ExWindow.md#render) 범위를 확인할 수 있습니다.

![appdemo 하단의 btns0-1을 눌러 양쪽에 버튼 패널을 표시한 화면](img/appdemo-panels.png)

하단에서 두 번째 버튼 `btns0-1`을 누른 화면입니다. 오른쪽 패널 `pan2`에는 `btns2-0`부터 `btns2-5`까지 여섯 버튼이 있습니다. 같은 버튼을 다시 누르면 패널 전체가 숨겨집니다.

작업 디렉터리를 기준으로 설정과 리소스를 찾으므로 `appdemo/`에서 실행합니다.
[리소스 로더](../../../../appdemo/src/res.cpp)는 `../../res`, `../res`, `res` 순으로 검사해 처음 찾은 경로를 사용합니다.
글자나 이미지가 보이지 않으면 터미널의 `res.path`와 파일 로드 오류를 확인해주세요.
[작업 경로 버퍼](../../../../appdemo/src/env.h)가 64바이트이므로 작업 디렉터리의 절대 경로가 63바이트를 넘으면 경로를 읽지 못합니다.

X11 윈도우 크기는 640×360부터 1280×720까지 조절할 수 있습니다. 윈도우가 숨겨지면 이미지 전송을 멈추고 다시 표시될 때 갱신합니다.
[GUI Watch](../../../../appdemo/src/watch.cpp)가 [onXeventSample()](../api/Global.md#onxeventsample)으로 키 입력과 확정 문자, 버튼과 휠을 구분합니다.
누른 채 포커스를 잃으면 그 버튼의 동작을 취소합니다. [설계서](../../../../appdemo/SDD.md)에 입력과 표시 순서를 정리했습니다.

## Controls

| 입력 | 동작 |
| --- | --- |
| 방향키, `Tab`, `Shift+Tab` | 메인 윈도우에서 버튼과 패널 사이의 포커스를 이동합니다. |
| `Home`, `Backspace` | 왼쪽 패널의 첫 버튼으로 포커스를 옮깁니다. |
| `Space`, `Enter` | 포커스가 있는 위젯을 활성화합니다. |
| 하단 `btns0-0` | 위젯 트리를 앞뒤 양방향으로 순회하고 결과를 터미널에 출력합니다. |
| 하단 `btns0-1` | 오른쪽 패널을 표시하거나 숨깁니다. |
| 하단 `btns0-2`, `btns0-3` | 오른쪽 패널을 왼쪽 또는 오른쪽으로 10픽셀씩 이동합니다. 길게 누르면 반복합니다. |
| 왼쪽 `btns1-0` | 왼쪽 패널의 자동 이동을 시작하거나 중지합니다. |
| 왼쪽 `btns1-1` | [Setup](../../../../appdemo/src/view/wgtsetup.cpp) 대화상자를 엽니다. 제목을 끌어 이동하고 `close`로 닫아주세요. 마우스로 열면 `Esc`로도 닫힙니다. [키보드로 연 경우](appdemo-04.md) `Esc`로 앱까지 종료될 수 있습니다. |
| 왼쪽 `btns1-5` | 다시 그리는 사각형의 테두리를 색으로 표시하거나 표시를 끕니다. |
| [File → Exit](../../../../appdemo/src/view/wgtmenu.cpp), 하단 `btns0-4`, 메인 윈도우의 `Esc` | 앱을 종료합니다. |

실행 중 터미널의 표준 입력이나 `/tmp/appdemo.fifo`로 한 줄씩 명령을 전달할 수 있습니다.
`enum`은 위젯 목록과 개수를, `dp`는 디버그 출력 수준을 출력합니다. `halt`로 종료를 요청합니다.
빈 줄을 입력하면 직전 명령을 반복합니다.

## Environment

| 항목 | 설명 |
| --- | --- |
| `DISPLAY` | [X11 초기화](../../../../libex2/exapp.cpp)에 사용할 X 서버를 지정합니다. 설정하지 않으면 `:0.0`에 접속을 시도합니다. 기본 화면은 24비트 또는 32비트 `TrueColor`여야 합니다. |
| `CONF_X11` | [빌드](../../../../appdemo/Makefile)할 때 `make`에 `CONF_X11=y`를 전달하면 X11을 사용합니다. 기본값은 fb0입니다. |

## Files

| 경로 | 용도 |
| --- | --- |
| `./ex2demo.ini` | [환경 설정](../../../../appdemo/src/env.cpp)에서 윈도우 크기, 로캘, 화면 회전과 터치 방향 등을 읽습니다. 파일이 없으면 기본값을 사용하고 정상 종료 시 작업 디렉터리에 설정을 다시 씁니다. |
| [`appdemo/res/font/`](../../../../appdemo/res/font/), [`appdemo/res/img/`](../../../../appdemo/res/img/) | 나눔 글꼴과 배경 이미지 `S01090.bmp`, `S01051.PNG`를 읽습니다. |
| `/tmp/appdemo.fifo` | [입력 처리기](../../../../appdemo/src/watch.cpp)는 경로가 비어 있으면 사용자 전용 FIFO를 만들고 종료할 때 삭제합니다. 기존 파일이나 FIFO가 있으면 그대로 두고 표준 입력만 사용합니다. |
| `/dev/watchdog` | X11과 fb0 모두에서 [워치독](../../../../appdemo/src/wdmgr.cpp) 장치 열기를 시도합니다. 열기에 실패해도 실행을 계속합니다. 열리면 제한 시간을 설정하고 종료 시 비활성화를 요청합니다. |
| `/dev/fb0`, `/dev/input/event2` | fb0 빌드에서 각각 화면 출력과 터치 입력에 사용합니다. [출력 코드](../../../../appdemo/src/lcdout.cpp)는 32비트 ARGB 형식과 드라이버의 행 간격을 사용합니다. 화면 매핑에 실패하거나 터치 좌표 범위를 읽을 수 없으면 시작을 중단합니다. |

## Exit status

[진입점](../../../../appdemo/src/appdemo.cpp)은 [ExMainLoop()](../api/Global.md#exmainloop)의 결과를 반환합니다.
정상 종료하면 `0`을 반환합니다. GUI Watch, X11 연결, 출력 표면 또는 메인 윈도우 초기화에 실패하거나 실행 중 예외를 잡으면 `EXIT_FAILURE`를 반환합니다.
리소스 로드나 설정 저장 실패는 종료 코드에 반영하지 않습니다.

## Examples

각 예제는 `extk-1.2`에서 실행해주세요.

### X11에서 패널 이동 확인하기

[상위 Makefile](../../../../Makefile)의 `appdemo` 대상이 같은 구성의 `libex2`를 먼저 빌드합니다.

```sh
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

`btns0-1`로 오른쪽 패널을 표시합니다. `btns1-5`를 누른 뒤 `btns0-2`를 길게 눌러 패널이 이동할 때 갱신되는 영역을 확인해주세요. `Esc`로 종료합니다.

### 오른쪽 패널의 표시 상태 확인하기

X11 데모를 실행하고 윈도우가 열릴 때까지 기다려주세요. 이 인스턴스가 `/tmp/appdemo.fifo`를 사용 중일 때 다른 터미널에서 다음 명령을 실행합니다. `btns0-1`을 누른 뒤 같은 명령을 한 번 더 실행합니다.

```sh
test -p /tmp/appdemo.fifo && printf 'enum\n' > /tmp/appdemo.fifo
```

앱을 실행한 터미널에서 `[ ] pan2`가 `[*] pan2`로 바뀝니다. 두 번 모두 마지막 줄은 `enum: total 31 widgets`입니다. 패널을 숨겨도 자식 버튼은 트리에 남으므로 화면 표시 여부는 부모 `pan2`의 표시 플래그까지 확인해주세요.

### x86-64 프레임버퍼 장치에서 실행하기

화면과 터치 장치가 위 경로에 연결되어 있고 그 장치에 접근할 수 있는 환경에서 실행합니다.

```sh
make CONF_X11=n appdemo
(cd appdemo && ../out/dbg/appdemo_fb0_x64_a.bin)
```

## Classification

Linux용 대화형 GUI 예제. C++17과 `libex2`를 사용하며 기본 빌드는 `libex2`를 정적으로 링크합니다.

## See also

[appdemo 조작과 소스 안내](../../../extk.api/intro/libex2-02.md) · [콜백 설계](../../../extk.api/intro/libex2-03.md) · [이벤트 루프와 스레드](../../../extk.api/intro/libex2-04.md) · [그리기와 부분 갱신](../../../extk.api/intro/libex2-05.md)

[appdemo2](appdemo2.md) · [apptetris](apptetris.md) · [ExWindow::giveFocus()](../api/ExWindow.md#givefocus) · [ExModalBlock()](../api/Global.md#exmodalblock) · [ExWidget::damage()](../api/ExWidget.md#damage)
