# ExIconv API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExIconv.md)

Validate UTF-8 and convert between UTF-8 and either `std::wstring` or `std::u32string`. To set a window title, pass UTF-8 directly to [`ExWindow::setTitle()`](ExWindow.md#settitle).

String views include embedded NULs. The text converters accept empty input and keep the original value of `out` on failure. They preserve the input normalization form.

[libex2/excu/exiconv.h](../../../../libex2/excu/exiconv.h) · [libex2/excu/exiconv.cpp](../../../../libex2/excu/exiconv.cpp)

[`exValidUtf8`](#exvalidutf8) · [`exUtf8ToWide`](#exutf8towide) · [`exWideToUtf8`](#exwidetoutf8) · [`exUtf8ToU32`](#exutf8tou32) · [`exU32ToUtf8`](#exu32toutf8) · [`exWin32Path`](#exwin32path) · [`mbs2wcs`](#mbs2wcs) · [`wcs2mbs`](#wcs2mbs) · [`wcs2utf8`](#wcs2utf8)

## exValidUtf8

Validate an entire UTF-8 byte range.

**Synopsis**

```cpp
#include <extk2.h>

bool exValidUtf8(std::string_view src) noexcept;
```

**Arguments**

- `src` — Byte range to decode as UTF-8.

**Library**

`libec2` / `libex2`

**Description**

Checks the shortest UTF-8 form of each scalar. Truncated sequences, invalid continuations, surrogates, and values above U+10FFFF fail validation. Check any additional restrictions on paths or XML content, including NUL, separately.

**Returns**

Returns `true` for empty or valid input and `false` for malformed UTF-8.

**Classification**

Text validation. No allocation or exceptions.

**See also**

[`exUtf8ToWide`](#exutf8towide) · [`exUtf8ToU32`](#exutf8tou32) · [Examples](#examples)

## exUtf8ToWide

Convert UTF-8 to native wide text.

**Synopsis**

```cpp
#include <extk2.h>

bool exUtf8ToWide(std::string_view src, std::wstring& out);
```

**Arguments**

- `src` — Byte range to decode as UTF-8.
- `out` — String to replace on success.

**Library**

`libec2` / `libex2`

**Description**

Windows uses UTF-16, so a scalar at or above U+10000 occupies two code units. Linux uses one 32-bit `wchar_t` per scalar. Both paths are independent of the current locale.

**Returns**

Returns `true` on success. Invalid input, unsupported lengths, or Windows conversion errors return `false`.

**Classification**

Text conversion. Concurrent calls can use separate output objects.

**See also**

[`exWideToUtf8`](#exwidetoutf8) · [`exWin32Path`](#exwin32path) · [`ExWindow::setTitle`](ExWindow.md#settitle) · [Examples](#examples)

## exWideToUtf8

Convert native wide text to UTF-8.

**Synopsis**

```cpp
#include <extk2.h>

bool exWideToUtf8(std::wstring_view src, std::string& out);
```

**Arguments**

- `src` — UTF-16 on Windows or 32-bit wide text on Linux.
- `out` — String to replace on success.

**Library**

`libec2` / `libex2`

**Description**

The Windows converter joins valid surrogate pairs and rejects unpaired units. The Linux converter checks that each input value is a valid Unicode scalar.

**Returns**

Returns `true` on success. Invalid input, unsupported lengths, or Windows conversion errors return `false`.

**Classification**

Text conversion. Concurrent calls can use separate output objects.

**See also**

[`exUtf8ToWide`](#exutf8towide) · [`exU32ToUtf8`](#exu32toutf8) · [Examples](#examples)

## exUtf8ToU32

Decode UTF-8 into Unicode scalars.

**Synopsis**

```cpp
#include <extk2.h>

bool exUtf8ToU32(std::string_view src, std::u32string& out);
```

**Arguments**

- `src` — Byte range to decode as UTF-8.
- `out` — String to replace on success.

**Library**

`libec2` / `libex2`

**Description**

Precomposed `한` produces one element. Decomposed `한` produces three. Cursor navigation also requires grapheme boundaries.

**Returns**

Returns `true` on success and `false` for invalid UTF-8.

**Classification**

Text conversion. Concurrent calls can use separate output objects.

**See also**

[`exU32ToUtf8`](#exu32toutf8) · [`exValidUtf8`](#exvalidutf8) · [Examples](#examples)

## exU32ToUtf8

Encode Unicode scalars as UTF-8.

**Synopsis**

```cpp
#include <extk2.h>

bool exU32ToUtf8(std::u32string_view src, std::string& out);
```

**Arguments**

- `src` — UTF-32 with one scalar per code unit.
- `out` — String to replace on success.

**Library**

`libec2` / `libex2`

**Description**

Rejects surrogate values U+D800 through U+DFFF and values above U+10FFFF.

**Returns**

Returns `true` on success and `false` if any value is invalid.

**Classification**

Text conversion. Concurrent calls can use separate output objects.

**See also**

[`exUtf8ToU32`](#exutf8tou32) · [`exWideToUtf8`](#exwidetoutf8) · [Examples](#examples)

## exWin32Path

Prepare a UTF-8 path for wide Win32 file APIs.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
bool exWin32Path(std::string_view src, std::wstring& out);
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

[`exUtf8ToWide`](#exutf8towide) · [`exWideToUtf8`](#exwidetoutf8) · [Examples](#examples)

## mbs2wcs

Convert bytes to a wide buffer.

**Synopsis**

```cpp
#include <extk2.h>

int32 mbs2wcs(wchar* wcs, int wcslen, const char* src, int srclen, uint codepage);
```

**Arguments**

- `wcs` — Caller-provided output buffer.
- `wcslen` — Capacity in `wchar` elements, including the terminator.
- `src` — Source buffer.
- `srclen` — Input byte count. Use `-1` for null-terminated text.
- `codepage` — Use `CP_UTF8` for UTF-8.

**Library**

`libec2` / `libex2`

**Description**

Linux uses UTF-8 for `CP_UTF8` and `CP_ACP`.
It validates the input and output size before writing directly to the caller's buffer without
allocating a temporary string.
Other explicitly selected legacy encodings use system `iconv` modules.
Windows uses the system code page for `CP_ACP`.
Valid output buffers with positive capacity always receive a terminator.

**Returns**

Returns the number of output `wchar` elements, excluding the terminator. Empty input, conversion errors, and insufficient capacity return `0`.

**Classification**

Legacy buffer-based conversion.

**See also**

[`wcs2mbs`](#wcs2mbs) · [`exUtf8ToWide`](#exutf8towide) · [Examples](#examples)

## wcs2mbs

Convert wide text to a byte buffer.

**Synopsis**

```cpp
#include <extk2.h>

int32 wcs2mbs(char* mbs, int mbslen, const wchar* src, int srclen, uint codepage);
```

**Arguments**

- `mbs` — Caller-provided output buffer.
- `mbslen` — Capacity in bytes, including the terminator.
- `src` — Source buffer.
- `srclen` — Input `wchar` count. Use `-1` for null-terminated text.
- `codepage` — Use `CP_UTF8` for UTF-8.

**Library**

`libec2` / `libex2`

**Description**

Linux uses UTF-8 for `CP_UTF8` and `CP_ACP`.
It validates the input and output size before writing directly to the caller's buffer without
allocating a temporary string.
Other explicitly selected legacy encodings use system `iconv` modules.
Windows uses the system code page for `CP_ACP`.
Valid output buffers with positive capacity always receive a terminator.

**Returns**

Returns the output byte count, excluding the terminator. Empty input, conversion errors, and insufficient capacity return `0`.

**Classification**

Legacy buffer-based conversion.

**See also**

[`mbs2wcs`](#mbs2wcs) · [`exWideToUtf8`](#exwidetoutf8) · [Examples](#examples)

## wcs2utf8

Convert a null-terminated 16-bit or 32-bit string to UTF-8.

**Synopsis**

```cpp
#include <extk2.h>

const char* wcs2utf8(const ucs2_t* wcs);
const char* wcs2utf8(const ucs4_t* wcs);
```

**Arguments**

- `wcs` — UTF-16 or UTF-32 source string.

**Library**

`libec2` / `libex2`

**Description**

Each thread keeps a separate result for each overload. Copy the result before calling the same overload again on that thread or ending the thread.

**Returns**

Returns a borrowed pointer to UTF-8 text, or an empty string for empty or invalid input.

**Classification**

Legacy conversion with thread-local storage.

**See also**

[`exWideToUtf8`](#exwidetoutf8) · [`exU32ToUtf8`](#exu32toutf8) · [Examples](#examples)

## Examples

![ED 95 9C decodes to 한. Omitting the last byte causes the converter to retain its previous output.](img/ExIconv.svg)

Call `roundTrip()` to compare Korean text and a supplementary character before and after a wide-string conversion. The example also checks that a truncated UTF-8 sequence leaves the previous result intact.

```cpp
#include <extk2.h>

bool roundTrip() {
    const std::string input = u8"한글 \U0001F600";
    std::wstring wide;
    std::string result;
    if (!exUtf8ToWide(input, wide) || !exWideToUtf8(wide, result)) return false;
    const auto saved = wide;
    return input == result && !exUtf8ToWide("\xED\x95", wide) && wide == saved;
}
```

The expected result on Linux and Windows is `true`.

[utf8.cpp](../../../../libex2/exux/tests/utf8.cpp) · [Back to top](#exiconv-api) · [API index](README.md)
