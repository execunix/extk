#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

# Keep console, basic GUI and extended GUI header searches separate.
EXCU_INCS = -I$(TOPDIR)/libex2/excu
EXTK_INCS = $(EXCU_INCS) -I$(TOPDIR)/libex2/exgl -I$(TOPDIR)/libex2/extk
EXUX_INCS = $(EXTK_INCS) -I$(TOPDIR)/libex2/exux

# Overridden by command line, e.g., make CONF_SDK=MX8 -j$(nproc)

#############################################################################
# Yocto SDK Configuration

ifeq ($(CONF_SDK), MX6)
SDKTARGETSYSROOT = /opt/fsl-imx-xwayland/5.15-kirkstone/sysroots/cortexa9t2hf-neon-poky-linux-gnueabi
SDKFLAGS = -mthumb -mfpu=neon -mfloat-abi=hard -mcpu=cortex-a9 -fstack-protector-strong -Wformat -Wformat-security -Werror=format-security
CCPREFIX = /opt/fsl-imx-xwayland/5.15-kirkstone/sysroots/x86_64-pokysdk-linux/usr/bin/arm-poky-linux-gnueabi/arm-poky-linux-gnueabi-
CXX = $(CCPREFIX)g++ $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
CC = $(CCPREFIX)gcc $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
ARCH = arm
endif

ifeq ($(CONF_SDK), MX8)
SDKTARGETSYSROOT = /opt/fslc-xwayland/3.3/sysroots/cortexa53-crypto-fslc-linux
SDKFLAGS = -mcpu=cortex-a53 -march=armv8-a+crc+crypto -fstack-protector-strong -Wformat -Wformat-security -Werror=format-security
CCPREFIX = /opt/fslc-xwayland/3.3/sysroots/x86_64-fslcsdk-linux/usr/bin/aarch64-fslc-linux/aarch64-fslc-linux-
CXX = $(CCPREFIX)g++ $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
CC = $(CCPREFIX)gcc $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
ARCH = aarch64
endif

ifeq ($(CONF_SDK), MX9)
SDKTARGETSYSROOT = /opt/fsl-imx-xwayland/6.12-walnascar/sysroots/armv8a-poky-linux
SDKFLAGS = -march=armv8-a+crc+crypto -mbranch-protection=standard -fstack-protector-strong -Wformat -Wformat-security -Werror=format-security
CCPREFIX = /opt/fsl-imx-xwayland/6.12-walnascar/sysroots/x86_64-pokysdk-linux/usr/bin/aarch64-poky-linux/aarch64-poky-linux-
CXX = $(CCPREFIX)g++ $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
CC = $(CCPREFIX)gcc $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
ARCH = arm64
endif

ifeq ($(CONF_SDK), ZYNQ)
SDKTARGETSYSROOT = /opt/petalinux/2019.2/sysroots/cortexa9t2hf-neon-xilinx-linux-gnueabi
SDKFLAGS = -march=armv7-a -mthumb -mfpu=neon -mfloat-abi=hard -mcpu=cortex-a9
CCPREFIX = /opt/petalinux/2019.2/sysroots/x86_64-petalinux-linux/usr/bin/arm-xilinx-linux-gnueabi/arm-xilinx-linux-gnueabi-
CXX = $(CCPREFIX)g++ $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
CC = $(CCPREFIX)gcc $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
ARCH = arm
endif

ifeq ($(CONF_SDK), RPI4)
SDKTARGETSYSROOT = /mnt/rpi4
SDKFLAGS = -mcpu=cortex-a72+crc+crypto -Wformat -Wformat-security -Werror=format-security
CCPREFIX = aarch64-linux-gnu-
CXX = $(CCPREFIX)g++ $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
CC = $(CCPREFIX)gcc $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
ARCH = aarch64
endif

ifeq ($(CONF_SDK), RPI5)
SDKTARGETSYSROOT = /mnt/rpi5
SDKFLAGS = -mcpu=cortex-a76+crc+crypto -Wformat -Wformat-security -Werror=format-security
CCPREFIX = aarch64-linux-gnu-
CXX = $(CCPREFIX)g++ $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
CC = $(CCPREFIX)gcc $(SDKFLAGS) --sysroot=$(SDKTARGETSYSROOT)
ARCH = aarch64
endif

#############################################################################
# Native Windows build with MSYS2 GNU Make and MinGW-w64 (POSIX threads).
# /mingw64 is relative to the MSYS2 installation that provides make.
ifeq ($(CONF_SDK), MSYS64)
CCPREFIX := /mingw64/bin/
CXX = $(CCPREFIX)g++
CC = $(CCPREFIX)gcc
CPP = $(CCPREFIX)cpp
PKG_CONFIG = $(CCPREFIX)pkg-config
ARCH := x86_64
export PATH := /mingw64/bin:/usr/bin:$(PATH)
endif

ifneq ($(CCPREFIX),)
AR := $(CCPREFIX)ar
endif

ifneq ($(SDKTARGETSYSROOT),)
CXX := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CXX))
CPP := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CPP))
CC := $(filter-out -O2 -D_FORTIFY_SOURCE=2,$(CC))
endif

# $(info CC = $(CC))

ARCH ?= $(shell uname -m)
ifeq ($(CONF_SDK), MSYS64)
CONF := _win32
else
CONF := $(if $(filter y,$(CONF_X11)),_x11,_fb0)
endif
ifeq ($(if $(filter aarch64 arm64,$(ARCH)),y,), y)
MACH := _a64
else ifeq ($(if $(filter armv7l arm,$(ARCH)),y,), y)
MACH := _arm
else ifeq ($(ARCH), x86_64)
MACH := _x64
else ifeq ($(ARCH), i686)
MACH := _x86
else
MACH := _$(ARCH)
endif

# Select the variant before deriving object paths and compiler flags.
# Recursive builds that request "all" must inherit a parent "release" goal.
ifneq ($(filter release,$(MAKECMDGOALS) $(BUILD_VARIANT) $(VARIANT)),)
override RELEASE_BUILD := y
export RELEASE_BUILD
# Do not let a conflicting command-line value override the export in submakes.
MAKEOVERRIDES := $(filter-out RELEASE_BUILD=%,$(MAKEOVERRIDES))
endif

SRCDIR := $(shell pwd)
OUTDIR ?= $(TOPDIR)/out/$(if $(filter y,$(RELEASE_BUILD)),rel,dbg)
# Keep the -MT target in each .d file identical for direct and recursive builds.
override OUTDIR := $(abspath $(OUTDIR))
TGTDIR := $(shell realpath --relative-to=$(TOPDIR) $(SRCDIR))
OBJDIR := $(OUTDIR)/$(TGTDIR)$(CONF)$(MACH)
PKGDIR := $(TOPDIR)/pkg/bin$(CONF)$(MACH)

# $(info TGTDIR = $(TGTDIR))

# Compare before declaring a rule so unchanged stamps also work with make -q.
# Pass the name of a simply expanded variable to avoid reinterpreting flags.
define exRecord
ifneq ($(shell printf '%s\n' '$(subst ','"'"',$($(2)))' | cmp -s - '$(1)' || echo changed),)
.PHONY: $(1)
endif
$(1):
	@mkdir -p $$(@D)
	@printf '%s\n' '$$(subst ','"'"',$$($(2)))' > $$@.tmp
	@mv -f $$@.tmp $$@
endef
