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
 *  \file   beagle/GA/src/Vivarium.cpp
 *  \brief  Source code of class GA::Vivarium.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2003/09/18 15:55:14 $
 */

#include "beagle/GA/Vivarium.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/GA/Individual.hpp"
#include "beagle/GA/Deme.hpp"
#include "beagle/FitnessSimple.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a vivarium instanciated for standard GA.
 */
GA::Vivarium::Vivarium() :
  Beagle::Vivarium(new Stats::Alloc,
                   new GA::Deme::Alloc(new Stats::Alloc,
                                       new GA::Individual::Alloc(new FitnessSimple::Alloc,
                                                                 new GA::BitString::Alloc)), 0)
{ }


/*!
 *  \brief Contruct a vivarium.
 *  \param inStatsAlloc Statistics allocator.
 *  \param inDemeAlloc Allocator of demes.
 *  \param inN Number of demes of the vivarium.
 */
GA::Vivarium::Vivarium(Stats::Alloc::Handle inStatsAlloc,
                       GA::Deme::Alloc::Handle inDemeAlloc,
                       unsigned int inN) :
  Beagle::Vivarium(inStatsAlloc,inDemeAlloc,inN)
{ }


