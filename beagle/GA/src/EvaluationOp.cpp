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
 *  \file    GA/src/EvaluationOp.cpp
 *  \brief   Source code of class GA::EvaluationOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 20, 2002
 *
 *  $Id: EvaluationOp.cpp,v 1.3 2002/03/20 21:00:08 cgagne Exp cgagne $
 */

#include <string>

#include "beagle/GA/EvaluationOp.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a evaluation operator.
 *  \param inName Name of the operator.
 */
GA::EvaluationOp::EvaluationOp(std::string inName) :
  Beagle::EvaluationOp(inName)
{ }


/*!
 *  \brief Evaluate a GA individual. Coded as a call to evaluateGA.
 *  \param inIndividual Reference to the individual to evaluate.
 *  \param ioContext Context of the evaluation.
 *  \return Handle to the fitness of the evaluated individual.
 */
Fitness::Handle GA::EvaluationOp::evaluate(Beagle::Individual& inIndividual,
                                         Context& ioContext)
{
  return evaluateGA(object_cast<Beagle::GA::Individual&>(inIndividual), ioContext);
}
