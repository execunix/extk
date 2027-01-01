# ExPath 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExPath.md)

`ExPath`는 경로를 분리하거나 결합하고 현재 작업 디렉터리와 절대 경로를 조회합니다. 정적 멤버만 제공하며 객체를 생성하거나 상속할 수 없습니다. 콘솔 앱에서는 `<excu2.h>`, GUI 앱에서는 `<extk2.h>`를 포함합니다. 실행 파일의 이름과 경로를 조회하는 방법은 [ExModule](ExModule.md)에서 확인하면 됩니다.

[libex2/excu/explat.h](../../../../libex2/excu/explat.h) · [libex2/excu/explat.cpp](../../../../libex2/excu/explat.cpp) · [libex2/excu/explat_posix.cpp](../../../../libex2/excu/explat_posix.cpp) · [libex2/excu/explat_w32.cpp](../../../../libex2/excu/explat_w32.cpp)

[`separator`](#separator) · [`currentDirectory`](#currentdirectory) · [`isSeparator`](#isseparator) · [`normalizeSeparators`](#isseparator) · [`lastSeparator`](#isseparator) · [`isAbsolute`](#isseparator) · [`dirName`](#dirname) · [`baseName`](#dirname) · [`fileStem`](#dirname) · [`extension`](#dirname) · [`join`](#join) · [`absolute`](#absolute) · [`toWin32`](#towin32)

## separator

**Synopsis**

```cpp
#include <explat.h>

#ifdef WIN32
static constexpr char separator = '\\';
#else
static constexpr char separator = '/';
#endif
```

**Arguments**

인자가 없습니다.

**Library**

`libec2` / `libex2`

**Description**

`ExPath::join()`이 두 경로 사이에 구분자를 넣을 때 사용하는 문자입니다.

**Value**

Windows에서는 역슬래시(`'\\'`), Linux에서는 슬래시(`'/'`)입니다.

**Classification**

컴파일 시점에 결정되는 정적 상수입니다.

**See also**

[`isSeparator`](#isseparator) · [`join`](#join) · [예제](#examples)

## currentDirectory

**Synopsis**

```cpp
#include <explat.h>

static bool currentDirectory(std::string& result);
```

**Arguments**

`result`는 경로를 받을 문자열입니다.

**Library**

`libec2` / `libex2`

**Description**

프로세스의 현재 작업 디렉터리를 조회합니다. Linux에서는 `getcwd()`를, Windows에서는 `GetCurrentDirectoryW()`를 호출합니다. 실행 파일이 있는 디렉터리는 [`ExModule::getPath()`](ExModule.md#getpath)로 조회합니다.

**Returns**

경로를 `result`에 저장하면 `true`를 반환합니다. Linux에서는 원본 바이트를 유지하고 Windows에서는 경로를 UTF-8로 변환합니다. 조회나 변환에 실패하면 `false`를 반환하고 `result`를 그대로 둡니다.

**Classification**

운영체제를 호출하며 메모리를 할당할 수 있습니다. 실행 중 동적 할당을 제한하는 앱에서는 초기화할 때 호출합니다.

**See also**

[`absolute`](#absolute) · [`join`](#join) · [`ExModule::getPath`](ExModule.md#getpath) · [예제](#examples)

## isSeparator

**Synopsis**

```cpp
#include <explat.h>

static constexpr bool isSeparator(char ch) noexcept;
template <typename Char>
static void normalizeSeparators(std::basic_string<Char>& path) noexcept;
static size_t lastSeparator(std::string_view path) noexcept;
static bool isAbsolute(std::string_view path) noexcept;
```

**Arguments**

`ch`는 검사할 문자입니다. `path`는 검사하거나 구분자를 바꿀 경로입니다.

**Library**

`libec2` / `libex2`

**Description**

Windows는 두 구분자를 모두 인식하며 `normalizeSeparators()`가 문자열 안의 슬래시를 역슬래시로 바꿉니다. Linux는 파일명에 포함된 역슬래시를 보존합니다.

**Returns**

`isSeparator()`는 `ch`가 경로 구분자이면 `true`를 반환합니다. `lastSeparator()`는 `path`에서 마지막 구분자의 위치를 반환합니다. 구분자가 없으면 `std::string_view::npos`를 반환합니다. `isAbsolute()`는 절대 경로이면 `true`를 반환합니다. Windows에서는 `C:/file`과 UNC 경로를 절대 경로로 봅니다. `C:file`과 현재 드라이브를 기준으로 하는 `/file`은 제외합니다. `normalizeSeparators()`는 반환값이 없습니다.

**Classification**

파일 시스템에 접근하거나 메모리를 동적으로 할당하지 않습니다.

**See also**

[`join`](#join) · [ExIconv](ExIconv.md) · [예제](#examples)

## dirName

**Synopsis**

```cpp
#include <explat.h>

static std::string_view dirName(std::string_view path) noexcept;
static std::string_view baseName(std::string_view path) noexcept;
static std::string_view fileStem(std::string_view path) noexcept;
static std::string_view extension(std::string_view path) noexcept;
```

**Arguments**

`path`는 분리할 경로입니다.

**Library**

`libec2` / `libex2`

**Description**

반환된 뷰를 사용하는 동안 원본 문자열을 그대로 유지해주세요. 뷰의 끝에 널 문자가 없을 수 있습니다.

**Returns**

`dirName()`은 루트를 보존하고 파일명만 있으면 `.`을 반환합니다. Windows에서 `C:file`의 디렉터리는 `C:`입니다. `baseName()`은 마지막 구성 요소를 반환합니다. 구분자로 끝나면 빈 뷰입니다. `fileStem()`은 마지막 확장자를 뺀 이름, `extension()`은 점을 제외한 확장자를 반환합니다. `.config`처럼 첫 글자에만 점이 있으면 확장자가 없습니다.

**Classification**

파일 시스템에 접근하거나 메모리를 동적으로 할당하지 않습니다.

**See also**

[`isSeparator`](#isseparator) · [ExIconv](ExIconv.md) · [예제](#examples)

## join

**Synopsis**

```cpp
#include <explat.h>

static bool join(char* dst, size_t capacity, std::string_view dir, std::string_view file) noexcept;
static std::string join(std::string_view dir, std::string_view file);
```

**Arguments**

`dir`과 `file`은 결합할 경로입니다. `dst`는 입력과 겹치지 않는 출력 버퍼이고 `capacity`는 끝의 널 문자를 포함한 바이트 수입니다.

**Library**

`libec2` / `libex2`

**Description**

구분자가 필요할 때만 추가합니다. `file`이 구분자로 시작하면 `dir`을 붙이지 않습니다. Windows에서는 `C:file`처럼 드라이브를 지정해도 `dir`을 붙이지 않습니다. Windows에서는 결과에 역슬래시를 씁니다. `.`과 `..`은 해석하지 않습니다.

**Returns**

버퍼를 받는 함수는 성공하면 `true`를 반환합니다. `dst`가 `nullptr`이거나 공간이 부족하거나 입력에 널 문자가 있으면 `false`를 반환합니다. 이때 쓸 수 있는 버퍼는 빈 문자열로 초기화합니다. 문자열을 반환하는 함수는 결합한 경로를 반환합니다. 입력에 널 문자가 있으면 빈 문자열을 반환합니다.

**Classification**

고정 버퍼 버전은 동적 할당이 없습니다. 문자열 버전은 메모리를 할당할 수 있습니다.

**See also**

[`dirName`](#dirname) · [ExIconv](ExIconv.md) · [예제](#examples)

## absolute

파일이나 디렉터리의 절대 경로를 구합니다.

**Synopsis**

```cpp
#include <explat.h>

static std::string absolute(const std::string& path);
```

**Arguments**

- `path` — 조회할 경로입니다. 빈 문자열이면 현재 작업 디렉터리를 사용합니다. 경로에 널 문자가 포함돼 있으면 입력값을 그대로 반환합니다.

**Library**

`libec2` / `libex2`

**Description**

Linux는 `realpath()`로 심볼릭 링크를 해석합니다. Windows는 대상이 있는지 확인한 뒤 `GetFullPathNameW()`를 호출합니다.

**Returns**

`absolute()`는 변환한 경로를 반환하며 실패하면 입력값을 그대로 반환합니다.

**Classification**

Linux와 Windows에서 사용합니다.

**See also**

[`currentDirectory`](#currentdirectory) · [`isAbsolute`](#isseparator) · [`ExModule::getPath`](ExModule.md#getpath) · [`ExModel::resolve`](ExModel.md#resolve) · [예제](#examples)

## toWin32

UTF-8 파일 경로를 Windows의 와이드 문자 API에 전달할 형태로 변환합니다.

**Synopsis**

```cpp
#include <explat.h>

#ifdef WIN32
static bool toWin32(std::string_view src, std::wstring& out);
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

[`absolute`](#absolute) · [`exUtf8ToWide`](ExIconv.md#exutf8towide) · [`exWideToUtf8`](ExIconv.md#exwidetoutf8) · [예제](#examples)

## Examples

현재 작업 디렉터리와 실행 파일이 있는 디렉터리에 각각 `res/logo.png`를 붙여 두 경로를 출력하고 확장자를 확인합니다. 파일이 없어도 경로를 결합할 수 있습니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exmodule.h>
#include <explat.h>
#include <cstdio>

int main()
{
    static_assert(ExPath::isSeparator(ExPath::separator));
    std::string cwd;
    const auto directory = ExModule::getPath();
    if (directory.empty() || !ExPath::currentDirectory(cwd))
        return 1;
    const auto local = ExPath::join(cwd, "res/logo.png");
    const auto file = ExPath::join(directory, "res/logo.png");
    std::puts(local.c_str());
    std::puts(file.c_str());
    return ExPath::extension(file) == "png" ? 0 : 1;
}
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#expath-클래스) · [API 색인](README.md)
