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
 *  \file    beagle/GA/src/Deme.cpp
 *  \brief   Source code of class GA::Deme.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/12 21:09:14 $
 */

#include "beagle/GA/Deme.hpp"

using namespace Beagle;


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
 *  \param inModel Model to use to construct the deme,
 */
GA::Deme::Deme(GA::Individual::Alloc::Handle inIndividualAlloc,
               unsigned int inN, const GA::Individual& inModel) :
  Beagle::Deme(inIndividualAlloc,inN,inModel)
{ }

