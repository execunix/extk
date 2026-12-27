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

# A directory build produces both libraries. The workspace can request just
# the UX build without introducing a console dependency for GUI applications.
LIB_TARGETS := libec2 libex2
SUBDIRS := target-ar
ifneq ($(CONF_SDK),MSYS64)
SUBDIRS += target-so
endif
RENDERER ?= exgl
SUBGOALS := $(or $(filter all clean release install,$(MAKECMDGOALS)),all)
DIR_OPTIONS := $(if $(OUTDIR),OUTDIR="$(abspath $(OUTDIR))") $(if $(PKGDIR),PKGDIR="$(abspath $(PKGDIR))")

#############################################################################
# Targets start here

all clean release install: $(LIB_TARGETS)

# The console archive has no display backend or renderer variants.
libec2:
	$(MAKE) -f core.mk $(SUBGOALS) $(DIR_OPTIONS)

libex2: $(SUBDIRS)

$(SUBDIRS):
ifeq ($(RENDERER),both)
	$(MAKE) -C $@ $(SUBGOALS) RENDERER=cairo $(DIR_OPTIONS)
	$(MAKE) -C $@ $(SUBGOALS) RENDERER=exgl $(DIR_OPTIONS)
else
	$(MAKE) -C $@ $(SUBGOALS) RENDERER=$(RENDERER) $(DIR_OPTIONS)
endif

.PHONY: all clean release install libec2 libex2 $(SUBDIRS)
