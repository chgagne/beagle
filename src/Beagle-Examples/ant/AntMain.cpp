/*
 *  Artifical ant (ant)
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
 *  \file   ant/AntMain.cpp
 *  \brief  Main routine of the artificial ant example.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/EC.hpp"
#include "AntEvalOp.hpp"
#include "IfFoodAhead.hpp"
#include "Move.hpp"
#include "Progn.hpp"
#include "TurnLeft.hpp"
#include "TurnRight.hpp"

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
 *  \brief Main routine of the artificial ant example: sets up the GP system and evolves.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line; the `-OB` options are read by
 *    Beagle::Evolver::initialize() (for example `-OBconf=file`, `-OBhelp`).
 *  \return 0 on success, 1 if a standard or unknown exception was caught. A
 *    Beagle::Exception is written to the standard error by
 *    Beagle::Exception::terminate(), which then aborts the program (SIGABRT).
 *  \ingroup Ant
 *
 *  The steps, in order (see the Ant group for why each piece is there):
 *  -# build the primitive set: IfFoodAhead (`IFA`), Progn with 2 and 3
 *     arguments (`P2`, `P3`), Move (`M`), TurnLeft (`L`) and TurnRight (`R`);
 *  -# create the System with Beagle::GP::PackageBase over that set;
 *  -# add an empty AntSimulator component, which AntEvalOp::init() fills from
 *     the trail file;
 *  -# register AntEvalOp as the `EvaluationOp` concept;
 *  -# initialize the Beagle::Evolver from `beagle.conf` and the command line,
 *     then evolve a new Beagle::Vivarium;
 *  -# sort the vivarium's hall-of-fame (`ec.hof.vivasize` individuals, 1 by
 *     default) and, for each member, evaluate it again with Beagle::EvaluationOp::test()
 *     on a fresh AntEvalOp that uses the System's simulator, then log the
 *     individual and the simulator, whose trail now shows the cells the ant
 *     visited (`x`), the food it ate (`@`) and its final position and direction.
 */
int main(int argc, char* argv[])
{
	try {

		// Build primitives
		GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet;
		lSet->insert(new IfFoodAhead);
		lSet->insert(new Progn(2));
		lSet->insert(new Progn(3));
		lSet->insert(new Move);
		lSet->insert(new TurnLeft);
		lSet->insert(new TurnRight);

		// Build a system and add GP package
		System::Handle lSystem = new System;
		lSystem->addPackage(new GP::PackageBase(lSet));

		// Add simulator system component
		lSystem->addComponent(new AntSimulator);

		// Set fitness evaluation operator allocator
		lSystem->setEvaluationOp("AntEvalOp", new AntEvalOp::Alloc);

		// Initialize the evolver
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lSystem, argc, argv);

		// Create population
		Vivarium::Handle lVivarium = new Vivarium;

		// Launch evolution
		lEvolver->evolve(lVivarium, lSystem);

		// Get best-of-run from the hall-of-fame and log their trails.
		HallOfFame::Handle lVivaHoF = lVivarium->getHallOfFame();
		if(lVivaHoF != NULL) {
			lVivaHoF->sort();
			AntEvalOp::Handle lEvalOp = new AntEvalOp;
			lEvalOp->setSimulator(
				castHandleT<AntSimulator>(lSystem->getComponent("AntSimulator")));
			for(unsigned int i = 0; i < lVivaHoF->size(); ++i) {
				lEvalOp->test((*lVivaHoF)[i].mIndividual, lSystem);
				std::ostringstream lOSS;
				lOSS << uint2ordinal(i + 1) << " individual from the vivarium's hall-of-fame";
				Beagle_LogInfoM(
					lSystem->getLogger(),
					lOSS.str());
				Beagle_LogM(
					lSystem->getLogger(),
					Logger::eInfo,
					(const Beagle::Object&)*(*lVivaHoF)[i].mIndividual);
				Beagle_LogM(
					lSystem->getLogger(),
					Logger::eInfo,
					(const Beagle::Object&)lEvalOp->getSimulator());
			}
		}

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
