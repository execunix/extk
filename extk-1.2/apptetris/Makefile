#
# Copyleft 2007 C.H Park <execunix@gmail.com>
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
MODEL_TEST := $(OBJDIR)-test
UI_TEST := $(OBJDIR)/view_test.bin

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

CXXSRCS += $(sort $(wildcard src/*.cpp))
CXXOBJS := $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))

INCS += -I../libex2 -I../libextk -Isrc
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
ALIBS += $(TK_FILE) $(OUTDIR)/libex2$(CONF)$(MACH).a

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
	$(MAKE) -C $(TOPDIR)/libextk RENDERER=cairo target-ar CONF_X11=$(CONF_X11) OUTDIR="$(abspath $(OUTDIR))"

$(TARGET): $(CXXOBJS) $(TK_FILE)
	$(CXX) $(CXXOBJS) $(ALIBS) $(LDFLAGS) -o $@

.PHONY: all strip clean release install force-libextk test test-ui

# The model test only needs the game rules and the standard C++ library.
CXXSRCS += tests/tetris_test.cpp tests/view_test.cpp
$(OBJDIR)/tests/tetris_test.o: CXXFLAGS += -Wextra -pedantic
$(MODEL_TEST): $(OBJDIR)/src/tetris.o $(OBJDIR)/tests/tetris_test.o
	$(CXX) $^ -o $@

test: $(MODEL_TEST)
	$<

UIOBJS := $(filter-out $(OBJDIR)/src/main.o,$(CXXOBJS)) $(OBJDIR)/tests/view_test.o
$(UI_TEST): $(UIOBJS) $(TK_FILE)
	$(CXX) $(UIOBJS) $(ALIBS) $(LDFLAGS) -o $@

test-ui: $(UI_TEST)
	DISPLAY= $<

strip: all
	$(STRIP) -d $(TARGET)

clean:
	$(RM) -r $(OBJDIR) $(TARGET) $(MODEL_TEST)

release: all strip

install: all strip
	@mkdir -p $(PKGDIR)
	cp -v $(TARGET) $(PKGDIR)/

include $(TOPDIR)/mkcore/depend.mk
