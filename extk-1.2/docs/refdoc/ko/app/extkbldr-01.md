# extkbldr 01 · XML에서 첫 편집 화면까지

[extkbldr](extkbldr.md) · [앱 색인](README.md) · [English](../../en/app/extkbldr-01.md)

## 개요

[데모 화면](../../../../extkbldr/ui/demo.xml)에서 **적용** 버튼을 선택하면 트리의 `Button btnApply` 행이 파랗게 바뀌고 캔버스에 크기 조절점 여덟 개가 나타납니다. 오른쪽 **콜백** 탭에는 `onClick`에 지정한 `applyClicked`가 표시됩니다. 세 곳에서 같은 버튼을 찾는 과정을 살펴봅니다.

**핵심 요약**

- 트리 행, 캔버스의 크기 조절점, 콜백 탭은 모두 같은 선택 경로를 기준으로 표시됩니다.
- `UiPath`는 루트에서부터 위젯 자식만 세는 인덱스 배열이므로, 다시 열 때 같은 위젯을 고르려면 ID를 사용합니다.
- `frame()`은 `needDesign`, `needPanels`, `needOverlay` 플래그에 따라 필요한 부분만 다시 만듭니다.

## 같은 화면을 두 가지로 저장하기

Linux x86-64에서 `extk-1.2/`로 이동해 [빌더를 준비](extkbldr.md#examples)해주세요. 아래 명령은 X 서버 없이 실행할 수 있습니다. 출력 폴더를 열어 두 PNG를 비교해주세요.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
xml=extkbldr/ui/demo.xml
work=$(mktemp -d)
"$bin" check "$xml"
"$bin" render "$xml" -o "$work/screen.png"
"$bin" edit "$xml" --select btnApply --tab callbacks --snapshot "$work/editor.png"
echo "$work"
```

`check`는 문서를 검사합니다. `screen.png`에는 800 × 480 화면이 들어가고 `editor.png`에는 선택한 행과 오른쪽 탭, 도구 모음도 들어갑니다. X11에서 마지막 편집 명령의 `--snapshot`과 출력 경로를 빼면 직접 조작할 수 있습니다.

![왼쪽 트리에서 btnApply가 선택되고 오른쪽 콜백 탭에 applyClicked가 표시된 편집기](img/extkbldr-apply.png)

## 버튼을 나타내는 세 가지 자료구조

[명령 처리부](../../../../extkbldr/src/main.cpp)의 `runEdit()`가 옵션을 해석하면 [cmdEdit()](../../../../extkbldr/src/editwin.cpp)가 파일 종류를 결정합니다. 기존 화면 XML은 `UiEditor::load()`로 읽고 프로젝트는 시작 모듈을 먼저 찾습니다. 같은 XML도 `--text`를 주면 원문 편집기로 열리므로 `--select`와 함께 지정할 수 없습니다.

| 편집 단계 | 보관하는 정보 | 버튼을 찾는 방법 |
| --- | --- | --- |
| [UiEditor](../../../../extkbldr/src/editor.h) | `ExXmlNode` 트리와 문자열 속성 | `selectById()`가 `id`를 비교하고 `UiPath`를 선택합니다. |
| [UiEditor::model()](../../../../extkbldr/src/editor.cpp) | 직렬화한 XML에서 읽은 `ExModel` | 속성 값의 형식과 이벤트를 검사하고 문서 폴더를 기준으로 리소스를 해석합니다. |
| [ExDoc::buildIsolated()](../../../../libex2/exux/exdoc.cpp) | 미리보기 영역에 붙인 실제 위젯 | `rebuildItems()`가 경로와 위젯 포인터, 화면 사각형을 한 항목으로 묶습니다. |

`UiPath`는 루트에서 선택한 위젯까지의 경로를 나타내는 인덱스 배열입니다. 각 단계에서 `Resources`를 건너뛰고 **자식 위젯만** 0부터 셉니다. 루트에서 `header` 다음에 오는 `controls`는 1번입니다. 그 안에서 슬라이더 다음에 오는 `btnApply`는 7번이므로 경로는 `[1, 7]`입니다. 앞쪽에 형제를 추가하면 번호가 달라집니다. 다시 열 때 같은 버튼을 고르려면 ID를 사용해주세요.

## 첫 프레임과 선택 후 프레임

1. [`ExHost::runGui()`](../api/ExHost.md#rungui)가 시작한 GUI 스레드에서 `cmdEdit()`가 `ExHost`와 `EditorView`를 만들고 `frame()`을 호출합니다. `--snapshot`을 지정하면 메인 스레드에서 같은 작업을 처리합니다. `needDesign`이 켜져 있으면 `rebuildDesign()`이 모델을 읽고 미리보기 루트를 만듭니다.
2. `--select`로 경로를 정하고 `setTab()`으로 콜백 탭을 고른 다음 `frame()`을 다시 부릅니다. `needPanels`는 트리와 속성 패널을, `needOverlay`는 선택 표시를 갱신합니다.
3. 스냅샷은 `renderPng()`로 저장하고 종료합니다. 대화형 실행에서는 뷰의 수명에 묶은 수신자를 `onKey`, `onPointerDown`, `onResize` 등의 게이트에 연결하고 `onFrame`에서 같은 `frame()`을 반복 호출합니다.

배율을 75%로 바꾸면 미리보기는 600 × 360이 됩니다. 각 축은 `(원래 크기 × 배율 + 50) / 100`을 정수로 계산한 뒤 최소 1로 제한합니다. 이때 XML의 너비와 높이는 유지됩니다.

## 선택이 보이지 않을 때

`--select badID`로 다시 저장해보면 됩니다. 표준 오류에 `no widget with id`가 나오더라도 PNG 쓰기에 성공하면 종료 상태가 0일 수 있습니다. 자동 검사에서는 종료 상태와 함께 진단, 트리의 선택 행, 콜백 이름도 확인해주세요.

## 마치며

`--snapshot`으로 저장한 PNG 한 장에서 트리의 선택 행과 캔버스의 크기 조절점, 콜백 이름을 함께 확인할 수 있습니다. 잘못된 ID를 지정해도 PNG가 저장될 수 있습니다. 자동 검사에서는 표준 오류도 확인해주세요.

다음 글에서는 클릭 판정과 드래그 배치를 살펴봅니다. 읽어 주셔서 감사합니다.

[앱 색인](README.md) · [앱 목차](extkbldr.md) · [다음 · 02](extkbldr-02.md)
