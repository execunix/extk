#
# Copyleft 2026 C.H Park <execunix@gmail.com>
#

#############################################################################
# Tool Chain
TOPDIR := ..
include $(TOPDIR)/mkcore/config.mk

# Should be setup first the toolchain.
# . /opt/fsl-imx-xwayland/5.15-kirkstone/environment-setup-cortexa9t2hf-neon-poky-linux-gnueabi
# . /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux

#############################################################################
# Make options

# make RELEASE_BUILD=y -j$(nproc)
# make CONF_X11=y -j$(nproc)

OBJDIR := $(OUTDIR)/$(TGTDIR)$(CONF)$(MACH)
TARGET := $(OUTDIR)/libextk$(CONF)$(MACH).a

DFLAG += -Wall
ifeq ($(RELEASE_BUILD), y)
DFLAG += -O2 -D_FORTIFY_SOURCE=2 -D_DEBUG -DDPRINT
else
DFLAG += -O0 -g -D_FORTIFY_SOURCE=0 -D_DEBUG -DDPRINT
endif
DFLAG += $(if $(filter _a64 _arm,$(MACH)),-DSTDCPP_EABI,)
ifeq ($(CONF_X11), y)
DFLAG += -DCONF_X11
endif
DFLAG += -DLIBET

CXXSRCS += $(sort $(wildcard *.cpp))

CXXOBJS = $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))

INCS += -I. -I../libex2
ifeq ($(CONF_X11), y)
INCS += -I$(SDKTARGETSYSROOT)/usr/include/X11
endif

STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS)
CXXFLAGS = $(CFLAGS) -std=c++17

#############################################################################
# Targets start here

all: $(TARGET)

$(OBJDIR)/%.o: %.cpp
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(CXXOBJS)
	$(AR) rcs $@ $?

strip: all
	$(STRIP) -d $(TARGET)

clean:
	rm -fr $(OBJDIR)
	rm -f *.o *.err $(TARGET)

release: all strip

install: all strip
	@mkdir -p $(PKGDIR)
	-cp -v $(TARGET) $(PKGDIR)/

# Native X11 checks. test-x11-present samples pixels during and after a frame
# upload; test-x11-queued checks that events Xlib already read off the socket
# are handled before the loop blocks. Run on an unobscured X display (for
# example a private Xvfb server).
ifeq ($(CONF_X11), y)
X11_PRESENT_TEST := $(OBJDIR)/test-x11/present_test
X11_QUEUED_TEST := $(OBJDIR)/test-x11/queued_test
X11_PRESENT_EX2 := $(OUTDIR)/libex2$(CONF)$(MACH).a
X11_PRESENT_LIBS := -lX11 -lpng16 -ljpeg -lcairo -lfreetype -lpthread -lm

$(X11_PRESENT_EX2):
	$(MAKE) -C ../libex2/target-ar

$(X11_PRESENT_TEST): test/x11_present.cpp $(TARGET) $(X11_PRESENT_EX2)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) -Wl,--wrap=XPutImage $(X11_PRESENT_LIBS) -o $@

$(X11_QUEUED_TEST): test/x11_queued.cpp $(TARGET) $(X11_PRESENT_EX2)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) $(X11_PRESENT_LIBS) -o $@

test-x11-present: $(X11_PRESENT_TEST)
	@test -n "$$DISPLAY" || { echo "test-x11-present requires DISPLAY to be set" >&2; exit 2; }
	$(X11_PRESENT_TEST)

test-x11-queued: $(X11_QUEUED_TEST)
	@test -n "$$DISPLAY" || { echo "test-x11-queued requires DISPLAY to be set" >&2; exit 2; }
	$(X11_QUEUED_TEST)

test-x11: test-x11-present test-x11-queued
else
test-x11-present test-x11-queued test-x11:
	@echo "$@ requires CONF_X11=y" >&2
	@exit 2
endif

.PHONY: all strip clean release install test-x11 test-x11-present test-x11-queued

include $(TOPDIR)/mkcore/depend.mk
