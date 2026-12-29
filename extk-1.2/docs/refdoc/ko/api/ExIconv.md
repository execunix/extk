# ExIconv API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExIconv.md)

UTF-8 텍스트가 유효한지 검사하고 UTF-8과 `std::wstring` 또는 `std::u32string` 사이에서 양방향으로 변환합니다. 윈도우 제목을 바꿀 때는 [`ExWindow::setTitle()`](ExWindow.md#settitle)에 UTF-8 문자열을 그대로 전달해주세요.

문자열 뷰의 길이에는 중간에 있는 NUL도 포함됩니다. 변환 함수는 빈 문자열도 처리하며, 실패하면 `out`의 이전 값을 유지합니다. 입력을 자동으로 정규화하지 않습니다.

[libex2/excu/exiconv.h](../../../../libex2/excu/exiconv.h) · [libex2/excu/exiconv.cpp](../../../../libex2/excu/exiconv.cpp)

[`exValidUtf8`](#exvalidutf8) · [`exUtf8ToWide`](#exutf8towide) · [`exWideToUtf8`](#exwidetoutf8) · [`exUtf8ToU32`](#exutf8tou32) · [`exU32ToUtf8`](#exu32toutf8) · [`exWin32Path`](#exwin32path) · [`mbs2wcs`](#mbs2wcs) · [`wcs2mbs`](#wcs2mbs) · [`wcs2utf8`](#wcs2utf8)

## exValidUtf8

UTF-8 바이트열 전체가 유효한지 검사합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool exValidUtf8(std::string_view src) noexcept;
```

**Arguments**

- `src` — 검사할 UTF-8 바이트 범위입니다.

**Library**

`libec2` / `libex2`

**Description**

각 유니코드 스칼라 값을 표현하는 데 필요한 최소 바이트 수로 인코딩했는지 검사합니다. 잘린 문자, 잘못된 연속 바이트, 서로게이트와 U+10FFFF를 초과하는 값을 거부합니다. 파일 경로나 XML에 사용할 때는 NUL처럼 그 형식이 금지하는 문자도 별도로 확인해주세요.

**Returns**

빈 입력과 유효한 UTF-8은 `true`, 잘못된 바이트열은 `false`를 반환합니다.

**Classification**

문자열 검사. 메모리를 할당하지 않으며 예외를 던지지 않습니다.

**See also**

[`exUtf8ToWide`](#exutf8towide) · [`exUtf8ToU32`](#exutf8tou32) · [예제](#examples)

## exUtf8ToWide

UTF-8을 플랫폼의 `wchar_t` 문자열로 변환합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool exUtf8ToWide(std::string_view src, std::wstring& out);
```

**Arguments**

- `src` — 변환할 UTF-8 바이트 범위입니다.
- `out` — 성공하면 변환 결과로 교체할 문자열입니다.

**Library**

`libec2` / `libex2`

**Description**

Windows에서는 UTF-16을 사용합니다. U+10000 이상의 문자는 서로게이트 두 개로 표현합니다. Linux에서는 한 코드 포인트를 32비트 `wchar_t` 하나로 표현합니다. 두 환경 모두 현재 로캘과 무관하게 동작합니다.

**Returns**

성공하면 `true`를 반환합니다. 잘못된 입력이거나 Windows API가 길이 또는 변환 요청을 처리하지 못하면 `false`를 반환합니다.

**Classification**

문자열 변환. 서로 다른 출력 객체를 사용하면 여러 스레드에서 호출할 수 있습니다.

**See also**

[`exWideToUtf8`](#exwidetoutf8) · [`exWin32Path`](#exwin32path) · [`ExWindow::setTitle`](ExWindow.md#settitle) · [예제](#examples)

## exWideToUtf8

플랫폼의 `wchar_t` 문자열을 UTF-8로 변환합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool exWideToUtf8(std::wstring_view src, std::string& out);
```

**Arguments**

- `src` — Windows의 UTF-16 또는 Linux의 32비트 와이드 문자열입니다.
- `out` — 성공하면 변환 결과로 교체할 문자열입니다.

**Library**

`libec2` / `libex2`

**Description**

Windows에서는 서로게이트 쌍을 한 문자로 처리하며 짝이 맞지 않으면 실패합니다. Linux에서는 각 입력 값이 유효한 유니코드 스칼라인지 검사합니다.

**Returns**

성공하면 `true`를 반환합니다. 잘못된 입력이거나 Windows API가 길이 또는 변환 요청을 처리하지 못하면 `false`를 반환합니다.

**Classification**

문자열 변환. 서로 다른 출력 객체를 사용하면 여러 스레드에서 호출할 수 있습니다.

**See also**

[`exUtf8ToWide`](#exutf8towide) · [`exU32ToUtf8`](#exu32toutf8) · [예제](#examples)

## exUtf8ToU32

UTF-8을 유니코드 스칼라 값의 배열로 변환합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool exUtf8ToU32(std::string_view src, std::u32string& out);
```

**Arguments**

- `src` — 변환할 UTF-8 바이트 범위입니다.
- `out` — 성공하면 변환 결과로 교체할 문자열입니다.

**Library**

`libec2` / `libex2`

**Description**

완성형 `한`은 값 하나, 분해형 `한`은 값 세 개가 됩니다. 편집기에서 커서를 이동할 때는 별도로 글자 경계를 구해주세요.

**Returns**

성공하면 `true`, 잘못된 UTF-8이면 `false`를 반환합니다.

**Classification**

문자열 변환. 서로 다른 출력 객체를 사용하면 여러 스레드에서 호출할 수 있습니다.

**See also**

[`exU32ToUtf8`](#exu32toutf8) · [`exValidUtf8`](#exvalidutf8) · [예제](#examples)

## exU32ToUtf8

유니코드 스칼라 값을 UTF-8로 인코딩합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool exU32ToUtf8(std::u32string_view src, std::string& out);
```

**Arguments**

- `src` — 각 요소가 문자 하나의 스칼라 값인 UTF-32 문자열입니다.
- `out` — 성공하면 변환 결과로 교체할 문자열입니다.

**Library**

`libec2` / `libex2`

**Description**

U+D800부터 U+DFFF까지의 서로게이트 값과 U+10FFFF를 초과하는 값을 거부합니다.

**Returns**

성공하면 `true`, 잘못된 값이 있으면 `false`를 반환합니다.

**Classification**

문자열 변환. 서로 다른 출력 객체를 사용하면 여러 스레드에서 호출할 수 있습니다.

**See also**

[`exUtf8ToU32`](#exutf8tou32) · [`exWideToUtf8`](#exwidetoutf8) · [예제](#examples)

## exWin32Path

UTF-8 파일 경로를 Windows의 와이드 문자 API에 전달할 형태로 변환합니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
bool exWin32Path(std::string_view src, std::wstring& out);
#endif
```

**Arguments**

- `src` — NUL이 없는 비어 있지 않은 UTF-8 경로입니다.
- `out` — 네이티브 경로를 받을 문자열입니다.

**Library**

`libec2` / `libex2`

**Description**

구분자를 역슬래시로 바꿉니다. 절대 경로와 종료 문자를 합쳐 `MAX_PATH`를 초과하면 절대 경로에 확장 경로 접두어를 붙입니다. UNC 경로와 이미 접두어가 있는 경로도 처리합니다. 파일의 존재 여부는 검사하지 않습니다.

**Returns**

성공하면 `true`를 반환합니다. 입력 또는 경로 해석에 문제가 있으면 `false`를 반환하고 `out`을 유지합니다.

**Classification**

Windows 전용 경로 변환.

**See also**

[`exUtf8ToWide`](#exutf8towide) · [`exWideToUtf8`](#exwidetoutf8) · [예제](#examples)

## mbs2wcs

바이트열을 와이드 문자 버퍼에 기록합니다.

**Synopsis**

```cpp
#include <extk2.h>

int32 mbs2wcs(wchar* wcs, int wcslen, const char* src, int srclen, uint codepage);
```

**Arguments**

- `wcs` — 호출자가 준비한 출력 버퍼입니다.
- `wcslen` — 종료 NUL까지 포함한 `wchar` 요소 개수입니다.
- `src` — 변환할 입력 버퍼입니다.
- `srclen` — 입력 바이트 수입니다. `-1`이면 첫 NUL까지 읽습니다.
- `codepage` — UTF-8에는 `CP_UTF8`을 지정해주세요.

**Library**

`libec2` / `libex2`

**Description**

Linux에서 `CP_UTF8`과 `CP_ACP`는 UTF-8로 처리합니다.
입력과 출력 크기를 확인한 뒤 임시 문자열을 할당하지 않고 호출자의 버퍼에 기록합니다.
다른 코드 페이지를 명시하면 시스템 `iconv`의 변환 모듈을 사용합니다.
Windows의 `CP_ACP`는 시스템 기본 코드 페이지를 따릅니다.
유효한 버퍼에 한 칸 이상 있으면 종료 NUL을 기록합니다.

**Returns**

종료 NUL을 제외한 `wchar` 요소 수를 반환합니다. 빈 입력, 변환 오류, 공간 부족에는 `0`을 반환합니다.

**Classification**

기존 버퍼 기반 문자열 변환.

**See also**

[`wcs2mbs`](#wcs2mbs) · [`exUtf8ToWide`](#exutf8towide) · [예제](#examples)

## wcs2mbs

와이드 문자를 바이트 버퍼에 기록합니다.

**Synopsis**

```cpp
#include <extk2.h>

int32 wcs2mbs(char* mbs, int mbslen, const wchar* src, int srclen, uint codepage);
```

**Arguments**

- `mbs` — 호출자가 준비한 출력 버퍼입니다.
- `mbslen` — 종료 NUL까지 포함한 바이트 수입니다.
- `src` — 변환할 입력 버퍼입니다.
- `srclen` — 입력 `wchar` 요소 개수입니다. `-1`이면 첫 NUL까지 읽습니다.
- `codepage` — UTF-8에는 `CP_UTF8`을 지정해주세요.

**Library**

`libec2` / `libex2`

**Description**

Linux에서 `CP_UTF8`과 `CP_ACP`는 UTF-8로 처리합니다.
입력과 출력 크기를 확인한 뒤 임시 문자열을 할당하지 않고 호출자의 버퍼에 기록합니다.
다른 코드 페이지를 명시하면 시스템 `iconv`의 변환 모듈을 사용합니다.
Windows의 `CP_ACP`는 시스템 기본 코드 페이지를 따릅니다.
유효한 버퍼에 한 칸 이상 있으면 종료 NUL을 기록합니다.

**Returns**

종료 NUL을 제외한 바이트 수를 반환합니다. 빈 입력, 변환 오류, 공간 부족에는 `0`을 반환합니다.

**Classification**

기존 버퍼 기반 문자열 변환.

**See also**

[`mbs2wcs`](#mbs2wcs) · [`exWideToUtf8`](#exwidetoutf8) · [예제](#examples)

## wcs2utf8

NUL로 끝나는 16비트 또는 32비트 문자열을 UTF-8로 변환합니다.

**Synopsis**

```cpp
#include <extk2.h>

const char* wcs2utf8(const ucs2_t* wcs);
const char* wcs2utf8(const ucs4_t* wcs);
```

**Arguments**

- `wcs` — UTF-16 또는 UTF-32 입력 문자열입니다.

**Library**

`libec2` / `libex2`

**Description**

스레드와 오버로드별로 결과를 보관합니다. 같은 스레드에서 같은 오버로드를 다시 호출하거나 스레드를 종료하기 전에 필요하면 결과를 복사해주세요.

**Returns**

소유권을 넘기지 않는 문자열 포인터입니다. 입력이 비어 있거나 올바르지 않으면 빈 문자열을 반환합니다.

**Classification**

기존 문자열 변환. 스레드별 저장소를 사용합니다.

**See also**

[`exWideToUtf8`](#exwidetoutf8) · [`exU32ToUtf8`](#exu32toutf8) · [예제](#examples)

## Examples

![ED 95 9C를 ‘한’으로 변환합니다. 마지막 바이트가 없으면 변환에 실패하고 이전 결과를 유지합니다.](img/ExIconv.svg)

`roundTrip()`을 호출하면 한글과 보조 평면 문자를 UTF-8에서 와이드 문자열로 변환한 뒤 원래 바이트열과 비교합니다. 잘린 UTF-8을 거부할 때 이전 결과가 유지되는지도 확인합니다.

```cpp
#include <extk2.h>

bool roundTrip() {
    const std::string input = u8"한글 \U0001F600";
    std::wstring wide;
    std::string result;
    if (!exUtf8ToWide(input, wide) || !exWideToUtf8(wide, result)) return false;
    const auto saved = wide;
    return input == result && !exUtf8ToWide("\xED\x95", wide) && wide == saved;
}
```

정상 실행 결과는 Linux와 Windows 모두 `true`입니다.

[utf8.cpp](../../../../libex2/exux/tests/utf8.cpp) · [페이지 처음](#exiconv-api) · [API 색인](README.md)
