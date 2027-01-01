#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
#

#############################################################################
# Tool Chain
TOPDIR := ..
CONF_CAIRO ?= n
ifneq ($(CONF_CAIRO),n)
ifneq ($(CONF_CAIRO),y)
$(error CONF_CAIRO must be y or n)
endif
endif

ifneq ($(filter both,$(MAKECMDGOALS)),)
# Both variants check the same libex2 output. Run their submakes in sequence.
BOTH_GOALS := $(or $(filter-out both,$(MAKECMDGOALS)),all)
.PHONY: both all clean release install strip
all clean release install strip: both
both:
	$(MAKE) $(BOTH_GOALS) CONF_CAIRO=y
	$(MAKE) $(BOTH_GOALS) CONF_CAIRO=n
else
include $(TOPDIR)/mkcore/config.mk
include $(TOPDIR)/libex2/exgl.mk
ifeq ($(CONF_CAIRO),n)
RENDER_SUFFIX := _exgl
CONF_IMM_PACK ?= y
ifeq ($(CONF_IMM_PACK),y)
DFLAG += -DEX_IMAGE_PACK
else ifneq ($(CONF_IMM_PACK),n)
$(error CONF_IMM_PACK must be y or n)
endif
endif
ifneq ($(MAKECMDGOALS),clean)
ifneq ($(CONF_CAIRO)$(CONF_IMM_PACK),ny)
ifneq ($(CONF_IMM_BMP)$(CONF_IMM_PNG),yy)
$(error appdemo requires BMP and PNG for Cairo or EXGL without an image pack)
endif
endif
endif

# Should be setup first the toolchain.
# . /opt/fsl-imx-xwayland/5.15-kirkstone/environment-setup-cortexa9t2hf-neon-poky-linux-gnueabi
# . /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux

#############################################################################
# Make options

# make RELEASE_BUILD=y -j$(nproc)
# make CONF_X11=y -j$(nproc)
LINK_LIBEX2_AR = y

OBJDIR := $(OUTDIR)/$(TGTDIR)$(CONF)$(MACH)$(RENDER_SUFFIX)

DFLAG += -Wall
#DFLAG += -fshort-wchar
ifeq ($(RELEASE_BUILD), y)
DFLAG += -O2 -D_FORTIFY_SOURCE=2 -D_DEBUG -DDPRINT
else
DFLAG += -O0 -g -D_FORTIFY_SOURCE=0 -D_DEBUG -DDPRINT
endif
DFLAG += $(if $(filter _a64 _arm,$(MACH)),-DSTDCPP_EABI,)
ifeq ($(CONF_X11), y)
DFLAG += -DCONF_X11
endif
DFLAG += -DEX2DEMO
DFLAG += -DLOG_BACKTRACE=1
#DFLAG += -D_ADD_DEF_TEMPLATE_ # Keep the line.

CSRCS += $(sort $(wildcard src/*.c))
CCSRCS += $(sort $(wildcard src/*.cc))
CXXSRCS += $(sort $(wildcard src/*.cpp))
CXXSRCS += $(sort $(wildcard src/view/*.cpp))
#CXXSRCS += $(sort $(wildcard template/*.cpp)) # Keep the line.

COBJS = $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CSRCS))))
CXXOBJS = $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CCSRCS))))
CXXOBJS += $(addprefix $(OBJDIR)/, $(addsuffix .o, $(basename $(CXXSRCS))))

INCS += $(EXTK_INCS) -Isrc
ifeq ($(CONF_X11), y)
INCS += -I$(SDKTARGETSYSROOT)/usr/include/X11
endif
#INCS += -Itemplate/include # Keep the line.

LIBS += -L$(OUTDIR)
ifeq ($(CONF_X11), y)
LIBS += -lX11
endif
LIBS += -lpthread -lm
ifeq ($(CONF_CAIRO),y)
include $(TOPDIR)/mkcore/cairo.mk
endif
ifeq ($(LINK_LIBEX2_AR), y)
TARGET := $(OBJDIR)_a.bin
LIBS += $(RENDER_LIBS)
EX2_TARGET := target-ar
EX2_FILE := $(OUTDIR)/libex2$(CONF)$(MACH).a
ALIBS += $(EX2_FILE)
else
TARGET := $(OBJDIR).bin
EX2_TARGET := target-so
EX2_FILE := $(OUTDIR)/libex2$(CONF)$(MACH).so
LIBS += -lex2$(CONF)$(MACH) -Wl,-rpath,'$$ORIGIN'
endif
LIBS += $(CAIRO_LIBS)
#LIBS += -ltemplate # Keep the line.

#VPATH = . # deprecated
STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS) $(CPPFLAGS)
LDFLAGS = $(LIBS) -rdynamic
CXXFLAGS = $(CFLAGS) -std=c++17
include $(TOPDIR)/libex2/profile.mk
#CXXFLAGS = $(CFLAGS) -std=c++2a

#############################################################################
# Targets start here

all: $(TARGET)

ifeq ($(CONF_CAIRO),n)
FONT_TOOL := $(OBJDIR)/tools/exgl_bake
FONT_PACK := $(OBJDIR).fonts
BAKE_SOURCES := tools/exgl_bake.cpp
BAKE_PACKAGES := freetype2
ifeq ($(CONF_IMM_PACK),y)
IMAGE_PACK := $(OBJDIR).images
BAKE_SOURCES += tools/exgl_images.cpp $(addprefix ../libex2/extk/,eximage.cpp exim-io-bmp.cpp \
    exim-io-png.cpp exim-io-jpg.cpp exim-io-gif.cpp exim-io-tiff.cpp exgeomet.cpp) \
    ../libex2/exgl/exglbitmap.cpp \
    $(addprefix ../libex2/excu/,exiconv.cpp exobject.cpp explat.cpp explat_w32.cpp)
BAKE_FLAGS := -DEX_BAKE_IMAGES -DEX_NO_JPEG
BAKE_PACKAGES += libpng
$(TARGET): $(IMAGE_PACK)
$(IMAGE_PACK): $(FONT_TOOL) res/img/S01090.bmp res/img/S01051.PNG
	$(FONT_TOOL) --images $@.tmp $(filter-out $<,$^)
	mv -f $@.tmp $@
endif
$(TARGET): $(FONT_PACK)
$(FONT_TOOL): $(BAKE_SOURCES) $(wildcard ../libex2/excu/*.h ../libex2/exgl/*.h ../libex2/extk/*.h) Makefile $(PROFILE_STAMP)
	@mkdir -p $(dir $@)
	$(HOSTCXX) -std=c++17 -O2 $(EXTK_INCS) $(BAKE_FLAGS) $(BAKE_SOURCES) $$($(HOST_PKG_CONFIG) --cflags --libs $(BAKE_PACKAGES)) -o $@

$(FONT_PACK): $(FONT_TOOL) res/font/NanumGothic.ttf res/font/NanumGothicBold.ttf
	$(FONT_TOOL) res $@.tmp
	mv -f $@.tmp $@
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

# Also support standalone builds in a fresh OUTDIR. Request only the library
# that matches the selected link mode.
.PHONY: force-libex2
$(EX2_FILE): force-libex2
	$(MAKE) -C $(TOPDIR)/libex2/$(EX2_TARGET) all OUTDIR="$(OUTDIR)"

$(TARGET): $(COBJS) $(CXXOBJS) $(CAIRO_OBJ) $(EX2_FILE) Makefile
	$(CXX) $(COBJS) $(CXXOBJS) $(CAIRO_OBJ) $(ALIBS) $(LDFLAGS) -o $@

strip: all
	$(STRIP) -d $(TARGET)

clean:
	rm -fr $(OBJDIR)
	rm -f *.o *.err $(TARGET) $(OBJDIR).fonts $(OBJDIR).images

release: all strip

install: all strip
	@mkdir -p "$(PKGDIR)"
	cp -v $(TARGET) $(FONT_PACK) $(IMAGE_PACK) "$(PKGDIR)/"
ifeq ($(CONF_CAIRO),y)
	install -d "$(PKGDIR)/res/font" "$(PKGDIR)/res/img"
	install -m 0644 res/font/NanumGothic.ttf res/font/NanumGothicBold.ttf \
		res/font/NanumSquareB.ttf res/font/NanumSquareEB.ttf "$(PKGDIR)/res/font/"
	install -m 0644 res/img/S01090.bmp res/img/S01051.PNG "$(PKGDIR)/res/img/"
endif

GUI_TARGETS := $(TARGET)
include $(TOPDIR)/mkcore/depend.mk
endif
