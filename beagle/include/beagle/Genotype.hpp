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
 *  \file    Genotype.hpp
 *  \brief   Definition of the type Genotype.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    January 29, 2002
 *
 *  $Id: Genotype.hpp,v 1.2 2002/03/11 15:19:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Genotype_hpp
#define Beagle_Genotype_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Bag.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/UnifBagAlloc.hpp"
#include "beagle/UnifBagAllocT.hpp"

namespace Beagle {

// Forward declaration
class UniformBag;

/*!
 *  \brief Genotype type. In fact, a genotype is nothing more, nothing less, that an Object!
 */
typedef Object Genotype;

}

#endif // Beagle_Genotype_hpp
