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
 *  \file   beagle/GA/src/Deme.cpp
 *  \brief  Source code of class GA::Deme.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2003/03/19 21:21:47 $
 */

#include "beagle/GA/Deme.hpp"
#include "beagle/GA/Individual.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/SimpleFitness.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a deme.
 *
 *  Use a default GA::Individual alloc to allocate the population.
 */
GA::Deme::Deme() :
  Beagle::Deme(new GA::Individual::Alloc(new SimpleFitness::Alloc, new GA::BitString::Alloc))
{ }


/*!
 *  \brief Contruct a deme.
 *  \param inIndividualAlloc Handle to the allocator of individuals.
 *  \param inN Size of deme.
 */
GA::Deme::Deme(GA::Individual::Alloc::Handle inIndividualAlloc, unsigned int inN) :
  Beagle::Deme(inIndividualAlloc,inN)
{ }


/*!
 *  \brief Contruct a deme.
 *  \param inIndividualAlloc Handle to the allocator of individuals.
 *  \param inN Size of deme.
 *  \param inGenStatsAlloc Generations stats allocator.
 */
GA::Deme::Deme(GA::Individual::Alloc::Handle inIndividualAlloc, unsigned int inN,
               GenerationStats::Alloc::Handle inGenStatsAlloc) :
  Beagle::Deme(inIndividualAlloc,inN,inGenStatsAlloc)
{ }

