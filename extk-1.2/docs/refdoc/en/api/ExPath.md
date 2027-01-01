# ExPath class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExPath.md)

`ExPath` splits and joins paths and queries the current working directory and absolute paths. All members are static. You cannot instantiate it or derive from it. Include `<excu2.h>` in console apps and `<extk2.h>` in GUI apps. See [ExModule](ExModule.md) to query the executable’s filename and path.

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

None.

**Library**

`libec2` / `libex2`

**Description**

The character that `ExPath::join()` inserts between path components when a separator is needed.

**Value**

A backslash (`'\\'`) on Windows and a slash (`'/'`) on Linux.

**Classification**

Static compile-time constant.

**See also**

[`isSeparator`](#isseparator) · [`join`](#join) · [Examples](#examples)

## currentDirectory

**Synopsis**

```cpp
#include <explat.h>

static bool currentDirectory(std::string& result);
```

**Arguments**

`result` receives the path.

**Library**

`libec2` / `libex2`

**Description**

Queries the process’s current working directory with `getcwd()` on Linux or `GetCurrentDirectoryW()` on Windows. Use [`ExModule::getPath()`](ExModule.md#getpath) to query the directory containing the executable.

**Returns**

Returns `true` after storing the path in `result`. The function preserves the original bytes on Linux and converts the path to UTF-8 on Windows. If lookup or conversion fails, it returns `false` and leaves `result` unchanged.

**Classification**

The operating system query may allocate memory. Call the function during initialization in applications with allocation limits.

**See also**

[`absolute`](#absolute) · [`join`](#join) · [`ExModule::getPath`](ExModule.md#getpath) · [Examples](#examples)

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

`ch` is the character to test. `path` is the path to inspect or normalize.

**Library**

`libec2` / `libex2`

**Description**

Windows accepts both separators. `normalizeSeparators()` changes slashes to backslashes in place on Windows. Linux preserves backslashes in filenames.

**Returns**

`isSeparator()` returns `true` if `ch` is a path separator. `lastSeparator()` returns the position of the last separator in `path` or `std::string_view::npos` if no separator is present. `isAbsolute()` returns `true` for absolute paths. On Windows these include `C:/file` and UNC paths but exclude `C:file` and current-drive paths such as `/file`. `normalizeSeparators()` returns nothing.

**Classification**

No file system access or dynamic allocation.

**See also**

[`join`](#join) · [ExIconv](ExIconv.md) · [Examples](#examples)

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

`path` is the path to split.

**Library**

`libec2` / `libex2`

**Description**

Keep the original string alive and unchanged while using the returned view. The view may lack a terminating null character.

**Returns**

`dirName()` preserves the root and returns `.` for a bare filename. On Windows the directory of `C:file` is `C:`. `baseName()` returns the last component, which is empty after a trailing separator. `fileStem()` removes the final extension and `extension()` returns the suffix without the dot. A leading dot alone does not start an extension, as in `.config`.

**Classification**

No file system access or dynamic allocation.

**See also**

[`isSeparator`](#isseparator) · [ExIconv](ExIconv.md) · [Examples](#examples)

## join

**Synopsis**

```cpp
#include <explat.h>

static bool join(char* dst, size_t capacity, std::string_view dir, std::string_view file) noexcept;
static std::string join(std::string_view dir, std::string_view file);
```

**Arguments**

`dir` and `file` are the paths to combine. `dst` must be separate from both inputs. `capacity` counts bytes including the terminating null character.

**Library**

`libec2` / `libex2`

**Description**

Inserts a separator only when needed. A leading separator in `file` replaces `dir`. On Windows a drive prefix in `file` also replaces `dir`, as in `C:file`. Windows output uses backslashes. The function preserves `.` and `..` components.

**Returns**

The buffer overload returns `true` on success. If `dst` is `nullptr`, space is insufficient, or either input contains a null character, it returns `false` and writes an empty string when the buffer is writable. The string overload returns the joined path or an empty string if either input contains a null character.

**Classification**

The buffer overload does not allocate. The string overload may allocate.

**See also**

[`dirName`](#dirname) · [ExIconv](ExIconv.md) · [Examples](#examples)

## absolute

Resolve the absolute path of a file or directory.

**Synopsis**

```cpp
#include <explat.h>

static std::string absolute(const std::string& path);
```

**Arguments**

- `path` — Path to resolve. An empty string selects the current working directory. If the path contains an embedded NUL, the function returns the input unchanged.

**Library**

`libec2` / `libex2`

**Description**

Linux resolves symbolic links with `realpath()`. Windows checks that the path exists and calls `GetFullPathNameW()`.

**Returns**

`absolute()` returns the resolved path or the input on failure.

**Classification**

Linux and Windows.

**See also**

[`currentDirectory`](#currentdirectory) · [`isAbsolute`](#isseparator) · [`ExModule::getPath`](ExModule.md#getpath) · [`ExModel::resolve`](ExModel.md#resolve) · [Examples](#examples)

## toWin32

Prepare a UTF-8 path for wide Win32 file APIs.

**Synopsis**

```cpp
#include <explat.h>

#ifdef WIN32
static bool toWin32(std::string_view src, std::wstring& out);
#endif
```

**Arguments**

- `src` — Nonempty UTF-8 path without embedded NULs.
- `out` — Destination for the native path.

**Library**

`libec2` / `libex2`

**Description**

Changes separators to backslashes. When the absolute path and its terminator exceed `MAX_PATH`, the result is an absolute path with the extended-length prefix. UNC paths and existing prefixes are supported. This function does not test file existence.

**Returns**

Returns `true` on success. Invalid paths or path resolution errors return `false` and leave `out` unchanged.

**Classification**

Windows-only path conversion.

**See also**

[`absolute`](#absolute) · [`exUtf8ToWide`](ExIconv.md#exutf8towide) · [`exWideToUtf8`](ExIconv.md#exwidetoutf8) · [Examples](#examples)

## Examples

Append `res/logo.png` to the working directory and the directory containing the executable. Print both paths and check the extension. The file need not exist.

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

[Build and run](README.md#run-standalone-examples) · [Top](#expath-class) · [API index](README.md)
