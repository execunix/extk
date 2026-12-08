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
TARGET := $(OUTDIR)/libexui$(CONF)$(MACH).a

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
DFLAG += -DLIBEXUI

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

include $(TOPDIR)/mkcore/depend.mk
