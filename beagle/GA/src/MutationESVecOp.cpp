/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2004 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/GA/src/MutationESVecOp.cpp
 *  \brief  Source code of class GA::MutationESVecOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2004/01/17 20:38:02 $
 */

#include <cfloat>
#include <cmath>
#include <algorithm>
#include <string>

#include "beagle/GA/MutationESVecOp.hpp"
#include "beagle/GA/ESVector.hpp"
#include "beagle/RunTimeException.hpp"
#include "beagle/ValidationException.hpp"
#include "beagle/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a evolution strategy mutation operator.
 *  \param inMutationPbName ES mutation probability parameter name used in register.
 *  \param inMinStrategyName Minimum strategy parameter parameter name.
 *  \param inName Name of the operator.
 */
GA::MutationESVecOp::MutationESVecOp(std::string inMutationPbName,
                                     std::string inMinStrategyName,
                                     std::string inName) :
  MutationOp(inMutationPbName, inName),
  mMinStrategyName(inMinStrategyName)
{ }


/*!
 *  \brief Initialize the ES mutation operator.
 *  \param ioSystem System of the evolution.
 */
void GA::MutationESVecOp::initialize(System& ioSystem)
{
  MutationOp::initialize(ioSystem);
  if(ioSystem.getRegister().isRegistered(mMutationPbName)) {
    ioSystem.getRegister().deleteEntry(mMutationPbName);
  }
  
  if(ioSystem.getRegister().isRegistered(mMutationPbName)) {
    mMutationProba = castHandleT<Float>(ioSystem.getRegister()[mMutationPbName]);
  } else {
    mMutationProba = new Float(float(1.0));
    Register::Description lDescription(
      "Individual ES mutation prob.",
      "Float",
      "1.0",
      "ES mutation probability for each individual."
    );
    ioSystem.getRegister().addEntry(mMutationPbName, mMutationProba, lDescription);
  }

  if(ioSystem.getRegister().isRegistered(mMinStrategyName)) {
    mMinStrategy = castHandleT<Float>(ioSystem.getRegister()[mMinStrategyName]);
  } else {
    mMinStrategy = new Float(float(0.01));
    Register::Description lDescription(
      "Minimum strategy parameter",
      "Float",
      "0.01",
      "Minimum mutation strategy parameter allowed."
    );
    ioSystem.getRegister().addEntry(mMinStrategyName, mMinStrategy, lDescription);
  }
}


/*!
 *  \brief Mutate an ES individual.
 *  \param ioIndividual ES individual to mutate.
 *  \param ioContext Context of the evolution.
 *  \return True as individual are always mutated.
 */
bool GA::MutationESVecOp::mutate(Beagle::Individual& ioIndividual, Context& ioContext)
{
  Beagle_ValidateParameterM(mMinStrategy->getWrappedValue()>=0.0,mMinStrategyName,"<0");

  Beagle_LogVerboseM(
    ioContext.getSystem().getLogger(),
    "mutation", "Beagle::GA::MutationESVecOp",
    std::string("Applying evolution strategy mutation to an individual")
  );

  for(unsigned int i=0; i<ioIndividual.size(); i++) {
    GA::ESVector::Handle lVector = castHandleT<GA::ESVector>(ioIndividual[i]);
    Beagle_LogVerboseM(
      ioContext.getSystem().getLogger(),
      "mutation", "Beagle::GA::MutationESVecOp",
      std::string("Mutating the ")+uint2ordinal(i+1)+" ES vector"
    );
    Beagle_LogDebugM(
      ioContext.getSystem().getLogger(),
      "mutation", "Beagle::GA::MutationESVecOp",
      std::string("The ES vector before mutation: ")+lVector->serialize()
    );

    float lT      = 1.0 / std::sqrt(2.0 * std::sqrt(double(lVector->size())));
    float lTPrime = 1.0 / std::sqrt(2.0 * lVector->size());
    float lN      = ioContext.getSystem().getRandomizer().rollGaussian(0.0, 1.0);
    for(unsigned int j=0; j<lVector->size(); j++) {
      float lNi = ioContext.getSystem().getRandomizer().rollGaussian(0.0, 1.0);
        
      (*lVector)[j].mStrategy *= std::exp((lTPrime * lN) + (lT * lNi));
      if((*lVector)[j].mStrategy < mMinStrategy->getWrappedValue())
        (*lVector)[j].mStrategy = mMinStrategy->getWrappedValue();
      (*lVector)[j].mValue += (*lVector)[j].mStrategy * lNi;

      Beagle_LogDebugM(
        ioContext.getSystem().getLogger(),
        "mutation", "Beagle::GA::MutationESVecOp",
        std::string("ES mutating by adding ")+dbl2str((*lVector)[j].mStrategy * lNi)+
        std::string(" to the value and multiplying the strategy by ")+
        dbl2str(std::exp((lTPrime * lN) + (lT * lNi)))+
        std::string(" to mutate the pair ")+uint2str(j)+
        std::string(" of the ES vector")
      );
    }
    
    Beagle_LogDebugM(
      ioContext.getSystem().getLogger(),
      "mutation", "Beagle::GA::MutationESVecOp",
      std::string("ES vector after mutation: ")+lVector->serialize()
    );
  }
  return true;
}



