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
 *  \file   beagle/GA/src/EvolverBitString.cpp
 *  \brief  Source code of class GA::EvolverBitString.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2003/10/30 18:22:52 $
 */

#include <string>

#include "beagle/GA/EvolverBitString.hpp"
#include "beagle/TermMaxGenOp.hpp"
#include "beagle/IfThenElseOp.hpp"
#include "beagle/MilestoneReadOp.hpp"
#include "beagle/GA/InitBitStrOp.hpp"
#include "beagle/StatsCalcFitnessSimpleOp.hpp"
#include "beagle/MilestoneWriteOp.hpp"
#include "beagle/SelectTournamentOp.hpp"
#include "beagle/GA/CrossoverOnePointBitStrOp.hpp"
#include "beagle/GA/CrossoverTwoPointsBitStrOp.hpp"
#include "beagle/GA/CrossoverUniformBitStrOp.hpp"
#include "beagle/GA/MutationFlipBitStrOp.hpp"
#include "beagle/MigrationRandomRingOp.hpp"
#include "beagle/EvaluationOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GA Generational evolver.
 *  \param inEvalOp Evaluation operator.
 *  \param inBitStringSize Size of the GA bit strings.
 */
GA::EvolverBitString::EvolverBitString(Beagle::EvaluationOp::Handle inEvalOp,
                                       const IntegerVector& inBitStringSize) 
{
  build(inEvalOp, inBitStringSize);
}


/*!
 *  \brief Build the predefined GA Generational evolver.
 *  \param inEvalOp Evaluation operator.
 *  \param inBitStringSize Size of the GA bit strings.
 */
void GA::EvolverBitString::build(Beagle::EvaluationOp::Handle inEvalOp,
                                 const IntegerVector& inBitStringSize)
{
  addOperator(inEvalOp);
  addOperator(new GA::InitBitStrOp);
  addOperator(new GA::CrossoverOnePointBitStrOp);
  addOperator(new GA::CrossoverTwoPointsBitStrOp);
  addOperator(new GA::CrossoverUniformBitStrOp);
  addOperator(new GA::MutationFlipBitStrOp);

  addBootStrapOp("IfThenElseOp");
  IfThenElseOp::Handle lITE = castHandleT<IfThenElseOp>(getBootStrapSet().back());
  lITE->setConditionTag("ms.restart.file");
  lITE->setConditionValue("");
  lITE->insertPositiveOp("GA-InitBitStrOp", getOperatorMap());
  GA::InitBitStrOp::Handle lInitGA =
    castHandleT<GA::InitBitStrOp>(lITE->getPositiveSet().back());
  lInitGA->getBitStringSize() = inBitStringSize;
  lITE->insertPositiveOp(inEvalOp->getName(), getOperatorMap());
  lITE->insertPositiveOp("StatsCalcFitnessSimpleOp", getOperatorMap());
  lITE->insertNegativeOp("MilestoneReadOp", getOperatorMap());
  addBootStrapOp("TermMaxGenOp");
  addBootStrapOp("MilestoneWriteOp");  

  addMainLoopOp("SelectTournamentOp");
  addMainLoopOp("GA-CrossoverOnePointBitStrOp");
  addMainLoopOp("GA-MutationFlipBitStrOp");
  addMainLoopOp(inEvalOp->getName());
  addMainLoopOp("MigrationRandomRingOp");
  addMainLoopOp("StatsCalcFitnessSimpleOp");
  addMainLoopOp("TermMaxGenOp");
  addMainLoopOp("MilestoneWriteOp");
}

