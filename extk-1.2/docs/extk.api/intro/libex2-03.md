# [libex2-03] ExWatch의 Windows와 Linux 이벤트 루프 및 동기화

[English](en/libex2-03.md)

[전체 목록](README.md) · 게시글 11 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=11) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-02.html) · [이전 글](libex2-02.md) · [다음 글](libex2-04.md)

## 개요

`ExApp::runGui()`로 GUI 스레드를 시작하면 Main Watch는 메인 스레드에서 공통 입출력과 타이머를 처리합니다. GUI 스레드의 `ExWatch`는 윈도우 메시지와 화면 갱신을 맡고, 이 워치에 등록한 타이머와 입출력도 처리합니다. 이 글에서는 두 루프의 차이, Windows와 Linux의 입력 경로, 작업 스레드의 결과를 GUI에 전달하는 방법을 살펴봅니다.

GUI 앱과 콘솔 앱은 기본 루프, 잠금 방식, 감시 대상 등록과 플랫폼별 대기 방식을 공유합니다. 이 공통 동작은 [ExWatch 이벤트 루프와 플랫폼별 대기](libec2-03.md)에서, 작업 스레드 예제는 [ExTimer와 ExEvCnt로 작업 스레드 연결하기](libec2-04.md)에서 확인하면 됩니다.

**핵심 요약**

- GUI 루프는 메시지, 타이머, 화면 갱신, 대기와 I/O를 차례로 처리하고 대기하는 동안에만 잠금을 풉니다.
- Windows의 GUI 루프는 핸들과 윈도우 메시지를 함께 기다립니다. Linux에서는 X 연결이나 입력 장치의 파일 디스크립터를 감시해 입력을 메시지로 바꿉니다.
- 작업 스레드는 위젯을 직접 바꾸지 않고 `ExPostMessage()`로 GUI 스레드에 결과를 알립니다.

**목차**

1. [기본 루프와 GUI 루프](#1-기본-루프와-gui-루프)
2. [GUI 루프에서 쓰는 API](#2-gui-루프에서-쓰는-api)
3. [Windows와 Linux 비교](#3-windows와-linux-비교)
4. [작업 스레드에서 GUI에 알리기](#4-작업-스레드에서-gui에-알리기)
5. [주의할 점](#5-주의할-점)

## 1. 기본 루프와 GUI 루프

![기본 루프는 타이머부터, GUI 루프는 메시지부터 처리하고, 두 루프 모두 대기할 때 잠금을 풀고 I/O 콜백 전에 다시 잠급니다.](img/libex2-03-01-watch-loop.svg)

[기본 루프 `process()`](libec2-03.md#3-기본-루프)는 타이머와 입출력을 처리합니다. [GUI 루프](../../../libex2/extk/exmodal.cpp)는 `ExMainLoop()` → `guiloop()` → `beginModal()` → `runModal()` 순으로 진입합니다. 매 주기에는 **메시지 처리**(`dispatch()`) → **타이머 실행** → **화면 갱신과 정리**(`mainWnd->flush()`, `ExApp::collect()`) → **대기와 I/O 처리** 순으로 진행합니다. 윈도우가 없으면 화면 갱신 단계를 건너뜁니다.

한 주기에는 메시지를 최대 64개, 이어서 만료된 타이머를 최대 64개 처리합니다. `dispatch()`가 메시지 처리 한도에 이르면 워치를 다시 깨웁니다. 중첩 루프가 깨우기 신호를 먼저 소비해도 내부 큐에 메시지가 남아 있으면 대기 시간을 0으로 둡니다. 큐가 비었으면 그리기 직후 [`TimerSet::waitAt()`](../../../libex2/excu/extimer.cpp)으로 대기 시간을 다시 계산합니다. 타이머가 이미 만료됐으면 준비된 입출력만 처리하고 다음 주기로 넘어갑니다.

모달 루프를 여는 콜백은 대화상자가 닫힐 때까지 기다립니다. 그동안 같은 GUI 스레드가 다음 입력을 처리하고 화면을 갱신하므로 첫 콜백이 끝나기 전에 다른 콜백이 실행될 수 있습니다. [모달 제어 타입](../../../libex2/extk/exmodal.h)과 `ExWatch`의 모달 상태는 GUI 빌드에만 포함됩니다.

## 2. GUI 루프에서 쓰는 API

| API | 설명 |
| --- | --- |
| `uint32 guiloop(hook)` | [ExMainLoop()](../../../libex2/extk/exapp.cpp)가 `exWatchDisp`에서 호출하는 GUI 루프 |
| `beginModal(ctrl)` | 호출마다 새 지역 `ExModalCtrl`을 등록하고 응답용 `ExModalHandle`을 반환합니다. 등록에 실패하면 빈 핸들을 반환합니다. |
| `runModal(ctrl)` | 등록한 스레드에서 루프를 실행하고 종료 사유와 값을 `ExModalResult`로 반환합니다. |
| `endModal(handle, value)` / `cancelModal(handle)` | 다른 스레드에서도 호출할 수 있습니다. 같은 핸들에 처음 접수한 응답이나 취소만 유효합니다. |

[ExDialog::exec()](../../../libex2/exux/exdialog.cpp)는 대화상자를 표시하기 전에 `beginModal()`을 호출합니다. GUI 스레드의 입력 처리기에서 `dialog.exec(*exWatchDisp)`를 호출하면 대화상자 안에서 다시 대화상자를 열 수 있습니다. 바깥쪽 루프의 응답이 먼저 도착해도 `runModal()`은 가장 안쪽부터 복귀합니다.

[`modalDepth()`](../../../libex2/excu/exwatch.h)는 `ExMainLoop()`가 시작한 루프도 깊이에 포함합니다. 기본 한도는 8입니다. 중첩 루프 없이 결과를 받으려면 [`ExDialog::open()`](../../../libex2/exux/exdialog.h)에 완료 콜백을 전달합니다.

### 전역 포인터

| 이름 | 값 |
| --- | --- |
| `exWatchMain` | `ExApp::init()` / `ExInitProcess()`에 넘긴 Main Watch |
| `exWatchDisp` | GUI 메시지를 처리할 워치입니다. 초기화 직후에는 Main Watch를, `ExApp::runGui()` 실행 중에는 GUI 스레드의 워치를 가리킵니다. |
| `exWatchLast` | `ExTimer::init(nullptr, …)`의 기본 대상입니다. 초기화 직후에는 Main Watch를 가리키고, `runGui()`가 GUI 스레드를 시작할 때 `exWatchDisp`와 함께 바뀝니다. |

GUI 진입 함수가 반환하면 [`ExApp::runGui()`](../../../libex2/extk/exapp.cpp)는 Main Watch에 종료를 요청합니다. 메인 스레드는 Main Watch의 잠금을 풀고 GUI 스레드가 끝날 때까지 기다린 뒤 `exMsgList`를 비웁니다. `exWatchDisp`는 Main Watch로, `exWatchLast`는 호출 전 값으로 돌아갑니다.

## 3. Windows와 Linux 비교

![Linux는 일반 fd와 내부 timerfd·evWake를, Windows는 HANDLE을 기다립니다. Windows의 GUI 루프는 윈도우 메시지도 기다립니다. 등록한 I/O 콜백은 ExCallback 형식을 사용합니다.](img/libex2-03-02-wait-sources.svg)

| 공통점 | 설명 |
| --- | --- |
| 메시지 큐 | `ExEmitMessage()`는 두 환경 모두 `exMsgList`에 값을 복사합니다. 큐를 비울 때까지 후속 게시는 알림을 공유합니다. |
| 모달 루프 | `beginModal()`, `runModal()`, `endModal()`을 같은 이름과 인자로 씁니다. |

| 항목 | Linux | Windows |
| --- | --- | --- |
| GUI 루프의 대기 | X11 연결이나 입력 장치의 fd를 다른 입출력과 함께 감시합니다. | `MsgWaitForMultipleObjectsEx()`로 핸들과 윈도우 메시지를 함께 기다립니다. |
| [`dispatch()`](../../../libex2/extk/exmodal.cpp)의 메시지 처리 | `ExPeekMessage()`로 내부 큐의 메시지를 꺼냅니다. | 내부 큐의 `ExMsg`를 꺼내고 `PeekMessageW()`로 Windows 메시지 큐도 확인합니다. |
| `PostMessage` | libex2가 제공하는 호환 함수 (내부 큐에 넣고 깨움) | Win32 API 그대로 (윈도우의 Win32 메시지 큐) |
| GUI 입력 경로 | X11 또는 장치 입력을 `ExMsg`로 변환합니다. | `DispatchMessageW()`가 윈도우 프로시저를 호출합니다. |

등록 수, 시간 해상도와 `ExEvCnt`의 차이는 [Linux와 Windows의 차이](libec2-03.md#5-linux와-windows의-차이)에서 확인하면 됩니다.

> Windows에서는 GUI 스레드의 워치 잠금을 유지한 채 내부 큐에서 좌표와 취소 표시를 포함한 `ExMsg`를 꺼냅니다. 내부 큐가 비었거나 여덟 번째 처리 차례가 되면 `PeekMessageW()`로 Windows 메시지를 확인합니다.

## 4. 작업 스레드에서 GUI에 알리기

| 방법 | 쓰는 경우 |
| --- | --- |
| `ExPostMessage(msg, life)` | 윈도우나 위젯에 결과를 알릴 때. 대상의 수명이 끝났으면 전달하지 않음 |
| `ExEmitMessage()`, `ExEmitPtrMsg()` | 내부 큐에 일반 메시지 또는 좌표를 포함한 포인터 입력을 보낼 때 |
| `exWatchDisp->post(callback, payload)` | GUI 스레드에서 실행할 콜백과 데이터 주소를 넘길 때 |

[ExMsgFifo](../../../libex2/extk/exmessage.h)는 `ExMsg`를 복사하는 256칸짜리 큐입니다. `data`가 가리키는 객체는 복사하지 않습니다. `ExPostMessage(msg, life)`는 게시할 때 수명 토큰이 만료됐으면 `false`를 반환하고, 대기 중에 만료됐으면 메시지를 꺼낼 때 건너뜁니다.

[`ExWatch::post()`](libec2-03.md#4-api-정리)는 워치마다 따로 둔 큐에 콜백과 데이터의 **주소**를 넣습니다. 기본 용량은 64칸입니다. GUI 스레드가 `callback(exWatchDisp, payload)` 호출을 마칠 때까지 두 객체를 유지해주세요. [`runModal()`](../../../libex2/extk/exmodal.cpp)은 루프에 진입할 때 `drainPosts()`로 대기 중인 작업을 확인합니다. 게시한 콜백에서 중첩 루프를 열어도 같은 묶음의 나머지 작업을 처리할 수 있습니다.

작업 스레드의 워치가 보호하는 데이터를 읽을 때는 그 워치의 `enter()`로 잠금을 얻고 읽은 뒤 `leave()`로 풉니다. 작업 스레드는 GUI 스레드의 워치를 직접 잠그지 않고 앞에서 설명한 방법으로 알림을 보냅니다. [교착 상태 피하기](libec2-04.md#5-교착-상태-피하기)에서 잠금 순서를, [메시지 게시](libex2-01.md#10-메시지-exmsg-exemitmessage)와 [스레드 간 전달](libex2-02.md#89-스레드-간-전달)에서 수명 토큰을 넘기는 방법과 대기 중에 수명이 끝난 명령의 처리 결과를 확인하면 됩니다.

Linux의 [appdemo](appdemo-02.md#2-스레드별-역할)에서는 Main Watch가 표준 입력과 명령 FIFO를 맡습니다. GUI 스레드는 [X11 또는 터치 입력](appdemo-02.md#4-플랫폼별-감시-대상)과 화면 갱신을 함께 처리합니다.

## 5. 주의할 점

| 항목 | 내용 |
| --- | --- |
| 루프 진입 전 잠금 | `process()`나 `ExMainLoop()`를 직접 호출할 때는 그 워치를 먼저 잠급니다. [ExApp::runGui()](../../../libex2/extk/exapp.cpp)를 호출할 때 Main Watch의 잠금을 잡고 있으면 `EXIT_FAILURE`를 반환합니다. GUI 진입 함수에서는 GUI 스레드의 워치가 이미 잠겨 있습니다. |
| 모달 루프의 실행 스레드 | `exWatchDisp`가 지정되면 GUI 스레드의 워치만 모달 루프에 진입할 수 있습니다. 단일 스레드 GUI에서도 다른 워치의 `beginModal()`은 빈 핸들을 반환합니다. 다른 스레드에서는 `post()`로 열기를 요청합니다. |
| `exWatchLast` | `ExApp::runGui()` 실행 중에는 GUI 스레드의 워치를 가리킵니다. 메인 스레드에서 실행할 타이머는 `ExTimer::init(exWatchMain, …)`처럼 대상을 명시해주세요. |

fd와 핸들의 재등록, 등록 한도와 종료 순서는 [libec2-03의 주의할 점](libec2-03.md#7-주의할-점과-알려진-문제)에서 확인하면 됩니다.

## 마치며

GUI 루프는 기본 루프에 메시지 처리와 화면 갱신을 더한 구조입니다. 작업 스레드가 메시지나 `post()`로 결과를 전달하면 위젯 갱신을 GUI 스레드 한 곳에서 처리할 수 있습니다.

다음 글에서는 바뀐 영역만 골라 그리는 `ExRender`를 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- [ExWatch](../../../libex2/excu/exwatch.h) · [모달 제어 타입](../../../libex2/extk/exmodal.h) · [GUI 루프](../../../libex2/extk/exmodal.cpp) · [메시지 큐](../../../libex2/extk/exmessage.cpp)
- [[libec2-03] ExWatch 이벤트 루프와 플랫폼별 대기](libec2-03.md)
- [[libec2-04] ExTimer와 ExEvCnt로 작업 스레드 연결하기](libec2-04.md)
- [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md)
- [[appdemo-02] 두 스레드의 시작과 종료](appdemo-02.md)
- [[libex2-02] ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교](libex2-02.md)
- 라이선스: MPL-2.0
