# 리소스와 타이머

앱은 설정 값을 `Env`, 현재 스킨과 언어 및 공용 그리기 자원을 `Res`에 둔다. 시계, 로봇, 커서의 `ExTimer` 콜백은 GUI watch에서 상태를 업데이트하고 해당 화면 영역의 갱신을 요청한다. [설정 형식](../src/env.h#L17) · [공용 리소스 형식](../src/res.h#L32) · [GUI watch의 타이머 실행](../../libex2/exwatch.cpp#L470)

## 스킨과 언어 적용

시작 시 `initEnv()`가 기본값과 INI 값을 읽는다. `initRes()`의 `applyUiSettings(env.ui)`로 Night 또는 Day 색상 팔레트와 영어 또는 한국어 문자열 표를 선택한다. 그리기 함수는 `res.c`에서 팔레트를 읽는다. 메뉴는 `res.s`의 멤버를 그릴 때 조회하고, 버튼은 `setText()`로 문자열을 복사하고 갱신 영역에 추가한다. [설정 읽기](../src/env.cpp#L249) · [리소스 초기화](../src/res.cpp#L317) · [메뉴 문자열 조회](../src/view/wgtmenu.cpp#L61) · [버튼 문자열 갱신](../src/view/wgtbutton.cpp#L35)

```mermaid
flowchart TD
    boot["기본값과 appdemo2.ini 로드"] --> apply["applyUiSettings로 색상과 문구 선택"]
    open["설정 팝업에서 스킨과 언어 편집"] --> accept{"저장 선택"}
    accept -->|예| save["잠금을 잡고 최신 INI에 변경을 합쳐 교체"]
    accept -->|아니오| keep["기존 화면과 설정 유지"]
    save --> success{"저장 성공"}
    success -->|예| apply
    success -->|아니오| restore["이전 설정 복원과 실패 표시"]
    apply --> redraw["새 문구를 사용하고 화면을 그림"]
```

설정 팝업에서 저장을 선택하면 `WndMain::showSettings()`가 새 설정으로 `saveEnv()`를 호출한다. 저장에 성공하면 `applyUiSettings()`로 표를 다시 만들고, 세 페이지의 `refreshStrings()`를 거쳐 배경과 버튼 문구 갱신을 요청한다. 저장에 실패하면 이전 `env.ui`를 복원하고 상태 바에 실패를 표시한다. [설정 반영](../src/view/wndmain.cpp#L581) · [INI 저장과 교체](../src/env.cpp#L632)

`saveEnv()`는 마지막으로 읽거나 저장한 값과 현재 값을 비교한다. 변경이 있으면 `appdemo2.ini.lock`을 잡고 최신 INI를 읽어 이 인스턴스가 변경한 항목을 합친 뒤 파일을 교체한다. 스킨과 언어는 각각 합친다. 사용자 목록에서 Save를 누르면 변경을 반영한 목록을 현재 INI 형식으로 저장한다. 다른 인스턴스가 사용자 목록을 먼저 저장했고 두 목록이 서로 다르면 충돌을 알린다. 팝업을 다시 열면 최신 목록을 표시한다. [변경 병합과 충돌 판단](../src/env.cpp#L632)

## 글꼴과 이미지 수명

1. `initRes()`는 Linux에서 작업 디렉터리, Windows에서 실행 파일이 있는 디렉터리를 기준으로 리소스 경로를 찾는다. `ExCairo::Face::initFtLib()`를 호출한 뒤 기본·굵은 나눔고딕을 로드하고 `ExImage::load()`로 프로그램 정보 페이지의 이미지를 연다. [플랫폼별 기준 경로](../src/env.cpp#L249) · [리소스 경로 탐색](../src/res.cpp#L282) · [글꼴과 이미지 로드](../src/res.cpp#L317)
2. `drawText()`가 문자열 정렬과 렌더링에 이미 로드한 face를 사용한다. face가 비어 있으면 Cairo의 기본 글꼴을 사용한다. 정보 페이지는 로드한 이미지 표면을 배치 크기에 맞춰 그리며, 표면이 있을 때 이미지 그리기를 수행한다. [공용 글꼴 적용](../src/view/drawing.cpp#L357) · [이미지 합성](../src/view/wgtpages.cpp#L842)
3. 종료 시 앱이 위젯과 캔버스를 정리한 뒤 `finiRes()`를 호출한다. 각 글꼴 face를 먼저 제거하고 FreeType 라이브러리를 닫는다. 공용 `Res`가 소멸할 때 `ExImage` 소멸자가 이미지 표면과 저장 공간을 해제한다. [종료 순서](../src/appdemo2.cpp#L568) · [글꼴 정리](../src/res.cpp#L348) · [ExImage 소멸자](../../libex2/eximage.cpp#L12)

## 반복 타이머와 단발 타이머

`ExTimer::init(watch, owner, callback)`으로 타이머에 watch와 콜백을 지정한다. `watch` 인자가 `nullptr`이면 libex2가 `exWatchLast`를 선택하며, 현재 앱 초기화에서는 GUI watch를 가리킨다. `start(initial, repeat)`의 인자는 밀리초 단위다. 둘째 인자가 생략되거나 0이면 예약된 콜백이 한 번 실행된다. 양수이면 콜백이 계속 실행을 허용할 때 같은 주기로 다시 예약한다. [ExTimer 설정과 시작 인터페이스](../../libex2/extimer.h#L61) · [GUI watch 지정](../../libex2/exthread.cpp#L337) · [타이머 호출과 재등록](../../libex2/extimer.cpp#L49) · [시간 단위 변환](../../libex2/extimer.cpp#L152)

| 용도 | 예약 | 콜백의 갱신 범위 |
| --- | --- | --- |
| 시계와 상태 출력 | 창을 시작할 때 즉시 한 번 표시하고 `start(1000, 1000)`으로 갱신 | 시계와 상태 표시의 오른쪽을 각각 `damage(ExBox)`로 갱신한다. [초기 예약](../src/view/wndmain.cpp#L733) · [영역 갱신](../src/view/wndmain.cpp#L205) |
| 태엽 로봇 | 토이 페이지가 보이고 일시정지 상태가 아닐 때 `start(50, 50)` | 다음 회전 각도를 계산하고 `stage.damage()`로 무대만 갱신한다. 페이지를 떠날 때 타이머를 정지한다. [페이지 전환](../src/view/wndmain.cpp#L506) · [로봇 갱신](../src/view/wgtpages.cpp#L594) · [재생 상태](../src/view/wgtpages.cpp#L640) |
| 커서 표시 | 포인터 입력을 관찰하는 필터에서 `start(1)`을 예약하고, 콜백이 필요한 시간만큼 단발 타이머를 다시 예약 | 위치를 옮길 때 `setPos()`를 사용하고, 불투명도가 바뀌면 표시 위젯에만 `damage()`를 호출한다. [포인터 관찰](../src/view/cursorfeedback.cpp#L90) · [페이드 진행](../src/view/cursorfeedback.cpp#L122) |

```mermaid
flowchart TD
    input["포인터 입력과 단발 타이머 예약"] --> show["윗단에 32×32 표시 위젯 배치"]
    show --> hold["마지막 입력부터 650 ms 유지"]
    hold --> fade["33 ms 간격으로 알파를 줄임"]
    fade --> expired{"표시 시간 만료"}
    expired -->|아니오| fade
    expired -->|예| hide["표시를 숨기고 예약 종료"]
```

커서의 페이드 시간은 약 350ms다. 새 포인터 입력이 들어오면 기준 시간을 갱신하고 예약된 타이머를 교체한다. 터치 취소에서는 타이머를 멈추고 표시를 즉시 숨긴다. 창 파괴 콜백에서는 시계와 로봇 타이머를 멈추고, 커서 필터를 제거하고 타이머를 정리한다. [커서 시간 상수와 해제](../src/view/cursorfeedback.cpp#L10) · [터치 취소 처리](../src/view/cursorfeedback.cpp#L90) · [창 파괴 콜백](../src/view/wndmain.cpp#L183)

[유형별 문서 목록](README.md) · [그리기와 부분 갱신](04-rendering-damage.md)
