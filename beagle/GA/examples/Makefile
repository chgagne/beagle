# |---------------------------------------------------------------------------|
# |
# | Laboratoire de vision et systemes numeriques
# | Departement de genie electrique et genie informatique
# | Universite Laval, Quebec, Canada
# |
# | To compile and manage the Open BEAGLE GA framework examples.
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
	@echo "Building Open Beagle GA examples (debug)..."
	@cd ./maxfct && $(MAKE) -f maxfct-debug.make all
	@cd ./maxfct && $(MAKE) -f maxfctss-debug.make all
	@echo

clean:
	@echo "Cleaning Open Beagle GA examples (debug)..."
	@cd ./maxfct && $(MAKE) -f maxfct-debug.make clean
	@cd ./maxfct && $(MAKE) -f maxfctss-debug.make clean
	@echo

force:
	@echo "Rebuilding all Open Beagle GA examples (debug)..."
	@cd ./maxfct && $(MAKE) -f maxfct-debug.make force
	@cd ./maxfct && $(MAKE) -f maxfctss-debug.make force
	@echo

link:
	@echo "Linking all Open Beagle GA examples (debug)..."
	@cd ./maxfct && $(MAKE) -f maxfct-debug.make link
	@cd ./maxfct && $(MAKE) -f maxfctss-debug.make link
	@echo

fast:
	@echo "Building Open Beagle GA examples..."
	@cd ./maxfct && $(MAKE) -f maxfct.make all
	@cd ./maxfct && $(MAKE) -f maxfctss.make all
	@echo

cleanfast:
	@echo "Cleaning Open Beagle GA examples..."
	@cd ./maxfct && $(MAKE) -f maxfct.make clean
	@cd ./maxfct && $(MAKE) -f maxfctss.make clean
	@echo

forcefast:
	@echo "Rebuilding all Open Beagle GA examples..."
	@cd ./maxfct && $(MAKE) -f maxfct.make force
	@cd ./maxfct && $(MAKE) -f maxfctss.make force
	@echo

linkfast:
	@echo "Linking all Open Beagle GA examples..."
	@cd ./maxfct && $(MAKE) -f maxfct.make link
	@cd ./maxfct && $(MAKE) -f maxfctss.make link
	@echo
