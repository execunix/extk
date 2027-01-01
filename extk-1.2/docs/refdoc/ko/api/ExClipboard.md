# ExClipboard 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExClipboard.md)

UTF-8 텍스트를 복사하고 붙여 넣습니다. [ExTextEditor](ExTextEditor.md)는 비동기 응답이 도착했을 때 문서와 선택 상태를 다시 확인합니다.

[libex2/exux/exclipboard.h](../../../../libex2/exux/exclipboard.h) · [libex2/exux/exclipboard.cpp](../../../../libex2/exux/exclipboard.cpp)

[`writeText`](#writetext) · [`readText`](#readtext)

## writeText

**Synopsis**

```cpp
#include <exux2.h>

static bool writeText(ExWindow& owner, const std::string& text);
```

**Arguments**

`owner`는 클립보드를 사용할 윈도우이고 `text`는 복사할 UTF-8 문자열입니다.

**Library**

`libexux` → `libex2`

**Description**

Windows에서는 `CF_UNICODETEXT`를 사용합니다. X11에서는 윈도우가 `CLIPBOARD` 선택 영역을 소유하고 [ExHost](ExHost.md)의 이벤트 루프가 다른 앱의 `TARGETS`, `UTF8_STRING` 요청에 응답합니다. 한 번에 보내기 어려운 데이터는 `INCR`로 나누어 보냅니다. 소유 윈도우가 닫힌 뒤 클립보드 내용이 유지된다고 가정하지 않습니다.

네이티브 윈도우가 없는 헤드리스 실행과 fb0 구성에서는 같은 프로세스 안에서만 내용을 공유합니다. UTF-8 기준 상한은 16 MiB이며 문자열 중간의 NUL은 허용하지 않습니다.

**Returns**

복사에 성공하면 `true`를 반환합니다. 잘라내기를 구현할 때는 복사에 성공한 뒤에만 선택한 내용을 지웁니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`readText`](#readtext) · [사용 예제](#examples)

## readText

**Synopsis**

```cpp
#include <exux2.h>

static bool readText(ExWindow& owner, std::function<void(const std::string&)> receive);
```

**Arguments**

`owner`는 요청한 윈도우이고 `receive`는 유효한 UTF-8 문자열을 받는 콜백입니다.

**Library**

`libexux` → `libex2`

**Description**

응답은 함수가 반환되기 전에 도착할 수 있습니다. X11에서 다른 앱이 선택 영역을 소유하면 이벤트 루프에서 응답을 받습니다. 동시에 하나의 읽기 요청을 처리하며 전송이 10초 동안 진행되지 않으면 취소합니다. 윈도우가 닫히거나 변환에 실패하면 콜백을 호출하지 않습니다.

콜백에 전달된 문자열의 참조는 콜백을 실행하는 동안만 유효합니다. 붙여 넣기 전에 대상 위젯의 수명과 포커스, 문서의 변경 번호와 선택 범위를 확인합니다.

**Returns**

요청을 처리했거나 시작했으면 `true`를 반환합니다. 비동기 요청이 성공했는지는 콜백으로 확인합니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`writeText`](#writetext) · [사용 예제](#examples)

## Examples

받은 내용을 콜백 안에서 출력합니다.

```cpp
#include <exux2.h>

#include <iostream>

bool readClipboard(ExWindow& window) {
    return ExClipboard::readText(window, [](const std::string& text) {
        std::cout << text << '\n';
    });
}
```

[libex2/exux/tests/x11/clipboard.cpp](../../../../libex2/exux/tests/x11/clipboard.cpp) · [페이지 처음](#exclipboard-클래스) · [API 색인](README.md)
