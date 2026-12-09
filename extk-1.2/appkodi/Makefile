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
# make CONF_X11=y -j$(nproc)      # X11 window (without it only --snapshot works)

OBJDIR := $(OUTDIR)/$(TGTDIR)$(CONF)$(MACH)
TARGET := $(OBJDIR).bin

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
DFLAG += -DAPPKODI

CXXSRCS += $(sort $(wildcard src/*.cpp))

CXXOBJS = $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))

INCS += -I../libextk -I../libex2 -Isrc
ifeq ($(CONF_X11), y)
INCS += -I$(SDKTARGETSYSROOT)/usr/include/X11
endif

LIBS += -L../out
ifeq ($(CONF_X11), y)
LIBS += -lX11
endif
LIBS += -lpthread -lm
LIBS += -lz -lpng16 -ljpeg -lcairo -lpixman-1 -lfreetype -lfontconfig
LIBS += -lcairo-gobject -lgio-2.0 -lgdk_pixbuf-2.0 -lgobject-2.0 -lglib-2.0
LIBS += -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -lharfbuzz -latk-1.0
ALIBS += $(OUTDIR)/libextk$(CONF)$(MACH).a
ALIBS += $(OUTDIR)/libex2$(CONF)$(MACH).a

STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS)
LDFLAGS = $(LIBS) -rdynamic
CXXFLAGS = $(CFLAGS) -std=c++17

#############################################################################
# Targets start here

all: $(TARGET)

$(OBJDIR)/%.o: %.cpp
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(CXXOBJS) $(ALIBS)
	$(CXX) $^ $(LDFLAGS) -o $@

strip: all
	$(STRIP) -d $(TARGET)

clean:
	rm -fr $(OBJDIR)
	rm -f *.o *.err $(TARGET)

release: all strip

install: all strip
	@mkdir -p $(PKGDIR)
	-cp -v $(TARGET) $(PKGDIR)/

# Render every window with generated sample media (no display needed).
snapshot: all
	sh test/snapshot.sh $(TARGET) $(OBJDIR)/snapshot

# Key-driven regression test: window navigation and a real (silent) player process.
TESTBIN := $(OBJDIR)/test/selftest
$(TESTBIN): test/selftest.cpp $(filter-out $(OBJDIR)/src/main.o,$(CXXOBJS)) $(ALIBS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) -o $@

test: snapshot $(TESTBIN)
	cp $(OBJDIR)/snapshot/appkodi.ini $(OBJDIR)/test/appkodi.ini
	$(TESTBIN) skin $(OBJDIR)/test/appkodi.ini $(OBJDIR)/test/selftest.png
	python3 test/check_cli.py $(TARGET) skin $(OBJDIR)/snapshot/appkodi.ini $(OBJDIR)/test

.PHONY: all strip clean release install snapshot test

include $(TOPDIR)/mkcore/depend.mk
