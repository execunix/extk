#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

# Only the application chooses the native painter. Both paths use EXGL widgets.
ifeq ($(CONF_CAIRO),y)
include $(TOPDIR)/mkcore/cairo.mk
else ifeq ($(CONF_CAIRO),n)
DFLAG += -DCONF_CAIRO=0
else
$(error CONF_CAIRO must be y or n)
endif

ifneq ($(CONF),_win32)
INCS += $(CAIRO_INCS)
# Only static clients that use text search pull in ICU regular expressions.
# SDK linkers may keep every shared library unless told otherwise.
ifneq ($(filter %.a,$(TK_FILE) $(TOOLKIT)),)
LIBS += -Wl,--push-state,--as-needed -licui18n -Wl,--pop-state -licuuc -licudata
endif
LIBS += $(filter-out -lfreetype,$(CAIRO_LIBS)) -lfreetype

# SDK environments export flags to recursive makes. Capture them before the
# app adds its own defines and paths so parallel apps share one widget build.
$(TK_FILE) $(TOOLKIT): private CFLAGS := $(CFLAGS)
$(TK_FILE) $(TOOLKIT): private CXXFLAGS := $(CXXFLAGS)
$(TK_FILE) $(TOOLKIT): private LDFLAGS := $(LDFLAGS)
endif
