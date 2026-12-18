/*
 *  Function maximization (maxfct):
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   maxfct/MaxFctMain.cpp
 *  \brief  Main routine of the function maximization example.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "MaxFctEvalOp.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Main routine of the function maximization example: sets up a bit string GA and evolves.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line; the `-OB` options are read by
 *    Beagle::Evolver::initialize() (for example `-OBconf=maxfct-generational.conf`).
 *  \return 0 on success, 1 if a standard exception was caught. A
 *    Beagle::Exception is written to the standard error by
 *    Beagle::Exception::terminate(), which then aborts the program (SIGABRT).
 *  \ingroup MaxFct
 *
 *  Creates the System with Beagle::BitStr::Package for strings of 125 bits,
 *  registers MaxFctEvalOp as the `EvaluationOp` concept, initializes the
 *  Beagle::Evolver from the command line (and from a `beagle.conf` in the
 *  working directory, if any: maxfct ships none, so the algorithm comes from
 *  `-OBconf=` or is the default one), and evolves a new
 *  Beagle::Vivarium. The results are in the log and the milestone.
 */
int main(int argc, char** argv)
{
	try {
		// Build system
		System::Handle lSystem = new System;
		// Install the GA bit string package
		const unsigned int lNumberOfBits = 125;
		lSystem->addPackage(new BitStr::Package(lNumberOfBits));
		// Add evaluation operator allocator
		lSystem->setEvaluationOp("MaxFctEvalOp", new MaxFctEvalOp::Alloc);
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
