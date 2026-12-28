# [libex2-03] ExWatch의 Windows와 Linux 이벤트 루프 및 동기화

[English](en/libex2-03.md)

[전체 목록](README.md) · 게시글 11 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=11) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-02.html) · [이전 글](libex2-02.md) · [다음 글](libex2-04.md)

## 개요

GUI 앱의 `ExWatch`는 타이머와 I/O뿐 아니라 윈도우 메시지와 화면 갱신도 한 스레드에서 처리합니다. 이 글에서는 GUI 루프가 기본 루프와 달라지는 부분, Windows와 Linux에서 입력이 들어오는 경로, 작업 스레드의 결과를 GUI에 전달하는 방법을 살펴봅니다.

GUI 앱과 콘솔 앱은 기본 루프, 잠금 방식, 감시 대상 등록과 플랫폼별 대기 방식을 공유합니다. 이 공통 동작은 [ExWatch 이벤트 루프와 플랫폼별 대기](libec2-03.md)에서, 작업 스레드 예제는 [ExTimer와 ExEvent로 작업 스레드 연결하기](libec2-04.md)에서 확인하면 됩니다.

**핵심 요약**

- GUI 루프는 메시지, 타이머, 화면 갱신, 대기와 I/O를 차례로 처리하고 대기하는 동안에만 잠금을 풉니다.
- Windows의 GUI 루프는 핸들과 윈도우 메시지를 함께 기다립니다. Linux에서는 X 연결이나 입력 장치의 fd를 감시해 메시지로 바꿉니다.
- 작업 스레드는 위젯을 직접 바꾸지 않고 `ExPostMessage()`로 GUI 스레드에 결과를 알립니다.

**목차**

1. [기본 루프와 GUI 루프](#1-기본-루프와-gui-루프)
2. [GUI 루프에서 쓰는 API](#2-gui-루프에서-쓰는-api)
3. [Windows와 Linux 비교](#3-windows와-linux-비교)
4. [작업 스레드에서 GUI에 알리기](#4-작업-스레드에서-gui에-알리기)
5. [주의할 점](#5-주의할-점)

## 1. 기본 루프와 GUI 루프

![기본 루프는 타이머부터, GUI 루프는 메시지부터 처리하고, 두 루프 모두 대기할 때 잠금을 풀고 I/O 콜백 전에 다시 잠급니다.](img/libex2-03-01-watch-loop.svg)

[기본 루프 `process()`](libec2-03.md#3-기본-루프)는 타이머와 입출력을 처리합니다. [GUI 루프](../../../libex2/exwatch.cpp)는 `ExMainLoop()` → `guiloop()` → `beginModal()` → `runModal()` 순으로 진입합니다. 매 주기에는 **메시지 처리**(`dispatch()`) → **타이머 실행** → **화면 갱신과 정리**(`mainWnd->flush()`, `ExApp::collect()`) → **대기와 I/O 처리** 순으로 진행합니다. 윈도우가 없으면 화면 갱신 단계를 건너뜁니다.

`dispatch()`는 한 번에 메시지를 64개까지 처리합니다. 메시지가 남으면 워치를 깨워 다음 주기에 이어서 처리합니다. 그 사이에 타이머를 실행하고 화면을 갱신할 수 있습니다. GUI 루프는 그리기를 마친 뒤 [`TimerSet::waitAt()`](../../../libex2/extimer.cpp)으로 대기 시간을 다시 계산합니다. 그리는 동안 타이머의 만료 시각이 지났다면 대기 시간을 0으로 두고 준비된 입출력을 처리한 뒤 다음 주기로 넘어갑니다.

모달 루프처럼 콜백 안에서 다시 이벤트를 처리하면 첫 콜백이 끝나기 전에 다른 콜백이 들어올 수 있습니다. 현재 제어 객체와 중첩 깊이는 `modalTop`과 `modalCount`에 보관하고, 외부에서는 `modalDepth()`로 깊이를 조회합니다.

## 2. GUI 루프에서 쓰는 API

| API | 설명 |
| --- | --- |
| `uint32 guiloop(hook)` | GUI 루프. `ExMainLoop()`가 디스패치 Watch에서 호출 |
| `beginModal(ctrl)` / `runModal(ctrl)` | 지역 제어 객체 등록과 실행 |
| `endModal(handle, result)` / `cancelModal(handle)` | 첫 응답 또는 취소 기록 |

### 전역 포인터

| 이름 | 값 |
| --- | --- |
| `exWatchMain` | `ExApp::init()` / `ExInitProcess()`에 넘긴 Main Watch |
| `exWatchDisp` | GUI 메시지를 처리할 Watch입니다. 처음에는 Main Watch를, `ExApp::runGui()` 실행 중에는 GUI 스레드의 Watch를 가리킵니다. |
| `exWatchLast` | `ExTimer::init(nullptr, …)`의 기본 대상입니다. 처음에는 Main Watch를 가리키고, `runGui()`가 GUI 스레드를 시작할 때 `exWatchDisp`와 함께 바뀝니다. |

## 3. Windows와 Linux 비교

![Linux는 일반 fd와 내부 timerfd·evWake를, Windows는 HANDLE을 기다립니다. Windows의 GUI 루프는 윈도우 메시지도 기다립니다. 등록한 I/O 콜백은 ExCallback 형식을 사용합니다.](img/libex2-03-02-wait-sources.svg)

| 공통점 | 설명 |
| --- | --- |
| 메시지 큐 | `ExEmitMessage()`는 양쪽 모두 libex2 내부 큐(`exMsgList`)에 넣고 `exWatchDisp`를 깨웁니다. |
| 모달 루프 | `beginModal()`, `runModal()`, `endModal()`을 같은 이름과 인자로 씁니다. |

| 항목 | Linux | Windows |
| --- | --- | --- |
| GUI 루프의 대기 | X11 연결이나 입력 장치의 fd를 다른 입출력과 함께 감시합니다. | `MsgWaitForMultipleObjectsEx()`로 핸들과 윈도우 메시지를 함께 기다립니다. |
| [`dispatch()`](../../../libex2/exwatch.cpp)의 메시지 처리 | `ExPeekMessage()`로 내부 큐의 메시지를 꺼냅니다. | 내부 큐의 `ExMsg`를 꺼내고 `PeekMessageW()`로 Windows 메시지 큐도 확인합니다. |
| `PostMessage` | libex2가 제공하는 호환 함수 (내부 큐에 넣고 깨움) | Win32 API 그대로 (윈도우의 Win32 메시지 큐) |
| GUI 입력 경로 | X11 또는 장치 입력을 `ExMsg`로 변환합니다. | `DispatchMessageW()`가 윈도우 프로시저를 호출합니다. |

등록 수, 시간 해상도와 `ExEvent`의 차이는 [Linux와 Windows의 차이](libec2-03.md#5-linux와-windows의-차이)에서 확인하면 됩니다.

> Windows에서는 GUI 스레드의 워치 잠금을 유지한 채 내부 큐에서 좌표와 취소 표시를 포함한 `ExMsg`를 꺼냅니다. 내부 큐가 비었거나 여덟 번째 처리 차례가 되면 `PeekMessageW()`로 Windows 메시지를 확인합니다.

## 4. 작업 스레드에서 GUI에 알리기

| 방법 | 쓰는 경우 |
| --- | --- |
| `ExPostMessage(msg, life)` | 윈도우나 위젯에 결과를 알릴 때. 대상의 수명이 끝났으면 전달하지 않음 |
| `ExEmitMessage()`, `ExEmitPtrMsg()` | `exWatchDisp`가 가리키는 Watch에 메시지를 발행할 때 |
| `exWatchDisp->post(callback, payload)` | GUI 스레드에서 실행할 콜백과 데이터 주소를 넘길 때 |

GUI 스레드에서 작업 스레드의 데이터를 읽을 때는 작업 스레드의 워치를 `enter()`로 잠급니다. 작업 스레드는 GUI 스레드의 워치를 직접 잠그지 않고 앞에서 설명한 방법으로 알림을 보냅니다. [교착 상태 피하기](libec2-04.md#5-교착-상태-피하기)에서 잠금 순서를, [메시지 게시](libex2-01.md#10-메시지-exmsg-exemitmessage)와 [스레드 간 전달](libex2-02.md#89-스레드-간-전달)에서 수명 토큰을 넘기는 방법과 대기 중에 수명이 끝난 명령의 처리 결과를 확인하면 됩니다.

GUI 앱에서 입력과 화면 갱신을 두 스레드로 나누는 예는 [appdemo의 스레드별 역할](appdemo-02.md#2-스레드별-역할)과 [플랫폼별 감시 대상](appdemo-02.md#4-플랫폼별-감시-대상)에서 확인하면 됩니다.

## 5. 주의할 점

| 항목 | 내용 |
| --- | --- |
| 루프 진입 전 잠금 | `process()`나 `ExMainLoop()`를 직접 호출할 때는 그 Watch를 먼저 잠급니다. `ExApp::runGui()`는 Main Watch의 잠금을 풀고 호출합니다. GUI 진입 함수에서는 GUI 스레드의 Watch가 이미 잠겨 있습니다. |
| `exWatchLast` | `ExApp::runGui()` 실행 중에는 GUI 스레드의 Watch를 가리킵니다. 메인 스레드에서 실행할 타이머는 `ExTimer::init(exWatchMain, …)`처럼 대상을 명시해주세요. |

fd와 핸들의 재등록, 등록 한도와 종료 순서는 [libec2-03의 주의할 점](libec2-03.md#7-주의할-점과-알려진-문제)에서 확인하면 됩니다.

## 마치며

GUI 루프는 기본 루프에 메시지 처리와 화면 갱신을 더한 구조입니다. 작업 스레드가 메시지나 `post()`로 결과를 전달하면 위젯 갱신을 GUI 스레드 한 곳에서 처리할 수 있습니다.

다음 글에서는 바뀐 영역만 골라 그리는 `ExRender`를 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/exwatch.h`, `exwatch.cpp`, `exwatch_w32.cpp`, `exevent.cpp`, `exthread.cpp`)
- [[libec2-03] ExWatch 이벤트 루프와 플랫폼별 대기](libec2-03.md)
- [[libec2-04] ExTimer와 ExEvent로 작업 스레드 연결하기](libec2-04.md)
- [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)
- [[appdemo-02] 두 스레드의 시작과 종료](appdemo-02.md)
- [[libex2-02] ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교](libex2-02.md)
- 라이선스: GPL-2.0+
