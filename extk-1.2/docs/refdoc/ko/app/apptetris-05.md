# apptetris 05 · 자동 낙하 타이머와 화면 수명

[apptetris](apptetris.md) · [앱 색인](README.md) · [English](../../en/app/apptetris-05.md)

## 개요

자동 낙하 직전에 `↓`를 누르면 블록이 짧은 시간에 두 칸 내려갈 수 있습니다. 일시 정지를 풀면 한 주기가 지난 뒤에야 자동으로 내려갑니다. 두 경우에 게임이 다음 낙하 시각을 언제 다시 정하는지 비교합니다.

**핵심 요약**

- 게임은 자동으로 한 칸씩 내려갈 때마다 일회성 `ExTimer`를 다시 예약합니다.
- 낙하 간격은 `max(90, 500 − (level − 1) × 35)`ms이며, 레벨이 바뀌면 다음 블록의 첫 예약부터 적용됩니다.
- `initBound()`로 타이머를 화면 수명에 연결하므로, 화면을 닫으면 타이머가 정리되고 이후 입력은 무시됩니다.

## 낙하 간격 관찰하기

Linux x86-64의 X11 데스크톱에서 [01편](apptetris-01.md)의 디버그 빌드를 사용해주세요. `extk-1.2/`에서 Bash로 실행합니다.

```sh
./out/dbg/apptetris_x11_x64_a.bin --seed 7
```

1. 블록이 자동으로 두세 칸 내려가는 동안 간격을 관찰해주세요. 1레벨의 기준 간격은 500 ms입니다.
2. 자동 낙하 직전에 `↓`를 한 번 눌러주세요. 수동 이동 뒤에도 기존 자동 낙하 시각에 한 번 더 내려갑니다.
3. `P`를 누르고 2초 이상 기다려주세요. `PAUSED` 아래의 블록과 점수는 그대로입니다. `P`로 재개하면 밀린 횟수만큼 한꺼번에 내려가는 일 없이 새 주기가 시작됩니다.
4. `Space`로 고정해주세요. 새 블록도 등장한 시점부터 한 주기를 받습니다. 바닥에 이미 닿은 상태에서 `↓`로 고정해도 같습니다.

## 반복을 만드는 일회성 타이머

[GameView](../../../../apptetris/src/gameview.h)는 `ExTimer gravity`를 멤버로 보유합니다. [build()](../../../../apptetris/src/gameview.cpp)는 `initBound(exWatchDisp, this, &GameView::tick)`으로 타이머를 화면의 수명에 연결합니다. 이어서 `updateState()`가 `gravity.start(model.gravityMs())`를 호출합니다. 두 번째 인자를 생략하므로 반복 간격은 0입니다.

```text
예약 만료 → TimerSet::invoke() → GameView::tick()
                                  └─ descend(false)
                                       ├─ 한 칸 이동 → 필요할 때 start()
                                       └─ 잠금 → updateState() → start() 또는 stop()
```

[ExWatch::TimerSet::invoke()](../../../../libex2/excu/extimer.cpp)는 콜백 실행 전에 타이머를 예약 트리에서 빼고 비활성 상태로 바꿉니다. `tick()`이 `Ex_Continue`를 반환하더라도 다음 예약은 화면 코드에서 직접 넣어야 합니다.

| 상황 | `descend()` 또는 `updateState()`의 판단 |
| --- | --- |
| 자동으로 한 칸 이동 | `gravity.isActive()`가 `false`를 반환하므로 다음 낙하를 한 번 예약합니다. |
| `↓`로 한 칸 이동 | 기존 예약이 살아 있으면 만료 시각을 유지합니다. |
| 고정, 재시작, 재개 | 화면 값들을 동기화하고 현재 레벨의 간격으로 새로 예약합니다. |
| 일시 정지, 게임 종료 | `gravity.stop()`으로 예약을 취소합니다. |

## 레벨이 바뀌는 순간

[TetrisGame::gravityMs()](../../../../apptetris/src/tetris.cpp)는 `max(90, 500 − (level − 1) × 35)`를 반환합니다. 2레벨은 465 ms, 12레벨은 115 ms, 13레벨부터 90 ms입니다. 줄을 지워 레벨이 바뀌면 다음 블록의 첫 예약부터 새 간격이 적용됩니다. `ExTimer::start()`는 현재 단조 시각을 밀리초로 내림한 뒤 간격을 더합니다. 실제 콜백 실행은 이벤트 루프의 다른 작업으로 늦어질 수 있습니다.

## 화면을 닫은 뒤의 입력

`Esc`를 누르면 `ExHost::quit()`이 GUI 루프 종료를 요청합니다. [ExHost::close()](../../../../libex2/exux/exhost.cpp)는 종료 중 재진입을 막고 윈도우와 자식 위젯을 파괴합니다. 화면의 수명이 끝나면 타이머가 정리되고 `GameView::onKey()` 연결도 끊어집니다. GUI 스레드가 끝나면 [메인 스레드](../../../../apptetris/src/main.cpp)가 `ExHost::runGui()`의 반환값을 `app.finish(rc)`에 넘깁니다.

[화면 테스트](../../../../apptetris/tests/view_test.cpp)는 `close()` 뒤에 수명 토큰이 만료되고 `dispatchKey(Down)`이 `false`를 반환하는지 확인합니다. 실제 자동 낙하 간격은 앞의 실습에서 윈도우를 열고 확인하면 됩니다.

## 마치며

`↓`로 한 칸 내려가도 다음 자동 낙하 시각은 그대로입니다. 일시 정지를 풀거나 새 블록이 나타나면 그 시점부터 한 주기를 다시 셉니다. 일회성 타이머를 언제 다시 예약하는지 보면 두 동작의 차이를 알 수 있습니다.

다음 글에서는 크기 조절과 부분 다시 그리기를 살펴봅니다. 읽어 주셔서 감사합니다.

[이전 · 04](apptetris-04.md) · [앱 목차](apptetris.md) · [다음 · 06](apptetris-06.md)
