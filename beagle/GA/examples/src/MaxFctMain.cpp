/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 */

/*!
 *  \file    MaxFctMain.cpp
 *  \brief   Implementation of the main routine for the maximisation problem.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 26, 2002
 *
 *  $Id: MaxFctMain.cpp,v 1.2 2002/03/21 21:00:29 cgagne Exp cgagne $
 */

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <numeric>

#include "beagle/GA.hpp"
#include "MaxFctEvalOp.hpp"

using namespace std;
using namespace Beagle;

/*!
 *  Main routine for the function maximisation problem.
 */
int main(int argc, char** argv) {

  try {
    // Encoding values.
    std::vector<unsigned int> lEncodingX(5, 35);
    unsigned int lEncodingSum = std::accumulate(lEncodingX.begin(), lEncodingX.end(), 0);
    IntegerVector lEncodingGene(1, lEncodingSum);

    // Build the system.
    System::Handle lSystem = new System;

    // Build evaluation operator.
    MaxFctEvalOp::Handle lEvalOp = new MaxFctEvalOp(lEncodingX);

    // Build standard GA evolver.
    GA::GenerationnalEvolver::Handle lEvolver =
      new GA::GenerationnalEvolver(lEvalOp, lEncodingGene);

    // Build fitness/individual/populations allocators.
    SimpleFitness::Alloc::Handle lFitAlloc    = new SimpleFitness::Alloc;
    GA::BitString::Alloc::Handle lBSAlloc     = new GA::BitString::Alloc;
    GA::Individual::Alloc::Handle lIndivAlloc = new GA::Individual::Alloc(lBSAlloc, lFitAlloc);
    Deme::Alloc::Handle lDemeAlloc            = new Deme::Alloc(lIndivAlloc);
    Vivarium::Handle lVivarium                = new Vivarium(lDemeAlloc);

    // Initialize and evolve the vivarium/evolver.
    lEvolver->initialize(lSystem, argc, argv);
    lEvolver->evolve(lVivarium);

  }
  catch(Beagle::Exception& inException) {
    cerr << "Beagle exception catched:" << endl << flush;
    inException.terminate(cerr);
    return 1;
  }
  catch(std::exception& inException) {
    cerr << "Standard exception catched:" << endl << flush;
    cerr << inException.what() << endl << flush;
    return 1;
  }
  catch(...) {
    cerr << "Unknown exception catched, terminate program." << endl << flush;
    return 1;
  }

}
