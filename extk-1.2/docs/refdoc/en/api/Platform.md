# Platform functions

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/Platform.md)

Console and GUI apps use these functions to query file information, manage environment variables, and configure console output. See [ExPath](ExPath.md) to work with paths and [ExModule](ExModule.md) to query the executable’s filename and path. If a path, program name, environment variable name, or value contains an embedded NUL, each function reports failure as described below.

[libex2/excu/explat.h](../../../../libex2/excu/explat.h) · [libex2/excu/explat.cpp](../../../../libex2/excu/explat.cpp) · [libex2/excu/explat_posix.cpp](../../../../libex2/excu/explat_posix.cpp) · [libex2/excu/explat_w32.cpp](../../../../libex2/excu/explat_w32.cpp)

[`exConsoleUtf8`](#exconsoleutf8) · [`exFileStamp`](#exfilestamp) · [`exFileExists`](#exfilestamp) · [`exFindProgram`](#exfindprogram) · [`exSetEnv`](#exfindprogram)

## exConsoleUtf8

**Synopsis**

```cpp
#include <explat.h>

void exConsoleUtf8();
```

**Arguments**

None.

**Library**

`libec2` / `libex2`

**Description**

Sets the output code page of the current Windows console to UTF-8. The function has no effect on Linux. [`ExHost(argc, argv)`](ExHost.md#open) calls this function before initializing the app.

**Returns**

No return value.

**Classification**

Console output configuration.

**See also**

[`ExHost::init`](ExHost.md#init) · [`ExHost::open`](ExHost.md#open) · [Examples](#examples)

## exFileStamp

Check existence, size, and modification time.

**Synopsis**

```cpp
#include <explat.h>

bool exFileExists(const std::string& path);
int64 exFileStamp(const std::string& path, int64& size);
```

**Arguments**

- `path` — File or directory path.
- `size` — Receives the file size in bytes.

**Library**

`libec2` / `libex2`

**Description**

`exFileExists()` can return `true` for a directory. `exFileStamp()` reports nanoseconds. Linux combines the seconds and nanoseconds of `st_mtim`. Windows multiplies the seconds from `_wstat64` by one billion. On Windows these values alone cannot distinguish same-size edits within the same second.

**Returns**

`exFileExists()` returns `true` when the target’s attributes are accessible. `exFileStamp()` returns the modification time. On failure it sets `size` to `-1` and returns `0`.

**Classification**

Linux and Windows.

**See also**

[`exWriteTextFile`](ExProject.md#exwritetextfile) · [`ExProject::save`](ExProject.md#save) · [Examples](#examples)

## exFindProgram

Locate a program or set an environment variable for the current process.

**Synopsis**

```cpp
#include <explat.h>

std::string exFindProgram(const std::string& name);
bool exSetEnv(const std::string& name, const std::string& value, bool overwrite);
```

**Arguments**

- `name` — Program or environment variable name.
- `value`, `overwrite` — New value and whether to replace an existing value.

**Library**

`libec2` / `libex2`

**Description**

Linux skips empty `PATH` entries and checks execute permission. Windows calls `SearchPathW()` with `.exe` as the default extension. An existing environment variable retains its value when `overwrite` is `false`.

**Returns**

`exFindProgram()` returns the path or an empty string if no program is found. `exSetEnv()` returns `true` if it sets or preserves the value as requested and `false` on failure.

**Classification**

Linux and Windows.

**See also**

[`ExPath::join`](ExPath.md#join) · [Examples](#examples)

## Examples

Copy the view returned by [`ExModule::getFullPath()`](ExModule.md#getfullpath) into a `std::string` for `exFileStamp()`. Print the full path of the executable and its size in bytes.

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
