# |---------------------------------------------------------------------------|
# |
# | Laboratoire de vision et systemes numeriques
# | Departement de genie electrique et genie informatique
# | Universite Laval, Quebec, Canada
# |
# | To compile and manage the Open BEAGLE GP framework examples.
# | 
# | Created by: Christian Gagne
# |
# |---------------------------------------------------------------------------|
#
# Compilations profile: debug, optimize, static, shared.
# Targets: all force clean ci co lock rcs.
#

.PHONY: debug force clean link fast forcefast cleanfast linkfast

debug:
	@echo "Building Open Beagle GP examples (debug)..."
	@cd ./symbreg  && $(MAKE) -f symbreg-debug.make all
	@cd ./symbreg  && $(MAKE) -f symbregss-debug.make all
	@cd ./parity   && $(MAKE) -f parity-debug.make all
	@cd ./spambase && $(MAKE) -f spambase-debug.make all
	@echo

clean:
	@echo "Cleaning Open Beagle GP examples (debug)..."
	@cd ./symbreg  && $(MAKE) -f symbreg-debug.make clean
	@cd ./symbreg  && $(MAKE) -f symbregss-debug.make clean
	@cd ./parity   && $(MAKE) -f parity-debug.make clean
	@cd ./spambase && $(MAKE) -f spambase-debug.make clean
	@echo

force:
	@echo "Rebuilding all Open Beagle GP examples (debug)..."
	@cd ./symbreg  && $(MAKE) -f symbreg-debug.make force
	@cd ./symbreg  && $(MAKE) -f symbregss-debug.make force
	@cd ./parity   && $(MAKE) -f parity-debug.make force
	@cd ./spambase && $(MAKE) -f spambase-debug.make force
	@echo

link:
	@echo "Linking all Open Beagle GP examples (debug)..."
	@cd ./symbreg  && $(MAKE) -f symbreg-debug.make link
	@cd ./symbreg  && $(MAKE) -f symbregss-debug.make link
	@cd ./parity   && $(MAKE) -f parity-debug.make link
	@cd ./spambase && $(MAKE) -f spambase-debug.make link
	@echo

fast:
	@echo "Building Open Beagle GP examples..."
	@cd ./symbreg  && $(MAKE) -f symbreg.make all
	@cd ./symbreg  && $(MAKE) -f symbregss.make all
	@cd ./parity   && $(MAKE) -f parity.make all
	@cd ./spambase && $(MAKE) -f spambase.make all
	@echo

cleanfast:
	@echo "Cleaning Open Beagle GP examples..."
	@cd ./symbreg  && $(MAKE) -f symbreg.make clean
	@cd ./symbreg  && $(MAKE) -f symbregss.make clean
	@cd ./parity   && $(MAKE) -f parity.make clean
	@cd ./spambase && $(MAKE) -f spambase.make clean
	@echo

forcefast:
	@echo "Rebuilding all Open Beagle GP examples..."
	@cd ./symbreg  && $(MAKE) -f symbreg.make force
	@cd ./symbreg  && $(MAKE) -f symbregss.make force
	@cd ./parity   && $(MAKE) -f parity.make force
	@cd ./spambase && $(MAKE) -f spambase.make force
	@echo

linkfast:
	@echo "Linking all Open Beagle GP examples..."
	@cd ./symbreg  && $(MAKE) -f symbreg.make link
	@cd ./symbreg  && $(MAKE) -f symbregss.make link
	@cd ./parity   && $(MAKE) -f parity.make link
	@cd ./spambase && $(MAKE) -f spambase.make link
	@echo
