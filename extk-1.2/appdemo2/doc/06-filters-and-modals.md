# 메시지 필터와 모달 팝업

## 필터와 핸들러를 연결하는 순서

`WndMain::start()`는 창의 메시지 처리에 `addFilter()`와 `addHandler()`를 등록한다.
필터는 키 입력과 이름 기반 위젯 명령의 대상을 정하고, 열린 목록의 휠 입력을 처리한다. 기본 이벤트 처리
단계에서는 libex2가 포인터 좌표로 위젯을 찾아 콜백을 호출한다. 핸들러는 이 단계를
통과한 `WM_COMMAND`를 페이지 전환이나 종료에, `WM_APP_SHOW`를 팝업 열기에 연결한다.
[등록](../src/view/wndmain.cpp#L639) · [메인 필터](../src/view/wndmain.cpp#L299) · [핸들러](../src/view/wndmain.cpp#L419)

```mermaid
flowchart TD
    A["DefWndProc가 창과 ExMsg를 연결"] --> B["invokeFilter로 필터 호출"]
    B --> C{"Ex_Break를 반환했는가"}
    C -->|예| Z["현재 메시지 처리 종료"]
    C -->|아니요| D["ProcWndEvent에서 기본 이벤트 처리"]
    D --> E{"Ex_Break를 반환했는가"}
    E -->|예| Z
    E -->|아니요| F["invokeHandler로 앱 메시지 처리"]
    F --> Z
```

[libex2의 필터·기본 처리·핸들러 호출](../../libex2/exwproc.cpp#L444)

필터는 우선순위 숫자가 작은 쪽부터 호출된다. 사용자 전달 메시지 로그 필터는 `0`, Linux의
X11 창 구성과 입력 녹화 필터는 `1`, 커서 표시는 `2`, 위젯 페이지의 임시 입력 필터는 `3`,
Windows의 목록 휠 필터는 `4`, 메인 필터는 기본값 `5`를 사용한다. X11 창 구성은 X11 빌드에서,
입력 녹화는 녹화가 켜져 있을 때만 등록한다. 메시지 로그, 입력 녹화와 커서 표시는 관찰 후
`Ex_Continue`를 반환하므로 뒤이어 호출되는 필터가 같은 메시지를 처리할 수 있다.
[우선순위 정렬](../../libex2/excallback.cpp#L290) · [기본 우선순위](../../libex2/exwindow.h#L121) · [로그와 X11 창 구성 필터](../src/appdemo2.cpp#L466) · [녹화 필터](../src/inputrecording.cpp#L119) · [커서 표시](../src/view/cursorfeedback.cpp#L24) · [임시 필터](../src/view/wgtpages.cpp#L286) · [Windows 휠 필터](../src/view/wndmain.cpp#L266)

| 반환값 | 처리 결과 |
| --- | --- |
| `Ex_Continue` | 현재 콜백 목록의 순회를 이어간다. |
| `Ex_Break` | 현재 콜백 목록의 순회를 끝낸다. 창 필터가 반환하면 해당 메시지는 기본 이벤트 처리와 창 핸들러를 건너뛴다. |
| `Ex_Remove` | 현재 콜백을 제거 대상으로 표시한다. |
| `Ex_Break \| Ex_Remove` | 현재 메시지로 순회를 끝내고 콜백도 제거한다. 최초 `WM_CREATE`에서 배치하는 필터가 이 값을 반환한다. |

[반환 플래그](../../libex2/extypes.h#L66) · [순회 종료 후 제거](../../libex2/excallback.cpp#L340) · [최초 배치 필터](../src/view/wndmain.cpp#L683)

## 임시 입력 필터의 수명

위젯 페이지에서 **입력 필터 설치**를 누르면 `getWindow()`로 얻은 창을 보관하고
`addFilter()`를 호출한다. 위젯 페이지 안에서 해제 버튼을 제외한 영역을 누르면
필터가 창 기준 좌표를 저장하고 `filter_demo.damage()`를 요청한다. 이때
`Ex_Break`가 해당 누름의 기본 위젯 처리를 막는다. 페이지 밖에서 시작된 입력을
정리할 수 있도록 버튼을 뗀 메시지는 기본 처리 단계로 전달한다.
[좌표 확인과 입력 처리](../src/view/wgtpages.cpp#L255)

```mermaid
flowchart TD
    A["입력 필터 설치 버튼"] --> B["창에 addFilter 등록"]
    B --> C{"입력 종류와 위치"}
    C -->|페이지 안의 일반 누름| D["좌표 기록과 표시 영역 갱신"]
    D --> E["Ex_Break로 누름 처리 종료"]
    C -->|해제 버튼 클릭| F["기본 위젯 처리로 전달"]
    F --> G["해제 버튼 콜백에서 removeFilter"]
    C -->|Esc| H["removeFilter 후 Ex_Break"]
    C -->|그 밖의 입력| P["기본 이벤트 처리로 전달"]
    B --> I["다른 페이지 이동 또는 팝업 열기 또는 창 파괴"]
    I --> J["stopInputFilter 호출"]
    J --> K["보관한 창에서 removeFilter"]
```

`removeFilter(ExCallback(this, &WgtPageWidgets::onInputFilter))`는 등록 때 쓴
객체와 멤버 함수를 일치시킨다. Esc를 처리하는 도중에 제거를 요청하면 libex2는
콜백을 제거 대상으로 표시하고 콜백 목록의 순회가 끝날 때 정리한다. 페이지 이동,
팝업 열기, 창 파괴에서도 같은 해제 함수로 들어간다. 메뉴와 자동화 명령의 팝업 요청,
리스트를 여는 F4는 `WndMain::openPopup()`에서 필터를 먼저 해제한다.
[등록과 해제](../src/view/wgtpages.cpp#L286) · [libex2의 제거 처리](../../libex2/excallback.cpp#L273) · [페이지 이동](../src/view/wndmain.cpp#L506) · [팝업 열기](../src/view/wndmain.cpp#L464) · [창 파괴](../src/view/wndmain.cpp#L183)

## 팝업 열기와 닫기

`askModal()`은 먼저 기존 포커스를 저장한다. `PopupDrag::reset()`에서 버튼 반복
타이머를 정지시키고, 창에 남은 누름·호버·포인터 캡처를 초기화한다. 팝업을 `toFront()`로 올리고
`setVisible(true)`와 `layout()`을 호출한 뒤 팝업 내부에 포커스를 준다.
새로 열린 팝업에 이전 클릭의 잔여 입력이 도달하는 것을 막기 위해 libex2의 `exMsgList`에서
`WM_MOUSEFIRST`부터 `WM_MOUSELAST`까지에 해당하는 메시지를 비활성화한다. Windows에서는
같은 범위의 메시지를 Win32 메시지 큐에서도 제거한다. 이후 `ExModalBlock()`을 호출한다.
[메시지 팝업 열기](../src/view/wgtpopup.cpp#L192) · [포인터 상태 초기화](../src/view/popupdrag.cpp#L32) · [대기열 필터](../../libex2/exmessage.cpp#L90)

```mermaid
sequenceDiagram
    participant W as WndMain
    participant P as 팝업 위젯
    participant L as GUI watch
    W->>P: askModal 호출
    P->>P: 이전 포커스 저장과 포인터 상태 초기화
    P->>P: 팝업 표시와 포커스 이동
    P->>L: ExModalBlock 호출
    Note over P,L: 같은 GUI watch가 메시지와 타이머를 처리하고 화면을 갱신
    L->>P: 확인 또는 취소 동작 전달
    P->>L: ExModalUnblock으로 결과 전달
    L-->>P: 모달 호출에서 결과 반환
    P->>P: 포인터 상태 초기화 후 숨기기
    P->>W: 유효한 이전 포커스 복원 후 결과 반환
```

확인·취소 콜백은 해당 모달의 `ExModalCtrl`과 결과를 `ExModalUnblock()`에 전달한다.
모달 호출에서 반환한 뒤에는 모달에서 사용한 포인터 상태도 초기화하고 팝업을 숨긴다. 이전 위젯의 가시성과
`Ex_Ghost`, `Ex_Blocked`, `Ex_Destroyed` 상태를 검사해 포커스를 돌려준다.
제목을 끌 때는 포인터 캡처를 사용한다.
[확인과 취소](../src/view/wgtpopup.cpp#L87) · [포커스 복원](../src/view/wgtpopup.cpp#L227) · [모달 루프](../../libex2/exwatch.cpp#L458) · [위젯 이벤트와 포커스](03-widget-events-focus.md)

## 중첩 팝업과 입력 대상

모달 루프는 같은 GUI watch에서 대기열, 타이머, 그리기, I/O를 처리한다. 팝업이
열려 있는 동안 일반 `WM_APP_SHOW`가 다시 들어오면 메인 핸들러가 요청을 끝낸다.
사용자 목록의 **추가**와 **편집**은 목록 팝업의 콜백이 편집기의 `askModal()`을
직접 호출하는 경로를 사용한다. libex2는 활성 `ExModalCtrl`을 스택에 넣어 편집기가
먼저 닫히고 목록의 대기가 이어지도록 한다. 이때도 창의 포인터 상태 초기화와
이전 포커스 복원을 적용한다.
[팝업 재진입 검사](../src/view/wndmain.cpp#L464) · [편집기 직접 호출](../src/view/wgtuserlistpopup.cpp#L186) · [모달 스택과 반환](../../libex2/exwatch.cpp#L458) · [모달 해제](../../libex2/exwatch.cpp#L503)

메인 필터는 사용자 편집기가 떠 있으면 `WM_CHAR`를 편집기로 보낸다.
`WM_KEYDOWN`과 이름 기반 위젯 명령도 편집기를 목록보다 먼저 검사한다.
편집기에서 저장한 결과는 목록의 임시 데이터에 반영된다. 목록에서도 저장을 선택하면
메인 창이 변경된 목록을 `env.users`에 적용하고 `saveEnv()`를 호출한다.
[입력 대상 선택](../src/view/wndmain.cpp#L299) · [편집 결과 적용](../src/view/wgtuserlistpopup.cpp#L202) · [목록 저장](../src/view/wgtuserlistpopup.cpp#L424) · [설정 파일 반영](../src/view/wndmain.cpp#L553)

[유형별 문서 목록](README.md) · [명령과 입력 자동화](07-command-automation.md)
