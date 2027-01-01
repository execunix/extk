#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

include $(TOPDIR)/mkcore/config.mk

# MSYS2 MINGW64 with the POSIX thread model and matching pkg-config packages.
PKG_CONFIG ?= pkg-config
CONF_CAIRO ?= y
PACKAGES := $(if $(filter y,$(CONF_CAIRO)),cairo) freetype2 libjpeg libpng icu-uc icu-i18n

#############################################################################
# Make options

# make -f win32.mk -j$(nproc)
# make -f win32.mk release -j$(nproc)
CONF := _win32
OBJDIR := $(OUTDIR)/$(TGTDIR)$(CONF)$(MACH)
TARGET := $(OBJDIR)_a.exe
CORE := $(OUTDIR)/libex2$(CONF)$(MACH).a
TOOLKIT := $(OBJDIR)/libexux.a

DFLAG := -Wall -DWIN32 -finput-charset=UTF-8 -fexec-charset=UTF-8
ifeq ($(RELEASE_BUILD), y)
DFLAG += -O2
else
DFLAG += -O0 -g -D_DEBUG -DDPRINT
endif

include $(TOPDIR)/libex2/exgl.mk

# MSYS2 builds the EXGL widget archive alongside the application.
vpath %.cpp $(TOPDIR)/libex2/exux
EXUX_SRCS := $(notdir $(wildcard ../libex2/exux/*.cpp))
APPSRCS := $(sort $(wildcard src/*.cpp src/view/*.cpp))
CXXSRCS := $(EXUX_SRCS) $(APPSRCS)
EXUX_OBJS := $(addprefix $(OBJDIR)/,$(EXUX_SRCS:%.cpp=%.o))
APPOBJS := $(addprefix $(OBJDIR)/,$(APPSRCS:%.cpp=%.o))

INCS := $(EXUX_INCS) -Isrc $(shell $(PKG_CONFIG) --cflags $(PACKAGES))
LIBS := $(shell $(PKG_CONFIG) --libs $(PACKAGES)) -lgdi32 -luser32 -lshell32 -limm32 -lws2_32
# Keep application flags and native painter headers out of the widget archive.
$(EXUX_OBJS): private DFLAG := $(DFLAG)
$(EXUX_OBJS): private INCS := $(EXUX_INCS) $(shell $(PKG_CONFIG) --cflags freetype2 icu-uc icu-i18n)
CXXFLAGS += $(DFLAG) $(INCS) $(CPPFLAGS) -std=c++17

#############################################################################
# Targets start here

all release: $(TARGET)

$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d win32.mk $(TOPDIR)/mkcore/extk-win32.mk
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

# Select Win32 without overriding a caller-supplied MinGW cross toolchain.
$(CORE): force-libex2
	$(MAKE) -C $(TOPDIR)/libex2/target-ar all CONF=_win32 OUTDIR="$(OUTDIR)"

# Replace the archive so removed or renamed objects cannot survive a rebuild.
$(TOOLKIT): $(EXUX_OBJS) $(TOPDIR)/libex2/exux/exux2.h
	$(RM) $@.tmp
	$(AR) rcs $@.tmp $(filter %.o,$^)
	mv -f $@.tmp $@

clean:
	rm -rf $(OBJDIR) $(TARGET)

.PHONY: all release clean test force-libex2
include $(TOPDIR)/mkcore/renderer.mk
GUI_TARGETS := $(TOOLKIT)
include $(TOPDIR)/mkcore/depend.mk
