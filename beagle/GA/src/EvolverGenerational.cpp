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
 *  \file   beagle/GA/src/EvolverGenerational.cpp
 *  \brief  Source code of class GA::EvolverGenerational.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.14 $
 *  $Date: 2003/04/02 17:18:39 $
 */

#include <string>

#include "beagle/GA/EvolverGenerational.hpp"
#include "beagle/TermMaxGenOp.hpp"
#include "beagle/RegisterReadOp.hpp"
#include "beagle/IfThenElseOp.hpp"
#include "beagle/MilestoneReadOp.hpp"
#include "beagle/GA/InitializationOp.hpp"
#include "beagle/StatsCalculateOp.hpp"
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
GA::EvolverGenerational::EvolverGenerational(Beagle::EvaluationOp::Handle inEvalOp,
                                             const IntegerVector& inBitStringSize)
{
  build(inEvalOp, new TermMaxGenOp, inBitStringSize);
}


/*!
 *  \brief Construct a GA Generational evolver.
 *  \param inEvalOp GA evaluation operator.
 *  \param inTermOp Termination operator used.
 *  \param inBitStringSize Size of the GA bit strings.
 */
GA::EvolverGenerational::EvolverGenerational(Beagle::EvaluationOp::Handle inEvalOp,
                                             Beagle::TerminationOp::Handle inTermOp,
                                             const IntegerVector& inBitStringSize)
{
  build(inEvalOp, inTermOp, inBitStringSize);
}


/*!
 *  \brief Build the predefined GA Generational evolver.
 *  \param inEvalOp GA evaluation operator.
 *  \param inTermOp Termination operator used.
 *  \param inBitStringSize Size of the GA bit strings.
 */
void GA::EvolverGenerational::build(Beagle::EvaluationOp::Handle inEvalOp,
                                    Beagle::TerminationOp::Handle inTermOp,
                                    const IntegerVector& inBitStringSize)
{
  RegisterReadOp::Handle         lReadParam   = new RegisterReadOp;
  IfThenElseOp::Handle           lIfRestart   =
    new IfThenElseOp("ms.restart.filename", new String);
  MilestoneReadOp::Handle        lReadMS      = new MilestoneReadOp;
  GA::InitializationOp::Handle   lInitGA      = new GA::InitializationOp(inBitStringSize);
  StatsCalculateOp::Handle       lCalcStats   = new StatsCalculateOp;
  MilestoneWriteOp::Handle       lWriteMS     = new MilestoneWriteOp;
  SelectTournamentOp::Handle     lTournSelect = new SelectTournamentOp;
  GA::CrossoverOp::Handle        lCrossover   = new GA::CrossoverOp;
  GA::MutationOp::Handle         lMutation    = new GA::MutationOp;
  MigrationRandomRingOp::Handle  lMigration   = new MigrationRandomRingOp;

  addBootStrapOp(lReadParam);
  lIfRestart->insertPositiveOp(lInitGA);
  lIfRestart->insertPositiveOp(inEvalOp);
  lIfRestart->insertPositiveOp(lCalcStats);
  lIfRestart->insertNegativeOp(lReadMS);
  addBootStrapOp(lIfRestart);
  addBootStrapOp(inTermOp);
  addBootStrapOp(lWriteMS);

  addMainLoopOp(lReadParam);
  addMainLoopOp(lTournSelect);
  addMainLoopOp(lCrossover);
  addMainLoopOp(lMutation);
  addMainLoopOp(inEvalOp);
  addMainLoopOp(lMigration);
  addMainLoopOp(lCalcStats);
  addMainLoopOp(inTermOp);
  addMainLoopOp(lWriteMS);
}
