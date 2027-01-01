# 플랫폼 함수

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/Platform.md)

콘솔 앱과 GUI 앱에서 파일 정보, 환경 변수와 콘솔 출력을 다룹니다. 경로를 처리하는 방법은 [ExPath](ExPath.md)에서, 실행 파일의 이름과 경로를 조회하는 방법은 [ExModule](ExModule.md)에서 확인하면 됩니다. 경로, 프로그램 이름, 환경 변수 이름과 값에 널 문자가 포함돼 있으면 각 함수는 실패한 경우와 같은 값을 반환합니다.

[libex2/excu/explat.h](../../../../libex2/excu/explat.h) · [libex2/excu/explat.cpp](../../../../libex2/excu/explat.cpp) · [libex2/excu/explat_posix.cpp](../../../../libex2/excu/explat_posix.cpp) · [libex2/excu/explat_w32.cpp](../../../../libex2/excu/explat_w32.cpp)

[`exConsoleUtf8`](#exconsoleutf8) · [`exFileStamp`](#exfilestamp) · [`exFileExists`](#exfilestamp) · [`exFindProgram`](#exfindprogram) · [`exSetEnv`](#exfindprogram)

## exConsoleUtf8

**Synopsis**

```cpp
#include <explat.h>

void exConsoleUtf8();
```

**Arguments**

인자가 없습니다.

**Library**

`libec2` / `libex2`

**Description**

Windows에서 현재 콘솔의 출력 코드 페이지를 UTF-8로 설정합니다. Linux에서는 별도 작업을 하지 않습니다. [`ExHost(argc, argv)`](ExHost.md#open)는 앱을 초기화하기 전에 이 함수를 호출합니다.

**Returns**

반환값이 없습니다.

**Classification**

콘솔 출력 설정.

**See also**

[`ExHost::init`](ExHost.md#init) · [`ExHost::open`](ExHost.md#open) · [예제](#examples)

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

`libec2` / `libex2`

**Description**

`exFileExists()`는 디렉터리에도 `true`를 반환할 수 있습니다. `exFileStamp()`의 단위는 나노초입니다. Linux에서는 `st_mtim`의 초와 나노초를 합치고 Windows에서는 `_wstat64`가 반환한 초에 10억을 곱합니다. 같은 초 안에 크기가 같게 바뀐 파일은 Windows에서 이 두 값만으로 구분할 수 없습니다.

**Returns**

`exFileExists()`는 대상의 정보를 조회하면 `true`입니다. `exFileStamp()`는 수정 시각을 반환하며 실패하면 `size`에 `-1`을 쓰고 `0`을 반환합니다.

**Classification**

Linux와 Windows에서 사용합니다.

**See also**

[`exWriteTextFile`](ExProject.md#exwritetextfile) · [`ExProject::save`](ExProject.md#save) · [예제](#examples)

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

`libec2` / `libex2`

**Description**

Linux에서는 `PATH`의 빈 항목을 건너뛰고 실행 권한을 검사합니다. Windows에서는 `SearchPathW()`를 사용하며 기본 확장자는 `.exe`입니다. `overwrite`가 `false`이고 변수가 이미 있으면 기존 값을 유지합니다.

**Returns**

`exFindProgram()`은 찾은 경로를, 찾지 못하면 빈 문자열을 반환합니다. `exSetEnv()`는 요청대로 설정하거나 기존 값을 유지하면 `true`를, 실패하면 `false`를 반환합니다.

**Classification**

Linux와 Windows에서 사용합니다.

**See also**

[`ExPath::join`](ExPath.md#join) · [예제](#examples)

## Examples

[`ExModule::getFullPath()`](ExModule.md#getfullpath)가 반환하는 뷰를 `std::string`으로 복사해 `exFileStamp()`에 전달합니다. 실행 파일의 전체 경로와 크기(바이트)를 출력합니다.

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
    const std::string path(ExModule::getFullPath());
    if (path.empty())
        return 1;
    int64 size;
    exFileStamp(path, size);
    if (size < 0)
        return 1;
    std::printf("%s %lld\n", path.c_str(), static_cast<long long>(size));
    return 0;
}
```
