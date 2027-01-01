# libec2 source SDK

[한국어](SDK.md)

## Package from a checkout

Run the commands from `extk-1.2/` with Python 3.8 or newer.

Run the following command separately from `make install` to create `pkg/sdk/libec2.zip`.

```sh
make sdk-core
```

The command overwrites any file at that path.
Set `OUTDIR` to write `libec2.zip` to a different directory.
For a custom file name, pass the ZIP path to `libex2/core_sdk.py` with `--output`.

The archive includes the Linux and Windows core sources, build rules, headless tests,
both editions of this guide, `LICENSE`, and `LICENSE-MIT`.
It excludes GUI components and prebuilt binaries.

`<excu2.h>` includes `<exmodule.h>` and `<explat.h>`.
`ExModule::init()` registers the Main Watch and `ExModule::fini()` unregisters it.
On Linux, `init()` copies a nonempty `pathname` for logging and keeps the copy until `fini()`.
The `max_path` limit does not apply to this path.
An embedded NUL causes registration to fail.
On Linux with an empty view and on Windows, the logs use the executable’s full path.

`ExModule::getName()` returns the executable’s filename including its extension.
`ExModule::getPath()` returns the directory containing the executable.
`ExModule::getFullPath()` returns the full path including the filename.
All three functions return a `std::string_view` by value and work before registration.
The first successful lookup caches the full path.
The views remain valid after deregistration.
Use the length of the directory view because it has no terminating NUL.

`ExModule::max_path` sets the path buffer size to 512 bytes including the terminating NUL.
The lookup fails if the original path on Linux or the UTF-8 path on Windows exceeds 511 bytes.
On failure, all three functions return an empty view.
The next call retries the lookup.

`ExPath::currentDirectory()` queries the current working directory.
`ExPath::join()` joins paths with the platform’s path separator.

Before distributing, compare the file hashes and SPDX notices in `REVIEW.json` with the sources.
Review authorship, contributor permissions, and the terms for the libraries you link.
An empty SPDX list calls for a separate review of the file and applicable notices.
The core and build rules use MPL-2.0 (`LICENSE`).
The tests from `appdemo` use MIT (`LICENSE-MIT`).
The inventory does not establish ownership or grant additional rights.

## Build after extraction

Run GNU Make and a C++17 compiler from `libec2/`.
On Linux x86-64, this command builds `out/rel/libec2_linux_x64.a` and runs four core tests.

```sh
make -C libex2 -f core.mk RELEASE_BUILD=y all test
```

On Windows, use the MSYS2 MINGW64 shell and a MinGW-w64 compiler with POSIX threads.
The resulting library is `out/rel/libec2_win32_x64.a`.

```sh
make -C libex2 -f core.mk CONF_SDK=MSYS64 RELEASE_BUILD=y all test
```

The SDK header `libex2/excu/exthread.h` provides `ExThread`, `ExEvCnt`, `ExMutex`, and `ExAutoLock`.
The console build of `ExWatch` uses `ExEvCnt` to accumulate wake signals.
The SDK excludes GUI messages, modal loops, and widget events.

Include `<excu2.h>` and compile all application sources with
`-std=c++17 -DEX_CORE_ONLY -Ilibex2/excu`.
Link the static library followed by `-pthread`.
On Windows, add `-DWIN32` at compile time and `-lws2_32` at link time.
The target must provide lock-free 64-bit atomics.
If using `-DIOMUX_PPOLL` on Linux, set it for the library and application together.
