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
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle-Examples/multiplexer/MultiplexerBatchMain.cpp
 *  \brief  Main routine of the multiplexer-batch example.
 *  \author Christian Gagne
 */

#include "Beagle/GP.hpp"
#include "IfBitBatch.hpp"
#include "MultiplexerBatchEvalOp.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>


using namespace std;
using namespace Beagle;

/*!
 *  \brief Sets up and runs the multiplexer evolution with batch evaluation.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options, for
 *    example `-OBconf=beagle.conf` (see Beagle::Evolver).
 *  \return 0 when the evolution ends, 1 after a standard or unknown exception. An Open
 *    BEAGLE exception is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup MultiplexerBatch
 *
 *  The program of multiplexer (MultiplexerMain.cpp) on Beagle::GP::BitBatch
 *  values (see the group BatchGP): a primitive super set whose predefined Boolean
 *  primitives are the batch ones (Beagle::GP::PrimitiveSuperSet::addBatchPrimitives()), and the
 *  primitive set of multiplexer in its batch form, with the same names,
 *  arities and order (so the same draws and the same programs):
 *  Beagle::GP::AndBatchT, Beagle::GP::OrBatchT, Beagle::GP::NotBatchT, IfBitBatch
 *  and one Beagle::GP::TokenT on Beagle::GP::BitBatch per input. It registers
 *  MultiplexerBatchEvalOp under the name `MultiplexerEvalOp`, initializes the
 *  evolver from `beagle.conf` and the command line, and evolves.
 */
int main(int argc, char* argv[])
{
	try {
		// The predefined Boolean primitives of the super set on bit batches
		GP::PrimitiveSuperSet::Handle lSuperSet = new GP::PrimitiveSuperSet;
		lSuperSet->addBatchPrimitives<GP::BitBatch>();

		// The primitive set: functions, then the input terminals, whose values
		// MultiplexerBatchEvalOp sets to the columns of the truth table
		GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet;
		lSet->insert(new GP::AndBatchT<GP::BitBatch>);
		lSet->insert(new GP::OrBatchT<GP::BitBatch>);
		lSet->insert(new GP::NotBatchT<GP::BitBatch>);
		lSet->insert(new IfBitBatch);
		const char* const lNames[11] = {"A0", "A1", "A2", "D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7"};
		for(unsigned int j = 0; j < 11; ++j) lSet->insert(new GP::TokenT<GP::BitBatch>(lNames[j]));
		lSuperSet->insert(lSet);

		// Build system
		System::Handle lSystem = new System;

		// Add the GP package with the super set
		lSystem->addPackage(new GP::PackageBase(lSuperSet));

		// Register the evaluation operator under the name beagle.conf uses
		lSystem->setEvaluationOp("MultiplexerEvalOp", new MultiplexerBatchEvalOp::Alloc);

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
