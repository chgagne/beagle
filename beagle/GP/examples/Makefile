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
	$(MAKE) -f symbreg-debug.make all
	$(MAKE) -f symbregss-debug.make all
	$(MAKE) -f parity-debug.make all
	$(MAKE) -f spambase-debug.make all
	@echo

clean:
	@echo "Cleaning Open Beagle GP examples (debug)..."
	$(MAKE) -f symbreg-debug.make clean
	$(MAKE) -f symbregss-debug.make clean
	$(MAKE) -f parity-debug.make clean
	$(MAKE) -f spambase-debug.make clean
	@echo

force:
	@echo "Rebuilding all Open Beagle GP examples (debug)..."
	$(MAKE) -f symbreg-debug.make force
	$(MAKE) -f symbregss-debug.make force
	$(MAKE) -f parity-debug.make force
	$(MAKE) -f spambase-debug.make force
	@echo

link:
	@echo "Linking all Open Beagle GP examples (debug)..."
	$(MAKE) -f symbreg-debug.make link
	$(MAKE) -f symbregss-debug.make link
	$(MAKE) -f parity-debug.make link
	$(MAKE) -f spambase-debug.make link
	@echo

fast:
	@echo "Building Open Beagle GP examples..."
	$(MAKE) -f symbreg.make all
	$(MAKE) -f symbregss.make all
	$(MAKE) -f parity.make all
	$(MAKE) -f spambase.make all
	@echo

cleanfast:
	@echo "Cleaning Open Beagle GP examples..."
	$(MAKE) -f symbreg.make clean
	$(MAKE) -f symbregss.make clean
	$(MAKE) -f parity.make clean
	$(MAKE) -f spambase.make clean
	@echo

forcefast:
	@echo "Rebuilding all Open Beagle GP examples..."
	$(MAKE) -f symbreg.make force
	$(MAKE) -f symbregss.make force
	$(MAKE) -f parity.make force
	$(MAKE) -f spambase.make force
	@echo

linkfast:
	@echo "Linking all Open Beagle GP examples..."
	$(MAKE) -f symbreg.make link
	$(MAKE) -f symbregss.make link
	$(MAKE) -f parity.make link
	$(MAKE) -f spambase.make link
	@echo
