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
 *  \file   IPDThread.cpp
 *  \brief  Implementation of the class IPDThread.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2003/12/09 21:37:45 $
 */

#include "Threading/Threading.hpp"

#include "beagle/Beagle.hpp"
#include "beagle/GA.hpp"
#include "beagle/Coev.hpp"

#include "IPDThread.hpp"
#include "IPDEvalOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct an execution thread for the IPD problem.
 *  \param inConfigFilename Name of the configuration file to use.
 */
IPDThread::IPDThread(std::string inConfigFilename) :
  mConfigFilename(inConfigFilename)
{ }


/*!
 *  \brief Destruct an execution thread for the IPD problem.
 */
IPDThread::~IPDThread()
{
  wait();
}


/*!
 *  \brief Evolver the IPD problem.
 */
void IPDThread::main()
{
  try {
    // 1. Set encoding, that is one bitstring of 3 bits
    IntegerVector lEncodingOfGene(1,3);
    // 2. Build the system.
    System::Handle lSystem = new System;
    // 3. Build evaluation operator.
    IPDEvalOp::Handle lEvalOp = new IPDEvalOp;
    // 4. Instanciate the vivarium with a bitstring allocator.
    GA::BitString::Alloc::Handle lBSAlloc = new GA::BitString::Alloc;
    Vivarium::Handle lVivarium = new Vivarium(lBSAlloc);
    // 5. Initialize the evolver by reading configuration file.
    GA::EvolverBitString::Handle lEvolver = new GA::EvolverBitString(lEvalOp, lEncodingOfGene);
    lEvolver->initialize(lSystem, mConfigFilename);
    // 6. Evolve vivarium.
    lEvolver->evolve(lVivarium);
  }
  catch(Exception& inException) {
    inException.terminate(std::cerr);
  }
  catch(std::exception& inException) {
    std::cerr << "Standard exception catched:" << std::endl << std::flush;
    std::cerr << inException.what() << std::endl << std::flush;
  }
}
