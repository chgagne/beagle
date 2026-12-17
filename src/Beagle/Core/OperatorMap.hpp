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
 *  \file   Beagle/Core/OperatorMap.hpp
 *  \brief  Definition of class OperatorMap.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::OperatorMap, a map from names to operator handles.
 */

#ifndef Beagle_Core_OperatorMap_hpp
#define Beagle_Core_OperatorMap_hpp

#include <string>
#include <map>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Map.hpp"
#include "Beagle/Core/Operator.hpp"


namespace Beagle
{


/*!
 *  \class OperatorMap Beagle/Core/OperatorMap.hpp "Beagle/Core/OperatorMap.hpp"
 *  \brief Map from a name to an operator handle.
 *  \ingroup Core
 *  \ingroup Op
 *
 *  A Beagle::Map whose values are operators: operator[] returns the value as an
 *  Operator::Handle. No class of the library uses it; it is kept for user
 *  code. The values are not checked when inserted through the Map interface;
 *  operator[] checks the type in Debug builds only (see Beagle::castHandleT).
 */
class OperatorMap : public Map
{

public:

	//! OperatorMap allocator type.
	typedef AllocatorT<OperatorMap, Map::Alloc> Alloc;
	//! OperatorMap handle type.
	typedef PointerT<OperatorMap, Map::Handle> Handle;
	//! OperatorMap bag type.
	typedef ContainerT<OperatorMap, Map::Bag> Bag;

	//! Default constructor.
	OperatorMap()
	{ }
	//! Destructor.
	virtual ~OperatorMap()
	{ }

	/*!
	 *  \brief Returns the operator handle stored under a key, inserting a NULL handle if the key is absent.
	 *  \param inKey Key of the operator.
	 *  \return Reference to the handle in the map; assigning to it stores an operator
	 *    under \p inKey.
	 *  \throw Beagle::BadCastException In Debug builds, if the value is not an operator.
	 */
	inline Operator::Handle& operator[](std::string inKey)
	{
		Beagle_StackTraceBeginM();
		return castHandleT<Operator>(Map::operator[](inKey));
		Beagle_StackTraceEndM();
	}
};

}

#endif // Beagle_Core_OperatorMap_hpp
