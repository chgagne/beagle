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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/GA/src/Individual.cpp
 *  \brief  Source code of class GA::Individual.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.12 $
 *  $Date: 2003/09/18 15:55:14 $
 */

#include <algorithm>

#include "beagle/GA/Individual.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/FitnessSimple.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a GA individual.
 *  \par Note:
 *    Use a default FitnessSimple allocator to allocate the fitness and a
 *    GA::BitString allocator to allocate the genotypes.
 */
GA::Individual::Individual() :
  Beagle::Individual(new FitnessSimple::Alloc, new GA::BitString::Alloc)
{ }


/*!
 *  \brief Contruct a GA individual.
 *  \param inFitnessAlloc Fitness allocator.
 *  \par Note:
 *    Use a default GA::BitString allocator to allocate the genotypes.
 */
GA::Individual::Individual(Fitness::Alloc::Handle inFitnessAlloc) :
  Beagle::Individual(inFitnessAlloc, new GA::BitString::Alloc)
{ }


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
