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
 *  \file   Beagle/Core/ComponentMap.hpp
 *  \brief  Definition of class ComponentMap.
 *  \author Christian Gagne
 *
 *  Declares Beagle::ComponentMap, the map from names to components that
 *  Beagle::System derives from.
 */

#ifndef Beagle_Core_ComponentMap_hpp
#define Beagle_Core_ComponentMap_hpp

#include <string>
#include <map>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Map.hpp"
#include "Beagle/Core/Component.hpp"


namespace Beagle
{


/*!
 *  \class ComponentMap Beagle/Core/ComponentMap.hpp "Beagle/Core/ComponentMap.hpp"
 *  \brief Map from names to component handles; the base class of Beagle::System.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  A Beagle::Map (string keys, Object::Handle values) whose operator[] returns a
 *  Component::Handle. The keys are the components' names. Beagle::System adds the
 *  methods that check the names (System::addComponent(),
 *  System::getComponent(), System::haveComponent()); use them rather than
 *  operator[], which creates an entry for an unknown name.
 */
class ComponentMap : public Map
{

public:

	//! ComponentMap allocator type.
	typedef AllocatorT<ComponentMap, Map::Alloc>
		Alloc;
	//! ComponentMap handle type.
	typedef PointerT<ComponentMap, Map::Handle>
		Handle;
	//! ComponentMap bag type.
	typedef ContainerT<ComponentMap, Map::Bag>
		Bag;

	//! Constructs an empty map.
	ComponentMap()
	{ }
	//! Destroys the map; the components are released through their handles.
	virtual ~ComponentMap()
	{ }

	/*!
	 *  \brief Returns the entry of a name, creating it if absent.
	 *  \param inKey Name of the component.
	 *  \return Reference to the handle stored under \p inKey. If the name was not in
	 *    the map, an entry holding a NULL handle is inserted and returned, as with
	 *    std::map::operator[].
	 */
	inline Component::Handle& operator[](std::string inKey)
	{
		Beagle_StackTraceBeginM();
		return castHandleT<Component>(Map::operator[](inKey));
		Beagle_StackTraceEndM();
	}
};

}

#endif // Beagle_Core_ComponentMap_hpp
