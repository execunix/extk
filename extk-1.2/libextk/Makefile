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

TARGET := $(OUTDIR)/libextk$(CONF)$(MACH)
CORE := $(OUTDIR)/libex2$(CONF)$(MACH)

DFLAG += -Wall -fPIC
ifeq ($(RELEASE_BUILD), y)
DFLAG += -O2 -D_FORTIFY_SOURCE=2
else
DFLAG += -O0 -g -D_FORTIFY_SOURCE=0 -D_DEBUG -DDPRINT
endif
DFLAG += $(if $(filter _a64 _arm,$(MACH)),-DSTDCPP_EABI,)
ifeq ($(CONF_X11), y)
DFLAG += -DCONF_X11
endif

CXXSRCS += $(sort $(wildcard *.cpp))
CXXOBJS := $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))
TESTSRCS := $(sort $(wildcard tests/*.cpp))
TESTOBJS := $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(TESTSRCS))))

INCS += -I. -I../libex2
INCS += -I$(SDKTARGETSYSROOT)/usr/include/cairo
INCS += -I$(SDKTARGETSYSROOT)/usr/include/freetype2
INCS += -I$(SDKTARGETSYSROOT)/usr/include/harfbuzz

ifeq ($(CONF_X11), y)
LIBS += -lX11
endif
LIBS += -lcairo -lpthread -lm
LIBS += -lz -lpng16 -ljpeg -lpixman-1 -lfreetype -lfontconfig
LIBS += -lharfbuzz -licui18n -licuuc -licudata
LIBS += -lcairo-gobject -lgio-2.0 -lgdk_pixbuf-2.0 -lgobject-2.0 -lglib-2.0
LIBS += -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -latk-1.0
ALIBS += $(TARGET).a $(CORE).a

AR := $(CCPREFIX)ar
STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS) $(CPPFLAGS)
LDFLAGS += $(LIBS)
SDFLAGS = -shared -L$(OUTDIR) -lex2$(CONF)$(MACH) -Wl,-rpath,'$$ORIGIN'
CXXFLAGS += $(CFLAGS) -std=c++17

#############################################################################
# Targets start here

all: target-ar target-so
target-ar: $(TARGET).a
target-so: $(TARGET).so

$(OBJDIR)/%.o: %.cpp
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d Makefile $(TOPDIR)/mkcore/config.mk
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

# Select the core library requested by the calling application.
$(CORE).a: force
	$(MAKE) -C $(TOPDIR)/libex2/target-ar all OUTDIR="$(abspath $(OUTDIR))"

$(CORE).so: force
	$(MAKE) -C $(TOPDIR)/libex2/target-so all OUTDIR="$(abspath $(OUTDIR))"

$(TARGET).a: $(CXXOBJS) $(CORE).a
	$(RM) $@.tmp
	$(AR) rcs $@.tmp $(CXXOBJS)
	mv -f $@.tmp $@

$(TARGET).so: $(CXXOBJS) $(CORE).so
	$(CXX) $(CXXOBJS) $(SDFLAGS) $(LIBS) -o $@

.PHONY: all target-ar target-so strip clean release install force test extkbldr gles-probe test-gles

extkbldr:
	$(MAKE) -C $(TOPDIR)/extkbldr all OUTDIR="$(abspath $(OUTDIR))"

$(OBJDIR)/tests.bin: $(TESTOBJS) $(TARGET).a
	$(CXX) $(TESTOBJS) $(ALIBS) $(LDFLAGS) -o $@

test: $(OBJDIR)/tests.bin
	$<

.PHONY: test-x11
ifeq ($(CONF_X11), y)
# Exercise native window creation with only the core library linked.
CXXSRCS += tests/x11/fullscreen.cpp tests/x11/events.cpp
$(OBJDIR)/tests/x11/%.bin: $(OBJDIR)/tests/x11/%.o $(CORE).a
	$(CXX) $^ $(LDFLAGS) -o $@

test-x11: $(OBJDIR)/tests/x11/fullscreen.bin $(OBJDIR)/tests/x11/events.bin
	@test -n "$$DISPLAY" || { echo "test-x11 requires DISPLAY" >&2; exit 2; }
	$(OBJDIR)/tests/x11/fullscreen.bin
	$(OBJDIR)/tests/x11/events.bin
else
test-x11:
	@echo "test-x11 requires CONF_X11=y" >&2
	@exit 2
endif

# Optional off-screen compositor. Cross builds can stop after linking.
gles-probe: $(OBJDIR)/tests/gles/composite.bin

$(OBJDIR)/tests/gles/composite.bin: $(OBJDIR)/tests/gles/composite.o $(TARGET).a
	$(CXX) $< $(ALIBS) $(LDFLAGS) -lEGL -lGLESv2 -o $@

test-gles: gles-probe
	EGL_PLATFORM=$${EGL_PLATFORM:-surfaceless} $(OBJDIR)/tests/gles/composite.bin

strip: all
	$(STRIP) -d $(TARGET).a $(TARGET).so

clean:
	$(RM) -r $(OBJDIR) $(TARGET).a $(TARGET).so

release: all strip

install: all
	@mkdir -p $(PKGDIR)
	cp -v $(TARGET).a $(TARGET).so $(CORE).a $(CORE).so $(PKGDIR)/

# Track test headers without linking the test objects into the library.
CXXSRCS += $(TESTSRCS) tests/gles/composite.cpp
include $(TOPDIR)/mkcore/depend.mk
