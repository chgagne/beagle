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
 *  \file    beagle/GA.hpp
 *  \brief   File to include to import all the GA specific Beagle classes.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2002/06/12 16:47:43 $
 */

/*!
 *  \namespace Beagle::GA
 *  \brief     Namespace of all the classes of the Open Beagle GA framework.
 */


#ifndef Beagle_GA_hpp
#define Beagle_GA_hpp


// Beagle generic components

#include "beagle/Beagle.hpp"

// GA framework

#include "beagle/GA/BitString.hpp"
#include "beagle/GA/Individual.hpp"
#include "beagle/GA/Deme.hpp"
#include "beagle/GA/Vivarium.hpp"
#include "beagle/GA/InitializationOp.hpp"
#include "beagle/GA/CrossoverOp.hpp"
#include "beagle/GA/EvaluationOp.hpp"
#include "beagle/GA/MutationOp.hpp"
#include "beagle/GA/GenerationalEvolver.hpp"
#include "beagle/GA/SteadyStateEvolver.hpp"

#endif // Beagle_GA_hpp

