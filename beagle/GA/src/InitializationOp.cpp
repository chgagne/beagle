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
 *  \file   beagle/GA/src/InitializationOp.cpp
 *  \brief  Source code of class GA::InitializationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.33 $
 *  $Date: 2003/09/22 20:56:05 $
 */

#include <sstream>

#include "beagle/RunTimeException.hpp"
#include "beagle/XMLStreamer.hpp"
#include "beagle/System.hpp"
#include "beagle/Context.hpp"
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
  mBitStringSize(new IntegerVector(inBitStringSize)),
  mBitOneProba(NULL)
{ }


/*!
 *  \brief Initialize the GA intialization operator.
 *  \param ioSystem System of the evolution.
 */
void GA::InitializationOp::initialize(System& ioSystem)
{
  Beagle::InitializationOp::initialize(ioSystem);

  if(ioSystem.getRegister().isRegistered("ga.init.genosize")) {
    mBitStringSize = castHandleT<IntegerVector>(ioSystem.getRegister()["ga.init.genosize"]);
  } else {
    std::string lDefaultValue;
    for(unsigned int i=0; i<mBitStringSize->size(); i++) {
      lDefaultValue += uint2str((*mBitStringSize)[i]);
      if(i != (mBitStringSize->size()-1)) lDefaultValue += "/";
    }
    std::string lLongDescrip("Bit string size for individuals. The size of the ");
    lLongDescrip += "IntegerVector is the number of bit strings composing the GA individuals, ";
    lLongDescrip += "while each value of the vector is the number of bits composing each string. ";
    lLongDescrip += "IntegerVector format is S1/S2/.../Sn, where Si is ith value.";
    Register::Description lDescription(
      "Initial bit strings sizes",
      "IntegerVector",
      lDefaultValue,
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("ga.init.genosize", mBitStringSize, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("ga.init.bitpb")) {
    mBitOneProba = castHandleT<Float>(ioSystem.getRegister()["ga.init.bitpb"]);
  } else {
    mBitOneProba = new Float(0.5);
    std::string lLongDescrip = "Distribution probability of bit values. ";
    lLongDescrip += "If the probability is 1.0, the bits values are all initialized to 1. ";
    lLongDescrip += "If the probability is 0.0, the bits values are all initialized to 0.";
    Register::Description lDescription(
      "Initial bit distribution proba.",
      "Float",
      "0.5",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("ga.init.bitpb", mBitOneProba, lDescription);
  }
}


/*!
 *  \brief Initialize the bit string of an individual.
 *  \param outIndividual Individual to initialize.
 *  \param ioContext Evolution context.
 */
void GA::InitializationOp::initIndividual(Beagle::Individual& outIndividual, Context& ioContext)
{
#ifndef BEAGLE_NDEBUG
  if(mBitStringSize->size() == 0) {
    std::string lMessage = "GA::InitializationOp::initIndividual: ";
    lMessage += "Size of the bit string size parameter is of size zero. ";
    lMessage += "Could not initialize the individuals!";
    throw Beagle_RunTimeExceptionM(lMessage);
  }
  for(unsigned int k=0; k<mBitStringSize->size(); k++) {
    if((*mBitStringSize)[k] == 0) {
      std::string lMessage = "GA::InitializationOp::initIndividual: Value of the ";
      lMessage += uint2ordinal(k);
      lMessage += " bit string size parameter is zero. ";
      lMessage += "Could not initialize the individuals!";
      throw Beagle_RunTimeExceptionM(lMessage);
    }
  }
#endif // BEAGLE_NDEBUG

  GA::Individual& lIndividual = castObjectT<GA::Individual&>(outIndividual);
  Beagle_LogVerboseM(
    ioContext.getSystem().getLogger(),
    "initialization", "Beagle::GA::InitializationOp",
    std::string("Resizing the individual to ")+
    uint2str(mBitStringSize->size())+" bitstrings"
  );
  lIndividual.resize(mBitStringSize->size());
  for(unsigned int i=0; i<lIndividual.size(); i++) {
    BitString::Handle lActualBitString = lIndividual[i];
    lActualBitString->resize((*mBitStringSize)[i]);
    for(unsigned int j=0; j<lActualBitString->size(); j++) {
      (*lActualBitString)[j] =
        (ioContext.getSystem().getRandomizer().rollUniform() < mBitOneProba->getWrappedValue());
    }
    Beagle_LogVerboseM(
      ioContext.getSystem().getLogger(),
      "initialization", "Beagle::GA::InitializationOp",
      std::string("Bitstring ")+uint2str(i+1)+
      std::string(" has ")+uint2str((*mBitStringSize)[i])+" initialized bits"
    );
    Beagle_LogDebugM(
      ioContext.getSystem().getLogger(),
      "initialization", "Beagle::GA::InitializationOp",
      uint2ordinal(i+1)+
      std::string(" bitstring is initialized as: ")+lActualBitString->serialize()
    );
  }
}

