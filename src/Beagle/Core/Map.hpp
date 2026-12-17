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
 *  \file   Beagle/Core/Map.hpp
 *  \brief  Definition of the class Map.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Map, a string-keyed map of object handles that is itself a
 *  Beagle::Object.
 */

#ifndef Beagle_Core_Map_hpp
#define Beagle_Core_Map_hpp

#include <string>
#include <map>

#include "Beagle/Core/XML.hpp"

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/HashString.hpp"

#ifdef BEAGLE_HAVE_STDTR1_UNORDEREDMAP
#include <tr1/unordered_map>
#else
#ifdef BEAGLE_HAVE_STD_UNORDEREDMAP
#include <unordered_map>
#endif // BEAGLE_HAVE_STD_UNORDEREDMAP
#endif //BEAGLE_HAVE_STDTR1_UNORDEREDMAP

namespace Beagle
{

/*!
 *  \class Map Beagle/Core/Map.hpp "Beagle/Core/Map.hpp"
 *  \brief Map from strings to object handles, with the Beagle::Object interface.
 *  \ingroup Core
 *  \ingroup DataStruct
 *
 *  Map is both a Beagle::Object (so it can be compared, read, written and held by
 *  a handle) and a standard associative container from `std::string` keys to
 *  Beagle::Object::Handle values, whose whole interface (find(), operator[](),
 *  insert(), iteration) it inherits. It is the base of Beagle::MemberMap (the
 *  members of individuals, demes and vivaria), Beagle::ComponentMap (the
 *  components of a Beagle::System, keyed by name), Beagle::OperatorMap and
 *  Beagle::GP::PrimitiveMap.
 *
 *  The base container is chosen by configuration macros: a hash map when
 *  `BEAGLE_HAVE_STDTR1_UNORDEREDMAP` or `BEAGLE_HAVE_STD_UNORDEREDMAP` is defined,
 *  `std::map<std::string, Object::Handle>` otherwise. `Beagle/config.hpp` defines
 *  neither (it defines `BEAGLE_HAVE_UNORDERED_MAP`), so the map is always a
 *  `std::map`, iterated in increasing key order. isLess() and write() sort the
 *  entries by key themselves in the hash-map branches, so that their results do
 *  not depend on the base container.
 *
 *  \par XML
 *  A `Map` element holds one `Entry` element per key, whose content is the value
 *  as written by the value's own write():
 *  \code{.xml}
 *  <Map>
 *    <Entry key="a">...</Entry>
 *    <Entry key="b">...</Entry>
 *  </Map>
 *  \endcode
 *  read() does not create entries: it reads each `Entry` into the object already
 *  held under that key (see read()).
 *
 *  \sa Beagle::MemberMap, Beagle::IsEqualMapPairPredicate, Beagle::IsLessMapPairPredicate
 */

#if defined(BEAGLE_HAVE_STDTR1_UNORDEREDMAP)
class Map : public Object, public std::tr1::unordered_map<std::string, Object::Handle, HashString>
#elif defined(BEAGLE_HAVE_STD_UNORDEREDMAP)
class Map : public Object, public std::unordered_map<std::string, Object::Handle, HashString>
#else // No hash_map found
class Map : public Object, public std::map<std::string, Object::Handle, std::less<std::string>>
#endif
{

public:

	//! Map allocator type.
	typedef AllocatorT<Map, Object::Alloc> Alloc;
	//! Map handle type.
	typedef PointerT<Map, Object::Handle> Handle;
	//! Map bag type.
	typedef ContainerT<Map, Object::Bag> Bag;

	//! Constructs an empty map.
	Map()
	{ }
	//! Destructor.
	virtual ~Map()
	{ }

	virtual bool isEqual(const Object& inRightObj) const;
	virtual bool isLess(const Object& inRightObj) const;
	virtual void read(Beagle::XML::ConstIterator inIter);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}

#endif // Beagle_Core_Map_hpp
