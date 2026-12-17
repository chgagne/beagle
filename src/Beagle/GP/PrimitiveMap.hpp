/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/GP/PrimitiveMap.hpp
 *  \brief  Definition of class GP::PrimitiveMap.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::PrimitiveMap, a map of primitives by name.
 */

#ifndef Beagle_GP_PrimitiveMap_hpp
#define Beagle_GP_PrimitiveMap_hpp

#include <string>
#include <map>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Map.hpp"
#include "Beagle/GP/Primitive.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class PrimitiveMap Beagle/GP/PrimitiveMap.hpp "Beagle/GP/PrimitiveMap.hpp"
 *  \brief Map from primitive names to primitive handles.
 *  \ingroup GPF
 *  \ingroup Primit
 *
 *  A Beagle::Map (a `std::map` from string to Beagle::Object handle) whose values are
 *  primitives. Its operator[] returns the value as a primitive handle; the other
 *  members are those of Beagle::Map and return Object handles, which callers cast
 *  with castHandleT. Beagle::GP::PrimitiveSet uses one to find its primitives by
 *  name, and Beagle::GP::PrimitiveSuperSet one for all the primitives known by name
 *  to the System.
 */
class PrimitiveMap : public Map
{

public:

	//! PrimitiveMap allocator type.
	typedef AllocatorT<GP::PrimitiveMap, Map::Alloc>
		Alloc;
	//! PrimitiveMap handle type.
	typedef PointerT<GP::PrimitiveMap, Map::Handle>
		Handle;
	//! PrimitiveMap bag type.
	typedef ContainerT<GP::PrimitiveMap, Map::Bag>
		Bag;

	//! Default constructor.
	PrimitiveMap()
	{ }
	//! Destructor.
	virtual ~PrimitiveMap()
	{ }

	/*!
	 *  \brief Returns the entry of a name, as a primitive handle.
	 *  \param inKey Name of the primitive.
	 *  \return Reference to the handle stored under \p inKey. As with `std::map`, a
	 *    missing key is inserted with a NULL handle, which can then be assigned.
	 */
	inline GP::Primitive::Handle& operator[](std::string inKey)
	{
		Beagle_StackTraceBeginM();
		return castHandleT<GP::Primitive>(Map::operator[](inKey));
		Beagle_StackTraceEndM();
	}
};

}
}

#endif // Beagle_GP_PrimitiveMap_hpp
