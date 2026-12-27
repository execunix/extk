#
# Copyleft 2007 C.H Park <execunix@gmail.com>
#

#############################################################################
# Tool Chain
TOPDIR := ..
# Keep the Cairo ABI and ship a separate EXGL executable and font pack.
RENDERER ?= exgl
ifeq ($(RENDERER),both)
all clean release install strip: cairo exgl
cairo exgl:
	$(MAKE) $(or $(MAKECMDGOALS),all) RENDERER=$@
.PHONY: all clean release install strip cairo exgl
else
include $(TOPDIR)/mkcore/config.mk
include $(TOPDIR)/libex2/renderer.mk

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

INCS += -I../libex2 -Isrc
ifeq ($(CONF_X11), y)
INCS += -I$(SDKTARGETSYSROOT)/usr/include/X11
endif
#INCS += -Itemplate/include # Keep the line.

LIBS += -L$(OUTDIR)
ifeq ($(CONF_X11), y)
LIBS += -lX11
endif
LIBS += -lpthread -lm
ifeq ($(LINK_LIBEX2_AR), y)
TARGET := $(OBJDIR)_a.bin
LIBS += $(RENDER_LIBS)
EX2_TARGET := target-ar
EX2_FILE := $(OUTDIR)/libex2$(CONF)$(MACH)$(RENDER_SUFFIX).a
ALIBS += $(EX2_FILE)
else
TARGET := $(OBJDIR).bin
EX2_TARGET := target-so
EX2_FILE := $(OUTDIR)/libex2$(CONF)$(MACH)$(RENDER_SUFFIX).so
LIBS += -lex2$(CONF)$(MACH)$(RENDER_SUFFIX)
endif
#LIBS += -ltemplate # Keep the line.

#VPATH = . # deprecated
STRIP ?= $(CCPREFIX)strip

CFLAGS = $(DFLAG) $(INCS)
LDFLAGS = $(LIBS) -rdynamic
CXXFLAGS = $(CFLAGS) -std=c++17
include $(TOPDIR)/libex2/profile.mk
#CXXFLAGS = $(CFLAGS) -std=c++2a

#############################################################################
# Targets start here

all: $(TARGET)

ifeq ($(RENDERER),exgl)
# Native tool, even when the application is cross-compiled.
HOSTCXX ?= g++
HOST_PKG_CONFIG ?= pkg-config
FONT_TOOL := $(OBJDIR)/tools/exgl_bake
FONT_PACK := $(OBJDIR).fonts
BAKE_SOURCES := tools/exgl_bake.cpp
BAKE_PACKAGES := freetype2
ifeq ($(CONF_IMAGE_PACK),y)
IMAGE_PACK := $(OBJDIR).images
BAKE_SOURCES += tools/exgl_images.cpp $(addprefix ../libex2/,eximage.cpp exim-io-bmp.cpp \
    exim-io-png.cpp exim-io-jpg.cpp exglbitmap.cpp exgeomet.cpp extools.cpp exiconv.cpp exobject.cpp)
BAKE_FLAGS := -DEX_BAKE_IMAGES -DEX_RENDER_EXGL -DEX_NO_JPEG
BAKE_PACKAGES += libpng
$(TARGET): $(IMAGE_PACK)
$(IMAGE_PACK): $(FONT_TOOL) res/img/S01090.bmp res/img/S01051.PNG
	$(FONT_TOOL) --images $@.tmp $(filter-out $<,$^)
	mv -f $@.tmp $@
else ifneq ($(CONF_IMAGE_BMP)$(CONF_IMAGE_PNG),yy)
$(error appdemo without an image pack requires BMP and PNG)
endif
$(TARGET): $(FONT_PACK)
$(FONT_TOOL): $(BAKE_SOURCES) $(wildcard ../libex2/*.h) Makefile $(PROFILE_STAMP)
	@mkdir -p $(dir $@)
	$(HOSTCXX) -std=c++17 -O2 $(BAKE_FLAGS) $(BAKE_SOURCES) $$($(HOST_PKG_CONFIG) --cflags --libs $(BAKE_PACKAGES)) -o $@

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
# that matches the selected renderer and link mode.
.PHONY: force-libex2
$(EX2_FILE): force-libex2
	$(MAKE) -C $(TOPDIR)/libex2/$(EX2_TARGET) all RENDERER=$(RENDERER) OUTDIR="$(OUTDIR)"

$(TARGET): $(COBJS) $(CXXOBJS) $(EX2_FILE) Makefile
	$(CXX) $(COBJS) $(CXXOBJS) $(ALIBS) $(LDFLAGS) -o $@

strip: all
	$(STRIP) -d $(TARGET)

clean:
	rm -fr $(OBJDIR)
	rm -f *.o *.err $(TARGET) $(OBJDIR).fonts $(OBJDIR).images

release: all strip

install: all strip
	@mkdir -p $(PKGDIR)
	cp -v $(TARGET) $(FONT_PACK) $(IMAGE_PACK) $(PKGDIR)/

include $(TOPDIR)/mkcore/depend.mk
endif
