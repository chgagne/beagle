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
 *  \file    MaxFctEvalOp.cpp
 *  \brief   Implementation of the class MaxFctEvalOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 26, 2002
 *
 *  $Id: MaxFctEvalOp.cpp,v 1.2 2002/03/21 21:00:29 cgagne Exp cgagne $
 */

#include <cmath>
#include "MaxFctEvalOp.hpp"

using namespace Beagle;

/*!
 *  \brief Construct the individual evaluation operator for maximising the function.
 *  \param lEncoding Enconding of the variables (in bits).
 *  \param inName Name of the operator.
 */
MaxFctEvalOp::MaxFctEvalOp(std::vector<unsigned int> inEncoding,
                           std::string inName) :
  GA::EvaluationOp(inName)
{
  if(inEncoding.size() != 5)
    throw ValidationException(std::string("Size of the encoding vector is different from 5!"));
  for(unsigned int i=0; i<5; i++) {
    GA::BitString::DecodingKey lKey(-200.0, 200.0, inEncoding[i]);
    mDecodingKeys.push_back(lKey);
  }
}


/*!
 *  \brief Evaluate the fitness of the given GA individual.
 *  \param inIndividual Current GA individual to evaluate.
 *  \param ioContext Evolutionary context.
 *  \return Handle to the fitness value of the GA individual.
 */
Fitness::Handle MaxFctEvalOp::evaluateGA(GA::Individual& inIndividual, Context& ioContext)
{
  std::vector<long double> lX;
  inIndividual[0]->decode(mDecodingKeys, lX);
  long double lU   = 10.0;
  long double lSum = 0.0;
  for(unsigned int i=0; i<5; i++) {
    lSum += Beagle_Pow2M(lX[i]) + Beagle_Pow2M(lU);
    lU += lX[i];
  }
  lSum += lU;
  long double lF = 161.8 / lSum;
  return new SimpleFitness(double(lF));
}
