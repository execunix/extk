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
# make CONF_X11=y -j$(nproc)
LINK_LIBEX2_AR = y
RESOURCE_DIR := $(TOPDIR)/appdemo/res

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
DFLAG += -DEX2DEMO2
DFLAG += -DLOG_BACKTRACE=1

CSRCS += $(sort $(wildcard src/*.c))
CCSRCS += $(sort $(wildcard src/*.cc))
CXXSRCS += $(sort $(wildcard src/*.cpp))
CXXSRCS += $(sort $(wildcard src/view/*.cpp))

INCS += $(EXUX_INCS) -Isrc -I$(SDKTARGETSYSROOT)/usr/include/harfbuzz
ifeq ($(CONF_X11), y)
INCS += -I$(SDKTARGETSYSROOT)/usr/include/X11
endif

ifeq ($(CONF_X11), y)
LIBS += -lX11
endif
include $(TOPDIR)/mkcore/cairo.mk
INCS += $(CAIRO_INCS)
LIBS += $(CAIRO_LIBS) -lharfbuzz -lpthread -lm
ifeq ($(LINK_LIBEX2_AR), y)
TARGET := $(OBJDIR)_a.bin
LIBS += -lz -lpng16 -ljpeg
LIBS += -lharfbuzz -licui18n -licuuc -licudata
LIBS += -lcairo-gobject -lgio-2.0 -lgdk_pixbuf-2.0 -lgobject-2.0 -lglib-2.0
LIBS += -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -latk-1.0
TK_TARGET := target-ar
TK_FILE := $(OUTDIR)/libextk$(CONF)$(MACH).a
TK_LINK := $(CAIRO_OBJ) $(TK_FILE) $(OUTDIR)/libex2$(CONF)$(MACH).a
else
TARGET := $(OBJDIR).bin
TK_TARGET := target-so
TK_FILE := $(OUTDIR)/libextk$(CONF)$(MACH).so
SHARED_LIBS := $(TK_FILE) $(OUTDIR)/libex2$(CONF)$(MACH).so
TK_LINK := $(CAIRO_OBJ) -L$(OUTDIR) -lextk$(CONF)$(MACH) -lex2$(CONF)$(MACH) -Wl,-rpath,'$$ORIGIN'
endif

COBJS = $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CSRCS))))
CXXOBJS = $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CCSRCS))))
CXXOBJS += $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))

STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS) $(CPPFLAGS)
LDFLAGS = $(LIBS) -rdynamic
CXXFLAGS = $(CFLAGS) -std=c++17

#############################################################################
# Targets start here

all: $(TARGET)

$(OBJDIR)/%.o: %.c
$(OBJDIR)/%.o: %.c $(OBJDIR)/%.d
	@mkdir -p $(dir $@)
	$(CC) $(DEPFLAGS) $(CFLAGS) -c $< -o $@

$(OBJDIR)/%.o: %.cc
$(OBJDIR)/%.o: %.cc $(OBJDIR)/%.d
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/%.o: %.cpp
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

# Delegate freshness checks to libextk even when building this directory alone.
$(TK_FILE): force-libextk
	$(MAKE) -C $(TOPDIR)/libex2/exux $(TK_TARGET) OUTDIR="$(abspath $(OUTDIR))"

$(TARGET): $(COBJS) $(CXXOBJS) $(CAIRO_OBJ) $(TK_FILE) Makefile
	$(CXX) $(COBJS) $(CXXOBJS) $(TK_LINK) $(LDFLAGS) -o $@

.PHONY: all strip clean release install force-libextk test

ifeq ($(CONF_X11),y)
test: all
	$(CXX) $(CXXFLAGS) -Wl,--wrap=main $(TOPDIR)/libex2/exux/tests/appdemo2/x11.cpp \
	    $(COBJS) $(CXXOBJS) $(TK_LINK) $(LDFLAGS) \
	    -Wl,-rpath,'$$ORIGIN/..' -o $(OBJDIR)/x11.bin
	$(OBJDIR)/x11.bin
	bash $(TOPDIR)/libex2/exux/tests/ex.sh "$(TARGET)"
else
# Exercise the fb0 message path without a panel or an evdev device.
test: all
	$(CXX) $(CXXFLAGS) $(TOPDIR)/libex2/exux/tests/appdemo2/touch.cpp $(OBJDIR)/src/message.o \
	    $(TK_LINK) $(LDFLAGS) -Wl,-rpath,'$$ORIGIN/..' -o $(OBJDIR)/touch.bin
	$(OBJDIR)/touch.bin
endif

strip: all
	$(STRIP) -d $(TARGET)

clean:
	rm -fr $(OBJDIR)
	rm -f *.o *.err $(TARGET)

release: all strip

install: all strip
	install -d "$(PKGDIR)/res/font" "$(PKGDIR)/res/img"
	install -m 0755 "$(TARGET)" "$(PKGDIR)/"
	install -m 0644 "$(RESOURCE_DIR)/font/NanumGothic.ttf" "$(RESOURCE_DIR)/font/NanumGothicBold.ttf" "$(PKGDIR)/res/font/"
	install -m 0644 "$(RESOURCE_DIR)/img/S01051.PNG" "$(PKGDIR)/res/img/"
ifneq ($(LINK_LIBEX2_AR),y)
	install -m 0755 $(SHARED_LIBS) "$(PKGDIR)/"
endif

GUI_TARGETS := $(TARGET)
include $(TOPDIR)/mkcore/depend.mk
