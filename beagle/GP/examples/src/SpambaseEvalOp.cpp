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
 *  \file    SpambaseEvalOp.cpp
 *  \brief   Implementation of the class SpambaseEvalOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/13 04:06:58 $
 */

#include <cmath>
#include <fstream>
#include "SpambaseEvalOp.hpp"

#define SpambaseDataTestM 400

using namespace Beagle;


/*!
 *  \brief Construct a new spambase evaluation operator.
 *  \param inName Name of the evaluation operator.
 */
SpambaseEvalOp::SpambaseEvalOp(std::string inName) :
  GP::EvaluationOp(inName)
{ }


/*!
 *  \brief Evaluate the individual fitness for the spambase problem.
 *  \param inIndividual Individual to evaluate.
 *  \param ioContext Evolutionary context.
 *  \return Handle to the fitness measure,
 */
Fitness::Handle SpambaseEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
  unsigned int lGoodOutput    = 0;
  unsigned int lGoodNonSpam   = 0;
  unsigned int lGoodSpam      = 0;
  unsigned int lNumberSpam    = 0;
  unsigned int lNumberNonSpam = 0;
  std::random_shuffle(mShuffledTable.begin(), mShuffledTable.end(),
                      ioContext.getSystem().getRandomizer());
  for(unsigned int i=0; i<SpambaseDataTestM; i++) {
    unsigned int lIndex = mShuffledTable[i];
    for(unsigned int j=0; j<mInputs[lIndex].size(); j++) {
      setValue((std::string("IN")+uint2str(j)), mInputs[lIndex][j], ioContext);
    }
    Bool lResult;
    inIndividual.run(lResult, ioContext);
    if(mOutputs[lIndex] == true) lNumberSpam++;
    else lNumberNonSpam++;
    if(lResult.getWrappedValue() == mOutputs[lIndex].getWrappedValue()) {
      lGoodOutput++;
      if(lResult == true) lGoodSpam++;
      else lGoodNonSpam++;
    }
  }
  double lRate         = double(lGoodOutput)  / SpambaseDataTestM;
  double lRateSpam     = double(lGoodSpam)    / lNumberSpam;
  double lRateNonSpam  = double(lGoodNonSpam) / lNumberNonSpam;
  return new GP::KozaFitness(lRate, lRateSpam, lRateNonSpam, 0., lGoodOutput);
}


/*!
 *  \brief Read data of the spambase problem.
 *  \param inFilename Name of the file in which the spambase problem data are.
 *  \param inSizeData Number of entry in the data base.
 *  \throw InternalException When the file format is not valid.
 */
void SpambaseEvalOp::readData(std::string inFilename, unsigned int inSizeData)
{
  mInputs.resize(inSizeData);
  mOutputs.resize(inSizeData);
  std::ifstream lDataIS(inFilename.c_str());
  if(!lDataIS) throw Beagle_InternalExceptionM(
    std::string("Could not open spambase data file \"")+inFilename+std::string("\"."));
  for(unsigned int i=0; i<inSizeData; i++) {
    std::string lStringData;
    if(!lDataIS) throw Beagle_InternalExceptionM(
      std::string("Could not open spambase data file \"")+inFilename+std::string("\"."));
    lDataIS >> lStringData;
    unsigned int lStringPos = 0;
    mInputs[i].resize(57);
    for(unsigned int j=0; j<mInputs[i].size(); j++) {
      unsigned int lFoundPos = lStringData.find(',', lStringPos);
      if(lFoundPos >= lStringData.size()) throw Beagle_InternalExceptionM(
        std::string("Bad format of spambase data file \"")+inFilename+std::string("\"."));
      std::string lBuffer(lStringData, lStringPos, lFoundPos-lStringPos);
      mInputs[i][j] = str2dbl(lBuffer);
      lStringPos = lFoundPos + 1;
    }
    std::string lBuffer2(lStringData, lStringPos, 1);
    mOutputs[i] = (bool)str2uint(lBuffer2);
  }
  lDataIS.close();
  mShuffledTable.clear();
  for(unsigned int i=0; i<inSizeData; i++) mShuffledTable.push_back(i);
}

