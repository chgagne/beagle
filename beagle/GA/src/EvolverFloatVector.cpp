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
 *  \file   beagle/GA/src/EvolverFloatVector.cpp
 *  \brief  Source code of class GA::EvolverFloatVector.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2004/01/15 21:08:56 $
 */

#include <string>

#include "beagle/GA/EvolverFloatVector.hpp"
#include "beagle/TermMaxGenOp.hpp"
#include "beagle/IfThenElseOp.hpp"
#include "beagle/MilestoneReadOp.hpp"
#include "beagle/GA/InitFltVecOp.hpp"
#include "beagle/StatsCalcFitnessSimpleOp.hpp"
#include "beagle/MilestoneWriteOp.hpp"
#include "beagle/SelectTournamentOp.hpp"
#include "beagle/GA/CrossoverOnePointFltVecOp.hpp"
#include "beagle/GA/CrossoverTwoPointsFltVecOp.hpp"
#include "beagle/GA/CrossoverUniformFltVecOp.hpp"
#include "beagle/GA/CrossoverBlendFltVecOp.hpp"
#include "beagle/GA/MutationGaussianFltVecOp.hpp"
#include "beagle/MigrationRandomRingOp.hpp"
#include "beagle/EvaluationOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a real-valued GA evolver.
 *  \param inEvalOp Evaluation operator.
 *  \param inFloatVectorSize Size of the GA float vectors.
 */
GA::EvolverFloatVector::EvolverFloatVector(Beagle::EvaluationOp::Handle inEvalOp,
                                           const IntegerVector& inFloatVectorSize)
{
  build(inEvalOp, inFloatVectorSize);
}


/*!
 *  \brief Build the predefined real-valued GA evolver.
 *  \param inEvalOp Evaluation operator.
 *  \param inFloatVectorSize Size of the GA float vectors.
 */
void GA::EvolverFloatVector::build(Beagle::EvaluationOp::Handle inEvalOp,
                                   const IntegerVector& inFloatVectorSize)
{
  addOperator(inEvalOp);
  addOperator(new GA::InitFltVecOp);
  addOperator(new GA::CrossoverBlendFltVecOp);
  addOperator(new GA::CrossoverOnePointFltVecOp);
  addOperator(new GA::CrossoverTwoPointsFltVecOp);
  addOperator(new GA::CrossoverUniformFltVecOp);
  addOperator(new GA::MutationGaussianFltVecOp);

  addBootStrapOp("IfThenElseOp");
  IfThenElseOp::Handle lITE = castHandleT<IfThenElseOp>(getBootStrapSet().back());
  lITE->setConditionTag("ms.restart.file");
  lITE->setConditionValue("");
  lITE->insertPositiveOp("GA-InitFltVecOp", getOperatorMap());
  GA::InitFltVecOp::Handle lInitGA =
    castHandleT<GA::InitFltVecOp>(lITE->getPositiveSet().back());
  lInitGA->getFloatVectorSize() = inFloatVectorSize;
  lITE->insertPositiveOp(inEvalOp->getName(), getOperatorMap());
  lITE->insertPositiveOp("StatsCalcFitnessSimpleOp", getOperatorMap());
  lITE->insertNegativeOp("MilestoneReadOp", getOperatorMap());
  addBootStrapOp("TermMaxGenOp");
  addBootStrapOp("MilestoneWriteOp");  

  addMainLoopOp("SelectTournamentOp");
  addMainLoopOp("GA-CrossoverBlendFltVecOp");
  addMainLoopOp("GA-MutationGaussianFltVecOp");
  addMainLoopOp(inEvalOp->getName());
  addMainLoopOp("MigrationRandomRingOp");
  addMainLoopOp("StatsCalcFitnessSimpleOp");
  addMainLoopOp("TermMaxGenOp");
  addMainLoopOp("MilestoneWriteOp");
}

