# ExTextDocument 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExTextDocument.md)

UTF-8 문서의 내용, 논리 줄, 저장 기준과 편집 이력을 관리합니다. [ExTextEditor](ExTextEditor.md)는 이 문서에 커서와 화면 배치를 연결합니다.

[libex2/exux/extextdocument.h](../../../../libex2/exux/extextdocument.h) · [libex2/exux/extextdocument.cpp](../../../../libex2/exux/extextdocument.cpp) · [libex2/exux/extextsearch.cpp](../../../../libex2/exux/extextsearch.cpp)

[`text`](#text) · [`loadFile`](#loadfile) · [`replace`](#replace) · [`find`](#find)

## text

**Synopsis**

```cpp
#include <exux2.h>

ExTextDocument();
struct Change {
    size_t firstLine = 0, removedLines = 0, addedLines = 0;
    size_t start = 0, removedBytes = 0, addedBytes = 0;
};
const std::string& text() const noexcept;
size_t lineCount() const noexcept;
size_t lineStart(size_t row) const noexcept;
size_t lineEnd(size_t row) const noexcept;
size_t lineAt(size_t byte) const noexcept;
const std::string& newline() const noexcept;
uint64 revision() const noexcept;
Change lastChange() const noexcept;
```

**Arguments**

`row`는 논리 줄 번호이고 `byte`는 원문에서의 UTF-8 바이트 위치입니다. 둘 다 0부터 시작합니다.

**Library**

`libexux` → `libex2`

**Description**

빈 문서도 한 줄입니다. LF, CRLF, CR을 각각 줄 끝 하나로 계산하고 마지막 개행 뒤에는 빈 줄을 둡니다. [ExTextLayout::Block](ExTextLayout.md)의 자동 줄바꿈은 논리 줄 수에 영향을 주지 않습니다.

문서를 편집하면 바뀐 범위에서 줄 경계를 찾고 뒤쪽 줄의 기준 위치를 묶음별로 조정합니다. `revision()`은 편집, 실행 취소, 다시 실행, 내용 초기화 시 증가합니다. 직전 번호에서 한 단계 증가했을 때 `lastChange()`의 `firstLine`부터 이전 줄 `removedLines`개를 새 줄 `addedLines`개로 교체하면 됩니다. 두 수에는 내용이 바뀐 줄도 포함됩니다. `start`는 편집을 시작한 바이트 위치이고 `removedBytes`와 `addedBytes`는 삭제하고 삽입한 바이트 수입니다. 여러 번의 변경을 건너뛰었다면 전체 배치를 다시 확인합니다.

**Returns**

`text()`와 `newline()`은 문서 내용과 기본 개행 문자열의 참조를 반환합니다. `lineCount()`는 줄 수, `lineStart()`와 `lineEnd()`는 개행을 제외한 반열린 범위의 시작과 끝, `lineAt()`은 위치를 포함하는 줄 번호를 반환합니다. 범위를 벗어나면 각각 문서 끝 위치나 마지막 줄 번호를 반환합니다. `revision()`과 `lastChange()`는 변경 번호와 마지막 변경 범위를 반환합니다.

**Classification**

한 문서는 한 번에 한 스레드에서 사용합니다. 파일 입출력과 검색은 호출한 스레드에서 끝납니다.

**See also**

[`loadFile`](#loadfile) · [`replace`](#replace) · [사용 예제](#examples)

## loadFile

**Synopsis**

```cpp
#include <exux2.h>

const std::string& path() const noexcept;
const std::string& encoding() const noexcept;
bool bom() const noexcept;
bool isDirty() const noexcept;
void setByteLimit(size_t bytes);
void reset(std::string text = {});
bool restoreDraft(std::string text);
void markSaved() noexcept;
bool loadFile(const std::string& path, std::string& err, const std::string& encoding = "");
bool saveFile(const std::string& path, std::string& err, bool overwrite = false,
              const std::string& encoding = "");
```

**Arguments**

`path`는 UTF-8 파일 경로입니다. 저장할 때 비워 두면 문서의 현재 경로를 씁니다. `encoding`은 문자 인코딩, `err`는 오류 설명, `overwrite`는 다른 경로의 기존 텍스트 파일을 덮어쓸지 지정합니다. `text`는 초기 내용이고 `bytes`는 최대 크기입니다.

**Library**

`libexux` → `libex2`

**Description**

인코딩을 생략하면 BOM으로 UTF-8, UTF-16LE, UTF-16BE를 구분하고 BOM이 없으면 UTF-8로 읽습니다. CP949는 명시적으로 지정합니다. 저장할 때 생략하면 인코딩과 BOM 유무를 유지합니다. `UTF-8 BOM`, `UTF-16LE`, `UTF-16BE`로 저장하면 BOM을 붙입니다. ICU에서 지원하는 인코딩 이름도 쓸 수 있습니다. 표현할 수 없는 문자가 있으면 저장하지 않습니다.

같은 파일을 저장하기 전에 디스크의 바이트와 마지막으로 읽거나 저장한 바이트를 비교합니다. 파일이 달라지거나 없어졌으면 `overwrite`를 지정해도 저장하지 않습니다. 새 경로에 저장할 때는 임시 파일에 먼저 쓴 뒤 대상 경로로 옮깁니다. 저장해도 실행 취소 이력은 유지됩니다.

`reset()`은 경로와 이력을 비우고 저장한 상태로 시작합니다. `restoreDraft()`는 빈 초안도 수정한 상태로 복구합니다. `markSaved()`는 현재 편집 상태를 저장 기준으로 기록하며 파일에 쓰지 않습니다. 저장 기준으로 실행 취소하거나 다시 실행하면 `isDirty()`가 `false`가 됩니다.

크기 제한은 입력 파일, 디코딩한 UTF-8 문서와 저장할 바이트에 적용합니다. 기본 상한은 `INT32_MAX`바이트입니다. 제한을 낮춰도 기존 내용을 잘라내지 않습니다. 잘못된 UTF-8과 탭·CR·LF를 제외한 C0 제어 문자, DEL, C1 제어 문자는 허용하지 않습니다.

**Returns**

조회 함수는 경로, 인코딩 이름, BOM 유무와 수정 여부를 반환합니다. `loadFile()`, `saveFile()`, `restoreDraft()`는 성공하면 `true`를 반환합니다. 실패하면 기존 문서를 유지합니다. 나머지 함수는 반환값이 없습니다. `reset()`에 잘못된 값을 전달하면 기존 문서를 유지합니다.

**Classification**

한 문서는 한 번에 한 스레드에서 사용합니다. 파일 입출력과 검색은 호출한 스레드에서 끝납니다.

**See also**

[`text`](#text) · [`replace`](#replace) · [사용 예제](#examples)

## replace

**Synopsis**

```cpp
#include <exux2.h>

struct Cursor {
    size_t anchor = 0, caret = 0;
};
bool replace(size_t start, size_t end, std::string_view value, Cursor before, Cursor& after);
void beginEdit();
void endEdit();
bool canUndo() const noexcept;
bool canRedo() const noexcept;
bool undo(Cursor& out);
bool redo(Cursor& out);
```

**Arguments**

`start`와 `end`는 바꿀 범위의 시작과 끝입니다. `value`는 삽입할 UTF-8 문자열입니다. `before`와 `after`는 편집 전후의 선택 기준점과 커서 위치이고 `out`은 복원할 위치입니다.

**Library**

`libexux` → `libex2`

**Description**

원문의 글자 경계로 지정한 범위 `[start, end)`를 바꿉니다. 삽입 후 이웃 문자와 합쳐지면 커서는 합쳐진 글자 뒤로 이동합니다. `beginEdit()`과 `endEdit()` 사이의 편집은 한 번에 취소합니다. 중첩할 수 있으며 가장 바깥 묶음을 닫으면 실행 취소와 다시 실행이 가능합니다. 저장 기준을 지정하면 편집 묶음도 나뉩니다.

새 편집은 남은 다시 실행 이력을 지웁니다. 실행 취소는 최대 512개 묶음을 보관하며 삽입·삭제한 내용이 8 MiB를 넘으면 가장 오래된 묶음부터 버립니다. 가장 최근 묶음은 크기에 관계없이 남깁니다.

**Returns**

`replace()`는 유효한 편집이면 `true`를 반환합니다. `canUndo()`와 `canRedo()`는 실행 가능 여부를, `undo()`와 `redo()`는 성공 여부를 반환합니다. 묶음 시작과 종료 함수는 반환값이 없습니다.

**Classification**

한 문서는 한 번에 한 스레드에서 사용합니다. 파일 입출력과 검색은 호출한 스레드에서 끝납니다.

**See also**

[`text`](#text) · [`find`](#find) · [사용 예제](#examples)

## find

**Synopsis**

```cpp
#include <exux2.h>

struct Range {
    size_t start = 0, end = 0;
};
struct Search {
    bool matchCase = false, wholeWord = false, regex = false, backward = false, wrap = true;
};
bool find(std::string_view query, size_t from, const Search& opts, Range& out, std::string& err) const;
bool replaceMatch(Range selected, std::string_view query, std::string_view replacement,
                  const Search& opts, Cursor before, Cursor& after, std::string& err);
size_t replaceAll(std::string_view query, std::string_view replacement, const Search& opts,
                  Cursor before, Cursor& after, std::string& err);
```

**Arguments**

`query`는 비어 있지 않은 검색어, `from`은 검색 시작 위치, `opts`는 검색 옵션입니다. `out`은 찾은 범위, `selected`는 확인할 범위, `replacement`는 바꿀 문자열입니다. `before`와 `after`는 편집 전후의 커서이며 `err`는 오류 설명입니다.

**Library**

`libexux` → `libex2`

**Description**

일반 검색은 검색어와 문서를 NFC로 정규화해 비교하고 원문의 바이트 범위를 반환합니다. 기본적으로 대소문자를 구분하지 않고 문서 끝을 향해 찾으며 끝에서는 처음으로 돌아갑니다. `matchCase`는 대소문자를 구분하고 `wholeWord`는 양쪽이 단어 경계인 결과만 찾습니다. `backward`는 역방향으로 찾고 `wrap`은 문서 경계에서 검색을 이어갈지 정합니다.

`regex`는 정규화하지 않은 원문에 ICU 정규식을 적용하며 `^`와 `$`는 각 줄에 적용됩니다. 정규식 대체 문자열에서는 `$0`이 전체 일치, `$1`이 첫 번째 그룹, `${name}`이 이름을 지정한 그룹, `$$`가 달러 기호입니다. 빈 범위를 찾은 뒤 다음 결과를 찾으려면 검색 방향으로 글자 하나만큼 이동합니다.

두 끝이 글자 경계인 결과만 사용합니다. `replaceMatch()`는 선택 범위 전체와 일치할 때만 바꿉니다. `replaceAll()`은 방향과 반복 옵션에 관계없이 문서 처음부터 끝까지 겹치지 않는 결과를 바꾸고 하나의 실행 취소 단위로 기록합니다.

**Returns**

`find()`와 `replaceMatch()`는 성공하면 `true`를 반환합니다. `replaceAll()`은 바꾼 결과 수를 반환합니다. 결과가 없으면 `err`가 비어 있고, 오류가 발생하면 이유가 들어 있습니다.

**Classification**

한 문서는 한 번에 한 스레드에서 사용합니다. 파일 입출력과 검색은 호출한 스레드에서 끝납니다.

**See also**

[`text`](#text) · [`replace`](#replace) · [사용 예제](#examples)

## Examples

두 줄의 숫자에 대괄호를 붙이고 한 번에 실행 취소합니다.

```cpp
#include <exux2.h>

bool editNumbers() {
    ExTextDocument doc;
    doc.reset("A1\nB2");
    ExTextDocument::Search options;
    options.regex = true;
    ExTextDocument::Cursor cursor;
    std::string error;
    const auto count = doc.replaceAll("([0-9]+)", "[$1]", options, {}, cursor, error);
    return count == 2 && doc.text() == "A[1]\nB[2]" && doc.undo(cursor) && !doc.isDirty();
}
```

[libex2/exux/tests/document.cpp](../../../../libex2/exux/tests/document.cpp) · [페이지 처음](#extextdocument-클래스) · [API 색인](README.md)
