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
 */

/*!
 *  \file   AllZerosEvalOp.cpp
 *  \brief  Implementation of the class AllZerosEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1 $
 *  $Date: 2003/05/24 19:30:16 $
 */

#include <cmath>
#include "AllZerosEvalOp.hpp"

using namespace Beagle;

/*!
 *  \brief Construct the individual evaluation operator for the All-Zeros problem.
 *  \param inName Name of the operator.
 */
AllZerosEvalOp::AllZerosEvalOp(std::string inName) :
  GA::EvaluationOp(inName)
{ }


/*!
 *  \brief Evaluate the fitness of the given GA individual.
 *  \param inIndividual Current GA individual to evaluate.
 *  \param ioContext Evolutionary context.
 *  \return Handle to the fitness value of the GA individual.
 */
Fitness::Handle AllZerosEvalOp::evaluate(GA::Individual& inIndividual, Context& ioContext)
{
  unsigned int lNumberOnes = 0;
  for(unsigned int i=0; i<inIndividual[0]->size(); ++i) {
    if((*inIndividual[0])[i] == true) ++lNumberOnes;
  }
  return new FitnessSimpleMin(double(lNumberOnes));
}
