#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
#

#############################################################################
# Tool Chain
TOPDIR := ..
include $(TOPDIR)/mkcore/extk-win32.mk

TEST := $(OBJDIR)/win32_test.exe
MESSAGE_TEST := $(OBJDIR)/message_test.exe
IME_TEST := $(OBJDIR)/ime_test.exe
TEXT_TEST := $(OBJDIR)/text_test.exe
TEXT_SOURCES := $(addprefix $(TOPDIR)/libex2/exux/tests/,win32/text.cpp utf8.cpp hangul.cpp layout.cpp)
$(APPOBJS): DFLAG += -DEX2DEMO2

$(TARGET): $(APPOBJS) $(CAIRO_OBJ) $(TOOLKIT) $(CORE)
	$(CXX) -mwindows $^ $(LDFLAGS) $(LIBS) -o $@

$(TEST): $(TOPDIR)/libex2/exux/tests/appdemo2/win32.cpp win32.mk
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -mconsole -municode $< $(LDFLAGS) -luser32 -lgdi32 -o $@

$(MESSAGE_TEST): $(TOPDIR)/libex2/exux/tests/win32/message.cpp $(CAIRO_OBJ) $(TOOLKIT) $(CORE) win32.mk
	$(CXX) $(CXXFLAGS) -mconsole $< $(CAIRO_OBJ) $(TOOLKIT) $(CORE) $(LDFLAGS) $(LIBS) -o $@

$(IME_TEST): $(TOPDIR)/libex2/exux/tests/win32/ime.cpp $(CAIRO_OBJ) $(TOOLKIT) $(CORE) win32.mk
	$(CXX) $(CXXFLAGS) -mconsole $< $(CAIRO_OBJ) $(TOOLKIT) $(CORE) $(LDFLAGS) $(LIBS) -o $@

$(TEXT_TEST): $(TEXT_SOURCES) $(CAIRO_OBJ) $(TOOLKIT) $(CORE) win32.mk
	$(CXX) $(CXXFLAGS) -mconsole $(TEXT_SOURCES) $(CAIRO_OBJ) $(TOOLKIT) $(CORE) $(LDFLAGS) $(LIBS) -o $@

test: $(TARGET) $(TEST) $(MESSAGE_TEST) $(IME_TEST) $(TEXT_TEST)
	$(RUNNER) "$(MESSAGE_TEST)"
	$(RUNNER) "$(TEXT_TEST)"
	$(RUNNER) "$(IME_TEST)"
	@set -e; work=$$(mktemp -d); trap 'rm -rf -- "$$work"' EXIT; \
	    cd "$$work"; $(RUNNER) "$(TEST)" "$(TARGET)" $(WIN32_TEST_ARGS)
