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
 *  \file    MaxGenerationTermOp.cpp
 *  \brief   Source code of class MaxGenerationTermOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 12, 2002
 *
 *  $Id: MaxGenerationTermOp.cpp,v 1.6 2002/03/20 21:00:01 cgagne Exp cgagne $
 */

#include "beagle/MaxGenerationTermOp.hpp"
#include "beagle/IntegerVector.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a termination check operator based on a maximum generation value.
 *  \param inName Name of the operator.
 */
MaxGenerationTermOp::MaxGenerationTermOp(std::string inName) :
  TerminationCheckOp(inName),
  mMaxGeneration(new UInt(50))
{ }


/*!
 *  \brief Initialize the maximum generation termination operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void MaxGenerationTermOp::initialize(System& ioSystem)
{
  Register::Description lDescription(
    std::string("Maximum generations of evolution"),
    std::string("UInt"),
    std::string("50"),
    std::string("Number of generations the evolution spans before termination. ")+
    std::string("A zero value means that the evolution will not be interrupted.")
  );
  ioSystem.getRegister().addEntry(std::string("evol.maxgeneration"), mMaxGeneration, lDescription);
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
  if(inContext.getGeneration() == mMaxGeneration->getWrappedValue()) {
    IntegerVector::Handle lPopSize =
      object_cast<IntegerVector>(inContext.getSystem().getRegister()[std::string("pop.size")]);
    if(inContext.getDemeIndex() == (lPopSize->size()-1)) return true;
  }
  return false;
}


