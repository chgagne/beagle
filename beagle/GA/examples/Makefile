# |---------------------------------------------------------------------------|
# |
# | Laboratoire de vision et systemes numeriques
# | Departement de genie electrique et genie informatique
# | Universite Laval, Quebec, Canada
# |
# | To compile and manage all the Open Beagle framework and tests suite.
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
	@echo "Building Open Beagle GA examples suite (debug)..."
	$(MAKE) -f maxfct-debug.make all
	@echo

clean:
	@echo "Cleaning Open Beagle GA examples suite (debug)..."
	$(MAKE) -f maxfct-debug.make clean
	@echo

force:
	@echo "Rebuilding all Open Beagle GA examples suite (debug)..."
	$(MAKE) -f maxfct-debug.make force
	@echo

link:
	@echo "Linking all Open Beagle GA examples suite (debug)..."
	$(MAKE) -f maxfct-debug.make link
	@echo

fast:
	@echo "Building Open Beagle GA examples suite..."
	$(MAKE) -f maxfct.make all
	@echo

cleanfast:
	@echo "Cleaning Open Beagle GA examples suite..."
	$(MAKE) -f maxfct.make clean
	@echo

forcefast:
	@echo "Rebuilding all Open Beagle GA examples suite..."
	$(MAKE) -f maxfct.make force
	@echo

linkfast:
	@echo "Linking all Open Beagle GA examples suite..."
	$(MAKE) -f maxfct.make link
	@echo
