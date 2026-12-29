# 플랫폼 함수

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/Platform.md)

빌더와 `libextk` 앱이 사용하는 초기화, UTF-8 경로와 파일 처리 함수입니다. 경로만 분리하거나 결합할 때는 콘솔 앱에서도 사용할 수 있는 [ExPath](ExPath.md)를 참고하면 됩니다.

[libex2/exux/explat.h](../../../../libex2/exux/explat.h) · [libex2/exux/explat.cpp](../../../../libex2/exux/explat.cpp) · [libex2/exux/explat_posix.cpp](../../../../libex2/exux/explat_posix.cpp) · [libex2/exux/explat_w32.cpp](../../../../libex2/exux/explat_w32.cpp) · [libex2/exux/exproject.cpp](../../../../libex2/exux/exproject.cpp)

[`exAppInit`](#exappinit) · [`exConsoleUtf8`](#exappinit) · [`exJoinPath`](#exjoinpath) · [`exIsAbsolutePath`](#exjoinpath) · [`exLastSeparator`](#exjoinpath) · [`exDirName`](#exjoinpath) · [`exBaseName`](#exjoinpath) · [`exAbsolutePath`](#exabsolutepath) · [`exCurrentDir`](#exabsolutepath) · [`exExeDir`](#exabsolutepath) · [`exFileStamp`](#exfilestamp) · [`exFileExists`](#exfilestamp) · [`exWriteTextFile`](#exwritetextfile) · [`exFindProgram`](#exfindprogram) · [`exSetEnv`](#exfindprogram)

## exAppInit

실행 환경에 맞는 인자로 앱을 초기화합니다.

**Synopsis**

```cpp
#include <explat.h>

void exAppInit(ExWatch* watch, int argc, char* argv[]);
void exConsoleUtf8();
```

**Arguments**

- `watch` — 초기 스레드에서 사용할 워치입니다.
- `argc`, `argv` — 프로그램의 인자 수와 인자 배열입니다.

**Library**

`libextk` → `libex2`

**Description**

메인 스레드에서 한 번 호출합니다. Linux에서는 [ExApp::init](ExApp.md#init)에 `argc`와 `argv`를 전달합니다. Windows에서는 `GetCommandLineW()`의 결과를 UTF-8로 변환하고 모듈 핸들과 함께 전달합니다. [ExHost](ExHost.md)의 인자 있는 생성자로 이미 초기화했다면 중복해서 호출하지 않습니다.

`exConsoleUtf8()`은 Windows에서 콘솔 출력 코드 페이지를 UTF-8로 설정합니다. Linux에서는 별도의 작업을 하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

빌더의 플랫폼 지원 함수입니다.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExHost::open`](ExHost.md#open) · [예제](#examples)

## exJoinPath

경로를 분리하고 디렉터리와 파일명을 결합합니다.

**Synopsis**

```cpp
#include <explat.h>

bool exIsAbsolutePath(const std::string& path);
size_t exLastSeparator(const std::string& path);
std::string exDirName(const std::string& path);
std::string exBaseName(const std::string& path);
std::string exJoinPath(const std::string& dir, const std::string& file);
```

**Arguments**

- `path` — 분리하거나 검사할 경로입니다.
- `dir`, `file` — 기준 디렉터리와 결합할 파일 경로입니다.

**Library**

`libextk` → `libex2`

**Description**

[ExPath](ExPath.md)의 구분자 규칙을 사용하며 파일 시스템을 조회하지 않습니다. `exDirName()`과 `exBaseName()`은 결과 문자열을 복사하므로 호출 뒤에 입력 문자열을 계속 보관할 필요가 없습니다.

**Returns**

순서대로 절대 경로 여부, 마지막 구분자의 위치(없으면 `std::string::npos`), 디렉터리(없으면 `.`), 마지막 경로 요소와 결합한 경로를 반환합니다.

**Classification**

빌더의 플랫폼 지원 함수입니다.

**See also**

[`ExPath::dirName`](ExPath.md#dirname) · [`ExPath::join`](ExPath.md#join) · [`ExModel::resolve`](ExModel.md#resolve) · [예제](#examples)

## exAbsolutePath

기존 파일의 절대 경로와 실행 환경의 디렉터리를 조회합니다.

**Synopsis**

```cpp
#include <explat.h>

std::string exAbsolutePath(const std::string& path);
std::string exCurrentDir();
std::string exExeDir();
```

**Arguments**

- `path` — 조회할 경로입니다. 빈 문자열이면 현재 디렉터리를 사용합니다.

**Library**

`libextk` → `libex2`

**Description**

Linux는 `realpath()`로 심볼릭 링크를 해석합니다. Windows는 대상이 있는지 확인한 뒤 `GetFullPathNameW()`를 호출합니다. 작업 디렉터리를 바꿔도 실행 파일의 위치는 그대로입니다.

**Returns**

`exAbsolutePath()`는 변환한 경로를 반환하며 실패하면 입력값을 그대로 반환합니다. `exCurrentDir()`와 `exExeDir()`는 각각 현재 디렉터리와 실행 파일의 디렉터리를 반환하며 실패하면 `.`을 반환합니다.

**Classification**

빌더의 플랫폼 지원 함수입니다.

**See also**

[`ExPath::executablePath`](ExPath.md#executablepath) · [`ExModel::resolve`](ExModel.md#resolve) · [예제](#examples)

## exFileStamp

파일의 존재 여부, 크기와 수정 시각을 확인합니다.

**Synopsis**

```cpp
#include <explat.h>

bool exFileExists(const std::string& path);
int64 exFileStamp(const std::string& path, int64& size);
```

**Arguments**

- `path` — 파일 또는 디렉터리 경로입니다.
- `size` — 파일 크기를 바이트 단위로 받습니다.

**Library**

`libextk` → `libex2`

**Description**

`exFileExists()`는 디렉터리에도 `true`를 반환할 수 있습니다. `exFileStamp()`의 단위는 나노초입니다. Linux에서는 `st_mtim`의 초와 나노초를 합치고 Windows에서는 `_wstat64`가 반환한 초에 10억을 곱합니다. 같은 초 안에 크기가 같게 바뀐 파일은 Windows에서 이 두 값만으로 구분할 수 없습니다.

**Returns**

`exFileExists()`는 대상의 정보를 조회하면 `true`입니다. `exFileStamp()`는 수정 시각을 반환하며 실패하면 `size`에 `-1`을 쓰고 `0`을 반환합니다.

**Classification**

빌더의 플랫폼 지원 함수입니다.

**See also**

[`ExProject::save`](ExProject.md#save) · [예제](#examples)

## exWriteTextFile

임시 파일에 내용을 모두 쓴 뒤 대상 파일을 교체합니다.

**Synopsis**

```cpp
#include <explat.h>

bool exWriteTextFile(const std::string& file, const std::string& text, std::string& err);
```

**Arguments**

- `file` — 저장할 파일 경로입니다.
- `text`, `err` — 저장할 내용과 실패 시 메시지를 받을 문자열입니다.

**Library**

`libextk` → `libex2`

**Description**

기존 심볼릭 링크는 유지하고 링크가 가리키는 대상 파일을 교체합니다. 대상이 없는 심볼릭 링크는 거부합니다. 화면과 프로젝트 파일을 함께 저장할 때는 [ExProject::save](ExProject.md#save)를 사용합니다.

**Returns**

파일 교체가 끝나면 `true`입니다. 경로 확인, 임시 파일 쓰기 또는 교체에 실패하면 `false`입니다.

**Classification**

빌더의 플랫폼 지원 함수입니다.

**See also**

[`ExProject::save`](ExProject.md#save) · [`ExCodegen::write`](ExCodegen.md#write) · [예제](#examples)

## exFindProgram

실행 파일을 찾거나 현재 프로세스의 환경 변수를 설정합니다.

**Synopsis**

```cpp
#include <explat.h>

std::string exFindProgram(const std::string& name);
bool exSetEnv(const std::string& name, const std::string& value, bool overwrite);
```

**Arguments**

- `name` — 찾을 프로그램 이름 또는 환경 변수 이름입니다.
- `value`, `overwrite` — 설정할 문자열과 기존 값을 교체할지 여부입니다.

**Library**

`libextk` → `libex2`

**Description**

Linux에서는 `PATH`의 빈 항목을 건너뛰고 실행 권한을 검사합니다. Windows에서는 `SearchPathW()`를 사용하며 기본 확장자는 `.exe`입니다. `overwrite`가 `false`이고 변수가 이미 있으면 기존 값을 유지합니다.

**Returns**

`exFindProgram()`은 찾은 경로를, 찾지 못하면 빈 문자열을 반환합니다. `exSetEnv()`는 요청대로 설정하거나 기존 값을 유지하면 `true`입니다.

**Classification**

빌더의 플랫폼 지원 함수입니다.

**See also**

[`ExPath::join`](ExPath.md#join) · [예제](#examples)

## Examples

파일을 열지 않고 프로젝트 경로에서 화면 파일명을 구합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <explat.h>
#include <cstdio>

int main() {
    const auto file = exJoinPath(exDirName("ui/demo.xml"), "main.xml");
    std::puts(exBaseName(file).c_str());
    return 0;
}
```

Linux와 Windows 모두 경로의 마지막 요소인 `main.xml`을 출력합니다.
