# appdemo 06 · 콘솔 명령과 종료 절차

[appdemo](appdemo.md) · [앱 색인](README.md) · [English](../../en/app/appdemo-06.md)

## 개요

실행한 터미널에서는 위젯 목록을 읽고, 두 번째 터미널에서는 화면을 건드리지 않고 같은 명령을 보내보면 됩니다. 두 입력이 같은 처리기에 도착하는 과정과 `halt`가 윈도우를 닫고 설정을 저장하는 과정을 추적합니다.

**핵심 요약**

- 표준 입력과 FIFO는 모두 `WatchApp::on_cmdline()`으로 연결되어 같은 명령 기록을 공유합니다.
- 명령 콜백은 같은 우선순위에서 나중에 추가한 항목부터 실행되고, `Ex_Break`를 반환하면 순회가 끝납니다.
- `halt`는 윈도우를 파괴하고 장치와 Watch를 차례로 정리한 뒤 `ex2demo.ini`에 설정을 저장합니다.

## 두 터미널에서 상태 조회하기

Linux X11에서 [빌드](appdemo-01.md)를 마친 뒤 첫 번째 터미널의 `extk-1.2/`에서 실행해주세요. 기존 `/tmp/appdemo.fifo`가 있으면 이 실습에서는 표준 입력만 사용해주세요.

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

윈도우가 열리면 첫 번째 터미널에서 `enum`과 `dp`를 한 줄씩 입력해주세요. 명령을 읽은 로그에 `app:`가 붙습니다. 이 인스턴스가 FIFO를 만든 경우에만 두 번째 터미널에서 다음 명령을 실행해주세요. 응답은 앱을 실행한 첫 번째 터미널에 `cmd: enum`과 함께 나타납니다.

```sh
test -p /tmp/appdemo.fifo && printf 'enum\n' > /tmp/appdemo.fifo
```

하단 `btns0-1`로 오른쪽 패널을 표시한 뒤 첫 번째 터미널에서 빈 줄을 입력해보면 됩니다. 직전 명령이 반복되고 `pan2` 옆에 `[*]`가 나타납니다. 두 입력이 하나의 명령 기록을 공유하므로 다른 터미널에서 마지막에 보낸 명령도 반복됩니다.

## 입력 버퍼에서 콜백까지

[WatchApp::startup()](../../../../appdemo/src/watch.cpp)은 표준 입력을 `ioAdd()`에 등록하고 `open_fifo()`를 호출합니다. FIFO도 같은 `WatchApp::on_cmdline()`으로 연결합니다.

```text
stdin → std::cin.getline() ┐
                           ├→ strtrim() → cmd_bk → strsplit()
FIFO  → read()             ┘    → cmdline_callback_list.invoke(&argc, argv)
```

`cmdline`은 512바이트이고 `argv`는 포인터 32개를 담습니다. 표준 입력은 한 줄씩 읽지만 FIFO는 한 번에 최대 511바이트를 읽고 그 결과 전체를 한 명령으로 해석합니다. 여러 명령을 한꺼번에 쓰면 줄바꿈마다 나뉘지 않습니다. 한 명령의 로그를 확인한 뒤 다음 명령을 보내주세요.

[명령 등록 코드](../../../../appdemo/src/appdemo.cpp)는 같은 우선순위의 콜백 세 개를 추가합니다. [ExCallbackList](../../../../libex2/excallback.cpp)는 같은 우선순위에서 나중에 추가한 항목부터 실행합니다. `cmdline_coverage`가 `Ex_Continue`를 반환하면 `cmdline_dprint`, `cmdline_halt` 순으로 확인합니다. 처리한 콜백이 `Ex_Break`를 반환하면 그 입력의 순회가 끝납니다.

| 명령 | 확인할 결과 |
| --- | --- |
| `dp` 또는 `dprint` | 현재 `dprint_verbose` 값을 표시합니다. `dp 3`으로 바꾼 뒤 다시 조회할 수 있습니다. |
| `enum` | 메인 윈도우 트리와 총수를 표시합니다. [02편](appdemo-02.md)처럼 조상 플래그도 함께 확인해주세요. |
| `scrcap` | `CMD_SCREEN_CAPTURE`를 게시합니다. 이 데모에는 이미지 저장 처리기가 없습니다. |
| `halt` | `gWatchApp.setHalt()`로 루프 종료를 요청합니다. |

## 종료와 정리 확인하기

첫 번째 터미널에 `halt`를 입력해주세요. [메인 루프](../../../../libex2/exwatch.cpp)가 반환하면 남은 윈도우를 파괴하고 수거한 뒤 터치 기록과 워치독을 중단합니다. 출력 표면과 Map, Dev, GUI Watch를 차례로 정리하고 [saveEnv()](../../../../appdemo/src/env.cpp)로 `appdemo/ex2demo.ini`를 저장합니다. 정상 종료 로그에서 `WatchApp::cleanup`과 `fini(0)`을 확인해주세요.

`mkfifo`가 기존 파일 때문에 실패해도 앱은 실행됩니다. 기존 경로를 지우지 말고 표준 입력을 사용해주세요. 종료할 때 `fini_fifo()`는 열린 파일과 현재 경로의 장치 번호와 아이노드를 비교하고 둘 다 일치할 때만 삭제합니다. `Ctrl+C`는 즉시 종료 경로를 거쳐 설정 저장과 FIFO 정리를 건너뛸 수 있으므로 이 실습에서는 `halt`를 사용해주세요.

## 마치며

콘솔 명령을 사용하면 화면을 건드리지 않고도 위젯 상태를 조회하고 앱을 제어할 수 있어, 화면 입력이 불편한 대상 보드에서 특히 유용합니다. 정해진 종료 절차를 거치면 설정 저장과 FIFO 정리까지 안전하게 마칠 수 있습니다.

이것으로 appdemo 코드 해설을 마칩니다. libextk 위젯을 함께 쓰는 예제는 [appdemo2 코드 해설](appdemo2-01.md)에서 이어집니다. 끝까지 읽어 주셔서 감사합니다.

[이전 · 05](appdemo-05.md) · [앱 목차](appdemo.md) · [앱 색인](README.md)
