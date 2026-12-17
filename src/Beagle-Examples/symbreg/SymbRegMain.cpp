/*
 *  Symbolic regression (symbreg):
 *  A simple GP example with Open BEAGLE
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
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle-Examples/symbreg/SymbRegMain.cpp
 *  \brief  Main routine of the symbreg example.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/STGP.hpp"
#include "SymbRegEvalOp.hpp"

#define _USE_MATH_DEFINES
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Sets up and runs the symbreg evolution.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options, for
 *    example `-OBconf=symbreg-generational.conf` (see Beagle::Evolver).
 *  \return 0 when the evolution ends, 1 after a standard or unknown exception. An Open
 *    BEAGLE exception is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup SymbReg
 *
 *  Builds the primitive set, adds Beagle::GP::PackageBase with it and
 *  Beagle::STGP::PackageConstrained to a new Beagle::System, adds an empty
 *  Beagle::DataSetRegression component (SymbRegEvalOp::init() fills it), registers
 *  the evaluation operator, initializes the evolver from the command line, and
 *  evolves a new vivarium.
 */
int main(int argc, char* argv[])
{
	try {

		// Build the primitive set: functions, the variable X (set by SymbRegEvalOp
		// for each sample) and the ephemeral constants
		GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet;
		lSet->insert(new GP::Add);
		lSet->insert(new GP::Subtract);
		lSet->insert(new GP::Multiply);
		lSet->insert(new GP::Divide);
		lSet->insert(new GP::Sin);
		lSet->insert(new GP::Cos);
		lSet->insert(new GP::Exp);
		lSet->insert(new GP::Log);
		lSet->insert(new GP::TokenT<Double>("X"));
		lSet->insert(new GP::EphemeralDouble);
		// lSet->insert(new GP::TokenT<Double>("Pi", Double(M_PI)));

		// Build a system with the GP package and the constrained GP package, whose
		// operators the ADF and module configurations need
		System::Handle lSystem = new System;
		lSystem->addPackage(new GP::PackageBase(lSet));
		lSystem->addPackage(new STGP::PackageConstrained);

		// Add an empty data set component; SymbRegEvalOp::init() fills it
		lSystem->addComponent(new DataSetRegression);

		// Register the evaluation operator under the name the .conf files use
		lSystem->setEvaluationOp("SymbRegEvalOp", new SymbRegEvalOp::Alloc);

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
