#
# Copyleft 2007 C.H Park <execunix@gmail.com>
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

# Debug and release get their own object directory and their own target name,
# so that switching the build type needs no clean and cannot mix objects.
RELSFX := $(if $(filter y,$(RELEASE_BUILD)),_rel,)
LIBSFX := $(if $(filter y,$(LINK_LIBEX2_AR)),,_shared)
OBJDIR := $(OUTDIR)/$(TGTDIR)$(CONF)$(MACH)$(LIBSFX)$(RELSFX)
TARGET := $(OBJDIR).bin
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

COBJS = $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CSRCS))))
CXXOBJS = $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CCSRCS))))
CXXOBJS += $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))

INCS += -I../libex2 -Isrc
ifeq ($(CONF_X11), y)
INCS += -I$(SDKTARGETSYSROOT)/usr/include/X11
endif

ifeq ($(CONF_X11), y)
LIBS += -lX11
endif
LIBS += -lcairo -lpthread -lm
ifeq ($(LINK_LIBEX2_AR), y)
LIBS += -lz -lpng16 -ljpeg -lpixman-1 -lfreetype -lfontconfig
LIBS += -lcairo-gobject -lgio-2.0 -lgdk_pixbuf-2.0 -lgobject-2.0 -lglib-2.0
LIBS += -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -lharfbuzz -latk-1.0
LIBEX2_TARGET := target-ar
LIBEX2_FILE := $(OUTDIR)/libex2$(CONF)$(MACH).a
LIBEX2_LINK := $(LIBEX2_FILE)
else
LIBEX2_TARGET := target-so
LIBEX2_FILE := $(OUTDIR)/libex2$(CONF)$(MACH).so
LIBEX2_LINK := -L$(OUTDIR) -lex2$(CONF)$(MACH) -Wl,-rpath,'$$ORIGIN'
endif

STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS)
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

# Delegate freshness checks to libex2 even when building this directory alone.
$(LIBEX2_FILE): force-libex2
	$(MAKE) -C $(TOPDIR)/libex2/$(LIBEX2_TARGET) all OUTDIR="$(abspath $(OUTDIR))"

$(TARGET): $(COBJS) $(CXXOBJS) $(LIBEX2_FILE)
	$(CXX) $(COBJS) $(CXXOBJS) $(LIBEX2_LINK) $(LDFLAGS) -o $@

.PHONY: all strip clean release install force-libex2

strip: all
	$(STRIP) -d $(TARGET)

clean:
	rm -fr $(OBJDIR)
	rm -f *.o *.err $(TARGET)

# config.mk does not derive RELEASE_BUILD from the goal, so set it here and
# re-enter, or `make release` would just strip a debug build.
release:
	$(MAKE) RELEASE_BUILD=y all strip

install: all strip
	install -d "$(PKGDIR)/res/font" "$(PKGDIR)/res/img"
	install -m 0755 "$(TARGET)" "$(PKGDIR)/"
	install -m 0644 "$(RESOURCE_DIR)/font/NanumGothic.ttf" "$(RESOURCE_DIR)/font/NanumGothicBold.ttf" "$(PKGDIR)/res/font/"
	install -m 0644 "$(RESOURCE_DIR)/img/S01051.PNG" "$(PKGDIR)/res/img/"
ifneq ($(LINK_LIBEX2_AR),y)
	install -m 0755 "$(LIBEX2_FILE)" "$(PKGDIR)/"
endif

include $(TOPDIR)/mkcore/depend.mk
