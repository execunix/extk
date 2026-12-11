# 명령과 입력 자동화

## 명령을 GUI watch로 전달하기

FIFO를 생성한 인스턴스는 `/tmp/appdemo2.fifo`로 명령을 받고, 실행할 앱에는 표준 입력
파이프나 파일 리디렉션으로 명령을 보낼 수 있다. `WatchApp`은 FIFO와 파이프를
`ioAdd()`로 등록한다. 표준 입력이 일반 파일이면 `ExTimer`로 읽는다. FIFO와 표준
입력은 별도의 줄 버퍼를 사용하고 완성된 명령을 읽은 순서대로 보관한다. GUI 메시지를
처리한 뒤 타이머에서 명령을 한 줄씩 실행한다. 실행한 줄의 명령 콜백은 `Ex_Break`를
반환해 해당 줄의 처리를 끝낸다.
[FIFO 등록과 소유권](../src/watch.cpp#L601) · [표준 입력 등록](../src/watch.cpp#L809) · [줄 조립](../src/watch.cpp#L433) · [명령 해석](../src/watch.cpp#L397)

```mermaid
flowchart TD
    F["명령 FIFO"] --> I["ioAdd로 입력 감시"]
    P["표준 입력 파이프"] --> I
    R["표준 입력 파일"] --> T["ExTimer로 읽기"]
    I --> B["입력원별 버퍼에서 한 줄 조립"]
    T --> B
    B --> D["완성된 줄을 실행 대기에 보관"]
    D --> C["GUI 메시지 처리 후 대기 명령 한 줄 실행"]
    C -->|key 또는 click 또는 drag| K["키 또는 포인터 메시지 생성"]
    C -->|widget| W["WM_APP_WIDGET_COMMAND로 이름 저장"]
    C -->|page 또는 settings 또는 capture| A["창 명령 메시지 생성"]
    K --> Q["libex2 메시지 큐를 거쳐 GUI에서 처리"]
    W --> Q
    A --> Q
    Q -->|다음 주기| C
```

앱 명령 콜백의 `page`는 `WM_COMMAND`, `settings`는 `WM_APP_SHOW`를 발행한다.
`capture`는 파일 경로를 별도 요청 목록에 저장하고 `WM_APP_CAPTURE`를 발행한다.
`ExEmitMessage()`는 `ExMsg`를 큐에 복사하고 GUI watch를 깨운다. 명령을 읽은 다음
해당 창의 필터 또는 핸들러에서 상태 변경이나 그림 저장을 처리한다.
[앱 명령 변환](../src/appdemo2.cpp#L284) · [캡처 요청 등록](../src/view/wndmain.cpp#L362) · [메시지 복사](../../libex2/exmessage.cpp#L56) · [GUI watch 깨우기](../../libex2/exmessage.cpp#L115)

드래그 한 줄은 최대 열 개의 GUI 이벤트를 만든다. 타이머는 최대 크기의
묶음을 넣을 자리가 생길 때까지 명령을 대기 목록에 남긴다. 한 번 읽어 온
명령이 소비되면 해당 입력원에서 다음 묶음을 읽는다.
[명령 대기 및 입력 감시 재개](../src/watch.cpp#L513)

## 좌표 입력과 이름 기반 동작

좌표 입력은 포인터 판정과 드래그를 재현하는 데 쓴다. `key`는 `PostMessage()`로
`WM_KEYDOWN`을 보내고 Space에서는 공백 문자 메시지도 보낸다. `click`은
`EmitPtrEvent()`로 누름과 뗌을 발행한다. `drag`는 두 좌표 사이의 이동을 여덟 번
보내며, 각 표본이 큐에 들어가도록 이동 이벤트 제한을 해제한다. 좌표는 현재 창의
클라이언트 영역을 기준으로 한다.
[합성 입력 명령](../src/appdemo2.cpp#L214) · [포인터 메시지 발행](../src/message.cpp#L120)

`widget <경로>`와 `widget focus <경로>`는 위젯 이름을 사용한다. `enum`으로
위젯 트리를 확인하고 이름들을 `/`로 연결한다. 트리 전체에서 유일한 이름 하나로도
찾을 수 있다. 경로는 최대 63바이트이며 `ExMsg::u64`에 복사된다.
처리 시점에 위젯의 가시성, 활성 플래그, 현재 모달의 범위를 확인한다. 활성화는
`invokeListener(Ex_CbActivate)`를, 포커스 이동은 `giveFocus()`를 사용한다.
[위젯 열거 명령](../src/appdemo2.cpp#L328) · [경로 저장](../src/widgetcommand.cpp#L20) · [위젯 검색과 동작](../src/widgetcommand.cpp#L129) · [활성 모달 선택](../src/view/wndmain.cpp#L262)

`SendWidgetAction()`을 쓰는 메뉴와 정보 페이지 버튼은 이름으로 활성화됐을 때
창 핸들러를 즉시 호출한다. 예를 들어 `widget menu/menu_6`으로 설정을 열면 설정
팝업이 이미 표시된 상태에서 중첩 모달 루프가 다음 `capture`나 팝업 내부
`widget` 명령을 처리한다. 마우스나 키 입력에서 시작한 같은 버튼 동작은 후속 창
메시지를 큐에 넣는다. 예를 들어 메뉴를 누르는 `click` 뒤에 `capture`를 함께
보내면 메뉴의 화면 전환이나 팝업 표시가 먼저 반영된다. 팝업을 여는 클릭에 이어진
좌표 입력도 그 모달 루프에서 다음 명령으로 처리된다.
[메뉴 동작](../src/view/wgtmenu.cpp#L134) · [동작 전달 분기](../src/widgetcommand.cpp#L180) · [팝업의 대기 입력 정리](../src/view/wgtpopup.cpp#L216)

## 입력 녹화와 타이머 재생

`--record FILE`은 우선순위 `1`의 창 필터에서 디스패치된 포인터, 휠, 키, 문자
이벤트를 기록한다. `appdemo2-input-v1` 머리글 뒤에 첫 입력부터의 경과 시간,
이벤트 이름, `wParam`, `lParam`, 좌표, 플래그를 한 줄씩 기록한다. `key`, `click`,
`drag`로 발행한 입력도 같은 필터를 지나간다. `page`나 `widget`처럼 앱 동작을
요청하는 명령은 별도의 명령 스크립트로 보관한다.
[기록 대상과 형식](../src/inputrecording.cpp#L19) · [녹화 필터 등록](../src/inputrecording.cpp#L100) · [기록 처리](../src/inputrecording.cpp#L139)

```mermaid
flowchart LR
    A["GUI 입력 메시지"] --> B["녹화 필터가 정해진 입력 이벤트 기록"]
    B --> C["경과 시간과 이벤트를 적은 파일"]
    C --> D["재생 시작 때 형식과 시간 순서 확인"]
    D --> E["ExTimer로 다음 입력 시점 예약"]
    E --> F["ExMsg 한 건씩 발행"]
    F --> G["GUI 필터와 위젯이 입력 처리"]
    F --> H{"다음 입력이 있는가"}
    H -->|예| E
    H -->|아니요| I["재생 종료"]
```

`--replay FILE`은 파일을 읽어들이고, 단발 `ExTimer`에서 시간에 맞춰 메시지를
하나씩 발행한다. 같은 시간으로 기록된 이벤트도 타이머를 1ms 뒤로 재예약해
큐에서 개별 입력을 처리할 기회를 준다. 좌표를 재현하려면 녹화와 같은 창 크기와
초기 화면 상태에서 시작한다. 재생 완료 뒤에는 앱에서 결과를 확인할 수 있으며,
녹화에 앱을 종료하는 입력이 들어 있으면 그 입력도 재생된다. 앱을 시작할 때
`--record FILE`과 `--replay FILE` 중 하나를 지정한다.
[옵션 처리](../src/appdemo2.cpp#L543) · [입력 파일 검사](../src/inputrecording.cpp#L42) · [재생 예약과 발행](../src/inputrecording.cpp#L174)

## 캔버스를 PNG로 저장하기

`capture <파일 경로>`를 처리할 때 `WndMain`은 대기 중인 그리기를 `flush()`로
반영하도록 요청한다. `LcdOut::capturePng()`는 창 캔버스의 Cairo 대상 표면을 현재
크기의 PNG로 저장한다. 화면 출력에 적용하는 회전이 있다면 PNG는 회전 전의 캔버스
기준이다. 상대 경로는 앱의 작업 디렉터리에 해당한다. 기존 경로는 보호하고 파일을
새로 만들며, 쓰기나 닫기에 실패하면 해당 요청이 생성한 빈 파일 또는 부분 파일을
정리한다.
[캡처 명령 처리](../src/view/wndmain.cpp#L387) · [PNG 파일 생성과 저장](../src/lcdout.cpp#L272)

```mermaid
flowchart LR
    A["capture 명령"] --> B["파일 경로를 요청 목록에 보관"]
    B --> C["GUI가 WM_APP_CAPTURE 처리"]
    C --> D["새 파일 열기"]
    D --> E["flush로 대기 중인 그리기 반영"]
    E --> F["Cairo 캔버스를 PNG로 기록"]
```

`appdemo2` 디렉터리에서 실행 중인 앱에 설정 화면 열기와 캡처를 연달아 보낼 수 있다.

```sh
printf '%s\n' 'widget menu/menu_6' 'capture settings view.png' > /tmp/appdemo2.fifo
```

표준 입력으로 명령을 보내는 새 인스턴스에서는 정보 페이지를 저장하고 종료할 수 있다.

```sh
printf 'page 2\ncapture about.png\nquit\n' | ../out/appdemo2_x11_x64.bin
```

[유형별 문서 목록](README.md) · [명령 목록과 사용 예](../README.md#fifo와-표준-입력-명령)
