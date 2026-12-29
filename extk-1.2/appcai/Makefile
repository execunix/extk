#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
#

#############################################################################
# Tool Chain

TOPDIR := ..
CONF_X11 ?= y
PKG_CONFIG ?= pkg-config
APPCAI_MEDIA ?= auto
TESTSRCS := tests/env_test.cpp tests/view_test.cpp tests/media_test.cpp

ifeq ($(CONF_SDK),MSYS64)
include $(TOPDIR)/mkcore/extk-win32.mk
EXE := .exe
# extk-win32.mk already includes depend.mk for the application and toolkit.
TESTDEPS := $(addprefix $(OBJDIR)/,$(TESTSRCS:.cpp=.d))
$(TESTDEPS):
-include $(wildcard $(TESTDEPS))
else
include $(TOPDIR)/mkcore/config.mk
TARGET := $(OBJDIR)_a.bin
TOOLKIT := $(OUTDIR)/libextk$(CONF)$(MACH).a
CORE := $(OUTDIR)/libex2$(CONF)$(MACH).a
APPSRCS := $(sort $(wildcard src/*.cpp src/view/*.cpp))
APPOBJS := $(addprefix $(OBJDIR)/,$(APPSRCS:.cpp=.o))
CXXSRCS := $(APPSRCS) $(TESTSRCS)
DFLAG := -Wall $(if $(filter y,$(RELEASE_BUILD)),-O2 -D_FORTIFY_SOURCE=2,-O0 -g -D_DEBUG -DDPRINT)
DFLAG += $(if $(filter _a64 _arm,$(MACH)),-DSTDCPP_EABI)
INCS := $(EXUX_INCS) -Isrc -I$(SDKTARGETSYSROOT)/usr/include/cairo
INCS += -I$(SDKTARGETSYSROOT)/usr/include/pixman-1
ifeq ($(CONF_X11),y)
DFLAG += -DCONF_X11
LIBS += -lX11
endif
LIBS += -lcairo -lpthread -lm -lz -lpng16 -ljpeg -lpixman-1 -lfreetype -lfontconfig
LIBS += -lharfbuzz -licui18n -licuuc -licudata
include $(TOPDIR)/mkcore/cairo.mk
CXXFLAGS += $(DFLAG) $(INCS) $(CPPFLAGS) -std=c++17
endif

#############################################################################
# Make options

MEDIA_PKGS := libavformat libavcodec libavutil libswscale libswresample sdl2
MEDIA_CHECK := 'libavformat >= 59' 'libavcodec >= 59' 'libavutil >= 57.28' \
               'libswscale >= 6' 'libswresample >= 4.7' 'sdl2 >= 2.0.16'
MEDIA := n
ifneq ($(MAKECMDGOALS),clean)
ifneq ($(APPCAI_MEDIA),n)
ifneq ($(filter auto y,$(APPCAI_MEDIA)),$(APPCAI_MEDIA))
$(error Set APPCAI_MEDIA to auto, y or n)
endif
ifeq ($(shell $(PKG_CONFIG) --exists $(MEDIA_CHECK) 2>/dev/null && echo y),y)
MEDIA := y
MEDIA_FLAGS := -DAPPCAI_MEDIA $(shell $(PKG_CONFIG) --cflags $(MEDIA_PKGS))
MEDIA_LIBS := $(filter-out -lmingw32 -lSDL2main -mwindows,$(shell $(PKG_CONFIG) --libs $(MEDIA_PKGS)))
else ifeq ($(APPCAI_MEDIA),y)
$(error Playback requires FFmpeg 5.1+ and SDL2 2.0.16+ development files via pkg-config)
else
$(warning FFmpeg 5.1+ or SDL2 unavailable. Building the camera grid without playback)
endif
endif
endif

ENV_TEST := $(OBJDIR)/env_test$(EXE)
VIEW_TEST := $(OBJDIR)/view_test$(EXE)
MEDIA_TEST := $(OBJDIR)/media_test$(EXE)
TESTOBJS := $(addprefix $(OBJDIR)/,$(TESTSRCS:.cpp=.o))
GUI_LIBS = $(CAIRO_OBJ) $(TOOLKIT) $(CORE) $(LIBS) $(MEDIA_LIBS) $(LDLIBS)
STRIP ?= $(CCPREFIX)strip

#############################################################################
# Targets start here

all: $(TARGET)

ifneq ($(CONF_SDK),MSYS64)
$(OBJDIR)/%.o: %.cpp $(OBJDIR)/%.d
	@mkdir -p $(dir $@)
	$(CXX) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

# libextk also refreshes the matching libex2 archive.
$(TOOLKIT): force-libextk
	$(MAKE) -C $(TOPDIR)/libex2/exux target-ar CONF_X11=$(CONF_X11) OUTDIR="$(OUTDIR)"

clean:
	$(RM) -r $(OBJDIR) $(TARGET)

GUI_TARGETS := $(TARGET)
include $(TOPDIR)/mkcore/depend.mk
endif

# Invalidate the affected objects when pkg-config availability changes.
$(OBJDIR)/.media-$(MEDIA):
	@mkdir -p $(dir $@)
	@$(RM) $(OBJDIR)/.media-y $(OBJDIR)/.media-n
	@touch $@

$(APPOBJS) $(TESTOBJS): Makefile
$(OBJDIR)/src/ffctx.o $(OBJDIR)/tests/media_test.o: $(OBJDIR)/.media-$(MEDIA)
$(OBJDIR)/src/ffctx.o $(OBJDIR)/tests/media_test.o: CXXFLAGS += $(MEDIA_FLAGS)

$(TARGET): $(APPOBJS) $(CAIRO_OBJ) $(TOOLKIT) $(if $(EXE),$(CORE))
	$(CXX) $(LDFLAGS) $(if $(EXE),-municode) $(APPOBJS) $(GUI_LIBS) -o $@

$(ENV_TEST): $(OBJDIR)/tests/env_test.o $(OBJDIR)/src/env.o
	$(CXX) $(LDFLAGS) $^ -o $@

VIEWOBJS := $(filter-out $(OBJDIR)/src/camee.o,$(APPOBJS)) $(OBJDIR)/tests/view_test.o
$(VIEW_TEST): $(VIEWOBJS) $(CAIRO_OBJ) $(TOOLKIT) $(if $(EXE),$(CORE))
	$(CXX) $(LDFLAGS) $(VIEWOBJS) $(GUI_LIBS) -o $@

$(MEDIA_TEST): $(OBJDIR)/tests/media_test.o $(OBJDIR)/src/ffctx.o
	$(CXX) $(LDFLAGS) $^ $(MEDIA_LIBS) -pthread -o $@

test: $(TARGET) $(ENV_TEST) $(VIEW_TEST) $(if $(filter y,$(MEDIA)),$(MEDIA_TEST))
	$(ENV_TEST)
	DISPLAY= $(VIEW_TEST)
	@printf '[VIEW]\nCOL=1\nROW=1\n' > $(OBJDIR)/test.ini
ifeq ($(MEDIA),y)
	SDL_AUDIODRIVER=dummy $(MEDIA_TEST)
	@printf 'P6\n2 2\n255\nabcdefghijkl' > $(OBJDIR)/test.ppm
	@printf '[CAM-0]\nURL=test.ppm\n' >> $(OBJDIR)/test.ini
endif
	cd $(OBJDIR) && DISPLAY= $(TARGET) --config test.ini --snapshot test.png
	@test -s $(OBJDIR)/test.png

strip: all
	$(STRIP) -d $(TARGET)

release: strip

install: all strip
	@mkdir -p $(PKGDIR)
	cp -v $(TARGET) $(PKGDIR)/

.PHONY: all clean release install strip force-libextk test
