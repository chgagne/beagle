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
 *  \file    beagle/GA/src/Vivarium.cpp
 *  \brief   Source code of class GA::Vivarium.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.6 $
 *  $Date: 2002/06/12 21:09:15 $
 */

#include "beagle/GA/Vivarium.hpp"
#include "beagle/GA/BitString.hpp"
#include "beagle/GA/Individual.hpp"
#include "beagle/GA/Deme.hpp"
#include "beagle/SimpleFitness.hpp"

using namespace Beagle;


/*!
 *  \brief Contruct a vivarium instanciated for standard GA.
 */
GA::Vivarium::Vivarium() :
  Beagle::Vivarium(new GA::Deme::Alloc(new GA::Individual::Alloc(new SimpleFitness::Alloc,
                                                                 new GA::BitString::Alloc)), 0)
{ }


/*!
 *  \brief Contruct a vivarium.
 *  \param inDemeAlloc Allocator of demes.
 *  \param inN Number of demes of the vivarium.
 */
GA::Vivarium::Vivarium(GA::Deme::Alloc::Handle inDemeAlloc, unsigned int inN) :
  Beagle::Vivarium(inDemeAlloc, inN)
{ }


/*!
 *  \brief Contruct a vivarium.
 *  \param inDemeAlloc Allocator of demes.
 *  \param inN Number of demes of the vivarium.
 *  \param inModel Model to use to instanciate the demes.
 */
GA::Vivarium::Vivarium(GA::Deme::Alloc::Handle inDemeAlloc, unsigned int inN,
                       const GA::Deme& inModel) :
  Beagle::Vivarium(inDemeAlloc, inN, inModel)
{ }

