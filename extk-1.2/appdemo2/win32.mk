#
# Copyleft 2007 C.H Park <execunix@gmail.com>
#

#############################################################################
# Tool Chain
TOPDIR := ..
include $(TOPDIR)/mkcore/extk-win32.mk

TEST := $(OBJDIR)/win32_test.exe
IME_TEST := $(OBJDIR)/ime_test.exe
TEXT_TEST := $(OBJDIR)/text_test.exe
TEXT_SOURCES := $(addprefix $(TOPDIR)/libextk/tests/,win32/text.cpp utf8.cpp hangul.cpp layout.cpp)
$(APPOBJS): DFLAG += -DEX2DEMO2

$(TARGET): $(APPOBJS) $(TOOLKIT) $(CORE)
	$(CXX) -mwindows $^ $(LDFLAGS) $(LIBS) -o $@

$(TEST): $(TOPDIR)/libextk/tests/appdemo2/win32.cpp win32.mk
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -mconsole -municode $< $(LDFLAGS) -luser32 -o $@

$(IME_TEST): $(TOPDIR)/libextk/tests/win32/ime.cpp $(TOOLKIT) $(CORE) win32.mk
	$(CXX) $(CXXFLAGS) -mconsole $< $(TOOLKIT) $(CORE) $(LDFLAGS) $(LIBS) -o $@

$(TEXT_TEST): $(TEXT_SOURCES) $(TOOLKIT) $(CORE) win32.mk
	$(CXX) $(CXXFLAGS) -mconsole $(TEXT_SOURCES) $(TOOLKIT) $(CORE) $(LDFLAGS) $(LIBS) -o $@

test: $(TARGET) $(TEST) $(IME_TEST) $(TEXT_TEST)
	$(RUNNER) "$(TEXT_TEST)"
	$(RUNNER) "$(IME_TEST)"
	@set -e; work=$$(mktemp -d); trap 'rm -rf -- "$$work"' EXIT; \
	    cd "$$work"; $(RUNNER) "$(TEST)" "$(TARGET)"
