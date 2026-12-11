# appdemo2의 libex2 API 사용 패턴

appdemo2의 Linux X11과 fb0 코드에서 API가 연결되는 순서를 유형별로 정리했다. 흐름도에서 관심 있는 경로를 찾은 뒤 소스 링크를 따라가면 초기화, 이벤트 처리, 그리기, 정리의 호출 위치를 확인할 수 있다.

```mermaid
flowchart LR
    Input["X11·evdev·FIFO·표준 입력"] --> Watch["WatchApp과 ExMsg 큐"]
    Watch --> Dispatch["윈도우 필터와 위젯 콜백"]
    Dispatch --> Tree["위젯 상태·배치·포커스"]
    Timer["ExTimer"] --> Tree
    Tree --> Damage["변경 영역 계산"]
    Damage --> Canvas["ExCairo로 캔버스 그리기"]
    Canvas --> Screen["X11 또는 fb0 출력"]
    Canvas --> Png["명령으로 PNG 저장"]
```

| 유형 | 문서 | 따라갈 API와 예제 |
| --- | --- | --- |
| 1 | [프로그램 시작과 입력 메시지](01-app-lifecycle-and-input.md) | `ExApp`, `ExWatch`, `ioAdd()`, `ExMsg`, X11 키와 evdev 터치 |
| 2 | [위젯 트리와 레이아웃](02-widget-tree-layout.md) | `ExWidget::init()`, `layout()`, `Ex_CbLayout`, 메뉴와 페이지 배치 |
| 3 | [위젯 이벤트와 포커스](03-widget-events-focus.md) | 활성화와 반복 입력, `setSelect()`, `setCapture()`, `giveFocus()` |
| 4 | [렌더링과 부분 갱신](04-rendering-damage.md) | `ExDrawFunc`, `ExCairo`, `damage()`, 컬링, 알파 합성, X11 크기 조절 |
| 5 | [리소스와 타이머](05-resources-timers.md) | 폰트·이미지, 스킨과 표시 언어, `ExTimer`, 토이 애니메이션과 커서 페이드 |
| 6 | [윈도우 필터와 모달](06-filters-and-modals.md) | `addFilter()`와 `removeFilter()`, `addHandler()`, `ExModalBlock()`, 중첩 팝업 |
| 7 | [명령과 자동화](07-command-automation.md) | FIFO와 표준 입력, 이름으로 위젯 실행, 녹화·재생, PNG 캡처 |

[appdemo2 README](../README.md)에는 빌드 명령, 조작 예제, 알파 합성과 컬링의 측정 결과가 있다.
