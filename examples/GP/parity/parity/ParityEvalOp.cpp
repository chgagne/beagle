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
 *  \file   ParityEvalOp.cpp
 *  \brief  Implementation of the class ParityEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2003/09/18 15:55:26 $
 */

#include <cmath>
#include "ParityEvalOp.hpp"

#define ParitySizeM  64
#define ParityFanInM 6

using namespace Beagle;


/*!
 *  \brief Construct a new parity-6 evaluation operator.
 *  \param inName Name of the evaluation operator.
 */
ParityEvalOp::ParityEvalOp(std::string inName) :
  GP::EvaluationOp(inName),
  mInputs(ParitySizeM),
  mOutputs(ParitySizeM)
{ }


/*!
 * \brief Initialize the parity-6 evaluation operator by creating the test tables.
 * \param ioSystem System to use to initialize the operator.
 */
void ParityEvalOp::initialize(System& ioSystem)
{
  GP::EvaluationOp::initialize(ioSystem);
  mInputs.resize(ParitySizeM);
  mOutputs.resize(ParitySizeM);
  for(unsigned int i=0; i<ParitySizeM; i++) {
    mInputs[i].resize(ParityFanInM);
    unsigned int lValue = i;
    unsigned int lDividor = ParitySizeM;
    bool lParity  = true;
    for(unsigned int j=0; j<ParityFanInM; j++) {
      lDividor /= 2;
      if(lValue >= lDividor) {
        mInputs[i][j] = true;
        lParity = !lParity;
        lValue  -= lDividor;
      }
      else mInputs[i][j] = false;
    }
    mOutputs[i] = lParity;
  }
}


/*!
 *  \brief Evaluate the individual fitness for the parity-6 problem.
 *  \param inIndividual Individual to evaluate.
 *  \param ioContext Evolutionary context.
 *  \return Handle to the fitness measure,
 */
Fitness::Handle ParityEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
  unsigned int lGoodOutput = 0;
  unsigned int lGoodZero   = 0;
  unsigned int lGoodOne    = 0;
  for(unsigned int i=0; i<ParitySizeM; i++) {
    for(unsigned int j=0; j<ParityFanInM; j++) {
      std::string lName = "IN";
      lName += uint2str(j);
      setValue(lName, mInputs[i][j], ioContext);
    }
    Bool lResult;
    inIndividual.run(lResult, ioContext);
    if(lResult.getWrappedValue() == mOutputs[i].getWrappedValue()) {
      lGoodOutput++;
      if(lResult == true) lGoodOne++;
      else lGoodZero++;
    }
  }
  double lRate     = double(lGoodOutput) / ParitySizeM;
  double lRateOne  = double(lGoodOne)    / (ParitySizeM / 2);
  double lRateZero = double(lGoodZero)   / (ParitySizeM / 2);
  return new GP::FitnessKoza(lRate, lRateOne, lRateZero, 0., lGoodOutput);
}

