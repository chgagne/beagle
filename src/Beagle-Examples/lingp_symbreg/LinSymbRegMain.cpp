/*
 *  Linear GP symbolic regression (lingp_symbreg):
 *  A linear GP example with Open BEAGLE
 *
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   lingp_symbreg/LinSymbRegMain.cpp
 *  \brief  Main routine of the lingp_symbreg example.
 *  \author Christian Gagne
 */

#include "Beagle/LinGP.hpp"
#include "LinSymbRegEvalOp.hpp"
#include "RegisterInstruction.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Sets up and runs the lingp_symbreg evolution.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options, for
 *    example `-OBconf=lingp_symbreg-generational.conf` (see Beagle::Evolver).
 *  \return 0 when the evolution ends, 1 after a standard or unknown exception. An Open
 *    BEAGLE exception is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup LinSymbReg
 *
 *  Adds Beagle::LinGP::Package to a new Beagle::System, inserts the set of the 36
 *  register instructions into the system's instruction super set, adds an empty
 *  Beagle::DataSetRegression component (LinSymbRegEvalOp::init() fills it),
 *  registers the evaluation operator, initializes the evolver from the command
 *  line, and evolves a new vivarium.
 */
int main(int argc, char* argv[])
{
	try {

		// Build a system with the LinGP package, which adds an empty instruction super set
		System::Handle lSystem = new System;
		lSystem->addPackage(new LinGP::Package);

		// Build the instruction set, r_d <- r_d op r_s for every operation and pair of
		// registers, and give it to the first (only) program of the individuals
		LinGP::InstructionSet::Handle lSet = new LinGP::InstructionSet;
		const char                    lOperations[] = {'+', '-', '*', '/'};
		for(char lOperation : lOperations) {
			for(unsigned int d = 0; d < LINGP_SYMBREG_REGISTERS; ++d) {
				for(unsigned int s = 0; s < LINGP_SYMBREG_REGISTERS; ++s) {
					lSet->insert(new RegisterInstruction(lOperation, d, s));
				}
			}
		}
		LinGP::InstructionSuperSet::Handle lSuperSet =
			castHandleT<LinGP::InstructionSuperSet>(lSystem->getComponent("LinGP-InstructionSuperSet"));
		lSuperSet->insert(lSet);

		// Add an empty data set component; LinSymbRegEvalOp::init() fills it
		lSystem->addComponent(new DataSetRegression);

		// Register the evaluation operator under the name the .conf file uses
		lSystem->setEvaluationOp("LinSymbRegEvalOp", new LinSymbRegEvalOp::Alloc);

		// Initialize the evolver: beagle.conf, then the command line
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lSystem, argc, argv);

		// Create the vivarium; evolve() creates its demes (ec.pop.size)
		Vivarium::Handle lVivarium = new Vivarium;

		// Launch evolution
		lEvolver->evolve(lVivarium, lSystem);

	} catch(Exception& inException) {
		inException.terminate();
	} catch(exception& inException) {
		cerr << "Standard exception caught:" << endl;
		cerr << inException.what() << endl
		     << flush;
		return 1;
	} catch(...) {
		cerr << "Unknown exception caught!" << endl
		     << flush;
		return 1;
	}
	return 0;
}
