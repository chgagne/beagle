/*
 *  Boolean 11-multiplexer (multiplexer)
 *  Copyright (C) 2006-2026 by Christian Gagne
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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle-Examples/multiplexer/MultiplexerMain.cpp
 *  \brief  Main routine of the multiplexer example.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/GP.hpp"
#include "MultiplexerEvalOp.hpp"
#include "IfBoolean.hpp"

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
 *  \brief Sets up and runs the multiplexer evolution.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options, for
 *    example `-OBconf=beagle.conf` (see Beagle::Evolver).
 *  \return 0 when the evolution ends, 1 after a standard or unknown exception. An Open
 *    BEAGLE exception is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup Multiplexer
 *
 *  Builds the primitive set (the functions AND, OR, NOT and IF, and one Bool
 *  token per input), adds Beagle::GP::PackageBase with that set to a new
 *  Beagle::System, registers the evaluation operator, initializes the evolver
 *  from `beagle.conf` and the command line, and evolves a new vivarium. The
 *  tokens are created without a value: the evaluation operator sets them before
 *  each run of a program.
 */
int main(int argc, char* argv[])
{
	try {
		// Build the primitive set: functions, then the input terminals, whose
		// values MultiplexerEvalOp sets for each fitness case.
		GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet;
		lSet->insert(new GP::And);
		lSet->insert(new GP::Or);
		lSet->insert(new GP::Not);
		lSet->insert(new IfBoolean);
		lSet->insert(new GP::TokenT<Bool>("A0"));
		lSet->insert(new GP::TokenT<Bool>("A1"));
		lSet->insert(new GP::TokenT<Bool>("A2"));
		lSet->insert(new GP::TokenT<Bool>("D0"));
		lSet->insert(new GP::TokenT<Bool>("D1"));
		lSet->insert(new GP::TokenT<Bool>("D2"));
		lSet->insert(new GP::TokenT<Bool>("D3"));
		lSet->insert(new GP::TokenT<Bool>("D4"));
		lSet->insert(new GP::TokenT<Bool>("D5"));
		lSet->insert(new GP::TokenT<Bool>("D6"));
		lSet->insert(new GP::TokenT<Bool>("D7"));

		// Build system
		System::Handle lSystem = new System;

		// Add the GP package, which puts the primitive set in the system
		lSystem->addPackage(new GP::PackageBase(lSet));

		// Register the evaluation operator under the name beagle.conf uses
		lSystem->setEvaluationOp("MultiplexerEvalOp", new MultiplexerEvalOp::Alloc);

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
