# appdemo2 06 · 입력 녹화와 재생 검증

[appdemo2](appdemo2.md) · [앱 색인](README.md) · [English](../../en/app/appdemo2-06.md)

## 개요

**녹화할 때 42까지 올라간 카운터가 재생할 때는 41에서 멈춥니다.** 같은 버튼을 이름과 좌표로 한 번씩 누른 뒤 원래 명령과 녹화 파일을 대조하면 어떤 입력이 빠졌는지 알 수 있습니다.

**핵심 요약**

- `InputRecording`은 우선순위 1의 윈도우 필터로 페이지나 대화상자보다 먼저 입력을 받아, 등록된 종류의 메시지만 기록합니다.
- `widget`은 활성화 리스너를 직접 호출하므로 기록되지 않습니다. `key f1`과 `click`은 각각 키와 포인터 메시지를 보내므로 녹화 파일에 남습니다.
- 앱은 윈도우를 열기 전에 녹화 파일의 형식을 검사합니다. 재생할 때는 일회성 타이머로 이벤트를 한 건씩 게시합니다.

## 버튼 두 번 누르고 재생하기

Linux x86-64의 X11 세션에서 `extk-1.2/`로 이동한 뒤 [디버그 빌드](appdemo2.md#examples)를 준비해주세요. 기본 윈도우 크기 800×480을 유지하고 마우스도 움직이지 말아주세요. 입력한 문자도 파일에 남으므로 실습용 데이터만 사용해주세요.

```sh
bin="$PWD/out/dbg/appdemo2_x11_x64_a.bin"
work=$(mktemp -d) && (
    cd "$work" || exit 1
    printf '%s\n' 'key f1' 'widget PageWidgets/btn_inc' 'click 350 210' \
        'capture both.png' 'quit' | "$bin" --record count.inputs || exit 1
    cat count.inputs
    "$bin" --replay count.inputs
)
printf '%s\n' "$work"
```

`replay finished`가 표시되면 카운터를 읽고 Esc로 종료해주세요. 출력된 경로의 `both.png`와 비교해주세요. `--record count.inputs`는 기존 파일을 덮어쓰지 않으므로 같은 경로에 다시 녹화하면 실패합니다.

## 명령과 파일의 각 행 대응시키기

[`InputRecording::start()`](../../../../appdemo2/src/inputrecording.cpp)는 헤더 `appdemo2-input-v1`을 쓴 뒤 우선순위 `1U`로 윈도우 필터를 등록합니다. `onInput()`은 페이지나 대화상자가 처리하기 전에 등록된 종류의 메시지만 기록합니다. `key f1`을 먼저 보내면 녹화할 때와 재생할 때 모두 첫 페이지에서 시작합니다.

| 녹화할 때 보낸 명령 | 파일에 남는 이벤트 | 녹화 직후 값 | 재생 중 값 |
| --- | --- | ---: | ---: |
| `key f1` | `key_down`, [키 값 112](../../../../libex2/extk/exmessage.h) | 40 | 40 |
| `widget PageWidgets/btn_inc` | 없음 | 41 | 40 |
| `click 350 210` | `down` 다음 `up` | 42 | 41 |
| `capture both.png`와 `quit` | 없음 | 42 | 41 |

[위젯 명령](../../../../appdemo2/src/widgetcommand.cpp)은 대상의 활성화 리스너를 직접 호출합니다. [`click` 처리기](../../../../appdemo2/src/appdemo2.cpp)는 `EmitPtrEvent()`로 누름과 뗌을 보냅니다. 재생할 때 이 좌표에서 버튼을 다시 찾으므로 윈도우 크기나 페이지가 달라지면 대상도 바뀔 수 있습니다. 두 번 모두 재현하려면 `widget` 줄도 `click`으로 바꿔 새 파일에 녹화해주세요.

## 같은 시각의 두 입력 처리하기

헤더 다음 각 행의 일곱 열은 경과 밀리초, 이벤트 이름, `wParam`, `lParam`, 윈도우 좌표 x와 y, 플래그입니다. 첫 입력이 시간의 원점입니다. 두 입력의 시간이 같아도 [`events` 벡터](../../../../appdemo2/src/inputrecording.h)에 들어간 순서대로 각각 처리합니다.

`scheduleReplay()`는 목표 시각에서 재생 경과 시간을 뺀 뒤 남은 시간을 1~60,000 ms로 제한해 단발 타이머를 설정합니다. `onReplay()`는 입력을 한 건씩 게시합니다. 앞선 입력으로 모달 대화상자가 열려 대기 중인 포인터 입력이 지워져도 다음 입력은 남습니다. 아직 시각이 이르면 다시 예약합니다. `ExPostMessage()`가 실패하면 `next_event`를 그대로 두고 1 ms 뒤 같은 건을 재시도합니다.

## 재생 종료와 파일 오류 구분하기

마지막 입력이 누름으로 끝나면 재생기가 `CancelPtrEvent()`로 누름을 취소합니다. 이 파일에는 종료 명령이 없어 윈도우가 남습니다. 자동 검사에서도 재생 완료 메시지를 확인한 뒤 별도로 `capture`와 `quit`을 보내주세요.

같은 셸에서 아래 명령을 실행해 잘못된 녹화 파일을 거부하는지 확인해주세요. `prepare()`는 윈도우를 열기 전에 파일 전체를 검사합니다. 취소 플래그 `1`은 `up`에서만 허용하므로 `invalid recording event in bad.inputs:2`가 출력되고 0이 아닌 상태로 종료해야 합니다.

```sh
(
    cd "$work" || exit 1
    printf '%s\n' 'appdemo2-input-v1' '0 down 0 0 350 210 1' > bad.inputs
    "$bin" --replay bad.inputs
)
```

## 마치며

같은 버튼을 눌러도 `widget`은 녹화 파일에 남지 않고 `click`은 남습니다. 재생할 때도 카운터가 42에 도달하려면 두 번 모두 `click`으로 입력해 다시 녹화해주세요. 재생할 때는 녹화할 때와 같은 윈도우 크기와 시작 페이지를 사용합니다.

appdemo2 코드 해설은 여기서 마칩니다. [apptetris 코드 해설](apptetris-01.md)에서는 게임 화면을 다루는 예제를 살펴봅니다. 끝까지 읽어 주셔서 감사합니다.

[이전 · 05](appdemo2-05.md) · [앱 목차](appdemo2.md) · [앱 색인](README.md)
