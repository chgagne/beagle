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
 *  \file   beagle/GP/src/Deme.cpp
 *  \brief  Source code of class GP::Deme.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.19 $
 *  $Date: 2003/09/18 15:55:17 $
 */

#include "beagle/GP/Deme.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/Individual.hpp"
#include "beagle/GP/Tree.hpp"
#include "beagle/GP/FitnessKoza.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a deme.
 *  \par Note:
 *    Use a default GP::Individual allocator to initialize the population.
 */
GP::Deme::Deme() :
  Beagle::Deme(new Stats::Alloc,
               new GP::Individual::Alloc(new GP::FitnessKoza::Alloc,
                                         new GP::Tree::Alloc))
{ }


/*!
 *  \brief Contruct a deme.
 *  \param inStatsAlloc Statistics allocator.
 *  \param inIndividualAlloc Handle to the allocator of individuals.
 *  \param inN Size of deme.
 */
GP::Deme::Deme(Stats::Alloc::Handle inStatsAlloc,
               GP::Individual::Alloc::Handle inIndividualAlloc,
               unsigned int inN) :
  Beagle::Deme(inStatsAlloc,inIndividualAlloc,inN)
{ }



