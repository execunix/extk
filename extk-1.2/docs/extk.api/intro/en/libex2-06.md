# [libex2-06] Configuring CONF_SDK and CONF_X11 in the mkcore build system

[한국어](../libex2-06.md)

[All articles](README.md) · Article 14 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=14) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-05.html) · [Previous article](libex2-05.md) · [Next article](appdemo-01.md)

## Overview

When you run `make CONF_X11=y libex2` on Linux, which files does GNU make build, and in what order? In extk 1.2, `mkcore/config.mk` selects the compiler and output paths, and `mkcore/depend.mk` tracks header changes. We'll follow the rules in both files on an x86-64 development PC, then look at framebuffer and cross-compilation settings.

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

On Linux, `make libec2` runs [core.mk](../../../../libex2/core.mk) to compile the console sources from `libex2/excu/` with `EX_CORE_ONLY`. The `make libex2` target compiles the common sources again for the GUI, together with the graphics code in [exgl](../../../../libex2/exgl/exgl.h) and the widget tree and window code in [extk](../../../../libex2/extk/). Each executable links just one of these two libraries. See [appcore part 04](appcore-04.md) for the console build.

Running `make -C libex2` from `extk-1.2/` builds both libraries. The separate `libexux` target builds the standard widgets and the builder runtime in `libex2/exux/`. The table shows the header search paths in [config.mk](../../../../mkcore/config.mk) and the order of the static libraries. Place system libraries last.

| Application | Public header | Include flags | Static link order |
| --- | --- | --- | --- |
| `appcore` | [`<excu2.h>`](../../../../libex2/excu/excu2.h) | `$(EXCU_INCS)` | `libec2` |
| `appdemo` | [`<extk2.h>`](../../../../libex2/extk/extk2.h) | `$(EXTK_INCS)` | `libex2` |
| `appdemo2`, `apptetris`, `appcai` | [`<exux2.h>`](../../../../libex2/exux/exux2.h) | `$(EXUX_INCS)` | `libexux` → `libex2` |
| `appkodi`, `extkbldr` | [`<exbuilder.h>`](../../../../libex2/exux/exbuilder.h) | `$(EXUX_INCS)` | `libexux` → `libex2` |

```text
extk-1.2/
├── Makefile                 Full build and module build order
├── mkcore/
│   ├── config.mk            Toolchain, build configuration, and output paths
│   ├── depend.mk            Dependencies between .o and .d files
│   ├── cairo.mk             AppGl build and Cairo link flags for apps
│   └── renderer.mk          Renderer selection for apps that use libexux
├── libex2/
│   ├── Makefile             Console and UX target selection
│   ├── core.mk              Static libec2 library for console applications
│   ├── exgl.mk              Image codecs and EXGL SIMD options
│   ├── profile.mk           C++ and image codec configuration tracking
│   ├── target-ar/Makefile   Static libex2 library for UX applications
│   ├── target-so/Makefile   Shared libex2 library for UX applications
│   └── exux/Makefile        libexux widgets, text, and builder runtime
├── appdemo/Makefile         libex2 example
├── appdemo2/Makefile        libexux and libex2 example
├── apptetris/Makefile       Game included in the full X11 build
├── extkbldr/Makefile        Host screen editor built separately
├── out/                     Build output
└── pkg/                     Installation output
```

Each module Makefile sets `TOPDIR` before including `$(TOPDIR)/mkcore/config.mk`. Both `libex2/exux` and `libex2/target-ar` use `TOPDIR := ../..`. The Makefiles list the sources and compilation and link rules, then include `$(TOPDIR)/mkcore/depend.mk`.

## 2. Default build settings

Run these commands from `extk-1.2/` on Linux. Both `libex2` and `libexux` use EXGL. Install the following packages on Debian and Ubuntu.

```sh
sudo apt install build-essential pkg-config libx11-dev libpng-dev libjpeg-dev zlib1g-dev
```

For the default build, also install `libicu-dev` and `libfreetype-dev`. The full build with `CONF_CAIRO=y` includes `appdemo2` and requires `libcairo2-dev`. Start by building the X11 version of `libex2`.

```sh
make -j"$(nproc)" CONF_X11=y libex2
```

| Variable | When the environment and command line are omitted | Settings in this example |
| --- | --- | --- |
| `CONF_SDK` | Host Toolchain | Not specified. |
| `CONF_X11` | Framebuffer (`_fb0`) | Set `y` to select X11 (`_x11`). |
| `CONF_CAIRO` | `n` selects EXGL. `y` enables each app’s Cairo features. | The setting has no effect on `make libex2`. |
| `RELEASE_BUILD` | `all` build is debug (`out/dbg`). | Use defaults. |

GNU Make passes command-line variables to recursive builds. Setting `CONF_X11=y` at the top level selects X11 for both static and shared libraries. Use a separate shell for host builds to avoid inheriting SDK settings.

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

Each block sets `SDKTARGETSYSROOT`, the CPU options in `SDKFLAGS`, the tool prefix `CCPREFIX`, the compilers `CC` and `CXX`, and the architecture `ARCH`. For example, `MX8` selects the SDK’s compilers, headers, and libraries.

```makefile
CXX = $(CCPREFIX)g++ $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
CC = $(CCPREFIX)gcc $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
ARCH = aarch64
```

On Windows, run `make -C libex2 CONF_SDK=MSYS64` in an MSYS2 MINGW64 shell to build `libec2_win32_x64.a` and `libex2_win32_x64.a` in `out/dbg/`. This configuration builds only static libraries. See [Building appcore on Windows](appcore-04.md#2-building-on-windows) for the default targets and commands of the top-level `make CONF_SDK=MSYS64`.

When `CCPREFIX` is set, `AR := $(CCPREFIX)ar` selects the matching archiver. If `CONF_SDK` is empty and the environment specifies no compilers, GNU Make defaults to `cc` and `g++`.

### 3.2 Optimization flags from the SDK

```makefile
ifneq ($(SDKTARGETSYSROOT),)
CXX := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CXX))
CPP := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CPP))
CC := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CC))
endif
```

When `SDKTARGETSYSROOT` is set, the build omits both options from the compiler command. Each module’s Makefile then adds `-O0 -g -D_FORTIFY_SOURCE=0` for debug builds or `-O2 -D_FORTIFY_SOURCE=2` for release builds.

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

On Linux, `_x11` and `_fb0` identify the display backend, and `_x64` and `_a64` identify the architecture. The EXGL build of `appdemo` adds `_exgl` to the executable name and app build paths. The table shows the executable names under `out/dbg/` for an X11 debug build on x86-64.

| App and drawing option | Static link (default) | Shared link (`LINK_LIBEX2_AR=n`) |
| --- | --- | --- |
| `appdemo CONF_CAIRO=n` | `appdemo_x11_x64_exgl_a.bin` | `appdemo_x11_x64_exgl.bin` |
| `appdemo CONF_CAIRO=y` | `appdemo_x11_x64_a.bin` | `appdemo_x11_x64.bin` |
| `appdemo2` | `appdemo2_x11_x64_a.bin` | `appdemo2_x11_x64.bin` |

The `libex2/exux` Makefile sets `OBJDIR := $(TARGET)`. For an X11 debug build on x86-64, it stores the object files in `out/dbg/libexux_x11_x64/` and writes the static library to `out/dbg/libexux_x11_x64.a`.

Using an absolute `OUTDIR` keeps target names in the `.d` files consistent between direct builds and recursive builds from the top level.

The `release` target, `BUILD_VARIANT=release`, and `VARIANT=release` all set `RELEASE_BUILD=y` before the build computes output paths. Recursive builds inherit the setting. The separate `out/rel` and `out/dbg` directories let you switch configurations without cleaning. Both configurations share `PKGDIR`.

### 3.4 Why OBJDIR ends in `/_`

Both Makefiles look for sources in `../excu`, `../exgl`, and `../extk`. For example, the widget source path from either `libex2/target-ar` or `libex2/target-so` is `../extk/exwidget.cpp`. Both Makefiles append `/_` to `OBJDIR` so the `..` in the source path cancels only that extra directory.

```text
Path passed to compiler    out/dbg/libex2/target-ar_x11_x64/_/../extk/exwidget.o
Actual file location       out/dbg/libex2/target-ar_x11_x64/extk/exwidget.o
```

Without `/_`, objects in the static/shared library may be placed in the same directory because of `..`.

## 4. How depend.mk works

The `.d` file shows why make recompiles a source file that has not changed.

```makefile
ifneq ($(MAKECMDGOALS),clean)
DEPFILES := $(CSRCS:%.c=$(OBJDIR)/%.d)
DEPFILES += $(CCSRCS:%.cc=$(OBJDIR)/%.d)
DEPFILES += $(CXXSRCS:%.cpp=$(OBJDIR)/%.d)
DEPFLAGS = -MT$@ -MMD -MP -MF $(OBJDIR)/$*.d
$(addprefix $(OBJDIR)/,$(CXXSRCS:%.cpp=%.o)): $(TOPDIR)/mkcore/config.mk
$(DEPFILES):
-include $(wildcard $(DEPFILES))
endif
```

| Options or rules | Role |
| --- | --- |
| `-MT$@` | Record the actual `.o` path as the target in the `.d` file. |
| `-MMD` | Record dependencies during compilation, excluding files that the compiler treats as system headers. |
| `-MP` | Create an empty rule for each header. This lets make read an old `.d` file that still lists a deleted header. Compilation still fails if the source includes the missing header. |
| `-MF $(OBJDIR)/$*.d` | Creates a dependency file next to the object. |
| `$(addprefix …)` | Rebuild objects compiled from `.cpp` files when `mkcore/config.mk` changes. |
| `-include $(wildcard …)` | Read only existing `.d` files. Skip this step when `clean` is the only target. |

[libex2/target-ar/Makefile](../../../../libex2/target-ar/Makefile)'s compilation rules are as follows.

```makefile
$(OBJDIR)/%.o: %.cpp
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@
```

After the first build, check the header list and the next build plan with these commands.

```sh
head -n 8 out/dbg/libex2/target-ar_x11_x64/extk/exwidget.d
make -n CONF_X11=y libex2
```

Keep the output of the X11 debug build and run the three commands below in order. The first command shows the build plan with no changes. The next two use `-W` to simulate a change to the specified file without modifying its timestamp. With `-n`, make prints the commands that would recompile the affected sources.

```sh
make -C libex2/target-ar CONF_X11=y -n \
    -o check-cxx-profile -o exgl-check-mode
make -C libex2/target-ar CONF_X11=y -n \
    -o check-cxx-profile -o exgl-check-mode -W ../extk/exwidget.h
make -C libex2/target-ar CONF_X11=y -n \
    -o check-cxx-profile -o exgl-check-mode -W ../../mkcore/config.mk
```

Use the same compiler options as in the previous build. With `-n`, make skips the shell commands that check for changes to the [C++ settings](../../../../libex2/profile.mk) and the [EXGL settings](../../../../libex2/exgl.mk). As a result, make may print compilation commands for all files. The two `-o` options skip those checks for this comparison only.

![The build recompiles no files with no changes, 10 after a simulated change to exwidget.h, and all 41 after a simulated change to config.mk.](img/libex2-06-01-dependencies.svg)

On December 29, 2026, we built the X11 debug static library on x86-64 Linux and counted only compilation commands containing `-c`. We excluded the archive update. Of the 41 C++ sources, 10 include `exwidget.h` directly or indirectly. [depend.mk](../../../../mkcore/depend.mk) makes `config.mk` a prerequisite for all C++ objects. On December 21, 2026, 11 of 31 sources included `exwidget.h` in the same host configuration. The number of files to recompile changes as sources and header dependencies change.

> In a separate undated measurement with 28 core sources, `make -n` predicted five recompilations after an update to a FreeType header. The result depends on which header changed and on the build environment.

## 5. Step 1. Running make at the top level

The [top-level Makefile](../../../../Makefile) builds `libex2`, `libexux`, and the EXGL version of `appdemo` by default. The diagram shows the full build order for `make CONF_X11=y CONF_CAIRO=y`.

![Once both libex2 libraries are ready, appdemo and libexux can build in parallel. The full build starts appdemo2 and apptetris after libexux finishes.](img/libex2-06-02-targets.svg)

```makefile
CONF_CAIRO ?= n
SUBGOALS := $(or $(filter all clean release install,$(MAKECMDGOALS)),all)
CLEAN_ONLY := $(if $(filter-out clean,$(SUBGOALS)),,y)
SUBDIRS := libex2 libexux appdemo
ifneq ($(filter y,$(CONF_CAIRO) $(CLEAN_ONLY)),)
SUBDIRS += appdemo2 $(if $(filter y,$(CONF_X11)),apptetris)
endif
all clean release install: $(SUBDIRS)
libex2: private LIB_OPTIONS := LIB_TARGETS=libex2
libexux: libex2
```

The top-level `libex2` target passes `LIB_TARGETS=libex2` to [libex2/Makefile](../../../../libex2/Makefile) to select the GUI library alone. On Linux, `target-ar` and `target-so` create the static and shared libraries. With `-j`, these builds can run in parallel. In a full build, `appdemo` and `libexux` wait for both libraries. If you request only an app, its Makefile builds the files needed for linking.

The top-level Makefile uses `$(patsubst libexux,libex2/exux,$@)` to select the build directory. The `libexux` target runs [libex2/exux/Makefile](../../../../libex2/exux/Makefile). To build just the static widget library and its dependencies, run `make -C libex2/exux CONF_X11=y target-ar` from `extk-1.2/`.

[appdemo](../../../../appdemo/Makefile) includes [cairo.mk](../../../../mkcore/cairo.mk), compiles [appgl.cpp](../../../../appcommon/appgl.cpp), and links Cairo only when `CONF_CAIRO=y`. Apps that use `libexux`, including [appdemo2](../../../../appdemo2/Makefile) and [apptetris](../../../../apptetris/Makefile), check the setting in [renderer.mk](../../../../mkcore/renderer.mk). With `n`, the apps have no direct link to Cairo. With `y`, `appdemo2` draws its screens with Cairo, and `apptetris` uses Cairo for the board background and grid. Shared widgets use EXGL in both configurations.

| Command from `extk-1.2/` | Build scope |
| --- | --- |
| `make -C libex2 CONF_X11=y` | Build `libec2` for console and `libex2` for X11 together. |
| `make libec2` | Creates only static libraries for the console without renderer. |
| `make CONF_X11=y libex2` | Build the static and shared versions of `libex2` with EXGL. |
| `make CONF_X11=y libexux` | Build `libex2` first, then the static and shared versions of `libexux` from `libex2/exux/`. |
| `make CONF_X11=y appdemo` | The app only prepares `libex2` to link to. The default is static linking, and `LINK_LIBEX2_AR=n` is a shared link. |
| `make CONF_X11=y CONF_CAIRO=y appdemo` | Build the Cairo version of `appdemo` with the same `libex2`. |
| `make -C appdemo CONF_X11=y both` | Build the Cairo and EXGL versions of `appdemo` in sequence. |
| `make CONF_X11=y CONF_CAIRO=y` | Build `libex2`, `libexux`, the Cairo version of `appdemo`, `appdemo2`, and `apptetris`. |
| `make CONF_X11=n CONF_CAIRO=y` | Build both libraries and both demos for the framebuffer. |
| `make CONF_X11=y appdemo2` | Build `appdemo2` with static `libexux` and `libex2` by default, or both shared libraries with `LINK_LIBEX2_AR=n`. |
| `make CONF_X11=y apptetris` | By default, the standalone build uses both static libraries and EXGL. |
| `make CONF_CAIRO=n CONF_X11=y appdemo2 apptetris` | Build both apps with EXGL. The standalone `appdemo2` build defaults to `y`. |
| `make CONF_X11=y extkbldr` | Builds the host editor separately. Not included in the top-level `all` and `install`. |

In a full build, make builds `libexux` before `appdemo2` and `apptetris`. This order prevents the modules from building the same library concurrently, even when each module’s Makefile checks for library updates independently.

When you request only `make CONF_X11=y appdemo2`, [appdemo2/Makefile](../../../../appdemo2/Makefile) requests `target-ar` or `target-so` according to `LINK_LIBEX2_AR`. With `make CONF_X11=y libex2 appdemo2`, the top-level Makefile builds `libex2` first. If you also request `libexux`, `appdemo2` waits for the `libexux` build to finish.

## 6. Step 2. Building the static libex2 library (target-ar)

### Compiler options

| Option | Source | Meaning |
| --- | --- | --- |
| `-MT… -MMD -MP -MF ….d` | depend.mk | Create dependency files |
| `-Wall` | Makefile | Warning |
| `-O0 -g -D_FORTIFY_SOURCE=0` | Makefile (debug) | No optimizations, debug information |
| `-D_DEBUG -DDPRINT` | Makefile | Enable debug code and log output (`dprint`). `exconfig.h` sees `_DEBUG` and defines `DEBUG` |
| `-DCONF_X11` | Makefile (`CONF_X11=y`) | X11 code path (`ExApp::initX11`, `showWindow`, X11 implementation, etc.) |
| `-DLIBEX2 -DGTK3_CFLAGS -DLINUX -DWL_EGL_PLATFORM` | Makefile | Library build display and platform definition |
| `-I/usr/include/X11` | Makefile (`-I$(SDKTARGETSYSROOT)/usr/include/...`) | sysroot points to host `/usr/include` because it is empty |
| `$(EXTK_INCS)` | mkcore/config.mk | Header search paths for `libex2/excu`, `libex2/exgl`, and `libex2/extk` |
| `-I/usr/include/libpng16` | Makefile | Search path for the host libpng headers |
| `-std=c++17` | Makefile | C++17 |

The actual compilation commands and variables can be identified as follows: `-nB` prints the command assuming that all targets are subject to update, and `-p` also prints the variables and rules for make.

```sh
make -nB CONF_X11=y libex2
make -C libex2/target-ar -pn CONF_X11=y |
    grep -E '^(CXX|OBJDIR|OUTDIR|PKGDIR|TARGET) (:=|=)'
```

### Creating the archive

The following rule archives all current object files in a temporary file and replaces `libex2_x11_x64.a` with it.

```makefile
$(TARGET): $(COBJS) $(CXXOBJS) ../extk/extk2.h Makefile
	$(RM) $@.tmp
	$(AR) rcs $@.tmp $(filter %.o,$^)
	mv -f $@.tmp $@
```

`$^` lists all prerequisites, and `filter` selects only the object files. Running this rule ensures that the archive no longer contains objects excluded from the build. If make misses a change because you deleted only a source file, clean and rebuild that configuration.

## 7. Step 3. Building the shared libex2 library (target-so)

`libex2/target-so/Makefile` compiles the same sources separately with `-fPIC`, placing the objects in `out/dbg/libex2/target-so_x11_x64/`. The linker uses `-shared` to create `out/dbg/libex2_x11_x64.so`.

```makefile
CFLAGS = $(DFLAG) $(INCS) $(CPPFLAGS) -fPIC
SDFLAGS = $(LIBS) -shared
CXXFLAGS = $(CFLAGS) -std=c++17

$(TARGET): $(COBJS) $(CXXOBJS) ../extk/extk2.h Makefile
	$(CXX) $(filter %.o,$^) $(SDFLAGS) -o $@
```

With `CONF_X11=y`, the [shared library Makefile](../../../../libex2/target-so/Makefile) adds `-lX11` to `LIBS`. The command below shows the dependency on `libX11.so.6`. The X11 build of `appdemo` also specifies `-lX11` for both [static and shared linking](appdemo-01.md#static-and-shared-linking).

```sh
readelf -d out/dbg/libex2_x11_x64.so | grep libX11
```

## 8. Build outputs and additional targets

| Results of `make CONF_X11=y libex2` | Location |
| --- | --- |
| Static Library | `out/dbg/libex2_x11_x64.a` |
| Shared Library | `out/dbg/libex2_x11_x64.so` |
| Static build `.o` and `.d` | `out/dbg/libex2/target-ar_x11_x64/` |
| Shared build `.o` and `.d` files | `out/dbg/libex2/target-so_x11_x64/` |

To install `libec2` for console and `libex2` for UX together in a release configuration, run the following command on `extk-1.2/` on Linux:

```sh
make -C libex2 CONF_X11=y RELEASE_BUILD=y install
```

`core.mk` copies `libec2_linux_x64.a`. The `target-ar` and `target-so` rules run `strip -d` on the GUI libraries in `out/rel/` before copying them. All three files go to `pkg/bin_x11_x64/`. Add `LIB_TARGETS=libex2` to the command above to install only the two GUI libraries.

| Command | Application Scope |
| --- | --- |
| `make CONF_X11=y RELEASE_BUILD=y libex2` | Build two libraries in `out/rel/`. This command itself does not call `strip`. |
| `make CONF_X11=y CONF_CAIRO=y release` | Build the entire X11 configuration as a release and run `strip` for each module. |
| `make CONF_X11=y CONF_CAIRO=y RELEASE_BUILD=y install` | Copy the entire X11 release configuration according to the module-specific installation rules. `install` alone does not select the release. |
| `make CONF_X11=y clean` | Clean the X11 debug build, including both versions of `appdemo`, `appdemo2`, and `apptetris`. Add `RELEASE_BUILD=y` to the release cleanup. |

The top-level Makefile has no separate `strip` target. To use a different installation directory, set it on the command line, for example with `PKGDIR="$PWD/pkg/release-x11"`.

## 9. Comparing build configurations

With the i.MX8 SDK installed, open a separate Linux shell and change to `extk-1.2/` to cross-compile for the framebuffer.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make -j"$(nproc)" CONF_SDK=MX8 CONF_X11=n libex2
file out/dbg/libex2_fb0_a64.so
```

If you specify `CONF_X11=n`, the `-DCONF_X11` and X11 header paths are missing from the compilation options for both libraries. `CONF_SDK=MX8` selects `ARCH=aarch64` and `MACH=_a64`, and the two Makefiles add `-DSTDCPP_EABI`. The development header and library for the board must be in the sysroot of the SDK.

Check the output of `file` to verify that the shared library targets AArch64. See [Framebuffer build for i.MX8](appdemo-01.md#building-for-the-imx8-framebuffer) to build the app with the same settings.

## 10. Pitfalls

| What to check | How to Check |
| --- | --- |
| SDK and Architecture | If `CONF_SDK` is misspelled, you can use the environment or host tools without applying the SDK rules. Check the compiler and `--sysroot` with `make -nB`, check the architecture of the shared library with `file`. |
| Output path conflicts | `MX8`, `MX9`, `RPI4`, and `RPI5` all use `_a64`. Set a separate `OUTDIR` for each SDK or set of compiler options. When you set `OUTDIR` explicitly, the build does not append `dbg` or `rel` automatically. |
| Public types | When the layout of a public type changes, rebuild the affected libraries and apps with the same headers and settings. |
| Logs in Release | `libex2` also retains `-D_DEBUG -DDPRINT` in its release. `libexux` and `appdemo2` only add these two options in the debug configuration. |

## Wrapping up

Use `make -nB` to inspect the compiler and output paths. Use `make -n -W` to see which source files make would recompile after a header change. The same checks help verify the build settings when adding an app or switching target boards.

This concludes the libex2 series. The next three articles explore appdemo, an example built using only `libex2`. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/mkcore/`,`Makefile`,`libex2/target-ar/Makefile`,`libex2/target-so/Makefile`)
- [[libex2-01] libex2 API reference (extk 1.2)](libex2-01.md)
- [[appdemo-01] Using the appdemo example (extk 1.2)](appdemo-01.md)
- License: MPL-2.0
