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
 *  \file    GA/src/Individual.cpp
 *  \brief   Source code of class GA::Individual.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 25, 2002
 *
 *  $Id: Individual.cpp,v 1.3 2002/03/20 21:00:08 cgagne Exp cgagne $
 */

#include <algorithm>

#include "beagle/GA/Individual.hpp"
#include "beagle/GA/BitString.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a GA individual.
 *  \param inFitnessAlloc Fitness allocator.
 *  \param inN Number of bit strings of the GA individual.
 *  \param inModel Bit strings to use as model to the GA individual ones.
 */
GA::Individual::Individual(Fitness::Alloc::Handle inFitnessAlloc,
                           unsigned int inN,
                           const GA::BitString& inModel) :
  Beagle::Individual(new GA::BitString::Alloc,inFitnessAlloc,inN,inModel)
{ }


/*!
 *  \brief Contruct a GA individual.
 *  \param inBitStringAlloc Allocator of bit strings.
 *  \param inFitnessAlloc Fitness allocator.
 *  \param inN Number of bit strings of the GA individual.
 *  \param inModel Bit strings to use as model to the GA individual ones.
 */
GA::Individual::Individual(GA::BitString::Alloc::Handle inBitStringAlloc,
                           Fitness::Alloc::Handle inFitnessAlloc,
                           unsigned int inN,
                           const GA::BitString& inModel) :
  Beagle::Individual(inBitStringAlloc,inFitnessAlloc,inN,inModel)
{ }
