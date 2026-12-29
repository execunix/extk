# Platform functions

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/Platform.md)

These functions initialize the builder and `libextk` apps and handle UTF-8 paths and files. For path manipulation in console apps, see [ExPath](ExPath.md).

[libex2/exux/explat.h](../../../../libex2/exux/explat.h) · [libex2/exux/explat.cpp](../../../../libex2/exux/explat.cpp) · [libex2/exux/explat_posix.cpp](../../../../libex2/exux/explat_posix.cpp) · [libex2/exux/explat_w32.cpp](../../../../libex2/exux/explat_w32.cpp) · [libex2/exux/exproject.cpp](../../../../libex2/exux/exproject.cpp)

[`exAppInit`](#exappinit) · [`exConsoleUtf8`](#exappinit) · [`exJoinPath`](#exjoinpath) · [`exIsAbsolutePath`](#exjoinpath) · [`exLastSeparator`](#exjoinpath) · [`exDirName`](#exjoinpath) · [`exBaseName`](#exjoinpath) · [`exAbsolutePath`](#exabsolutepath) · [`exCurrentDir`](#exabsolutepath) · [`exExeDir`](#exabsolutepath) · [`exFileStamp`](#exfilestamp) · [`exFileExists`](#exfilestamp) · [`exWriteTextFile`](#exwritetextfile) · [`exFindProgram`](#exfindprogram) · [`exSetEnv`](#exfindprogram)

## exAppInit

Initialize the app with platform-specific arguments.

**Synopsis**

```cpp
#include <explat.h>

void exAppInit(ExWatch* watch, int argc, char* argv[]);
void exConsoleUtf8();
```

**Arguments**

- `watch` — Watch for the initial thread.
- `argc`, `argv` — Program argument count and array.

**Library**

`libextk` → `libex2`

**Description**

Call once on the main thread. Linux passes `argc` and `argv` to [ExApp::init](ExApp.md#init). Windows converts the result of `GetCommandLineW()` to UTF-8 and passes it with the module handle. Skip this step if [ExHost](ExHost.md) already initialized the app with its argument-taking constructor.

`exConsoleUtf8()` sets the Windows console output code page to UTF-8 and has no effect on Linux.

**Returns**

No return value.

**Classification**

Platform services for the builder.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExHost::open`](ExHost.md#open) · [Examples](#examples)

## exJoinPath

Split paths and join directory and filenames.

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

- `path` — Path to split or inspect.
- `dir`, `file` — Base directory and file path to join.

**Library**

`libextk` → `libex2`

**Description**

The functions use [ExPath](ExPath.md) separator rules without accessing the file system. `exDirName()` and `exBaseName()` return owning strings, so the input need not outlive the call.

**Returns**

The functions return the absolute-path test, last separator position (`std::string::npos` if absent), directory (`.` if absent), last path component, and joined path, respectively.

**Classification**

Platform services for the builder.

**See also**

[`ExPath::dirName`](ExPath.md#dirname) · [`ExPath::join`](ExPath.md#join) · [`ExModel::resolve`](ExModel.md#resolve) · [Examples](#examples)

## exAbsolutePath

Resolve an existing path and query process directories.

**Synopsis**

```cpp
#include <explat.h>

std::string exAbsolutePath(const std::string& path);
std::string exCurrentDir();
std::string exExeDir();
```

**Arguments**

- `path` — Path to resolve. An empty string selects the current directory.

**Library**

`libextk` → `libex2`

**Description**

Linux resolves symbolic links with `realpath()`. Windows checks that the path exists and calls `GetFullPathNameW()`. Changing the working directory leaves the executable location unchanged.

**Returns**

`exAbsolutePath()` returns the resolved path or the input on failure. `exCurrentDir()` and `exExeDir()` return the working and executable directories, respectively, falling back to `.` on failure.

**Classification**

Platform services for the builder.

**See also**

[`ExPath::executablePath`](ExPath.md#executablepath) · [`ExModel::resolve`](ExModel.md#resolve) · [Examples](#examples)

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

`libextk` → `libex2`

**Description**

`exFileExists()` can return `true` for a directory. `exFileStamp()` reports nanoseconds. Linux combines the seconds and nanoseconds of `st_mtim`. Windows multiplies the seconds from `_wstat64` by one billion. On Windows these values alone cannot distinguish same-size edits within the same second.

**Returns**

`exFileExists()` returns `true` when the target’s attributes are accessible. `exFileStamp()` returns the modification time. On failure it sets `size` to `-1` and returns `0`.

**Classification**

Platform services for the builder.

**See also**

[`ExProject::save`](ExProject.md#save) · [Examples](#examples)

## exWriteTextFile

Write a temporary file before replacing the destination.

**Synopsis**

```cpp
#include <explat.h>

bool exWriteTextFile(const std::string& file, const std::string& text, std::string& err);
```

**Arguments**

- `file` — Destination path.
- `text`, `err` — Contents to write and destination for a failure diagnostic.

**Library**

`libextk` → `libex2`

**Description**

An existing symbolic link remains in place and its target is replaced. A dangling symbolic link is rejected. Use [ExProject::save](ExProject.md#save) when saving screens with a manifest.

**Returns**

Returns `true` after replacement or `false` if resolution, staging, or replacement fails.

**Classification**

Platform services for the builder.

**See also**

[`ExProject::save`](ExProject.md#save) · [`ExCodegen::write`](ExCodegen.md#write) · [Examples](#examples)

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

`libextk` → `libex2`

**Description**

Linux skips empty `PATH` entries and checks execute permission. Windows calls `SearchPathW()` with `.exe` as the default extension. An existing environment variable retains its value when `overwrite` is `false`.

**Returns**

`exFindProgram()` returns the path or an empty string if no program is found. `exSetEnv()` returns `true` if it sets or preserves the value as requested.

**Classification**

Platform services for the builder.

**See also**

[`ExPath::join`](ExPath.md#join) · [Examples](#examples)

## Examples

Derive a screen filename from a manifest path without opening a file.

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

On both Linux and Windows the final path component is `main.xml`.
