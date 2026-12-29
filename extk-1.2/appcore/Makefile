#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
#

#############################################################################
# Tool Chain
TOPDIR := ..
include $(TOPDIR)/mkcore/config.mk

#############################################################################
# Make options
PLATFORM := $(if $(findstring mingw,$(shell $(CXX) -dumpmachine)),win32,linux)
OBJDIR := $(OUTDIR)/appcore_$(PLATFORM)$(MACH)
CORE := $(OUTDIR)/libec2_$(PLATFORM)$(MACH).a
TARGET := $(OBJDIR)_a.$(if $(filter win32,$(PLATFORM)),exe,bin)
CXXSRCS := $(sort $(wildcard src/*.cpp src/test/*.cpp))
CXXOBJS := $(addprefix $(OBJDIR)/,$(CXXSRCS:.cpp=.o))
FLAGS := -std=c++17 -Wall -Wextra $(EXCU_INCS) -Isrc -DEX_CORE_ONLY -pthread
ifeq ($(PLATFORM),win32)
FLAGS += -DWIN32
LDLIBS += -lws2_32
else
FLAGS += $(if $(filter _a64 _arm,$(MACH)),-DSTDCPP_EABI,)
endif
ifeq ($(RELEASE_BUILD),y)
FLAGS += -O2 -D_FORTIFY_SOURCE=2
else
FLAGS += -O0 -g -D_DEBUG -DDPRINT
endif
CHECK_ALLOC ?= y
ifeq ($(CHECK_ALLOC),y)
FLAGS += -DCOUNT_ALLOC
WRAP := -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free
endif
include $(TOPDIR)/libex2/profile.mk
BUILD := $(CXX) $(CPPFLAGS) $(FLAGS) $(CXXFLAGS)
STAMP := $(OBJDIR)/.flags

#############################################################################
# Targets start here
all release: $(TARGET)

# A recursive dry run prints the parent's archive rule without creating it.
ifeq ($(CORE_BUILT),y)
$(CORE):
	@test -f "$@"
else
$(CORE): FORCE
	$(MAKE) -C ../libex2 -f core.mk OUTDIR="$(OUTDIR)" all
endif

$(STAMP): FORCE
	@mkdir -p $(@D)
	@printf '%s\n' '$(subst ','"'"',$(BUILD) $(LDFLAGS) $(LDLIBS))' > $@.tmp
	@if cmp -s $@.tmp $@; then $(RM) $@.tmp; else mv -f $@.tmp $@; fi

$(OBJDIR)/%.o: %.cpp Makefile $(STAMP)
	@mkdir -p $(@D)
	$(BUILD) $(DEPFLAGS) -c $< -o $@

$(TARGET): $(CXXOBJS) $(CORE)
	$(CXX) $(CXXFLAGS) $(CXXOBJS) $(CORE) $(LDFLAGS) $(WRAP) -pthread $(LDLIBS) -o $@

test: $(TARGET)
	$(RUNNER) "$(TARGET)" --selftest

test-full: test
ifeq ($(PLATFORM),linux)
	bash tests/network.sh "$(TARGET)"
	bash tests/device.sh "$(TARGET)"
	bash tests/stress.sh "$(TARGET)"
else
	bash tests/win32.sh "$(TARGET)"
endif

install: $(TARGET)
	@mkdir -p "$(PKGDIR)"
	cp -f "$(TARGET)" "$(PKGDIR)/"

clean:
	$(RM) -r "$(OBJDIR)"
	$(RM) "$(TARGET)"

.PHONY: all release test test-full install clean FORCE
include $(TOPDIR)/mkcore/depend.mk
