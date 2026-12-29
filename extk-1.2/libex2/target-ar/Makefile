#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

#############################################################################
# Tool Chain
TOPDIR := ../..
include $(TOPDIR)/mkcore/config.mk
include $(TOPDIR)/libex2/exgl.mk

# Should be setup first the toolchain.
# . /opt/fsl-imx-xwayland/5.15-kirkstone/environment-setup-cortexa9t2hf-neon-poky-linux-gnueabi
# . /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux

#############################################################################
# Make options

# make RELEASE_BUILD=y -j$(nproc)
# make CONF_X11=y -j$(nproc)

OBJDIR := $(OUTDIR)/$(TGTDIR)$(CONF)$(MACH)/_
TARGET := $(OUTDIR)/libex2$(CONF)$(MACH).a

DFLAG += -Wall
#DFLAG += -fshort-wchar
ifeq ($(CONF),_win32)
DFLAG += -DWIN32 -DLIBEX2 -finput-charset=UTF-8 -fexec-charset=UTF-8
ifeq ($(RELEASE_BUILD), y)
DFLAG += -O2
else
DFLAG += -O0 -g -D_DEBUG -DDPRINT
endif
else
ifeq ($(RELEASE_BUILD), y)
DFLAG += -O2 -D_FORTIFY_SOURCE=2 -D_DEBUG -DDPRINT
else
DFLAG += -O0 -g -D_FORTIFY_SOURCE=0 -D_DEBUG -DDPRINT
endif
DFLAG += $(if $(filter _a64 _arm,$(MACH)),-DSTDCPP_EABI,)
ifeq ($(CONF_X11), y)
DFLAG += -DCONF_X11
endif
DFLAG += -DLIBEX2
DFLAG += -DGTK3_CFLAGS -DLINUX -DWL_EGL_PLATFORM
endif
#DFLAG += -D_ADD_DEF_TEMPLATE_ # Keep the line.

GUI_DIRS := ../excu ../exgl ../extk
CSRCS += $(sort $(wildcard $(addsuffix /*.c,$(GUI_DIRS))))
CCSRCS += $(sort $(wildcard $(addsuffix /*.cc,$(GUI_DIRS))))
CXXSRCS += $(sort $(wildcard $(addsuffix /*.cpp,$(GUI_DIRS))))
#CXXSRCS += $(sort $(wildcard template/*.cpp)) # Keep the line.

COBJS = $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CSRCS))))
CXXOBJS = $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CCSRCS))))
CXXOBJS += $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))

INCS += $(EXTK_INCS)
ifeq ($(CONF),_win32)
# Include development headers only for enabled codecs.
PKG_CONFIG ?= pkg-config
WIN_PKGS :=
WIN_PKGS += $(if $(filter y,$(CONF_IMAGE_PNG)),libpng)
WIN_PKGS += $(if $(filter y,$(CONF_IMAGE_JPEG)),libjpeg)
ifneq ($(strip $(WIN_PKGS)),)
ifneq ($(MAKECMDGOALS),clean)
WIN_INCS := $(shell $(PKG_CONFIG) --cflags $(WIN_PKGS))
INCS += $(WIN_INCS)
endif
endif
else
ifeq ($(CONF_X11), y)
INCS += -I$(SDKTARGETSYSROOT)/usr/include/X11
endif
INCS += -I$(SDKTARGETSYSROOT)/usr/include/libpng16
endif
#INCS += -Itemplate/include # Keep the line.

LIBS += -L..
LIBS += -lpthread -lm
LIBS += $(RENDER_LIBS)
#LIBS += -ltemplate # Keep the line.

#VPATH = . # deprecated
STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS) $(CPPFLAGS)
CXXFLAGS = $(CFLAGS) -std=c++17
include $(TOPDIR)/libex2/profile.mk
#CXXFLAGS = $(CFLAGS) -std=c++2a

#############################################################################
# Targets start here

ifneq ($(CONF),_win32)
GUI_ARCHIVE := $(TARGET)
endif
all: $(TARGET) $(addsuffix .abi,$(GUI_ARCHIVE))

ifeq ($(CONF),_win32)
$(CXXOBJS): Makefile
endif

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

# Start fresh so renamed or removed objects cannot survive in the archive.
$(TARGET): $(COBJS) $(CXXOBJS) ../extk/extk2.h Makefile
	$(RM) $@.tmp
	$(AR) rcs $@.tmp $(filter %.o,$^)
	mv -f $@.tmp $@

strip: all
	$(STRIP) -d $(TARGET)

clean:
	rm -fr $(dir $(OBJDIR))
	rm -f *.o *.err $(TARGET) $(TARGET).abi

release: all strip

install: all strip
	@mkdir -p $(PKGDIR)
	-cp -v $(TARGET) $(addsuffix .abi,$(GUI_ARCHIVE)) $(PKGDIR)/

GUI_TARGETS := $(TARGET)
include $(TOPDIR)/mkcore/depend.mk
