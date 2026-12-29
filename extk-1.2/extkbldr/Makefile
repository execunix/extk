#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

#############################################################################
# Tool Chain
TOPDIR := ..
CONF_X11 ?= y
include $(TOPDIR)/mkcore/config.mk

# Should be setup first the toolchain.
# . /opt/fsl-imx-xwayland/5.15-kirkstone/environment-setup-cortexa9t2hf-neon-poky-linux-gnueabi
# . /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux

#############################################################################
# Make options

# make RELEASE_BUILD=y -j$(nproc)
# make CONF_X11=y -j$(nproc)

TARGET := $(OBJDIR)_a.bin
TK_FILE := $(OUTDIR)/libextk$(CONF)$(MACH).a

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
# Generated applications also need the source root when OUTDIR is external.
DFLAG += -DEX_SOURCE_ROOT=\"$(abspath $(TOPDIR))\" -DEX_BUILD_OUT=\"$(abspath $(OUTDIR))\"
DFLAG += -DEX_BUILD_CONF=\"$(CONF)\" -DEX_BUILD_MACH=\"$(MACH)\"
DFLAG += -DEX_BUILD_RELEASE=$(if $(filter y,$(RELEASE_BUILD)),1,0)

CXXSRCS += $(sort $(wildcard src/*.cpp))
CXXOBJS := $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))

INCS += $(EXUX_INCS) -Isrc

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

.PHONY: all strip clean release install force-libextk test test-x11

test: all
	TEST_BUILD_RUN="$(CONF_X11)" CXX="$(CXX)" CXXFLAGS="$(CXXFLAGS)" \
	    LINK="$(ALIBS) $(LDFLAGS)" sh test/run.sh "$(TARGET)" "$(OBJDIR)/test"

ifeq ($(CONF_X11), y)
# Keep X11 test objects outside the temporary test/run.sh work directory.
XTEST := $(OBJDIR)/test-x11
XTESTS := $(XTEST)/resize $(XTEST)/present $(XTEST)/queued $(XTEST)/input
vpath x11_%.cpp test
CXXSRCS += $(notdir $(wildcard test/x11_*.cpp))
$(XTEST)/present: LDFLAGS += -Wl,--wrap=XPutImage
$(XTEST)/input: LDFLAGS += -Wl,--wrap=XGetIMValues,--wrap=XVaCreateNestedList,--wrap=Xutf8LookupString
$(XTESTS): $(XTEST)/%: $(OBJDIR)/x11_%.o $(CAIRO_OBJ) $(TK_FILE)
	@mkdir -p $(dir $@)
	$(CXX) $< $(ALIBS) $(LDFLAGS) -o $@

test-x11: $(XTESTS)
	@test -n "$$DISPLAY" || { echo "test-x11 requires DISPLAY" >&2; exit 2; }
	$(XTEST)/resize --fixed
	$(XTEST)/resize
	$(XTEST)/present
	$(XTEST)/queued
	$(XTEST)/input
else
test-x11:
	@echo "test-x11 requires CONF_X11=y" >&2
	@exit 2
endif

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
