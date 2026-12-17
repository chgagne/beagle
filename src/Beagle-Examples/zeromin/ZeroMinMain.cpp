/*
 *  ZeroMin (zeromin):
 *  Minimization GA example with Open BEAGLE
 *
 *  Copyright (C) 2003-2026 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle-Examples/zeromin/ZeroMinMain.cpp
 *  \brief  Main routine of the zeromin example.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "ZeroMinEvalOp.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>

using namespace std;
using namespace Beagle;

/*!
 *  \brief Sets up and runs the zeromin evolution.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options, for
 *    example `-OBconf=zeromin-generational.conf` (see Beagle::Evolver).
 *  \return 0 when the evolution ends, 1 after a standard exception. An Open
 *    BEAGLE exception is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup ZeroMin
 *
 *  Same steps as the onemax main routine (Beagle::BitStr::Package for 50-bit
 *  strings, the evaluation operator, Beagle::Evolver::initialize() from
 *  `beagle.conf` and the command line, then evolve()), plus one line that makes
 *  Beagle::EC::FitnessSimpleMin the factory's `Fitness` concept, the fitness
 *  type used when an individual whose fitness element has no type is read from
 *  XML.
 */
int main(int argc, char** argv)
{
	try {
		// Build the system.
		System::Handle lSystem = new System;
		// Install the bit string package: 50-bit strings
		const unsigned int lNumberOfBits = 50;
		lSystem->addPackage(new BitStr::Package(lNumberOfBits));
		// Register the evaluation operator under the name the .conf files use;
		// it also becomes the factory's EvaluationOp concept.
		lSystem->setEvaluationOp("ZeroMinEvalOp", new ZeroMinEvalOp::Alloc);
		// Read fitnesses without a type attribute as FitnessSimpleMin
		lSystem->getFactory().setConcept("Fitness", "FitnessSimpleMin");
		// Initialize the evolver: beagle.conf, then the command line
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lSystem, argc, argv);
		// Create the vivarium; evolve() creates its demes (ec.pop.size)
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
