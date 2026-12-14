/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2007 by Christian Gagne and Marc Parizeau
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
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/Coev.hpp
 *  \brief  File to include to import all the co-evolution specific classes.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.16 $
 *  $Date: 2007/08/08 19:26:32 $
 */

/*!
 *  \defgroup COEVF Co-evolution Framework
 *  \brief Specialized framework for co-evolution.
 *
 *  Each population of a co-evolution runs in its own std::thread, with its
 *  own System, evaluation operator, vivarium and evolver, built as in the main
 *  function of a mono-population evolution. The populations evolve
 *  independently and synchronize only in the co-evolutionary evaluation
 *  operator (and, with Coev::TermBroadcastOp, at the termination check).
 *
 *  The populations of one co-evolution share a Coev::Exchange, created by the
 *  user and added to every population's System before the evolver is
 *  initialized. Its trigger is the number of evaluation sets that start an
 *  evaluation, usually the number of populations:
 *
 *  \code
 *  Coev::Exchange::Handle lExchange = new Coev::Exchange(2);
 *  // In each population's thread:
 *  System::Handle lSystem = new System;
 *  lSystem->addComponent(lExchange);
 *  // ... add the packages, the evaluation operator, build the evolver,
 *  // then lEvolver->initialize(lSystem, argc, argv) and lEvolver->evolve(lVivarium).
 *  \endcode
 *
 *  The co-evolution evaluation procedure starts by calling
 *  Coev::EvaluationOp::makeSets, which makes evaluation sets of the evolving
 *  population and adds them to the exchange with Coev::EvaluationOp::addSet.
 *  When the trigger is reached, the sets are sorted by their ID
 *  (Coev::EvaluationOp::EvalSet::mID) and Coev::EvaluationOp::evaluateSets
 *  is called. Methods makeSets and evaluateSets are problem-specific and must
 *  be defined by the user in its co-evolutionary fitness evaluation operators.
 *  Give each population a distinct set ID, so that the order of the sets, and
 *  seeded runs, do not depend on thread timing.
 *
 *  Several co-evolutions can run in one process, each with its own Exchange.
 *  A population that stops on an error can call Coev::Exchange::abort(), so
 *  that the populations waiting for it throw instead of waiting forever.
 *
 */

/*!
 *  \namespace Beagle::Coev
 *  \brief     Namespace of the co-evolution classes.
 *  \ingroup COEVF
 */

#ifndef Beagle_Coev_hpp
#define Beagle_Coev_hpp


// Beagle generic components

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/GP.hpp"

// Co-evolution classes

#include "Beagle/Coev/EvaluationOp.hpp"
#include "Beagle/Coev/Exchange.hpp"
#include "Beagle/Coev/GPEvaluationOp.hpp"
#include "Beagle/Coev/Package.hpp"
#include "Beagle/Coev/TermBroadcastOp.hpp"

#endif // Beagle_Coev_hpp

