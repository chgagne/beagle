# |---------------------------------------------------------------------------|
# |
# | Laboratoire de vision et systemes numeriques
# | Departement de genie electrique et genie informatique
# | Universite Laval, Quebec, Canada
# |
# | Makefile to compile the Open Beagle library (need gmake and perl).
# | 
# | Originally created by:   Frederic Loranger 
# | Modified by:             Marc Parizeau
# |                          Christian Gagne
# |
# |---------------------------------------------------------------------------|
#
# Options: all, force, clean.
#
#
# ****************************************************************************
# Section to modify...
# ****************************************************************************
#

#
# The sources and library names.
# Every C++ module ends with the file suffix given in the variable 
# cpp_suffix. (But don't put the suffix in the modules name bellow!) 
#

library = beagle-$(BEAGLE_VERSION)
modules = Allocator \
          AssertException \
          BadCastException \
          CalculateStatsOp \
          Context \
          Container \
          ContainerAllocator \
          CrossoverOp \
          Deme \
          DisplayStatsOp \
          EvaluationOp \
          Evolver \
          Exception \
          Fitness \
          GenerationStats \
          IfThenElseOp \
          Individual \
          IndividualAlloc \
          InitializationOp \
          IntegerVector \
          InternalException \
          IOException \
          Map \
          MaxGenerationTermOp \
          MeasureStats \
          MigrationOp \
          MutationOp \
          Object \
          ObjectException \
          Operator \
          PipedInputStream \
          PipedOutputStream \
          PopulationStats \
          Randomizer \
          RandomizerNR \
          RandomRingMigrationOp \
          ReadMilestoneOp \
          ReadParametersOp \
          Register \
          SelectionOp \
          SimpleFitness \
          SteadyStateOp \
          System \
          TargetedException \
          TerminationOp \
          TournamentSelectionOp \
          ValidationException \
          Vivarium \
          WriteMilestoneOp

#
# Directories and cpp suffix.
#

cpp_suffix := cpp
lib_prefix := ./lib
obj_prefix := ./.objdbg
dep_prefix := ./.objdbg
src_prefix := ./src
inc_prefix := ./include

#
# Compilation flags included from file bellow.
#

include ../beagle-debug.make

CFLAGS    +=
DCFLAGS   +=
OCFLAGS   +=
CPPFLAGS  +=

ifeq ($(optimize),1)
  CFLAGS += $(OCFLAGS)
endif
ifeq ($(debug),1)
  CFLAGS += $(DCFLAGS)
endif
ifeq ($(shared),1)
  CFLAGS += $(PIC)
endif


#
# ****************************************************************************
# DO NOT MODIFY THE FOLLOWING LINES...
# ****************************************************************************
#

modules_o := $(addsuffix .o,$(modules))
files_o   := $(addprefix $(obj_prefix)/,$(modules_o))
modules_d := $(addsuffix .d,$(modules))
files_d   := $(addprefix $(dep_prefix)/,$(modules_d))
file_lib  := $(addprefix $(lib_prefix)/,lib$(library))

obj_perl := $(obj_prefix)
obj_perl := $(subst /,\/,$(subst .,\.,$(obj_perl)))
dep_perl := $(dep_prefix)
dep_perl := $(subst /,\/,$(subst .,\.,$(dep_perl)))

.PHONY: all force clean

all: $(file_lib)
	@echo "Library done..."

force: clean all

clean:
	rm -f $(files_o)
	rm -f $(files_d)
	@echo "Directories cleaned..."	

$(file_lib): $(files_o)
	@echo "Building library" $(library)
ifeq ($(static),1)
	$(AR) $(ARFLAGS) $(file_lib).a $(files_o)
	chmod 644 $(file_lib).a
endif
ifeq ($(shared),1)
	$(CC) $(SOFLAGS) -o $(file_lib).so $(files_o)
	chmod 644 $(file_lib).so
endif


$(obj_prefix)/%.o: $(src_prefix)/%.$(cpp_suffix)
	@echo "Compiling " $<
	$(CXX) $< -c $(CFLAGS) -I$(inc_prefix) $(CPPFLAGS) -o $(obj_prefix)/$*.o

$(dep_prefix)/%.d: $(src_prefix)/%.$(cpp_suffix)
	@echo "Generating the dependencies for " $<
	$(GPP) -MM $< -I$(inc_prefix) $(CPPFLAGS) | $(PERL) -p -e 's/(.+\.o)(\: )(.+\.$(cpp_suffix))/$(obj_perl)\/$$1 $(dep_perl)\/$(notdir $@)$$2$$3/g;' > $@

-include $(files_d)
