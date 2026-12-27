#
# Copyleft 2007 C.H Park <execunix@gmail.com>
#

#############################################################################
# Tool Chain
TOPDIR := ..
include $(TOPDIR)/mkcore/config.mk
RENDERER ?= cairo
ifeq ($(RENDERER),both)
# Dispatch once even when the caller requests multiple goals in parallel.
.PHONY: all clean release install target-ar target-so strip test test-x11 both
all clean release install target-ar target-so strip test test-x11: both
both:
	$(MAKE) RENDERER=cairo $(MAKECMDGOALS)
	$(MAKE) RENDERER=exgl $(MAKECMDGOALS)
else
include $(TOPDIR)/libex2/renderer.mk

# Should be setup first the toolchain.
# . /opt/fsl-imx-xwayland/5.15-kirkstone/environment-setup-cortexa9t2hf-neon-poky-linux-gnueabi
# . /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux

#############################################################################
# Make options

# make RELEASE_BUILD=y -j$(nproc)
# make CONF_X11=y -j$(nproc)

OBJDIR := $(OBJDIR)$(RENDER_SUFFIX)
TARGET := $(OUTDIR)/libextk$(CONF)$(MACH)$(RENDER_SUFFIX)
CORE := $(OUTDIR)/libex2$(CONF)$(MACH)$(RENDER_SUFFIX)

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

ifeq ($(RENDERER),exgl)
CXXSRCS := etbutton.cpp etbuttongroup.cpp etlayout.cpp etlistview.cpp
TESTSRCS := tests/exgl/widgets.cpp
else
CXXSRCS += $(sort $(wildcard *.cpp))
TESTSRCS := $(sort $(wildcard tests/*.cpp))
endif
CXXOBJS := $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))
TESTOBJS := $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(TESTSRCS))))

INCS += -I. -I../libex2
ifeq ($(RENDERER),cairo)
INCS += -I$(SDKTARGETSYSROOT)/usr/include/cairo
INCS += -I$(SDKTARGETSYSROOT)/usr/include/freetype2
INCS += -I$(SDKTARGETSYSROOT)/usr/include/harfbuzz
LIBS += -licui18n -licuuc -licudata
endif

ifeq ($(CONF_X11), y)
LIBS += -lX11
endif
LIBS += -lpthread -lm $(RENDER_LIBS)
ALIBS += $(TARGET).a $(CORE).a

AR := $(CCPREFIX)ar
STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS) $(CPPFLAGS)
LDFLAGS += $(LIBS)
SDFLAGS = -shared -L$(OUTDIR) -lex2$(CONF)$(MACH)$(RENDER_SUFFIX) -Wl,-rpath,'$$ORIGIN'
CXXFLAGS += $(CFLAGS) -std=c++17
ifeq ($(RENDERER),exgl)
include $(TOPDIR)/libex2/profile.mk
# The widget test also instantiates the inline EXGL fill kernel.
.PHONY: check-test-simd
$(OBJDIR)/.test-simd: check-test-simd
	@mkdir -p $(dir $@)
	@if ! printf '%s\n' "$(EXGL_SIMD)" | cmp -s - $@; then printf '%s\n' "$(EXGL_SIMD)" > $@; fi
$(TESTOBJS): $(PROFILE_STAMP) $(OBJDIR)/.test-simd
endif

#############################################################################
# Targets start here

all: target-ar target-so
target-ar: $(TARGET).a
target-so: $(TARGET).so

$(OBJDIR)/%.o: %.cpp
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d Makefile $(TOPDIR)/mkcore/config.mk $(TOPDIR)/libex2/renderer.mk
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

# Select the core library requested by the calling application.
$(CORE).a: force
	$(MAKE) -C $(TOPDIR)/libex2/target-ar all RENDERER=$(RENDERER) OUTDIR="$(abspath $(OUTDIR))"

$(CORE).so: force
	$(MAKE) -C $(TOPDIR)/libex2/target-so all RENDERER=$(RENDERER) OUTDIR="$(abspath $(OUTDIR))"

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

ifeq ($(RENDERER),exgl)
HOSTCXX ?= g++
HOST_PKG_CONFIG ?= pkg-config
FONT_TOOL := $(OBJDIR)/tools/exgl_bake
FONT_PACK := $(OBJDIR)/widgets.fonts
$(FONT_TOOL): ../appdemo/tools/exgl_bake.cpp ../libex2/exglfont.h Makefile
	@mkdir -p $(dir $@)
	$(HOSTCXX) -std=c++17 -O2 $< $$($(HOST_PKG_CONFIG) --cflags --libs freetype2) -o $@

$(FONT_PACK): $(FONT_TOOL) ../appdemo/res/font/NanumGothic.ttf ../appdemo/res/font/NanumGothicBold.ttf
	$< --widgets ../appdemo/res $@.tmp
	mv -f $@.tmp $@

test: $(OBJDIR)/tests.bin $(FONT_PACK)
	$< $(FONT_PACK)
else
test: $(OBJDIR)/tests.bin
	$<
endif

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
ifeq ($(RENDERER),cairo)
gles-probe: $(OBJDIR)/tests/gles/composite.bin

$(OBJDIR)/tests/gles/composite.bin: $(OBJDIR)/tests/gles/composite.o $(TARGET).a
	$(CXX) $< $(ALIBS) $(LDFLAGS) -lEGL -lGLESv2 -o $@

test-gles: gles-probe
	EGL_PLATFORM=$${EGL_PLATFORM:-surfaceless} $(OBJDIR)/tests/gles/composite.bin
else
gles-probe test-gles:
	@echo "EtSurface needs RENDERER=cairo" >&2
	@exit 2
endif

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
endif # RENDERER=both
