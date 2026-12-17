# 명령과 입력 자동화

설정 창을 열고, 주간 스킨과 한국어를 선택하고, 적용된 화면을 PNG로 남겨 보겠습니다.
이 과정에서 위젯 이름과 좌표 중 어떤 값을 명령에 쓸지, 캡처 요청이 앞선 동작을 어떻게 반영하는지 살펴봅니다.

## 1. 명령 세 줄로 첫 PNG 만들기

Linux x86-64의 X11 세션에서 `extk-1.2/appdemo2` 디렉터리로 이동하세요. 아래 예제는 앱을 새로 실행해
정보 페이지로 전환하고, 파일을 저장한 다음 종료합니다. 명령 한 줄마다 줄바꿈을 넣습니다.

```sh
make CONF_X11=y -j"$(nproc)"
printf '%s\n' 'page 2' 'capture about.png' 'quit' | ../out/appdemo2_x11_x64.bin
```

1. `page 2`가 [정보 페이지](../src/view/wndmain.cpp#L506)를 표시합니다. 페이지 번호는 0에서 시작합니다.
2. `capture about.png`가 현재 작업 디렉터리에 새 파일을 만듭니다. 앱의 표준 출력에 `capture: saved about.png`가 표시되는지 확인하세요.
3. `quit`이 종료를 요청합니다. PNG를 열어 정보 페이지의 로고와 문구를 확인하세요.

같은 명령을 다시 실행하면 기존 `about.png`를 보호하기 위해 캡처가 실패합니다. 다시 실행할 때는 새 파일 이름을 지정하세요.
스크립트의 성공 여부를 판단할 때는 앱의 종료 코드와 함께 **캡처 성공 메시지와 새 파일 생성 여부**도 확인하세요.
[WndMain::onHandler()](../src/view/wndmain.cpp#L427)는 캡처에 실패해도 다음 명령을 계속 처리합니다.

## 2. 실행 중인 앱에 명령 보내기

`stdin`은 새로 실행하는 앱에 스크립트를 전달할 때 편리합니다. 이미 열린 창을 제어할 때는
Linux의 FIFO 또는 Windows의 명명 파이프를 사용하세요. **응답은 앱을 실행한 쪽의 표준 출력**에 기록됩니다.

| 입력 방식 | Linux | Windows |
| --- | --- | --- |
| 실행 중인 앱 | `/tmp/appdemo2.fifo` | `\\.\pipe\appdemo2` |
| 위 경로의 읽기 감시 | `ioAdd()`로 FIFO 파일 디스크립터 감시 | `ioAdd()`로 `OVERLAPPED`의 완료 이벤트 감시 |
| 표준 입력 파이프 | `ioAdd()`로 감시 | `ExTimer`에서 `PeekNamedPipe()`로 읽을 양을 확인 |
| 표준 입력 파일 | `ExTimer`에서 읽기 | `ExTimer`에서 읽기 |
| 대화형 터미널 | 표준 입력이 감시 가능하면 한 줄씩 입력 | 명명 파이프를 이용 |
| 입력 녹화·재생 옵션 | X11과 fb0에서 사용 가능 | 지원하지 않음 |

동일한 이름의 입력 경로는 한 인스턴스만 차지합니다. 추가 인스턴스를 따로 제어하려면 시작할 때 표준 입력을 연결하세요.
[입력 경로 정의](../src/appdemo2.h#L22) · [Linux 표준 입력](../src/watch.cpp#L778) · [Windows 표준 입력](../src/watch.cpp#L1099)

### Linux

첫 번째 터미널에서 `../out/appdemo2_x11_x64.bin`을 실행하고 메인 화면이 나타날 때까지 기다리세요.
두 번째 터미널에서 다음 명령을 실행합니다.

```sh
if [ -p /tmp/appdemo2.fifo ]; then
    printf '%s\n' 'widget menu/menu_6' 'capture settings view.png' > /tmp/appdemo2.fifo
else
    printf '%s\n' 'appdemo2 FIFO를 찾을 수 없습니다.' >&2
fi
```

첫 번째 터미널에서 저장 메시지를 확인하세요. 상대 경로는 **앱 프로세스의 작업 디렉터리**에서 해석됩니다.
예제의 파일 이름은 공백이 들어간 `settings view.png`입니다. 여기에서 따옴표는 셸이 한 명령을 묶는 데 사용합니다.

- 경로가 없을 때 바로 `>`로 쓰면 셸이 일반 파일을 만들 수 있습니다. 이후 앱이 같은 경로에 `mkfifo()`를 호출하면 실패합니다.
- `-p`는 경로가 FIFO인지 검사합니다. 읽는 앱이 이미 종료된 상태에서 FIFO만 남았다면 쓰기 쪽이 기다릴 수 있습니다.
- 앱은 FIFO의 읽기와 쓰기 끝을 모두 열어 둡니다. 한 클라이언트가 닫혀도 다음 입력을 계속 받으므로 명령 마지막에 `\n`을 넣으세요.

[FIFO 생성과 소유권](../src/watch.cpp#L582) · [FIFO 정리](../src/watch.cpp#L562) · [Linux의 마지막 줄 처리](../src/watch.cpp#L520)

### Windows

Visual Studio 2022 프로젝트에서는 `extk-1.2/build-vs2022/appdemo2`에서 `x64\Debug\appdemo2.exe`를 실행하세요.
다른 PowerShell 창에서 같은 디렉터리로 이동해 명령 여러 개를 한 연결로 보냅니다.

```powershell
.\appdemo2ctl.ps1 'widget menu/menu_6' 'capture settings view.png'
```

[Visual Studio 2022용 스크립트](../../build-vs2022/appdemo2/appdemo2ctl.ps1)와
[Visual Studio 2026용 스크립트](../../build-vs2026/appdemo2/appdemo2ctl.ps1)는 기본적으로 로컬 파이프에 최대 3초 동안 연결을 시도합니다.
앱은 한 번에 한 클라이언트를 받으므로 여러 줄은 한 번에 보내는 편이 좋습니다.

PowerShell 스크립트를 실행하기 어려운 환경에서는 `cmd.exe`로 한 줄을 보내도 됩니다.
아래 명령은 숫자 `1` 뒤에 공백을 넣어 `1`이 페이지 인자로 전달되도록 했습니다.

```bat
echo page 1 > \\.\pipe\appdemo2
```

새 인스턴스에 파일을 연결하려면 한 줄에 한 명령을 적은 BOM 없는 UTF-8 파일을 만들고
`cmd.exe`에서 `x64\Debug\appdemo2.exe < demo.actions`로 실행하세요.
[Windows 콘솔 사용법](../README.md#windows-콘솔에서-로그-보기)에서 로그를 파일에 남기는 예제도 볼 수 있습니다.

## 3. 명령 대기열과 GUI 메시지 큐

![Linux FIFO, Windows 명명 파이프와 표준 입력이 각각 줄을 조립하고 타이머가 한 줄씩 꺼내 GUI에 전달하는 과정](img/07-01-command-queue.svg)

`pending_commands`에는 아직 해석하지 않은 **문자열**이 들어갑니다.
`exMsgList`에는 명령을 해석한 결과인 **GUI 메시지**가 들어갑니다. 예를 들어 `drag` 한 줄은
메시지 열 개를 만듭니다. 반면 `enum`은 명령 콜백에서 곧바로 위젯 트리를 순회합니다.

### 입력을 한 줄로 조립하기

1. [WatchApp::read_commands()](../src/watch.cpp#L79)가 입력원별 버퍼에 바이트를 모읍니다. 줄바꿈을 만난 순서로 완성된 줄을 공통 대기열에 넣습니다.
2. [CommandInput::line](../src/watch.h#L36)은 512바이트입니다. `\n` 앞까지 최대 511바이트를 받습니다. 이를 넘으면 `command line too long`을 출력하고 그 줄의 나머지를 버립니다.
3. 대기열이 비어 있다가 명령이 생기면 `command_timer.start(1U, 1U)`로 1ms 후부터 1ms 주기의 타이머를 예약합니다. 실제 실행 시점은 GUI 루프의 진행에 따라 달라집니다.
4. [run_cmdline()](../src/watch.cpp#L42)은 앞뒤 공백과 빈 줄을 정리합니다. 일반 명령은 공백으로 나누고 `capture`는 뒤에 남은 문자열 전체를 경로로 받습니다.

### GUI 메시지 사이에 명령을 한 줄씩 실행하기

[on_pending_command()](../src/watch.cpp#L114)의 일부입니다. 가장 긴 합성 입력을 모두 넣을 수 있을 때까지
현재 명령을 대기열에 둡니다.

```cpp
if (exMsgList.spare() < max_command_messages) {
    return Ex_Continue;
}

PendingCommand command = std::move(pending_commands.front());
pending_commands.pop_front();
CommandInput& input = *command.input;
run_cmdline(&input == &fifo_input ? "cmd" : "app", command.line.data());
```

[최대 메시지 수](../src/message.h#L48)는 누름 1개, 이동 8개, 뗌 1개를 더한 10개입니다.
타이머는 한 번에 한 줄만 실행합니다. 다음 주기의 메시지 배달 단계에서 앞선 클릭과 그에 따른 메뉴 동작을 처리한 뒤
다음 명령을 꺼냅니다. 이 순서 덕분에 팝업을 여는 `click` 다음 줄에 `capture`를 적을 수 있습니다.

한 묶음에서 나온 명령이 남아 있는 동안 해당 입력원은 다음 읽기를 미룹니다.
Linux에서는 [epoll 등록을 잠시 제거](../src/watch.cpp#L543)했다가 [다시 등록](../src/watch.cpp#L810)합니다.
Windows에서는 [명명 파이프 등록](../src/watch.cpp#L1038) 시 만든 수동 리셋 이벤트를
[읽기 완료 콜백](../src/watch.cpp#L993)에서 초기화하고 대기 명령을 소비한 뒤 다음 비동기 읽기를 요청합니다.

## 4. 명령과 처리 함수 찾아보기

[명령 콜백 등록](../src/appdemo2.cpp#L438) 순서는 앱 동작, 합성 입력, 로그·도움말입니다.
세 콜백의 [기본 우선순위](../../libex2/excallback.h#L238)는 모두 5입니다.
[같은 우선순위에서는 새 콜백을 앞에 삽입](../../libex2/excallback.cpp#L43)하므로
[명령을 실행할 때](../src/watch.cpp#L66)는 **로그·도움말 → 합성 입력 → 앱 동작** 순으로 검사합니다.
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
| `capture <경로>` | 현재 창 캔버스를 새 PNG 파일로 저장합니다. | `WM_APP_CAPTURE` → `capturePng()` |
| `quit` | 종료 메시지를 보냅니다. | `ExQuitMainLoop()` |
| `halt` | watch의 중단 플래그를 즉시 설정합니다. | `gWatchApp.setHalt()` |

`page 2`는 본문을 바꾸고 `about`은 현재 화면 위에 대화상자를 띄웁니다.
이미 모달이 열려 있는 동안 [openPopup()](../src/view/wndmain.cpp#L464)은 추가 팝업 요청을 소비합니다.
새 팝업을 열려면 기존 팝업을 먼저 닫으세요.

[앱 명령 변환](../src/appdemo2.cpp#L337) · [앱 메시지와 식별자](../src/message.h#L17) · [창 핸들러](../src/view/wndmain.cpp#L419)

### 위젯과 입력

| 명령 | 사용 예 | 확인하는 동작 |
| --- | --- | --- |
| `widget <경로>` | `widget menu/menu_6` | 메뉴의 활성화 콜백을 호출합니다. |
| `widget activate <경로>` | `widget activate PageWidgets/btn_inc` | 위젯 페이지의 증가 버튼을 활성화합니다. |
| `widget focus <경로>` | `widget focus PageWidgets/btn_reset` | 사용할 수 있는 초기화 버튼에 포커스를 줍니다. |
| `key <이름 또는 숫자>` | `key shift+tab` | 현재 화면의 키 처리기로 전달합니다. |
| `click <x> <y>` | `click 400 210` | 해당 창 좌표에서 누름과 뗌을 보냅니다. |
| `drag <x1> <y1> <x2> <y2>` | `drag 362 280 362 100` | 시작점에서 끝점까지 이동하는 제스처를 만듭니다. |

[지원 키 이름](../src/appdemo2.cpp#L225)은 `up`, `down`, `left`, `right`, `tab`, `shift+tab`, `home`, `end`,
`pgup`, `pgdn`, `backspace`, `delete`, `enter`, `space`, `esc`, `f1`, `f2`, `f3`, `f4`, `f6`입니다.
숫자로 보낼 때는 [atoi32()](../../libex2/extools.h#L58)가 10진수로 읽으므로 F4에 해당하는 값은 `key 115`입니다.

### 로그 설정

| 명령 | 용도 | 적용 범위 |
| --- | --- | --- |
| `dp` | 전체 상세도와 각 로그 레벨을 조회합니다. | Debug·Release |
| `dp <level>` | 전체 상세도 `dprint_verbose`를 변경합니다. | 현재 실행에만 적용 |
| `dp evt [level]` | 입력 처리와 리스트뷰의 스크롤 오프셋을 확인합니다. | Debug |
| `dp fps [level]` | 화면을 갱신할 때 출력하는 사각형 정보를 확인합니다. | Debug |
| `dp msg [level]` | `WM_COMMAND`와 앱 정의 메시지를 추적합니다. | Debug·Release |
| `dp cbtrk [level]` | 뷰 콜백 이름, 대상 위젯과 호출 유형을 확인합니다. | Debug·Release |

`dprint`도 `dp`와 같은 명령입니다. 종류별 레벨을 생략하면 0을 적용합니다. 레벨의 절댓값이 전체 상세도 이하면
로그가 표시됩니다. 전체 상세도의 기본값은 Debug 3, Release 0이며 종류별 기본 레벨은 9입니다.
종류별 레벨은 [설정 저장](../src/env.cpp#L632) 시 INI에 반영되므로 실습 전에 `dp`로 값을 확인하고 마칠 때 기존 값으로 돌려놓으세요.

> 자동 반복 중에는 `Ex_CbButRepeat`에 연결된 원래 키나 포인터 메시지의 수명이 끝났을 수 있습니다.
> [현재 추적 코드](../src/message.cpp#L83)는 메시지 필드를 읽으므로 `dp cbtrk 0` 실습 중에는 버튼을 길게 누르지 마세요.
> 반복 횟수는 [콜백의 subtype](../src/view/wgtbutton.h#L25)으로 확인합니다.

[로그·도움말 처리](../src/appdemo2.cpp#L403) · [메시지 추적 조건](../src/message.cpp#L44) · [명령 목록과 사용 예](../README.md#명령-입력)

## 5. 좌표 입력과 이름 기반 동작 선택하기

터치 판정 영역이나 드래그를 시험할 때는 **좌표**를, 창 크기와 표시 언어가 달라져도 같은 버튼을 실행하려면 **위젯 이름**을 사용하세요.

### 좌표와 키로 실제 입력 경로 따라가기

`click`과 `drag`의 원점은 창 클라이언트 영역의 왼쪽 위 `(0, 0)`입니다.
[EmitPtrEvent()](../src/message.cpp#L213)는 창 좌표를 그대로 사용합니다. 합성 드래그는 여덟 번의 이동을 한꺼번에
발행하므로 각 표본에 `throttle=false`를 전달합니다. 실제 터치 좌표 보정은 이 경로에 적용되지 않습니다.

[key 명령](../src/appdemo2.cpp#L261)은 Linux에서는 libex2의 `PostMessage()`를, Windows에서는 Win32 `PostMessage()`를
사용합니다. `key space`는 공백 `WM_CHAR`도 보냅니다. 사용자 편집창에서 이름 필드가 포커스를 받을 때 공백이 입력됩니다.
Windows의 실제 휠 입력은 [전용 필터](../src/view/wndmain.cpp#L266)에서 화면 좌표를 창 좌표로 바꾼 뒤
[리스트뷰의 스크롤 함수](../src/view/wgtlist.cpp#L485)에 전달합니다. [특수 이벤트 처리기](08-custom-event-handler.md)에서
두 플랫폼의 휠과 합성 Tab·Space 처리를 비교합니다.

### 이름으로 위젯을 찾는 순서

1. [enum](../src/appdemo2.cpp#L381)으로 위젯 이름과 부모를 확인합니다. 각 이름을 `/`로 연결하거나 트리 전체에서 유일한 이름 하나를 사용합니다.
2. [QueueWidgetCommand()](../src/widgetcommand.cpp#L39)는 1~255바이트의 경로를 보관하고 `WM_APP_WIDGET_COMMAND`를 발행합니다.
3. [WndMain::onFilter()](../src/view/wndmain.cpp#L299)가 현재 모달을 고릅니다. 사용자 편집창이 열려 있으면 그 뒤의 사용자 리스트뷰는 대상에서 제외됩니다.
4. [HandleWidgetCommand()](../src/widgetcommand.cpp#L148)가 위젯을 찾고 표시 여부와 크기, 부모의 차단 상태를 확인합니다. 활성화에는 `Ex_Selectable`, 포커스 이동에는 `Ex_FocusRender`가 필요합니다.
5. 포커스 명령은 `giveFocus()`를 호출합니다. 활성화 명령은 위젯 중앙 좌표를 채워 `invokeListener(Ex_CbActivate, …)`를 호출합니다. 물리적인 누름·이동·뗌 과정은 생략합니다.

[메뉴 동작](../src/view/wgtmenu.cpp#L131)에서 사용하는 [SendWidgetAction()](../src/widgetcommand.cpp#L203)은
이름 기반 활성화일 때 창 핸들러를 즉시 호출합니다. 마우스나 키보드에서 시작한 동작은 후속 창 메시지를 큐에 넣습니다.
`widget menu/menu_6`으로 설정을 열면 [중첩 모달 루프](../src/view/wgtsettings.cpp#L240)가 다음 명령을 처리할 수 있습니다.

## 6. Linux에서 입력 녹화와 재생하기

![창 필터가 입력 메시지를 기록하고 재생 시 파일을 검사한 뒤 ExTimer로 입력을 한 건씩 발행하는 흐름](img/07-02-record-replay.svg)

녹화 파일에는 **창 필터까지 배달된 입력**이 저장됩니다.
`key`, `click`, `drag`는 입력 메시지를 만들기 때문에 녹화됩니다. `page`, `widget`, `capture`, `quit`처럼
앱 동작을 직접 요청하는 명령은 명령 스크립트에 따로 보관하세요.
예를 들어 리스트뷰 데모를 여는 과정까지 재생하려면 `list` 대신 `key f4`를 사용합니다.

### 리스트뷰의 마지막 항목 선택하기

`demo.inputs`가 없는 디렉터리에서 다음 순서로 실행하세요. 아래 경로는 `appdemo2` 기준입니다.

```sh
printf '%s\n' 'key f4' 'key end' 'key enter' 'quit' |
    ../out/appdemo2_x11_x64.bin --record demo.inputs
cat demo.inputs
../out/appdemo2_x11_x64.bin --replay demo.inputs
```

리스트뷰 데모를 열면 확인 버튼이 먼저 포커스를 받습니다. [End 키](../src/view/wgtlist.cpp#L595)가 마지막 항목을 선택하고
[Enter 키](../src/view/wgtlistpopup.cpp#L179)가 선택을 확정합니다. 재생 후 상태 바에서 `36`으로 시작하는 항목을 확인하세요.
`quit`은 녹화되지 않으므로 결과 화면이 그대로 남습니다. 일반 화면에서 Esc를 눌러 종료하세요.
반대로 앱을 닫는 Esc 입력 자체를 녹화했다면 재생 중에도 앱이 종료됩니다.

### 파일 한 줄 해석하기

[녹화 필터](../src/inputrecording.cpp#L100)는 우선순위 `1U`로 등록됩니다.
파일 첫 줄은 `appdemo2-input-v1`이며, 다른 입력 없이 F4가 먼저 도착했다면 다음과 같이 시작합니다.

```text
appdemo2-input-v1
0 key_down 115 0 0 0 0
```

| 열 | 의미 | 예시 |
| --- | --- | --- |
| 1 | 첫 녹화 대상 입력부터의 경과 시간, 밀리초 | `0` |
| 2 | [이벤트 종류](../src/inputrecording.cpp#L19) | `move`, `down`, `up`, `wheel`, `key_down`, `key_up`, `char` |
| 3~4 | `wParam`과 `lParam` | F4는 `115 0`, 아래로 한 눈금은 `0 3` |
| 5~6 | 창 기준 `pt.x`와 `pt.y` | 위 키 입력에서는 `0 0` |
| 7 | `flag` | 일반 입력은 `0`, 취소된 `up`은 `1` |

[파일 검사](../src/inputrecording.cpp#L42)에서는 버전, 열 개수, 이벤트 종류, 시간의 역행 여부와 플래그를 확인합니다.
[재생 타이머](../src/inputrecording.cpp#L174)는 다음 입력까지 남은 시간을 1~60,000ms로 제한해 예약합니다.
같은 시각에 기록된 입력도 한 건씩 나누어 보냅니다. 이렇게 하면 팝업이 열릴 때 [대기 중인 포인터 메시지를 정리](../src/view/wgtpopup.cpp#L218)하는 과정에서
다음 클릭까지 사라지는 일을 피할 수 있습니다.

큐에 여유가 없으면 1ms 뒤 같은 입력을 다시 시도합니다. 마지막 이벤트 뒤에도 누름 상태가 남아 있으면 취소 메시지를 보냅니다.
좌표가 포함된 녹화는 같은 크기와 초기 화면에서 재생하세요. 한 번 실행할 때 녹화와 재생 중 한 옵션만 지정할 수 있습니다.

[옵션 처리](../src/appdemo2.cpp#L657) · [입력 기록](../src/inputrecording.cpp#L139) · [재생과 종료 처리](../src/inputrecording.cpp#L193)

## 7. 캡처 요청이 PNG가 되기까지

![캡처 경로 보관과 WM_APP_CAPTURE 발행부터 새 파일 열기, 화면 갱신, Cairo PNG 기록까지의 순서](img/07-03-capture.svg)

[queueCapture()](../src/view/wndmain.cpp#L402)는 경로를 [capturePaths](../src/view/wndmain.h#L66)에 복사하고
`WM_APP_CAPTURE`를 발행합니다. 다음은 메시지 발행 실패와 경로 취소가 짝을 이루는 부분입니다.

```cpp
capturePaths.emplace_back(filename);
if (ExEmitMessage(WM_APP_CAPTURE, 0U) == nullptr) {
    capturePaths.pop_back();
    std::fprintf(stderr, "capture: cannot queue %s\n", filename);
}
```

Windows에서는 [내부 메시지를 Win32 MSG로 변환](../../libex2/exmessage.cpp#L152)할 때
`ExMsg::u64` 같은 추가 저장 공간이 전달되지 않습니다. 그래서 [위젯 경로](../src/widgetcommand.cpp#L25)와
캡처 경로를 각각 따로 보관합니다. GUI가 메시지를 처리할 때 해당 대기열의 맨 앞 경로를 꺼냅니다.
발행에 실패한 요청은 위 코드에서 즉시 제거하므로 뒤의 요청과 경로가 어긋나지 않습니다.

[LcdOut::capturePng()](../src/lcdout.cpp#L388)는 새 파일을 열고 `window.flush()`로 대기 중인 그리기를 반영한 뒤
Cairo 대상 표면을 PNG로 씁니다. 캡처 크기는 현재 캔버스 크기입니다. fb0 출력에 회전을 적용했다면 PNG에는 회전 전 화면이 담깁니다.
쓰기나 닫기에 실패하면 이번 요청에서 만든 파일의 삭제를 시도합니다.

[메시지 복사](../../libex2/exmessage.cpp#L56) · [GUI watch 깨우기](../../libex2/exmessage.cpp#L115) · [캡처 요청 처리](../src/view/wndmain.cpp#L419)

### 실습으로 주간 스킨과 한국어 화면 저장하기

아래 명령은 `appdemo2` 아래에 실습용 디렉터리를 만들고 그 안에서만 설정을 저장합니다.
기존 작업 디렉터리의 `appdemo2.ini`는 그대로 유지됩니다.
[리소스 탐색 경로](../src/res.cpp#L282)에 `../../appdemo/res`가 포함되어 있어 이 위치에서도 폰트와 이미지를 찾을 수 있습니다.

```sh
(
    run_dir=$(mktemp -d ./demo-run.XXXXXX) || exit 1
    printf '실습 파일 위치 %s\n' "$run_dir"
    cd "$run_dir" || exit 1
    ../../out/appdemo2_x11_x64.bin <<'ACTIONS'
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

![주간 스킨이 적용된 한국어 설정 창에서 주간과 한국어 버튼이 선택된 모습](img/07-04-settings.png)

첫 번째 설정 창에서 [주간과 한국어 버튼](../src/view/wgtsettings.cpp#L93)을 누르면 편집 중인 값이 바뀝니다.
[저장 처리](../src/view/wndmain.cpp#L581)가 성공한 뒤 `settings`로 창을 다시 열어야 새 색상과 문구가 함께 보입니다.
실습 디렉터리의 `settings view.png`에서 **주간**과 **한국어**가 선택됐는지 확인하세요.
같은 디렉터리의 `appdemo2.ini`에는 `ui.theme=day`와 `ui.language=ko`가 기록됩니다.

## 8. 명령이 예상대로 동작하지 않을 때

| 관찰한 현상 | 확인 순서 |
| --- | --- |
| 명령을 보낸 터미널에 응답이 없습니다. | 앱을 시작한 터미널이나 리디렉션한 로그를 확인하세요. FIFO나 파이프를 먼저 연 인스턴스가 어느 것인지도 확인하세요. |
| `widget: target … not found` 또는 `ambiguous` | `enum`에서 이름의 대소문자와 부모 경로를 확인하고, 중복 이름은 전체 경로로 지정하세요. |
| `widget: unavailable target …` | 현재 페이지, 앞쪽 모달, 비활성 상태와 포커스 가능 여부를 확인하세요. |
| 화면을 저장했는데 파일이 보이지 않습니다. | 앱의 작업 디렉터리와 기존 파일 유무, 출력 경로의 쓰기 권한을 확인하세요. |
| 녹화할 때 열린 리스트뷰 팝업이 재생할 때는 열리지 않습니다. | `list`나 `widget`으로 연 경우 입력 기록에 남지 않습니다. `key f4` 입력으로 다시 녹화해 보세요. |

[이전 · 메시지 필터와 모달 팝업](06-filters-and-modals.md) · [목차](README.md) · [다음 · 특수 이벤트 처리기](08-custom-event-handler.md)
