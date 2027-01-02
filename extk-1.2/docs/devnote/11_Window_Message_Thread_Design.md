# 윈도우 메시지 처리를 위한 스레드 설계

[English](en/11_Window_Message_Thread_Design.md)

[개발 노트 목록](README.md) · [12. 모달 대화상자의 중첩 루프 보강과 완료 처리](12_Sync_Popup_Nested_Loop_Design.md) · [ExWatch API](../refdoc/ko/api/ExWatch.md) · [ExThread API](../refdoc/ko/api/ExThread.md) · [22편 · 통합 설계](22_Integrated_Design.md)

2026-12-24 설계 검토 · 2026-12-27 구현 반영 · [현재 구조와 시험 결과](#4-적용한-구조) · [애니메이션 갱신](#5-애니메이션-갱신) · [실행 구조 도식](#61-시작부터-종료까지) · [두 데모의 실행 순서와 잠금](#6-두-데모의-실행-순서와-잠금)

> **설계 이력** · 1~3장은 `534132c`에서 검토한 대안입니다. 당시 Main Watch가 맡았던 GUI 처리는 현재 `exWatchDisp`가 맡습니다. 이 글은 Windows에서 메시지 처리와 대기를 분리하는 방안을 비교한 기록입니다. 본문의 `ExModalBlock()`과 `ExModalUnblock()`은 시험 당시의 함수입니다. 현재 구현은 [ExWatch 모달 API](../refdoc/ko/api/ExWatch.md#beginmodal)에서 확인하면 됩니다.

1~3장의 시험 코드와 패치, 실행 기록은 임시 디렉터리 `wip/main-watch/`에 두었다가 삭제했습니다. 본문의 시험 결과는 삭제 전에 기록한 값입니다.

---
## 1. 원인

시험 당시 Windows에서 윈도우 테두리를 잡고 움직이지 않으면 화면 메시지는 계속 오가도 Main Watch의 타이머와 I/O 콜백은 조작이 끝날 때까지 늦어질 수 있습니다.

[Main Watch의 반복문](../../libex2/extk/exmodal.cpp#L157-L201)은 메시지 처리 → 타이머 호출 → 화면 출력과 자원 회수 → I/O 대기 순으로 진행합니다. Windows의 [메시지 처리](../../libex2/extk/exmodal.cpp#L18-L69)는 한 차례에 최대 64건을 처리합니다. 여덟 번째마다 네이티브 메시지를 먼저 확인하고, 네이티브 큐가 비어 있으면 그 차례에도 내부 메시지를 처리합니다. `DispatchMessageW()`에서 [`DefWindowProcW()`](../../libex2/extk/exwproc.cpp#L386-L395)가 [이동·크기 조절 루프](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-entersizemove)에 들어가면 메인 스레드는 첫 단계에서 빠져나오지 못합니다. [`MsgWaitForMultipleObjectsEx()`](../../libex2/excu/exwatch_w32.cpp#L126-L185)에 도달하지 않으므로 대기 시간을 줄이거나 `evWake`를 설정해도 다음 단계는 실행되지 않습니다.

모달 대화상자가 Main Watch를 중첩해 실행할 때의 문제는 [12. 모달 대화상자의 중첩 루프 보강과 완료 처리](12_Sync_Popup_Nested_Loop_Design.md)에서 다룹니다.

---
## 2. 검토안

### 2.1. 검토 전제와 비교 기준

`libex2`는 기존 API와 문서화된 동작을 유지한다는 전제로 검토했습니다. 비교 기준은 콜백 실행 스레드와 순서, 유휴 시 폴링 비용, 기존 앱의 수정 범위입니다. 실험 패치는 시험용 복사본에만 적용했습니다.

### 2.2. 환경별 재현과 입력 처리

| 환경 | 조작과 관찰 결과 | 공통 처리로 넘기기 전 확인할 사항 |
| --- | --- | --- |
| Windows | Wine 10.0에서 자식 윈도우에 `SC_SIZE`를 보내 약 1.2초간 유지했습니다. 기준 루프 5회 모두 조절 중 50 ms 주기 작업과 I/O 처리가 0건이었습니다. | [윈도우 프로시저](../../libex2/extk/exwproc.cpp#L413-L543)의 생성·파괴와 캡처 해제 처리, 원래 폭의 `WPARAM`, 즉시 돌려줘야 하는 `LRESULT`는 그대로 둡니다. 모든 메시지를 내부 큐로 넘기면 동기 응답이 달라집니다. |
| Linux X11 | 이동·크기 조절은 Openbox가 별도 프로세스에서 추적합니다. Xvfb와 Openbox 시험에서 이동 5회와 크기 조절 5회 모두 버튼을 놓기 전에 시계가 바뀌었습니다. | 같은 Display의 이벤트 큐는 한 곳에서 읽습니다. 대기 전에 [Xlib에 남은 입력](../../appdemo2/src/watch.cpp#L300-L307)을 확인하고 입력기와 앱 필터의 처리 순서를 지킵니다. 시험은 최악의 지연 시간을 측정하지 않았습니다. |
| Linux fb0 | 전체 화면 윈도우 하나만 쓰므로 사용자가 크기를 조절하는 경우는 설계에서 제외했습니다. | [생성 시 최초 크기 통지](../../libex2/extk/exwindow.cpp#L418-L451)는 유지합니다. 호스트 시험과 실제 보드의 화면 출력·터치 확인을 구분합니다. |

캡처 상실과 [터치 입력 유실](../../appdemo2/src/watch.cpp#L317-L327)은 취소로 처리해 버튼이 눌린 것으로 처리되지 않게 합니다. 휠 좌표와 이동량, 단축키, 확정 문자열은 플랫폼과 관계없이 앱에 같은 의미로 전달합니다. 네이티브 값의 해석은 [Windows의 휠 변환](../../appdemo2/src/view/wndmain.cpp#L409-L436)과 [X11의 키·휠 처리](../../appdemo2/src/watch.cpp#L144-L178)처럼 플랫폼별 코드에 남깁니다.

### 2.3. Windows 조작 단계별 차이

| 상황 | 검토한 처리와 한계 |
| --- | --- |
| 제목 표시줄을 누른 직후 | `WM_ENTERSIZEMOVE` 이전의 드래그 판정 구간은 진입 후에 켜는 보조 대기로 다룰 수 없습니다. [Chromium의 기본 처리 지연][cap]과 [winit의 입력 처리 변경][ws]을 검토했습니다. 드래그를 직접 추적하려면 더블클릭·제목 버튼·스냅·캡처 동작까지 다시 검증해야 합니다. |
| 테두리를 잡고 정지 | 위치 변경이 없으므로 `WM_WINDOWPOSCHANGED`만으로 타이머나 I/O를 처리할 수 없습니다. 두 루프를 한 스레드에서 실행한다면 타이머 만료나 I/O 준비 시점에 Windows가 메인 스레드로 전달할 수 있는 알림이 필요합니다. |
| 연속 이동·크기 조절 | [GTK의 위치 변경 직후 처리][gtkFast]는 움직이는 동안의 화면 갱신을 보완합니다. 이 방식을 쓰면 한 번에 처리할 작업량을 제한하고 같은 호출의 재진입을 막아야 합니다. |
| 시스템 메뉴에서 이동으로 전환, Esc, 캡처 상실 | [GTK의 모달 상태 관리][gtkEnter]처럼 진입 이유와 종료 순서를 구분합니다. 메뉴가 닫혀도 이동이 계속되면 감시를 먼저 해제하지 않습니다. |
| 파일 선택기·기본 대화상자, 장시간 사용자 콜백 | 이동·크기 조절 알림이 오지 않거나 메인 스레드가 메시지를 받지 못할 수 있습니다. 이 구간에서는 UI 응답과, UI와 무관하게 I/O를 받아야 하는 요구를 나눠 판단합니다. |

[SDL의 갱신 경로][sdlit]는 OS 메시지를 다시 가져오지 않고 콜백만 진행하고, [Godot의 반복 처리][godot]는 이미 실행 중인 반복에 다시 들어가지 않습니다. EXTK도 알림을 받았을 때 이벤트 루프 전체를 다시 돌리는 경우와 준비된 작업만 처리하는 경우를 나눠 검토했습니다.

### 2.4. 대기 방식과 측정 결과

[2022년 구현][fix]과 [2026년 분리안][two]은 메시지 처리와 Watch 대기를 분리했고, 그때 `ExModalBlock()`은 미완성이었습니다. 이후 [루프 통합][one]과 [모달 처리 공유][nested]를 거쳐 지금처럼 [가장 안쪽 한 건만 해제][lifo]하는 구조가 됐습니다. 모달 구현이 복잡해서 스레드 분리를 중단했다는 설명은 기록이 아닌 추정입니다.

| 방식 | 이점과 비용 |
| --- | --- |
| 메인은 기존 루프 유지, 조절 중 보조 스레드는 대기만 담당 | [Electron의 대기와 실행 분리][elwait] 및 [메인 스레드 처리][el], [Chromium의 중첩 루프 알림][wake]을 참고했습니다. 콜백 실행 스레드를 그대로 두고 준비된 시점에만 메인 스레드를 깨울 수 있습니다. 대신 핸들 인계와 기본 처리 중의 재진입을 관리해야 합니다. |
| 메인은 기존 루프 유지, 보조 스레드는 항상 대기만 담당 | [대기를 항상 보조 스레드에 두는 안](#211-대기를-항상-보조-스레드에-두는-안)에서 시험했습니다. 조작의 시작과 끝에 핸들을 인계하지 않고, OS 모달 루프와 중첩 모달 루프에서도 같은 경로로 타이머와 I/O를 처리합니다. 대신 이벤트마다 스레드 간 메시지 1건이 듭니다. |
| Main Watch가 이벤트를 처리하고 별도 Window Thread가 윈도우와 메시지 루프를 소유 | Main Watch의 타이머·I/O가 Windows의 기본 처리와 독립적으로 진행됩니다. 윈도우 프로시저가 즉시 답할 일과 앱이 나중에 처리할 일을 구분하고 표시할 프레임의 수명을 관리해야 합니다. |
| 별도 스레드가 파이프 읽기까지 처리 | [Qt의 연속 읽기][qpipe]처럼 UI가 지연돼도 수신을 계속할 수 있습니다. 버퍼 상한, 포화 시 중지와 재개, 취소 완료까지의 소유권을 별도로 정해야 합니다. |

**적합 판정 사유** — 표의 방식은 모두 기본 프로시저 밖에 대기 주체를 두므로 메인 스레드가 이동·크기 조절 루프에 머물러도 준비 상태를 알 수 있습니다. 주기적으로 상태를 확인하지 않고 준비된 시점에만 메인 스레드를 깨우며, 타이머와 I/O 콜백은 지금처럼 Main Watch에서 실행합니다.

- 독립 Win32 시험에서는 Wine 10.0에서 보조 스레드에 대기를 맡겨 5회 시험했습니다. 매회 약 1.2초 동안 50 ms 주기 작업을 24회 처리했습니다. 폴링은 0회, UI 알림은 25~27회였습니다. 호출 횟수만 비교했고 CPU 사용률은 측정하지 않았습니다. 재현 스크립트는 따로 없으며, `user32`를 링크한 C++17 콘솔 프로그램을 Wine 10.0에서 실행한 기록입니다. 조절 중에만 대기를 위임하는 방식을 코어에 통합한 시험은 아직 없습니다.

### 2.5. Window Thread 분리 시험

**비클라이언트 영역의 이동·크기 조절 중에도 Main Watch는 계속 실행됐습니다. 다만 모든 윈도우 메시지를 Main Watch에 비동기로 넘겨 기존 동작을 보장할 수는 없습니다.** 시험에서 윈도우 프로시저의 호출 기록은 모두 전달됐습니다. OS에 게시한 입력 중 일부는 프로시저까지 오지 않았고, 호출자가 즉시 받아야 하는 결과는 복사본으로 돌려줄 수 없었습니다.

[윈도우 클래스](../../libex2/extk/exwindow.cpp#L768-L789)에 등록한 [`DefWndProc(HWND, …)`](../../libex2/extk/exwproc.cpp#L499-L543)는 [`DispatchMessageW()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-dispatchmessagew)가 **반환되기 전에** 호출됩니다. 시험에서는 이 프로시저가 돌려준 값 73을 바깥 호출에서 확인했습니다. 기본 처리가 필요한 메시지는 프로시저 안에서 `DefWindowProcW()`로 넘깁니다. 이 함수가 [이동·크기 조절 루프](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-entersizemove)를 실행하면 바깥 `GetMessageW()` 루프는 다음 반복으로 넘어가지 못해도 안쪽 루프에서 같은 프로시저를 다시 호출할 수 있습니다. `CreateWindowExW()`가 반환되기 전에도 `WM_NCCREATE`와 `WM_CREATE`가 들어왔습니다. 이들 호출까지 관찰하려면 **등록된 윈도우 프로시저의 진입부**에서 기록해야 합니다.

시험 프로그램은 Main Watch에 `ExMsg`·`ExTimer`·IoMux·중첩 `modalBlock()`을 두고, 일반 스레드 하나가 최상위 윈도우를 만들고 `GetMessageW()` → `TranslateMessage()` → `DispatchMessageW()`를 실행하게 했습니다. Window Thread에서 `WM_SYSCOMMAND`로 크기 조절과 이동을 각각 시작하고 약 800 ms 후 Main Watch에서 Esc를 게시했습니다. 대조군에서는 같은 프로시저가 `Sleep(800)`으로 메시지 처리를 멈췄습니다.

| 시험 조건 | Main Watch에서 매회 실행한 작업 | 프로시저 진입 기록과 Main Watch 수신 결과 |
| --- | --- | --- |
| 크기 조절 3회 | 25 ms 타이머 32회, I/O 1건, 내부 메시지 1건 | 180건을 모두 받았습니다. 크기 조절 중에 들어온 59건 가운데 55건을 조절이 끝나기 전에 읽었습니다. |
| 이동 3회 | 25 ms 타이머 32회, I/O 1건, 내부 메시지 1건 | 162건을 모두 받았습니다. 이동 중에 들어온 48건 가운데 43건을 이동이 끝나기 전에 읽었습니다. |
| Window Thread 정지 3회 | 25 ms 타이머 31~32회, I/O 1건, 내부 메시지 1건 | 147건을 모두 받았습니다. 멈춰 있는 동안 새로 진입한 메시지는 0건이었습니다. |

- **전달 순서와 시점** — 프로시저에 들어올 때마다 메시지 번호와 순번, 필요한 값을 복사해 [`ExPostMessage()`](../../libex2/extk/exmessage.cpp#L209-L217)로 보냈습니다. 이동·크기 조절 6회에서 생성부터 파괴까지 342건의 순번과 종류별 건수가 모두 일치했습니다. `WM_ENTERSIZEMOVE` 처리 후부터 `WM_EXITSIZEMOVE` 진입까지 기록한 107건 중 98건은 종료 표시 전에, 9건은 그 뒤에 Main Watch가 읽었습니다. 107건에는 종료 메시지 6건도 포함됩니다. 진입 기록을 모두 받았다는 결과만으로 조작 중 처리가 모두 끝났다고 볼 수는 없습니다.
- **응답 시간** — 시작 약 100 ms 후에 게시한 `WM_APP + 51`을 Main Watch가 다시 받기까지 이동·크기 조절 중에는 0~3 ms, 정지 대조군에서는 700~702 ms가 걸렸습니다. `GetTickCount64()`의 측정값입니다. 9회 모두 250~252 ms에 안쪽 모달 해제를 요청했고, Window Thread의 조작이나 정지가 끝나기 전에 호출자가 복귀했습니다. I/O는 Window Thread가 시작 시 한 번 설정한 자동 리셋 이벤트입니다.
- **프로시저에 오지 않는 메시지** — 이동·크기 조절 6회 모두 `PostMessageW()`로 게시한 F8과 Esc의 `WM_KEYDOWN`은 프로시저에 오지 않았습니다. F8의 `WM_KEYUP`은 6회 모두 도착했습니다. 정지 대조군에서는 정지가 풀린 뒤 F8의 `WM_KEYDOWN`과 `WM_KEYUP`이 모두 왔습니다. 이 결과는 Wine에서 합성한 입력에 한정됩니다. [`WM_QUIT`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-quit)은 9회 모두 `GetMessageW()`에서 확인했고 프로시저에는 오지 않았습니다.
- **반환 전에 끝낼 처리** — [`WM_GETMINMAXINFO`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-getminmaxinfo)의 최소 너비를 9로 초기화해 두 번 질의했습니다. 첫 질의에서 Main Watch는 복사된 값 9를 읽고 시험 결과로 317을 기록했습니다. 호출자가 읽은 원본은 9였습니다. 둘째 질의에서 [현재 코드처럼 원본을 갱신](../../libex2/extk/exwproc.cpp#L141-L152)하자 호출자는 317을 받았습니다. 또 Win64의 `WPARAM` 값 `0x1234567887654321`은 [`ExMsg::wParam`](../../libex2/extk/exmessage.h#L234-L253)에 `0x87654321`로 남았습니다. 포인터가 가리키는 데이터의 수명과 인수의 폭을 메시지별로 확인해야 합니다.

실행 기록 9회는 Linux x86-64에서 MinGW-w64와 Wine 10.0, Xvfb를 사용해 얻었습니다. `extk-1.2/`에서 `bash wip/main-watch/window_thread.sh .`로 실행했습니다. [기존 IoMux의 `WaitForMultipleObjects()` 분기](../../libex2/excu/exwatch_w32.cpp#L126-L185)를 켜고 임시 복사본의 `dispatch()`에서 네이티브 큐 조회를 뺐습니다. 실제 클래스 등록 코드와 Win32용 `DefWndProc`를 사용했고 위젯 콜백과 렌더링은 시험 코드로 대체했습니다. `SetWindowPos()`와 `UpdateWindow()`로 유도한 `WM_SIZE`·`WM_PAINT`의 진입도 확인했습니다. Windows 실기에서의 마우스 조작, 화면 표시, 부하가 큰 상황의 무손실 전달은 검증 범위에 포함되지 않습니다.

새 Wine 환경에서 같은 시험을 반복한 기록에서도 이동·크기 조절 6회 동안 매회 타이머 32회, I/O 1건, 내부 메시지 1건을 처리했습니다. 전체 호출 기록은 324건으로 달라졌고 모두 순서대로 도착했습니다. 프로시저 호출 횟수 자체는 고정값이 아니므로 실행마다 그때의 호출과 수신을 대조합니다.

### 2.6. 메시지별 처리 위치와 잠금 범위

**반환 전에 Windows가 받아야 하는 값은 Window Thread에서 결정합니다. 위젯과 앱의 후속 처리는 Main Watch에 보냅니다.** 한 메시지에도 이 두 단계가 함께 있을 수 있습니다. Window Thread가 Main Watch와 공유하는 데이터를 직접 읽거나 바꿔야 할 때만 [`exWatchDisp->enter()`와 `leave()`](../../libex2/excu/exwatch.h#L392-L393)로 그 구간을 보호합니다. 아래 표는 스레드를 분리했을 때의 설계안입니다.

| 메시지 | Window Thread에서 즉시 처리 | `enter()`·`leave()`로 보호할 부분 | Main Watch에 전달할 내용 |
| --- | --- | --- | --- |
| `WM_SIZE`·`WM_MOVE` | 바뀐 크기와 위치, 최소화 여부를 복사합니다. | 값만 전달할 때는 잠금이 필요 없습니다. | [캔버스 크기와 레이아웃을 조정](../../libex2/extk/exwproc.cpp#L162-L187)하고 다시 그립니다. |
| `WM_MOUSEMOVE`·버튼·휠 | [좌표와 휠 이동량](../../libex2/exux/exhost_w32.cpp#L112-L135)을 변환하고 필요한 시점에 `SetCapture()`·`ReleaseCapture()`를 호출합니다. | OS 캡처와 좌표 변환에는 없습니다. | 좌표·버튼·시각을 순서대로 보냅니다. [대상 위젯과 누름 상태, 반복 타이머](../../libex2/extk/exwproc.cpp#L188-L276)는 Main Watch가 관리합니다. |
| `WM_CAPTURECHANGED`·`WM_CANCELMODE`·포커스 상실 | 캡처·포커스가 바뀐 사실을 기록하고 필요한 OS 처리를 마칩니다. | [기존 `getPressed()`](../../libex2/extk/exwproc.cpp#L526-L536) 조회를 제거합니다. 앞선 누름이 아직 큐에 있으면 잠가도 상태가 오래된 값입니다. | 앞선 누름·뗌과 같은 큐에 넣고 남은 누름만 [클릭 없이 취소](../../libex2/extk/exwproc.cpp#L296-L328)합니다. |
| `WM_KEYDOWN`·`WM_KEYUP`·`WM_CHAR` | 키와 수식 키 상태, 문자와 반복 정보를 복사합니다. 시스템 키의 기본 처리는 여기서 결정합니다. | 복사에 필요하지 않습니다. | [단축키·모달 입력·위젯 포커스](../../appdemo2/src/view/wndmain.cpp#L470-L552)와 키 반복 상태를 처리합니다. |
| `WM_IME_SETCONTEXT`·`WM_IME_COMPOSITION` | [표시 플래그를 수정하고 입력기에서 문자열을 복사](../../libex2/exux/extextinput.cpp#L448-L521)합니다. 확정 문자열을 처리한 뒤에는 기본 프로시저가 같은 문자열을 다시 입력하지 않도록 합니다. | 입력 대상의 세대 번호나 커서 위치를 공유할 때 그 값만 읽습니다. | 확정·조합 문자열과 커서 위치를 넘깁니다. 확정 콜백 후 입력 대상이 그대로인지 다시 확인합니다. |
| [`WM_NCHITTEST`](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-nchittest)·`WM_GETMINMAXINFO`·[`WM_SIZING`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-sizing) | 판정값을 반환하거나 원본 구조체를 갱신합니다. 기본 테두리 판정은 OS에 맡깁니다. | 사용자 지정 영역·가변 제한값을 공유할 때 그 값만 복사합니다. [코어 상수](../../libex2/extk/exwproc.cpp#L16-L17)와 [ExHost의 고정값](../../libex2/exux/exhost_w32.cpp#L151-L156)에는 필요하지 않습니다. | 필요하면 판정 결과나 확정된 크기만 알립니다. 원본 포인터는 넘기지 않습니다. |
| `WM_NCLBUTTONDOWN`·[`WM_SYSCOMMAND`](https://learn.microsoft.com/en-us/windows/win32/menurc/wm-syscommand)·[`WM_WINDOWPOSCHANGED`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-windowposchanged) | 기본 동작과 이동·크기 조절은 `DefWindowProcW()`에 맡깁니다. 위치 변경의 기본 처리를 생략하면 `WM_SIZE`·`WM_MOVE`가 생기지 않을 수 있습니다. | **기본 프로시저를 호출하기 전에 잠금을 모두 풉니다.** | 필요하면 `WM_ENTERSIZEMOVE`·`WM_EXITSIZEMOVE`와 변경 결과를 알립니다. |
| [`WM_PAINT`](https://learn.microsoft.com/en-us/windows/win32/gdi/wm-paint)·`WM_ERASEBKGND` | `BeginPaint()`·완료 프레임 출력·`EndPaint()`를 실행합니다. 배경을 지웠는지도 즉시 답합니다. | 완료 프레임의 참조와 크기를 확보합니다. 잠금을 푼 뒤에도 출력이 끝날 때까지 픽셀의 수명과 내용을 보장합니다. | 필요한 갱신 영역을 보냅니다. [첫 프레임 렌더링](../../appdemo2/src/lcdout.cpp#L137-L141)도 Main Watch에 둡니다. |
| [`WM_CLOSE`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-close) | 종료 확인이 필요하면 요청을 게시하고 0을 반환해 기본 파괴를 보류합니다. 승인 통지가 오면 소유 스레드가 파괴합니다. | 윈도우별 요청 번호를 소유 스레드에서 관리하면 없습니다. | [닫기 승인 또는 거절](../../libex2/exux/exhost_w32.cpp#L136-L144)을 결정합니다. 이미 닫혔거나 다시 열린 윈도우에는 이전 승인을 적용하지 않습니다. |
| `WM_NCCREATE`·`WM_CREATE`·`WM_DESTROY`·`WM_NCDESTROY` | 생성 성공 여부를 즉시 반환하고 파괴 시 네이티브 연결을 정리합니다. | [기존 공용 매핑](../../libex2/extk/exwproc.cpp#L413-L448)을 유지하면 `HWND` 연결·해제와 세대 변경만 보호합니다. | 생성·파괴 결과를 보냅니다. 위젯 초기화와 회수는 Main Watch에서 처리하고 `WM_QUIT`은 별도로 전달합니다. |
| [`WM_GETTEXT`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-gettext)·`WM_SETTEXT` | 기본 처리에 맡기거나 호출자의 버퍼와 반환값을 즉시 채웁니다. | 윈도우 제목을 Window Thread가 소유하면 없습니다. 공유 문자열을 쓸 때만 내용을 복사합니다. | 필요한 경우 제목 변경 결과만 알립니다. |
| [`WM_COPYDATA`](https://learn.microsoft.com/en-us/windows/win32/dataxchg/wm-copydata) | 반환 전에 데이터를 복사하고 수락 여부를 답합니다. | 독립된 복사본으로 보낼 때는 없습니다. | 수락이 명령 접수를 뜻할 때만 후속 작업을 넘깁니다. 실행 성공까지 요구하면 접수만으로 성공을 반환할 수 없습니다. |
| 앱 전용 `WM_APP + n` | 반환값과 소유권이 정해진 메시지만 분류합니다. 포인터가 있으면 유효할 때 내용을 복사합니다. | 자체 소유 값은 필요 없습니다. 공유 객체를 쓰면 유효성 확인과 수명 확보만 보호합니다. | 비동기 명령은 값으로 전달합니다. 호출자가 처리 결과를 기다리는 명령은 별도 응답 규약이 필요합니다. |

[`WM_NCCALCSIZE`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-nccalcsize)나 [`WM_WINDOWPOSCHANGING`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-windowposchanging)에서 영역이나 위치를 조정할 때도 원본을 반환 전에 갱신합니다. 변경이 끝난 뒤의 통지는 값만 복사해 전달할 수 있습니다.

**잠금으로 해결되지 않는 경우**도 있습니다. [`ExDialog`의 세션 목록](../../libex2/exux/exdialog.cpp#L59-L91)은 `thread_local`이므로 Window Thread에서 잠금을 얻어도 Main Watch의 모달 상태를 볼 수 없습니다. [일반 필터와 핸들러](../../libex2/extk/exwproc.cpp#L469-L479)는 Main Watch에 둡니다. 필터가 원래 호출의 `LRESULT`를 바꾸거나 기본 처리를 취소해야 한다면, 그 판단을 Window Thread 전용 코드로 분리할 수 있는지 먼저 확인합니다.

[`ExPostMessage()`](../../libex2/extk/exmessage.cpp#L209-L217)는 [큐 자체의 잠금](../../libex2/extk/exmessage.h#L280-L322)으로 데이터를 넣고 필요한 경우 Main Watch를 깨웁니다. 게시를 위해 Main Watch 잠금을 따로 얻을 필요는 없습니다. Window Thread는 공유값 복사를 마치면 `leave()`한 뒤 OS 호출이나 게시를 실행합니다. 반대 방향으로도 Main Watch가 잠금을 쥔 채 [`setTitle()`](../../libex2/extk/exwindow.cpp#L289-L324)을 호출하면 [`SetWindowTextW()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowtextw)가 보낸 `WM_SETTEXT`의 처리를 기다릴 수 있습니다. 그 프로시저에서 다시 같은 잠금을 기다리면 양쪽이 멈춥니다.

### 2.7. 잠금 범위에 따른 크기 조절 시험

같은 Wine 환경에서 `SC_SIZE`를 약 800 ms 동안 유지하고 두 방식을 각각 3회 비교했습니다. Main Watch에서 25 ms 타이머를 먼저 시작했습니다. Window Thread가 진입 알림을 게시하고 I/O 이벤트를 설정한 다음 `WM_GETMINMAXINFO`로 최소 너비를 질의했습니다. 대조군에서도 조절이 끝나도록 시험용 스레드가 Esc를 게시했습니다.

- **공유값만 복사한 경우** — 최소 너비를 읽을 때만 잠근 뒤 원본에 317을 썼습니다. 조절 중 타이머가 32~33회 실행됐고 진입 알림은 0 ms, I/O는 0~1 ms에 처리됐습니다.
- **기본 처리 전체를 잠근 경우** — `DefWindowProcW()` 전후로 잠근 상태에서 같은 질의에 317을 반환했습니다. 조절 중 타이머는 0회였습니다. 진입 알림은 803~807 ms, I/O는 803~806 ms 뒤에 처리됐습니다. [재귀 잠금](../../libex2/excu/exthread.cpp#L115-L191)이라 안쪽 질의가 `leave()`해도 바깥 잠금이 남았습니다.

실행 기록 6회는 `extk-1.2/`에서 `bash wip/main-watch/window_thread.sh . locks`로 얻었습니다. 시간은 조절 진입을 기준으로 `GetTickCount64()`로 측정했습니다. 0 ms는 같은 눈금에서 측정됐다는 뜻입니다. 이 시험은 잠금 범위의 영향을 비교합니다. 측정 당시에는 소유자를 일반 `DWORD`로 저장하고 커널 뮤텍스를 얻기 전에 읽어 데이터 경쟁이 생길 수 있었습니다. 현재 [ExMutex](../../libex2/excu/exthread.h#L56-L77)는 [네이티브 재귀 뮤텍스](../../libex2/excu/exthread.cpp#L115-L191)로 진입을 제어하고 소유 여부는 스레드별 식별자와 원자 변수로 확인합니다.

### 2.8. libex2의 API 호환 범위

- 스레드 분리 시험에서는 `ExModalBlock()`과 `ExModalUnblock()`의 원형과 결과 포인터, `ExPostMessage()`의 순서, `ExTimer`와 I/O 콜백의 실행 스레드를 유지했습니다. 이후 모달 전역 함수는 [ExWatch의 모달 API](../refdoc/ko/api/ExWatch.md#beginmodal)로 바뀌었습니다. `ExModalCtrl`의 해제 처리 보강은 12번 글의 [침입형 `ExModalCtrl` 검토](12_Sync_Popup_Nested_Loop_Design.md#35-침입형-exmodalctrl-검토)에서 다룹니다. 새 오버로드를 추가할 때는 파생 클래스에서 함수 주소를 추론하는 기존 소스와 충돌하지 않는지 확인합니다.
- 현재 [Linux](../../libex2/excu/exwatch.cpp)와 [Windows](../../libex2/excu/exwatch_w32.cpp)는 모두 중복 등록을 거부하고 기존 콜백을 유지합니다. 교체에는 `ioMod()`를 사용합니다. 콜백이 등록을 바꾸면 이전 호출에서 반환한 `Ex_Remove`는 새 등록에 적용하지 않습니다. 자세한 내용은 [한국어](../refdoc/ko/api/ExWatch.md#ioadd)와 [영어](../refdoc/en/api/ExWatch.md#ioadd) 레퍼런스에서 확인하면 됩니다.
- **공통 시험** — Windows와 Linux의 이벤트 처리가 같은 결과를 내는지 시험 프로그램 하나로 확인했습니다. 세 번 신호한 이벤트를 I/O 콜백 한 번에서 처리하고, 수명이 만료된 수신자를 섞어 게시한 메시지 중 유효한 것만 받고, 작업 스레드가 게시한 메시지로 안쪽 모달을 해제하는 시나리오입니다. fb0·X11의 기본 `epoll`, fb0의 `ppoll`·`epoll2`, Wine Win64의 5개 구성에서 5회씩 실행해 누적된 신호 3개를 한 번에 소비하고, 유효한 메시지 2건과 중첩 복귀를 확인했습니다.
- **`invoke(0)`의 차이** — 대기 없이 준비 상태만 확인하려고 `invoke(0)`을 호출하고 100 ms 뒤에 신호를 보낸 별도 시험에서, [기본 Linux `epoll`](../../libex2/excu/exwatch.cpp#L256-L314)을 쓰는 fb0·X11 구성은 100 ms를 기다린 뒤 신호를 소비했고 `ppoll`·`epoll2`·Wine Win64는 즉시 복귀했습니다. 시험 당시에는 `timerfd`에 0을 설정하면 타이머가 해제돼 다른 입력이 올 때까지 기다렸습니다. [현재 구현](../../libex2/excu/exwatch.cpp#L121-L140)은 대기 시간이 0 이하이면 `epoll_wait()`에 0을 전달해 즉시 복귀합니다.

### 2.9. 알림과 I/O의 경계 조건

| 상황 | 잘못 처리했을 때의 영향과 대응 |
| --- | --- |
| 내부 메시지만 들어오거나 다음 타이머 기한이 바뀜 | 외부 I/O만 기다리면 새 작업을 놓칩니다. [내부 메시지 게시](../../libex2/extk/exmessage.cpp#L209-L228), 가장 이른 기한 변경, 등록 변경과 종료도 대기자에게 알려야 합니다. I/O가 연달아 와도 타이머 만료 시각을 확인합니다. |
| 게시 실패·중복 알림·늦은 알림 | [스레드 메시지][thread]는 중첩 루프에서 유실될 수 있습니다. 전용 윈도우로 알림을 보내고 실제 작업은 별도로 보관합니다. 게시에 실패하면 게시 표시만 되돌려 다시 시도하고, 이전 조작의 늦은 알림은 세대 번호로 걸러냅니다. |
| 자동 리셋·수동 리셋·소유권이 있는 핸들 | 자동 리셋 이벤트는 대기에 성공한 순간 이미 소비되므로 다시 조회하지 않습니다. 수동 리셋 이벤트는 완료 처리와 재개 확인이 끝날 때까지 대기 대상에서 뺍니다. 디렉터리 변경 알림은 다음 감시를 다시 요청해야 하고, 뮤텍스는 소유 스레드가 기다리도록 남깁니다. |
| 유형 불명·대기 슬롯 부족·대기 실패 | `ioAdd()`의 인수만으로는 핸들의 종류를 알 수 없으므로 대기 주체를 바꿔도 되는 핸들만 넘깁니다. 제어·종료 신호도 [대기 한도][wait]에 포함하되 기존 등록 용량은 줄이지 않습니다. 넘길 수 없거나 `WAIT_FAILED`가 나면 그 감시는 기존 루프로 되돌리고, 조절 중에는 늦어질 수 있다는 한계로 남깁니다. |
| 콜백 교체·등록 해제·핸들 재사용 | 핸들 값과 등록 번호, 콜백 버전을 구분합니다. 교체 전 콜백이 반환한 `Ex_Remove`가 새 등록을 지우거나, 재사용된 핸들에 이전 신호가 전달되면 안 됩니다. 핸들은 [Qt의 대기 해제][qthread]처럼 대기자가 빠진 것을 확인한 뒤 닫습니다. |
| 명령 큐 포화·부분 읽기·재연결 | [Linux FD 읽기](../../appdemo2/src/watch.cpp#L808-L841)와 [Windows 파이프 완료](../../appdemo2/src/watch.cpp#L1007-L1035)는 따로 두고 [줄 조립·명령 순서](../../appdemo2/src/watch.cpp#L708-L795)는 공유합니다. 큐가 가득 차면 생산을 멈추고, 재개할 때는 게시하지 못한 건부터 보냅니다. 마지막 명령을 처리한 뒤 읽기를 재개하고 [종료 시 취소 완료](../../appdemo2/src/watch.cpp#L1069-L1088)를 기다립니다. |

[현재 Windows 등록 코드](../../libex2/excu/exwatch_w32.cpp#L83-L124)는 핸들을 등록·수정·해제할 때 대기 중인 워치를 깨웁니다. 해제할 때는 이전 핸들 목록을 사용한 대기가 끝날 때까지 기다리므로 `ioDel()`이 성공한 뒤 핸들을 닫을 수 있습니다. 시험 당시에는 [`dispatch()`](../../libex2/extk/exmodal.cpp#L18-L69)에서 [`DefWindowProcW()`](../../libex2/extk/exwproc.cpp#L386-L395)까지 메인 스레드가 Main Watch 잠금을 보유했습니다. 이 상태에서 등록 해제를 맡은 보조 스레드를 기다리면 교착 상태가 될 수 있습니다.

### 2.10. 이동·크기 조절 중 대기만 위임하는 안

윈도우와 위젯을 한 스레드에서 관리하기 위해 검토한 방식입니다. Windows가 전용 윈도우에 알림을 전달할 때만 메인 스레드가 작업을 처리할 수 있습니다.

1. **일반 루프를 유지합니다.** Windows는 기존 메시지 대기를, Linux는 기존 I/O 대기를 그대로 씁니다. 내부에서만 기한까지 기다리는 처리와 준비된 작업을 전달하는 처리를 나눕니다. 별도로 실행하는 [`ExWatch::process()`](../../libex2/excu/exwatch.cpp#L684-L699)의 훅과 실행 방식도 유지합니다.
2. **조절이 시작되면 대기만 넘깁니다.** `WM_ENTERSIZEMOVE`에서 [`appdemo2` 파이프 완료 이벤트](../../appdemo2/src/watch.cpp)처럼 특성을 확인한 핸들과 다음 만료 시각(절대 시각)을 보조 스레드에 넘깁니다. 한 핸들은 한 스레드만 기다립니다. 보조 스레드는 `WaitForMultipleObjects()`로 종료·변경·I/O를 기다리며, 가장 가까운 타이머 기한을 대기 시간 상한으로 씁니다. 내부 메시지 도착이나 기한 변경도 제어 이벤트로 알립니다.
3. **준비된 작업만 메인에서 처리합니다.** 보조 스레드는 준비 결과를 저장하고 미처리 알림이 없을 때만 전용 윈도우에 `PostMessageW()`로 `WM_ExEvWake`를 게시합니다. 이때 Main Watch 잠금이나 동기식 `SendMessageW()`에는 의존하지 않습니다. 메인 스레드는 내부 메시지·만료 타이머·준비된 I/O를 짧게 처리하고, 수명과 종료 상태를 다시 확인합니다. 안전한 시점에 화면을 갱신하고, 처리가 끝난 입력원만 다시 감시 대상에 넣습니다. 같은 호출에 재진입하면 다음 처리 요청만 남기며, 알림 표시를 지운 뒤에 새 작업이 있는지 다시 확인합니다.
4. **종료와 복귀를 구분합니다.** 알림을 처리하는 동안에는 `dispatch()`나 `modalBlock()` 전체를 다시 호출하지 않습니다. 현재 모달이 해제되면 그 호출의 처리를 멈추고, 결과를 복사한 뒤 기존 `modalBlock()`의 안전한 지점에서 `collect()`를 실행합니다. `WM_EXITSIZEMOVE`에서는 보조 스레드가 이미 소비한 신호를 넘겨받고 대기 주체를 메인 스레드로 되돌립니다. 핸들은 감시 해제를 확인한 뒤에 닫습니다.

다음 그림은 이 안을 기준으로 Linux와 공유할 처리 범위를 보여줍니다.

![Windows와 Linux의 입력 처리, Main Watch와 앱의 역할](img/11-01-shared-events.svg)

[도식 원본](img/11-01-shared-events.svg)

아래 도식은 윈도우를 옮기거나 크기를 조절하는 동안 Main Watch와 대기 스레드가 작업을 주고받는 순서를 보여 줍니다.

![이동·크기 조절 중 Main Watch와 대기 스레드의 처리 순서](img/11-02-main-watch.svg)

[도식 원본](img/11-02-main-watch.svg)

### 2.11. 대기를 항상 보조 스레드에 두는 안

앞 절에서는 이동·크기 조절 중에만 보조 스레드가 대기했습니다. 이 절에서는 보조 스레드가 항상 대기합니다. 윈도우와 모든 콜백은 메인 스레드에 두고, IoMux의 핸들 대기와 타이머 기한 대기만 보조 스레드로 옮깁니다. 보조 스레드는 기다렸다가 메시지 전용 윈도우에 깨우기 메시지를 게시하고, 메인 스레드는 그 메시지를 꺼내는 어느 루프에서든 콜백을 실행합니다. 2026-12-24에 C++17 예제로 구현해 현재 구조와 Wine에서 비교했고, 라이브러리와 앱 소스는 변경하지 않았습니다.

- **보조 스레드가 기다리기만 하고 메인 스레드가 실행하면, 이동·크기 조절 중에도 타이머와 I/O가 멈추지 않습니다.** 약 800 ms 크기 조절 동안 25 ms 타이머가 32회, 50 ms I/O가 15~16회 실행됐습니다. 현재 구조와 같은 단일 대기에서는 둘 다 0회였습니다.
- **윈도우와 콜백이 한 스레드에 남으므로 Window Thread 안의 스레드 친화성 문제가 생기지 않습니다.** 크기 조절 중 타이머 콜백에서 호출한 `DestroyWindow()`는 성공했고 `SetWindowTextW()`는 65~303 µs 걸렸습니다.
- **콜백이 중첩 루프를 열어도 정확하게 동작하려면 세 규칙이 필요합니다.** 실행 중인 대상은 대기에서 빼고, 콜백 전에 다음 기한을 알리고, 남은 작업이 있으면 깨우기를 하나 남겨 둡니다. 세 규칙을 넣은 예제는 중첩 루프 안에서도 재진입 0회, 타이머 최대 간격 26.1 ms였습니다.
- **비용은 이벤트마다 게시 메시지 1건입니다.** I/O 평균 지연은 0.14~1.27 ms, 같은 조건의 현재 구조는 0.04~0.52 ms였고 회차마다 편차가 커서 차이가 일정하지 않았습니다. 모두 Wine 10.0과 Xvfb에서 측정했으며 실제 Windows에서는 시험하지 않았습니다.

#### 2.11.1. 보조 스레드 대기의 구조

![메인 스레드에서 콜백 A가 연 중첩 루프 안의 onWake()가 타이머와 I/O 콜백을 실행하고, 보조 스레드는 대기와 깨우기 게시만 맡는 구조](img/11-03-aux-wait-handoff.svg)

[도식 원본](img/11-03-aux-wait-handoff.svg)

| 스레드 | 하는 일 | 하지 않는 일 |
| --- | --- | --- |
| 메인 스레드 | 윈도우 생성·파괴, 메시지 디스패치, 타이머·I/O·위젯 콜백, 모달 루프, 화면 갱신 | 핸들 대기 |
| 보조 스레드 | 제어 이벤트와 I/O 핸들을 다음 타이머 기한까지 대기, 준비 상태 기록, 깨우기 게시 | 콜백 실행, Main Watch 잠금, `SendMessageW()` |

Windows의 [이동·크기 조절 루프](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-entersizemove), `ExModalBlock()`의 중첩 루프, `MessageBox()` 같은 OS 모달 루프는 모두 게시 메시지를 디스패치합니다. 그래서 깨우기 메시지를 받는 메시지 전용 윈도우(이하 inbox)만 있으면 **메인 스레드가 어느 루프에 들어가 있든 같은 경로로 타이머와 I/O를 처리합니다.** 현재 구조에서 이동·크기 조절 중 Main Watch가 멈추는 원인은 [1장](#1-원인)에 정리돼 있습니다.

세 방안을 비교할 때는 어느 스레드가 윈도우를 소유하고 어느 스레드가 콜백을 실행하는지 먼저 확인하면 됩니다.

| 방안 | 윈도우 소유 | 콜백 실행 | 대기 주체 | 조작 시작·끝의 인계 | 스레드 친화성 |
| --- | --- | --- | --- | --- | --- |
| 현재 구조 | 메인 | 메인 | 메인 `MsgWaitForMultipleObjectsEx()` | 없음 | 문제 없음 |
| [대기만 위임하는 안](#210-이동크기-조절-중-대기만-위임하는-안) | 메인 | 메인 | 조작 중에만 보조 | `WM_ENTERSIZEMOVE`·`WM_EXITSIZEMOVE`에서 핸들과 소비한 신호 인계 | 문제 없음 |
| [Window Thread](#32-windows-대기와-공통-이벤트-처리) | Window Thread | 메인 | 메인 | 없음 | 콜백의 `HWND` 호출이 스레드 간 동기 전송이 됨 |
| **이 절의 안** | 메인 | 메인 | 항상 보조 | 없음 | 문제 없음 |

이 안은 앞의 "대기만 위임하는 안"을 **조작 구간에 한정하지 않고 항상 적용한 것**입니다. 대기 주체가 바뀌지 않으므로 조작의 시작과 끝에서 핸들과 이미 소비한 자동 리셋 신호를 넘겨받을 필요가 없습니다. 이동·크기 조절뿐 아니라 콜백 안에서 연 `MessageBox()`나 파일 선택 대화상자의 루프에서도 같은 경로로 동작합니다. 대신 이벤트마다 스레드 간 메시지 1건의 비용을 항상 냅니다.

#### 2.11.2. 보조 스레드 대기 예제

시험 프로그램 `aux_wait.cpp`로 두 방식을 같은 자극에서 비교했습니다.

| 방식 | 대기 | 콜백 실행 |
| --- | --- | --- |
| `handoff` | 보조 스레드 `WaitForMultipleObjects()` | 메인 스레드 inbox의 `onWake()` |
| `single` | 메인 스레드 `MsgWaitForMultipleObjectsEx()` (현재 `libex2`와 같은 형태) | 메인 스레드 |

입력원과 타이머는 보조 스레드와 공유하는 표시만 작은 잠금으로 보호합니다. `ready`는 신호를 받았지만 아직 실행하지 않은 상태이고, `busy`와 `running`은 콜백이 실행 중인 상태입니다. 타이머 목록은 메인 스레드만 다루고 보조 스레드에는 가장 가까운 기한 하나만 알립니다.

```cpp
struct Source {
    HANDLE handle;
    Callback callback;
    void* data;
    bool ready = false; // signaled, waiting for the main thread
    bool busy = false;  // callback running: keep it out of the wait set
};
```

보조 스레드의 대기 루프는 제어 이벤트 `ctrl`과 대기 중인 입력원만 기다립니다. 신호가 오거나 기한이 지나면 표시만 남기고, 처리되지 않은 깨우기가 없을 때만 메시지를 게시합니다. 메인 스레드가 `ready`나 `busy`를 바꾸거나 새 기한을 정하면 `ctrl`을 설정해 대기 집합을 다시 만들게 합니다.

```cpp
// Auxiliary thread, after WaitForMultipleObjects() returns.
{
    std::lock_guard<std::mutex> g(lock);
    if (signaled) signaled->ready = true;
    if (expired) timerDue = true;
    if ((signaled || expired || timerDue) && !wakePosted) {
        wakePosted = true;
        post = true;
    }
}
if (post && !PostMessageW(inbox, WM_APP_WAKE, 0, 0)) {
    // count the failure and allow the next event to post again
}
```

메인 스레드의 `onWake()`는 inbox의 윈도우 프로시저에서 호출됩니다. 기본 루프에서도, `DefWindowProcW()`의 이동·크기 조절 루프 안에서도, 콜백이 연 중첩 루프 안에서도 같은 함수입니다.

```cpp
void onWake()
{
    std::vector<Source*> seen;
    {
        std::lock_guard<std::mutex> g(lock);
        wakePosted = false;
        timerDue = false;
        for (Source* s : sources) {
            if (s->ready) seen.push_back(s);
        }
    }
    runTimers();       // re-arms and publishes before each callback
    publishDeadline();
    for (Source* s : seen) {
        {
            std::lock_guard<std::mutex> g(lock);
            if (!s->ready) continue; // a nested loop already ran it
            s->ready = false;
            s->busy = true;
        }
        keepWake();
        runSource(s);  // clears busy and sets ctrl afterwards
    }
}
```

#### 2.11.3. 중첩 루프에 필요한 세 규칙

콜백은 언제든 `ExModalBlock()`이나 `MessageBox()`로 중첩 루프를 열 수 있습니다. 그 루프 안에서도 깨우기 메시지가 도착하고 `onWake()`가 다시 호출되므로 다음 세 규칙을 지킵니다.

1. **실행 중인 대상은 대기와 실행에서 뺍니다.** 실행 중인 입력원은 `busy`로 보조 스레드의 대기 집합에서 빠지고, 실행 중인 타이머는 `running`으로 기한 계산과 실행에서 빠집니다. 중첩 루프가 같은 콜백을 다시 호출하지 않습니다. 레벨 트리거 핸들도 콜백이 끝나 신호를 지울 때까지 다시 보고되지 않습니다.
2. **콜백 전에 다음 기한을 알립니다.** `runTimers()`는 주기 타이머를 먼저 다시 설정하고 `publishDeadline()`을 호출한 뒤 콜백을 실행합니다. 콜백이 끝난 뒤에 알리면 중첩 루프가 도는 동안 보조 스레드가 다음 기한을 모릅니다.
3. **남은 작업이 있으면 깨우기를 남깁니다.** `keepWake()`는 콜백 직전에 준비된 입력원이나 만료된 타이머가 남아 있으면 깨우기를 한 건 게시합니다. 같은 깨우기에서 확인한 입력원도 실행 직전에 하나씩 `busy`로 표시하므로, 중첩 루프가 남은 입력원을 먼저 실행할 수 있습니다.

#### 2.11.4. 보조 스레드 대기 시험 결과

각 시나리오는 25 ms 주기 타이머, 50 ms마다 신호하는 자동 리셋 이벤트, 300 ms에 한 번 설정하는 수동 리셋 이벤트를 함께 사용합니다. 수동 리셋 이벤트의 콜백은 5 ms 동안 일한 뒤 신호를 지웁니다.

| 시나리오 | 내용 |
| --- | --- |
| `drag` | 자식 윈도우에 `SC_SIZE`를 보내 약 800 ms 동안 크기 조절 루프에 머문 뒤 Esc로 끝냅니다. 루프 안 300 ms에 `DestroyWindow()`, 400 ms에 `SetWindowTextW()`를 타이머 콜백에서 호출합니다. |
| `nested` | 110 ms 타이머 콜백이 중첩 루프를 열고 510 ms 타이머가 닫습니다. 직전 104 ms 타이머가 다른 입력원을 신호하고 8 ms 동안 일해, 중첩 루프 진입 시점에 준비된 입력원이 남게 합니다. |
| `source` | 110 ms 타이머가 신호한 I/O 콜백이 같은 중첩 루프를 엽니다. |

Linux x86-64 호스트에서 MinGW-w64 GCC 14(POSIX 스레드)로 빌드하고 Wine 10.0과 Xvfb에서 실행했습니다. 실행할 때마다 새 Wine 접두사를 만들었고, 각 조합을 3회 실행했습니다. 아래 범위는 3회의 최솟값~최댓값입니다.

| 방식·시나리오 | 조작 중 타이머 | 조작 중 I/O | I/O 평균 지연 | I/O 최대 지연 | 타이머 최대 간격 | 보조 스레드에서 실행한 콜백 |
| --- | --- | --- | --- | --- | --- | --- |
| `handoff drag` | 32 | 15~16 | 0.25~0.50 ms | 1.4~1.5 ms | 25.8~26.4 ms | 0 |
| `single drag` | 0 | 0 | 0.22~0.52 ms | 1.7~3.2 ms | 없음¹ | 0 |
| `handoff nested` | 16 | 8 | 0.14~0.62 ms | 0.2~1.1 ms | 25.7~26.1 ms | 0 |
| `single nested` | 16 | 8 | 0.04~0.37 ms | 0.04~0.9 ms | 25.7~26.1 ms | 0 |
| `handoff source` | 16 | 8 | 0.15~1.27 ms | 0.2~2.2 ms | 25.7~26.1 ms | 0 |
| `single source` | 16 | 8 | 0.26~0.30 ms | 0.7~1.0 ms | 25.9~26.2 ms | 0 |

¹ `single drag`는 프로그램이 시작되자마자 조작에 들어가 첫 타이머가 조작이 끝난 뒤에야 실행됐습니다. 조작 중 정지는 "조작 중 타이머 0"으로 확인합니다.

- **이동·크기 조절**: `handoff`만 조작 중에 타이머와 I/O를 정상 주기로 처리했습니다. `single`은 둘 다 0회로 [대기 방식별 측정](#24-대기-방식과-측정-결과)과 같은 현상을 재현했습니다.
- **윈도우 호출**: `handoff drag`에서 `DestroyWindow()`는 조작 중에 성공했고 `SetWindowTextW()`는 65~303 µs 걸렸습니다. `single drag`는 같은 호출이 조작이 끝난 뒤에야 실행됐습니다.
- **중첩 루프**: `nested`와 `source` 모두 재진입 0회, 타이머 간격 최대 26.1 ms였습니다. 중첩 루프 진입 시점에 준비돼 있던 입력원은 신호 후 8.3~9.2 ms에 실행됐습니다. 이 중 8 ms는 신호한 타이머 콜백이 일부러 일한 시간입니다. `single`은 8.2~8.9 ms였습니다.
- **비용**: `handoff`의 깨우기 메시지는 `drag`에서 85회, 중첩 시나리오에서 51~55회였고 게시 실패는 0회였습니다. I/O 평균 지연은 같은 회차의 `single`과 비교해 0.23 ms 짧은 경우부터 0.98 ms 긴 경우까지 있었습니다. 1 ms 미만의 차이는 Wine에서 회차 간 편차와 구분하기 어렵습니다.

재현 스크립트는 Linux x86-64의 `extk-1.2/`에서 다음 명령으로 실행했습니다. MinGW-w64(POSIX 스레드), 64비트 Wine, Xvfb를 사용했습니다.

```bash
bash wip/main-watch/aux_wait.sh
```

**적합 판정 사유** — 시험에서 보조 스레드는 대기만 맡고 `libex2` 콜백은 메인 스레드에서 실행했습니다. 따라서 콜백에서 `setTitle()`, `showWindow()`와 입력기 함수를 윈도우를 만든 스레드에서 그대로 호출할 수 있었습니다. 윈도우 프로시저와 콜백 사이에 별도 잠금도 필요하지 않았습니다. 각 메시지 루프가 깨우기 메시지를 전달하므로 이동·크기 조절과 중첩 모달 중에도 같은 경로로 처리했습니다.

#### 2.11.5. libex2에 적용하는 방법

검토 당시에는 Windows에서 [`IomuxMap::invoke()`](../../libex2/excu/exwatch_w32.cpp#L187-L210)와 [`runModal()`](../../libex2/extk/exmodal.cpp#L157-L201)의 처리를 다음처럼 나누는 방안을 제안했습니다. Linux 경로는 그대로 두기로 했습니다.

| 검토 당시 구현 | 변경안 |
| --- | --- |
| `invoke()`가 `MsgWaitForMultipleObjectsEx()`로 핸들과 메시지를 함께 대기 | 메인 스레드는 메시지만 기다립니다. 핸들 대기는 보조 스레드가 맡습니다. |
| `evWake`는 Main Watch가 기다리는 핸들 | 보조 스레드의 대기 집합에 넣습니다. 다른 스레드의 [`ExPostMessage()`](../../libex2/extk/exmessage.cpp#L209-L217)는 지금처럼 `evWake`만 설정하면 됩니다. |
| `modalBlock()`의 타이머 → 화면 갱신 → I/O 대기 순서 | 같은 처리 본문을 inbox의 `onWake()`에서도 호출합니다. 타이머, 준비된 I/O, `flush()`와 `collect()` 순으로 실행합니다. |
| `timerset.invoke()`가 다음 대기 시간을 반환 | 반환값으로 절대 기한을 계산해 보조 스레드에 알립니다. 타이머를 추가·변경할 때도 알립니다. |
| `ioAdd()`·`ioMod()`·`ioDel()`이 핸들 배열을 갱신 | 등록 변경 후 `ctrl`을 설정합니다. `Ex_Remove`나 `ioDel()`로 뺀 핸들은 보조 스레드가 대기 집합에서 뺀 것을 확인한 뒤 닫습니다. |

- **잠금**: inbox의 윈도우 프로시저는 `dispatch()`가 Main Watch 잠금을 쥔 채 호출하는 `DispatchMessageW()` 안에서 실행됩니다. 이동·크기 조절 루프도 같은 호출 안이므로 메인 스레드는 이미 잠금을 갖고 있습니다. 이 시험에서는 기본 프로시저를 호출하는 동안에도 잠금을 유지하고 보조 스레드는 자체 잠금만 사용했습니다.
- **핸들 수**: 보조 스레드는 `ctrl`에 한 칸을 쓰므로 등록 핸들은 63개까지입니다. 현재 `MsgWaitForMultipleObjectsEx()`가 메시지에 한 칸을 쓰는 것과 같은 한도입니다.
- **시각** — [`ExGetTickCount()`](../../libex2/excu/exwatch_w32.cpp#L21-L33)는 Windows에서 `QueryPerformanceCounter()`를 사용해 마이크로초 단위로 시각을 반환합니다. Windows 대기 함수에 넘기는 양의 대기 시간은 밀리초 단위로 올립니다. 시계의 해상도만으로 콜백 호출 지연을 보장할 수는 없습니다.
- **내부 메시지**: 이동·크기 조절 루프 안에서는 `exMsgList`의 내부 메시지가 꺼내지지 않습니다. `onWake()`에서 함께 꺼낼지, 루프가 끝날 때까지 보관할지 결정해야 합니다. 꺼낸다면 위젯 입력이 기본 처리 안에서 실행되는 경우를 시험해야 합니다.

#### 2.11.6. 보조 스레드 대기의 남은 확인 사항

- **실제 Windows**: 모든 수치는 Wine 10.0과 Xvfb에서 측정했습니다. 실제 Windows의 이동·크기 조절, 제목 표시줄을 누른 직후의 대기, 메뉴와 스크롤 막대의 모달 루프에서 깨우기 메시지가 전달되는지 확인해야 합니다.
- **OS 모달 루프**: `MessageBox()`와 `GetOpenFileNameW()`는 시험하지 않았습니다. 게시 메시지를 디스패치하므로 예제의 중첩 `GetMessageW()` 루프와 같이 동작할 것으로 예상합니다.
- **긴 콜백**: 콜백이 오래 걸리면 메인 스레드의 다른 처리도 함께 늦어집니다. 이 점은 현재 구조와 같습니다.
- **지연**: 이벤트마다 스레드를 한 번 더 거치므로 평균 지연이 늘어날 수 있습니다. Wine에서는 회차마다 차이가 일정하지 않았으므로 고빈도 I/O가 있는 앱은 실제 장치에서 다시 측정해야 합니다.

---
## 3. 대안

### 3.1. 검토 당시의 권장 설계

**Windows에서는 스레드가 두 개 필요합니다.** 메인 스레드 하나로는 `DefWindowProcW()`가 이동·크기 조절 루프를 실행하는 동안 Main Watch의 대기 단계에 도달하지 못합니다([1장](#1-원인)). 이 구간에도 타이머와 I/O를 계속 처리하려면 메시지 루프와 대기를 서로 다른 스레드에 둬야 합니다. Linux에서는 X11의 윈도우 관리자가 별도 프로세스에서 이동·크기 조절을 처리하고 fb0에는 크기 조절이 없으므로, 지금처럼 한 스레드로 충분합니다([2.2절](#22-환경별-재현과-입력-처리)).

두 스레드에 일을 나누는 방법은 두 가지를 검토했습니다. 어느 구성이든 앱 콜백은 Main Watch에서 실행하고, 이동·크기 조절의 시작과 끝에 대기 핸들을 인계할 필요가 없습니다.

| 구성 | 메인 스레드 | 두 번째 스레드 | 확인할 점 |
| --- | --- | --- | --- |
| **[Window Thread 분리](#32-windows-대기와-공통-이벤트-처리)** (우선 검토) | Main Watch: 타이머·I/O·모달·위젯 콜백 | 윈도우 생성과 파괴, 메시지 루프, Windows에 즉시 돌려줄 응답 | 콜백에서 호출하는 `HWND` API가 스레드 간 동기 전송이 됩니다. |
| [대기만 보조 스레드에 두기](#211-대기를-항상-보조-스레드에-두는-안) | 윈도우, 메시지 루프, Main Watch의 모든 콜백 | I/O 핸들과 타이머 기한 대기, 깨우기 메시지 게시 | 이벤트마다 스레드 간 메시지 1건이 듭니다. |

Window Thread 분리를 먼저 검토하고, 콜백에서 호출하는 `HWND` API의 스레드 친화성이 문제가 되면 대기만 보조 스레드에 두는 구성과 비교해 결정합니다. [중간 취소](12_Sync_Popup_Nested_Loop_Design.md#29-중간-취소-시험과-수명-문제)는 어느 구성에서든 `libexux`에서 처리할 수 있습니다.

### 3.2. Windows 대기와 공통 이벤트 처리

1. **Main Watch가 계속 대기하고 실행합니다.** [`ExModule::init()`](../../libex2/excu/exmodule.cpp)이 등록한 메인 스레드에서 내부 메시지와 타이머, I/O, 모달, 위젯과 레이아웃을 처리합니다. Windows에서는 IoMux가 `WaitForMultipleObjects()`로 `evWake`와 등록 핸들을 기다립니다. 다음 타이머 기한이 대기 시간의 상한입니다. 이동·크기 조절에 들어가도 대기 주체를 바꾸지 않습니다. Linux는 기존 X11·fb0 입력 경로와 I/O 대기를 유지합니다.
2. **Window Thread가 윈도우를 소유합니다.** 일반 스레드 하나가 `HWND`를 생성하고 메시지를 꺼내 디스패치합니다. 별도 Watch는 필요하지 않습니다. 크기 제한, 비클라이언트 영역 판정, 캡처와 입력기 처리는 이 스레드에서 끝냅니다. 동기 질의에는 미리 받은 최신 설정으로 답하고 필요한 기본 처리는 한 번만 실행합니다. 공유값을 읽어야 할 때만 `enter()`·`leave()`로 보호합니다. 이 안에서는 `DefWindowProcW()` 호출 전에 공유값 잠금을 풀도록 제안했습니다. 최종 구현에서 위젯과 윈도우 프로시저를 함께 보호하는 방식은 [6.2절](#62-win32-메시지-처리와-잠금)에서 확인하면 됩니다.
3. **앱이 쓸 값만 순서대로 보냅니다.** 좌표·키·확정 문자열·변경된 크기와 윈도우의 세대 번호를 복사해 Main Watch에 알립니다. [기존 `DefWndProc(ExMsg&)`](../../libex2/extk/exwproc.cpp#L483-L496)로 원본을 재전송하면 필터나 OS 기본 처리가 다시 실행될 수 있어 위젯 전달 경로를 분리합니다. [기존 큐](../../libex2/extk/exmessage.h#L280-L296)는 256칸이므로 [게시 실패](../../libex2/extk/exmessage.cpp#L120-L162)에 대비해 누름·뗌·취소·종료는 순서대로 보관하고 재시도합니다. 같은 조건의 연속 이동만 합치고 한 번에 처리할 건수를 제한해 타이머와 I/O에 차례가 돌아오게 합니다.
4. **표시와 종료를 따로 확인합니다.** Main Watch가 그리기를 마친 프레임을 게시하면 Window Thread가 [`WM_PAINT`에서 표시](../../appdemo2/src/lcdout.cpp#L137-L170)합니다. [크기가 바뀌어도](../../appdemo2/src/lcdout.cpp#L194-L244) 표시가 끝날 때까지 이전 프레임을 보관합니다. 종료 요청은 소유 스레드에 보내고, 그 스레드가 [윈도우를 파괴](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-destroywindow)한 뒤 `WM_QUIT`을 받으면 Main Watch에 완료를 알립니다. Main Watch는 더 이상 전달할 이벤트가 없는지 확인하고 자원을 회수합니다.

![이동·크기 조절 중 Main Watch의 독립 실행과 Window Thread의 즉시 응답 및 이벤트 전달](img/11-04-window-thread.svg)

[도식 원본](img/11-04-window-thread.svg)

#### 3.2.1. Window Thread 안의 결론

**Windows에서도 메인 스레드를 Main Watch로 유지하고, 윈도우 생성부터 메시지 처리와 파괴까지 일반 Window Thread 하나에 맡기는 구성이 가장 자연스럽습니다.** Windows와 Linux에서 앱이 사용하는 `libex2` API와 콜백 실행 위치를 그대로 유지하면서 Windows의 이동·크기 조절이 Main Watch를 멈추는 문제를 해결할 수 있기 때문입니다.

- **앱에서 같은 방식으로 이벤트를 처리합니다.** 두 환경 모두 `ExPostMessage()`로 작업을 보내고, `ExTimer`로 실행 시점을 정하고, [`ioAdd()`·`ioMod()`·`ioDel()`](../../libex2/excu/exwatch.h#L426-L437)로 I/O를 관리합니다. [Windows의 핸들 대기](../../libex2/excu/exwatch_w32.cpp#L126-L185)와 [Linux의 파일 디스크립터 대기](../../libex2/excu/exwatch.cpp#L256-L314)는 각 환경의 IoMux가 맡습니다. Linux에 별도 윈도우 스레드를 추가할 필요도 없습니다.
- **조작 중에도 같은 루프를 유지합니다.** Main Watch가 계속 타이머 기한과 I/O를 관리하므로 테두리를 잡거나 놓을 때마다 감시 핸들을 넘기거나 주기적으로 준비 상태를 확인할 필요가 없습니다. Wine의 [잠금 범위 비교 시험](#27-잠금-범위에-따른-크기-조절-시험)에서 공유값만 읽고 잠금을 풀면 약 800 ms 동안 25 ms 타이머가 32~33회 실행됐고, 기본 처리 내내 잠금을 유지하면 한 번도 실행되지 않았습니다.
- **모달과 위젯 상태를 한곳에서 관리합니다.** 모달 호출과 응답 처리, 위젯 콜백을 Main Watch에 두면 기존 동기 호출 흐름과 [스레드별 대화상자 세션](../../libex2/exux/exdialog.cpp#L59-L91)을 유지할 수 있습니다. Window Thread는 Windows가 즉시 요구하는 결과를 반환하고 앱에 필요한 값만 전달합니다.

**기존 API의 동작을 유지할 수 있는지가 채택 조건입니다.** 현재 [캡처 상실 처리](../../libex2/extk/exwproc.cpp#L526-L536)와 [`ExHost`의 별도 윈도우 프로시저](../../libex2/exux/exhost_w32.cpp#L91-L167)는 위젯 상태에 직접 접근합니다. [큐 필터의 `PeekMessageW()`](../../libex2/extk/exmessage.cpp#L184-L207)와 [종료 요청의 `PostQuitMessage()`](../../libex2/extk/exapp.cpp#L167-L181)도 실행 스레드에 의존합니다. 이 경로와 OS 기본 처리를 취소하거나 반환값을 바꾸는 기존 필터까지 시험해야 합니다. 동기 응답을 유지하기 어려운 앱에는 기존 단일 스레드 경로를 남깁니다.

### 3.3. 실제 환경 검증과 채택 기준

**실제 환경에서 채택 여부를 판단합니다.** Windows 실기에서는 OS에 게시한 시점, 프로시저 진입, Main Watch 수신, 동기 반환값을 대조하고 제목 표시줄 누름, 테두리 정지와 연속 조절, 메뉴 전환, Esc, 파이프 재연결·종료를 확인합니다. [기존 `SetWindowPos()` 시험](../../libex2/exux/tests/appdemo2/win32.cpp#L214-L219)과 별도로 준비 시각·UI 콜백 시각·화면 표시 시각을 측정합니다. Linux는 X11 드래그와 실제 fb0 보드의 출력·터치를 확인합니다.

Window Thread가 메시지를 처리하지 못하면 새 윈도우 입력과 화면 표시가 늦어집니다. Main Watch에서도 앱 콜백이 오래 걸리거나 Window Thread에 동기 요청을 보내 기다리면 타이머와 I/O가 늦어질 수 있습니다. 지금까지 확인한 범위는 Wine과 Linux 호스트 시험입니다. 이후 공통 입출력과 GUI 처리를 분리하는 4장의 구성을 적용했습니다.

---
## 4. 적용한 구조

**두 데모는 Windows와 Linux에서 `ExApp::runGui()`로 두 스레드를 실행합니다.** 최초 스레드인 MainThread는 콘솔 앱과 같은 방식으로 공통 입출력을 처리합니다. GUI Thread는 윈도우를 만들고, 입력과 위젯 콜백을 처리하고, 화면을 그린 뒤 윈도우를 파기합니다. 위젯과 윈도우 프로시저가 같은 스레드에 있어 `DefWindowProcW()`의 동기 반환값을 유지할 수 있고, 표시할 프레임을 다른 스레드로 복사할 필요도 없습니다.

![MainThread의 공통 입출력과 GUI Thread의 이벤트 처리, 양방향 명령과 완료 통지](img/11-05-main-gui.svg)

[도식 원본](img/11-05-main-gui.svg)

### 4.1. 워치별 처리 범위

| 항목 | MainThread | GUI Thread |
| --- | --- | --- |
| 워치 | `exWatchMain` | `exWatchDisp`, 실행 중의 기본값 `exWatchLast` |
| 루프 | [`ExWatch::process()`](../../libex2/excu/exwatch.cpp) | [`ExMainLoop()`](../../libex2/extk/exapp.cpp) → `guiloop()` → `runModal()` |
| Windows | `WaitForMultipleObjects()` | `MsgWaitForMultipleObjectsEx()`, 메시지 디스패치와 `DefWindowProcW()` |
| Linux | 콘솔·FIFO·소켓과 장치 I/O | X11 연결과 버퍼에 남은 이벤트, fb0 출력과 포인터 입력 |
| 타이머 | 통신 기한, 재연결, 입력 재시도, 두 데모의 애니메이션 계산 | 버튼·키 반복, 명령 실행과 입력 재생 |
| GUI 없는 모드 | `libec2`의 기본 실행 스레드 | 생성하지 않습니다. |

각 워치는 자체 타이머 트리와 깨우기 이벤트, 수신 큐를 사용합니다. 기본 큐는 64칸이며 `ExWatch::Storage`로 1~64 범위에서 2의 거듭제곱으로 용량을 지정할 수 있습니다. [Windows의 대기 함수](../../libex2/excu/exwatch_w32.cpp)는 실행 중인 루프에 따라 선택합니다. Linux에서는 각 워치가 설정에 따라 epoll 또는 ppoll로 대기합니다. X11 연결을 읽는 워치는 하나입니다. [ExHost의 X11 구현](../../libex2/exux/exhost_x11.cpp)은 연결 파일 디스크립터와 Xlib 내부 큐를 확인할 때 쓰는 `kickfd`를 모두 `exWatchDisp`에 등록합니다.

[코어 워치](../../libex2/excu/exwatch.h)는 게시 작업, 타이머와 I/O를 처리합니다. `<excu2.h>`로 사용하는 `libec2`는 `EX_CORE_ONLY`로 빌드해 모달 상태와 윈도우 메시지 처리를 제외합니다. `<extk2.h>`로 사용하는 `libex2`는 같은 코어에 [GUI 루프](../../libex2/extk/exmodal.cpp)를 더합니다. Windows의 대기 슬롯은 모달을 허용하지 않으면 최대 64개, 허용하면 최대 63개이며 두 경우 모두 한 칸은 내부 깨우기용 `ExEvCnt`인 `evWake`가 씁니다. 호출자가 `ExWatch::Storage`를 제공하면 `fini()`가 반환할 때까지 각 워치에 전용 저장소를 같은 주소로 유지합니다.

### 4.2. 시작과 종료

1. 메인 스레드가 `ExApp::init()`으로 프로세스를 한 번만 등록하고 `exWatchMain->init(max, 0)`으로 Main Watch를 준비합니다. 공통 I/O와 타이머에는 `exWatchMain`을 명시합니다.
2. 윈도우를 만들기 전에 Main Watch 잠금을 풀어 둔 상태로 [`ExApp::runGui()`](../refdoc/ko/api/ExApp.md#rungui)를 호출합니다. GUI 스레드는 자신의 워치를 잠그고 진입 함수를 호출합니다. [`ExHost::runGui()`](../refdoc/ko/api/ExHost.md#rungui)를 사용하는 앱은 콜백 안에서 기본 생성자로 호스트를 만듭니다.
3. GUI 진입 함수는 윈도우와 위젯을 만들고 `ExMainLoop()`를 실행합니다. 루프가 끝나면 같은 스레드에서 위젯과 표시 장치를 정리하고 종료 코드를 반환합니다.
4. GUI 진입 함수가 반환하면 Main Watch의 `setHalt()`가 대기를 깨웁니다. Main Watch가 먼저 멈추면 GUI 스레드의 `ExWatch`에 `fini()`를 호출해 정지를 요청합니다. 메인 스레드는 잠금을 풀고 GUI 스레드가 끝날 때까지 기다린 뒤 공통 I/O와 프로세스를 정리합니다.

두 스레드 구성에서 `ExQuitMainLoop()`는 GUI 스레드의 `ExWatch`(`exWatchDisp`)에 직접 정지를 요청합니다. 종료는 일반 큐의 빈자리에 의존하지 않습니다. 실행 중인 콜백이나 OS 기본 처리가 반환해야 GUI 정리도 진행됩니다. 기존에 하나의 스레드에서 윈도우를 먼저 만들고 직접 `ExMainLoop()`를 호출하는 방식은 호환 경로로 남아 있습니다. 두 데모의 초기화와 종료 순서는 [6.1절](#61-시작부터-종료까지)에서 확인하면 됩니다.

### 4.3. 명령 순서와 큐 포화

[appdemo2의 명령 입력](../../appdemo2/src/watch.cpp)에서 MainThread는 입력원별로 데이터를 모아 한 줄씩 조립합니다. 한 묶음을 전달하면 그 입력원의 읽기를 잠시 멈춥니다. GUI Thread는 내부 메시지 큐에 여유가 있는지 확인하고 한 주기에 한 줄씩 실행합니다. 이렇게 하면 클릭으로 시작한 후속 동작을 처리한 뒤 다음 명령을 실행할 수 있습니다.

통신 큐가 가득 차면 송신 측 타이머가 게시를 재시도합니다. 완료 통지가 실패하면 마지막 명령을 다시 실행하지 않고 통지만 재시도합니다. MainThread가 완료를 받으면 읽기를 재개합니다. [`post()`](../refdoc/ko/api/ExWatch.md#post)는 콜백과 데이터의 주소를 보관하므로 처리 중인 버퍼를 송신 측에서 덮어쓰지 않습니다. 기본 64칸 워치 큐와 256칸 `ExMsgFifo` 사이에는 실행 순서 보장이 없습니다.

**게시 경로에 따라 큐의 소유자와 보관하는 값이 다릅니다.**

| 경로 | 보관하는 값과 순서 | 처리 한도와 재개 |
| --- | --- | --- |
| [`ExWatch::post()`, `postBatch()`](../../libex2/excu/exwatch.cpp#L498-L602) | 대상 워치에 콜백과 데이터의 주소를 보관합니다. 묶음 전체를 등록할 수 없으면 한 건도 넣지 않습니다. | `drainPosts()`는 기본 64건까지 처리하고 8건마다 만료된 타이머가 있는지 확인합니다. 남은 작업이 있으면 워치를 다시 깨웁니다. |
| [`ExPostMessage()`](../../libex2/extk/exmessage.cpp#L83-L162) | 전역 `ExMsgFifo`에 `ExMsg`를 복사합니다. `u64[2]`에는 16바이트를 담고 포인터 필드는 주소만 복사합니다. 큐가 가득 차면 만료된 수신자의 칸을 회수하고 나머지 순서를 유지합니다. | 큐가 빌 때까지 게시자들이 `exWatchDisp` 깨우기 한 번을 공유합니다. `dispatch()`가 64건을 처리하면 다시 깨웁니다. |
| [X11 입력](../../libex2/extk/exapp.cpp#L707-L737) | `appdemo`의 `onXeventSample()`과 [appdemo2의 `WatchGui::on_x11()`](../../appdemo2/src/watch.cpp#L123-L165)은 XIM이 한 번에 확정한 문자열을 여러 메시지로 바꿀 수 있습니다. | FIFO가 가득 차면 변환한 메시지의 나머지를 보관합니다. 다음 X 이벤트를 읽기 전에 보류한 메시지부터 다시 게시합니다. |

[윈도우 프로시저](../../libex2/extk/exwproc.cpp#L458-L481)는 콜백이 중첩 메시지를 처리하고 돌아오면 `ExWindow`의 수명을 확인해 바깥 `exmsg`를 복원합니다. 필터가 `wParam`을 바꾸면 기본 처리에서 바뀐 값을 씁니다. 기본 처리 도중 윈도우가 파기되거나 핸들이 달라지면 후속 핸들러를 호출하지 않습니다.

### 4.4. 검증 결과와 한계

Windows x64의 MSVC 디버그 빌드와 WSL Linux x86-64의 X11 디버그 빌드에서 구현 전 두 워치를 연결한 시험 프로그램으로 각 조건을 5회 측정했습니다. 두 워치에 20 ms 주기 타이머를 등록했습니다. 정지 시험은 메시지 전용 윈도우의 프로시저 또는 X11 속성 변경 콜백을 약 500 ms 멈췄습니다. 중첩 시험에서는 GUI 스레드에서 `runModal()`을 호출한 뒤 약 500 ms 후에 Main Watch가 `endModal()`로 응답했습니다.

| 시험 조건 | Windows MainThread / GUI Thread 호출 수 | Linux MainThread / GUI Thread 호출 수 | GUI에 보낸 작업 64건 |
| --- | --- | --- | --- |
| GUI 이벤트 처리 정지 | 24~26회 / 0회 | 25~27회 / 0회 | 정지가 풀린 뒤 처리했습니다. |
| EXTK 중첩 모달 실행 | 25~26회 / 24~26회 | 25회 / 25회 | 중첩 루프에서 처리했습니다. |

구현 후 [워치 회귀 시험](../../appdemo/tests/watch_gui.cpp)에서 GUI 잠금을 유지한 상태의 Main Watch 입출력, 양쪽 종료 순서, 큐 포화, 중첩 모달 응답과 재시작을 확인했습니다. [appdemo 명령 시험](../../appdemo/tests/command_gui.cpp)은 양쪽 큐가 가득 찼을 때의 재시도, 읽기를 보류한 상태에서의 종료와 입력 끝 처리를 검사합니다. [Windows 앱 시험](../../libex2/exux/tests/appdemo2/win32.cpp)은 윈도우 소유 스레드, 크기 변경, 파이프 재연결, 입력 기록, 캡처와 종료를 검사합니다. Windows x64에서 Visual Studio 2026과 MSYS2 MINGW64로 빌드한 `appdemo2`가 이 시험을 통과했습니다. Linux에서는 Xvfb에서 X11 앱을 실행하고 fb0 구성에서 메모리 캔버스와 모의 터치 입력을 시험했습니다.

Windows의 이동·크기 조절 루프에서는 공통 입출력이 진행되는 동안에도 `WatchGui`의 일반 타이머가 지연될 수 있습니다. 이때 두 데모가 화면을 계속 갱신하는 방법은 [5장](#5-애니메이션-갱신)에서 설명합니다.

---
## 5. 애니메이션 갱신

Windows에서 `appdemo2`의 제목 표시줄을 끌거나 테두리를 잡고 있으면 시계의 초가 계속 바뀝니다. 로봇을 재생 중이면 로봇도 계속 움직입니다. 이때 Windows의 이동·크기 조절 루프는 메시지를 받지만, [바깥 루프](../../libex2/extk/exmodal.cpp#L170-L193)는 `DispatchMessageW()`가 반환할 때까지 다음 GUI 타이머를 실행하지 못합니다.

이전 두 스레드 구현인 `166fcba`에서는 메시지를 디스패치하고 기본 처리를 호출하기 전에 워치 잠금을 풀었습니다. 그동안 타이머를 처리하는 스레드가 `hookTimer`에서 `flushMainWnd()`를 호출해 직접 화면을 갱신했습니다. 현재 [윈도우 프로시저](../../libex2/extk/exwproc.cpp#L386-L395)는 GUI 스레드의 `ExWatch` 잠금을 유지한 채 `DefWindowProcW()`를 호출합니다. 또 [appdemo2의 크기 변경 처리](../../appdemo2/src/lcdout.cpp)는 캔버스를 교체합니다. 따라서 두 데모는 MainThread에서 표시할 값만 계산하고 GUI Thread에서 위젯과 캔버스를 다룹니다.

### 5.1. 권장 구조

![WndMain 소유 타이머의 계산과 Windows 메시지 및 Linux 워치 알림을 거치는 GUI 갱신](img/11-06-animation-dispatch.svg)

[도식 원본](img/11-06-animation-dispatch.svg)

`appdemo`와 `appdemo2`는 `ExWatch`를 상속한 두 클래스의 이름을 역할에 맞춰 통일합니다. 공통 입출력은 `WatchApp` 인스턴스 `gWatchApp`이 담당하고, 윈도우와 위젯은 `WatchGui` 인스턴스 `gWatchGui`가 담당합니다. `libex2`에서 두 워치를 가리키는 포인터는 각각 `exWatchMain`과 `exWatchDisp`입니다.

**타이머를 보관하는 객체와 만료 콜백을 실행하는 워치를 구분합니다.** 타이머, 시작 시각, 계산한 값과 알림 상태는 [appdemo의 WndMain](../../appdemo/src/view/wndmain.h)과 [appdemo2의 WndMain](../../appdemo2/src/view/wndmain.h)이 관리합니다. 뷰를 시작할 때 `gWatchApp`을 참조로 전달하고, 뷰는 [`ExTimer::init()`](../refdoc/ko/api/ExTimer.md#init)의 첫 인자에 그 워치의 주소를 넘깁니다. 각 앱은 기존 `ExTimer`와 두 워치를 그대로 사용합니다.

| 앱 | 뷰를 시작하는 호출 | 뷰에 보관하는 자원과 실행 위치 |
| --- | --- | --- |
| [appdemo](../../appdemo/src/appdemo.cpp) | `gWndMain->start(gWatchApp)` | `start()`의 마지막에 호출하는 [`WndMain::startFrames()`](../../appdemo/src/view/wndmain.cpp)가 `toyTimer`, `fadeTimers`, `backBufUpdater`, `panelTimer`와 알림을 재시도하는 `frameRetry`를 `&app`에 연결합니다. |
| [appdemo2](../../appdemo2/src/appdemo2.cpp) | `window.start(gWatchApp)` | [`WndMain::start()`](../../appdemo2/src/view/wndmain.cpp)가 `displayTimer.init(&app, this, &WndMain::onDisplay)`로 등록합니다. 타이머 하나를 시계, 로봇, 포인터 중 가장 이른 기한에 맞춰 다시 예약합니다. |

두 앱에서 `this`는 뷰를, `&app`은 Main Watch를 가리킵니다. MainThread에서 실행되는 멤버 함수는 뷰의 계산용 값과 전송 상태만 다룹니다. GUI Thread는 같은 워치의 잠금으로 값을 받아 온 뒤 위젯에 반영합니다.

1. **계산** — MainThread의 타이머 콜백은 경과 시간이나 현재 시각을 읽고 표시할 값을 계산합니다. 지연된 프레임 수만큼 콜백을 반복하지 않습니다.
2. **통지** — 메인 윈도우마다 처리 대기 중인 알림을 한 건으로 제한합니다. 이미 알림을 보냈다면 최신 값만 교체합니다. 전송이 실패하면 타이머가 다시 시도합니다.
3. **표시** — GUI Thread가 최신 값을 복사하고 잠금을 풉니다. 위젯 속성을 바꾸고 `damage()`로 변경 영역을 표시한 뒤 `flush()`로 출력합니다. 그리는 동안 도착한 값은 다음 갱신에 반영합니다.
4. **정리** — 뷰를 파괴하기 전에 타이머가 실행되는 Main Watch와 동기화해 예약을 해제합니다. 이미 도착한 알림은 실행 중인 세션과 일치할 때만 처리합니다. Linux에서 `post()`가 참조하는 콜백은 뷰보다 오래 유지되는 `gWatchGui`에 둡니다. 큐에는 위젯 주소를 담지 않습니다.

| 환경 | 알림 경로 | 화면을 갱신하는 시점 |
| --- | --- | --- |
| Windows | [`PostMessageW()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-postmessagew)로 대상 `HWND`에 앱 전용 `WM_APP_FRAME`을 보냅니다. | 윈도우 필터가 값을 반영하고 직접 `flush()`를 호출합니다. 이동·크기 조절 중에도 Windows가 이 메시지를 디스패치합니다. |
| Linux X11·fb0 | [`ExWatch::post()`](../refdoc/ko/api/ExWatch.md#post)로 `gWatchGui`에 알립니다. | `WatchGui`의 콜백에서 값을 반영하고 `ExMainLoop()`의 기존 출력 단계에서 모아 그립니다. |

Windows에서 [`ExPostMessage()`](../../libex2/extk/exmessage.cpp#L209-L217)는 EXTK 내부 큐를 사용합니다. 이 큐와 `ExWatch::post()`의 수신 큐는 Windows 내부 루프가 직접 처리하지 않습니다. 그래서 두 데모는 애니메이션 알림에 대상 윈도우의 네이티브 메시지 큐를 사용합니다. 명령 입력과 완료 통지는 [4.3절](#43-명령-순서와-큐-포화)의 순서를 유지합니다.

### 5.2. 앱별 표시 값

| 대상 | MainThread에서 계산하는 값 | GUI Thread에서 반영하는 내용 |
| --- | --- | --- |
| [appdemo 글자](../../appdemo/src/view/wndmain.cpp) | 최초 1 ms 이후 50 ms 간격으로 경과 시간에 따른 글자 종류, 위치 변화, 크기와 불투명도를 계산합니다. | 글자 모양이 달라진 경우에만 다시 그립니다. |
| [appdemo 메뉴](../../appdemo/src/view/wgtmenu.cpp) | 33 ms 간격으로 660 ms 동안 배경 불투명도를 높입니다. | 같은 팝업이 아직 열려 있을 때만 반영합니다. |
| [appdemo 백버퍼 위젯](../../appdemo/src/view/wndmain.cpp) | 최초 1 ms 이후 25 ms 간격으로 버튼 위치와 배경의 이동량을 계산합니다. | 백버퍼 위젯을 새로 그리고 메인 윈도우에서 바뀐 영역을 표시합니다. |
| [appdemo 패널](../../appdemo/src/view/wndmain.h) | 패널 이동을 켜면 100 ms 뒤부터 25 ms 간격으로 좌표와 진행 방향을 계산합니다. | 패널을 옮깁니다. 이동을 멈추거나 레이아웃이 바뀌면 화면에 표시된 위치를 기준으로 다음 이동을 계산합니다. |
| [appdemo2 시계](../../appdemo2/src/view/wndmain.cpp) | 1초마다 지역 시각을 읽어 `HH:MM:SS` 문자열을 만듭니다. | 제목과 상태 표시줄의 변경 영역만 표시합니다. |
| [appdemo2 로봇](../../appdemo2/src/view/wgtpages.cpp) | 재생 시작 시각과 속도로 50 ms 단위의 진행 단계와 회전 각도를 계산합니다. | 최신 자세에 맞는 작업 결과를 화면에 반영합니다. 일시정지와 속도 변경 전에 요청한 결과는 폐기합니다. |
| [appdemo2 포인터](../../appdemo2/src/view/cursorfeedback.cpp) | 마지막 입력 후 650 ms 동안 표시하고, 이후 350 ms 동안 약 33 ms 간격으로 불투명도를 낮춥니다. | 위치와 표시 순서를 맞추고 효과가 끝나면 숨깁니다. |

입력 순서가 중요한 버튼 반복과 [apptetris의 블록 낙하](../../apptetris/src/gameview.cpp)는 GUI 타이머를 유지합니다. 화면 표시가 늦어진 사이에 여러 차례의 낙하를 한꺼번에 적용하면 사용자가 다음 블록을 움직일 기회를 잃을 수 있습니다.

### 5.3. 이동·크기 조절 중의 갱신 시험

전달 경로를 선택하기 위해 Windows x64의 별도 데스크톱에서 Visual Studio 2026 디버그 빌드와 Cairo를 사용한 시험 프로그램을 실행했습니다. 두 워치의 타이머 주기는 각각 20 ms입니다. `SC_MOVE`와 `SC_SIZE`로 Windows 내부 루프를 500~516 ms 유지하고 각 조건을 5회씩 측정했습니다. 아래 수치는 실행 한 번당 윈도우의 픽셀 값이 바뀐 횟수입니다.

| 갱신 요청 방식 | 이동 중 | 크기 조절 중 |
| --- | ---: | ---: |
| `WatchGui`의 일반 타이머 | 0회 | 0회 |
| MainThread → `ExWatch::post()` | 0회 | 0회 |
| GUI Thread의 [`WM_TIMER`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-timer) | 15~16회 | 14~16회 |
| MainThread → `PostMessageW()` → GUI Thread의 `flush()` | 24회 | 24회 |

이 시험에서 `ExWatch::post()`로 보낸 작업은 Windows 내부 루프가 끝난 뒤에 처리됐습니다. 표는 전달 경로를 비교한 결과이며 실제 앱의 프레임 속도는 위젯 구성과 그리기 비용에 따라 달라집니다.

[appdemo2의 Windows 회귀 시험](../../libex2/exux/tests/appdemo2/win32.cpp)에서 `--move-size`를 지정하면 이동과 크기 조절을 차례로 시작합니다. 시험 프로그램은 [`GetGUIThreadInfo()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getguithreadinfo)로 GUI 스레드가 각 조작에 들어갔는지 확인합니다. 그 상태에서 초 표시 영역의 픽셀이 두 번 바뀌는지 검사한 뒤 Esc로 조작을 마칩니다.

Windows의 MSYS2 MINGW64 셸에서 `extk-1.2/`로 이동한 뒤 다른 `appdemo2`를 종료하고 다음 명령을 실행해주세요. 시험 중에는 마우스나 키보드로 윈도우를 조작하지 않습니다.

```sh
make -C appdemo2 -f win32.mk test WIN32_TEST_ARGS=--move-size
```

최종 앱은 Windows x64의 별도 데스크톱에서 다음과 같이 확인했습니다. 두 데모 모두 Cairo 디버그 빌드입니다.

| 대상 | 시험 조건 | 결과 |
| --- | --- | --- |
| `appdemo2` | Visual Studio 2026에서 3회, MSYS2 MINGW64에서 1회, `--move-size` 사용 | 매번 이동과 크기 조절 중에 각각 초 표시 영역이 두 차례 이상 바뀌었습니다. 이어서 크기 변경, 명령 파이프, 입력 기록, 캡처와 종료 시험을 통과했습니다. |
| `appdemo` | Visual Studio 2026에서 임시 시험 프로그램으로 `SC_MOVE`를 3회 실행 | 매번 이동 루프에서 약 55 ms 간격으로 22번 비교한 결과, 백버퍼 위젯의 검사 영역이 22번 모두 바뀌었습니다. 이 값은 프레임 속도를 나타내지 않습니다. |

이 경로는 Windows가 네이티브 메시지를 계속 처리할 때 동작합니다. GUI 콜백 자체가 오래 걸리거나 스레드가 다른 작업의 완료를 기다리면 화면 표시도 늦어집니다. 실제 마우스를 빠르게 움직일 때의 프레임 간격과 fb0 보드의 화면·터치 응답은 별도 확인이 필요합니다.

---
## 6. 두 데모의 실행 순서와 잠금

### 6.1. 시작부터 종료까지

[appdemo](../../appdemo/src/appdemo.cpp)와 [appdemo2](../../appdemo2/src/appdemo2.cpp)는 MainThread에서 환경과 공용 리소스를 준비하고 GUI Thread가 끝날 때까지 유지합니다. 윈도우 생성과 파괴, 위젯 콜백, 화면 출력은 GUI Thread에서 처리합니다. 아래 도식은 두 데모의 GUI 모드에서 정상적으로 시작해 종료하는 순서입니다.

![WatchApp이 환경과 리소스를 준비한 뒤 두 루프를 함께 실행하고 WatchGui가 윈도우를 정리한 뒤 합류하는 순서](img/11-07-watch-lifecycle.svg)

[도식 원본](img/11-07-watch-lifecycle.svg)

1. 프로그램 진입점에서 `ExApp::init()`에 `&gWatchApp`을 넘깁니다. `WatchApp::runApp()`은 `init(16, 0)`, `initEnv()`, `initRes()`를 차례로 호출합니다. `startup()`은 플랫폼과 앱에서 사용하는 입력원과 타이머를 등록합니다. 도식의 콘솔, FIFO, 소켓과 파이프는 Main Watch에서 다룰 수 있는 입출력의 예입니다. [appdemo의 Windows I/O 등록 예제](../../appdemo/src/watch.cpp)는 `initIomux()`에 있습니다.
2. [`ExApp::runGui()`](../../libex2/extk/exapp.cpp#L135-L159)가 GUI 스레드를 만들면 MainThread는 `process()`로 공통 입출력, 타이머와 워치 간에 게시한 작업을 처리합니다. GUI 준비가 끝날 때까지 MainThread가 기다리는 단계는 없습니다.
3. `WatchGui::runGui()`는 `startup()`과 표시 장치 초기화를 마치고 `WndMain`을 만듭니다. `start(gWatchApp)`으로 뷰의 애니메이션 타이머를 Main Watch에 연결한 뒤 `flush()`로 첫 화면을 표시하고 `ExMainLoop()`에 들어갑니다.
4. GUI 루프가 끝나면 뷰의 Main Watch 타이머를 먼저 중지합니다. 윈도우를 파괴하고 표시 장치와 GUI 입력을 정리한 뒤 진입 함수가 반환하면 [`GuiRun`](../../libex2/extk/exapp.cpp#L90-L132)이 Main Watch를 깨웁니다. MainThread는 워치 잠금을 풀고 `gui.fini()`에서 GUI 스레드의 종료를 기다립니다.
5. `ExApp::runGui()`가 반환하면 `WatchApp`은 `cleanup()`으로 공통 입출력과 타이머를 정리하고 `finiRes()`를 호출합니다. 저장 조건을 만족하면 `saveEnv()`를 호출한 뒤 `fini()`로 Main Watch를 정리합니다. 프로그램 진입점에서 `ExApp::fini()`를 호출하면 종료 처리가 끝납니다.

| 구분 | appdemo | appdemo2 |
| --- | --- | --- |
| 리소스 준비 | [필수 글꼴이나 이미지](../../appdemo/src/res.cpp)를 읽지 못하면 확보한 리소스를 정리하고 GUI를 시작하지 않습니다. | [리소스 경로](../../appdemo2/src/res.cpp)를 찾지 못해도 FreeType과 화면 설정을 초기화하고 실행합니다. |
| 환경 저장 | GUI 장치를 준비한 뒤에만 저장을 시도합니다. | 실제 표시 크기가 정해지면 `beginEnvSession()`으로 변경 기준을 갱신합니다. GUI 실행을 정상적으로 마쳤을 때 저장하며 저장에 실패하면 오류를 반환합니다. |

### 6.2. Win32 메시지 처리와 잠금

**메시지를 꺼내고 처리하는 동안 GUI 스레드의 `ExWatch` 잠금을 유지하고, 입출력과 메시지를 기다리는 동안 잠금을 풉니다.** [`PeekMessageW()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-peekmessagew)는 큐를 조회하는 도중에도 다른 스레드가 윈도우에 보낸 메시지를 처리할 수 있습니다. 이때 재진입한 윈도우 프로시저와 위젯 콜백에도 같은 잠금 조건이 필요합니다.

[ExPostMessage()](../../libex2/extk/exmessage.cpp#L209-L217)는 전역 큐에 메시지를 복사하고 `exWatchDisp`를 깨웁니다. 연속 게시가 한 번의 알림을 공유해도 [dispatch()](../../libex2/extk/exmodal.cpp#L18-L69)는 한 차례에 메시지를 최대 64건 처리하고 한도에 도달하면 워치를 다시 깨웁니다. Windows에서는 여덟 번째마다 네이티브 큐를 먼저 확인합니다.

| 실행 구간 | 잠금과 재진입 처리 |
| --- | --- |
| [`ExMsgFifo::filterImpl()`](../../libex2/extk/exmessage.cpp#L184-L207) | 내부 메시지 검사 후 FIFO 뮤텍스를 먼저 풉니다. GUI 스레드의 `ExWatch` 잠금을 유지한 채 네이티브 큐를 필터링하고 범위 밖의 `WM_QUIT`은 종료 코드와 함께 다시 게시합니다. |
| [`ExPeekMessage()`](../../libex2/extk/exmessage.cpp#L251-L266)와 [`dispatch()`](../../libex2/extk/exmodal.cpp#L18-L69) | 단일 스레드 호환 루프와 두 스레드의 GUI 루프에서 모두 호출자가 소유한 워치 잠금을 유지합니다. 메시지 조회, 변환, 디스패치와 [기본 처리](../../libex2/extk/exwproc.cpp#L386-L395) 앞뒤에서 `leave()`와 `enter()`를 호출하지 않습니다. |
| [`ExDialog::begin()`](../../libex2/exux/exdialog.cpp#L255-L304) | 마우스 메시지를 걸러낸 뒤 대화상자와 윈도우의 수명, 연결 관계, 표시 상태, 세션 중복과 핸들 변경을 다시 검사합니다. 콜백에서 대화상자를 숨기거나 파괴하면 새 세션을 연결하지 않습니다. |
| [워치의 대기 구간](../../libex2/excu/exwatch_w32.cpp#L139-L160) | Main Watch는 `WaitForMultipleObjects()`, GUI 루프는 `MsgWaitForMultipleObjectsEx()`로 대기합니다. 각 워치는 대기 전에 `leave()`로 잠금을 풀고 대기가 끝나면 `enter()`로 다시 획득합니다. |

다른 워치는 대상 워치의 잠금을 획득해 수명이 보장된 공유 상태를 바꿀 수 있습니다. `exWatchDisp`가 지정되면 그 워치에서만 [모달 루프를 등록하고 실행](../../libex2/extk/exmodal.cpp#L75-L88)합니다. 단일 스레드 GUI에서 보조 워치가 `guiloop()`을 호출해도 `WM_QUIT`를 꺼내지 않습니다. 다른 스레드는 핸들로 [응답하거나 취소](../../libex2/extk/exmodal.cpp#L132-L155)할 수 있습니다. 두 데모에서 GUI 스레드는 애니메이션 값을 복사할 때 Main Watch를 잠급니다. 이때 메인 스레드가 Main Watch를 잠근 채 GUI 스레드의 `ExWatch` 잠금을 기다리면 교착 상태에 빠질 수 있습니다. 이를 피하려고 [5.1절](#51-권장-구조)의 비동기 알림을 사용합니다.

### 6.3. 회귀 시험

Windows x64에서 Visual Studio 2026과 MSYS2 MINGW64로 빌드해 [메시지 처리 시험](../../libex2/exux/tests/win32/message.cpp)과 [이동·크기 조절 시험](../../libex2/exux/tests/appdemo2/win32.cpp)을 실행했습니다. 두 빌드 모두 단일 스레드와 두 스레드에서 메시지 조회 중 윈도우 프로시저의 잠금 소유권을 확인했습니다. 대화상자를 숨기면 `open()`과 `exec()`가 진입을 중단하고 다음 `exec()`가 정상 완료됐습니다. 대화상자를 파괴한 경우에도 새 세션이 남지 않았고, `WM_QUIT`의 종료 코드도 유지됐습니다. MSYS2에서 [5.3절](#53-이동크기-조절-중의-갱신-시험)의 명령으로 두 시험을 함께 실행할 수 있습니다.

Visual Studio 2026으로 두 데모의 별도 시험 사본을 빌드해 Win32 프레임 알림을 처리하는 도중 예외를 발생시켰습니다. 두 앱 모두 `EXIT_FAILURE`를 반환했고, appdemo2는 `saveEnv()`를 호출하지 않았습니다.

WSL Linux x86-64의 Xvfb에서 두 데모의 실행과 종료, 표시 장치 연결 실패, 리소스 누락, appdemo2의 녹화와 재생을 확인했습니다. appdemo는 Cairo와 EXGL로 각각 실행했습니다. fb0 구성은 메모리 캔버스와 모의 터치 입력으로 시험했으며 실제 보드의 화면과 터치 동작은 별도 확인이 필요합니다.

[cap]: https://github.com/chromium/chromium/blob/dce51f26ee8dd25ce856e6ce12d04ab45de686f3/ui/views/win/hwnd_message_handler.cc#L4182-L4271
[ws]: https://github.com/rust-windowing/winit/pull/4136
[gtkFast]: https://github.com/GNOME/gtk/blob/4.20.0/gdk/win32/gdkevents-win32.c#L2941-L2952
[gtkEnter]: https://github.com/GNOME/gtk/blob/4.20.0/gdk/win32/gdkevents-win32.c#L2741-L2799
[sdlit]: https://github.com/libsdl-org/SDL/blob/4efb4a0d95e8187a77f2574d197e6843e483c5bf/src/main/SDL_main_callbacks.c#L121-L135
[godot]: https://github.com/godotengine/godot/blob/4.6-stable/platform/windows/display_server_windows.cpp#L5958-L5977
[fix]: https://github.com/execunix/extk/commit/edebf03ecaa108bd1aa8dd0927e4d10a199ad23a
[two]: https://github.com/execunix/extk/commit/43029985a1de09180ef989f51dd639fba3910470
[one]: https://github.com/execunix/extk/commit/362dc9d6025bed8800b12cf5951f9fa3829c05df
[nested]: https://github.com/execunix/extk/commit/39421420ba8affa2b26ddbd42bdef3b4f83ea538
[lifo]: https://github.com/execunix/extk/commit/adb20fcf5647d06d298a5286ea2ffc44d6db99b9
[elwait]: https://github.com/electron/electron/blob/v35.0.0/shell/common/node_bindings_win.cc#L32-L49
[el]: https://github.com/electron/electron/blob/v35.0.0/shell/common/node_bindings.cc#L867-L940
[wake]: https://github.com/chromium/chromium/blob/dce51f26ee8dd25ce856e6ce12d04ab45de686f3/base/message_loop/message_pump_win.cc#L116-L190
[qpipe]: https://github.com/qt/qtbase/blob/v6.8.3/src/corelib/io/qwindowspipereader.cpp#L341-L381
[thread]: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-postthreadmessagew
[wait]: https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-waitformultipleobjects
[qthread]: https://github.com/qt/qtbase/blob/v6.8.3/src/corelib/kernel/qwineventnotifier.cpp#L161-L249
