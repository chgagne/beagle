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
 *  \file    beagle/GP/src/EvaluationOp.cpp
 *  \brief   Source code of class GP::EvaluationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/12 21:09:15 $
 */

#include <string>

#include "beagle/GP/EvaluationOp.hpp"
#include "beagle/ValidationException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a evaluation operator.
 *  \param inName Name of the operator.
 */
GP::EvaluationOp::EvaluationOp(std::string inName) :
  Beagle::EvaluationOp(inName)
{ }


/*!
 *  \brief Evaluate a GP individual. Coded as a call to evaluateGP.
 *  \param inIndividual Reference to the individual to evaluate.
 *  \param ioContext Context of the evaluation.
 *  \return Handle to the fitness of the evaluated individual.
 */
Fitness::Handle GP::EvaluationOp::evaluate(Beagle::Individual& inIndividual,
                                           Beagle::Context& ioContext)
{
  return evaluate(castObjectT<GP::Individual&>(inIndividual),
                  castObjectT<GP::Context&>(ioContext));
}


/*!
 *  \brief Set the value of the named GP primitive of the primitive sets.
 *  \param inName Name of the variable to set.
 *  \param inValue Value of the primitive.
 *  \param ioContext Context of the evaluation.
 *  \throw Beagle::ValidationException If the named primitive is not found in any sets.
 */
void GP::EvaluationOp::setValue(std::string inName,
                                const Object& inValue,
                                GP::Context& ioContext) const
{
  GP::PrimitiveSuperSet& lSuperSet = ioContext.getSystem().getPrimitiveSuperSet();
  bool lValueFound = false;
  for(unsigned int i=0; i<lSuperSet.size(); i++) {
    Primitive::Handle lPrimitive = lSuperSet[i]->getPrimitiveByName(inName);
    if(!lPrimitive) continue;
    lValueFound = true;
    lPrimitive->setValue(inValue);
  }
  if(lValueFound == false) throw ValidationException(
    std::string("The primitive named \"") + inName + std::string("\" was not found in any ") +
    std::string("of the primitive sets. Maybe the primitive was not properly inserted ") +
    std::string("or the name is mispelled.")
  );
}

