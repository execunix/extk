#
# Copyleft 2007 C.H Park <execunix@gmail.com>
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

SUBDIRS := libex2 libextk appdemo appdemo2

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
all clean release install: $(SUBDIRS) $(if $(filter y,$(CONF_X11)),apptetris)
endif

SUBGOALS := $(or $(filter all clean release install,$(MAKECMDGOALS)),all)

# A GUI prerequisite only needs libex2. The libec2 target below owns the
# console archive, including when appcore and a GUI are built in parallel.
libex2: private LIB_OPTIONS := LIB_TARGETS=libex2
$(SUBDIRS) apptetris appkodi appcai:
	$(MAKE) -C $@ $(SUBGOALS) $(LIB_OPTIONS) $(if $(OUTDIR),OUTDIR="$(abspath $(OUTDIR))") $(if $(PKGDIR),PKGDIR="$(abspath $(PKGDIR))")

# Optional headless static library. Never pull a renderer into this build.
BUILD_OPTIONS := $(if $(filter release,$(SUBGOALS)),RELEASE_BUILD=y) $(if $(OUTDIR),OUTDIR="$(abspath $(OUTDIR))")
libec2:
	$(MAKE) -C libex2 -f core.mk all $(BUILD_OPTIONS)

test-core: libec2
	$(MAKE) -C libex2 -f core.mk test $(BUILD_OPTIONS)

appcore: libec2
	$(MAKE) -C appcore all CORE_BUILT=y $(BUILD_OPTIONS)

test-appcore test-appcore-full: appcore
	$(MAKE) -C appcore $(subst -appcore,,$@) CORE_BUILT=y $(BUILD_OPTIONS)

libextk: libex2

ifeq ($(CONF_SDK),MSYS64)
ifneq ($(filter libex2,$(MAKECMDGOALS)),)
appcai: libex2
endif
else
# A standalone application prepares its own link inputs. In a workspace build
# wait for any requested libraries before recursive make checks them again.
REQUESTED := $(or $(MAKECMDGOALS),all)
ifneq ($(filter all clean release install,$(REQUESTED)),)
REQUESTED += $(SUBDIRS) $(if $(filter y,$(CONF_X11)),apptetris)
endif
CAIRO_APPS := $(filter appdemo2 apptetris appkodi appcai extkbldr,$(REQUESTED))
ifneq ($(filter libex2 libextk,$(REQUESTED))$(CAIRO_APPS),)
appdemo: libex2
endif
ifneq ($(CAIRO_APPS),)
ifneq ($(filter libextk,$(REQUESTED)),)
$(CAIRO_APPS) cairo-y cairo-n: libextk
else ifneq ($(filter libex2 appdemo,$(REQUESTED)),)
$(CAIRO_APPS) cairo-y cairo-n: libex2
endif

# Parallel applications may request the same Cairo archive even when the
# workspace builds EXGL. The desktop tools default to X11, the others to fb0.
ifeq ($(filter clean,$(SUBGOALS)),)
DESKTOP := $(filter apptetris appcai extkbldr,$(CAIRO_APPS))
X11_APPS := $(if $(CONF_X11),$(if $(filter y,$(CONF_X11)),$(CAIRO_APPS)),$(DESKTOP))
FB_APPS := $(filter-out $(X11_APPS),$(CAIRO_APPS))
ifneq ($(filter libextk,$(REQUESTED)),)
ifneq ($(RENDERER),exgl)
# The workspace already builds Cairo for the selected display.
ifeq ($(CONF_X11),y)
X11_APPS :=
else
FB_APPS :=
endif
endif
endif
ifneq ($(word 2,$(X11_APPS)),)
$(X11_APPS): cairo-y
endif
ifneq ($(word 2,$(FB_APPS)),)
$(FB_APPS): cairo-n
endif
.PHONY: cairo-y cairo-n
cairo-y cairo-n:
	$(MAKE) -C libextk target-ar RENDERER=cairo CONF_X11=$(@:cairo-%=%) $(BUILD_OPTIONS)
endif
endif
endif

# The editor is an optional host tool. Keep it out of device builds and installs.
extkbldr:
	$(MAKE) -C extkbldr $(if $(filter release,$(SUBGOALS)),release,all) $(if $(OUTDIR),OUTDIR="$(abspath $(OUTDIR))")

.PHONY: all clean release install libec2 test-core appcore test-appcore test-appcore-full \
        extkbldr apptetris appkodi appcai $(SUBDIRS)
