#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

#############################################################################
# Tool Chain
TOPDIR := ..
include $(TOPDIR)/mkcore/config.mk

#############################################################################
# Make options
# make -C libex2 -f core.mk [RELEASE_BUILD=y] [all|test|install|clean]
# The GUI build uses its own objects. Neither configuration needs the other.
PLATFORM := $(if $(findstring mingw,$(shell $(CXX) -dumpmachine)),win32,linux)
OBJDIR := $(OUTDIR)/libex2/target-core_$(PLATFORM)$(MACH)
TARGET := $(OUTDIR)/libec2_$(PLATFORM)$(MACH).a
CXXSRCS := excallback.cpp exdebug.cpp exiconv.cpp exlink.cpp \
           exmemory.cpp exmodule.cpp exobject.cpp exoverlap.cpp explat.cpp exserial.cpp exsocket.cpp \
           exstream.cpp exthread.cpp extimer.cpp extools.cpp exwatch.cpp
CORE_FLAGS := -std=c++17 -Wall -Iexcu -DEX_CORE_ONLY -pthread
ifeq ($(PLATFORM),win32)
CXXSRCS += explat_w32.cpp exwatch_w32.cpp
CORE_FLAGS += -DWIN32
LDLIBS += -lws2_32
EXE := .exe
else
CXXSRCS += explat_posix.cpp
CORE_FLAGS += $(if $(filter _a64 _arm,$(MACH)),-DSTDCPP_EABI,)
endif
ifeq ($(RELEASE_BUILD),y)
CORE_FLAGS += -O2 -D_FORTIFY_SOURCE=2
else
CORE_FLAGS += -O0 -g -D_DEBUG -DDPRINT
endif
CXXOBJS := $(addprefix $(OBJDIR)/,$(CXXSRCS:.cpp=.o))
include profile.mk

# IOMUX_PPOLL changes the public ExWatch layout. Rebuild all core objects
# when the compiler or its flags change, even when reusing the same OUTDIR.
CORE_CXX = $(CXX) $(CPPFLAGS) $(CORE_FLAGS) $(CXXFLAGS)
CORE_STAMP := $(OBJDIR)/.core-flags
TEST_STAMP := $(OBJDIR)/.test-flags

#############################################################################
# Targets start here
all release: $(TARGET)

$(CORE_STAMP): private BUILD_FLAGS = $(CORE_CXX) -DLIBEX2
$(TEST_STAMP): private BUILD_FLAGS = $(TEST_FLAGS) $(LDFLAGS) $(LDLIBS)
.PHONY: check-core-flags
$(CORE_STAMP) $(TEST_STAMP): check-core-flags
	@mkdir -p $(@D)
	@printf '%s\n' '$(subst ','"'"',$(BUILD_FLAGS))' > $@.tmp
	@if cmp -s $@.tmp $@; then $(RM) $@.tmp; else mv -f $@.tmp $@; fi

$(OBJDIR)/%.o: excu/%.cpp core.mk $(CORE_STAMP)
	@mkdir -p $(@D)
	$(CORE_CXX) -DLIBEX2 $(DEPFLAGS) -c $< -o $@

$(TARGET): $(CXXOBJS) core.mk
	$(RM) $@.tmp
	$(AR) rcs $@.tmp $(CXXOBJS)
	mv -f $@.tmp $@

# Count calls from the executable and linked archive in the measured phase.
# Use CHECK_ALLOC=n with sanitizers or linkers without GNU --wrap.
CHECK_ALLOC ?= y
ifeq ($(CHECK_ALLOC),y)
TEST_FLAGS := -DCOUNT_ALLOC -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free
TEST_SUFFIX := -count
endif
TESTS := $(addprefix $(OBJDIR)/,$(addsuffix $(TEST_SUFFIX)$(EXE),core_runtime watch_common stream_fixed stream_storage))
$(TESTS): $(OBJDIR)/%$(TEST_SUFFIX)$(EXE): $(TOPDIR)/appdemo/tests/%.cpp $(TARGET) core.mk $(TEST_STAMP)
	$(CORE_CXX) -UNDEBUG $(TEST_FLAGS) -MT $@ -MMD -MP -MF $@.d $< $(TARGET) $(LDFLAGS) $(LDLIBS) -o $@
ifneq ($(MAKECMDGOALS),clean)
-include $(wildcard $(addsuffix .d,$(TESTS)))
endif

test: $(TESTS)
	@set -e; for program in $(TESTS); do $(RUNNER) "$$program"; done

install: $(TARGET)
	@mkdir -p "$(PKGDIR)"
	cp -f $(TARGET) "$(PKGDIR)/"

clean:
	$(RM) -r "$(OBJDIR)"
	$(RM) $(TARGET) $(TARGET).tmp

.PHONY: all release test install clean
include $(TOPDIR)/mkcore/depend.mk
