# ExPath 네임스페이스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExPath.md)

경로를 분리하거나 결합합니다. 실행 파일의 경로와 현재 작업 디렉터리도 조회할 수 있습니다.

[libex2/excu/extools.h](../../../../libex2/excu/extools.h) · [libex2/excu/extools.cpp](../../../../libex2/excu/extools.cpp)

[`isSeparator`](#isseparator) · [`normalizeSeparators`](#isseparator) · [`lastSeparator`](#isseparator) · [`isAbsolute`](#isseparator) · [`joinSeparator`](#isseparator) · [`dirName`](#dirname) · [`baseName`](#dirname) · [`fileStem`](#dirname) · [`extension`](#dirname) · [`join`](#join) · [`executablePath`](#executablepath) · [`currentDirectory`](#executablepath)

## isSeparator

**Synopsis**

```cpp
#include <extk2.h>

namespace ExPath {
constexpr bool isSeparator(char ch) noexcept;
template <typename Char>
void normalizeSeparators(std::basic_string<Char>& path) noexcept;
size_t lastSeparator(std::string_view path) noexcept;
bool isAbsolute(std::string_view path) noexcept;
const char* joinSeparator(std::string_view dir) noexcept;
}
```

**Arguments**

`ch`는 검사할 문자입니다. `path`는 경로이고 `dir`은 결합할 디렉터리입니다.

**Library**

`libec2` / `libex2`

**Description**

`ExPath::separator`는 Windows에서 역슬래시, Linux에서 슬래시입니다. Windows는 두 구분자를 모두 인식하며 `normalizeSeparators()`가 문자열 안의 슬래시를 역슬래시로 바꿉니다. Linux는 파일명에 포함된 역슬래시를 보존합니다.

**Returns**

`isSeparator()`는 `ch`가 경로 구분자이면 `true`를 반환합니다. `lastSeparator()`는 `path`에서 마지막 구분자의 위치를 반환합니다. 구분자가 없으면 `std::string_view::npos`를 반환합니다. `isAbsolute()`는 절대 경로이면 `true`를 반환합니다. Windows에서는 `C:/file`과 UNC 경로를 절대 경로로 봅니다. `C:file`과 현재 드라이브를 기준으로 하는 `/file`은 제외합니다. `joinSeparator()`는 필요한 구분자 또는 빈 문자열을 반환합니다. `normalizeSeparators()`는 반환값이 없습니다.

**Classification**

파일 시스템에 접근하거나 메모리를 동적으로 할당하지 않습니다.

**See also**

[join](#join) · [ExIconv](ExIconv.md) · [Examples](#examples)

## dirName

**Synopsis**

```cpp
#include <extk2.h>

namespace ExPath {
std::string_view dirName(std::string_view path) noexcept;
std::string_view baseName(std::string_view path) noexcept;
std::string_view fileStem(std::string_view path) noexcept;
std::string_view extension(std::string_view path) noexcept;
}
```

**Arguments**

`path`는 분리할 경로입니다.

**Library**

`libec2` / `libex2`

**Description**

반환된 뷰를 사용하는 동안 원본 문자열을 그대로 유지해주세요. 뷰의 끝에 널 문자가 없을 수 있습니다.

**Returns**

`dirName()`은 루트를 보존하고 디렉터리가 없으면 `.`을 반환합니다. `baseName()`은 마지막 구성 요소를 반환합니다. 구분자로 끝나면 빈 뷰입니다. `fileStem()`은 마지막 확장자를 뺀 이름, `extension()`은 점을 제외한 확장자를 반환합니다. `.config`처럼 첫 글자에만 점이 있으면 확장자가 없습니다.

**Classification**

파일 시스템에 접근하거나 메모리를 동적으로 할당하지 않습니다.

**See also**

[isSeparator](#isseparator) · [ExIconv](ExIconv.md) · [Examples](#examples)

## join

**Synopsis**

```cpp
#include <extk2.h>

namespace ExPath {
bool join(char* dst, size_t capacity, std::string_view dir, std::string_view file) noexcept;
std::string join(std::string_view dir, std::string_view file);
}
```

**Arguments**

`dir`과 `file`은 결합할 경로입니다. `dst`는 입력과 겹치지 않는 출력 버퍼이고 `capacity`는 끝의 널 문자를 포함한 바이트 수입니다.

**Library**

`libec2` / `libex2`

**Description**

구분자가 필요할 때만 추가합니다. `file`이 구분자로 시작하거나 Windows 드라이브를 지정하면 `dir`을 붙이지 않습니다. Windows에서는 결과에 역슬래시를 씁니다. `.`과 `..`은 해석하지 않습니다.

**Returns**

버퍼를 받는 함수는 성공하면 `true`를 반환합니다. `dst`가 `nullptr`이거나 공간이 부족하거나 입력에 널 문자가 있으면 `false`를 반환합니다. 이때 쓸 수 있는 버퍼는 빈 문자열로 초기화합니다. 문자열을 반환하는 함수는 결합한 경로를 반환합니다. 입력에 널 문자가 있으면 빈 문자열을 반환합니다.

**Classification**

고정 버퍼 버전은 동적 할당이 없습니다. 문자열 버전은 메모리를 할당할 수 있습니다.

**See also**

[dirName](#dirname) · [ExIconv](ExIconv.md) · [Examples](#examples)

## executablePath

**Synopsis**

```cpp
#include <extk2.h>

namespace ExPath {
bool executablePath(std::string& result);
bool currentDirectory(std::string& result);
}
```

**Arguments**

`result`는 경로를 받을 문자열입니다.

**Library**

`libec2` / `libex2`

**Description**

`executablePath()`는 Linux에서 `/proc/self/exe`를 읽고 Windows에서 `GetModuleFileNameW()`를 호출합니다. Linux의 [ExInitProcess()](ExThread.md#exinitprocess)에 지정한 실행 인자 경로와 다를 수 있습니다. `currentDirectory()`는 현재 작업 디렉터리를 조회합니다.

**Returns**

경로를 `result`에 저장하면 `true`를 반환합니다. Windows에서는 경로를 UTF-8로 변환합니다. 조회나 변환에 실패하면 `false`를 반환하고 `result`를 그대로 둡니다.

**Classification**

운영체제를 호출하며 메모리를 할당할 수 있습니다. 실행 중 동적 할당을 제한하는 앱에서는 초기화할 때 호출합니다.

**See also**

[join](#join) · [ExIconv](ExIconv.md) · [Examples](#examples)

## Examples

```cpp
#include <extk2.h>
#include <cstdio>

int main()
{
    std::string executable;
    if (!ExPath::executablePath(executable)) return 1;
    char path[1024];
    if (!ExPath::join(path, sizeof(path), ExPath::dirName(executable), "res/logo.png"))
        return 1;
    std::puts(path);
    return ExPath::extension(path) == "png" ? 0 : 1;
}
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#expath-네임스페이스) · [API 색인](README.md)
