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
 *  \file   beagle/GP/src/EvolverSteadyState.cpp
 *  \brief  Source code of class GP::EvolverSteadyState.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2003/04/02 17:18:39 $
 */

#include <string>

#include "beagle/GP/EvolverSteadyState.hpp"
#include "beagle/TermMaxGenOp.hpp"
#include "beagle/RegisterReadOp.hpp"
#include "beagle/IfThenElseOp.hpp"
#include "beagle/GP/MilestoneReadOp.hpp"
#include "beagle/GP/InitHalfOp.hpp"
#include "beagle/StatsCalculateOp.hpp"
#include "beagle/MilestoneWriteOp.hpp"
#include "beagle/SelectTournamentOp.hpp"
#include "beagle/SteadyStateOp.hpp"
#include "beagle/GP/CrossoverOp.hpp"
#include "beagle/GP/MutationStandardOp.hpp"
#include "beagle/GP/MutationShrinkOp.hpp"
#include "beagle/GP/MutationSwapOp.hpp"
#include "beagle/MigrationRandomRingOp.hpp"
#include "beagle/GP/EvaluationOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GP steady-state evolver.
 *  \param inEvalOp GP evaluation operator.
 */
GP::EvolverSteadyState::EvolverSteadyState(Beagle::EvaluationOp::Handle inEvalOp)
{
  build(inEvalOp, new TermMaxGenOp);
}


/*!
 *  \brief Construct a GP Generational evolver.
 *  \param inEvalOp GP evaluation operator.
 *  \param inTermOp Termination operator used.
 */
GP::EvolverSteadyState::EvolverSteadyState(Beagle::EvaluationOp::Handle inEvalOp,
                                           Beagle::TerminationOp::Handle inTermOp)
{
  build(inEvalOp, inTermOp);
}


/*!
 *  \brief Build the predefined GP Generational evolver.
 *  \param inEvalOp GP evaluation operator.
 *  \param inTermOp Termination operator used.
 */
void GP::EvolverSteadyState::build(Beagle::EvaluationOp::Handle inEvalOp,
                                   Beagle::TerminationOp::Handle inTermOp)
{
  RegisterReadOp::Handle         lReadParam        = new RegisterReadOp;
  IfThenElseOp::Handle           lIfRestart =
    new IfThenElseOp("ms.restart.filename", new String);
  GP::MilestoneReadOp::Handle    lReadMS           = new GP::MilestoneReadOp;
  GP::InitHalfOp::Handle         lInitGP           = new GP::InitHalfOp;
  StatsCalculateOp::Handle       lCalcStats        = new StatsCalculateOp;
  MilestoneWriteOp::Handle       lWriteMS          = new MilestoneWriteOp;
  SteadyStateOp::Handle          lSteadyState      = new SteadyStateOp;
  SelectTournamentOp::Handle     lTournSelect      = new SelectTournamentOp;
  GP::CrossoverOp::Handle        lCrossover        = new GP::CrossoverOp;
  GP::MutationStandardOp::Handle lStandardMutation = new GP::MutationStandardOp;
  GP::MutationShrinkOp::Handle   lShrinkMutation   = new GP::MutationShrinkOp;
  GP::MutationSwapOp::Handle     lSwapMutation     = new GP::MutationSwapOp;
  MigrationRandomRingOp::Handle  lMigration        = new MigrationRandomRingOp;

  addBootStrapOp(lReadParam);
  lIfRestart->insertPositiveOp(lInitGP);
  lIfRestart->insertPositiveOp(inEvalOp);
  lIfRestart->insertPositiveOp(lCalcStats);
  lIfRestart->insertNegativeOp(lReadMS);
  addBootStrapOp(lIfRestart);
  addBootStrapOp(inTermOp);
  addBootStrapOp(lWriteMS);

  addMainLoopOp(lReadParam);
  lSteadyState->setEvaluationOp(inEvalOp);
  lSteadyState->setSelectionOp(lTournSelect);
  lSteadyState->insertCrossoverOp(lCrossover);
  lSteadyState->insertMutationOp(lStandardMutation);
  lSteadyState->insertMutationOp(lShrinkMutation);
  lSteadyState->insertMutationOp(lSwapMutation);
  addMainLoopOp(lSteadyState);
  addMainLoopOp(lMigration);
  addMainLoopOp(lCalcStats);
  addMainLoopOp(inTermOp);
  addMainLoopOp(lWriteMS);
}
