# |---------------------------------------------------------------------------|
# |
# | Laboratoire de vision et systemes numeriques
# | Departement de genie electrique et genie informatique
# | Universite Laval, Quebec, Canada
# |
# | Makefile to compile an Open Beagle binary (need gmake and perl).
# | 
# | Originally created by:   Frederic Loranger 
# | Modified by:             Marc Parizeau
# |                          Christian Gagne
# |
# |---------------------------------------------------------------------------|
#
# Targets: all, force, link, clean, cleanbin.
#

#
# ****************************************************************************
# Section to modify...
# ****************************************************************************
#

#
# The sources and binary names.
# Every C++ module ends with the file suffix given in the variable 
# cpp_suffix. (But don't put the suffix in the modules name bellow!) 
#

binary  = spambase-debug
modules = EphemeralPercent \
          EqualTo \
          IfThenElse \
          LessThan \
          SpambaseEvalOp \
          SpambaseMain

#
# Directories and cpp suffix.
#

cpp_suffix := cpp
bin_prefix := ./bin
obj_prefix := ./.objdbg
dep_prefix := ./.objdbg
src_prefix := ./src
inc_prefix := ./include

#
# Compilation flags included from file bellow.
#

include ../../../../beagle-debug.make

CFLAGS    +=
DCFLAGS   +=
OCFLAGS   +=
CPPFLAGS  +=
LIBSFLAGS +=
LDFLAGS   +=

ifeq ($(optimize),1)
  CFLAGS += $(OCFLAGS)
endif
ifeq ($(debug),1)
  CFLAGS += $(DCFLAGS)
endif


#
# ****************************************************************************
# DO NOT MODIFY THE FOLLOWING LINES...
# ****************************************************************************
#

file_bin  := $(addprefix $(bin_prefix)/,$(binary))
modules_o := $(addsuffix .o,$(modules))
files_o   := $(addprefix $(obj_prefix)/,$(modules_o))
modules_d := $(addsuffix .d,$(modules))
files_d   := $(addprefix $(dep_prefix)/,$(modules_d))

bin_perl  := $(bin_prefix)
bin_perl  := $(subst /,\/,$(subst .,\.,$(bin_perl)))
obj_perl  := $(obj_prefix)
obj_perl  := $(subst /,\/,$(subst .,\.,$(obj_perl)))
dep_perl  := $(dep_prefix)
dep_perl  := $(subst /,\/,$(subst .,\.,$(dep_perl)))

.PHONY: all force link clean cleanbin

all: $(file_bin)
	@echo "Binary done..."

force: clean all

link: cleanbin all

clean:
	rm -f $(files_o)
	rm -f $(files_d)
	@echo "Directories cleaned..."

cleanbin:
	rm -f $(bin_prefix)/$(binary)
	@echo "Binary erased..."

$(file_bin): $(files_o)
	@echo "Linking " $(file_bin)
	$(CXX) -o $(file_bin) $(LIBSFLAGS) $(files_o) $(LDFLAGS)

$(obj_prefix)/%.o: $(src_prefix)/%.$(cpp_suffix)
	@echo "Compiling " $<
	$(CXX) $< -c $(CFLAGS) -I$(inc_prefix) $(CPPFLAGS) -o $(obj_prefix)/$*.o

$(dep_prefix)/%.d: $(src_prefix)/%.$(cpp_suffix)
	@echo "Generating the dependencies for " $<
	$(GPP) -MM $< -I$(inc_prefix) $(CPPFLAGS) | $(PERL) -p -e 's/(.+\.o)(\: )(.+\.$(cpp_suffix))/$(obj_perl)\/$$1 $(dep_perl)\/$(notdir $@)$$2$$3/g;' > $@

-include $(files_d)
