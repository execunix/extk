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

$(DEPFILES):
-include $(wildcard $(DEPFILES))

endif

# $(info )
$(info OBJDIR = $(OBJDIR))
# $(info DFLAG = $(DFLAG))
# $(info ARCH = $(ARCH))
$(info )
