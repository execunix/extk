#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

#############################################################################
# Tool Chain

# Should be setup first the toolchain.
# . /opt/fsl-imx-xwayland/5.15-kirkstone/environment-setup-cortexa9t2hf-neon-poky-linux-gnueabi
# . /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux

#############################################################################
# Make options

# make RELEASE_BUILD=y -j$(nproc)
# make CONF_X11=y -j$(nproc)

CONF_CAIRO ?= n
SUBGOALS := $(or $(filter all clean release install,$(MAKECMDGOALS)),all)
# A standalone clean covers both configurations. Keep the requested build set for clean all.
CLEAN_ONLY := $(if $(filter-out clean,$(SUBGOALS)),,y)
SUBDIRS := libex2 libexux appdemo
ifneq ($(filter y,$(CONF_CAIRO) $(CLEAN_ONLY)),)
SUBDIRS += appdemo2 $(if $(filter y,$(CONF_X11)),apptetris)
endif

#############################################################################
# Targets start here

ifeq ($(CONF_SDK),MSYS64)
# The native Windows GUI builds have separate win32.mk files.
all release: appcore

install: appcore
	$(MAKE) -C appcore install CORE_BUILT=y $(BUILD_OPTIONS) $(if $(PKGDIR),PKGDIR="$(abspath $(PKGDIR))")

clean:
	$(MAKE) -C appcore clean $(BUILD_OPTIONS)
	$(MAKE) -C libex2 -f core.mk clean $(BUILD_OPTIONS)
else
# Keep the headless game opt-in on device builds.
all clean release install: $(SUBDIRS)
ifeq ($(CONF_CAIRO),y)
ifneq ($(filter install,$(SUBGOALS)),)
# Both apps install the same NanumGothic fonts and S01051.PNG.
appdemo2: | appdemo
endif
endif
endif

ifeq ($(CLEAN_ONLY),y)
appdemo: private SUBGOALS += both
endif

# A GUI prerequisite only needs libex2. The libec2 target below owns the
# console archive, including when appcore and a GUI are built in parallel.
libex2: private LIB_OPTIONS := LIB_TARGETS=libex2
libex2 libexux appdemo appdemo2 apptetris appkodi appcai:
	$(MAKE) -C $(patsubst libexux,libex2/exux,$@) $(SUBGOALS) $(LIB_OPTIONS) $(if $(OUTDIR),OUTDIR="$(abspath $(OUTDIR))") $(if $(PKGDIR),PKGDIR="$(abspath $(PKGDIR))")

# Optional headless static library. Never pull a renderer into this build.
BUILD_OPTIONS := $(if $(filter release,$(SUBGOALS)),RELEASE_BUILD=y) $(if $(OUTDIR),OUTDIR="$(abspath $(OUTDIR))")
libec2:
	$(MAKE) -C libex2 -f core.mk all $(BUILD_OPTIONS)

sdk-core:
	python3 libex2/core_sdk.py --output "$(or $(OUTDIR),pkg/sdk)/libec2.zip"

test-core: libec2
	$(MAKE) -C libex2 -f core.mk test $(BUILD_OPTIONS)

appcore: libec2
	$(MAKE) -C appcore all CORE_BUILT=y $(BUILD_OPTIONS)

test-appcore test-appcore-full: appcore
	$(MAKE) -C appcore $(subst -appcore,,$@) CORE_BUILT=y $(BUILD_OPTIONS)

libexux: libex2

ifeq ($(CONF_SDK),MSYS64)
ifneq ($(filter libex2,$(MAKECMDGOALS)),)
appcai: libex2
endif
else
# A standalone application prepares its own link inputs. In a workspace build
# wait for any requested libraries before recursive make checks them again.
REQUESTED := $(or $(MAKECMDGOALS),all)
ifneq ($(filter all clean release install,$(REQUESTED)),)
REQUESTED += $(SUBDIRS)
endif

WIDGET_APPS := $(filter appdemo2 apptetris appkodi appcai extkbldr,$(REQUESTED))

# Validate the app drawing option before any install or clean recipe runs.
ifneq ($(filter appdemo,$(REQUESTED))$(WIDGET_APPS),)
ifneq ($(CONF_CAIRO),n)
ifneq ($(CONF_CAIRO),y)
$(error CONF_CAIRO must be y or n)
endif
endif
endif

ifneq ($(filter libex2 libexux,$(REQUESTED))$(WIDGET_APPS),)
appdemo: libex2
endif
ifneq ($(WIDGET_APPS),)
ifneq ($(filter libexux,$(REQUESTED)),)
$(WIDGET_APPS) widgets-y widgets-n: libexux
else ifneq ($(filter libex2 appdemo,$(REQUESTED)),)
$(WIDGET_APPS) widgets-y widgets-n: libex2
endif

# Parallel applications may request the same widget archive. The desktop tools default to X11, the others to fb0.
ifeq ($(filter clean,$(SUBGOALS)),)
DESKTOP := $(filter apptetris appcai extkbldr,$(WIDGET_APPS))
X11_APPS := $(if $(CONF_X11),$(if $(filter y,$(CONF_X11)),$(WIDGET_APPS)),$(DESKTOP))
FB_APPS := $(filter-out $(X11_APPS),$(WIDGET_APPS))
ifneq ($(filter libexux,$(REQUESTED)),)
# The workspace already builds widgets for the selected display.
ifeq ($(CONF_X11),y)
X11_APPS :=
else
FB_APPS :=
endif
endif
ifneq ($(word 2,$(X11_APPS)),)
$(X11_APPS): widgets-y
endif
ifneq ($(word 2,$(FB_APPS)),)
$(FB_APPS): widgets-n
endif
.PHONY: widgets-y widgets-n
widgets-y widgets-n:
	$(MAKE) -C libex2/exux target-ar CONF_X11=$(@:widgets-%=%) $(BUILD_OPTIONS)
endif
endif
endif

# The editor is an optional host tool. Keep it out of device builds and installs.
extkbldr:
	$(MAKE) -C extkbldr $(if $(filter release,$(SUBGOALS)),release,all) $(if $(OUTDIR),OUTDIR="$(abspath $(OUTDIR))")

.PHONY: all clean release install libec2 sdk-core test-core appcore test-appcore test-appcore-full \
        extkbldr apptetris appkodi appcai appdemo2 appdemo $(SUBDIRS)
