/*
 *  Function maximization with Evolution Strategy (maxfctes):
 *  An ES example with Open BEAGLE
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
 *  \file   maxfctes/MaxFctESMain.cpp
 *  \brief  Main routine of the SAES function maximization example.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"
#include "Beagle/SAES.hpp"
#include "MaxFctESEvalOp.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>

using namespace std;
using namespace Beagle;

/*!
 *  \brief Main routine of the SAES example: sets up a self-adaptive ES on 5 values and evolves.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line; the `-OB` options are read by
 *    Beagle::Evolver::initialize() (for example `-OBconf=maxfctes-plus.conf`).
 *  \return 0 on success, 1 if a standard exception was caught. A
 *    Beagle::Exception is written to the standard error by
 *    Beagle::Exception::terminate(), which then aborts the program (SIGABRT).
 *  \ingroup MaxFctES
 *
 *  Creates the System with Beagle::SAES::Package for vectors of 5 pairs (the
 *  `SAES-*` operators, the `saes.*` parameters and the default SAES
 *  algorithm), registers MaxFctESEvalOp as the `EvaluationOp` concept,
 *  initializes the Beagle::Evolver from `beagle.conf` and the command line, and
 *  evolves a new Beagle::Vivarium.
 */
int main(int argc, char** argv)
{
	try {
		// Build system
		System::Handle lSystem = new System;
		// Install the self-adaptive ES package (SAES-* operators, saes.* keys)
		const unsigned int lVectorSize = 5;
		lSystem->addPackage(new SAES::Package(lVectorSize));
		// Add evaluation operator allocator
		lSystem->setEvaluationOp("MaxFctESEvalOp", new MaxFctESEvalOp::Alloc);
		// Initialize the evolver
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lSystem, argc, argv);
		// Create population
		Vivarium::Handle lVivarium = new Vivarium;
		// Launch evolution
		lEvolver->evolve(lVivarium, lSystem);
	} catch(Exception& inException) {
		inException.terminate(cerr);
	} catch(std::exception& inException) {
		cerr << "Standard exception caught:" << endl
		     << flush;
		cerr << inException.what() << endl
		     << flush;
		return 1;
	}
	return 0;
}
