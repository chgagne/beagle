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
 *  \file   beagle/GA/src/Deme.cpp
 *  \brief  Source code of class GA::Deme.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2003/09/18 15:55:14 $
 */

#include "beagle/GA/Deme.hpp"
#include "beagle/GA/Individual.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/FitnessSimple.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a deme.
 *  \par Note:
 *    Use a default GA::Individual alloc to allocate the population.
 */
GA::Deme::Deme() :
  Beagle::Deme(new Stats::Alloc,
               new GA::Individual::Alloc(new FitnessSimple::Alloc,
                                         new GA::BitString::Alloc))
{ }


/*!
 *  \brief Contruct a deme.
 *  \param inStatsAlloc Statistics allocator.
 *  \param inIndividualAlloc Handle to the allocator of individuals.
 *  \param inN Size of deme.
 */
GA::Deme::Deme(Stats::Alloc::Handle inStatsAlloc,
               GA::Individual::Alloc::Handle inIndividualAlloc, 
               unsigned int inN) :
  Beagle::Deme(inStatsAlloc,inIndividualAlloc,inN)
{ }

