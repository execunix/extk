# Copyleft 2007 C.H Park <execunix@gmail.com>

# Shared by libex2/target-{ar,so} and appdemo. Keep the original Cairo names.
RENDERER ?= exgl
RENDER_SUFFIX :=
RENDER_LIBS :=
CONF_IMAGE_BMP ?= y
ifeq ($(RENDERER),exgl)
RENDER_SUFFIX := _exgl
DFLAG += -DEX_RENDER_EXGL
CONF_RTTI ?= n
CONF_EXCEPTIONS ?= n
CONF_IMAGE_PACK ?= y
CONF_IMAGE_PNG ?= $(if $(filter n,$(CONF_IMAGE_PACK)),y,n)
CONF_IMAGE_JPEG ?= n
ifeq ($(CONF_IMAGE_PACK),y)
DFLAG += -DEX_IMAGE_PACK
else ifneq ($(CONF_IMAGE_PACK),n)
$(error CONF_IMAGE_PACK must be y or n)
endif
else ifeq ($(RENDERER),cairo)
CONF_IMAGE_PNG ?= y
CONF_IMAGE_JPEG ?= y
RENDER_LIBS += -lcairo -lpixman-1 -lfreetype -lfontconfig
RENDER_LIBS += -lcairo-gobject -lgio-2.0 -lgdk_pixbuf-2.0 -lgobject-2.0 -lglib-2.0
RENDER_LIBS += -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -lharfbuzz -latk-1.0
else
$(error RENDERER must be cairo or exgl)
endif

ifneq ($(words $(filter y n,$(CONF_IMAGE_BMP) $(CONF_IMAGE_PNG) $(CONF_IMAGE_JPEG))),3)
$(error CONF_IMAGE_BMP, CONF_IMAGE_PNG and CONF_IMAGE_JPEG must be y or n)
endif
ifeq ($(CONF_IMAGE_BMP),n)
DFLAG += -DEX_NO_BMP
endif
ifeq ($(CONF_IMAGE_PNG),y)
RENDER_LIBS += -lpng16 -lz
else
DFLAG += -DEX_NO_PNG
endif
ifeq ($(CONF_IMAGE_JPEG),y)
RENDER_LIBS += -ljpeg
else
DFLAG += -DEX_NO_JPEG
endif

EXGL_SIMD ?= auto
ifeq ($(EXGL_SIMD),scalar)
DFLAG += -DEXGL_SCALAR
else ifeq ($(EXGL_SIMD),packed)
DFLAG += -DEXGL_SCALAR -DEXGL_PACKED
else ifeq ($(EXGL_SIMD),neon)
DFLAG += -DEXGL_REQUIRE_NEON
else ifneq ($(EXGL_SIMD),auto)
$(error EXGL_SIMD must be auto, scalar, packed or neon)
endif

# Both backends use the bitmap kernels. Track mode changes in each object tree.
ifneq ($(filter libex2/target-ar libex2/target-so,$(TGTDIR)),)
.DEFAULT_GOAL := all
EXGL_OBJ := $(OUTDIR)/$(TGTDIR)$(CONF)$(MACH)$(RENDER_SUFFIX)
EXGL_STAMP := $(EXGL_OBJ)/.exgl-simd
$(EXGL_OBJ)/_/../exgl.o $(EXGL_OBJ)/_/../exglbitmap.o: $(EXGL_STAMP) ../renderer.mk
.PHONY: exgl-check-mode
$(EXGL_STAMP): exgl-check-mode
	@mkdir -p $(dir $@)
	@if ! printf '%s\n' "$(EXGL_SIMD)" | cmp -s - $@; then printf '%s\n' "$(EXGL_SIMD)" > $@; fi
endif
