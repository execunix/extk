# ExTextEditor 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExTextEditor.md)

줄 번호를 보면서 UTF-8 문서를 편집하고 검색, 바꾸기와 실행 취소를 할 수 있습니다. `ExTextEditor`는 [ExBasic](ExBasic.md)을 상속하고 [ExTextInputTarget](ExTextInput.md#extextinputtarget)을 구현합니다. 값을 확정할 때 검증하는 입력란에는 [ExTextField](ExTextField.md)를 사용합니다.

[libex2/exux/extexteditor.h](../../../../libex2/exux/extexteditor.h) · [libex2/exux/extexteditor.cpp](../../../../libex2/exux/extexteditor.cpp) · [libex2/exux/extextsearch.cpp](../../../../libex2/exux/extextsearch.cpp)

[`create`](#create) · [`setDocument`](#setdocument) · [`setWrap`](#setwrap) · [`loadFile`](#loadfile) · [`setSelection`](#setselection) · [`find`](#find) · [`key`](#key)

## create

**Synopsis**

```cpp
#include <exux2.h>

ExTextEditor();
static ExTextEditor* create(ExWidget* parent);
void setGeometry(int32 x, int32 y, int32 w, int32 h) override;
```

**Arguments**

`parent`는 부모 위젯입니다. `x`와 `y`는 부모 안의 위치이고 `w`와 `h`는 너비와 높이입니다.

**Library**

`libexux` → `libex2`

**Description**

빈 문서를 편집할 위젯을 부모에 붙입니다. `setGeometry()`로 크기를 지정하고 [giveFocus()](ExWindow.md#givefocus)로 키보드 포커스를 요청합니다. XML에서는 [`<TextEditor>`](../../../../extkbldr/WIDGETS.md)로 생성합니다.

**Returns**

`create()`는 위젯 트리가 관리하는 편집기를 반환합니다. `setGeometry()`는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`setDocument`](#setdocument) · [`setWrap`](#setwrap) · [예제](#examples)

## setDocument

**Synopsis**

```cpp
#include <exux2.h>

using Document = ExTextDocument;
using Cursor = Document::Cursor;
struct View {
    Cursor cursor;
    size_t top = 0, sub = 0;
    int32 left = 0;
    bool trailing = false;
};

std::shared_ptr<Document> document() const noexcept;
void setDocument(std::shared_ptr<Document> value);
View view() const noexcept;
void restoreView(const View& state);
const std::string& text() const noexcept;
void setText(const std::string& text);
void newFile();
```

**Arguments**

`value`는 문서 핸들입니다. `state`는 저장한 보기 상태이고 `text`는 UTF-8 본문입니다.

**Library**

`libexux` → `libex2`

**Description**

`setDocument()`는 문서를 전환하고 커서와 스크롤 위치를 초기화합니다. 빈 핸들을 주면 새 문서를 만듭니다. 탭마다 `document()`와 `view()`의 결과를 보관하고 `setDocument()` 다음에 `restoreView()`를 호출하면 선택과 스크롤 위치를 복원할 수 있습니다.

`top`과 `sub`는 화면 맨 위에 표시하는 문서 줄과 줄바꿈으로 나뉜 행의 인덱스입니다. 둘 다 0부터 셉니다. `left`는 가로 스크롤 위치이며 `trailing`은 한 바이트 위치에 두 커서 위치가 있을 때 어느 쪽을 표시할지 정합니다. `setText()`는 현재 문서의 본문과 실행 취소 이력을 초기화하고 `newFile()`은 빈 문자열로 초기화합니다.

같은 문서를 여러 편집기에 연결하면 본문과 실행 취소 이력을 공유합니다. 각 편집기는 선택과 스크롤 위치를 별도로 관리합니다. 다른 보기에서 본문을 고치면 문서가 알린 원문 범위에 맞춰 선택 위치를 조정합니다.

**Returns**

`document()`는 문서의 공유 포인터를, `view()`는 보기 상태의 사본을, `text()`는 본문의 상수 참조를 반환합니다. 나머지 함수는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[ExTextDocument](ExTextDocument.md) · [`setSelection`](#setselection) · [`loadFile`](#loadfile) · [예제](#examples)

## setWrap

**Synopsis**

```cpp
#include <exux2.h>

static constexpr int32 defaultFontSize = 13;
void setWrap(bool on);
bool getWrap() const noexcept;
void setReadOnly(bool on);
bool isReadOnly() const noexcept;
void setLineNumbers(bool on);
bool getLineNumbers() const noexcept;
void setHighlight(bool on);
bool getHighlight() const noexcept;
void setWhitespace(bool on);
bool getWhitespace() const noexcept;
void setTabWidth(int32 cells);
int32 getTabWidth() const noexcept;
void setEditorFontSize(int32 pixels);
```

**Arguments**

`on`으로 기능을 켜거나 끕니다. `cells`는 탭 간격을 칸 수로, `pixels`는 글꼴 크기를 픽셀로 지정합니다.

**Library**

`libexux` → `libex2`

**Description**

기본값은 줄 번호 표시, 탭 간격 4칸, 글꼴 크기 13px입니다. 탭 간격은 1~32칸, 글꼴 크기는 9~32px로 제한합니다. 긴 줄 자동 줄바꿈, 읽기 전용, 소스 강조 표시와 공백·탭 표시는 기본적으로 꺼져 있습니다.

EXGL에서 평행 이동만 적용할 때는 화면에 보일 수 있는 범위에서 공백·탭 표시, 선택 영역, 짝을 이루는 괄호의 강조와 조합 밑줄의 위치를 계산합니다. 스크롤해도 원문의 선택 범위는 유지됩니다.

자동 줄바꿈은 원문에 줄바꿈 문자를 넣지 않습니다. 읽기 전용으로 전환하면 입력 중인 조합을 취소합니다. 읽기 전용에서도 문서를 선택해 복사하거나 검색하고 저장할 수 있습니다.

**Returns**

조회 함수는 현재 설정을 반환합니다. 설정 함수는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`setSelection`](#setselection) · [ExTextLayout::Block](ExTextLayout.md#block) · [예제](#examples)

## loadFile

**Synopsis**

```cpp
#include <exux2.h>

bool loadFile(const std::string& path, std::string& err, const std::string& encoding = "");
bool saveFile(const std::string& path, std::string& err, bool overwrite = false,
              const std::string& encoding = "");
const std::string& path() const noexcept;
bool isDirty() const noexcept;
```

**Arguments**

`path`는 파일 경로이고 `err`는 오류 메시지를 받을 문자열입니다. `encoding`으로 인코딩을 지정하고 `overwrite`로 덮어쓰기를 허용합니다.

**Library**

`libexux` → `libex2`

**Description**

파일을 읽고 쓸 때 [ExTextDocument](ExTextDocument.md#loadfile)의 인코딩과 외부 변경 검사 규칙을 따릅니다. 현재 문서를 바꾸기 전에 `isDirty()`를 확인하고 저장 여부를 결정해주세요. 편집기는 저장을 묻는 대화상자를 띄우지 않습니다.

**Returns**

읽기와 쓰기에 성공하면 `true`를 반환합니다. 실패하면 `false`를 반환하고 `err`에 원인을 기록합니다. `path()`는 경로의 상수 참조를, `isDirty()`는 저장하지 않은 변경이 있는지 반환합니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`setDocument`](#setdocument) · [ExTextDocument::loadFile](ExTextDocument.md#loadfile) · [예제](#examples)

## setSelection

**Synopsis**

```cpp
#include <exux2.h>

Cursor selection() const noexcept;
void setSelection(size_t anchor, size_t caret);
void goTo(int32 line, int32 column = 1);
int32 line() const noexcept;
int32 column() const;
void scroll(int32 rows);
void scrollToCaret();
```

**Arguments**

`anchor`는 선택의 고정점이고 `caret`은 움직이는 끝점입니다. `line`과 `column`은 문서의 줄과 열입니다. `rows`는 이동할 화면 행 수입니다.

**Library**

`libexux` → `libex2`

**Description**

선택의 두 끝점은 원문의 UTF-8 바이트 위치이며 0부터 셉니다. 글자 안의 위치는 그 글자 다음 경계로 옮깁니다. 끝점이 같으면 선택을 해제합니다. `goTo()`는 줄과 열을 1부터 세며 탭과 결합 문자를 각각 한 글자로 처리합니다. 자동 줄바꿈으로 나뉜 행은 줄 번호에 포함하지 않습니다. `scroll()`에 양수를 주면 아래로 이동하고 `scrollToCaret()`은 커서가 보이도록 스크롤합니다.

**Returns**

`selection()`은 방향을 유지한 두 끝점을 반환합니다. `line()`과 `column()`은 커서의 줄과 열을 반환합니다. 나머지 함수는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`find`](#find) · [`key`](#key) · [예제](#examples)

## find

**Synopsis**

```cpp
#include <exux2.h>

bool find(std::string_view query, const Document::Search& options, std::string& err);
bool replaceMatch(std::string_view query, std::string_view replacement,
                  const Document::Search& options, std::string& err);
size_t replaceAll(std::string_view query, std::string_view replacement,
                  const Document::Search& options, std::string& err);
```

**Arguments**

`query`는 검색어이고 `replacement`는 바꿀 문자열입니다. `options`로 검색 조건을 지정합니다. `err`는 오류 메시지를 받습니다.

**Library**

`libexux` → `libex2`

**Description**

`find()`는 현재 선택의 끝에서 정방향으로, `backward`가 켜져 있으면 선택의 시작에서 역방향으로 검색하고 일치하는 부분을 선택합니다. 길이가 0인 일치 항목을 다시 검색할 때는 한 글자 이동합니다. `replaceMatch()`는 현재 선택이 검색 조건과 일치하면 바꿉니다. `replaceAll()`은 문서 전체에서 바꿉니다.

**Returns**

`find()`와 `replaceMatch()`는 성공 여부를, `replaceAll()`은 바꾼 횟수를 반환합니다. 결과가 `false` 또는 0이고 `err`가 비어 있으면 일치 항목이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[ExTextDocument::find](ExTextDocument.md#find) · [`setSelection`](#setselection) · [예제](#examples)

## key

**Synopsis**

```cpp
#include <exux2.h>

bool key(const ExKey& key);
bool textInput(const ExTextInput& input) override;
ExRect textCursorRect() const override;
bool canUndo() const noexcept;
bool canRedo() const noexcept;
void undo();
void redo();
std::function<void(const std::string&)> onError;
std::function<void()> onEdit;
```

**Arguments**

`key`는 키 이벤트이고 `input`은 확정, 조합 또는 취소를 나타내는 [ExTextInput](ExTextInput.md)입니다.

**Library**

`libexux` → `libex2`

**Description**

`Ctrl+A`로 전체를 선택합니다. `Ctrl+C`, `Ctrl+X`, `Ctrl+V`로 복사, 잘라내기, 붙여넣기를 합니다. `Ctrl+Z`로 실행을 취소하고 `Ctrl+Y` 또는 `Ctrl+Shift+Z`로 다시 실행합니다. 조합 중인 문자열은 확정할 때 본문에 반영합니다. 편집하면 `onEdit`을 호출한 뒤 위젯이 남아 있으면 값 0으로 `onChange`를 전달합니다. 편집할 문자열이나 범위가 잘못됐거나 문서 크기 제한을 넘으면 `onError`가 오류 메시지를 받습니다.

입력기가 같은 조합 문자열 안에서 커서만 옮기면 편집기는 문단 배치를 재사용하고 커서와 스크롤 위치를 갱신합니다. 조합 문자열이 바뀌면 문단을 다시 배치합니다.

선택 영역이 없을 때 1초 이내의 간격으로 이어서 입력한 공백 이외의 인쇄 가능한 ASCII 키를 실행 취소 한 건으로 묶습니다. 붙여넣기와 입력기의 확정 입력은 각각 한 건입니다. `Ctrl`과 좌우 방향키를 함께 누르면 단어 단위로 이동합니다.

**Returns**

`key()`와 `textInput()`은 입력을 처리했는지 반환합니다. `textCursorRect()`는 입력기용 커서 영역을 반환합니다. `canUndo()`와 `canRedo()`는 현재 작업이 가능한지 반환합니다. `undo()`와 `redo()`는 반환값이 없습니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[ExClipboard](ExClipboard.md) · [ExTextInputTarget](ExTextInput.md#extextinputtarget) · [예제](#examples)

## Examples

둘째 줄의 `Ready`를 `Online`으로 바꿉니다. 편집기에 포커스를 주고 `Ctrl+Z`를 누르면 다시 `Ready`가 표시됩니다.

```cpp
#include <exux2.h>

ExTextEditor* createNotes(ExWidget* parent) {
    auto* editor = ExTextEditor::create(parent);
    editor->setGeometry(20, 20, 320, 160);
    editor->setWrap(true);
    editor->setText("Camera 01\nReady");
    std::string error;
    ExTextDocument::Search options;
    if (editor->find("Ready", options, error))
        editor->replaceMatch("Ready", "Online", options, error);
    return editor;
}
```
