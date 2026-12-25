#
# Copyleft 2007 C.H Park <execunix@gmail.com>
#

include $(TOPDIR)/mkcore/config.mk

# MSYS2 MINGW64 with the POSIX thread model and matching pkg-config packages.
PKG_CONFIG ?= pkg-config
PACKAGES := cairo freetype2 libjpeg libpng harfbuzz icu-uc icu-i18n

#############################################################################
# Make options

# make -f win32.mk -j$(nproc)
# make -f win32.mk release -j$(nproc)
OBJDIR := $(OUTDIR)/$(TGTDIR)_win32$(MACH)
TARGET := $(OBJDIR)_a.exe
CORE := $(OBJDIR)/libex2.a
TOOLKIT := $(OBJDIR)/libextk.a

DFLAG := -Wall -DWIN32 -finput-charset=UTF-8 -fexec-charset=UTF-8
ifeq ($(RELEASE_BUILD), y)
DFLAG += -O2
else
DFLAG += -O0 -g -D_DEBUG -DDPRINT
endif

# Both desktop programs use the same core and toolkit sources.
vpath %.cpp $(TOPDIR)/libex2 $(TOPDIR)/libextk
EXSRCS := $(filter-out expdfpage.cpp,$(notdir $(wildcard ../libex2/*.cpp)))
ETSRCS := $(notdir $(wildcard ../libextk/*.cpp))
APPSRCS := $(sort $(wildcard src/*.cpp src/view/*.cpp))
CXXSRCS := $(EXSRCS) $(ETSRCS) $(APPSRCS)
EXOBJS := $(addprefix $(OBJDIR)/,$(EXSRCS:%.cpp=%.o))
ETOBJS := $(addprefix $(OBJDIR)/,$(ETSRCS:%.cpp=%.o))
APPOBJS := $(addprefix $(OBJDIR)/,$(APPSRCS:%.cpp=%.o))

INCS := -I../libex2 -I../libextk -Isrc $(shell $(PKG_CONFIG) --cflags $(PACKAGES))
LIBS := $(shell $(PKG_CONFIG) --libs $(PACKAGES)) -lgdi32 -luser32 -lshell32 -limm32 -lws2_32
CXXFLAGS += $(DFLAG) $(INCS) -std=c++17
$(EXOBJS): DFLAG += -DLIBEX2

#############################################################################
# Targets start here

all release: $(TARGET)

$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d win32.mk $(TOPDIR)/mkcore/extk-win32.mk
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

$(CORE): $(EXOBJS) $(TOPDIR)/libex2/ex.h
$(TOOLKIT): $(ETOBJS) $(TOPDIR)/libextk/et.h

# Replace each archive so removed or renamed objects cannot survive a rebuild.
$(CORE) $(TOOLKIT):
	$(RM) $@.tmp
	$(AR) rcs $@.tmp $(filter %.o,$^)
	mv -f $@.tmp $@

clean:
	rm -rf $(OBJDIR) $(TARGET)

.PHONY: all release clean test
include $(TOPDIR)/mkcore/depend.mk
