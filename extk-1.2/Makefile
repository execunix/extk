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

SUBDIRS := libex2 appdemo appdemo2

#############################################################################
# Targets start here

all clean release install: $(SUBDIRS)

SUBGOALS := $(or $(filter all clean release install,$(MAKECMDGOALS)),all)

$(SUBDIRS):
	$(MAKE) -C $@ $(SUBGOALS) $(if $(OUTDIR),OUTDIR="$(abspath $(OUTDIR))") $(if $(PKGDIR),PKGDIR="$(abspath $(PKGDIR))")

appdemo: libex2

# Standalone appdemo2 builds select their own libex2 variant.
ifneq ($(MAKECMDGOALS),appdemo2)
appdemo2: libex2
endif

.PHONY: all clean release install $(SUBDIRS)
