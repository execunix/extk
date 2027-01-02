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

TARGET := $(OUTDIR)/libexux$(CONF)$(MACH)
OBJDIR := $(TARGET)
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

LIBS += -Wl,--push-state,--as-needed -licui18n -Wl,--pop-state -licuuc -lfreetype
TESTSRCS := $(filter-out tests/cairo.cpp,$(sort $(wildcard tests/*.cpp)))
CXXSRCS := $(sort $(wildcard *.cpp))
CXXOBJS := $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))
TESTOBJS := $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(TESTSRCS))))

INCS += $(EXUX_INCS)
INCS += -I$(SDKTARGETSYSROOT)/usr/include/freetype2
ifeq ($(CONF_X11), y)
LIBS += -lX11
endif
LIBS += -lpthread -lm $(RENDER_LIBS)
ALIBS += $(TARGET).a $(CORE).a

AR := $(CCPREFIX)ar
STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS) $(CPPFLAGS)
LDFLAGS += $(LIBS)
SDFLAGS = -shared -L$(OUTDIR) -lex2$(CONF)$(MACH) -Wl,-rpath,'$$ORIGIN'
CXXFLAGS += $(CFLAGS) -std=c++17
include $(TOPDIR)/libex2/profile.mk
$(TESTOBJS) $(OBJDIR)/tests/exgl/widgets.o: $(PROFILE_STAMP)

#############################################################################
# Targets start here

all: target-ar target-so
GUI_ARCHIVE := $(TARGET).a
target-ar: $(TARGET).a $(TARGET).a.abi
target-so: $(TARGET).so

# Let the first incremental build replace .d files from the old working directory.
../libex2/exux/%.cpp: ;

$(OBJDIR)/%.o: %.cpp
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d Makefile $(TOPDIR)/mkcore/config.mk $(TOPDIR)/libex2/exgl.mk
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

FONT_TOOL := $(OBJDIR)/tools/exgl_bake
FONT_PACK := $(OBJDIR)/widgets.fonts
$(FONT_TOOL): $(TOPDIR)/appdemo/tools/exgl_bake.cpp $(wildcard ../exgl/*.h) Makefile
	@mkdir -p $(dir $@)
	$(HOSTCXX) -std=c++17 -O2 $(EXTK_INCS) $< $$($(HOST_PKG_CONFIG) --cflags --libs freetype2) -o $@

$(FONT_PACK): $(FONT_TOOL) $(TOPDIR)/appdemo/res/font/NanumGothic.ttf $(TOPDIR)/appdemo/res/font/NanumGothicBold.ttf
	$< --widgets $(TOPDIR)/appdemo/res $@.tmp
	mv -f $@.tmp $@

$(OBJDIR)/widgets.bin: $(OBJDIR)/tests/exgl/widgets.o $(TARGET).a
	$(CXX) $< $(ALIBS) $(LDFLAGS) -o $@

test: $(OBJDIR)/tests.bin $(OBJDIR)/widgets.bin $(FONT_PACK)
	$<
	$(OBJDIR)/widgets.bin $(FONT_PACK)

# An optional client exercises native Cairo alongside the same EXGL archive.
.PHONY: test-cairo
test-cairo: $(TARGET).a
	$(CXX) $(CXXFLAGS) -DCONF_CAIRO=1 -I$(SDKTARGETSYSROOT)/usr/include/cairo \
	    tests/cairo.cpp $(TOPDIR)/appcommon/appgl.cpp $(ALIBS) $(LDFLAGS) -lcairo -o $(OBJDIR)/cairo.bin
	$(OBJDIR)/cairo.bin


.PHONY: test-x11
ifeq ($(CONF_X11), y)
# Exercise native window creation with only the core library linked.
CXXSRCS += tests/x11/fullscreen.cpp tests/x11/events.cpp
$(OBJDIR)/tests/x11/%.bin: $(OBJDIR)/tests/x11/%.o $(CORE).a
	$(CXX) $^ $(LDFLAGS) -o $@

# The clipboard protocol is implemented in libexux.
CXXSRCS += tests/x11/clipboard.cpp
$(OBJDIR)/tests/x11/clipboard.bin: $(OBJDIR)/tests/x11/clipboard.o $(TARGET).a
	$(CXX) $< $(ALIBS) $(LDFLAGS) -o $@

test-x11: $(OBJDIR)/tests/x11/fullscreen.bin $(OBJDIR)/tests/x11/events.bin $(OBJDIR)/tests/x11/clipboard.bin
	@test -n "$$DISPLAY" || { echo "test-x11 requires DISPLAY" >&2; exit 2; }
	$(OBJDIR)/tests/x11/fullscreen.bin
	$(OBJDIR)/tests/x11/events.bin
	$(OBJDIR)/tests/x11/clipboard.bin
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
	$(RM) -r $(OBJDIR) $(TARGET).a $(TARGET).a.abi $(TARGET).so

release: all strip

install: all
	@mkdir -p $(PKGDIR)
	cp -v $(TARGET).a $(TARGET).a.abi $(TARGET).so $(CORE).a $(CORE).a.abi $(CORE).so $(PKGDIR)/

# Track test headers without linking the test objects into the library.
CXXSRCS += $(TESTSRCS) tests/exgl/widgets.cpp tests/gles/composite.cpp
GUI_TARGETS := $(TARGET).a $(TARGET).so
include $(TOPDIR)/mkcore/depend.mk
