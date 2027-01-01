# ExModule class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExModule.md)

`ExModule` registers and unregisters the main thread. Its static member functions also return the executable’s filename, directory, and full path. Include `<excu2.h>` in console apps and `<extk2.h>` in GUI apps. See [ExPath](ExPath.md) to query the current working directory or work with paths.

`getName()`, `getPath()`, and `getFullPath()` cache the executable’s full path on the first successful lookup. The three functions return `std::string_view` values for the filename, directory, and full path. All threads share the same cache. You can query the path before `init()`. The views remain valid after `fini()`. The cache is independent of `argv[0]`, the log path on Linux, and the working directory.

[libex2/excu/exmodule.h](../../../../libex2/excu/exmodule.h) · [libex2/excu/exmodule.cpp](../../../../libex2/excu/exmodule.cpp)

[`max_path`](#max_path) · [`init`](#init) · [`fini`](#fini) · [`getName`](#getname) · [`getPath`](#getpath) · [`getFullPath`](#getfullpath)

## max_path

**Synopsis**

```cpp
#include <exmodule.h>

static constexpr size_t max_path = 512;
```

**Arguments**

None.

**Library**

`libec2` / `libex2`

**Description**

Specifies the buffer size for the executable’s full path. The limit counts the original bytes on Linux and the UTF-8 bytes after conversion on Windows. If the path including the filename exceeds 511 bytes, the lookup fails. The cache stores no partial path. The next call retries the lookup.

**Value**

512 bytes including the terminating NUL.

**Classification**

Static compile-time constant on Linux and Windows.

**See also**

[`getName`](#getname) · [`getPath`](#getpath) · [`getFullPath`](#getfullpath) · [Examples](#examples)

## init

**Synopsis**

```cpp
#include <exmodule.h>

static bool init(ExWatch* self, std::string_view pathname = {});
```

**Arguments**

- `self` — Main Watch, or `nullptr` for the default watch.
- `pathname` — Path to record in the initialization and shutdown logs on Linux. Omit the argument or pass an empty view (`{}`) to use the executable’s full path. Windows ignores this argument and always uses the executable’s full path.

**Library**

`libec2` / `libex2`

**Description**

Registers the main thread before workers start. The watch enters the `Borrowed` state and [`ExThread::self()`](ExThread.md#self) returns that watch. Windows duplicates the main thread handle.

On Linux, `init()` copies a nonempty `pathname` and keeps the copy until [`fini()`](#fini). The original only needs to remain valid until the call returns. If you supply only a filename, the log adds the `./` prefix. The [`max_path`](#max_path) limit does not apply to this log path.

`exWatchMain` and `exWatchLast` point to the registered watch. In `libec2`, `exWatchDisp` is `nullptr`. In `libex2`, `exWatchDisp` initially points to the Main Watch. During [`ExApp::runGui()`](ExApp.md#rungui), both `exWatchDisp` and `exWatchLast` point to the GUI thread’s watch.

**Returns**

Returns `true` on success. Returns `false` for duplicate registration or a watch outside the `Idle` state. On Linux, an embedded NUL in `pathname` or an empty filename also causes registration to fail. The function also returns `false` if it cannot retrieve or convert a required path or duplicate the handle.

**Classification**

Linux and Windows. Call on the main thread.

**See also**

[`fini`](#fini) · [`getName`](#getname) · [`getPath`](#getpath) · [`ExWatch::init`](ExWatch.md#init) · [`ExApp::init`](ExApp.md#init) · [Examples](#examples)

## fini

**Synopsis**

```cpp
#include <exmodule.h>

static void fini();
```

**Arguments**

None.

**Library**

`libec2` / `libex2`

**Description**

Call on the registered main thread after stopping the workers. The function releases the log path and the duplicated Windows handle, returns the watch to the `Idle` state, unregisters the calling thread, and restores `exWatchMain` and `exWatchLast` to the previous Main Watch. It sets `exWatchDisp` to `nullptr`. It does nothing if no thread is registered or another thread calls it.

You can register again with [`init()`](#init). The executable path cache and the views returned by [`getName()`](#getname), [`getPath()`](#getpath), and [`getFullPath()`](#getfullpath) remain valid.

**Returns**

No return value.

**Classification**

Linux and Windows. Call on the registered main thread.

**See also**

[`init`](#init) · [`ExWatch::fini`](ExWatch.md#fini) · [`ExApp::fini`](ExApp.md#fini) · [Examples](#examples)

## getName

**Synopsis**

```cpp
#include <exmodule.h>

static std::string_view getName();
```

**Arguments**

None.

**Library**

`libec2` / `libex2`

**Description**

Extracts the filename including its extension from the executable’s full path. For example, `/opt/bin/demo.bin` yields `demo.bin`.

**Returns**

Returns a view of the cached filename. If lookup or conversion fails or the full path does not fit in the [`max_path`](#max_path) buffer, the function returns an empty view. The next call retries the lookup.

**Classification**

Multiple threads can call this function. Returning a view does not copy the path.

**See also**

[`getPath`](#getpath) · [`getFullPath`](#getfullpath) · [`ExPath::baseName`](ExPath.md#dirname) · [Examples](#examples)

## getPath

**Synopsis**

```cpp
#include <exmodule.h>

static std::string_view getPath();
```

**Arguments**

None.

**Library**

`libec2` / `libex2`

**Description**

Removes the filename from the executable’s full path and preserves the root. For example, `/opt/bin/demo.bin` yields `/opt/bin` and `/demo.bin` yields `/`. Use [`ExPath::currentDirectory()`](ExPath.md#currentdirectory) to query the working directory.

The directory view has no terminating NUL. Passing `.data()` to `%s` also prints the filename. Print the view directly or copy it into a `std::string` if you need a NUL-terminated string.

**Returns**

Returns a view of the absolute path of the directory containing the executable. If lookup or conversion fails or the full path does not fit in the [`max_path`](#max_path) buffer, the function returns an empty view. The next call retries the lookup.

**Classification**

Multiple threads can call this function. Returning a view does not copy the path.

**See also**

[`getName`](#getname) · [`getFullPath`](#getfullpath) · [`ExPath::dirName`](ExPath.md#dirname) · [`ExPath::join`](ExPath.md#join) · [Examples](#examples)

## getFullPath

**Synopsis**

```cpp
#include <exmodule.h>

static std::string_view getFullPath();
```

**Arguments**

None.

**Library**

`libec2` / `libex2`

**Description**

When the cache is empty, the function reads `/proc/self/exe` on Linux or calls `GetModuleFileNameW()` on Windows. It preserves the original bytes on Linux. On Windows, it converts the path to UTF-8 and uses backslashes as separators. After the first successful lookup, every call reads the full path from the same buffer.

**Returns**

Returns a view of the full path including the filename. If lookup or conversion fails or the full path does not fit in the [`max_path`](#max_path) buffer, the function returns an empty view. The next call retries the lookup.

**Classification**

Multiple threads can call this function. Returning a view does not copy the path.

**See also**

[`getName`](#getname) · [`getPath`](#getpath) · [`ExPath::absolute`](ExPath.md#absolute) · [Examples](#examples)

## Examples

Query the filename before registering the main thread and the directory after registration. After unregistering the thread, query the full path and print all three views. `std::cout` uses the length of each view.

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

[Build and run](README.md#run-standalone-examples) · [Top](#exmodule-class) · [API index](README.md)
