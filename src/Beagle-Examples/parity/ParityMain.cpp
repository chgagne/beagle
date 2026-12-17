/*
 *  Even-4 parity (parity):
 *  A GP example using ADFs with Open BEAGLE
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
 *  \file   Beagle-Examples/parity/ParityMain.cpp
 *  \brief  Main routine of the parity example.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Marc Parizeau <parizeau@gel.ulaval.ca>
 */

#include "Beagle/STGP.hpp"
#include "ParityEvalOp.hpp"

#include <cstdlib>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>
#include <string>


using namespace std;
using namespace Beagle;


/*!
 *  \brief Sets up and runs the parity evolution.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options, for
 *    example `-OBconf=parity-adfs.conf` (see Beagle::Evolver).
 *  \return 0 when the evolution ends, 1 after a standard or unknown exception. An Open
 *    BEAGLE exception is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup Parity
 *
 *  Builds the primitive super set (the ADF pair `ADFP`/`ARGP` and the primitive
 *  set of the four functions and ParityFanInM input tokens), adds
 *  Beagle::GP::PackageBase with it and then Beagle::STGP::PackageConstrained to a
 *  new Beagle::System, registers the evaluation operator, initializes the evolver
 *  from `beagle.conf` and the command line, and evolves a new vivarium. The group
 *  description (Parity) explains each choice.
 */
int main(int argc, char* argv[])
{
	try {
		// Build the primitive super set. The ADF pair ADFP/ARGP is only available
		// to configuration files that list it; the primitive set holds the four
		// functions and the input tokens.
		GP::PrimitiveSuperSet::Handle lSuperSet = new GP::PrimitiveSuperSet;
		lSuperSet->addPrimitive(new GP::ADF(GP::Invoker::eGenerator, GP::Primitive::eAny, "ADFP", "ARGP"));
		lSuperSet->addPrimitive(new GP::ArgumentT<Bool>(GP::Argument::eCaching, GP::Argument::eGenerator, "ARGP"));
		GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet;
		lSet->insert(new GP::And);
		lSet->insert(new GP::Or);
		lSet->insert(new GP::Nand);
		lSet->insert(new GP::Nor);
		for(unsigned int i = 0; i < ParityFanInM; i++) {
			lSet->insert(new GP::TokenT<Bool>(std::string("IN") + uint2str(i)));
		}
		lSuperSet->insert(lSet);

		// Build a system
		System::Handle lSystem = new System;

		// Add the GP package with the super set, then the constrained GP package
		// (operators for ADFs and modules, default operator concepts)
		lSystem->addPackage(new GP::PackageBase(lSuperSet));
		lSystem->addPackage(new STGP::PackageConstrained);

		// Register the evaluation operator under the name the .conf files use
		lSystem->setEvaluationOp("ParityEvalOp", new ParityEvalOp::Alloc);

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
