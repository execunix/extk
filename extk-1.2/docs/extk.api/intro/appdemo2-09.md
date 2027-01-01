# [appdemo2-09] 명령과 입력 자동화

[English](en/appdemo2-09.md)

[전체 목록](README.md) · 게시글 26 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=26) · [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-09.html)

## 개요

카운터를 0으로 만들고 리스트뷰에서 36번을 고르는 과정을 녹화했습니다.
재생하면 36번은 다시 선택되는데 카운터는 처음 값인 40입니다.
같은 스크립트에서 보낸 `widget`과 `key`가 어떤 경로로 전달되는지, 녹화 파일에는 무엇이 남는지 두 화면을 비교하며 살펴보겠습니다.

**핵심 요약**

- `page 2`, `capture about.png`, `quit`을 순서대로 보내면 앱이 정보 페이지를 PNG로 저장한 뒤 종료합니다.
- 새로 실행하는 앱에는 표준 입력으로, 실행 중인 앱에는 Linux FIFO나 Windows 명명된 파이프로 명령을 보냅니다.
- `key`, `click`, `drag`로 만든 입력은 윈도우 필터에서 녹화됩니다. `widget`으로 직접 실행한 동작은 명령 스크립트에 따로 보관합니다.

## 1. 명령 세 줄로 첫 PNG 만들기

Linux x86-64의 X11 터미널에서 `extk-1.2/appdemo2/`로 이동해주세요.
아래 명령은 앱을 새로 실행해 정보 페이지를 저장한 뒤 종료합니다. 실습마다 새 폴더를 만들어 이전 결과를 보존합니다.

```sh
make CONF_X11=y -j"$(nproc)"
(
    run_dir=$(mktemp -d ./capture-09.XXXXXX) || exit 1
    printf '캡처 파일 %s/about.png\n' "$run_dir"
    cd "$run_dir" || exit 1
    printf '%s\n' 'page 2' 'capture about.png' 'quit' | ../../out/dbg/appdemo2_x11_x64_a.bin
)
```

1. `page 2`가 [정보 페이지](../../../appdemo2/src/view/wndmain.cpp)를 표시합니다. 페이지 번호는 0에서 시작합니다.
2. `capture about.png`가 현재 작업 디렉터리에 새 파일을 만듭니다. 앱의 표준 출력에 `capture: saved about.png`가 표시되는지 확인해주세요.
3. `quit`이 종료를 요청합니다. PNG를 열어 정보 페이지의 이미지와 디스플레이 크기를 확인해주세요.

같은 폴더에 `about.png`가 이미 있으면 캡처가 실패합니다. 기존 앱에서 다시 캡처할 때는 새 파일 이름을 지정해주세요.
스크립트의 성공 여부를 판단할 때는 앱의 종료 코드와 함께 **캡처 성공 메시지와 새 파일 생성 여부**도 확인해주세요.
[WndMain::onHandler()](../../../appdemo2/src/view/wndmain.cpp)는 캡처에 실패해도 다음 명령을 계속 처리합니다.

## 2. 실행 중인 앱에 명령 보내기

`stdin`은 새로 실행하는 앱에 스크립트를 전달할 때 편리합니다. 이미 실행 중인 앱은
Linux에서는 `/tmp/appdemo2.fifo`, Windows에서는 `\\.\pipe\appdemo2`로 제어해주세요.
앱은 캡처 성공 메시지를 **표준 출력**(`stdout`)에, 캡처 실패와 위젯 경로 오류 메시지를 **표준 오류**(`stderr`)에 기록합니다.

| 입력 방식 | 읽기 방식 |
| --- | --- |
| Linux FIFO | `ioAdd()`로 파일 디스크립터를 감시합니다. |
| Linux 표준 입력 파이프와 감시 가능한 터미널 | `ioAdd()`로 감시합니다. |
| Linux 표준 입력으로 연결한 일반 파일 | `ExTimer`로 읽어 EOF에서 멈춥니다. |
| Windows 명명된 파이프 | 비동기 연결과 읽기 완료를 Main Watch에서 감시합니다. |
| Windows 표준 입력으로 연결한 파일 또는 파이프 | 타이머가 입력을 확인합니다. 콘솔에 직접 입력하는 방식은 지원하지 않습니다. |

FIFO와 명명된 파이프는 각각 한 인스턴스만 사용할 수 있습니다. 추가 인스턴스를 따로 제어하려면 시작할 때 표준 입력을 연결해주세요.
[입력 경로와 감시](../../../appdemo2/src/watch.cpp)에서 각 입력원에 등록하는 콜백을 살펴보면 됩니다.

### FIFO로 명령 보내기

Linux X11 세션의 첫 번째 터미널에서 `extk-1.2/appdemo2/`로 이동해주세요. `../out/dbg/appdemo2_x11_x64_a.bin`을 실행한 뒤 메인 화면이 나타날 때까지 기다려주세요.
두 번째 터미널에서 다음 명령을 실행합니다.

```sh
if [ -p /tmp/appdemo2.fifo ]; then
    printf '%s\n' 'widget menu/menu_6' 'capture settings view.png' > /tmp/appdemo2.fifo
else
    printf '%s\n' 'appdemo2 FIFO를 찾을 수 없습니다.' >&2
fi
```

첫 번째 터미널에서 저장 메시지를 확인해주세요. 상대 경로는 **앱 프로세스의 작업 디렉터리**에서 해석됩니다.
예제의 파일 이름은 공백이 들어간 `settings view.png`입니다. 여기에서 따옴표는 셸이 한 명령을 묶는 데 사용합니다.

- 경로가 없을 때 바로 `>`로 쓰면 셸이 일반 파일을 만들 수 있습니다. 이후 앱이 같은 경로에 `mkfifo()`를 호출하면 실패합니다.
- `-p`는 경로가 FIFO인지 검사합니다. 읽는 앱이 이미 종료된 상태에서 FIFO만 남았다면 쓰기 쪽이 기다릴 수 있습니다.
- 앱은 FIFO의 읽기와 쓰기 끝을 모두 열어 둡니다. 한 클라이언트가 닫혀도 다음 입력을 계속 받으므로 명령 마지막에 `\n`을 넣어주세요.

[FIFO 생성과 소유권](../../../appdemo2/src/watch.cpp) · [FIFO 정리](../../../appdemo2/src/watch.cpp) · [Linux의 마지막 줄 처리](../../../appdemo2/src/watch.cpp)

### Windows에서 명명된 파이프로 명령 보내기

[Windows 빌드 안내](appdemo2-01.md#windows에서-시작하기)에 따라 배포판의 Visual Studio 2022·2026 또는 MSYS2 MINGW64에서 앱을 실행해주세요.
첫 화면이 나타나면 같은 PC에서 명령 프롬프트(`cmd.exe`)를 열어주세요. 작업 폴더에 관계없이 다음 명령을 실행할 수 있습니다.

```bat
>\\.\pipe\appdemo2 echo page 1
```

태엽 로봇이 움직이는지 확인해주세요. 배포판에서는 실행 중인 앱에 여러 명령을 한 연결로 보낼 수도 있습니다.
PowerShell에서 `extk-1.2/`로 이동한 뒤 다음 명령을 실행해주세요. Visual Studio 2026 폴더의 도구를 사용하려면 `build-vs2022`를 `build-vs2026`으로 바꿔주세요.

```powershell
.\build-vs2022\appdemo2\appdemo2ctl.ps1 'page 1' 'widget PageAnim/btn_run' 'capture robot-vs.png'
```

앱의 작업 디렉터리에 저장한 `robot-vs.png`를 확인해주세요. 명령 실행 결과는 앱을 시작한 콘솔에서 확인할 수 있습니다.

MSYS2 MINGW64에서는 앱을 닫은 뒤 `extk-1.2/`에서 다음과 같이 표준 입력으로 명령을 전달할 수 있습니다.

```sh
printf '%s\n' 'page 1' 'widget PageAnim/btn_run' 'capture robot.png' 'quit' |
    ./out/dbg/appdemo2_win32_x64_a.exe
```

`robot.png`에 멈춘 로봇이 보이면 명령이 순서대로 처리된 것입니다. 같은 이름의 파일이 있으면 새 이름을 지정해주세요.

## 3. 명령 대기열과 GUI 메시지 큐

![Main Watch에서 입력원별 명령을 모아 GUI 스레드에 알리고 타이머가 한 줄씩 실행하는 과정](img/appdemo2-09-01-command-queue.svg)

입력원별 `CommandInput::lines`에는 아직 해석하지 않은 **문자열**이 들어갑니다.
`exMsgList`에는 명령을 해석한 결과인 **GUI 메시지**가 들어갑니다. 예를 들어 `drag` 한 줄은
메시지를 최대 열 개 만듭니다. 반면 `enum`은 명령 콜백에서 곧바로 위젯 트리를 순회합니다.

### 입력을 한 줄로 조립하기

1. 메인 스레드에서 [WatchApp::read_commands()](../../../appdemo2/src/watch.cpp)가 입력원별 버퍼에 바이트를 모읍니다. 한 번 읽은 데이터에서 완성된 줄을 순서대로 보관합니다.
2. [CommandInput::line](../../../appdemo2/src/watch.h)은 512바이트입니다. `\n` 앞까지 최대 511바이트를 받습니다. 이를 넘으면 `command line too long`을 출력하고 그 줄의 나머지를 버립니다.
3. Main Watch가 `gWatchGui.postCommands()`로 명령이 준비됐다고 알립니다. GUI 스레드의 게시 큐 64칸이 모두 찼으면 Main Watch가 1 ms마다 알림 전송을 다시 시도합니다. 알림을 받은 GUI 스레드는 `command_timer.start(1U, 1U)`로 1 ms 뒤에 처음 실행되고 이후 1 ms마다 반복되는 타이머를 예약합니다.
4. [run_cmdline()](../../../appdemo2/src/watch.cpp)은 앞뒤 공백과 빈 줄을 정리합니다. 일반 명령은 공백으로 나누고 `capture`는 뒤에 남은 문자열 전체를 경로로 받습니다.

### GUI 메시지 사이에 명령을 한 줄씩 실행하기

GUI 스레드에서 실행되는 [WatchApp::on_pending_command()](../../../appdemo2/src/watch.cpp)의 일부입니다. 가장 긴 합성 입력을 모두 넣을 수 있을 때까지
현재 명령을 대기열에 둡니다.

```cpp
if (!active->lines.empty()) {
    if (exMsgList.spare() < max_command_messages) return Ex_Continue;
    std::string line = std::move(active->lines.front());
    active->lines.pop_front();
    run_cmdline(active == &fifo_input ? "cmd" : "app", line.data());
    if (!active->lines.empty()) return Ex_Continue;
}
return post(completeHandler) ? Ex_Break : Ex_Continue;
```

드래그 한 번에 생성하는 [메시지는 최대 10개](../../../appdemo2/src/message.h)입니다. 누름 1개, 이동 최대 8개, 뗌 1개를 합한 수입니다.
타이머는 한 번에 한 줄만 실행합니다. 다음 주기의 메시지 배달 단계에서 앞선 클릭과 그에 따른 메뉴 동작을 처리한 뒤
다음 명령을 꺼냅니다. 이 순서 덕분에 팝업을 여는 `click` 다음 줄에 `capture`를 적을 수 있습니다.

GUI 스레드는 마지막 줄을 실행하면 `post(completeHandler)`로 Main Watch에 완료를 알립니다. 큐가 가득 차면 이미 처리한 명령을 다시 실행하지 않고 완료 알림만 다시 보냅니다. 입력원마다 한 묶음만 보관하며, 다른 입력원의 명령도 대기 중이면 그 묶음을 다음에 실행합니다.
완료 알림을 받은 Main Watch는 Linux에서 잠시 감시를 멈춘 FIFO나 표준 입력을 `epoll`에 다시 등록합니다.
Windows에서는 [명령 파이프](../../../appdemo2/src/watch.cpp)에 다음 비동기 연결이나 읽기를 요청합니다. 타이머로 읽는 표준 입력도 완료 알림을 받은 뒤 다음 묶음을 읽습니다.

## 4. 명령과 처리 함수 찾아보기

[명령 콜백 등록](../../../appdemo2/src/appdemo2.cpp) 순서는 앱 동작, 합성 입력, 로그·도움말입니다.
세 콜백의 [기본 우선순위](../../../libex2/excu/excallback.h)는 모두 5입니다.
[같은 우선순위에서는 새 콜백을 앞에 삽입](../../../libex2/excu/excallback.cpp)하므로
[명령을 실행할 때](../../../appdemo2/src/watch.cpp)는 **로그·도움말 → 합성 입력 → 앱 동작** 순으로 검사합니다.
예를 들어 `capture`는 앞의 두 콜백이 `Ex_Continue`로 넘기고, 앱 동작 콜백이 캡처를 요청한 뒤 `Ex_Break`를 반환합니다.

### 화면과 앱 제어

| 명령 | 동작 | 주요 처리 경로 |
| --- | --- | --- |
| `help` | 명령 목록을 출력합니다. | `cmdline_dprint()` |
| `page <n>` | 0 위젯, 1 장난감 애니메이션, 2 정보 페이지를 엽니다. | `WM_COMMAND` → `CMD_PAGE_SHOW` → `showPage()` |
| `about` | 앱 이름과 빌드 정보가 담긴 대화상자를 엽니다. | `WM_APP_SHOW` → `POPUP_ABOUT` |
| `list` | 36개 항목이 있는 리스트뷰 데모를 엽니다. | `WM_APP_SHOW` → `POPUP_LIST` |
| `user` | 사용자 리스트뷰를 열어 추가·편집·삭제를 시작합니다. | `WM_APP_SHOW` → `POPUP_USER_EDIT` |
| `settings` | 스킨과 언어 설정을 엽니다. | `WM_APP_SHOW` → `POPUP_SETTINGS` |
| `enum` | 위젯 이름, 표시 플래그, 부모 기준 위치와 크기를 출력합니다. | `enumBackToFront()` |
| `capture <경로>` | 현재 윈도우 캔버스를 새 PNG 파일로 저장합니다. | `WM_APP_CAPTURE` → `capturePng()` |
| `quit` | GUI 루프에 중단을 요청합니다. | `ExQuitMainLoop()` |
| `halt` | GUI 루프의 중단 플래그를 직접 설정합니다. | `gWatchGui.setHalt()` |

`page 2`는 본문을 바꾸고 `about`은 현재 화면 위에 대화상자를 띄웁니다.
이미 모달이 열려 있는 동안 [openPopup()](../../../appdemo2/src/view/wndmain.cpp)은 추가 팝업 요청을 소비합니다.
새 팝업을 열려면 기존 팝업을 먼저 닫아주세요.

[앱 명령 변환](../../../appdemo2/src/appdemo2.cpp) · [앱 메시지와 식별자](../../../appdemo2/src/message.h) · [윈도우 핸들러](../../../appdemo2/src/view/wndmain.cpp)

### 위젯과 입력

| 명령 | 사용 예 | 확인하는 동작 |
| --- | --- | --- |
| `widget <경로>` | `widget menu/menu_6` | 메뉴의 활성화 콜백을 호출합니다. |
| `widget activate <경로>` | `widget activate PageWidgets/btn_inc` | 위젯 페이지의 증가 버튼을 활성화합니다. |
| `widget focus <경로>` | `widget focus PageWidgets/btn_reset` | 사용할 수 있는 초기화 버튼에 포커스를 줍니다. |
| `key <이름 또는 숫자>` | `key shift+tab` | 현재 화면의 키 처리기로 전달합니다. |
| `click <x> <y>` | `click 400 210` | 지정한 윈도우 좌표에서 누름과 뗌을 보냅니다. |
| `drag <x1> <y1> <x2> <y2>` | `drag 362 280 362 100` | 시작점에서 끝점까지 이동하는 제스처를 만듭니다. |

[지원 키 이름](../../../appdemo2/src/appdemo2.cpp)은 `up`, `down`, `left`, `right`, `tab`, `shift+tab`, `home`, `end`,
`pgup`, `pgdn`, `backspace`, `delete`, `enter`, `space`, `esc`, `f1`, `f2`, `f3`, `f4`, `f6`입니다.
[`key` 명령 처리기](../../../appdemo2/src/appdemo2.cpp#L318-L335)는 `std::from_chars`로 키 코드를 읽습니다. `0x`나 `0X`로 시작하면 16진수로, 그 밖에는 10진수로 읽습니다. `key f4`, `key 115`, `key 0x73`은 모두 F4를 보냅니다. 키 코드가 `0`이거나 `115g`처럼 숫자 뒤에 잘못된 문자가 붙으면 입력을 거부합니다.

### 로그 설정

| 명령 | 용도 | 적용 범위 |
| --- | --- | --- |
| `dp` | 전체 상세도와 각 로그 레벨을 조회합니다. | Debug·Release |
| `dp <level>` | 전체 상세도 `dprint_verbose`를 변경합니다. | 현재 실행에만 적용 |
| `dp evt [level]` | 장치 입력과 휠을 굴릴 때의 리스트뷰 오프셋 변화를 확인합니다. | Debug |
| `dp fps [level]` | 화면을 갱신할 때 출력하는 사각형 정보를 확인합니다. | Debug |
| `dp msg [level]` | `WM_COMMAND`와 앱 정의 메시지를 추적합니다. | Debug·Release |
| `dp cbtrk [level]` | 뷰 콜백 이름, 대상 위젯과 호출 유형을 확인합니다. | Debug·Release |

`dprint`도 `dp`와 같은 명령입니다. 종류별 레벨을 생략하면 0을 적용합니다. 레벨의 절댓값이 전체 상세도 이하이면
로그가 표시됩니다. 전체 상세도의 기본값은 Debug 3, Release 0이며 종류별 기본 레벨은 9입니다.
종류별 레벨은 [설정 저장](../../../appdemo2/src/env.cpp) 시 INI에 반영되므로 실습 전에 `dp`로 값을 확인하고 마칠 때 기존 값으로 돌려놓아주세요.

버튼을 길게 누를 때 반복 횟수는 [반복 콜백](appdemo2-05.md)의 `subtype`으로 확인해주세요.

[로그·도움말 처리](../../../appdemo2/src/appdemo2.cpp) · [메시지 추적 조건](../../../appdemo2/src/message.cpp) · [명령 목록과 사용 예](../../../appdemo2/README.md#fifo와-표준-입력-명령)

## 5. 좌표 입력과 이름 기반 동작 선택하기

터치 판정 영역이나 드래그를 시험할 때는 **좌표**를, 윈도우 크기와 표시 언어가 달라져도 같은 버튼을 실행하려면 **위젯 이름**을 사용해주세요.

### 좌표와 키로 실제 입력 경로 따라가기

`click`과 `drag`의 원점은 윈도우 클라이언트 영역의 왼쪽 위 `(0, 0)`입니다.
[EmitPtrEvent()](../../../appdemo2/src/message.cpp)는 윈도우 좌표를 그대로 사용합니다. 합성 드래그는 여덟 번의 이동을 한꺼번에
발행하므로 각 표본에 `throttle=false`를 전달합니다. 실제 터치 좌표 보정은 이 경로에 적용되지 않습니다.

[key 명령](../../../appdemo2/src/appdemo2.cpp)은 `post_command()`에서 `ExPostMessage(event, window.lifetime())`를 호출합니다.
윈도우가 사라지면 대기 중인 키 메시지도 폐기됩니다. `key space`는 키 누름을 큐에 넣은 뒤 공백 `WM_CHAR`도 보냅니다.
사용자 편집기에서 이름 필드에 포커스가 있으면 공백이 입력됩니다.
[특수 이벤트 처리기](appdemo2-10.md)에서 X11의 휠과 합성 Tab·Space 처리를 살펴보면 됩니다.

### 이름으로 위젯을 찾는 순서

1. [enum](../../../appdemo2/src/appdemo2.cpp)으로 위젯 이름과 부모를 확인합니다. 각 이름을 `/`로 연결하거나 트리 전체에서 유일한 이름 하나를 사용합니다.
2. [WndMain::queueWidgetCommand()](../../../appdemo2/src/widgetcommand.cpp)는 1~255바이트의 경로를 `widgetPaths`에 복사합니다. 요청 ID를 `lParam`에 담아 윈도우의 수명과 연결한 `WM_APP_WIDGET_COMMAND`를 발행합니다.
3. [WndMain::onFilter()](../../../appdemo2/src/view/wndmain.cpp)가 현재 모달을 고릅니다. 사용자 편집기가 열려 있으면 그 뒤의 사용자 리스트뷰는 대상에서 제외됩니다.
4. [WndMain::handleWidgetCommand()](../../../appdemo2/src/widgetcommand.cpp)가 ID에 해당하는 경로를 꺼냅니다. 대상 위젯과 조상의 표시·차단 상태를 확인합니다. 활성화에는 `Ex_Selectable`, 포커스 이동에는 `Ex_FocusRender`가 필요합니다.
5. 포커스 명령은 `giveFocus()`를 호출합니다. 활성화 명령은 위젯 중앙 좌표를 채워 `invokeListener(Ex_CbActivate, …)`를 호출합니다. 물리적인 누름·이동·뗌 과정은 생략합니다.

[메뉴 동작](../../../appdemo2/src/view/wgtmenu.cpp)에서 사용하는 [SendWidgetAction()](../../../appdemo2/src/widgetcommand.cpp)은
이름 기반 활성화일 때 윈도우 핸들러를 즉시 호출합니다. 마우스나 키보드에서 시작한 동작은 후속 윈도우 메시지를 큐에 넣습니다.
`widget menu/menu_6`으로 설정을 열면 [중첩 모달 루프](../../../appdemo2/src/view/wgtsettings.cpp)가 다음 명령을 처리할 수 있습니다.

## 6. Linux와 Windows에서 입력 녹화와 재생하기

![윈도우 필터가 입력 메시지를 기록하고 재생 시 파일을 검사한 뒤 ExTimer로 입력을 한 건씩 발행하는 흐름](img/appdemo2-09-02-record-replay.svg)

녹화 파일에는 **윈도우 필터까지 배달된 입력**이 저장됩니다.
`key`, `click`, `drag`는 입력 메시지를 만들기 때문에 녹화됩니다. `page`, `widget`, `capture`, `quit`처럼
앱 동작을 직접 요청하는 명령은 명령 스크립트에 따로 보관해주세요.
예를 들어 리스트뷰 데모를 여는 과정까지 재생하려면 `list` 대신 `key f4`를 사용합니다.

### 리스트뷰의 마지막 항목 선택하기

[01편](appdemo2-01.md#7-입력-녹화와-재생)에서는 키를 눌러 고른 항목이 다시 선택되는지 확인했습니다.
이번에는 같은 녹화에 버튼을 이름으로 실행하는 명령을 섞습니다.

Linux x86-64 X11 또는 Windows의 [MSYS2 MINGW64](appdemo2-01.md#windows에서-시작하기)에서 디버그 빌드를 마친 뒤 `extk-1.2/appdemo2/`로 이동해주세요.
스크립트는 첫 번째 앱이 종료된 뒤 녹화 파일을 출력하고, 새 앱에서 재생합니다. 결과를 확인할 때까지 마우스나 키보드를 조작하지 말아주세요.

```sh
(
    run_dir=$(mktemp -d ./record-09.XXXXXX) || exit 1
    printf '실습 파일 위치 %s\n' "$run_dir"
    cd "$run_dir" || exit 1
    case "$(uname -s)" in
        Linux)      app=../../out/dbg/appdemo2_x11_x64_a.bin ;;
        MINGW64*)   app=../../out/dbg/appdemo2_win32_x64_a.exe ;;
        *)          exit 1 ;;
    esac
    printf '%s\n' 'widget PageWidgets/btn_reset' 'key f4' 'key end' 'key enter' \
        'capture original.png' 'quit' | "$app" --record compare.inputs || exit 1
    cat compare.inputs
    "$app" --replay compare.inputs
)
```

**녹화 당시**에는 `widget PageWidgets/btn_reset`이 카운터를 0으로 만듭니다.
F4로 [리스트뷰 데모](../../../appdemo2/src/view/wgtlistpopup.cpp)를 열면 확인 버튼에 포커스가 있습니다.
[End](../../../libex2/exux/exlistview.cpp)로 마지막 항목을 선택하고 [Enter](../../../libex2/exux/exdialog.cpp)로 확정한 뒤 `original.png`를 저장합니다.

![녹화 당시 original.png에서 카운터는 0이고 Reset이 비활성 상태입니다. 상태 바에는 36 Developer options가 표시됩니다.](img/appdemo2-09-03-original.png)

**재생 후**에는 상태 바에 같은 36번 항목이 표시되지만 게이지가 채워져 있고 **Reset**을 누를 수 있습니다.
아래 그림은 재생이 끝난 뒤 별도로 캡처한 화면입니다.

![재생한 앱에서는 카운터가 40이고 Reset이 활성 상태입니다. 상태 바에는 녹화 때와 같은 36 Developer options가 표시됩니다.](img/appdemo2-09-04-replay.png)

| 확인할 값 | 녹화 당시 | 새 앱에서 재생한 뒤 |
| --- | --- | --- |
| 카운터 | `widget`이 초기화해 0입니다. | 초기화 명령이 파일에 없어 40입니다. |
| 리스트뷰 | F4 → End → Enter로 36번을 확정합니다. | 녹화된 세 키를 같은 순서로 받습니다. |
| 파일과 종료 | `capture`로 PNG를 저장하고 `quit`으로 종료합니다. | 새 PNG가 생기지 않고 앱이 열려 있습니다. |

터미널의 `compare.inputs`에서 세 키에 해당하는 `key_down` 행을 확인한 다음 Esc로 앱을 닫아주세요.
`quit`은 기록되지 않지만 일반 화면에서 종료에 사용한 Esc 키 자체를 녹화하면 재생 중에도 앱이 닫힙니다.
재생할 때도 카운터가 0이어야 한다면 첫 단계에서 초기화 버튼을 직접 클릭하고 같은 크기와 배치에서 재생해보면 됩니다.

### 파일 한 줄 해석하기

[녹화 필터](../../../appdemo2/src/inputrecording.cpp)는 우선순위 `1U`로 등록됩니다.
파일 첫 줄은 `appdemo2-input-v1`이며, 다른 입력 없이 F4가 먼저 도착했다면 다음과 같이 시작합니다.

```text
appdemo2-input-v1
0 key_down 115 0 0 0 0
```

| 열 | 의미 | 예시 |
| --- | --- | --- |
| 1 | 첫 녹화 대상 입력부터의 경과 시간, 밀리초 | `0` |
| 2 | [이벤트 종류](../../../appdemo2/src/inputrecording.cpp) | `move`, `down`, `up`, `wheel`, `key_down`, `key_up`, `char` |
| 3~4 | `wParam`과 `lParam` | F4는 `115 0`, 아래로 한 눈금은 `0 3` |
| 5~6 | 윈도우 기준 `pt.x`와 `pt.y` | 위 키 입력에서는 `0 0` |
| 7 | `flag` | 일반 입력은 `0`, 취소된 `up`은 `1` |

[파일 검사](../../../appdemo2/src/inputrecording.cpp)에서는 버전, 열 수, 이벤트 종류와 플래그를 확인하고 기록 시각이 이전보다 빨라진 곳이 있는지 검사합니다.
[재생 타이머](../../../appdemo2/src/inputrecording.cpp)는 다음 입력까지 남은 시간을 1~60,000 ms로 제한해 예약합니다.
같은 시각에 기록된 입력도 한 건씩 나누어 보냅니다. 이렇게 하면 팝업이 열릴 때 [ExDialog::begin()이 대기 중인 포인터 메시지를 정리](../../../libex2/exux/exdialog.cpp)하는 과정에서
다음 클릭까지 사라지는 일을 피할 수 있습니다.

큐에 여유가 없으면 1 ms 뒤 같은 입력을 다시 시도합니다. 마지막 이벤트 뒤에도 누름 상태가 남아 있으면 취소 메시지를 보냅니다.
[재생 타이머](../../../appdemo2/src/inputrecording.cpp)는 `initBound()`에 윈도우의 `lifetime()`을 전달합니다.
콜백을 실행하는 객체는 `InputRecording`이지만 입력을 받을 윈도우가 사라지면 예약도 해제됩니다.
좌표가 포함된 녹화는 같은 크기와 초기 화면에서 재생해주세요. 한 번 실행할 때 녹화와 재생 중 한 옵션만 지정할 수 있습니다.

[옵션 처리](../../../appdemo2/src/appdemo2.cpp) · [입력 기록](../../../appdemo2/src/inputrecording.cpp) · [재생과 종료 처리](../../../appdemo2/src/inputrecording.cpp)

## 7. 캡처 요청이 PNG가 되기까지

![요청 ID로 캡처 경로를 저장하고 WM_APP_CAPTURE가 전달되면 같은 ID로 경로를 찾아 PNG를 기록하는 순서](img/appdemo2-09-05-capture.svg)

[queueCapture()](../../../appdemo2/src/view/wndmain.cpp)는 경로를 [capturePaths](../../../appdemo2/src/view/wndmain.h)에 복사하고
`WM_APP_CAPTURE`를 발행합니다. 다음은 메시지 발행 실패와 경로 취소가 짝을 이루는 부분입니다.

```cpp
const uint32 id = ++nextCapture;
const auto entry = capturePaths.try_emplace(id, filename);
if (!entry.second) {
    return;
}
if (!ExPostMessage(ExMsg(getHwnd(), WM_APP_CAPTURE, id), lifetime())) {
    capturePaths.erase(entry.first);
    std::fprintf(stderr, "capture: cannot queue %s\n", filename);
}
```

윈도우 핸들러는 `WM_APP_CAPTURE`의 `wParam`에 담긴 ID로 경로를 꺼냅니다. 위젯 명령도 요청 ID로 경로를 찾습니다.
두 경우 모두 메시지 발행에 실패하면 방금 복사한 경로를 제거합니다. `lifetime()`으로 수신 윈도우가 유효한 동안에만 메시지가 전달되도록 합니다.

[LcdOut::capturePng()](../../../appdemo2/src/lcdout.cpp)는 새 파일을 열고 `window.flush()`로 대기 중인 그리기를 마칩니다.
렌더링에 성공하면 현재 크기의 캔버스를 PNG로 저장합니다. Cairo 구성에서는 Cairo 표면을 저장하고 EXGL 구성에서는 `ExImage::savePngFd()`를 호출합니다. fb0 출력에 회전을 적용해도 PNG에는 회전 전 화면이 담깁니다.
[로봇 화면](appdemo2-07.md)이라면 작업 스레드가 준비 중인 다음 프레임을 기다리지 않고 현재 자세를 저장합니다.
렌더링이나 파일 쓰기, 닫기에 실패하면 이번 요청에서 만든 파일의 삭제를 시도합니다.

[메시지 복사](../../../libex2/extk/exmessage.cpp) · [GUI 스레드 깨우기](../../../libex2/extk/exmessage.cpp) · [캡처 요청 처리](../../../appdemo2/src/view/wndmain.cpp)

### 실습으로 주간 스킨과 한국어 화면 저장하기

아래 명령은 `appdemo2` 아래에 실습용 디렉터리를 만들고 그 안에서만 설정을 저장합니다.
기존 작업 디렉터리의 `appdemo2.ini`는 그대로 유지됩니다.
[리소스 탐색 경로](../../../appdemo2/src/res.cpp)에 `../../appdemo/res`가 포함되어 있어 이 위치에서도 글꼴과 이미지를 찾을 수 있습니다.

```sh
(
    run_dir=$(mktemp -d ./demo-run.XXXXXX) || exit 1
    printf '실습 파일 위치 %s\n' "$run_dir"
    cd "$run_dir" || exit 1
    ../../out/dbg/appdemo2_x11_x64_a.bin <<'ACTIONS'
widget menu/menu_6
widget WgtSettings/settings_day
widget WgtSettings/settings_korean
widget WgtSettings/settings_save
settings
capture settings view.png
key esc
quit
ACTIONS
)
```

![주간 스킨이 적용된 한국어 설정 팝업에서 주간과 한국어 버튼이 선택된 모습](img/appdemo2-09-06-settings.png)

처음 연 설정 팝업에서 [주간과 한국어 버튼](../../../appdemo2/src/view/wgtsettings.cpp)을 누르면 편집 중인 값이 바뀝니다.
[저장 처리](../../../appdemo2/src/view/wndmain.cpp)가 성공한 뒤 `settings`로 팝업을 다시 열어야 새 색상과 문구가 함께 보입니다.
실습 디렉터리의 `settings view.png`에서 **주간**과 **한국어**가 선택됐는지 확인해주세요.
같은 디렉터리의 `appdemo2.ini`에는 `ui.theme=day`와 `ui.language=ko`가 기록됩니다.

## 8. 명령이 예상대로 동작하지 않을 때

| 관찰한 현상 | 확인 순서 |
| --- | --- |
| 명령을 보낸 터미널에 응답이 없습니다. | 앱을 시작한 터미널이나 리디렉션한 로그를 확인해주세요. FIFO나 파이프를 먼저 연 인스턴스가 어느 것인지도 확인해주세요. |
| `widget: target … not found` 또는 `ambiguous` | `enum`에서 이름의 대소문자와 부모 경로를 확인하고, 중복 이름은 전체 경로로 지정해주세요. |
| `widget: unavailable target …` | 현재 페이지, 앞쪽 모달, 비활성 상태와 포커스 가능 여부를 확인해주세요. |
| 화면을 저장했는데 파일이 보이지 않습니다. | 앱의 작업 디렉터리와 기존 파일 유무, 출력 경로의 쓰기 권한을 확인해주세요. |
| 녹화할 때 열린 리스트뷰 팝업이 재생할 때는 열리지 않습니다. | `list`나 `widget`으로 연 경우 입력 기록에 남지 않습니다. `key f4` 입력으로 다시 녹화해보면 됩니다. |

## 마치며

같은 36번을 선택한 두 화면에서 카운터가 달랐던 이유는 녹화 파일에 초기화 명령이 없었기 때문입니다.
입력 순서와 시간 간격은 녹화 파일에 남습니다. 초기 상태를 만드는 명령과 결과를 캡처하는 명령은 스크립트에 따로 저장해 두면 재시험할 때 같은 조건을 갖추기 쉽습니다.
다음 글에서는 휠과 터치처럼 특수한 입력을 처리하는 이벤트 처리기를 살펴봅니다.
읽어 주셔서 감사합니다.

[이전 · 메시지 필터와 모달 팝업](appdemo2-08.md) · [목차](appdemo2-02.md#목차) · [다음 · 특수 이벤트 처리기](appdemo2-10.md)
