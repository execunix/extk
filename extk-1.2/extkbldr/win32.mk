#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

#############################################################################
# Tool Chain
TOPDIR := ..
include $(TOPDIR)/mkcore/extk-win32.mk

LIBS += -lcomdlg32
WORKFILES_TEST := $(OBJDIR)/workfiles_test.exe
EDITOR_TEST := $(OBJDIR)/texteditor_test.exe

$(TARGET): $(APPOBJS) $(CAIRO_OBJ) $(TOOLKIT) $(CORE)
	$(CXX) -mconsole $^ $(LDFLAGS) $(LIBS) -o $@

$(WORKFILES_TEST): test/workfiles_test.cpp $(OBJDIR)/src/workfiles.o $(CAIRO_OBJ) $(TOOLKIT) $(CORE)
	$(CXX) $(CXXFLAGS) -mconsole $^ $(LDFLAGS) $(LIBS) -o $@

$(EDITOR_TEST): test/texteditor_test.cpp $(OBJDIR)/src/texteditor.o $(OBJDIR)/src/workfiles.o $(CAIRO_OBJ) $(TOOLKIT) $(CORE)
	$(CXX) $(CXXFLAGS) -mconsole $^ $(LDFLAGS) $(LIBS) -o $@

test: $(TARGET) $(WORKFILES_TEST) $(EDITOR_TEST)
	$(RUNNER) "$(WORKFILES_TEST)"
	@set -e; work=$$(mktemp -d); trap 'rm -rf -- "$$work"' EXIT; \
	    $(RUNNER) "$(EDITOR_TEST)" "$$work"
