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
 *  \file    beagle/GA/src/SteadyStateEvolver.cpp
 *  \brief   Source code of class GA::SteadyStateEvolver.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 21:09:14 $
 */

#include <string>

#include "beagle/GA/SteadyStateEvolver.hpp"
#include "beagle/MaxGenerationTermOp.hpp"
#include "beagle/ReadParametersOp.hpp"
#include "beagle/IfThenElseOp.hpp"
#include "beagle/ReadMilestoneOp.hpp"
#include "beagle/GA/InitializationOp.hpp"
#include "beagle/CalculateStatsOp.hpp"
#include "beagle/DisplayStatsOp.hpp"
#include "beagle/WriteMilestoneOp.hpp"
#include "beagle/TournamentSelectionOp.hpp"
#include "beagle/SteadyStateOp.hpp"
#include "beagle/GA/CrossoverOp.hpp"
#include "beagle/GA/MutationOp.hpp"
#include "beagle/RandomRingMigrationOp.hpp"
#include "beagle/GA/EvaluationOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GA steady-state evolver.
 *  \param inEvalOp GA evaluation operator.
 *  \param inBitStringSize Size of the GA bit strings.
 */
GA::SteadyStateEvolver::SteadyStateEvolver(Beagle::EvaluationOp::Handle inEvalOp,
                                           const IntegerVector& inBitStringSize)
{
  build(inEvalOp, new MaxGenerationTermOp, inBitStringSize);
}


/*!
 *  \brief Construct a GA steady-state evolver.
 *  \param inEvalOp GA evaluation operator.
 *  \param inTermOp Termination operator used.
 *  \param inBitStringSize Size of the GA bit strings.
 */
GA::SteadyStateEvolver::SteadyStateEvolver(Beagle::EvaluationOp::Handle inEvalOp,
                                           Beagle::TerminationOp::Handle inTermOp,
                                           const IntegerVector& inBitStringSize)
{
  build(inEvalOp, inTermOp, inBitStringSize);
}


/*!
 *  \brief Build the predefined GA steady-state evolver.
 *  \param inEvalOp GA evaluation operator.
 *  \param inTermOp Termination operator used.
 *  \param inBitStringSize Size of the GA bit strings.
 */
void GA::SteadyStateEvolver::build(Beagle::EvaluationOp::Handle inEvalOp,
                                   Beagle::TerminationOp::Handle inTermOp,
                                   const IntegerVector& inBitStringSize)
{
  ReadParametersOp::Handle       lReadParam   = new ReadParametersOp;
  IfThenElseOp::Handle           lIfRestart =
    new IfThenElseOp(std::string("milestone.restart"), new String);
  ReadMilestoneOp::Handle        lReadMS      = new ReadMilestoneOp;
  GA::InitializationOp::Handle   lInitGA      = new GA::InitializationOp(inBitStringSize);
  CalculateStatsOp::Handle       lCalcStats   = new CalculateStatsOp;
  DisplayStatsOp::Handle         lDispStats   = new DisplayStatsOp;
  WriteMilestoneOp::Handle       lWriteMS     = new WriteMilestoneOp;
  TournamentSelectionOp::Handle  lTournSelect = new TournamentSelectionOp;
  SteadyStateOp::Handle          lSteadyState = new SteadyStateOp;
  GA::CrossoverOp::Handle        lCrossover   = new GA::CrossoverOp;
  GA::MutationOp::Handle         lMutation    = new GA::MutationOp;
  RandomRingMigrationOp::Handle  lMigration   = new RandomRingMigrationOp;

  addBootStrapOp(lReadParam);
  lIfRestart->insertPositiveOp(lInitGA);
  lIfRestart->insertPositiveOp(inEvalOp);
  lIfRestart->insertPositiveOp(lCalcStats);
  lIfRestart->insertPositiveOp(lDispStats);
  lIfRestart->insertNegativeOp(lReadMS);
  addBootStrapOp(lIfRestart);
  addBootStrapOp(inTermOp);
  addBootStrapOp(lWriteMS);

  addMainLoopOp(lReadParam);
  lSteadyState->setEvaluationOp(inEvalOp);
  lSteadyState->setSelectionOp(lTournSelect);
  lSteadyState->insertCrossoverOp(lCrossover);
  lSteadyState->insertMutationOp(lMutation);
  addMainLoopOp(lSteadyState);
  addMainLoopOp(lMigration);
  addMainLoopOp(lCalcStats);
  addMainLoopOp(lDispStats);
  addMainLoopOp(inTermOp);
  addMainLoopOp(lWriteMS);
}
