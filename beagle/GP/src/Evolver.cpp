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
 *  \file   beagle/GP/src/Evolver.cpp
 *  \brief  Source code of class GP::Evolver.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2003/10/23 15:09:48 $
 */

#include <string>

#include "beagle/GP/Evolver.hpp"
#include "beagle/TermMaxGenOp.hpp"
#include "beagle/IfThenElseOp.hpp"
#include "beagle/MilestoneReadOp.hpp"
#include "beagle/GP/InitGrowOp.hpp"
#include "beagle/GP/InitFullOp.hpp"
#include "beagle/GP/InitHalfOp.hpp"
#include "beagle/GP/StatsCalcFitnessKozaOp.hpp"
#include "beagle/GP/StatsCalcFitnessSimpleOp.hpp"
#include "beagle/GP/TermMaxHitsOp.hpp"
#include "beagle/MilestoneWriteOp.hpp"
#include "beagle/SelectTournamentOp.hpp"
#include "beagle/GP/CrossoverOp.hpp"
#include "beagle/GP/MutationStandardOp.hpp"
#include "beagle/GP/MutationShrinkOp.hpp"
#include "beagle/GP/MutationSwapOp.hpp"
#include "beagle/GP/MutationSwapSubtreeOp.hpp"
#include "beagle/MigrationRandomRingOp.hpp"
#include "beagle/GP/EvaluationOp.hpp"
#include "beagle/GP/InitGrowConstrainedOp.hpp"
#include "beagle/GP/InitFullConstrainedOp.hpp"
#include "beagle/GP/InitHalfConstrainedOp.hpp"
#include "beagle/GP/CrossoverConstrainedOp.hpp"
#include "beagle/GP/MutationStandardConstrainedOp.hpp"
#include "beagle/GP/MutationShrinkConstrainedOp.hpp"
#include "beagle/GP/MutationSwapConstrainedOp.hpp"
#include "beagle/GP/MutationSwapSubtreeConstrainedOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GP Generational evolver.
 *  \param inEvalOp GP evaluation operator.
 */
GP::Evolver::Evolver(Beagle::EvaluationOp::Handle inEvalOp)
{
  build(inEvalOp);
}


/*!
 *  \brief Build the predefined GP Generational evolver.
 *  \param inEvalOp GP evaluation operator.
 */
void GP::Evolver::build(Beagle::EvaluationOp::Handle inEvalOp)
{
  addOperator(inEvalOp);
  addOperator(new InitGrowOp);
  addOperator(new InitFullOp);
  addOperator(new InitHalfOp);
  addOperator(new GP::CrossoverOp);
  addOperator(new MutationStandardOp);
  addOperator(new MutationShrinkOp);
  addOperator(new MutationSwapOp);
  addOperator(new MutationSwapSubtreeOp);
  addOperator(new InitGrowConstrainedOp);
  addOperator(new InitFullConstrainedOp);
  addOperator(new InitHalfConstrainedOp);
  addOperator(new CrossoverConstrainedOp);
  addOperator(new MutationStandardConstrainedOp);
  addOperator(new MutationShrinkConstrainedOp);
  addOperator(new MutationSwapConstrainedOp);
  addOperator(new MutationSwapSubtreeConstrainedOp);
  addOperator(new StatsCalcFitnessKozaOp);
  addOperator(new GP::StatsCalcFitnessSimpleOp);
  addOperator(new TermMaxHitsOp);
    
  addBootStrapOp("IfThenElseOp");
  IfThenElseOp::Handle lITE = castHandleT<IfThenElseOp>(getBootStrapSet().back());
  lITE->setConditionTag("ms.restart.file");
  lITE->setConditionValue("");
  lITE->insertPositiveOp("GP-InitHalfOp", getOperatorMap());
  lITE->insertPositiveOp(inEvalOp->getName(), getOperatorMap());
  lITE->insertPositiveOp("GP-StatsCalcFitnessSimpleOp", getOperatorMap());
  lITE->insertNegativeOp("MilestoneReadOp", getOperatorMap());
  addBootStrapOp("TermMaxGenOp");
  addBootStrapOp("MilestoneWriteOp");

  addMainLoopOp("SelectTournamentOp");
  addMainLoopOp("GP-CrossoverOp");
  addMainLoopOp("GP-MutationStandardOp");
  addMainLoopOp("GP-MutationShrinkOp");
  addMainLoopOp("GP-MutationSwapOp");
  addMainLoopOp("GP-MutationSwapSubtreeOp");
  addMainLoopOp(inEvalOp->getName());
  addMainLoopOp("MigrationRandomRingOp");
  addMainLoopOp("GP-StatsCalcFitnessSimpleOp");
  addMainLoopOp("TermMaxGenOp");
  addMainLoopOp("MilestoneWriteOp");
}
