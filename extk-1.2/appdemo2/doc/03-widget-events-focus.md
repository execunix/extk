# 위젯 이벤트와 포커스

포인터 입력은 창 필터를 거쳐 libex2의 입력 처리기로 간다. 입력 처리기는 좌표로 위젯을 고르고 `Ex_CbActivate`에 등록된 리스너에 단계별 콜백을 전달한다. 버튼은 `Ex_Selectable`, `Ex_AutoHighlight`, `Ex_FocusRender`를 설정해 입력 대상이 되며, 가리키거나 포커스를 옮길 때 화면에 상태를 표시한다. [메시지 디스패치](../../libex2/exwproc.cpp#L444) · [버튼 초기화](../src/view/wgtbutton.cpp#L68)

## 누름, 자동 반복, 클릭

```mermaid
sequenceDiagram
    participant Input as 포인터 메시지
    participant Window as ExWindow 입력 처리
    participant Listener as 위젯 리스너
    Input->>Window: WM_LBUTTONDOWN
    Window->>Window: getSelectable로 대상 결정
    Window->>Listener: Ex_CbButPress
    opt 입력 대상을 계속 누르는 동안
        Window->>Listener: Ex_CbButRepeat와 반복 횟수
    end
    Input->>Window: WM_LBUTTONUP
    Window->>Listener: Ex_CbButRelease
    opt 같은 위젯에서 눌렀다 놓음
        Window->>Listener: Ex_CbActivate
    end
```

리스너 등록 키는 `Ex_CbActivate`다. 콜백 안에서는 `cbinfo->type`을 확인해 누름, 놓기, 이동, 반복, 최종 실행을 구분한다. libex2는 누름을 처리한 위젯에서 반복 타이머를 시작한다. 타이머는 누름 대상과 포인터 진입 대상이 유지되면 `Ex_CbButRepeat`를 보내며 `subtype`에 누적 횟수를 담는다. 놓기 메시지는 타이머를 정지시킨 뒤 같은 위젯에서 놓았을 때 최종 활성화를 보낸다. [누름 처리](../../libex2/exwproc.cpp#L161) · [반복 콜백](../../libex2/exwindow.cpp#L447) · [놓기 처리](../../libex2/exwproc.cpp#L233)

위젯 페이지의 `−`와 `+`는 최종 클릭과 반복 콜백에서 카운터를 바꾼다. 목록 스크롤 버튼은 `subtype`이 0인 최종 클릭과 각각의 반복 콜백을 한 줄 이동으로 처리한다. 좌표가 필요한 리스너는 실제 누름, 이동, 놓기 메시지의 `exmsg->pt`를 읽는다. 반복 콜백에서는 타입과 반복 횟수로 처리한다. [카운터와 버튼 처리](../src/view/wgtpages.cpp#L206) · [목록 반복 처리](../src/view/wgtlist.cpp#L376) · [콜백 인자 설명](../src/view/wgtbutton.h#L19)

## 표시 크기와 터치 영역

libex2의 `getSelectable()`은 보이는 자식을 앞쪽부터 순회한다. `Ex_Selectable` 또는 `Ex_AutoHighlight`를 가진 위젯에서 `isSelectable()`을 확인하고 차단된 경로의 입력을 막는다. 기본 판정은 보이는 배치 영역인 `extent`에 `setSelect(ExBox)`의 네 방향 여백을 더한 사각형을 사용한다. [대상 탐색](../../libex2/exwidget.cpp#L709) · [터치 영역 판정](../../libex2/exwidget.h#L340)

```mermaid
flowchart LR
    Layout["작은 버튼과 배치 영역"] --> Paint["calcRect로 버튼 그리기"]
    Layout --> Hit["extent에 setSelect 여백 적용"]
    Hit --> Click["점선 안에서 누르고 놓기"]
    Click --> Activate["Ex_CbActivate에서 입력 횟수 증가"]
```

**위젯 → 터치 영역**의 버튼은 28×22픽셀이고, 좌우 22픽셀과 상하 10픽셀을 입력 여백으로 둔다. 카드에는 그 범위를 점선으로 표시한다. 작은 버튼 바깥의 점선 안쪽에서 눌렀다 놓으면 입력 횟수가 증가한다. `widget PageWidgets/hit_target` 명령은 이름 경로로 대상을 찾아 같은 활성화 콜백을 호출한다. [버튼 배치](../src/view/wgtpages.cpp#L163) · [판정 범위 그리기](../src/view/wgtpages.cpp#L96) · [터치 여백 설정](../src/view/wgtpages.cpp#L377) · [명령 활성화](../src/widgetcommand.cpp#L188)

## 드래그와 포인터 캡처

```mermaid
flowchart TD
    Press["Ex_CbButPress에서 시작 위치 저장"] --> Capture["setCapture로 드래그 대상 유지"]
    Capture --> Move["Ex_CbPtrMove로 이동량 반영"]
    Move --> End["Ex_CbButRelease에서 캡처 해제"]
    Capture --> Cancel["취소 또는 화면 전환에서 캡처 정리"]
```

누름과 진입 상태가 유지되는 동안 `setCapture(widget)`를 사용하면 포인터가 위젯 경계를 벗어나도 이동 콜백을 이어 받을 수 있다. 놓기 콜백은 누름을 시작한 위젯으로 전달된다. 앱은 `PTR_CANCELLED`가 표시된 놓기에서 이동 처리를 건너뛰고 캡처를 해제한다. [이동과 캡처 검사](../../libex2/exwproc.cpp#L133) · [놓기 대상](../../libex2/exwproc.cpp#L233) · [취소 메시지 생성](../src/message.cpp#L227)

| 적용 위치 | 캡처 중 처리 |
| --- | --- |
| 팝업 제목 | 잡은 지점과 패널의 상대 위치를 유지한다. 패널을 창 안에 제한하고 `layout()`으로 버튼을 함께 옮긴다. 팝업이 전환되면 `reset()`이 캡처를 해제한다. [제목 드래그](../src/view/popupdrag.cpp#L115) · [캡처 정리](../src/view/popupdrag.cpp#L32) |
| 정보 페이지 이미지 | 본문 안으로 이동 범위를 제한한 뒤 `setPos()`로 이미지 위젯을 옮긴다. 페이지 전환이나 팝업 열기에서 드래그를 정리한다. [이동과 정리](../src/view/wgtpages.cpp#L759) · [포인터 콜백](../src/view/wgtpages.cpp#L809) |
| 리스트 행과 스크롤바 | 행은 세로 이동량을 행 단위 오프셋으로 바꾸고, 스크롤이 시작된 탭을 최종 행 선택에서 제외한다. 트랙과 아래 버튼은 손잡이 위치를 오프셋으로 변환한다. [행 드래그](../src/view/wgtlist.cpp#L206) · [트랙 드래그](../src/view/wgtlist.cpp#L263) · [아래 버튼 드래그](../src/view/wgtlist.cpp#L349) |

`WgtList`는 화면에 표시할 자식 행 7개를 보유한다. 현재 오프셋과 행 `id`로 데이터 인덱스를 계산하고, `setOffset()`에서 행과 스크롤바의 갱신을 예약한다. 선택이 바뀌면 `Ex_CbUser`에서 파생한 `WgtList::CbSelect`로 새 인덱스를 알린다. [목록 데이터 연결](../src/view/wgtlist.h#L29) · [행 갱신과 선택 알림](../src/view/wgtlist.cpp#L402) · [오프셋 갱신](../src/view/wgtlist.cpp#L472)

마우스 휠은 Linux X11의 `WM_APP_LIST_WHEEL`과 Windows의 `WM_MOUSEWHEEL`로 들어온다. Windows 휠 필터는 목록의 위치와 포인터 좌표를 비교할 수 있도록 화면 좌표를 창 좌표로 바꾼다. 두 경로 모두 `WgtList::scrollWheel()`에서 포인터가 열린 목록 영역 안에 있을 때 행 오프셋을 이동한다. [X11 휠 변환](../src/watch.cpp#L272) · [Windows 휠 필터](../src/view/wndmain.cpp#L266) · [목록 영역 검사와 스크롤](../src/view/wgtlist.cpp#L485) · [특수 이벤트 처리기](08-custom-event-handler.md)

## 키보드 포커스

```mermaid
flowchart TD
    Key["WndMain에 도착한 WM_KEYDOWN"] --> Modal{"열린 대화상자가 있는가"}
    Modal -->|예| Dialog["대화상자의 onKeyDown"]
    Modal -->|아니요| Main["WndMain 키 처리"]
    Main --> Order["Tab과 방향키로 후보 순회"]
    Order --> Focus["giveFocus로 현재 포커스 갱신"]
    Main --> Run["Enter 또는 Space"]
    Run --> Activate["포커스 대상에 Ex_CbActivate 전달"]
```

일반 화면에서는 `enumBackToFront()`로 보이는 위젯을 순회한다. `Ex_CbEnumEnter`에서 숨김 또는 차단 노드의 분기를 `Ex_Discard`로 건너뛰고, 선택 가능한 후보를 순회 목록에 모은다. `Ex_Ghost`나 `Ex_Destroyed`가 설정된 후보도 제외한다. Linux X11과 Windows에서 Shift+Tab과 왼쪽·위 방향키는 역순으로 이동하며, Home은 현재 페이지의 메뉴 항목에 포커스를 준다. [포커스 후보 검사](../src/view/wndmain.cpp#L51) · [순회와 포커스 이동](../src/view/wndmain.cpp#L229) · [키보드 처리](../src/view/wndmain.cpp#L323) · [트리 열거](../../libex2/exwidget.cpp#L775)

팝업은 열린 동안 자체 `onKeyDown()`에서 선택과 활성화를 처리한다. 예를 들어 설정 팝업은 열기 전에 포커스를 저장하고 닫을 때 이전 위젯이 여전히 보이고 사용 가능하면 포커스를 되돌린다. 창 필터의 우선순위와 대화상자 수명은 [필터와 모달 팝업](06-filters-and-modals.md)에서 설명한다. [설정 모달의 포커스 저장과 복원](../src/view/wgtsettings.cpp#L216)

[유형별 문서 목록](README.md) · [이전 문서 · 위젯 트리와 레이아웃](02-widget-tree-layout.md) · [다음 문서 · 그리기와 부분 갱신](04-rendering-damage.md)
