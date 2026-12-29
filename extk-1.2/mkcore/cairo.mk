#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

# The executable owns the optional native painter and its Cairo context.
# Keep the adapter out of the toolkit archives and shared libraries.
ifeq ($(filter -DCONF_CAIRO=1,$(DFLAG)),)
DFLAG += -DCONF_CAIRO=1
endif
CAIRO_OBJ := $(OBJDIR)/appcommon/appgl.o
CAIRO_LIBS := -lcairo -lpixman-1 -lfreetype -lfontconfig
CAIRO_INCS := -I$(SDKTARGETSYSROOT)/usr/include/cairo -I$(SDKTARGETSYSROOT)/usr/include/freetype2
ifeq ($(CONF),_win32)
CAIRO_INCS :=
endif

.DEFAULT_GOAL := all
$(CAIRO_OBJ): $(TOPDIR)/appcommon/appgl.cpp $(TOPDIR)/mkcore/cairo.mk $(TOPDIR)/mkcore/config.mk Makefile
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CAIRO_INCS) -MMD -MP -MF $(@:.o=.d) -MT$@ -c $< -o $@

-include $(CAIRO_OBJ:.o=.d)
