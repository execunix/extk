# appdemo2 01 · 명령에서 첫 화면까지

[appdemo2](appdemo2.md) · [앱 색인](README.md) · [English](../../en/app/appdemo2-01.md)

## 개요

앱이 시작되자마자 `capture`를 보내면 어느 시점의 화면이 저장될까요? 위젯 페이지를 캡처한 뒤 정보 페이지에서 같은 파일 이름으로 한 번, 새 이름으로 한 번 더 요청해보면 됩니다. 두 PNG와 로그를 비교하면 각 요청의 결과를 확인할 수 있습니다.

**핵심 요약**

- `capture` 요청은 윈도우 메시지로 전달됩니다. `LcdOut::capturePng()`는 `flush()`로 남은 변경을 반영하고 렌더링에 성공한 캔버스만 PNG로 저장합니다.
- `WndMain::start()`가 캔버스와 위젯 트리를 만들고 `WM_CREATE` 필터에서 최초 배치를 실행합니다. 셸에서 미리 보낸 명령은 그 뒤 `ExMainLoop()`에서 처리됩니다.
- 같은 파일 이름으로 다시 요청하면 기존 파일을 덮어쓰지 않고 실패하므로, 자동화에서는 `capture: saved` 경로와 종료 코드를 함께 확인해야 합니다.

## 두 화면과 한 번의 실패 확인하기

Linux x86-64의 X11 세션에서 `extk-1.2/`로 이동해주세요. 기본 디버그 빌드를 사용하고, 기존 설정과 캡처를 건드리지 않도록 새 작업 디렉터리에서 실행합니다.

```sh
make -C appdemo2 CONF_X11=y
bin="$PWD/out/dbg/appdemo2_x11_x64_a.bin"
work=$(mktemp -d) && (
    cd "$work" || exit 1
    printf '%s\n' 'capture first.png' 'page 2' 'capture first.png' \
        'capture about page.png' 'quit' | "$bin" > run.log 2>&1 || exit 1
    grep 'capture: saved' run.log
    test -s first.png && test -s 'about page.png'
)
printf '%s\n' "$work"
```

출력된 디렉터리의 `first.png`에서 카운터 40을, `about page.png`에서 정보 페이지 로고를 확인해주세요. `run.log`에는 성공 두 건과 파일 이름 중복 오류 한 건이 남습니다. 두 번째 요청이 실패해도 세 번째 캡처를 처리합니다.

## 첫 명령보다 먼저 준비되는 상태

[`WatchApp::runApp()`](../../../../appdemo2/src/appdemo2.cpp)은 메인 스레드에서 `init(16U, 0U)`로 Main Watch를 초기화하고 `initEnv()`와 `initRes()`를 차례로 호출합니다. `WatchApp::startup()`이 명령 입력을 등록하면 `ExApp::runGui()`가 새 GUI 스레드에서 `gWatchGui.runGui()`를 실행합니다. 메인 스레드는 `process()`에서 명령 입력과 타이머를 처리합니다.

`WatchGui::runGui()`는 `startup()`으로 화면 장치를 준비하고 명령 콜백을 등록합니다. `gLcdOut.init()`이 성공하면 `beginEnvSession()`으로 실제 화면 크기를 설정 변경의 기준에 반영하고 `WndMain`을 생성합니다. `run_window()`가 윈도우에 출력 콜백을 연결하고 `window.start(gWatchApp)`을 호출합니다. `WndMain`의 표시 타이머는 인자로 받은 Main Watch에서 실행됩니다. [`WndMain::start()`](../../../../appdemo2/src/view/wndmain.cpp)는 캔버스와 위젯 트리를 만든 뒤 `WM_CREATE`를 받는 일회성 필터로 최초 배치를 처리합니다. 처음부터 윈도우와 캔버스의 크기가 같아도 여기서 버튼 위치가 정해집니다.

`run_window()`가 `ExApp::mainWnd`를 지정하면 X11 이벤트 감시를 시작할 수 있습니다. 이어서 녹화·재생을 준비하고 `window.flush()`를 호출한 다음 `ExMainLoop()`로 들어갑니다. 셸에서 미리 보낸 명령도 이 루프의 콜백에서 실행됩니다.

GUI 루프가 끝나면 GUI 스레드가 표시 타이머를 중지하고 녹화·재생을 마친 뒤 윈도우와 출력 표면을 해제하고 `WatchGui::cleanup()`을 호출합니다. `ExApp::runGui()`가 GUI 스레드 종료를 기다린 뒤 반환하면 메인 스레드가 `WatchApp::cleanup()`과 `finiRes()`로 명령 입력과 리소스를 정리합니다. 정상 종료 시에는 `saveEnv()`로 설정을 저장하고, 마지막으로 `fini()`와 `ExApp::fini()`를 차례로 호출합니다.

## 명령 한 줄이 그림으로 바뀌는 과정

| 처리 지점 | 보관하는 데이터와 다음 동작 |
| --- | --- |
| [`WatchApp::read_commands()`](../../../../appdemo2/src/watch.cpp) | 한 번에 읽은 명령을 입력원별로 `CommandInput::lines`에 모읍니다. `post()`로 GUI 스레드에 알리면 `WatchGui::on_commands()`가 타이머를 시작합니다. |
| `on_pending_command()` | GUI 큐에 [최대 명령 메시지 수](../../../../appdemo2/src/message.h)인 10칸이 남아야 맨 앞 한 줄을 꺼냅니다. 공간이 모자라면 다음 틱에 다시 확인합니다. 마지막 줄을 실행한 뒤 Main Watch에 읽기 재개를 요청합니다. |
| `run_cmdline()` → `cmdline_app()` | `page 2`는 `WM_COMMAND`에 `CMD_PAGE_SHOW`와 번호 2를 담습니다. `capture`는 나머지 문자열을 공백까지 포함한 하나의 경로로 넘깁니다. |
| [`queueCapture()` → `onHandler()`](../../../../appdemo2/src/view/wndmain.cpp) | `capturePaths`에 요청 번호와 경로 복사본을 저장합니다. `WM_APP_CAPTURE`의 `wParam`으로 경로를 찾아 꺼내고 그 항목을 지웁니다. |

명령 문자열은 타이머 콜백이 끝나기 전에 사라집니다. [`std::map<uint32, std::string>`](../../../../appdemo2/src/view/wndmain.h)에 경로를 복사해 두므로 윈도우는 나중에 메시지를 받아도 올바른 파일을 선택합니다. 메시지 게시에 실패하면 방금 추가한 항목만 지웁니다.

## PNG와 실제 화면 구별하기

[`LcdOut::capturePng()`](../../../../appdemo2/src/lcdout.cpp)는 지정한 경로에 파일이 없을 때만 새 파일을 엽니다. `flush()`로 남은 변경을 반영한 뒤 `frameFailed()`가 `false`이면 윈도우 캔버스를 PNG로 저장합니다. fb0에서 패널을 회전해도 파일에는 회전 전 화면이 담깁니다. 렌더링이나 파일 쓰기, 닫기에 실패하면 이번에 만든 파일의 삭제를 시도합니다.

자동 검사에서는 앱의 종료 코드와 `capture: saved`에 표시된 경로를 함께 확인해주세요. 같은 이름의 파일이 이미 있어도 앱이 정상 종료할 수 있습니다. 파일이 있는지만 검사하면 이전 화면을 새 캡처로 오인할 수 있습니다.

## 마치며

앱은 셸에서 미리 보낸 명령도 첫 배치가 끝난 뒤에 처리합니다. 캡처가 실패해도 다음 명령은 실행됩니다. 자동 검사에서는 요청한 파일마다 `capture: saved` 로그에 경로가 남았는지 확인해주세요.

다음 글에서는 포인터 입력과 버튼 반복을 살펴봅니다. 읽어 주셔서 감사합니다.

[앱 색인](README.md) · [앱 목차](appdemo2.md) · [다음 · 02](appdemo2-02.md)
