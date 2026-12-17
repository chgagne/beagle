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
 *  \file   Beagle/Core/NamedObject.hpp
 *  \brief  Definition of the class NamedObject.
 *  \author Matthew Walker
 *  \author Christian Gagne
 *
 *  Declares Beagle::NamedObject, an object that stores a name that can be changed.
 */


#ifndef Beagle_Core_NamedObject_hpp
#define Beagle_Core_NamedObject_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"


namespace Beagle
{

/*!
 *  \class NamedObject Beagle/Core/NamedObject.hpp "Beagle/Core/NamedObject.hpp"
 *  \brief An object that stores its name, set at construction and changeable with setName().
 *  \ingroup Core
 *  \author Matthew Walker
 *  \author Christian Gagne
 *
 *  Beagle::Object::getName() returns a fixed text ("Non-named Object");
 *  NamedObject overrides it to return a name held by each instance. It is the
 *  base of Beagle::Component (the name is the component's key in its
 *  Beagle::System, such as `Register` or `Logger`), Beagle::Operator (the name is
 *  the operator's XML tag and factory name, such as `SelectTournamentOp`),
 *  Beagle::GP::Primitive (the name is the primitive's symbol), Beagle::Algorithm
 *  and Beagle::PackageAbstract. The algorithms call setName()
 *  to give the operators they build the names under which the configuration
 *  refers to them (for example Beagle::EMO::AlgoNSGA2).
 */
class NamedObject : public Object
{

public:

	//! NamedObject allocator type.
	typedef AllocatorT<NamedObject, Object::Alloc>
		Alloc;
	//! NamedObject handle type.
	typedef PointerT<NamedObject, Object::Handle>
		Handle;
	//! NamedObject bag type.
	typedef ContainerT<NamedObject, Object::Bag>
		Bag;

	explicit NamedObject(const std::string& inName = "Unnamed Object");
	//! Destructor.
	virtual ~NamedObject()
	{ }

	virtual const std::string& getName() const;
	virtual void               setName(const std::string& inName);

private:

	std::string mName;  //!< Name returned by getName().
};

}

#endif // Beagle_Core_NamedObject_hpp
