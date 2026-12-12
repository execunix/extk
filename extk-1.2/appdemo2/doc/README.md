# appdemo2의 libex2 API 사용 패턴

appdemo2의 Linux X11·fb0와 Windows 코드에서 libex2 API를 어떻게 연결하는지 정리했다.
흐름도에서 경로를 고르고 소스 링크를 따라가면 입력이 위젯을 거쳐 화면에 반영되는 위치를 확인할 수 있다.

```mermaid
flowchart LR
    Input["Linux X11·evdev·FIFO"] --> Watch["WatchApp"]
    Commands["Windows 명명 파이프·공통 표준 입력"] --> Watch
    Watch --> Queue["ExMsg 큐"]
    Queue --> Dispatch["창 필터·기본 처리·핸들러"]
    Win["Win32 창 메시지"] --> Dispatch
    Dispatch --> Tree["위젯 상태·배치·포커스"]
    Timer["ExTimer"] --> Tree
    Tree --> Damage["변경 영역 계산"]
    Damage --> Canvas["ExCairo로 캔버스 그리기"]
    Canvas --> Screen["X11·fb0·Windows GDI 출력"]
    Canvas --> Png["명령으로 PNG 저장"]
```

| 유형 | 문서 | 따라갈 API와 예제 |
| --- | --- | --- |
| 1 | [프로그램 시작과 입력 메시지](01-app-lifecycle-and-input.md) | `ExApp`, `ExWatch`, `ioAdd()`, `ExMsg`, Linux 장치 입력과 Windows 메시지 루프 |
| 2 | [위젯 트리와 레이아웃](02-widget-tree-layout.md) | `ExWidget::init()`, `layout()`, `Ex_CbLayout`, 메뉴와 페이지 배치 |
| 3 | [위젯 이벤트와 포커스](03-widget-events-focus.md) | 활성화와 반복 입력, `setSelect()`, `setCapture()`, `giveFocus()` |
| 4 | [그리기와 부분 갱신](04-rendering-damage.md) | `ExDrawFunc`, `ExCairo`, `damage()`, 컬링, 알파 합성, X11·Windows 크기 조절 |
| 5 | [리소스와 타이머](05-resources-timers.md) | 폰트·이미지, 스킨과 표시 언어, `ExTimer`, 토이 애니메이션과 커서 페이드 |
| 6 | [메시지 필터와 모달 팝업](06-filters-and-modals.md) | `addFilter()`와 `removeFilter()`, `addHandler()`, `ExModalBlock()`, 중첩 팝업 |
| 7 | [명령과 입력 자동화](07-command-automation.md) | FIFO·명명 파이프·표준 입력, 이름으로 위젯 실행, Linux 녹화·재생, PNG 캡처 |
| 8 | [특수 이벤트 처리기](08-custom-event-handler.md) | Windows의 창 필터 등록, Linux X11의 이벤트 루프 처리기 교체와 목록 휠 사례 |

[appdemo2 README](../README.md)에는 빌드 명령, 조작 예제, 알파 합성과 컬링의 측정 결과가 있다.
