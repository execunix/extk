# libec2 source SDK

[한국어](SDK.md)

## Package from a checkout

Run Python 3.8 or newer from `extk-1.2/` in the repository.
The command replaces any previous ZIP at the destination.

From that directory, `make sdk-core` creates `out/libec2.zip`.
Set `OUTDIR` to choose a different directory.
For a custom file name, run the script directly.

```sh
python3 libex2/core_sdk.py --output out/libec2.zip
```

The archive includes the Linux and Windows core sources, build rules, headless tests,
both editions of this guide, `LICENSE`, and `LICENSE-MIT`.
It excludes GUI components and prebuilt binaries.
Before distributing, compare the file hashes and SPDX notices in `REVIEW.json` with the sources.
Review authorship, contributor permissions and the terms for the libraries actually linked.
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
