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
 *  \file   beagle/GA/src/Evolver.cpp
 *  \brief  Source code of class GA::Evolver.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.8 $
 *  $Date: 2003/09/18 15:55:14 $
 */

#include <string>

#include "beagle/GA/Evolver.hpp"
#include "beagle/TermMaxGenOp.hpp"
#include "beagle/IfThenElseOp.hpp"
#include "beagle/MilestoneReadOp.hpp"
#include "beagle/GA/InitializationOp.hpp"
#include "beagle/StatsCalcFitnessSimpleOp.hpp"
#include "beagle/MilestoneWriteOp.hpp"
#include "beagle/SelectTournamentOp.hpp"
#include "beagle/GA/CrossoverOp.hpp"
#include "beagle/GA/MutationOp.hpp"
#include "beagle/MigrationRandomRingOp.hpp"
#include "beagle/GA/EvaluationOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GA Generational evolver.
 *  \param inEvalOp GA evaluation operator.
 *  \param inBitStringSize Size of the GA bit strings.
 */
GA::Evolver::Evolver(Beagle::EvaluationOp::Handle inEvalOp,
                     const IntegerVector& inBitStringSize) :
  Beagle::Evolver()
{
  build(inEvalOp, inBitStringSize);
}


/*!
 *  \brief Build the predefined GA Generational evolver.
 *  \param inEvalOp GA evaluation operator.
 *  \param inBitStringSize Size of the GA bit strings.
 */
void GA::Evolver::build(Beagle::EvaluationOp::Handle inEvalOp,
                        const IntegerVector& inBitStringSize)
{
  addOperator(inEvalOp);
  addOperator(new GA::InitializationOp);
  addOperator(new GA::CrossoverOp);
  addOperator(new GA::MutationOp);

  addBootStrapOp("IfThenElseOp");
  IfThenElseOp::Handle lITE = castHandleT<IfThenElseOp>(getBootStrapSet().back());
  lITE->setConditionTag("ms.restart.file");
  lITE->setConditionValue("");
  lITE->insertPositiveOp("GA-InitializationOp", getOperatorMap());
  GA::InitializationOp::Handle lInitGA =
    castHandleT<GA::InitializationOp>(lITE->getPositiveSet().back());
  lInitGA->getBitStringSize() = inBitStringSize;
  lITE->insertPositiveOp(inEvalOp->getName(), getOperatorMap());
  lITE->insertPositiveOp("StatsCalcFitnessSimpleOp", getOperatorMap());
  lITE->insertNegativeOp("MilestoneReadOp", getOperatorMap());
  addBootStrapOp("TermMaxGenOp");
  addBootStrapOp("MilestoneWriteOp");  

  addMainLoopOp("SelectTournamentOp");
  addMainLoopOp("GA-CrossoverOp");
  addMainLoopOp("GA-MutationOp");
  addMainLoopOp(inEvalOp->getName());
  addMainLoopOp("MigrationRandomRingOp");
  addMainLoopOp("StatsCalcFitnessSimpleOp");
  addMainLoopOp("TermMaxGenOp");
  addMainLoopOp("MilestoneWriteOp");
}
