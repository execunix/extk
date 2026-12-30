# extkbldr 03 · 속성 검증과 실행 취소

[extkbldr](extkbldr.md) · [앱 색인](README.md) · [English](../../en/app/extkbldr-03.md)

## 개요

**적용** 버튼의 문구를 바꾼 뒤 같은 화면에서 이미 쓰는 ID를 입력해보면 됩니다. 새 문구는 그대로 남고 편집기는 중복 ID를 거부합니다. 이때 실행 취소를 한 번 하면 어떤 값이 복원되는지 확인합니다.

**핵심 요약**

- `applyAttr()`는 속성 이름과 값을 문자열로 받습니다. `UiEditor::setAttr()` 또는 `setAttrs()`가 새 값을 검사합니다.
- 편집기는 수정한 XML 전체를 `ExModel`로 읽을 수 있을 때만 이전 XML을 실행 취소 목록에 넣습니다. 거부된 변경은 목록에 남지 않습니다.
- 편집기는 `savedXml`로 저장하지 않은 변경을 확인하고, `originalXml`과 디스크의 내용을 비교해 외부 변경을 감지합니다.

## 정상 입력과 거부되는 입력 비교하기

X11에서 `extk-1.2/`를 기준으로 실행해주세요. 이 실습에서는 원본을 저장할 필요가 없습니다.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
"$bin" edit extkbldr/ui/demo.xml --select btnApply --tab props
```

1. 오른쪽 속성에서 `text`를 `Apply`로 바꾸고 `Enter`를 눌러주세요. 버튼 문구가 바뀝니다.
2. `id`에 옆 버튼의 이름인 `btnReset`을 입력하고 확정해주세요. 상태 줄에서 중복 진단을 확인해주세요. 원래 ID인 `btnApply`와 새 문구 `Apply`가 함께 유지됩니다.
3. 캔버스에서 버튼을 다시 선택하고 `Ctrl+Z`를 눌러주세요. 문구가 **적용**으로 돌아갑니다. `Ctrl+Y`를 누르면 다시 `Apply`로 바뀝니다. 거부된 ID 변경은 실행 취소 단계를 소모하지 않습니다.

## 속성 행에서 XML까지

[EditorView::applyAttr()](../../../../extkbldr/src/editwin.cpp)는 입력란의 `onCommit`과 스위치의 `Change` 등 서로 다른 입력을 속성 이름과 문자열 값으로 받습니다. 테스트 모드에서는 편집을 거부합니다. 프로젝트 링크의 출발점인 위젯에서 ID를 바꾸거나 `onClick` 핸들러를 추가하려면 먼저 콜백 탭에서 링크를 제거해야 합니다.

선택이 하나이면 [UiEditor::setAttr()](../../../../extkbldr/src/editor.cpp), 여러 개이면 `setAttrs()`가 처리합니다. 여러 위젯을 선택하면 `rebuildInspector()`가 선택 순서와 관계없이 모든 위젯에서 이름과 타입이 같은 속성만 표시합니다. 한 위젯의 속성은 아래 순서로 검사합니다.

| 검사 대상 | 판정 | 실패했을 때의 단서 |
| --- | --- | --- |
| 노드와 클래스 | `node()`와 `classOf()`로 편집 대상을 찾습니다. 빈 값은 속성이 이미 없을 때만, 나머지는 기존 값과 같을 때 바로 반환합니다. | 잘못된 경로이면 위젯을 다시 고릅니다. |
| 이벤트 | `exEventFromAttr()`로 분류한 뒤 `hasEvent()`와 `exIsIdentifier()`로 검사합니다. | `apply-clicked`처럼 하이픈이 든 함수 이름은 거부됩니다. |
| 일반 속성 | `findProp()`로 정의를 찾고 `exParseValue()`로 형식을 검사합니다. | 필수인 루트의 `w`와 `h`는 지울 수 없습니다. |
| ID | 식별자 규칙을 확인하고 문서의 ID 목록에서 중복을 찾습니다. | 다른 부모의 자식도 같은 문서 안에서는 ID가 달라야 합니다. |

[demo.xml](../../../../extkbldr/ui/demo.xml)에서 `<Resources>` 안의 `<Image id="photo" …/>`는 리소스를 등록합니다. 화면의 `<Image id="preview" …/>`와 `<Label id="title" …/>`은 모두 `ExLabel`로 생성됩니다. `preview`는 `photo`를 그립니다. `title`의 `src`를 `photo`로, `fit`을 `contain`으로 설정하면 이미지 위에 제목이 표시됩니다. `src`를 지우면 제목만 남습니다. `btnApply`는 [XML 버튼](../api/ClassHierarchy.md#palette-and-xml-tags)인 `ExXmlButton`이므로 `src`와 `fit`을 지원하지 않습니다.

선택 속성에 빈 값을 적용하면 그 속성을 지워 기본값을 사용합니다. 예를 들어 `anchor=""`는 위젯을 어느 가장자리에도 고정하지 않지만, ×를 눌러 속성을 지우면 기본값 `left,top`으로 돌아갑니다. 입력이 실패하면 `needPanels`를 세워 다음 프레임에 문서 값을 다시 보여 줍니다.

## 문서 전체를 되돌리는 방법

`before = toXml()`로 변경 직전의 XML을 보관한 다음 속성을 수정합니다. `commitOrRevert()`가 새 문서 전체를 `ExModel`로 읽을 수 있으면 `before`를 `undoStack`에 넣고 `redoStack`을 비웁니다. 200개를 넘으면 가장 오래된 항목을 버립니다. 모델 검사가 실패하면 첫 오류를 전달하고 `restore(before)`로 트리를 복구합니다.

`undo()`는 현재 XML을 다시 실행할 목록에 넣고 이전 XML을 복구합니다. `redo()`는 두 목록을 반대로 사용합니다. 프로젝트에서는 `cmdUndo()`가 복구한 화면으로 전체 프로젝트 링크를 다시 검사합니다. 링크가 끊어지면 방금 되돌린 변경을 다시 적용하고 이유를 표시합니다.

## 저장 충돌과 형식 오류 구분하기

[UiEditor::save()](../../../../extkbldr/src/editor.cpp)는 편집기와 디스크에서 생긴 변경을 구분합니다. 현재 편집 내용은 마지막으로 저장한 상태를 직렬화한 `savedXml`과 비교합니다. 마지막으로 읽거나 저장한 파일의 바이트는 `originalXml`에 보관합니다. 기존 단일 화면을 같은 파일에 저장할 때 외부 변경이나 삭제가 감지되면 쓰기를 중단합니다. `Ctrl+Shift+S`로 다른 이름을 지정해 작업을 보존해주세요.

`edit new.xml`처럼 아직 없는 경로를 지정해도 첫 저장 전에는 `hasDiskCopy()`가 거짓입니다. 편집하지 않고 `Ctrl+G`를 눌러도 코드 생성 전에 XML을 저장합니다. 그사이에 같은 경로에 파일이 생기면 덮어쓸지 확인합니다. 다른 폴더에 저장하면 설계 화면에서 새 폴더를 기준으로 상대 경로의 리소스를 다시 읽습니다.

아래 [중복 ID 시험 파일](../../../../extkbldr/test/bad/duplicate_id.xml)은 외부 변경 없이도 실패합니다. 검사기는 4행의 두 번째 `a`를 보고하고 종료 상태 1을 반환합니다.

```sh
./out/dbg/extkbldr_x11_x64_a.bin check extkbldr/test/bad/duplicate_id.xml
```

## 마치며

편집기가 중복 ID를 거부한 뒤 `Ctrl+Z`를 누르면 직전에 수정한 버튼 문구가 원래대로 돌아옵니다. 저장할 때 외부 변경을 감지하면 `Ctrl+Shift+S`로 다른 이름을 지정해 두 편집본을 모두 보존할 수 있습니다.

다음 글에서는 텍스트 편집과 한글 검색을 살펴봅니다. 읽어 주셔서 감사합니다.

[이전 · 02](extkbldr-02.md) · [앱 목차](extkbldr.md) · [다음 · 04](extkbldr-04.md)
