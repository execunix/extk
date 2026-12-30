# ExCodegen class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExCodegen.md)

Convert a single `<Screen>` to C++ source. [generate](#generate) prepares files in memory. [write](#write) checks existing files before saving. For generation and builds of projects with multiple modules, see [extkbldr](../app/extkbldr.md).

[libex2/exux/excodegen.h](../../../../libex2/exux/excodegen.h) · [libex2/exux/excodegen.cpp](../../../../libex2/exux/excodegen.cpp) · [libex2/exux/exdoc_p.h](../../../../libex2/exux/exdoc_p.h)

[`generate`](#generate) · [`ExCodegenOptions`](#excodegenoptions) · [`write`](#write) · [`mergeStub`](#mergestub) · [`pascalCase`](#pascalcase) · [`includeGuard`](#pascalcase)

## generate

Prepare output paths and contents from a validated model.

**Synopsis**

```cpp
#include <exbuilder.h>

static bool generate(const ExModel& model, const ExCodegenOptions& opt,
                     std::vector<ExCodegenFile>& files, std::string& err);
```

**Arguments**

- `model` — Screen model whose `ExModel::ok()` returns true.
- `opt` — Output paths, names, and requested files.
- `files` — Output list cleared before generation.
- `err` — Receives a diagnostic on failure.

**Library**

`libextk` → `libex2`

**Description**

A base name containing a directory or an invalid class identifier causes failure. Explicit widget IDs and handler names must avoid collisions with each other, the UI class name, `build`, `screenWidth`, and `screenHeight`. The generator also rejects `Bool`, `False`, `None`, `Status`, `Success`, `True`, and [X11 event macros](../../../../libex2/exux/excodegen_p.h) such as `KeyPress`, `FocusIn`, and `Expose`. With `stub=true`, generation also fails if a handler has the same name as the user class. Widgets with automatic IDs use local variables.

The generated `build()` uses [ExClass](ExRegistry.md#findprop) metadata and `cppFactory` for children and applies properties in the [document loader’s order](ExDoc.md#build). If a declared resource fails to load, `build()` keeps the widgets and returns `false`. If widget creation or ID assignment fails, `build()` destroys the widgets created so far, resets widget members to `nullptr`, and returns `false`. Keep the generated class instance alive while using the screen because event lambdas capture `this`.

**Returns**

Returns `true` after preparing the list or `false` for an invalid model or name. No files are written at this stage.

**Classification**

C++ code generation.

**See also**

[`ExCodegenOptions`](ExCodegen.md#excodegenoptions) · [`ExCodegen::write`](ExCodegen.md#write) · [`ExModel::parseFile`](ExModel.md#parsefile) · [Examples](#examples)

## ExCodegenOptions

Select output files and names.

**Synopsis**

```cpp
#include <exbuilder.h>

struct ExCodegenOptions {
    std::string outDir = ".";
    std::string baseName;
    std::string className;
    bool stub = true;
    bool force = false;
    bool mainFile = false;
    std::string resDir;
};
```

**Library**

`libextk` → `libex2`

**Description**

The generator places `<base>_ui.h` and `<base>_ui.cpp` under `outDir`. An empty `baseName` selects the source file stem or `ui` if the model has no path. The default `className` comes from [pascalCase](#pascalcase).

If the default name matches one of the [X11 names checked by the generator](../../../../libex2/exux/excodegen.cpp), such as `Screen`, `Window`, `Status`, `XImage`, or `XEvent`, the generator appends `Form` regardless of the build configuration or `stub` setting. The UI class name adds `Ui` to the final name. For example, the default options for `screen.xml` produce the user class `ScreenForm`, which inherits from `ScreenFormUi`. Regenerating only the UI with `stub=false` preserves the name `ScreenFormUi`. If an explicit `className` conflicts with an X11 name, `generate()` returns `false` only when `stub=true`.

Enabling `stub` adds `<base>.h` and `<base>.cpp` for user code. Enabling `mainFile` adds `<base>_main.cpp`. The generated executable defaults to `resDir`. If `resDir` is empty, the generator calls [`exAbsolutePath()`](Platform.md#exabsolutepath) on the model’s base directory, using `.` for an empty directory name. If conversion fails, the generator keeps the original path. The first command-line argument overrides this path.

**Value**

The defaults prepare four files. Writing with `force=true` can overwrite existing user code.

**Classification**

C++ code generation.

**See also**

[`ExCodegen::generate`](ExCodegen.md#generate) · [`ExCodegen::write`](ExCodegen.md#write) · [Examples](#examples)

## write

Check existing output roles and save the generated changes.

**Synopsis**

```cpp
#include <exbuilder.h>

static bool write(const std::vector<ExCodegenFile>& files, const ExCodegenOptions& opt,
                  ExCodegenResult& result, std::string& err);
static bool write(const std::vector<ExCodegenFile>& files, const ExCodegenOptions& opt,
                  std::vector<std::string>& written, std::vector<std::string>& kept,
                  std::string& err);
```

**Arguments**

- `files`, `opt` — Files from `generate()` and options for writing.
- `result` — Receives file outcomes and the names of added handlers.
- `written`, `kept` — Receive the written files and the preserved or merged files in the second overload.
- `err` — Receives a conflict or file error.

**Library**

`libextk` → `libex2`

**Description**

Duplicate output paths cause failure. By default the writer checks the markers in existing files. Even when the marker matches, the writer checks the user class and its base class in the header.

| File | Merge condition |
| --- | --- |
| `<base>.h` | The expected user class derives from the UI class. |
| `<base>.cpp` without a marker | The file defines a member function of the user class or uses `#include "<base>.h"` to include a header in the same directory that meets the condition above. |

If an existing file conflicts with its intended role, the writer stops before writing any files and reports `output conflict` and the path in `err`. For example, if an existing header uses `Screen` and the new default is `ScreenForm`, generate the files in a separate directory and move the user code to the new class.

The writer merges matching user headers and implementations with [mergeStub](#mergestub) and preserves an existing entry point. For example, if an older `screen_ui.h` declares `ScreenUi`, writing the new default header also declares `ScreenUi` as a subclass of `ScreenFormUi`. The existing entry point generated with `stub=false` can still use `class ScreenUi ui;`. With `force=true`, the writer skips the role checks and merging and replaces existing files with the generated contents.

After staging all changes, the writer replaces files individually as in [project saving](ExProject.md#save). `result.written` lists paths selected for creation or replacement. Identical contents skip the physical write. `kept` lists untouched user files, `updated` lists merged user files, and `added` lists handlers appended to the implementation.

**Returns**

Returns `true` on success. The second overload appends `updated` to `kept`. Failure returns `false` with empty result lists. Check `err` for recovery errors.

**Classification**

C++ code generation.

**See also**

[`ExCodegen::generate`](ExCodegen.md#generate) · [`ExProject::save`](ExProject.md#save) · [Examples](#examples)

## mergeStub

Add missing handlers to existing user code.

**Synopsis**

```cpp
#include <exbuilder.h>

static std::vector<std::string> mergeStub(const ExCodegenFile& file,
                                          std::string& existing);
```

**Arguments**

- `file` — Metadata for a generated user header or implementation.
- `existing` — Existing source to update in memory.

**Library**

`libextk` → `libex2`

**Description**

The method preserves existing function bodies and adds missing declarations or definitions. In a user header, the method looks for handler declarations in the specified class. In an implementation file, the method checks for a matching class name, parameter types, and function body, as in `void Form::save(ExBasic&, int32) {}`. The second parameter matches the same value type if you omit its name or write `const int32 value` or `int32 const value`. When matching declarations and definitions, the method skips C++ attributes such as `[[maybe_unused]]` before a parameter or after its name. Examples in comments or strings, function calls, and functions of the same name in other classes do not count as handler definitions.

For declarations that retain the generated format in a marked user header, the method removes `override` when a handler is disconnected and restores it on reconnection. The method does not expand macros. Check the merge result if macros declare or define handlers.

**Returns**

Returns the added names. The list can be empty when only `override` changes.

**Classification**

C++ code generation.

**See also**

[`ExCodegen::write`](ExCodegen.md#write) · [Examples](#examples)

## pascalCase

Derive class names and include guards.

**Synopsis**

```cpp
#include <exbuilder.h>

static std::string pascalCase(const std::string& s);
static std::string includeGuard(const std::string& stem);
```

**Arguments**

- `s` — Source string for the class name.
- `stem` — Header filename without the extension.

**Library**

`libextk` → `libex2`

**Description**

`pascalCase()` capitalizes each alphanumeric run and prefixes `Ui` if the result is empty or starts with a digit. `includeGuard()` lowercases ASCII letters, replaces separators with underscores, and encodes each non-ASCII byte as an underscore and two hexadecimal digits.

**Returns**

`settings-demo` produces `SettingsDemo`. The guard for `demo_ui` is `__demo_ui_h__`.

**Classification**

C++ code generation.

**See also**

[`ExCodegenOptions`](ExCodegen.md#excodegenoptions) · [Examples](#examples)

## Examples

Check the file count and header guard before writing anything.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exbuilder.h>
#include <cstdio>

int main() {
    ExModel model;
    if (!ExModel::parseString(R"(<Screen w="240" h="80"/>)", ".", model)) return 1;
    ExCodegenOptions opt;
    opt.baseName = "demo";
    std::vector<ExCodegenFile> files;
    std::string err;
    if (!ExCodegen::generate(model, opt, files, err)) return 2;
    std::printf("%zu %s\n", files.size(), ExCodegen::includeGuard("demo_ui").c_str());
    return 0;
}
```

With two UI files and two user files, the program prints `4 __demo_ui_h__`.
