#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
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
# make CONF_X11=y -j$(nproc)      # X11 window (without it only --snapshot works)

TARGET := $(OBJDIR)_a.bin
TK_FILE := $(OUTDIR)/libextk$(CONF)$(MACH).a
TESTBIN := $(OBJDIR)/test/selftest

DFLAG += -Wall
ifeq ($(RELEASE_BUILD), y)
DFLAG += -O2 -D_FORTIFY_SOURCE=2
else
DFLAG += -O0 -g -D_FORTIFY_SOURCE=0 -D_DEBUG -DDPRINT
endif
DFLAG += $(if $(filter _a64 _arm,$(MACH)),-DSTDCPP_EABI,)
ifeq ($(CONF_X11), y)
DFLAG += -DCONF_X11
endif
DFLAG += -DAPPKODI

CXXSRCS += $(sort $(wildcard src/*.cpp))
CXXOBJS := $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))

INCS += $(EXUX_INCS) -Isrc
ifeq ($(CONF_X11), y)
INCS += -I$(SDKTARGETSYSROOT)/usr/include/X11
endif
INCS += -I$(SDKTARGETSYSROOT)/usr/include/cairo
INCS += -I$(SDKTARGETSYSROOT)/usr/include/pixman-1

ifeq ($(CONF_X11), y)
LIBS += -lX11
endif
LIBS += -lcairo -lpthread -lm
LIBS += -lz -lpng16 -ljpeg -lpixman-1 -lfreetype -lfontconfig
LIBS += -lharfbuzz -licui18n -licuuc -licudata
include $(TOPDIR)/mkcore/cairo.mk
ALIBS += $(CAIRO_OBJ) $(TK_FILE) $(OUTDIR)/libex2$(CONF)$(MACH).a

STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS) $(CPPFLAGS)
LDFLAGS += $(LIBS) $(LDLIBS)
CXXFLAGS += $(CFLAGS) -std=c++17

#############################################################################
# Targets start here

all: $(TARGET)

$(OBJDIR)/%.o: %.cpp
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d Makefile $(TOPDIR)/mkcore/config.mk
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

# libextk refreshes the matching core archive before the final link.
$(TK_FILE): force-libextk
	$(MAKE) -C $(TOPDIR)/libex2/exux target-ar CONF_X11=$(CONF_X11) OUTDIR="$(abspath $(OUTDIR))"

$(TARGET): $(CXXOBJS) $(CAIRO_OBJ) $(TK_FILE)
	$(CXX) $(CXXOBJS) $(ALIBS) $(LDFLAGS) -o $@

.PHONY: all strip clean release install force-libextk snapshot test

# Render every window with generated sample media (no display needed).
snapshot: $(TARGET)
	sh test/snapshot.sh $(TARGET) $(OBJDIR)/snapshot

# Key-driven regression test: window navigation and a real (silent) player process.
CXXSRCS += test/selftest.cpp
TESTOBJS := $(filter-out $(OBJDIR)/src/main.o,$(CXXOBJS)) $(OBJDIR)/test/selftest.o
$(TESTBIN): $(TESTOBJS) $(CAIRO_OBJ) $(TK_FILE)
	$(CXX) $(TESTOBJS) $(ALIBS) $(LDFLAGS) -o $@

test: snapshot $(TESTBIN)
	cp $(OBJDIR)/snapshot/appkodi.ini $(OBJDIR)/test/appkodi.ini
	$(TESTBIN) skin $(OBJDIR)/test/appkodi.ini $(OBJDIR)/test/selftest.png
	python3 test/check_cli.py $(TARGET) skin $(OBJDIR)/snapshot/appkodi.ini $(OBJDIR)/test

strip: all
	$(STRIP) -d $(TARGET)

clean:
	$(RM) -r $(OBJDIR) $(TARGET)

release: all strip

install: all strip
	@mkdir -p $(PKGDIR)
	cp -v $(TARGET) $(PKGDIR)/

GUI_TARGETS := $(TARGET)
include $(TOPDIR)/mkcore/depend.mk
