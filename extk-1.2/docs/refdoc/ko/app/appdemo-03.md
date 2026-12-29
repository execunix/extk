# appdemo 03 · 버튼 입력과 포커스 이동

[appdemo](appdemo.md) · [앱 색인](README.md) · [English](../../en/app/appdemo-03.md)

## 개요

같은 버튼을 짧게 누를 때와 길게 누를 때 패널이 얼마나 움직이는지 비교합니다. 패널은 한 번에 10픽셀씩 움직입니다. 화면에서 이동 거리를 살펴보고 왼쪽 패널의 `Hold to Log` 버튼으로 반복 횟수를 확인합니다.

**핵심 요약**

- 누름, 반복, 놓기와 키보드 활성화는 모두 `Ex_CbActivate`에 등록한 `onActBtns()`로 전달되며, 리스너는 `ExCbInfo::type`으로 단계를 구분합니다.
- 버튼을 누르고 250 ms가 지나면 첫 반복이 발생하고 이후 100 ms마다 반복됩니다. 같은 위젯 위에서 손을 떼고 취소 표시가 없어야 마지막 활성화가 전달됩니다.
- 방향키와 `Tab`의 포커스 이동은 `focusmap`과 패널별 마지막 포커스 기록으로 처리합니다.

## 이동 단위와 반복 횟수 확인하기

Linux X11에서 `extk-1.2/`의 [실행 절차](appdemo-01.md)를 따라 윈도우를 열고 `Right Panel`로 오른쪽 패널을 표시해주세요. 소스에서 하단의 가장 왼쪽 버튼은 `btns0[0]`입니다.

| 조작 | 관찰할 결과 |
| --- | --- |
| `Move Left`를 짧게 클릭합니다. | 오른쪽 패널이 왼쪽으로 10픽셀 이동합니다. |
| 같은 버튼 위에서 반복 이동이 시작될 때까지 누르고 있다가 놓습니다. | 반복할 때마다 패널이 왼쪽으로 10픽셀씩 움직입니다. 놓을 때 추가 이동은 없습니다. |
| `Move Right`를 짧게 클릭합니다. | 패널이 오른쪽으로 10픽셀 이동합니다. |
| 왼쪽 패널의 `Hold to Log`를 누른 채 포인터를 버튼 위에 둡니다. | 터미널에 `Ex_CbButRepeat 1`, `Ex_CbButRepeat 2`처럼 이 버튼의 반복 횟수가 차례로 표시됩니다. |

## 한 리스너가 네 종류의 입력을 받는 과정

[WndMain::initBtn()](../../../../appdemo/src/view/wndmain.cpp)은 `Ex_Selectable`, `Ex_AutoHighlight`, `Ex_FocusRender`를 설정하고 `Ex_CbActivate`에 `onActBtns()`를 등록합니다. 리스너를 찾는 키는 같지만 콜백이 받는 `ExCbInfo::type`은 단계마다 달라집니다.

```text
WM_LBUTTONDOWN → Ex_CbButPress → giveFocus()
                 └─ ExWindow::onRepeatBut() → Ex_CbButRepeat × N
WM_LBUTTONUP   → Ex_CbButRelease
                 └─ Ex_CbActivate (subtype = N)
```

[DefWndProc()](../../../../libex2/extk/exwproc.cpp)는 누른 위젯을 `wgtPressed`에 기록하고 `Ex_ButPressed`를 설정합니다. 누름 콜백 뒤에도 대상이 같으면 메시지를 `repeatMsg`에 복사하고 타이머를 시작합니다. [기본 설정](../../../../libex2/extk/exapp.cpp)은 첫 반복까지 250 ms, 이후 간격 100 ms입니다.

[ExWindow::onRepeatBut()](../../../../libex2/extk/exwindow.cpp)은 누른 위젯이 포인터 아래의 `wgtEntered`와 같을 때 카운터를 늘리고 메시지 사본으로 콜백을 호출합니다. 놓으면 타이머를 멈추고 누름 상태를 해제합니다. 같은 위젯 위에서 놓고 취소 표시가 없을 때만 마지막 활성화를 전달합니다. 이동 버튼은 반복할 때마다 `setPos()`를 호출합니다. 마지막 활성화 때는 `subtype`이 0인 경우에만 호출합니다.

## 키보드로 같은 동작 재현하기

`Right Panel`로 패널을 표시한 직후 오른쪽 방향키를 한 번 누르고 `Space`를 눌러주세요. `Move Left`에 포커스가 옮겨 가고 패널이 왼쪽으로 한 칸 움직입니다. `onFilter()`가 `WM_KEYDOWN`에서 포커스가 있는 위젯에 `Ex_CbActivate`와 `subtype = 0`을 직접 전달합니다.

`moveFocus()`는 `focusmap`에서 현재 버튼의 행과 이동 방향의 열을 찾습니다. `Home`과 `Backspace`는 왼쪽 첫 버튼으로 바로 이동합니다. 여기서 위쪽 방향키를 누르면 마지막 버튼으로 순환합니다. `Tab`과 `Shift+Tab`으로 패널을 바꾸면 `onFocused()`가 그 패널에서 마지막으로 포커스를 받았던 버튼에 포커스를 돌려줍니다. 기록이 없으면 `onFocused()`가 첫 버튼을 선택합니다.

## 버튼이 반응하지 않을 때

버튼을 누른 채 포인터를 밖으로 옮기고 첫 반복이 시작되기 전에 마우스 버튼을 놓아보면 됩니다. 놓기 콜백은 실행되지만 패널은 움직이지 않습니다. 누른 상태에서 X11 윈도우가 포커스를 잃거나 숨겨지면 `Ex_PtrCancelled`가 붙은 해제 메시지로 진행 중인 동작을 취소합니다. 이미 처리한 반복 이동은 그대로 남습니다.

## 마치며

이동 버튼을 길게 누르면 패널이 반복할 때마다 10픽셀씩 움직입니다. 마지막 활성화 때 `onActBtns()`는 `subtype`에서 반복 횟수를 확인합니다. 이미 한 번이라도 반복했다면 손을 떼도 패널이 더 움직이지 않습니다.

다음 글에서는 팝업 메뉴와 모달 대화상자를 살펴봅니다. 읽어 주셔서 감사합니다.

[이전 · 02](appdemo-02.md) · [앱 목차](appdemo.md) · [다음 · 04](appdemo-04.md)
