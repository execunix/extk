# appdemo 06 · 콘솔 명령과 종료 절차

[appdemo](appdemo.md) · [앱 색인](README.md) · [English](../../en/app/appdemo-06.md)

## 개요

앱을 실행한 터미널에서 위젯 목록을 확인한 뒤, 윈도우를 조작하지 않고 두 번째 터미널에서 같은 명령을 보내봅니다. 두 터미널의 명령이 같은 처리기에 도착하는 경로와 `halt`가 윈도우를 닫고 설정을 저장하는 순서를 살펴봅니다.

**핵심 요약**

- Main Watch가 표준 입력과 FIFO를 읽습니다. GUI 스레드는 두 경로로 받은 명령을 하나의 기록에 모아 관리합니다.
- 명령 콜백은 같은 우선순위에서 나중에 추가한 항목부터 실행되고, `Ex_Break`를 반환하면 순회가 끝납니다.
- `halt`로 GUI 루프를 끝내면 GUI 스레드가 윈도우와 화면 장치를 정리합니다. 메인 스레드는 GUI 스레드가 끝난 뒤 FIFO와 워치독, 리소스를 정리하고 `ex2demo.ini`에 설정을 저장합니다.

## 두 터미널에서 상태 조회하기

Linux X11에서 [빌드](appdemo-01.md)를 마친 뒤 첫 번째 터미널의 `extk-1.2/`에서 실행해주세요. 기존 `/tmp/appdemo.fifo`가 있으면 이 실습에서는 표준 입력만 사용해주세요.

이 FIFO와 표준 입력은 `appdemo`에 명령을 전달합니다. [Run appcore](appdemo.md#run-appcore)와 [Connect 4](appdemo.md#connect-4)가 `appcore`에 보내는 명령은 자식 프로세스별 전용 파이프를 거칩니다.

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

윈도우가 열리면 첫 번째 터미널에서 `enum`과 `dp`를 한 줄씩 입력해주세요. 명령을 읽은 로그에 `app:`가 붙습니다. 이 인스턴스가 FIFO를 만든 경우에만 두 번째 터미널에서 다음 명령을 실행해주세요. 응답은 앱을 실행한 첫 번째 터미널에 `cmd: enum`과 함께 나타납니다.

```sh
test -p /tmp/appdemo.fifo && printf 'enum\n' > /tmp/appdemo.fifo
```

하단 `Right Panel`로 오른쪽 패널을 표시한 뒤 첫 번째 터미널에서 빈 줄을 입력해보면 됩니다. 직전 명령이 반복되고 `pan2` 옆에 `[*]`가 나타납니다. 두 입력이 하나의 명령 기록을 공유하므로 다른 터미널에서 마지막에 보낸 명령도 반복됩니다.

## 입력 버퍼에서 콜백까지

[WatchApp::startup()](../../../../appdemo/src/watch.cpp)은 `open_fifo()`를 호출한 뒤 `startCommands()`에서 표준 입력과 열린 FIFO를 등록합니다. `WatchApp::on_cmdline()`은 GUI 스레드에 버퍼 주소를 전달하고 `Ex_Remove`로 그 입력의 감시를 잠시 해제합니다. GUI 스레드가 버퍼를 다 썼다고 알리면 메인 스레드가 감시를 재개합니다. 어느 쪽이든 수신 큐가 가득 차면 보낸 쪽에서 1 ms 주기의 타이머로 `post()`를 순서대로 재시도합니다.

```text
Main  on_cmdline() → read() → deliveries.send(input) → post()
Gui   deliver() → onCommand() → dispatchCommand() → cmdline_callback_list.invoke()
Gui   acknowledgments.send(*input) → post() → Main  resume() → ioAdd()
```

입력마다 512바이트 버퍼를 두고 한 번에 최대 511바이트를 읽습니다. GUI 스레드의 `WatchGui::onCommand()`는 표준 입력을 줄 단위로 조립하고 FIFO에서 한 번 읽은 내용은 한 명령으로 처리합니다. 표준 입력이 끝나면 마지막 명령에 줄바꿈이 없어도 그 명령까지 처리한 뒤 감시를 멈춥니다. FIFO에는 한 명령의 로그를 확인한 뒤 다음 명령을 보내주세요. `dispatchCommand()`는 앞뒤 공백을 지우고 빈 줄이면 직전 명령을 복원합니다. `strsplit()`으로 분리한 인자는 `argv`에 최대 32개까지 담습니다.

[WatchGui](../../../../appdemo/src/watch.h)는 명령 콜백 네 개를 `ExCallback cbcmdline[4]`에 보관합니다. [명령 등록 코드](../../../../appdemo/src/appdemo.cpp)는 배열의 각 콜백을 같은 우선순위로 직접 등록합니다. 공용 풀의 슬롯은 사용하지 않습니다. [ExCallbackList](../api/ExCallback.md#excallbacklist)는 네 번째로 등록한 `cmdline_coverage`부터 `cmdline_window`, `cmdline_dprint`, `cmdline_halt` 순으로 호출합니다. 명령을 처리한 콜백이 `Ex_Break`를 반환하면 그 입력의 순회가 끝납니다.

| 명령 | 확인할 결과 |
| --- | --- |
| `dp` 또는 `dprint` | 현재 `dprint_verbose` 값을 표시합니다. `dp 3`으로 바꾼 뒤 다시 조회할 수 있습니다. |
| `enum` | 메인 윈도우 트리와 총수를 표시합니다. [02편](appdemo-02.md)처럼 조상 플래그도 함께 확인해주세요. |
| `scrcap` | `CMD_SCREEN_CAPTURE`를 게시합니다. 이 데모에는 이미지 저장 처리기가 없습니다. |
| `cov` | 별도 목록에서 호출 순서, 함수 교체, 순회 중단과 등록 해제를 검사합니다. 다섯 항목이 모두 1이면 `cov: PASS`를 출력합니다. |
| `halt` | `gWatchGui.setHalt()`로 루프 종료를 요청합니다. |

## 종료와 정리 확인하기

첫 번째 터미널에 `halt`를 입력해주세요. [GUI 루프](../../../../libex2/extk/exmodal.cpp)가 반환하면 GUI 스레드가 `gWndMain->stopFrames()`로 애니메이션을 중지한 뒤 남은 윈도우를 파괴하고 명령 콜백과 터치 기록을 정리합니다. 이어서 출력 표면을 해제하고 `WatchGui::cleanup()`으로 화면 장치를 정리합니다.

`ExApp::runGui()`가 GUI 스레드 종료를 기다린 뒤 반환하면 메인 스레드가 `WatchApp::cleanup()`으로 표준 입력 감시와 FIFO, 워치독을 정리합니다. `finiRes()`로 리소스를 해제한 뒤 화면 장치 초기화에 성공했다면 [saveEnv()](../../../../appdemo/src/env.cpp)로 `appdemo/ex2demo.ini`에 설정을 저장합니다. 마지막으로 `gWatchApp.fini()`와 `ExApp::fini()`를 차례로 호출합니다. 정상 종료 로그에서 `WatchGui::cleanup`과 `fini(0)`을 확인해주세요.

같은 경로에 파일이 있어 `mkfifo`가 실패해도 앱은 계속 실행됩니다. 기존 파일은 그대로 두고 명령을 표준 입력으로 보내주세요. 종료할 때 `fini_fifo()`는 열린 파일과 현재 경로의 장치 번호와 아이노드를 비교하고 둘 다 일치할 때만 삭제합니다. `Ctrl+C`는 즉시 종료 경로를 거쳐 설정 저장과 FIFO 정리를 건너뛸 수 있으므로 이 실습에서는 `halt`를 사용해주세요.

## 마치며

표준 입력과 FIFO는 직전 명령을 공유합니다. 두 번째 터미널에서 FIFO로 `enum`을 보낸 뒤 첫 번째 터미널에 빈 줄을 입력하면 위젯 트리를 다시 볼 수 있습니다. `halt`로 종료하면 앱이 직접 만든 FIFO를 정리하고 설정을 저장합니다.

appdemo 코드 해설은 여기서 마칩니다. [appdemo2 코드 해설](appdemo2-01.md)에서는 libextk 위젯을 함께 쓰는 예제를 살펴봅니다. 끝까지 읽어 주셔서 감사합니다.

[이전 · 05](appdemo-05.md) · [앱 목차](appdemo.md) · [앱 색인](README.md)
