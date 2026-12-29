# ExPath namespace

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExPath.md)

Split or join paths, find the executable’s path, and get the current working directory.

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

`ch` is the character to test. `path` is a path and `dir` is the directory to join.

**Library**

`libec2` / `libex2`

**Description**

`ExPath::separator` is a backslash on Windows and a slash on Linux. Windows accepts both separators. `normalizeSeparators()` changes slashes to backslashes in place on Windows. Linux preserves backslashes in filenames.

**Returns**

`isSeparator()` returns `true` if `ch` is a path separator. `lastSeparator()` returns the position of the last separator in `path` or `std::string_view::npos` if no separator is present. `isAbsolute()` returns `true` for absolute paths. On Windows these include `C:/file` and UNC paths but exclude `C:file` and current-drive paths such as `/file`. `joinSeparator()` returns the required separator or an empty string. `normalizeSeparators()` returns nothing.

**Classification**

No file system access or dynamic allocation.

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

`path` is the path to split.

**Library**

`libec2` / `libex2`

**Description**

Keep the original string alive and unchanged while using the returned view. The view may lack a terminating null character.

**Returns**

`dirName()` preserves the root and returns `.` for a bare filename. `baseName()` returns the last component, which is empty after a trailing separator. `fileStem()` removes the final extension and `extension()` returns the suffix without the dot. A leading dot alone does not start an extension, as in `.config`.

**Classification**

No file system access or dynamic allocation.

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

`dir` and `file` are the paths to combine. `dst` must be separate from both inputs. `capacity` counts bytes including the terminating null character.

**Library**

`libec2` / `libex2`

**Description**

Inserts a separator only when needed. A leading separator or Windows drive in `file` replaces `dir`. Windows output uses backslashes. The function preserves `.` and `..` components.

**Returns**

The buffer overload returns `true` on success. If `dst` is `nullptr`, space is insufficient, or either input contains a null character, it returns `false` and writes an empty string when the buffer is writable. The string overload returns the joined path or an empty string if either input contains a null character.

**Classification**

The buffer overload does not allocate. The string overload may allocate.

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

`result` receives the path.

**Library**

`libec2` / `libex2`

**Description**

`executablePath()` reads `/proc/self/exe` on Linux and calls `GetModuleFileNameW()` on Windows. The result can differ from the launch argument passed to [ExInitProcess()](ExThread.md#exinitprocess) on Linux. `currentDirectory()` queries the working directory.

**Returns**

Both functions return `true` after storing the path in `result`. On Windows, they convert the path to UTF-8. If lookup or conversion fails, they return `false` and leave `result` unchanged.

**Classification**

These OS queries may allocate. Call them during initialization in applications with allocation limits.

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

[Build and run](README.md#run-standalone-examples) · [Top](#expath-namespace) · [API index](README.md)
