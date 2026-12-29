# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0

# exgl_bake runs on the host. Yocto SDKs export the target pkg-config and sysroot.
HOSTCXX ?= g++
ifneq ($(and $(CONF_SDK),$(PKG_CONFIG_SYSROOT_DIR)),)
HOST_PKG_CONFIG ?= env -u PKG_CONFIG_SYSROOT_DIR -u PKG_CONFIG_PATH -u PKG_CONFIG_LIBDIR /usr/bin/pkg-config
else
HOST_PKG_CONFIG ?= pkg-config
endif

# The library has one EXGL ABI. Image codecs are independent of app drawing.
RENDER_LIBS :=
CONF_IMAGE_BMP ?= y
CONF_IMAGE_PNG ?= y
CONF_IMAGE_JPEG ?= y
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
