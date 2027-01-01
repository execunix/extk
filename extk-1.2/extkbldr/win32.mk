#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

#############################################################################
# Tool Chain
TOPDIR := ..
include $(TOPDIR)/mkcore/extk-win32.mk

INCS += $(shell $(PKG_CONFIG) --cflags zlib)
LIBS += -lcomdlg32 $(shell $(PKG_CONFIG) --libs zlib)
WORKFILES_TEST := $(OBJDIR)/workfiles_test.exe
TEXT_TESTS := $(addprefix $(OBJDIR)/,texteditor_test.exe textprint_test.exe textsession_test.exe)

$(TARGET): $(APPOBJS) $(CAIRO_OBJ) $(TOOLKIT) $(CORE)
	$(CXX) -mconsole $^ $(LDFLAGS) $(LIBS) -o $@

$(WORKFILES_TEST): test/workfiles_test.cpp $(OBJDIR)/src/workfiles.o $(CAIRO_OBJ) $(TOOLKIT) $(CORE)
	$(CXX) $(CXXFLAGS) -mconsole $^ $(LDFLAGS) $(LIBS) -o $@

$(TEXT_TESTS): $(OBJDIR)/%_test.exe: test/%_test.cpp $(OBJDIR)/src/%.o $(OBJDIR)/src/workfiles.o $(CAIRO_OBJ) $(TOOLKIT) $(CORE)
	$(CXX) $(CXXFLAGS) -mconsole $^ $(LDFLAGS) $(LIBS) -o $@

test: $(TARGET) $(WORKFILES_TEST) $(TEXT_TESTS)
	$(RUNNER) "$(WORKFILES_TEST)"
	@set -e; work=$$(mktemp -d); trap 'rm -rf -- "$$work"' EXIT; \
	    $(RUNNER) "$(OBJDIR)/texteditor_test.exe" "$$work/editor"; \
	    $(RUNNER) "$(OBJDIR)/textprint_test.exe" "$$work/print"; \
	    $(RUNNER) "$(OBJDIR)/textsession_test.exe" "$$work/session"
