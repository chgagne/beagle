/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/src/MaxGenerationTermOp.cpp
 *  \brief  Source code of class MaxGenerationTermOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.12 $
 *  $Date: 2002/07/18 02:52:30 $
 */

#include "beagle/MaxGenerationTermOp.hpp"
#include "beagle/IntegerVector.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a termination check operator based on a maximum generation value.
 *  \param inName Name of the operator.
 */
MaxGenerationTermOp::MaxGenerationTermOp(std::string inName) :
  TerminationOp(inName),
  mMaxGeneration(NULL),
  mPopSize(NULL)
{ }


/*!
 *  \brief Initialize the maximum generation termination operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void MaxGenerationTermOp::initialize(System& ioSystem)
{
  if(ioSystem.getRegister().isRegistered("evol.maxgeneration")) {
    mMaxGeneration =
      castHandleT<UInt>(ioSystem.getRegister().getEntry("evol.maxgeneration"));
  } else {
    mMaxGeneration = new UInt(50);
    std::string lLongDescrip = "Number of generations the evolution spans before termination. ";
    lLongDescrip += "A zero value means that the evolution will not be interrupted.";
    Register::Description lDescription(
      "Maximum generations of evolution",
      "UInt",
      "50",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("evol.maxgeneration", mMaxGeneration, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("pop.size")) {
    mPopSize = castHandleT<IntegerVector>(ioSystem.getRegister().getEntry("pop.size"));
  } else {
    mPopSize = new IntegerVector(1,100);
    std::string lLongDescrip = "Size of the population (number of individuals in each deme). ";
    lLongDescrip += "Format is S1/S2/.../Sn, where Si is the size of the ith deme.";
    Register::Description lDescription(
      "Size of the population",
      "IntegerVector",
      "100",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("pop.size", mPopSize, lDescription);
  }
}


/*!
 *  \brief Check if the maximum number of generation is reached.
 *  \param inDeme Actual deme of the evolution.
 *  \param inContext Actual evolution context.
 *  \return True if the ending criterion is reached, false if not.
 */
bool MaxGenerationTermOp::terminate(const Deme& inDeme, const Context& inContext)
{
  if(mMaxGeneration->getWrappedValue() == 0) return false;
  if(inContext.getGeneration() > mMaxGeneration->getWrappedValue()) return true;
  if((inContext.getGeneration() == mMaxGeneration->getWrappedValue()) &&
     (inContext.getDemeIndex() == (inContext.getVivarium().size()-1))) return true;
  return false;
}


