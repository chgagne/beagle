/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 *  \file    GA/src/GenerationnalEvolver.cpp
 *  \brief   Source code of class GA::GenerationnalEvolver.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 25, 2002
 *
 *  $Id: GenerationnalEvolver.cpp,v 1.3 2002/03/20 21:00:08 cgagne Exp cgagne $
 */

#include <string>

#include "beagle/GA/GenerationnalEvolver.hpp"
#include "beagle/MaxGenerationTermOp.hpp"
#include "beagle/ReadParametersOp.hpp"
#include "beagle/RepriseCheckOp.hpp"
#include "beagle/GA/InitializationOp.hpp"
#include "beagle/CalculateStatsOp.hpp"
#include "beagle/DisplayStatsOp.hpp"
#include "beagle/WriteMilestoneOp.hpp"
#include "beagle/TournamentSelectionOp.hpp"
#include "beagle/GA/CrossoverOp.hpp"
#include "beagle/GA/MutationOp.hpp"
#include "beagle/RandomRingMigrationOp.hpp"
#include "beagle/GA/EvaluationOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GA generationnal evolver.
 *  \param inEvalOp GA evaluation operator.
 *  \param inBitStringSize Size of the GA bit strings.
 */
GA::GenerationnalEvolver::GenerationnalEvolver(GA::EvaluationOp::Handle inEvalOp,
                                               IntegerVector inBitStringSize)
{
  build(inEvalOp, new MaxGenerationTermOp, inBitStringSize);
}


/*!
 *  \brief Construct a GA generationnal evolver.
 *  \param inEvalOp GA evaluation operator.
 *  \param inTermOp Termination operator used.
 *  \param inBitStringSize Size of the GA bit strings.
 */
GA::GenerationnalEvolver::GenerationnalEvolver(GA::EvaluationOp::Handle inEvalOp,
                                               Beagle::TerminationCheckOp::Handle inTermOp,
                                               IntegerVector inBitStringSize)
{
  build(inEvalOp, inTermOp, inBitStringSize);
}


/*!
 *  \brief Build the predefined GA generationnal evolver.
 *  \param inEvalOp GA evaluation operator.
 *  \param inTermOp Termination operator used.
 *  \param inBitStringSize Size of the GA bit strings.
 */
void GA::GenerationnalEvolver::build(GA::EvaluationOp::Handle inEvalOp,
                                     Beagle::TerminationCheckOp::Handle inTermOp,
                                     IntegerVector inBitStringSize)
{
  ReadParametersOp::Handle       lReadParam    = new ReadParametersOp;
  RepriseCheckOp::Handle         lRepriseCheck = new RepriseCheckOp;
  GA::InitializationOp::Handle   lInitGA       = new GA::InitializationOp(inBitStringSize);
  CalculateStatsOp::Handle       lCalcStats    = new CalculateStatsOp;
  DisplayStatsOp::Handle         lDispStats    = new DisplayStatsOp;
  WriteMilestoneOp::Handle       lWriteMS      = new WriteMilestoneOp;
  TournamentSelectionOp::Handle  lTournSelect  = new TournamentSelectionOp;
  GA::CrossoverOp::Handle        lCrossover    = new GA::CrossoverOp;
  GA::MutationOp::Handle         lMutation     = new GA::MutationOp;
  RandomRingMigrationOp::Handle  lMigration    = new RandomRingMigrationOp;

  addBootStrapOp(lReadParam);
  addBootStrapOp(lRepriseCheck);
  addBootStrapOp(lInitGA);
  addBootStrapOp(inEvalOp);
  addBootStrapOp(lCalcStats);
  addBootStrapOp(lDispStats);
  addBootStrapOp(lWriteMS);
  addBootStrapOp(inTermOp);

  addMainLoopOp(lReadParam);
  addMainLoopOp(lTournSelect);
  addMainLoopOp(lCrossover);
  addMainLoopOp(lMutation);
  addMainLoopOp(inEvalOp);
  addMainLoopOp(lMigration);
  addMainLoopOp(lCalcStats);
  addMainLoopOp(lDispStats);
  addMainLoopOp(lWriteMS);
  addMainLoopOp(inTermOp);
}
