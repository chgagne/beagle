/*
 *  Traveling Salesman Problem (tsp):
 *  Indices integer vector GA example
 *
 *  Copyright (C) 2005-2026 by Christian Gagne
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
 *  \file   Beagle-Examples/tsp/TSPMain.cpp
 *  \brief  Main routine of the tsp example.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/EC.hpp"
#include "Beagle/IntVec.hpp"
#include "TSPEvalOp.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>

using namespace std;
using namespace Beagle;

/*!
 *  \brief Sets up and runs the tsp evolution.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options, for
 *    example `-OBconf=beagle.conf` (see Beagle::Evolver).
 *  \return 0 when the evolution ends, 1 after a standard exception. An Open
 *    BEAGLE exception is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup TSP
 *
 *  Adds Beagle::IntVec::Package for vectors of 24 integers, a TSPDistanceMap of 25
 *  towns and the evaluation operator to a new Beagle::System, sets the factory
 *  concepts for the permutation operators and the minimized fitness, initializes
 *  the evolver from `beagle.conf` and the command line, and evolves a new
 *  vivarium. The group description (TSP) explains each step.
 */
int main(int argc, char** argv)
{
	try {
		// Build the system
		System::Handle lSystem = new System;
		// Install the integer vector package: a tour lists every town but the
		// last, which is the fixed start and end
		const unsigned int lNumberOfTowns = 25;
		lSystem->addPackage(new IntVec::Package(lNumberOfTowns - 1));
		// Add the distance map component, drawn when the system is initialized
		lSystem->addComponent(new TSPDistanceMap(lNumberOfTowns));
		// Register the evaluation operator under the name beagle.conf uses
		lSystem->setEvaluationOp("TSPEvalOp", new TSPEvalOp::Alloc);
		// Permutation operators, used by the default algorithm when no
		// configuration file names the operators
		lSystem->getFactory().setConcept("InitializationOp", "IntVec-InitIndicesOp");
		lSystem->getFactory().setConcept("CrossoverOp", "IntVec-CrossoverIndicesOp");
		lSystem->getFactory().setConcept("MutationOp", "IntVec-MutationShuffleOp");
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
