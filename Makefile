# |---------------------------------------------------------------------------|
# |
# | Laboratoire de vision et systemes numeriques
# | Departement de genie electrique et genie informatique
# | Universite Laval, Quebec, Canada
# |
# | To compile all the Open BEAGLE framework.
# | 
# | Created by: Christian Gagne
# |
# |---------------------------------------------------------------------------|
#
# Compilations profile: debug, optimize, static, shared.
# Targets: all force clean debug cleandbg forcedbg
#

.PHONY: debug clean force fast forcefast cleanfast

debug:
	@echo "Building Open Beagle Debug..."
	@cd ./beagle     && $(MAKE) -f libbeagle-debug.make all
	@cd ./beagle/GA  && $(MAKE) -f libbeagle-GA-debug.make all
#	@cd ./beagle/GP  && $(MAKE) -f libbeagle-GP-debug.make all
	@echo

clean:
	@echo "Cleaning Open Beagle Debug directories..."
	@cd ./beagle     && $(MAKE) -f libbeagle-debug.make clean
	@cd ./beagle/GA  && $(MAKE) -f libbeagle-GA-debug.make clean
#	@cd ./beagle/GP  && $(MAKE) -f libbeagle-GP-debug.make clean
	@echo

force:
	@echo "Rebuilding all Open Beagle Debug..."
	@cd ./beagle     && $(MAKE) -f libbeagle-debug.make force
	@cd ./beagle/GA  && $(MAKE) -f libbeagle-GA-debug.make force
#	@cd ./beagle/GP  && $(MAKE) -f libbeagle-GP-debug.make force
	@echo

fast:
	@echo "Building Open Beagle..."
	@cd ./beagle     && $(MAKE) -f libbeagle.make all
	@cd ./beagle/GA  && $(MAKE) -f libbeagle-GA.make all
#	@cd ./beagle/GP  && $(MAKE) -f libbeagle-GP.make all
	@echo

cleanfast:
	@echo "Cleaning Open Beagle directories..."
	@cd ./beagle     && $(MAKE) -f libbeagle.make clean
	@cd ./beagle/GA  && $(MAKE) -f libbeagle-GA.make clean
#	@cd ./beagle/GP  && $(MAKE) -f libbeagle-GP.make clean
	@echo

forcefast:
	@echo "Rebuilding all Open Beagle..."
	@cd ./beagle     && $(MAKE) -f libbeagle.make force
	@cd ./beagle/GA  && $(MAKE) -f libbeagle-GA.make force
#	@cd ./beagle/GP  && $(MAKE) -f libbeagle-GP.make force
	@echo
