#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#

ifneq ($(MAKECMDGOALS),clean)

DEPFILES := $(CSRCS:%.c=$(OBJDIR)/%.d)
DEPFILES += $(CCSRCS:%.cc=$(OBJDIR)/%.d)
DEPFILES += $(CXXSRCS:%.cpp=$(OBJDIR)/%.d)
# Keep -MT and its target together. MSYS2 otherwise rewrites /c/... to
# C:/... and make no longer matches the dependency to its object rule.
DEPFLAGS = -MT$@ -MMD -MP -MF $(OBJDIR)/$*.d

# Rebuild C++ objects when the common configuration or dependency paths change.
$(addprefix $(OBJDIR)/,$(CXXSRCS:%.cpp=%.o)): $(TOPDIR)/mkcore/config.mk

# Keep console-only definitions and host tools outside the GUI build.
ifneq ($(GUI_TARGETS),)
GUI_DEFINES := $(subst -U ,-U,$(subst -D ,-D,$(strip $(CXXFLAGS))))
ifneq ($(filter -DEX_CORE_ONLY -DEX_CORE_ONLY=%,$(GUI_DEFINES)),)
$(error EX_CORE_ONLY requires libec2, not a GUI target)
endif
# Clients sharing the class hierarchy need the same RTTI mode. Apps with
# catch handlers keep exception support even with a reduced library profile.
ifeq ($(CONF_RTTI),n)
ifndef PROFILE_STAMP
CXXFLAGS += -fno-rtti
endif
endif
GUI_COMPILE := $(CC) $(CFLAGS) | $(CXX) $(CXXFLAGS) $(CAIRO_INCS)
GUI_INPUTS := $(sort $(COBJS) $(CXXOBJS) $(APPOBJS) $(EXUX_OBJS) $(CAIRO_OBJ))
$(eval $(call exRecord,$(OBJDIR)/.gui-compile,GUI_COMPILE))
$(eval $(call exRecord,$(OBJDIR)/.gui-inputs,GUI_INPUTS))
$(DEPFILES:.d=.o) $(CAIRO_OBJ): $(OBJDIR)/.gui-compile
$(GUI_TARGETS): $(OBJDIR)/.gui-inputs

# Standalone generated applications can use prebuilt Linux archives. Publish
# only their public settings, never the producer's build paths or private flags.
ifneq ($(GUI_ARCHIVE),)
GUI_PPOLL := $(lastword $(filter -DIOMUX_PPOLL -DIOMUX_PPOLL=% -UIOMUX_PPOLL,$(GUI_DEFINES)))
GUI_RTTI := $(lastword $(filter -frtti -fno-rtti,$(CXXFLAGS)))
GUI_ABI := $(CONF)$(MACH) $(if $(filter y,$(RELEASE_BUILD)),release,debug) \
           $(if $(filter -D%,$(GUI_PPOLL)),ppoll,epoll) $(if $(filter -fno-rtti,$(GUI_RTTI)),no-rtti,rtti)
# Stripping an archive changes its timestamp but leaves the ABI intact.
# Parallel consumers must not rewrite the same settings after a release build.
$(eval $(call exRecord,$(GUI_ARCHIVE).abi,GUI_ABI))
$(GUI_ARCHIVE).abi: | $(GUI_ARCHIVE)
endif
endif

$(DEPFILES):
-include $(wildcard $(DEPFILES))

endif

# $(info )
$(info OBJDIR = $(OBJDIR))
# $(info DFLAG = $(DFLAG))
# $(info ARCH = $(ARCH))
$(info )
