# 윈도우 메시지 처리를 위한 스레드 설계

[개발 문서 목록](README.md) · [12. 모달 대화상자의 중첩 루프 보강과 완료 처리](12_Sync_Popup_Nested_Loop_Design.md) · [ExWatch API](../refdoc/ko/api/ExWatch.md) · [ExThread API](../refdoc/ko/api/ExThread.md)

2026-12-24 · `dev-test`의 `534132c` 기준 · **다음 버전 릴리스 때 반영 여부를 결정할 예정입니다.**

시험 코드와 패치, 실행 기록은 임시 디렉터리 `wip/main-watch/`에 두었다가 삭제했습니다. 본문의 시험 결과는 삭제 전에 기록한 값입니다.

---
## 1. 원인

현재 Windows 구현에서 윈도우 테두리를 잡은 채 멈춰 있으면, 화면 메시지는 계속 오가도 Main Watch의 타이머와 I/O 콜백은 조작이 끝날 때까지 늦어질 수 있습니다.

[Main Watch의 반복문](../../libex2/exwatch.cpp#L446-L529)은 메시지 처리 → 타이머 호출 → 화면 출력과 자원 회수 → I/O 대기 순으로 진행합니다. `DispatchMessageW()`에서 [`DefWindowProcW()`](../../libex2/exwproc.cpp#L377-L388)가 [이동·크기 조절 루프](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-entersizemove)에 들어가면 메인 스레드는 첫 단계에서 빠져나오지 못합니다. [`MsgWaitForMultipleObjectsEx()`](../../libex2/exwatch_w32.cpp#L149-L174)에 도달하지 않으므로 대기 시간을 줄이거나 `evWake`를 설정해도 다음 단계는 실행되지 않습니다.

모달 대화상자가 Main Watch를 중첩해 실행할 때의 문제는 [12. 모달 대화상자의 중첩 루프 보강과 완료 처리](12_Sync_Popup_Nested_Loop_Design.md)에서 다룹니다.

---
## 2. 검토안

### 2.1. 검토 전제와 비교 기준

`libex2`는 기존 API와 문서화된 동작을 유지한다는 전제로 검토했습니다. 비교 기준은 콜백 실행 스레드와 순서, 유휴 시 폴링 비용, 기존 앱의 수정 범위입니다. 실험 패치는 시험용 복사본에만 적용했습니다.

### 2.2. 환경별 재현과 입력 처리

| 환경 | 조작과 관찰 결과 | 공통 처리로 넘기기 전 확인할 사항 |
| --- | --- | --- |
| Windows | Wine 10.0에서 자식 윈도우에 `SC_SIZE`를 보내 약 1.2초간 유지했습니다. 기준 루프 5회 모두 조절 중 50ms 주기 작업과 I/O 처리가 0건이었습니다. | [윈도우 프로시저](../../libex2/exwproc.cpp#L407-L515)의 생성·파괴와 캡처 해제 처리, 원래 폭의 `WPARAM`, 즉시 돌려줘야 하는 `LRESULT`는 그대로 둡니다. 모든 메시지를 내부 큐로 넘기면 동기 응답이 달라집니다. |
| Linux X11 | 이동·크기 조절은 Openbox가 별도 프로세스에서 추적합니다. Xvfb와 Openbox 시험에서 이동 5회와 크기 조절 5회 모두 버튼을 놓기 전에 시계가 바뀌었습니다. | 같은 Display의 이벤트 큐는 한 곳에서 읽습니다. 대기 전에 [Xlib에 남은 입력](../../appdemo2/src/watch.cpp#L266-L295)을 확인하고 입력기와 앱 필터의 처리 순서를 지킵니다. 시험은 최악의 지연 시간을 측정하지 않았습니다. |
| Linux fb0 | 전체 화면 윈도우 하나만 쓰므로 사용자가 크기를 조절하는 경우는 설계에서 제외했습니다. | [생성 시 최초 크기 통지](../../libex2/exwindow.cpp#L397-L430)는 유지합니다. 호스트 시험과 실제 보드의 화면 출력·터치 확인을 구분합니다. |

캡처 상실과 [터치 입력 유실](../../appdemo2/src/watch.cpp#L305-L315)은 취소로 처리해 버튼이 눌린 것으로 처리되지 않게 합니다. 휠 좌표와 이동량, 단축키, 확정 문자열은 플랫폼과 관계없이 앱에 같은 의미로 전달합니다. 네이티브 값의 해석은 [Windows의 휠 변환](../../appdemo2/src/view/wndmain.cpp#L217-L247)과 [X11의 키·휠 처리](../../appdemo2/src/watch.cpp#L142-L165)처럼 플랫폼별 코드에 남깁니다.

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

- 독립 Win32 시험에서는 Wine 10.0에서 약 1.2초 동안 보조 대기 방식이 50ms 주기 작업을 매번 24회 처리했습니다. 5회 기록에서 폴링은 0회, UI 알림은 25~27회였습니다. 호출 횟수만 비교했고 CPU 사용률은 측정하지 않았습니다. 재현 스크립트는 따로 없으며, `user32`를 링크한 C++17 콘솔 프로그램을 Wine 10.0에서 실행한 기록입니다. 조절 중에만 대기를 위임하는 방식을 코어에 통합한 시험은 아직 없습니다.

### 2.5. Window Thread 분리 시험

**비클라이언트 영역의 이동·크기 조절 중에도 Main Watch는 계속 실행됐습니다. 다만 모든 윈도우 메시지를 Main Watch에 비동기로 넘겨 기존 동작을 보장할 수는 없습니다.** 시험에서 윈도우 프로시저의 호출 기록은 모두 전달됐습니다. OS에 게시한 입력 중 일부는 프로시저까지 오지 않았고, 호출자가 즉시 받아야 하는 결과는 복사본으로 돌려줄 수 없었습니다.

[윈도우 클래스](../../libex2/exwindow.cpp#L718-L735)에 등록한 [`DefWndProc(HWND, …)`](../../libex2/exwproc.cpp#L488-L515)는 [`DispatchMessageW()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-dispatchmessagew)가 **반환되기 전에** 호출됩니다. 시험에서는 이 프로시저가 돌려준 값 73을 바깥 호출에서 확인했습니다. 기본 처리가 필요한 메시지는 프로시저 안에서 `DefWindowProcW()`로 넘깁니다. 이 함수가 [이동·크기 조절 루프](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-entersizemove)를 실행하면 바깥 `GetMessageW()` 루프는 다음 반복으로 넘어가지 못해도 안쪽 루프에서 같은 프로시저를 다시 호출할 수 있습니다. `CreateWindowExW()`가 반환되기 전에도 `WM_NCCREATE`와 `WM_CREATE`가 들어왔습니다. 이들 호출까지 관찰하려면 **등록된 윈도우 프로시저의 진입부**에서 기록해야 합니다.

시험 프로그램은 Main Watch에 `ExMsg`·`ExTimer`·IoMux·중첩 `modalBlock()`을 두고, 일반 스레드 하나가 최상위 윈도우를 만들고 `GetMessageW()` → `TranslateMessage()` → `DispatchMessageW()`를 실행하게 했습니다. Window Thread에서 `WM_SYSCOMMAND`로 크기 조절과 이동을 각각 시작하고 약 800ms 후 Main Watch에서 Esc를 게시했습니다. 대조군에서는 같은 프로시저가 `Sleep(800)`으로 메시지 처리를 멈췄습니다.

| 시험 조건 | Main Watch에서 매회 실행한 작업 | 프로시저 진입 기록과 Main Watch 수신 결과 |
| --- | --- | --- |
| 크기 조절 3회 | 25ms 타이머 32회, I/O 1건, 내부 메시지 1건 | 전체 180건 모두 수신. 조절 중 진입한 59건 중 55건을 조절이 끝나기 전에 읽었습니다. |
| 이동 3회 | 25ms 타이머 32회, I/O 1건, 내부 메시지 1건 | 전체 162건 모두 수신. 이동 중 진입한 48건 중 43건을 이동이 끝나기 전에 읽었습니다. |
| Window Thread 정지 3회 | 25ms 타이머 31~32회, I/O 1건, 내부 메시지 1건 | 전체 147건 모두 수신. 멈춰 있는 동안 새로 진입한 메시지는 0건이었습니다. |

- **전달 순서와 시점** — 프로시저에 들어올 때마다 메시지 번호와 순번, 필요한 값을 복사해 [`ExPostMessage()`](../../libex2/exmessage.cpp#L151-L168)로 보냈습니다. 이동·크기 조절 6회에서 생성부터 파괴까지 342건의 순번과 종류별 건수가 모두 일치했습니다. `WM_ENTERSIZEMOVE` 처리 후부터 `WM_EXITSIZEMOVE` 진입까지 기록한 107건 중 98건은 종료 표시 전에, 9건은 그 뒤에 Main Watch가 읽었습니다. 107건에는 종료 메시지 6건도 포함됩니다. 진입 기록을 모두 받았다는 결과만으로 조작 중 처리가 모두 끝났다고 볼 수는 없습니다.
- **응답 시간** — 시작 약 100ms 후에 게시한 `WM_APP + 51`을 Main Watch가 다시 받기까지 이동·크기 조절 중에는 0~3ms, 정지 대조군에서는 700~702ms가 걸렸습니다. `GetTickCount64()`의 측정값입니다. 9회 모두 250~252ms에 안쪽 모달 해제를 요청했고, Window Thread의 조작이나 정지가 끝나기 전에 호출자가 복귀했습니다. I/O는 Window Thread가 시작 시 한 번 설정한 자동 리셋 이벤트입니다.
- **프로시저에 오지 않는 메시지** — 이동·크기 조절 6회 모두 `PostMessageW()`로 게시한 F8과 Esc의 `WM_KEYDOWN`은 프로시저에 오지 않았습니다. F8의 `WM_KEYUP`은 6회 모두 도착했습니다. 정지 대조군에서는 정지가 풀린 뒤 F8의 `WM_KEYDOWN`과 `WM_KEYUP`이 모두 왔습니다. 이 결과는 Wine에서 합성한 입력에 한정됩니다. [`WM_QUIT`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-quit)은 9회 모두 `GetMessageW()`에서 확인했고 프로시저에는 오지 않았습니다.
- **반환 전에 끝낼 처리** — [`WM_GETMINMAXINFO`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-getminmaxinfo)의 최소 너비를 9로 초기화해 두 번 질의했습니다. 첫 질의에서 Main Watch는 복사된 값 9를 읽고 시험 결과로 317을 기록했습니다. 호출자가 읽은 원본은 9였습니다. 둘째 질의에서 [현재 코드처럼 원본을 갱신](../../libex2/exwproc.cpp#L129-L140)하자 호출자는 317을 받았습니다. 또 Win64의 `WPARAM` 값 `0x1234567887654321`은 [`ExMsg::wParam`](../../libex2/exmessage.h#L235-L253)에 `0x87654321`로 남았습니다. 포인터가 가리키는 데이터의 수명과 인수의 폭을 메시지별로 확인해야 합니다.

실행 기록 9회는 Linux x86-64에서 MinGW-w64와 Wine 10.0, Xvfb를 사용해 얻었습니다. `extk-1.2/`에서 `bash wip/main-watch/window_thread.sh .`로 실행했습니다. [기존 IoMux의 `WaitForMultipleObjects()` 분기](../../libex2/exwatch_w32.cpp#L149-L174)를 켜고 임시 복사본의 `dispatch()`에서 네이티브 큐 조회를 뺐습니다. 실제 클래스 등록 코드와 Win32용 `DefWndProc`를 사용했고 위젯 콜백과 렌더링은 시험 코드로 대체했습니다. `SetWindowPos()`와 `UpdateWindow()`로 유도한 `WM_SIZE`·`WM_PAINT`의 진입도 확인했습니다. Windows 실기에서의 마우스 조작, 화면 표시, 부하가 큰 상황의 무손실 전달은 검증 범위에 포함되지 않습니다.

새 Wine 환경에서 같은 시험을 반복한 기록에서도 이동·크기 조절 6회 동안 매회 타이머 32회, I/O 1건, 내부 메시지 1건을 처리했습니다. 전체 호출 기록은 324건으로 달라졌고 모두 순서대로 도착했습니다. 프로시저 호출 횟수 자체는 고정값이 아니므로 실행마다 그때의 호출과 수신을 대조합니다.

### 2.6. 메시지별 처리 위치와 잠금 범위

**반환 전에 Windows가 받아야 하는 값은 Window Thread에서 결정합니다. 위젯과 앱의 후속 처리는 Main Watch에 보냅니다.** 한 메시지에도 이 두 단계가 함께 있을 수 있습니다. Window Thread가 Main Watch와 공유하는 데이터를 직접 읽거나 바꿔야 할 때만 [`exWatchDisp->enter()`와 `leave()`](../../libex2/exwatch.h#L190-L192)로 그 구간을 보호합니다. 아래 표는 스레드를 분리했을 때의 설계안입니다.

| 메시지 | Window Thread에서 즉시 처리 | `enter()`·`leave()`로 보호할 부분 | Main Watch에 전달할 내용 |
| --- | --- | --- | --- |
| `WM_SIZE`·`WM_MOVE` | 변경된 크기·위치와 최소화 여부를 복사합니다. | 값만 보낼 때는 없습니다. | [캔버스 크기 변경과 레이아웃](../../libex2/exwproc.cpp#L150-L180), 다시 그리기를 실행합니다. |
| `WM_MOUSEMOVE`·버튼·휠 | [좌표와 휠 이동량](../../libextk/ethost_w32.cpp#L112-L132)을 변환하고 필요한 시점에 `SetCapture()`·`ReleaseCapture()`를 호출합니다. | OS 캡처와 좌표 변환에는 없습니다. | 좌표·버튼·시각을 순서대로 보냅니다. [대상 위젯과 누름 상태, 반복 타이머](../../libex2/exwproc.cpp#L181-L266)는 Main Watch가 관리합니다. |
| `WM_CAPTURECHANGED`·`WM_CANCELMODE`·포커스 상실 | 캡처·포커스가 바뀐 사실을 기록하고 필요한 OS 처리를 마칩니다. | [기존 `getPressed()`](../../libex2/exwproc.cpp#L497-L514) 조회를 제거합니다. 앞선 누름이 아직 큐에 있으면 잠가도 상태가 오래된 값입니다. | 앞선 누름·뗌과 같은 큐에 넣고 남은 누름만 [클릭 없이 취소](../../libex2/exwproc.cpp#L287-L318)합니다. |
| `WM_KEYDOWN`·`WM_KEYUP`·`WM_CHAR` | 키와 수식 키 상태, 문자와 반복 정보를 복사합니다. 시스템 키의 기본 처리는 여기서 결정합니다. | 복사에 필요하지 않습니다. | [단축키·모달 입력·위젯 포커스](../../appdemo2/src/view/wndmain.cpp#L278-L314)와 키 반복 상태를 처리합니다. |
| `WM_IME_SETCONTEXT`·`WM_IME_COMPOSITION` | [표시 플래그를 수정하고 입력기에서 문자열을 복사](../../libextk/ettextinput.cpp#L436-L508)합니다. 확정 문자열을 처리했으면 기본 처리에 의한 이중 입력을 막습니다. | 입력 대상의 세대 번호나 커서 위치를 공유할 때 그 값만 읽습니다. | 확정·조합 문자열과 커서 위치를 넘깁니다. 확정 콜백 후 입력 대상이 그대로인지 다시 확인합니다. |
| [`WM_NCHITTEST`](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-nchittest)·`WM_GETMINMAXINFO`·[`WM_SIZING`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-sizing) | 판정값을 반환하거나 원본 구조체를 갱신합니다. 기본 테두리 판정은 OS에 맡깁니다. | 사용자 지정 영역·가변 제한값을 공유할 때 그 값만 복사합니다. [코어 상수](../../libex2/exwproc.cpp#L16-L17)와 [EtHost의 고정값](../../libextk/ethost_w32.cpp#L144-L149)에는 필요하지 않습니다. | 필요하면 판정 결과나 확정된 크기만 알립니다. 원본 포인터는 넘기지 않습니다. |
| `WM_NCLBUTTONDOWN`·[`WM_SYSCOMMAND`](https://learn.microsoft.com/en-us/windows/win32/menurc/wm-syscommand)·[`WM_WINDOWPOSCHANGED`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-windowposchanged) | 기본 동작과 이동·크기 조절은 `DefWindowProcW()`에 맡깁니다. 위치 변경의 기본 처리를 생략하면 `WM_SIZE`·`WM_MOVE`가 생기지 않을 수 있습니다. | **기본 프로시저를 호출하기 전에 잠금을 모두 풉니다.** | 필요하면 `WM_ENTERSIZEMOVE`·`WM_EXITSIZEMOVE`와 변경 결과를 알립니다. |
| [`WM_PAINT`](https://learn.microsoft.com/en-us/windows/win32/gdi/wm-paint)·`WM_ERASEBKGND` | `BeginPaint()`·완료 프레임 출력·`EndPaint()`를 실행합니다. 배경을 지웠는지도 즉시 답합니다. | 완료 프레임의 참조와 크기를 확보합니다. 잠금을 푼 뒤에도 출력이 끝날 때까지 픽셀의 수명과 내용을 보장합니다. | 필요한 갱신 영역을 보냅니다. [첫 프레임 렌더링](../../appdemo2/src/lcdout.cpp#L119-L132)도 Main Watch에 둡니다. |
| [`WM_CLOSE`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-close) | 종료 확인이 필요하면 요청을 게시하고 0을 반환해 기본 파괴를 보류합니다. 승인 통지가 오면 소유 스레드가 파괴합니다. | 윈도우별 요청 번호를 소유 스레드에서 관리하면 없습니다. | [닫기 승인 또는 거절](../../libextk/ethost_w32.cpp#L133-L137)을 결정합니다. 이미 닫혔거나 다시 열린 윈도우에는 이전 승인을 적용하지 않습니다. |
| `WM_NCCREATE`·`WM_CREATE`·`WM_DESTROY`·`WM_NCDESTROY` | 생성 성공 여부를 즉시 반환하고 파괴 시 네이티브 연결을 정리합니다. | [기존 공용 매핑](../../libex2/exwproc.cpp#L407-L442)을 유지하면 `HWND` 연결·해제와 세대 변경만 보호합니다. | 생성·파괴 결과를 보냅니다. 위젯 초기화와 회수는 Main Watch에서 처리하고 `WM_QUIT`은 별도로 전달합니다. |
| [`WM_GETTEXT`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-gettext)·`WM_SETTEXT` | 기본 처리에 맡기거나 호출자의 버퍼와 반환값을 즉시 채웁니다. | 윈도우 제목을 Window Thread가 소유하면 없습니다. 공유 문자열을 쓸 때만 내용을 복사합니다. | 필요한 경우 제목 변경 결과만 알립니다. |
| [`WM_COPYDATA`](https://learn.microsoft.com/en-us/windows/win32/dataxchg/wm-copydata) | 반환 전에 데이터를 복사하고 수락 여부를 답합니다. | 독립된 복사본으로 보낼 때는 없습니다. | 수락이 명령 접수를 뜻할 때만 후속 작업을 넘깁니다. 실행 성공까지 요구하면 접수만으로 성공을 반환할 수 없습니다. |
| 앱 전용 `WM_APP + n` | 반환값과 소유권이 정해진 메시지만 분류합니다. 포인터가 있으면 유효할 때 내용을 복사합니다. | 자체 소유 값은 필요 없습니다. 공유 객체를 쓰면 유효성 확인과 수명 확보만 보호합니다. | 비동기 명령은 값으로 전달합니다. 호출자가 처리 결과를 기다리는 명령은 별도 응답 규약이 필요합니다. |

[`WM_NCCALCSIZE`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-nccalcsize)나 [`WM_WINDOWPOSCHANGING`](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-windowposchanging)에서 영역이나 위치를 조정할 때도 원본을 반환 전에 갱신합니다. 변경이 끝난 뒤의 통지는 값만 복사해 전달할 수 있습니다.

**잠금으로 해결되지 않는 경우**도 있습니다. [`EtDialog`의 세션 목록](../../libextk/etdialog.cpp#L63-L71)은 `thread_local`이므로 Window Thread에서 잠금을 얻어도 Main Watch의 모달 상태를 볼 수 없습니다. [일반 필터와 핸들러](../../libex2/exwproc.cpp#L452-L469)는 Main Watch에 둡니다. 필터가 원래 호출의 `LRESULT`를 바꾸거나 기본 처리를 취소해야 한다면, 그 판단을 Window Thread 전용 코드로 분리할 수 있는지 먼저 확인합니다.

[`ExPostMessage()`](../../libex2/exmessage.cpp#L151-L168)는 [큐 자체의 잠금](../../libex2/exmessage.h#L281-L306)으로 데이터를 넣고 Main Watch를 깨웁니다. 게시를 위해 Main Watch 잠금을 따로 얻을 필요는 없습니다. Window Thread는 공유값 복사를 마치면 `leave()`한 뒤 OS 호출이나 게시를 실행합니다. 반대 방향으로도 Main Watch가 잠금을 쥔 채 [`setTitle()`](../../libex2/exwindow.cpp#L274-L280)을 호출하면 [`SetWindowTextW()`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowtextw)가 보낸 `WM_SETTEXT`의 처리를 기다릴 수 있습니다. 그 프로시저에서 다시 같은 잠금을 기다리면 양쪽이 멈춥니다.

### 2.7. 잠금 범위에 따른 크기 조절 시험

같은 Wine 환경에서 `SC_SIZE`를 약 800ms 동안 유지하고 두 방식을 각각 3회 비교했습니다. Main Watch에서 25ms 타이머를 먼저 시작했습니다. Window Thread가 진입 알림을 게시하고 I/O 이벤트를 설정한 다음 `WM_GETMINMAXINFO`로 최소 너비를 질의했습니다. 대조군에서도 조절이 끝나도록 시험용 스레드가 Esc를 게시했습니다.

- **공유값만 복사한 경우** — 최소 너비를 읽을 때만 잠근 뒤 원본에 317을 썼습니다. 조절 중 타이머가 32~33회 실행됐고 진입 알림은 0ms, I/O는 0~1ms에 처리됐습니다.
- **기본 처리 전체를 잠근 경우** — `DefWindowProcW()` 전후로 잠근 상태에서 같은 질의에 317을 반환했습니다. 조절 중 타이머는 0회였습니다. 진입 알림은 803~807ms, I/O는 803~806ms 뒤에 처리됐습니다. [재귀 잠금](../../libex2/exevent.cpp#L113-L161)이라 안쪽 질의가 `leave()`해도 바깥 잠금이 남았습니다.

실행 기록 6회는 `extk-1.2/`에서 `bash wip/main-watch/window_thread.sh . locks`로 얻었습니다. 시간은 조절 진입을 기준으로 `GetTickCount64()`로 측정했습니다. 0ms는 같은 눈금에서 측정됐다는 뜻입니다. 이 시험은 잠금 범위의 영향을 비교합니다. 제품 적용 전에는 [`ExMutex::owner`가 일반 `DWORD`인 점](../../libex2/exevent.h#L49-L60)과 [커널 뮤텍스 획득 전 소유자를 읽는 경로](../../libex2/exevent.cpp#L128-L134)도 점검해야 합니다. 여러 스레드가 동시에 접근할 때 C++ 데이터 경쟁이 생길 수 있습니다.

### 2.8. libex2의 API 호환 범위

- 스레드 구성을 바꿔도 [`ExModalBlock()`과 `ExModalUnblock()`](../../libex2/exapp.cpp#L87-L95)의 원형과 결과 포인터, `ExPostMessage()`의 순서, `ExTimer`와 I/O 콜백의 실행 스레드는 바꾸지 않습니다. `ExModalCtrl`의 해제 처리 보강은 12번 글의 [침입형 `ExModalCtrl` 검토](12_Sync_Popup_Nested_Loop_Design.md#35-침입형-exmodalctrl-검토)에서 다룹니다. 새 오버로드를 추가할 때는 파생 클래스에서 함수 주소를 추론하는 기존 소스와 충돌하지 않는지 확인합니다.
- `ioAdd()` 등의 API는 성능을 위해 매개변수 유효성 검사를 기본적으로 생략합니다. **중복 fd는 `exassert` 메시지로만 진단합니다.** `exassert`는 메시지를 출력할 뿐 실행을 멈추지 않습니다. 등록 자체는 단언 밖에서 실행하고, 중복을 찾기 위한 탐색은 추가하지 않습니다. 처음 등록할 때는 `ioAdd()`, 바꿀 때는 `ioMod()`, 해제할 때는 `ioDel()`을 씁니다.
- [한국어](../refdoc/ko/api/ExWatch.md#ioadd)와 [영어](../refdoc/en/api/ExWatch.md#ioadd) 레퍼런스에 적힌 중복 등록 결과도 그대로 둡니다. [Linux](../../libex2/exwatch.cpp#L169-L194)는 기존 콜백을 유지하고 `false`를, [Windows](../../libex2/exwatch_w32.cpp#L94-L116)는 콜백을 교체하고 `true`를 반환합니다. 중복 금지 단언은 그것을 전제로 하는 호출부에만 두고, [기존 호출](../../libextk/tests/connection.cpp#L357-L361)은 멈추지 않게 합니다.
- **공통 시험** — Windows와 Linux의 이벤트 처리가 같은 결과를 내는지 시험 프로그램 하나로 확인했습니다. 세 번 신호한 이벤트를 I/O 콜백 한 번에서 처리하고, 수명이 만료된 수신자를 섞어 게시한 메시지 중 유효한 것만 받고, 작업 스레드가 게시한 메시지로 안쪽 모달을 해제하는 시나리오입니다. fb0·X11의 기본 `epoll`, fb0의 `ppoll`·`epoll2`, Wine Win64의 5개 구성에서 5회씩 실행해 누적된 신호 3개를 한 번에 소비하고, 유효한 메시지 2건과 중첩 복귀를 확인했습니다.
- **`invoke(0)`의 차이** — 대기 없이 준비 상태만 확인하려고 `invoke(0)`을 호출하고 100ms 뒤에 신호를 보낸 별도 시험에서, [기본 Linux `epoll`](../../libex2/exwatch.cpp#L239-L265)을 쓰는 fb0·X11 구성은 100ms를 기다린 뒤 신호를 소비했고 `ppoll`·`epoll2`·Wine Win64는 즉시 복귀했습니다. 기본 구현은 [`timerfd`에 0을 설정](../../libex2/exwatch.cpp#L124-L134)하면 타이머가 해제되어 다른 입력이 올 때까지 기다리기 때문입니다. 따라서 공통 비차단 처리에 `invoke(0)`을 그대로 쓰면 안 됩니다.

### 2.9. 알림과 I/O의 경계 조건

| 상황 | 잘못 처리했을 때의 영향과 대응 |
| --- | --- |
| 내부 메시지만 들어오거나 다음 타이머 기한이 바뀜 | 외부 I/O만 기다리면 새 작업을 놓칩니다. [내부 메시지 게시](../../libex2/exmessage.cpp#L149-L179), 가장 이른 기한 변경, 등록 변경과 종료도 대기자에게 알려야 합니다. I/O가 연달아 와도 타이머 만료 시각을 확인합니다. |
| 게시 실패·중복 알림·늦은 알림 | [스레드 메시지][thread]는 중첩 루프에서 유실될 수 있습니다. 전용 윈도우로 알림을 보내고 실제 작업은 별도로 보관합니다. 게시에 실패하면 게시 표시만 되돌려 다시 시도하고, 이전 조작의 늦은 알림은 세대 번호로 걸러냅니다. |
| 자동 리셋·수동 리셋·소유권이 있는 핸들 | 자동 리셋 이벤트는 대기에 성공한 순간 이미 소비되므로 다시 조회하지 않습니다. 수동 리셋 이벤트는 완료 처리와 재개 확인이 끝날 때까지 대기 대상에서 뺍니다. 디렉터리 변경 알림은 다음 감시를 다시 요청해야 하고, 뮤텍스는 소유 스레드가 기다리도록 남깁니다. |
| 유형 불명·대기 슬롯 부족·대기 실패 | `ioAdd()`의 인수만으로는 핸들의 종류를 알 수 없으므로 대기 주체를 바꿔도 되는 핸들만 넘깁니다. 제어·종료 신호도 [대기 한도][wait]에 포함하되 기존 등록 용량은 줄이지 않습니다. 넘길 수 없거나 `WAIT_FAILED`가 나면 그 감시는 기존 루프로 되돌리고, 조절 중에는 늦어질 수 있다는 한계로 남깁니다. |
| 콜백 교체·등록 해제·핸들 재사용 | 핸들 값과 등록 번호, 콜백 버전을 구분합니다. 교체 전 콜백이 반환한 `Ex_Remove`가 새 등록을 지우거나, 재사용된 핸들에 이전 신호가 전달되면 안 됩니다. 핸들은 [Qt의 대기 해제][qthread]처럼 대기자가 빠진 것을 확인한 뒤 닫습니다. |
| 명령 큐 포화·부분 읽기·재연결 | [Linux FD 읽기](../../appdemo2/src/watch.cpp#L535-L569)와 [Windows 파이프 완료](../../appdemo2/src/watch.cpp#L942-L969)는 따로 두고 [줄 조립·명령 순서](../../appdemo2/src/watch.cpp#L456-L521)는 공유합니다. 큐가 가득 차면 생산을 멈추고, 재개할 때는 게시하지 못한 건부터 보냅니다. 마지막 명령을 처리한 뒤 읽기를 재개하고 [종료 시 취소 완료](../../appdemo2/src/watch.cpp#L1003-L1021)를 기다립니다. |

[현재 Windows 등록 코드](../../libex2/exwatch_w32.cpp#L94-L146)는 등록·수정·해제 시 별도의 대기자에게 변경을 알리지 않습니다. 현행 단일 스레드 구조에서는 메인 스레드가 기본 프로시저 안에 머무는 동안에도 Main Watch 잠금을 보유합니다. [`dispatch()`](../../libex2/exwatch.cpp#L446-L485)가 잠금을 쥔 채 `DispatchMessageW()`를 호출하고, [`DefWindowProcW()`](../../libex2/exwproc.cpp#L377-L388) 앞뒤의 `leave()`·`enter()`는 주석 처리돼 있기 때문입니다. 따라서 보조 스레드가 그 잠금을 얻어야만 등록 해제를 완료하는 구조는 교착 위험이 있습니다.

### 2.10. 이동·크기 조절 중 대기만 위임하는 안

윈도우와 위젯을 한 스레드에 유지해야 할 때 검토한 방식입니다. Windows가 전용 윈도우에 알림을 전달하는 구간에서만 메인 스레드가 작업을 진행할 수 있습니다.

1. **일반 루프를 유지합니다.** Windows는 기존 메시지 대기를, Linux는 기존 I/O 대기를 그대로 씁니다. 내부에서만 기한까지 기다리는 처리와 준비된 작업을 전달하는 처리를 나눕니다. 별도로 실행하는 [`ExWatch::process()`](../../libex2/exwatch.cpp#L410-L437)의 훅과 실행 방식도 유지합니다.
2. **조절이 시작되면 대기만 넘깁니다.** `WM_ENTERSIZEMOVE`에서 [`appdemo2` 파이프 완료 이벤트](../../appdemo2/src/watch.cpp#L984-L999)처럼 특성을 확인한 핸들과 다음 만료 시각(절대 시각)을 보조 스레드에 넘깁니다. 한 핸들은 한 스레드만 기다립니다. 보조 스레드는 `WaitForMultipleObjects()`로 종료·변경·I/O를 기다리며, 가장 가까운 타이머 기한을 대기 시간 상한으로 씁니다. 내부 메시지 도착이나 기한 변경도 제어 이벤트로 알립니다.
3. **준비된 작업만 메인에서 처리합니다.** 보조 스레드는 준비 결과를 저장하고 미처리 알림이 없을 때만 전용 윈도우에 `PostMessageW()`로 `WM_ExEvWake`를 게시합니다. 이때 Main Watch 잠금이나 동기식 `SendMessageW()`에는 의존하지 않습니다. 메인 스레드는 내부 메시지·만료 타이머·준비된 I/O를 짧게 처리하고, 수명과 종료 상태를 다시 확인합니다. 안전한 시점에 화면을 갱신하고, 처리가 끝난 입력원만 다시 감시 대상에 넣습니다. 같은 호출에 재진입하면 다음 처리 요청만 남기며, 알림 표시를 지운 뒤에 새 작업이 있는지 다시 확인합니다.
4. **종료와 복귀를 구분합니다.** 알림을 처리하는 동안에는 `dispatch()`나 `modalBlock()` 전체를 다시 호출하지 않습니다. 현재 모달이 해제되면 그 호출의 처리를 멈추고, 결과를 복사한 뒤 기존 `modalBlock()`의 안전한 지점에서 `collect()`를 실행합니다. `WM_EXITSIZEMOVE`에서는 보조 스레드가 이미 소비한 신호를 넘겨받고 대기 주체를 메인 스레드로 되돌립니다. 핸들은 감시 해제를 확인한 뒤에 닫습니다.

다음 그림은 이 안을 기준으로 Linux와 공유할 처리 범위를 보여줍니다.

![Windows와 Linux의 입력 처리, Main Watch와 앱의 역할](img/11-01-shared-events.svg)

[도식 원본](img/11-01-shared-events.svg)

이동·크기 조절 중의 처리 순서는 다음과 같습니다.

![이동·크기 조절 중 Main Watch와 대기 스레드의 처리 순서](img/11-02-main-watch.svg)

[도식 원본](img/11-02-main-watch.svg)

### 2.11. 대기를 항상 보조 스레드에 두는 안

앞의 안을 이동·크기 조절 구간에 한정하지 않고 항상 적용한 구성입니다. 윈도우와 모든 콜백은 메인 스레드에 두고, IoMux의 핸들 대기와 타이머 기한 대기만 보조 스레드로 옮깁니다. 보조 스레드는 기다렸다가 메시지 전용 윈도우에 깨우기 메시지를 게시하고, 메인 스레드는 그 메시지를 꺼내는 어느 루프에서든 콜백을 실행합니다. 2026-12-24에 C++17 예제로 구현해 현재 구조와 Wine에서 비교했고, 라이브러리와 앱 소스는 변경하지 않았습니다.

- **보조 스레드가 기다리기만 하고 메인 스레드가 실행하면, 이동·크기 조절 중에도 타이머와 I/O가 멈추지 않습니다.** 약 800ms 크기 조절 동안 25ms 타이머가 32회, 50ms I/O가 15~16회 실행됐습니다. 현재 구조와 같은 단일 대기에서는 둘 다 0회였습니다.
- **윈도우와 콜백이 한 스레드에 남으므로 Window Thread 안의 스레드 친화성 문제가 생기지 않습니다.** 크기 조절 중 타이머 콜백에서 호출한 `DestroyWindow()`는 성공했고 `SetWindowTextW()`는 65~303µs 걸렸습니다.
- **콜백이 중첩 루프를 열어도 정확하게 동작하려면 세 규칙이 필요합니다.** 실행 중인 대상은 대기에서 빼고, 콜백 전에 다음 기한을 알리고, 남은 작업이 있으면 깨우기를 하나 남겨 둡니다. 세 규칙을 넣은 예제는 중첩 루프 안에서도 재진입 0회, 타이머 최대 간격 26.1ms였습니다.
- **비용은 이벤트마다 게시 메시지 1건입니다.** I/O 평균 지연은 0.14~1.27ms, 같은 조건의 현재 구조는 0.04~0.52ms였고 회차마다 편차가 커서 차이가 일정하지 않았습니다. 모두 Wine 10.0과 Xvfb에서 측정했으며 실제 Windows에서는 시험하지 않았습니다.

#### 2.11.1. 보조 스레드 대기의 구조

![메인 스레드에서 콜백 A가 연 중첩 루프 안의 onWake()가 타이머와 I/O 콜백을 실행하고, 보조 스레드는 대기와 깨우기 게시만 맡는 구조](img/11-03-aux-wait-handoff.svg)

[도식 원본](img/11-03-aux-wait-handoff.svg)

| 스레드 | 하는 일 | 하지 않는 일 |
| --- | --- | --- |
| 메인 스레드 | 윈도우 생성·파괴, 메시지 디스패치, 타이머·I/O·위젯 콜백, 모달 루프, 화면 갱신 | 핸들 대기 |
| 보조 스레드 | 제어 이벤트와 I/O 핸들을 다음 타이머 기한까지 대기, 준비 상태 기록, 깨우기 게시 | 콜백 실행, Main Watch 잠금, `SendMessageW()` |

Windows의 [이동·크기 조절 루프](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-entersizemove), `ExModalBlock()`의 중첩 루프, `MessageBox()` 같은 OS 모달 루프는 모두 게시 메시지를 디스패치합니다. 그래서 깨우기 메시지를 받는 메시지 전용 윈도우(이하 inbox)만 있으면 **메인 스레드가 어느 루프에 들어가 있든 같은 경로로 타이머와 I/O를 처리합니다.** 현재 구조에서 이동·크기 조절 중 Main Watch가 멈추는 원인은 [1장](#1-원인)에 정리돼 있습니다.

앞에서 검토한 두 안과 비교하면 다음과 같습니다.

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

각 시나리오는 25ms 주기 타이머, 50ms마다 신호하는 자동 리셋 이벤트, 300ms에 한 번 설정하는 수동 리셋 이벤트를 함께 사용합니다. 수동 리셋 이벤트의 콜백은 5ms 동안 일한 뒤 신호를 지웁니다.

| 시나리오 | 내용 |
| --- | --- |
| `drag` | 자식 윈도우에 `SC_SIZE`를 보내 약 800ms 동안 크기 조절 루프에 머문 뒤 Esc로 끝냅니다. 루프 안 300ms에 `DestroyWindow()`, 400ms에 `SetWindowTextW()`를 타이머 콜백에서 호출합니다. |
| `nested` | 110ms 타이머 콜백이 중첩 루프를 열고 510ms 타이머가 닫습니다. 직전 104ms 타이머가 다른 입력원을 신호하고 8ms 동안 일해, 중첩 루프 진입 시점에 준비된 입력원이 남게 합니다. |
| `source` | 110ms 타이머가 신호한 I/O 콜백이 같은 중첩 루프를 엽니다. |

Linux x86-64 호스트에서 MinGW-w64 GCC 14(POSIX 스레드)로 빌드하고 Wine 10.0과 Xvfb에서 실행했습니다. 실행할 때마다 새 Wine 접두사를 만들었고, 각 조합을 3회 실행했습니다. 아래 범위는 3회의 최솟값~최댓값입니다.

| 방식·시나리오 | 조작 중 타이머 | 조작 중 I/O | I/O 평균 지연 | I/O 최대 지연 | 타이머 최대 간격 | 보조 스레드에서 실행한 콜백 |
| --- | --- | --- | --- | --- | --- | --- |
| `handoff drag` | 32 | 15~16 | 0.25~0.50ms | 1.4~1.5ms | 25.8~26.4ms | 0 |
| `single drag` | 0 | 0 | 0.22~0.52ms | 1.7~3.2ms | 없음¹ | 0 |
| `handoff nested` | 16 | 8 | 0.14~0.62ms | 0.2~1.1ms | 25.7~26.1ms | 0 |
| `single nested` | 16 | 8 | 0.04~0.37ms | 0.04~0.9ms | 25.7~26.1ms | 0 |
| `handoff source` | 16 | 8 | 0.15~1.27ms | 0.2~2.2ms | 25.7~26.1ms | 0 |
| `single source` | 16 | 8 | 0.26~0.30ms | 0.7~1.0ms | 25.9~26.2ms | 0 |

¹ `single drag`는 조작이 프로그램 시작 직후에 시작돼 첫 타이머가 조작이 끝난 뒤 실행됐습니다. 조작 중 정지는 "조작 중 타이머 0"으로 확인합니다.

- **이동·크기 조절**: `handoff`만 조작 중에 타이머와 I/O를 정상 주기로 처리했습니다. `single`은 둘 다 0회로 [대기 방식별 측정](#24-대기-방식과-측정-결과)과 같은 현상을 재현했습니다.
- **윈도우 호출**: `handoff drag`에서 `DestroyWindow()`는 조작 중에 성공했고 `SetWindowTextW()`는 65~303µs 걸렸습니다. `single drag`는 같은 호출이 조작이 끝난 뒤에야 실행됐습니다.
- **중첩 루프**: `nested`와 `source` 모두 재진입 0회, 타이머 간격 최대 26.1ms였습니다. 중첩 루프 진입 시점에 준비돼 있던 입력원은 신호 후 8.3~9.2ms에 실행됐습니다. 이 중 8ms는 신호한 타이머 콜백이 일부러 일한 시간입니다. `single`은 8.2~8.9ms였습니다.
- **비용**: `handoff`의 깨우기 메시지는 `drag`에서 85회, 중첩 시나리오에서 51~55회였고 게시 실패는 0회였습니다. I/O 평균 지연은 같은 회차의 `single`과 비교해 0.23ms 짧은 경우부터 0.98ms 긴 경우까지 있었습니다. 1ms 미만의 차이는 Wine에서 회차 간 편차와 구분하기 어렵습니다.

재현 스크립트는 Linux x86-64의 `extk-1.2/`에서 다음 명령으로 실행했습니다. MinGW-w64(POSIX 스레드), 64비트 Wine, Xvfb를 사용했습니다.

```bash
bash wip/main-watch/aux_wait.sh
```

**적합 판정 사유** — 대기만 보조 스레드에 두면 콜백은 지금처럼 메인 스레드에서 실행됩니다. `libex2` 콜백이 직접 호출하는 `setTitle()`, `showWindow()`, 입력기 함수처럼 윈도우를 만든 스레드에서 호출해야 하는 API를 그대로 쓸 수 있고, 윈도우 프로시저와 콜백 사이에 잠금이 필요하지 않습니다. 깨우기 메시지는 어느 메시지 루프에서든 디스패치되므로 이동·크기 조절과 중첩 모달 중에도 같은 경로로 처리합니다.

#### 2.11.5. libex2에 적용하는 방법

Windows의 [`IomuxMap::invoke()`](../../libex2/exwatch_w32.cpp#L149-L220)와 [`modalBlock()`](../../libex2/exwatch.cpp#L487-L530)의 순서를 다음처럼 나눕니다. Linux 경로는 바꾸지 않습니다.

| 현재 | 변경 |
| --- | --- |
| `invoke()`가 `MsgWaitForMultipleObjectsEx()`로 핸들과 메시지를 함께 대기 | 메인 스레드는 메시지만 기다립니다. 핸들 대기는 보조 스레드가 맡습니다. |
| `evWake`는 Main Watch가 기다리는 핸들 | 보조 스레드의 대기 집합에 넣습니다. 다른 스레드의 [`ExPostMessage()`](../../libex2/exmessage.cpp#L151-L167)는 지금처럼 `evWake`만 설정하면 됩니다. |
| `modalBlock()`의 타이머 → 화면 갱신 → I/O 대기 순서 | 같은 처리 본문을 inbox의 `onWake()`에서도 호출합니다. 타이머, 준비된 I/O, `flush()`와 `collect()` 순으로 실행합니다. |
| `timerset.invoke()`가 다음 대기 시간을 반환 | 반환값으로 절대 기한을 계산해 보조 스레드에 알립니다. 타이머를 추가·변경할 때도 알립니다. |
| `ioAdd()`·`ioMod()`·`ioDel()`이 핸들 배열을 갱신 | 등록 변경 후 `ctrl`을 설정합니다. `Ex_Remove`나 `ioDel()`로 뺀 핸들은 보조 스레드가 대기 집합에서 뺀 것을 확인한 뒤 닫습니다. |

- **잠금**: inbox의 윈도우 프로시저는 `dispatch()`가 Main Watch 잠금을 쥔 채 호출하는 `DispatchMessageW()` 안에서 실행됩니다. 이동·크기 조절 루프도 같은 호출 안이므로 메인 스레드는 이미 잠금을 갖고 있습니다. [`DefWindowProcW()` 앞뒤의 `leave()`·`enter()`](../../libex2/exwproc.cpp#L377-L388)를 되살릴 필요가 없습니다. 보조 스레드는 자기 잠금만 씁니다.
- **핸들 수**: 보조 스레드는 `ctrl`에 한 칸을 쓰므로 등록 핸들은 63개까지입니다. 현재 `MsgWaitForMultipleObjectsEx()`가 메시지에 한 칸을 쓰는 것과 같은 한도입니다.
- **시각**: [`ExGetTickCount()`](../../libex2/exwatch_w32.cpp#L34-L46)는 `GetTickCount64()`를 쓰므로 실제 Windows에서는 10~16ms 단위로 움직입니다. 보조 스레드의 기한 계산은 예제처럼 `QueryPerformanceCounter()`로 하는 편이 정확합니다.
- **내부 메시지**: 이동·크기 조절 루프 안에서는 `exMsgList`의 내부 메시지가 꺼내지지 않습니다. `onWake()`에서 함께 꺼낼지, 루프가 끝날 때까지 보관할지 결정해야 합니다. 꺼낸다면 위젯 입력이 기본 처리 안에서 실행되는 경우를 시험해야 합니다.

#### 2.11.6. 보조 스레드 대기의 남은 확인 사항

- **실제 Windows**: 모든 수치는 Wine 10.0과 Xvfb에서 측정했습니다. 실제 Windows의 이동·크기 조절, 제목 표시줄을 누른 직후의 대기, 메뉴와 스크롤 막대의 모달 루프에서 깨우기 메시지가 전달되는지 확인해야 합니다.
- **OS 모달 루프**: `MessageBox()`와 `GetOpenFileNameW()`는 시험하지 않았습니다. 게시 메시지를 디스패치하므로 예제의 중첩 `GetMessageW()` 루프와 같이 동작할 것으로 예상합니다.
- **긴 콜백**: 콜백이 오래 걸리면 메인 스레드의 다른 처리도 함께 늦어집니다. 이 점은 현재 구조와 같습니다.
- **지연**: 이벤트마다 스레드를 한 번 더 거치므로 평균 지연이 늘어날 수 있습니다. Wine에서는 회차마다 차이가 일정하지 않았으므로 고빈도 I/O가 있는 앱은 실제 장치에서 다시 측정해야 합니다.

---
## 3. 대안

### 3.1. 권장 설계

**Windows에서는 스레드가 두 개 필요합니다.** 메인 스레드 하나로는 `DefWindowProcW()`가 이동·크기 조절 루프를 실행하는 동안 Main Watch의 대기 단계에 도달하지 못합니다([1장](#1-원인)). 이 구간에도 타이머와 I/O를 계속 처리하려면 메시지 루프와 대기를 서로 다른 스레드에 둬야 합니다. Linux에서는 X11의 윈도우 관리자가 별도 프로세스에서 이동·크기 조절을 처리하고 fb0에는 크기 조절이 없으므로, 지금처럼 한 스레드로 충분합니다([2.2절](#22-환경별-재현과-입력-처리)).

두 스레드에 일을 나누는 방법은 두 가지를 검토했습니다. 어느 구성이든 앱 콜백은 Main Watch에서 실행하고, 이동·크기 조절의 시작과 끝에 대기 핸들을 인계할 필요가 없습니다.

| 구성 | 메인 스레드 | 두 번째 스레드 | 확인할 점 |
| --- | --- | --- | --- |
| **[Window Thread 분리](#32-windows-대기와-공통-이벤트-처리)** (우선 검토) | Main Watch: 타이머·I/O·모달·위젯 콜백 | 윈도우 생성과 파괴, 메시지 루프, Windows에 즉시 돌려줄 응답 | 콜백에서 호출하는 `HWND` API가 스레드 간 동기 전송이 됩니다. |
| [대기만 보조 스레드에 두기](#211-대기를-항상-보조-스레드에-두는-안) | 윈도우, 메시지 루프, Main Watch의 모든 콜백 | I/O 핸들과 타이머 기한 대기, 깨우기 메시지 게시 | 이벤트마다 스레드 간 메시지 1건이 듭니다. |

Window Thread 분리를 먼저 검토하고, 콜백에서 호출하는 `HWND` API의 스레드 친화성이 문제가 되면 대기만 보조 스레드에 두는 구성과 비교해 결정합니다. [중간 취소](12_Sync_Popup_Nested_Loop_Design.md#29-중간-취소-시험과-수명-문제)는 어느 구성에서든 `libextk`에서 처리할 수 있습니다.

### 3.2. Windows 대기와 공통 이벤트 처리

1. **Main Watch가 계속 대기하고 실행합니다.** [`ExInitProcess()`](../../libex2/exthread.cpp#L338-L360)가 등록한 메인 스레드에서 내부 메시지와 타이머, I/O, 모달, 위젯과 레이아웃을 처리합니다. Windows에서는 IoMux가 `WaitForMultipleObjects()`로 `evWake`와 등록 핸들을 기다립니다. 다음 타이머 기한이 대기 시간의 상한입니다. 이동·크기 조절에 들어가도 대기 주체를 바꾸지 않습니다. Linux는 기존 X11·fb0 입력 경로와 I/O 대기를 유지합니다.
2. **Window Thread가 윈도우를 소유합니다.** 일반 스레드 하나가 `HWND`를 생성하고 메시지를 꺼내 디스패치합니다. 별도 Watch는 필요하지 않습니다. 크기 제한, 비클라이언트 영역 판정, 캡처와 입력기 처리는 이 스레드에서 끝냅니다. 동기 질의에는 미리 받은 최신 설정으로 답하고 필요한 기본 처리는 한 번만 실행합니다. 공유값을 읽어야 할 때만 `enter()`·`leave()`로 보호합니다. `DefWindowProcW()`에 진입하기 전에 잠금을 완전히 풀고, 어느 쪽도 잠금을 쥔 채 상대 스레드의 응답을 기다리지 않습니다.
3. **앱이 쓸 값만 순서대로 보냅니다.** 좌표·키·확정 문자열·변경된 크기와 윈도우의 세대 번호를 복사해 Main Watch에 알립니다. [기존 `DefWndProc(ExMsg&)`](../../libex2/exwproc.cpp#L452-L485)로 원본을 재전송하면 필터나 OS 기본 처리가 다시 실행될 수 있어 위젯 전달 경로를 분리합니다. [기존 큐](../../libex2/exmessage.h#L281-L298)는 256칸이므로 [게시 실패](../../libex2/exmessage.cpp#L52-L88)에 대비해 누름·뗌·취소·종료는 순서대로 보관하고 재시도합니다. 같은 조건의 연속 이동만 합치고 한 번에 처리할 건수를 제한해 타이머와 I/O에 차례가 돌아오게 합니다.
4. **표시와 종료를 따로 확인합니다.** Main Watch가 그리기를 마친 프레임을 게시하면 Window Thread가 [`WM_PAINT`에서 표시](../../appdemo2/src/lcdout.cpp#L119-L153)합니다. [크기가 바뀌어도](../../appdemo2/src/lcdout.cpp#L177-L223) 표시가 끝날 때까지 이전 프레임을 보관합니다. 종료 요청은 소유 스레드에 보내고, 그 스레드가 [윈도우를 파괴](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-destroywindow)한 뒤 `WM_QUIT`을 받으면 Main Watch에 완료를 알립니다. Main Watch는 더 이상 전달할 이벤트가 없는지 확인하고 자원을 회수합니다.

![이동·크기 조절 중 Main Watch의 독립 실행과 Window Thread의 즉시 응답 및 이벤트 전달](img/11-04-window-thread.svg)

[도식 원본](img/11-04-window-thread.svg)

#### 3.2.1. Window Thread 안의 결론

**Windows에서도 메인 스레드를 Main Watch로 유지하고, 윈도우 생성부터 메시지 처리와 파괴까지 일반 Window Thread 하나에 맡기는 구성이 가장 자연스럽습니다.** Windows와 Linux에서 앱이 사용하는 `libex2` API와 콜백 실행 위치를 그대로 유지하면서 Windows의 이동·크기 조절이 Main Watch를 멈추는 문제를 해결할 수 있기 때문입니다.

- **앱에서 같은 방식으로 이벤트를 처리합니다.** 두 환경 모두 `ExPostMessage()`로 작업을 보내고, `ExTimer`로 실행 시점을 정하고, [`ioAdd()`·`ioMod()`·`ioDel()`](../../libex2/exwatch.h#L206-L224)로 I/O를 관리합니다. [Windows의 핸들 대기](../../libex2/exwatch_w32.cpp#L149-L174)와 [Linux의 파일 디스크립터 대기](../../libex2/exwatch.cpp#L239-L265)는 각 환경의 IoMux가 맡습니다. Linux에 별도 윈도우 스레드를 추가할 필요도 없습니다.
- **조작 중에도 같은 루프를 유지합니다.** Main Watch가 계속 타이머 기한과 I/O를 관리하므로 테두리를 잡거나 놓을 때마다 감시 핸들을 넘기거나 주기적으로 준비 상태를 확인할 필요가 없습니다. Wine의 [잠금 범위 비교 시험](#27-잠금-범위에-따른-크기-조절-시험)에서 공유값만 읽고 잠금을 풀면 약 800ms 동안 25ms 타이머가 32~33회 실행됐고, 기본 처리 내내 잠금을 유지하면 한 번도 실행되지 않았습니다.
- **모달과 위젯 상태를 한곳에서 관리합니다.** `ExModalBlock()`·`ExModalUnblock()`과 위젯 콜백을 Main Watch에 두면 기존 동기 호출 흐름과 [스레드별 대화상자 세션](../../libextk/etdialog.cpp#L63-L71)을 유지할 수 있습니다. Window Thread는 Windows가 즉시 요구하는 결과를 반환하고 앱에 필요한 값만 전달합니다.

**기존 API의 동작을 유지할 수 있는지가 채택 조건입니다.** 현재 [캡처 상실 처리](../../libex2/exwproc.cpp#L497-L510)와 [`EtHost`의 별도 윈도우 프로시저](../../libextk/ethost_w32.cpp#L91-L159)는 위젯 상태에 직접 접근합니다. [큐 필터의 `PeekMessageW()`](../../libex2/exmessage.cpp#L117-L147)와 [종료 요청의 `PostQuitMessage()`](../../libex2/exapp.cpp#L119-L125)도 실행 스레드에 의존합니다. 이 경로와 OS 기본 처리를 취소하거나 반환값을 바꾸는 기존 필터까지 시험해야 합니다. 동기 응답을 유지하기 어려운 앱에는 기존 단일 스레드 경로를 남깁니다.

### 3.3. 실제 환경 검증과 채택 기준

**실제 환경에서 채택 여부를 판단합니다.** Windows 실기에서는 OS에 게시한 시점, 프로시저 진입, Main Watch 수신, 동기 반환값을 대조하고 제목 표시줄 누름, 테두리 정지와 연속 조절, 메뉴 전환, Esc, 파이프 재연결·종료를 확인합니다. [기존 `SetWindowPos()` 시험](../../libextk/tests/appdemo2/win32.cpp#L146-L155)과 별도로 준비 시각·UI 콜백 시각·화면 표시 시각을 측정합니다. Linux는 X11 드래그와 실제 fb0 보드의 출력·터치를 확인합니다.

Window Thread가 메시지를 처리하지 못하면 새 윈도우 입력과 화면 표시가 늦어집니다. Main Watch에서도 앱 콜백이 오래 걸리거나 Window Thread에 동기 요청을 보내 기다리면 타이머와 I/O가 늦어질 수 있습니다. 지금까지 확인한 범위는 Wine과 Linux 호스트 시험입니다. 위 설계를 제품에 반영할지는 아직 정하지 않았습니다.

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
