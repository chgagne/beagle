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
 *  \file    beagle/GA/src/Individual.cpp
 *  \brief   Source code of class GA::Individual.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.5 $
 *  $Date: 2002/06/12 21:09:14 $
 */

#include <algorithm>

#include "beagle/GA/Individual.hpp"
#include "beagle/GA/BitString.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a GA individual.
 *  \param inFitnessAlloc Fitness allocator.
 *  \param inBitStringAlloc Allocator of bit strings.
 *  \param inN Number of bit strings of the GA individual.
 */
GA::Individual::Individual(Fitness::Alloc::Handle inFitnessAlloc,
                           GA::BitString::Alloc::Handle inBitStringAlloc,
                           unsigned int inN) :
  Beagle::Individual(inFitnessAlloc,inBitStringAlloc,inN)
{ }


/*!
 *  \brief Contruct a GA individual.
 *  \param inFitnessAlloc Fitness allocator.
 *  \param inBitStringAlloc Allocator of bit strings.
 *  \param inN Number of bit strings of the GA individual.
 *  \param inModel Bit strings to use as model to the GA individual ones.
 */
GA::Individual::Individual(Fitness::Alloc::Handle inFitnessAlloc,
                           GA::BitString::Alloc::Handle inBitStringAlloc,
                           unsigned int inN,
                           const GA::BitString& inModel) :
  Beagle::Individual(inFitnessAlloc,inBitStringAlloc,inN,inModel)
{ }
