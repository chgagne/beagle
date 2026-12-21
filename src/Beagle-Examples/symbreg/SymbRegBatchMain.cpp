/*
 *  Symbolic regression (symbreg):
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
 *  \file   Beagle-Examples/symbreg/SymbRegBatchMain.cpp
 *  \brief  Main routine of the symbreg-batch example.
 *  \author Christian Gagne
 */

#include "Beagle/STGP.hpp"
#include "SymbRegBatchEvalOp.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Sets up and runs the symbreg evolution with batch evaluation.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options, for
 *    example `-OBconf=symbreg-generational.conf` (see Beagle::Evolver).
 *  \return 0 when the evolution ends, 1 after a standard or unknown exception. An Open
 *    BEAGLE exception is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup SymbRegBatch
 *
 *  The program of symbreg (SymbRegMain.cpp) on Beagle::GP::BatchDouble values
 *  (see the group BatchGP): it builds a primitive super set whose predefined
 *  primitives are the batch ones (Beagle::GP::PrimitiveSuperSet::addBatchPrimitives(), so that the
 *  primitive sets of `symbreg-adfs.conf` and `symbreg-ema.conf` and their `ARG`
 *  arguments are batch primitives too), inserts the primitive set of symbreg in
 *  its batch form, with the same names, arities and order (so the same draws and
 *  the same trees), adds Beagle::GP::PackageBase with the super set,
 *  Beagle::STGP::PackageConstrained and an empty Beagle::DataSetRegression,
 *  registers SymbRegBatchEvalOp under the name `SymbRegEvalOp`, and evolves.
 *  Every configuration file of symbreg works with it.
 */
int main(int argc, char* argv[])
{
	try {

		// The predefined primitives of the super set (read by name from the
		// configuration files) on batches: ADD, ..., E, and the argument ARG of
		// ADFs and modules
		GP::PrimitiveSuperSet::Handle lSuperSet = new GP::PrimitiveSuperSet;
		lSuperSet->addBatchPrimitives<GP::BatchDouble>();

		// The primitive set of symbreg on batches: functions, the variable X (set
		// by SymbRegBatchEvalOp for each chunk of samples) and the ephemeral
		// constants, broadcast to every lane
		GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet;
		lSet->insert(new GP::AddT<GP::BatchDouble>);
		lSet->insert(new GP::SubtractT<GP::BatchDouble>);
		lSet->insert(new GP::MultiplyT<GP::BatchDouble>);
		lSet->insert(new GP::DivideT<GP::BatchDouble>);
		lSet->insert(new GP::SinT<GP::BatchDouble>);
		lSet->insert(new GP::CosT<GP::BatchDouble>);
		lSet->insert(new GP::ExpT<GP::BatchDouble>);
		lSet->insert(new GP::LogT<GP::BatchDouble>);
		lSet->insert(new GP::TokenT<GP::BatchDouble>("X"));
		lSet->insert(new GP::EphemeralBatchT<GP::BatchDouble>);
		lSuperSet->insert(lSet);

		// Build a system with the GP package and the constrained GP package, whose
		// operators the ADF and module configurations need
		System::Handle lSystem = new System;
		lSystem->addPackage(new GP::PackageBase(lSuperSet));
		lSystem->addPackage(new STGP::PackageConstrained);

		// Add an empty data set component; SymbRegBatchEvalOp::init() fills it
		lSystem->addComponent(new DataSetRegression);

		// Register the evaluation operator under the name the .conf files use
		lSystem->setEvaluationOp("SymbRegEvalOp", new SymbRegBatchEvalOp::Alloc);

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
