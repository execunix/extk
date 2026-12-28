# [libex2-06] Configuring CONF_SDK and CONF_X11 in the mkcore build system

[한국어](../libex2-06.md)

[All articles](README.md) · Article 14 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=14) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-05.html) · [Previous article](libex2-05.md) · [Next article](appdemo-01.md)

## Overview

When you run `make CONF_X11=y RENDERER=cairo libex2` on Linux, which files does GNU make build, and in what order? In extk 1.2, `mkcore/config.mk` selects the compiler and output paths, and `mkcore/depend.mk` tracks header changes. We'll follow the rules in both files on an x86-64 development PC, then look at framebuffer and cross-compilation settings.

**Key points**

- `mkcore/config.mk` selects the tools and output paths for the build configuration. The rules in `mkcore/depend.mk` ensure that make recompiles affected source files when a header changes.
- Run `make libex2` from `extk-1.2/` on Linux. The `target-ar` and `target-so` builds compile the same sources into separate directories to produce static and shared libraries.
- `CONF_X11=n` excludes the X11 headers and `-lX11`. `CONF_SDK=MX8` selects the AArch64 cross-toolchain and the SDK's sysroot.

**Contents**

1. [Build file layout](#1-build-file-layout)
2. [Default build settings](#2-default-build-settings)
3. [How config.mk works](#3-how-configmk-works)
4. [How depend.mk works](#4-how-dependmk-works)
5. [Step 1. Running make at the top level](#5-step-1-running-make-at-the-top-level)
6. [Step 2. Building the static libex2 library (target-ar)](#6-step-2-building-the-static-libex2-library-target-ar)
7. [Step 3. Building the shared libex2 library (target-so)](#7-step-3-building-the-shared-libex2-library-target-so)
8. [Build outputs and additional targets](#8-build-outputs-and-additional-targets)
9. [Comparing build configurations](#9-comparing-build-configurations)
10. [Pitfalls](#10-pitfalls)

## 1. Build file layout

`make libex2` builds UX libraries, including widgets and renderers. `make libec2`, written in the console app, uses [core.mk](../../../../libex2/core.mk) in the same source directory. You can check the console build and link methods in [appcore 04 Flight](appcore-04.md).

When you run `make -C libex2` in `extk-1.2/`, you build the two libraries together. `appcore` only links to `libec2`, and the GUI app links to `libex2`. `appdemo2` and `appcai`, which use a shared widget, put `libextk` in front of `libex2` when static linking.

```text
extk-1.2/
├── Makefile                 Full build and module build order
├── mkcore/
│   ├── config.mk            Toolchain, build configuration, and output paths
│   └── depend.mk            Dependencies between .o and .d files
├── libex2/
│   ├── Makefile             Console and UX target selection
│   ├── core.mk              Static libec2 library for console applications
│   ├── target-ar/Makefile   Static libex2 library for UX applications
│   └── target-so/Makefile   Shared libex2 library for UX applications
├── libextk/Makefile         Controls and text handling built on libex2
├── appdemo/Makefile         libex2 example
├── appdemo2/Makefile        libextk and libex2 example
├── apptetris/Makefile       Game included in the full X11 build
├── extkbldr/Makefile        Host screen editor built separately
├── out/                     Build output
└── pkg/                     Installation output
```

Makefile, which is responsible for compiling, sets `TOPDIR` in front and reads `$(TOPDIR)/mkcore/config.mk`. `libextk` is `TOPDIR := ..`, and `libex2/target-ar` is `TOPDIR := ../..`. Then, put a list of module-specific sources and compile-link rules, and finally read `$(TOPDIR)/mkcore/depend.mk`.

## 2. Default build settings

On Linux, run this command in `extk-1.2/`. The example below shows the path to the Cairo configuration. If you omit `RENDERER`, build it with [Basic EXGL configuration](../../../../libex2/renderer.mk) to create `libex2_x11_x64_exgl.a` and `libex2_x11_x64_exgl.so`. For Debian and Ubuntu, prepare the following development packages.

```sh
sudo apt install build-essential pkg-config libx11-dev libcairo2-dev libpixman-1-dev \
    libfreetype-dev libfontconfig1-dev libpng-dev libjpeg-dev zlib1g-dev \
    libgtk-3-dev libharfbuzz-dev
```

In the entire build, install the ICU development package (`libicu-dev`) for text processing on the `libextk`. Let's start with the X11 `libex2`.

```sh
make -j"$(nproc)" CONF_X11=y RENDERER=cairo libex2
```

| Variable | When the environment and command line are omitted | Settings in this example |
| --- | --- | --- |
| `CONF_SDK` | Host Toolchain | Not specified. |
| `CONF_X11` | framebuffer(`_fb0`) | Select X11(`_x11`) to specify `y`. |
| `RENDERER` | EXGL(`exgl`) | `cairo` is specified. |
| `RELEASE_BUILD` | `all` build is debug (`out/dbg`). | Use defaults. |

The variables specified in the command line are passed by GNU make to the sub make. If you specify `CONF_X11=y` at the top, the static/shared library uses the same output method. If there are any environment variables or SDK scripts left, this can affect the host build, so work in a separate shell.

## 3. How config.mk works

### 3.1 Toolchains by SDK

The front part of `config.mk` determines the cross compiler according to the value of `CONF_SDK`.

| CONF_SDK | Target | Toolchain | ARCH |
| --- | --- | --- | --- |
| MX6 | i.MX6 (Cortex-A9, NEON, hard-float) | Yocto kirkstone 5.15 | arm |
| MX8 | i.MX8 (Cortex-A53) | Yocto fslc 3.3 | aarch64 |
| MX9 | i.MX9 (ARMv8-A) | Yocto walnascar 6.12 | arm64 |
| ZYNQ | Zynq-7000 (Cortex-A9) | PetaLinux 2019.2 | arm |
| RPI4 / RPI5 | Cortex-A72 / A76 | `aarch64-linux-gnu-` + `/mnt/rpi4`, `/mnt/rpi5` sysroot | aarch64 |

Each block sets `SDKTARGETSYSROOT`, `SDKFLAGS` with CPU options, and the prefix `CCPREFIX`, `CC`, `CXX` and `ARCH` with tool names. For example, `MX8` specifies the compiler and header libraries for the SDK, as shown below.

```makefile
CXX = $(CCPREFIX)g++ $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
CC = $(CCPREFIX)gcc $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
ARCH = aarch64
```

When you run `make -C libex2 CONF_SDK=MSYS64` on the MSYS2 MINGW64 shell on Windows, it creates `libec2_win32_x64.a` and `libex2_win32_x64_exgl.a` on the `out/dbg/`. In this configuration, only static libraries are built. You can see the default targets and commands for the topmost `make CONF_SDK=MSYS64` in [appcore's Windows build](appcore-04.md#2-building-on-windows).

If `CCPREFIX` is present, the static library tool will also be aligned with `AR := $(CCPREFIX)ar`. If `CONF_SDK` is empty and does not specify compilers in the environment, use the GNU make defaults `cc` and `g++`.

### 3.2 Optimization flags from the SDK

```makefile
ifneq ($(SDKTARGETSYSROOT),)
CXX := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CXX))
CPP := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CPP))
CC := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CC))
endif
```

If `SDKTARGETSYSROOT` is set, exclude the above two options from the compiler command. In the module-specific Makefile, add `-O0 -g -D_FORTIFY_SOURCE=0` to debug and `-O2 -D_FORTIFY_SOURCE=2` to release.

### 3.3 Output names and paths

`ARCH ?= $(shell uname -m)` uses the host value only when `ARCH` is not yet defined. `MACH` is `x86_64`, `_x64`, and `i686` are `_x86`, `arm`, or `armv7l`, and `_arm`, `arm64`, or `aarch64` are `_a64`.

```makefile
CONF := $(if $(filter y,$(CONF_X11)),_x11,_fb0)
SRCDIR := $(shell pwd)
OUTDIR ?= $(TOPDIR)/out/$(if $(filter y,$(RELEASE_BUILD)),rel,dbg)
override OUTDIR := $(abspath $(OUTDIR))
TGTDIR := $(shell realpath --relative-to=$(TOPDIR) $(SRCDIR))
OBJDIR := $(OUTDIR)/$(TGTDIR)$(CONF)$(MACH)
PKGDIR := $(TOPDIR)/pkg/bin$(CONF)$(MACH)
```

On Linux, `_x11` and `_fb0` represent output methods, and `_x64` and `_a64` represent architectures. Makefiles in both libraries attach [Renderer suffix](../../../../libex2/renderer.mk) `$(RENDER_SUFFIX)` here. In Cairo, it's an empty string, and in EXGL it's `_exgl`.

Changing `OUTDIR` to an absolute path matches the target name of `.d` when you build it yourself and call recursion from the top.

If you specify a `release` target or a `BUILD_VARIANT=release` or `VARIANT=release`, you set a `RELEASE_BUILD=y` before calculating the path and pass it to the lower make. Since `out/rel` and `out/dbg` are separate, it is not necessary to clean up each time you change the two configurations in the default path. `PKGDIR` shares two configurations.

### 3.4 Why OBJDIR ends in `/_`

The core source is in the upper directory, as in `libex2/target-ar` and `target-so`, like `../exwidget.cpp`. The two Makefiles add `/_` to the end of `OBJDIR` so that the `..` in the source path offsets only this one step.

```text
Path passed to compiler    out/dbg/libex2/target-ar_x11_x64/_/../exwidget.o
Actual file location       out/dbg/libex2/target-ar_x11_x64/exwidget.o
```

Without `/_`, objects in the static/shared library may be placed in the same directory because of `..`.

## 4. How depend.mk works

You can see why make compiles back to the `.d` file even though it is the same source.

```makefile
ifneq ($(MAKECMDGOALS),clean)
DEPFILES := $(CSRCS:%.c=$(OBJDIR)/%.d)
DEPFILES += $(CCSRCS:%.cc=$(OBJDIR)/%.d)
DEPFILES += $(CXXSRCS:%.cpp=$(OBJDIR)/%.d)
DEPFLAGS = -MT $@ -MMD -MP -MF $(OBJDIR)/$*.d
$(addprefix $(OBJDIR)/,$(CXXSRCS:%.cpp=%.o)): $(TOPDIR)/mkcore/config.mk
$(DEPFILES):
-include $(wildcard $(DEPFILES))
endif
```

| Options or rules | Role |
| --- | --- |
| `-MT $@` | Targets to be recorded in `.d` as the actual `.o` path. |
| `-MMD` | Logs dependencies with compilation. Exclude files classified by compiler as system header. |
| `-MP` | Create an empty rule for each header. Even if the header you deleted is still in the old `.d`, make doesn't stop at that stage. If you still include that header in the source, the compilation fails. |
| `-MF $(OBJDIR)/$*.d` | Creates a dependency file next to the object. |
| `$(addprefix …)` | When `mkcore/config.mk` changes, rebuild the object created by `.cpp`. |
| `-include $(wildcard …)` | I'm already reading `.d`. `clean` Skip when running alone. |

[libex2/target-ar/Makefile](../../../../libex2/target-ar/Makefile)'s compilation rules are as follows.

```makefile
$(OBJDIR)/%.o: %.cpp
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@
```

After the first build, check the header list with the following command and see what your next build plans are. The headers such as Cairo, FreeType, etc. added with `-I` can also be entered into `.d`.

```sh
head -n 8 out/dbg/libex2/target-ar_x11_x64/exwidget.d
make -n CONF_X11=y RENDERER=cairo libex2
```

Use `-n` and `-W` together while maintaining the output folder of the previous X11 debug build. `-W` assumes that the specified header has just changed without changing the revision time of the file. When you use `-n` together, you can see a list of commands to which sources to recompile.

```sh
make -C libex2/target-ar CONF_X11=y RENDERER=cairo -n \
    -o check-cxx-profile -o exgl-check-mode -W ../exwidget.h
make -C libex2/target-ar CONF_X11=y RENDERER=cairo -n \
    -o check-cxx-profile -o exgl-check-mode -W ../../mkcore/config.mk
```

The command above compares only the influence of header when the build and compilation options are the same. `-n` also does not execute shell commands that compare [C++ Settings](../../../../libex2/profile.mk) to [Renderer Settings](../../../../libex2/renderer.mk), so compile commands from all sources can be displayed. Both `-o` options skip this test target only in this comparison.

![If there are no changes, say 0, say 11 changes to exclude.h, or 31 changes to config.mk.](img/libex2-06-01-dependencies.svg)

This is from the x86-64 host, December 21, 2026. At the time, there were 11 sources that read `exwidget.h` directly or indirectly. If the source's header dependency changes, the file to be recompiled will also change. [depend.mk](../../../../mkcore/depend.mk), on the other hand, specifies `config.mk` as the prerequisite for all C++ objects. The above values are only for compile-only commands, except for archive updates that will be executed later.

> The record before the `libextk` integration states that there were 28 core sources, and `make -n` announced a recompilation of five files after the FreeType header update. The date of the measurement is not recorded at that time. Recompile targets actually depend on the changed header and build environment.

## 5. Step 1. Running make at the top level

The following are the main rules of [Top Makefile](../../../../Makefile). If you skip the target and run the entire build with `CONF_X11=y`, follow the steps below.

![When the static/shared library of libex2 is complete, appdemo and libextk can be created in parallel, and when libextk is complete, build appdemo2 and apptetris.](img/libex2-06-02-targets.svg)

```makefile
SUBDIRS := libex2 libextk appdemo appdemo2
all clean release install: $(SUBDIRS) $(if $(filter y,$(CONF_X11)),apptetris)
libex2: private LIB_OPTIONS := LIB_TARGETS=libex2
libextk: libex2
```

The top-level `libex2` target passes [libex2/Makefile](../../../../libex2/Makefile) to `LIB_TARGETS=libex2` to select only UX configurations. On Linux, `target-ar` and `target-so` create static and shared libraries. If you specify `-j`, the two builds will proceed in parallel. In the entire build, `appdemo` and `libextk` start after both files are completed. If you only request an app, the app's Makefile prepares the required files for the link.

| Top-level command | Build Range |
| --- | --- |
| `make -C libex2 CONF_X11=y` | Build `libec2` for console and `libex2` for X11 together. Even if you specify `RENDERER=both`, `libec2` will only be created once. |
| `make libec2` | Creates only static libraries for the console without renderer. |
| `make CONF_X11=y libex2` | Builds the static/shared library of the selected renderer. |
| `make CONF_X11=y appdemo` | The app only prepares `libex2` to link to. The default is static linking, and `LINK_LIBEX2_AR=n` is a shared link. |
| `make CONF_X11=y` | Build `libex2`, `libextk`, `appdemo`, `appdemo2` and `apptetris`. |
| `make CONF_X11=n` | Build two libraries and two demos for framebuffer. |
| `make CONF_X11=y appdemo2` | If requested alone, prepare a pair of `libextk` and `libex2` that you have selected during static or sharing. |
| `make CONF_X11=y apptetris` | If requested alone, use a static version of both libraries. |
| `make CONF_X11=y extkbldr` | Builds the host editor separately. Not included in the top-level `all` and `install`. |

In the entire build, we order `appdemo2` and `apptetris` to build after `libextk`. To ensure that the module Makefile does not create the same library at the same time, even if it checks the library update itself.

When the target is one, such as `make CONF_X11=y appdemo2`, [appdemo2/Makefile](../../../../appdemo2/Makefile) requests `target-ar` or `target-so` depending on the `LINK_LIBEX2_AR` value. If you request multiple targets, like `make CONF_X11=y libex2 appdemo2`, the top `appdemo2: libextk` rules also apply.

## 6. Step 2. Building the static libex2 library (target-ar)

### Compiler options

| Option | Source | Meaning |
| --- | --- | --- |
| `-MT … -MMD -MP -MF ….d` | depend.mk | Create dependency files |
| `-Wall` | Makefile | Warning |
| `-O0 -g -D_FORTIFY_SOURCE=0` | Makefile (debug) | No optimizations, debug information |
| `-D_DEBUG -DDPRINT` | Makefile | Enable debug code and log output (`dprint`). `exconfig.h` sees `_DEBUG` and defines `DEBUG` |
| `-DCONF_X11` | Makefile (`CONF_X11=y`) | X11 code path (`ExApp::initX11`, `showWindow`, X11 implementation, etc.) |
| `-DLIBEX2 -DGTK3_CFLAGS -DLINUX -DWL_EGL_PLATFORM` | Makefile | Library build display and platform definition |
| `-I.. -I/usr/include/X11 -I/usr/include/gtk-3.0 … -I/usr/include/cairo -I/usr/include/freetype2 …` | Makefile (`-I$(SDKTARGETSYSROOT)/usr/include/...`) | sysroot points to host `/usr/include` because it is empty |
| `-I/usr/lib/x86_64-linux-gnu/glib-2.0/include` | Makefile (when `MACH` is not ARM) | glib configuration header |
| `-std=c++17` | Makefile | C++17 |

The actual compilation commands and variables can be identified as follows: `-nB` prints the command assuming that all targets are subject to update, and `-p` also prints the variables and rules for make.

```sh
make -nB CONF_X11=y RENDERER=cairo libex2
make -C libex2/target-ar -pn CONF_X11=y RENDERER=cairo |
    grep -E '^(CXX|OBJDIR|OUTDIR|PKGDIR|TARGET) (:=|=)'
```

### Creating the archive

On December 21, 2026, in the distribution Linux build, `libex2` compiled 31 C++ sources. The following rule binds the entire current object to a temporary file and replaces it with `libex2_x11_x64.a`.

```makefile
$(TARGET): $(COBJS) $(CXXOBJS) ../ex2.h Makefile
	$(RM) $@.tmp
	$(AR) rcs $@.tmp $(filter %.o,$^)
	mv -f $@.tmp $@
```

`$^` is the entire prerequisite and selects only objects with `filter`. If this rule is executed, the object is not left in the old archive. If you delete only the source file and make does not detect the change, clean up the configuration and build again.

## 7. Step 3. Building the shared libex2 library (target-so)

`libex2/target-so/Makefile` compiles the same source separately into `-fPIC` and puts it in `out/dbg/libex2/target-so_x11_x64/`. Link to `-shared` to create `out/dbg/libex2_x11_x64.so`.

```makefile
CFLAGS = $(DFLAG) $(INCS) -fPIC
SDFLAGS = $(LIBS) -shared
CXXFLAGS = $(CFLAGS) -std=c++17

$(TARGET): $(COBJS) $(CXXOBJS) ../ex2.h Makefile
	$(CXX) $(filter %.o,$^) $(SDFLAGS) -o $@
```

The core's shared library link command does not have `-lX11`. Add this option when linking executable files for X11. You can compare two executables in [static linking and sharing links](appdemo-01.md#static-and-shared-linking).

## 8. Build outputs and additional targets

| Results of `make CONF_X11=y RENDERER=cairo libex2` | Location |
| --- | --- |
| Static Library | `out/dbg/libex2_x11_x64.a` |
| Shared Library | `out/dbg/libex2_x11_x64.so` |
| Static build `.o` and `.d` | `out/dbg/libex2/target-ar_x11_x64/` |
| Share build `.o` and `.d` | `out/dbg/libex2/target-so_x11_x64/` |

To install `libec2` for console and `libex2` for UX together in a release configuration, run the following command on `extk-1.2/` on Linux:

```sh
make -C libex2 CONF_X11=y RELEASE_BUILD=y RENDERER=cairo install
```

`core.mk` copies `libec2_linux_x64.a`. `target-ar` and `target-so` remove debug information from `out/rel/`'s UX library to `strip -d` and copy it. The installation path for all three files is `pkg/bin_x11_x64/`. If you add `LIB_TARGETS=libex2` to the command above, only two UX libraries are installed.

| Command | Application Scope |
| --- | --- |
| `make CONF_X11=y RELEASE_BUILD=y RENDERER=cairo libex2` | Build two libraries in `out/rel/`. This command itself does not call `strip`. |
| `make CONF_X11=y release` | Build the entire X11 configuration as a release and run `strip` for each module. |
| `make CONF_X11=y RELEASE_BUILD=y install` | Copy the entire X11 release configuration according to the module-specific installation rules. `install` alone does not select the release. |
| `make CONF_X11=y clean` | Executes a module-specific cleanup rule in the X11 debug configuration. Add `RELEASE_BUILD=y` to the release cleanup. |

There is no independent `strip` target. To disconnect the installation folder, specify it from the command line like `PKGDIR="$PWD/pkg/release-x11"`.

## 9. Comparing build configurations

If you installed the SDK for i.MX8, you can go from the separate shell of Linux to `extk-1.2/` and cross-compile it for framebuffer.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make -j"$(nproc)" CONF_SDK=MX8 CONF_X11=n RENDERER=cairo libex2
file out/dbg/libex2_fb0_a64.so
```

If you specify `CONF_X11=n`, the `-DCONF_X11` and X11 header paths are missing from the compilation options for both libraries. `CONF_SDK=MX8` selects `ARCH=aarch64` and `MACH=_a64`, and the two Makefiles add `-DSTDCPP_EABI`. The development header and library for the board must be in the sysroot of the SDK.

In the results of `file`, you can verify that the architecture of the shared library is AArch64. You can see how to build your app with the same settings in [Framebuffer build for i.MX8](appdemo-01.md#building-for-the-imx8-framebuffer).

## 10. Pitfalls

| What to check | How to Check |
| --- | --- |
| SDK and Architecture | If `CONF_SDK` is misspelled, you can use the environment or host tools without applying the SDK rules. Check the compiler and `--sysroot` with `make -nB`, check the architecture of the shared library with `file`. |
| Path Crash | `MX8`, `MX9`, `RPI4` and `RPI5` all use `_a64`. Disconnect `OUTDIR` when switching to another SDK or compilation option. `OUTDIR` does not automatically attach `dbg` and `rel`. |
| The lib header | The host's configuration header path is specified as `/usr/lib/x86_64-linux-gnu/glib-2.0/include`. If the distribution is different, contrast it with the `pkg-config --cflags gtk+-3.0` output. |
| Logs in Release | `libex2` also retains `-D_DEBUG -DDPRINT` in its release. `libextk` and `appdemo2` only add these two options in the debug configuration. |

## Wrapping up

Use `make -nB` to inspect the compiler and output paths. To preview which source files a header change would trigger make to recompile, use `make -n -W`. The same checks help verify the build settings when adding an app or switching target boards.

This concludes the libex2 series. The next three articles explore appdemo, an example built using only `libex2`. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/mkcore/`,`Makefile`,`libex2/target-ar/Makefile`,`libex2/target-so/Makefile`)
- [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md)
- [[appdemo-01] Using the appdemo example (extk 1.2)](appdemo-01.md)
- License: GPL-2.0+
