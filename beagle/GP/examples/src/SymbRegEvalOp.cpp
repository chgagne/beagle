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
 *  \file    SymbRegEvalOp.cpp
 *  \brief   Implementation of the class SymbRegEvalOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2002/06/12 16:47:46 $
 */

#include <cmath>
#include "SymbRegEvalOp.hpp"

using namespace Beagle;

/*!
 *  \brief Construct a new symbolic regression evaluation operator.
 *  \param inName Name of the evaluation operator.
 */
SymbRegEvalOp::SymbRegEvalOp(std::string inName) :
  GP::EvaluationOp(inName),
  mX(20),
  mY(20)
{ }


/*!
 * \brief Initialize the symbolic regression evaluation operator by sampling the function.
 * \param ioSystem System to use to initialize the operator.
 */
void SymbRegEvalOp::initialize(System& ioSystem)
{
  GP::EvaluationOp::initialize(ioSystem);
  for(unsigned int i=0; i<mX.size(); i++) {
    mX[i] = ioSystem.getRandomizer().rollUniform(-1.0,1.0);
    mY[i] = mX[i]*(mX[i]*(mX[i]*(mX[i]+1.0)+1.0)+1.0);
  }
}


/*!
 *  \brief Evaluate the individual fitness for the symbolic regression problem.
 *  \param inIndividual Individual to evaluate.
 *  \param ioContext Evolutionary context.
 *  \return Handle to the fitness measure,
 */
Fitness::Handle SymbRegEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
  unsigned int lHits = 0;
  double       lSquareErr = 0.0;
  for(unsigned int i=0; i<mX.size(); i++) {
    setValue("x", mX[i], ioContext);
    Double lResult;
    inIndividual.run(lResult, ioContext);
    double lError = std::fabs(mY[i]-lResult);
    if(lError < 0.01) lHits++;
    lSquareErr += (lError*lError);
  }
  double lMSE  = lSquareErr / mX.size();
  double lRMSE = std::sqrt(lMSE);
  double lNorm = (1.0 / (lRMSE + 1.0));
  return new GP::KozaFitness(lNorm, lRMSE, lMSE, lSquareErr, lHits);
}
