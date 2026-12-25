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

# Keep the headless game opt-in on device builds.
all clean release install: $(SUBDIRS) $(if $(filter y,$(CONF_X11)),apptetris)

SUBGOALS := $(or $(filter all clean release install,$(MAKECMDGOALS)),all)

$(SUBDIRS) apptetris appkodi:
	$(MAKE) -C $@ $(SUBGOALS) $(if $(OUTDIR),OUTDIR="$(abspath $(OUTDIR))") $(if $(PKGDIR),PKGDIR="$(abspath $(PKGDIR))")

appdemo: libex2

# Standalone app builds request just the selected static/shared pair.
# Order recursive freshness checks in workspace builds.
libextk: libex2
ifneq ($(MAKECMDGOALS),appdemo2)
appdemo2: libextk
endif

ifneq ($(MAKECMDGOALS),apptetris)
apptetris: libextk
endif

# The media center example is opt-in. Without CONF_X11=y it only renders snapshots.
ifneq ($(MAKECMDGOALS),appkodi)
appkodi: libextk
endif

# The editor is an optional host tool. Keep it out of device builds and installs.
extkbldr:
	$(MAKE) -C extkbldr $(if $(filter release,$(SUBGOALS)),release,all) $(if $(OUTDIR),OUTDIR="$(abspath $(OUTDIR))")

.PHONY: all clean release install extkbldr apptetris appkodi $(SUBDIRS)
