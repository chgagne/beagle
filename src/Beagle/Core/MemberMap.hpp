/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/MemberMap.hpp
 *  \brief  Definition of the class MemberMap.
 *  \author Christian Gagne
 *
 *  Declares Beagle::MemberMap, the map of named members held by individuals,
 *  demes and vivaria.
 */

#ifndef Beagle_Core_MemberMap_hpp
#define Beagle_Core_MemberMap_hpp

#include <string>
#include <map>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Map.hpp"
#include "Beagle/Core/Member.hpp"


namespace Beagle
{


/*!
 *  \class MemberMap Beagle/Core/MemberMap.hpp "Beagle/Core/MemberMap.hpp"
 *  \brief Map from member names to Beagle::Member handles.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  A Beagle::Map whose values are members, keyed by Beagle::Member::getName().
 *  Beagle::Individual, Beagle::Deme and Beagle::Vivarium each hold one for the
 *  members that are not part of their main content (for example the `Stats`
 *  and `HallOfFame` of a deme); they copy, read and write the members through
 *  it, as described in Beagle::Member. The only addition to Map is an
 *  operator[]() that returns a Member::Handle; the values are stored as
 *  Object::Handle, so the iterators still give Object handles, which callers cast
 *  with castHandleT<Member>().
 *
 *  \sa Beagle::Member, Beagle::Map
 */
class MemberMap : public Map
{

public:

	//! MemberMap allocator type.
	typedef AllocatorT<MemberMap, Map::Alloc> Alloc;
	//! MemberMap handle type.
	typedef PointerT<MemberMap, Map::Handle> Handle;
	//! MemberMap bag type.
	typedef ContainerT<MemberMap, Map::Bag> Bag;

	//! Constructs an empty member map.
	MemberMap()
	{ }
	//! Destructor.
	virtual ~MemberMap()
	{ }

	/*!
	 *  \brief Returns a reference to the member handle stored under a name.
	 *  \param inKey Name of the member.
	 *  \return Reference to the stored handle, which can be assigned to. If
	 *    \p inKey was not in the map, an entry with a null handle is inserted (as
	 *    with std::map::operator[]) and a reference to it is returned.
	 *  \throw Beagle::BadCastException In builds without BEAGLE_NDEBUG, if the
	 *    stored object is not a Beagle::Member.
	 *
	 *  Use find() to look up a member without inserting an entry.
	 */
	inline Member::Handle& operator[](std::string inKey)
	{
		Beagle_StackTraceBeginM();
		return castHandleT<Member>(Map::operator[](inKey));
		Beagle_StackTraceEndM();
	}
};

}

#endif // Beagle_Core_MemberMap_hpp
