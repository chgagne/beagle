/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 *  \file    beagle/GA/src/InitializationOp.cpp
 *  \brief   Source code of class GA::InitializationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.8 $
 *  $Date: 2002/06/12 21:09:14 $
 */

#include <sstream>

#include "beagle/ValidationException.hpp"
#include "beagle/PipedOutputStream.hpp"
#include "beagle/GA/InitializationOp.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/GA/Individual.hpp"


using namespace Beagle;


/*!
 *  \brief Construct a GA intialization operator.
 *  \param inBitStringSize Size of the bit strings initialized.
 *  \param inName Name of the operator.
 */
GA::InitializationOp::InitializationOp(IntegerVector inBitStringSize,
                                       std::string inName) :
  Beagle::InitializationOp(inName),
  mBitStringSize(new IntegerVector(inBitStringSize))
{ }


/*!
 *  \brief Initialize the GA intialization operator.
 *  \param ioSystem System of the evolution.
 */
void GA::InitializationOp::initialize(System& ioSystem)
{
  Beagle::InitializationOp::initialize(ioSystem);

  if(ioSystem.getRegister().isRegistered(std::string("ga.init.bitstringsize"))) {
    mBitStringSize = castHandleT<IntegerVector>(
      ioSystem.getRegister().getEntry(std::string("ga.init.bitstringsize")));
  } else {
    std::string lDefaultValue;
    for(unsigned int i=0; i<mBitStringSize->size(); i++) {
      lDefaultValue += uint2str((*mBitStringSize)[i]);
      if(i != (mBitStringSize->size()-1)) lDefaultValue += std::string("/");
    }
    Register::Description lDescription(
      std::string("Bit string size"),
      std::string("IntegerVector"),
      lDefaultValue,
      std::string("Individual bit strings size. ")+
      std::string("Format is S1/S2/.../Sn, where Si is the size of the ith bit string.")
    );
    ioSystem.getRegister().addEntry(std::string("ga.init.bitstringsize"),
                                    mBitStringSize, lDescription);
  }
}


/*!
 *  \brief Initialize the bit string of an individual.
 *  \param outIndividual Individual to initialize.
 *  \param ioContext Evolution context.
 */
void GA::InitializationOp::initIndividual(Beagle::Individual& outIndividual,
                                          Context& ioContext)
{
#if Beagle_NoDebug == 0
  if(mBitStringSize->size() == 0) throw Beagle::ValidationException(
    std::string("GA::InitializationOp::initIndividual: Size of the bit string size parameter")+
    std::string(" is of size zero. ")+
    std::string("Could not initialize the individuals!")
  );
  for(unsigned int k=0; k<mBitStringSize->size(); k++) {
    if((*mBitStringSize)[k] == 0) throw Beagle::ValidationException(
      std::string("GA::InitializationOp::initIndividual: Value of the ")+
      uint2str(k)+std::string("th bit string size parameter is zero. ")+
      std::string("Could not initialize the individuals!")
    );
  }
#endif // Beagle_NoDebug == 0

  outIndividual.resize(mBitStringSize->size());
  for(unsigned int i=0; i<outIndividual.size(); i++) {
    BitString::Handle lActualBitString = castHandleT<BitString>(outIndividual[i]);
    lActualBitString->resize((*mBitStringSize)[i]);
    for(unsigned int j=0; j<lActualBitString->size(); j++) {
      (*lActualBitString)[j] = (ioContext.getSystem().getRandomizer().rollUniform() < 0.5);
    }
  }
}

