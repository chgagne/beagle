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
 *  \file   beagle/GA/src/EvolverES.cpp
 *  \brief  Source code of class GA::EvolverES.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2004/01/15 21:08:56 $
 */

#include <string>

#include "beagle/GA/EvolverES.hpp"
#include "beagle/TermMaxGenOp.hpp"
#include "beagle/IfThenElseOp.hpp"
#include "beagle/MilestoneReadOp.hpp"
#include "beagle/GA/InitESVecOp.hpp"
#include "beagle/StatsCalcFitnessSimpleOp.hpp"
#include "beagle/MilestoneWriteOp.hpp"
#include "beagle/SelectTournamentOp.hpp"
#include "beagle/GA/CrossoverOnePointESVecOp.hpp"
#include "beagle/GA/CrossoverTwoPointsESVecOp.hpp"
#include "beagle/GA/CrossoverUniformESVecOp.hpp"
#include "beagle/GA/MutationESVecOp.hpp"
#include "beagle/MigrationRandomRingOp.hpp"
#include "beagle/EvaluationOp.hpp"
#include "beagle/MuCommaLambdaOp.hpp"
#include "beagle/SelectRandomOp.hpp"
#include "beagle/BreederNode.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a evolution strategy evolver.
 *  \param inEvalOp Evaluation operator.
 *  \param inESVectorSize Size of the ES vectors.
 */
GA::EvolverES::EvolverES(Beagle::EvaluationOp::Handle inEvalOp, const IntegerVector& inESVectorSize)
{
  build(inEvalOp, inESVectorSize);
}


/*!
 *  \brief Build the predefined evolution strategy evolver.
 *  \param inEvalOp Evaluation operator.
 *  \param inESVectorSize Size of the GA float vectors.
 */
void GA::EvolverES::build(Beagle::EvaluationOp::Handle inEvalOp, const IntegerVector& inESVectorSize)
{
  addOperator(inEvalOp);
  addOperator(new GA::InitESVecOp);
  addOperator(new GA::CrossoverOnePointESVecOp);
  addOperator(new GA::CrossoverTwoPointsESVecOp);
  addOperator(new GA::CrossoverUniformESVecOp);
  addOperator(new GA::MutationESVecOp);

  addBootStrapOp("IfThenElseOp");
  IfThenElseOp::Handle lITE = castHandleT<IfThenElseOp>(getBootStrapSet().back());
  lITE->setConditionTag("ms.restart.file");
  lITE->setConditionValue("");
  lITE->insertPositiveOp("GA-InitESVecOp", getOperatorMap());
  GA::InitESVecOp::Handle lInitES =
    castHandleT<GA::InitESVecOp>(lITE->getPositiveSet().back());
  lInitES->getESVectorSize() = inESVectorSize;
  lITE->insertPositiveOp(inEvalOp->getName(), getOperatorMap());
  lITE->insertPositiveOp("StatsCalcFitnessSimpleOp", getOperatorMap());
  lITE->insertNegativeOp("MilestoneReadOp", getOperatorMap());
  addBootStrapOp("TermMaxGenOp");
  addBootStrapOp("MilestoneWriteOp");  

  addMainLoopOp("MuCommaLambdaOp");
  MuCommaLambdaOp::Handle lMcLOp = castHandleT<MuCommaLambdaOp>(getMainLoopSet().back());
  BreederNode::Handle lRootNode = new BreederNode;
  lMcLOp->setRootNode(lRootNode);
  lRootNode->setBreederOp(castHandleT<BreederOp>(inEvalOp->giveReference()));
  BreederNode::Handle lMutNode = new BreederNode;
  lRootNode->setFirstChild(lMutNode);
  lMutNode->setBreederOp(castHandleT<BreederOp>(getOperator("GA-MutationESVecOp")->giveReference()));
  BreederNode::Handle lSelectNode = new BreederNode;
  lMutNode->setFirstChild(lSelectNode);
  lSelectNode->setBreederOp(castHandleT<BreederOp>(getOperator("SelectRandomOp")->giveReference()));
  addMainLoopOp("MigrationRandomRingOp");
  addMainLoopOp("StatsCalcFitnessSimpleOp");
  addMainLoopOp("TermMaxGenOp");
  addMainLoopOp("MilestoneWriteOp");
}

