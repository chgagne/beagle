/*
 *  Function maximization with real-valued GA (MaxFctFloat):
 *  A simple real-valued GA example with Open BEAGLE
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
 *  \file   Beagle-Examples/maxfctfloat/MaxFctFloatMain.cpp
 *  \brief  Main routine of the maxfctfloat example.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"
#include "Beagle/ES.hpp"
#include "Beagle/CMA.hpp"
#include "MaxFctFloatEvalOp.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>

using namespace std;
using namespace Beagle;

/*!
 *  \brief Sets up and runs the maxfctfloat evolution.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options, for
 *    example `-OBconf=maxfctfloat-cmaes.conf` (see Beagle::Evolver).
 *  \return 0 when the evolution ends, 1 after a standard exception. An Open
 *    BEAGLE exception is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup MaxFctFloat
 *
 *  The steps are those of every Open BEAGLE program: build a Beagle::System,
 *  add the packages, register the evaluation operator, initialize a
 *  Beagle::Evolver from the command line (which reads `beagle.conf` from the
 *  current directory, then the options and the files they name), and evolve a new
 *  Beagle::Vivarium. The packages and the default algorithm they give are
 *  described in the group MaxFctFloat.
 */
int main(int argc, char** argv)
{
	try {
		// Build system
		System::Handle lSystem = new System;
		// Install the float vector, ES and CMA-ES packages; the ES package
		// (one-fifth rule) is used by the 1+1-es configurations. CMA-ES is
		// added last, so that its concepts (algorithm, initialization,
		// mutation, termination) are the defaults.
		const unsigned int lVectorSize = 5;
		lSystem->addPackage(new FltVec::Package(lVectorSize));
		lSystem->addPackage(new ES::Package);
		lSystem->addPackage(new CMA::PackageCMAES(lVectorSize));
		// Register the evaluation operator under the name the .conf files use;
		// it also becomes the factory's EvaluationOp concept.
		lSystem->setEvaluationOp("MaxFctFloatEvalOp", new MaxFctFloatEvalOp::Alloc);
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
