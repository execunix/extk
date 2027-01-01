# ExModule 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExModule.md)

`ExModule`은 메인 스레드를 등록하고 해제합니다. 실행 파일명과 디렉터리, 전체 경로를 조회하는 정적 멤버 함수도 제공합니다. 콘솔 앱에서는 `<excu2.h>`, GUI 앱에서는 `<extk2.h>`를 포함합니다. 현재 작업 디렉터리 조회와 경로 처리 방법은 [ExPath](ExPath.md)에서 확인하면 됩니다.

`getName()`, `getPath()`, `getFullPath()`는 처음 조회에 성공하면 실행 파일의 전체 경로를 한 번만 저장합니다. 세 함수는 각각 파일명, 디렉터리, 전체 경로를 가리키는 `std::string_view`를 값으로 반환합니다. 모든 스레드가 같은 캐시를 공유합니다. `init()` 전에도 조회할 수 있고 `fini()` 뒤에도 반환한 뷰는 유효합니다. `argv[0]`, Linux의 로그용 경로, 현재 작업 디렉터리는 캐시에 영향을 주지 않습니다.

[libex2/excu/exmodule.h](../../../../libex2/excu/exmodule.h) · [libex2/excu/exmodule.cpp](../../../../libex2/excu/exmodule.cpp)

[`max_path`](#max_path) · [`init`](#init) · [`fini`](#fini) · [`getName`](#getname) · [`getPath`](#getpath) · [`getFullPath`](#getfullpath)

## max_path

**Synopsis**

```cpp
#include <exmodule.h>

static constexpr size_t max_path = 512;
```

**Arguments**

인자가 없습니다.

**Library**

`libec2` / `libex2`

**Description**

실행 파일의 전체 경로를 저장하는 캐시 버퍼의 크기입니다. Linux에서는 원본 바이트 수를, Windows에서는 UTF-8로 변환한 바이트 수를 셉니다. 파일명을 포함한 경로가 511바이트를 넘으면 조회에 실패합니다. 잘린 경로는 저장하지 않고 다음 호출에서 다시 조회합니다.

**Value**

종료 널 문자를 포함해 512바이트입니다.

**Classification**

Linux와 Windows에서 사용하는 컴파일 시점의 정적 상수입니다.

**See also**

[`getName`](#getname) · [`getPath`](#getpath) · [`getFullPath`](#getfullpath) · [예제](#examples)

## init

**Synopsis**

```cpp
#include <exmodule.h>

static bool init(ExWatch* self, std::string_view pathname = {});
```

**Arguments**

- `self` — Main Watch입니다. `nullptr`이면 기본 워치를 사용합니다.
- `pathname` — Linux에서 초기화와 종료 로그에 남길 경로입니다. 생략하거나 빈 뷰(`{}`)를 넘기면 실행 파일의 전체 경로를 사용합니다. Windows에서는 이 인자를 무시하고 항상 실행 파일의 전체 경로를 사용합니다.

**Library**

`libec2` / `libex2`

**Description**

작업 스레드를 만들기 전에 메인 스레드를 등록합니다. 워치의 상태를 `Borrowed`로 설정하고 [`ExThread::self()`](ExThread.md#self)가 그 워치를 반환하도록 합니다. Windows에서는 메인 스레드 핸들을 복제합니다.

Linux에서 `pathname`이 비어 있지 않으면 경로를 복사해 [`fini()`](#fini)까지 보관합니다. 원본은 호출이 끝날 때까지만 유효하면 됩니다. 파일명만 지정하면 로그에 `./`를 붙입니다. 이 로그용 경로에는 [`max_path`](#max_path) 제한을 적용하지 않습니다.

`exWatchMain`과 `exWatchLast`는 등록한 워치를 가리킵니다. `libec2`에서 `exWatchDisp`는 `nullptr`입니다. `libex2`에서 `exWatchDisp`는 처음에는 Main Watch를 가리키고 [`ExApp::runGui()`](ExApp.md#rungui)가 실행되는 동안에는 `exWatchLast`와 함께 GUI 스레드의 워치를 가리킵니다.

**Returns**

등록하면 `true`를 반환합니다. 이미 등록했거나 워치가 `Idle` 상태가 아니면 `false`를 반환합니다. Linux에서 `pathname`에 널 문자가 들어 있거나 파일명이 비어 있으면 `false`를 반환합니다. 필요한 경로 조회·변환 또는 핸들 복제에 실패해도 `false`를 반환합니다.

**Classification**

Linux와 Windows에서 메인 스레드가 호출합니다.

**See also**

[`fini`](#fini) · [`getName`](#getname) · [`getPath`](#getpath) · [`ExWatch::init`](ExWatch.md#init) · [`ExApp::init`](ExApp.md#init) · [예제](#examples)

## fini

**Synopsis**

```cpp
#include <exmodule.h>

static void fini();
```

**Arguments**

인자가 없습니다.

**Library**

`libec2` / `libex2`

**Description**

작업 스레드를 정리한 뒤 등록한 메인 스레드에서 호출합니다. 로그용 경로와 Windows에서 복제한 핸들을 해제하고 워치의 상태를 `Idle`로 되돌립니다. 현재 스레드의 등록을 해제하고 `exWatchMain`과 `exWatchLast`를 등록 전의 Main Watch로 되돌립니다. `exWatchDisp`는 `nullptr`로 설정합니다. 등록한 스레드가 없거나 다른 스레드에서 호출하면 아무 작업도 하지 않습니다.

이후 [`init()`](#init)으로 다시 등록할 수 있습니다. 실행 파일의 경로 캐시와 [`getName()`](#getname), [`getPath()`](#getpath), [`getFullPath()`](#getfullpath)가 반환한 뷰는 그대로 유효합니다.

**Returns**

반환값이 없습니다.

**Classification**

Linux와 Windows에서 등록한 메인 스레드가 호출합니다.

**See also**

[`init`](#init) · [`ExWatch::fini`](ExWatch.md#fini) · [`ExApp::fini`](ExApp.md#fini) · [예제](#examples)

## getName

**Synopsis**

```cpp
#include <exmodule.h>

static std::string_view getName();
```

**Arguments**

인자가 없습니다.

**Library**

`libec2` / `libex2`

**Description**

실행 파일의 전체 경로에서 확장자를 포함한 파일명을 구합니다. 예를 들어 `/opt/bin/demo.bin`의 파일명은 `demo.bin`입니다.

**Returns**

캐시의 파일명을 가리키는 뷰를 반환합니다. 조회나 변환에 실패하거나 전체 경로가 [`max_path`](#max_path) 버퍼에 들어가지 않으면 빈 뷰를 반환합니다. 다음 호출에서 다시 조회합니다.

**Classification**

여러 스레드에서 호출할 수 있습니다. 뷰를 반환할 때 경로를 복사하지 않습니다.

**See also**

[`getPath`](#getpath) · [`getFullPath`](#getfullpath) · [`ExPath::baseName`](ExPath.md#dirname) · [예제](#examples)

## getPath

**Synopsis**

```cpp
#include <exmodule.h>

static std::string_view getPath();
```

**Arguments**

인자가 없습니다.

**Library**

`libec2` / `libex2`

**Description**

실행 파일의 전체 경로에서 파일명을 제거하고 루트를 보존합니다. 예를 들어 `/opt/bin/demo.bin`이면 `/opt/bin`을, `/demo.bin`이면 `/`를 반환합니다. 현재 작업 디렉터리는 [`ExPath::currentDirectory()`](ExPath.md#currentdirectory)로 조회합니다.

디렉터리 뷰의 끝에는 널 문자가 없습니다. `.data()`를 `%s`에 넘기면 파일명까지 출력됩니다. 뷰를 그대로 출력하거나 널 문자로 끝나는 문자열이 필요하면 `std::string`으로 복사해주세요.

**Returns**

실행 파일이 있는 디렉터리의 절대 경로를 가리키는 뷰를 반환합니다. 조회나 변환에 실패하거나 전체 경로가 [`max_path`](#max_path) 버퍼에 들어가지 않으면 빈 뷰를 반환합니다. 다음 호출에서 다시 조회합니다.

**Classification**

여러 스레드에서 호출할 수 있습니다. 뷰를 반환할 때 경로를 복사하지 않습니다.

**See also**

[`getName`](#getname) · [`getFullPath`](#getfullpath) · [`ExPath::dirName`](ExPath.md#dirname) · [`ExPath::join`](ExPath.md#join) · [예제](#examples)

## getFullPath

**Synopsis**

```cpp
#include <exmodule.h>

static std::string_view getFullPath();
```

**Arguments**

인자가 없습니다.

**Library**

`libec2` / `libex2`

**Description**

캐시가 비어 있으면 Linux에서는 `/proc/self/exe`를 읽고 Windows에서는 `GetModuleFileNameW()`를 호출합니다. Linux에서는 원본 바이트를 유지합니다. Windows에서는 UTF-8로 변환하고 구분자를 역슬래시로 통일합니다. 조회에 성공하면 이후에는 같은 버퍼에서 전체 경로를 읽습니다.

**Returns**

파일명을 포함한 전체 경로를 가리키는 뷰를 반환합니다. 조회나 변환에 실패하거나 전체 경로가 [`max_path`](#max_path) 버퍼에 들어가지 않으면 빈 뷰를 반환합니다. 다음 호출에서 다시 조회합니다.

**Classification**

여러 스레드에서 호출할 수 있습니다. 뷰를 반환할 때 경로를 복사하지 않습니다.

**See also**

[`getName`](#getname) · [`getPath`](#getpath) · [`ExPath::absolute`](ExPath.md#absolute) · [예제](#examples)

## Examples

메인 스레드를 등록하기 전에 파일명을, 등록한 뒤에 디렉터리를 조회합니다. 등록을 해제한 뒤 전체 경로를 조회하고 세 뷰를 출력합니다. `std::cout`은 각 뷰의 길이만큼 출력합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exmodule.h>
#include <iostream>

int main()
{
    const auto filename = ExModule::getName();
    if (filename.empty() || !ExModule::init(nullptr))
        return 1;
    const auto directory = ExModule::getPath();
    ExModule::fini();

    const auto full = ExModule::getFullPath();
    if (directory.empty() || full.empty())
        return 1;
    std::cout << filename << '\n' << directory << '\n' << full << '\n';
    return 0;
}
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [페이지 처음](#exmodule-클래스) · [API 색인](README.md)
