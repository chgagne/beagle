/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   ZeroMinMain.cpp
 *  \brief  Implementation of the main routine for the ZeroMin minimization problem.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2003/09/18 15:55:26 $
 */

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>

#include "beagle/GA.hpp"
#include "ZeroMinEvalOp.hpp"

using namespace std;
using namespace Beagle;

/*!
 *  \brief Main routine for the ZeroMin minimization problem.
 *  \param argc Number of arguments on the command-line.
 *  \param argv Arguments on the command-line.
 *  \return Return value of the program.
 *  \ingroup ZeroMin
 */
int main(int argc, char** argv) {
  try {
    // 1. Build the system.
    System::Handle lSystem = new System;
    // 2. Build evaluation operator.
    ZeroMinEvalOp::Handle lEvalOp = new ZeroMinEvalOp;
    // 3. Instanciate the evolver.
    const unsigned int lNumberOfBitsPerGenotype = 50;
    IntegerVector lEncoding(1, lNumberOfBitsPerGenotype);
    Evolver::Handle lEvolver = new GA::Evolver(lEvalOp, lEncoding);
    // 4. Initialize the allocators of the population, statistics, and fitness.
    GA::BitString::Alloc::Handle    lGeneAlloc  = new GA::BitString::Alloc;
    FitnessSimpleMin::Alloc::Handle lFitAlloc   = new FitnessSimpleMin::Alloc;
    GA::Individual::Alloc::Handle   lIndivAlloc = new GA::Individual::Alloc(lFitAlloc, lGeneAlloc);
    Stats::Alloc::Handle            lStatsAlloc = new Stats::Alloc;
    GA::Deme::Alloc::Handle         lDemeAlloc  = new GA::Deme::Alloc(lStatsAlloc, lIndivAlloc);
    Vivarium::Handle                lVivarium   = new GA::Vivarium(lStatsAlloc, lDemeAlloc);
    // 5. Initialize the evolver and evolve the vivarium.
    lEvolver->initialize(lSystem, argc, argv);
    lEvolver->evolve(lVivarium);
  }
  catch(Exception& inException) {
    inException.terminate(cerr);
  }
  catch(std::exception& inException) {
    cerr << "Standard exception catched:" << endl << flush;
    cerr << inException.what() << endl << flush;
    return 1;
  }
  return 0;
}
