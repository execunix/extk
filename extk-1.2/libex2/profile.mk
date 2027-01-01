# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0

# Other apps can derive from libex2 classes with compiler RTTI enabled.
CONF_RTTI ?= y
CONF_EXCEPTIONS ?= y
ifeq ($(CONF_RTTI),n)
override CXXFLAGS += -fno-rtti
else ifneq ($(CONF_RTTI),y)
$(error CONF_RTTI must be y or n)
endif
ifeq ($(CONF_EXCEPTIONS),n)
override CXXFLAGS += -fno-exceptions
else ifneq ($(CONF_EXCEPTIONS),y)
$(error CONF_EXCEPTIONS must be y or n)
endif

.DEFAULT_GOAL := all
PROFILE_STAMP := $(OBJDIR)/.cxx-profile
$(CXXOBJS): $(PROFILE_STAMP) $(TOPDIR)/libex2/profile.mk
PROFILE_VALUE := $(CONF_RTTI) $(CONF_EXCEPTIONS) $(CONF_IMM_BMP) $(CONF_IMM_PNG) $(CONF_IMM_JPEG) \
    $(CONF_IMM_GIF) $(CONF_IMM_TIFF) $(if $(filter appdemo,$(TGTDIR)),$(CONF_IMM_PACK))
$(eval $(call exRecord,$(PROFILE_STAMP),PROFILE_VALUE))
