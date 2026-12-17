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
 *  \file   Beagle/Core/Container.hpp
 *  \brief  Definition of class Container, the base of the Bag types.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Container, a vector of object handles that is itself an
 *  object, and the \ref DataStruct group.
 */

/*!
 *  \defgroup DataStruct Data Structures
 *  \ingroup Core
 *  \brief Containers of objects: Beagle::Container, its typed form Beagle::ContainerT
 *    (the \c Bag types) and the string-keyed Beagle::Map.
 *
 *  \par Containers of handles
 *  Beagle::Container is a Beagle::Object and a std::vector of Beagle::Object::Handle:
 *  \code
 *  class Container : public Object, public std::vector<Object::Handle> { ... };
 *  \endcode
 *  It holds smart pointers, not objects: its elements may be of any class derived
 *  from Beagle::Object, several elements may point to the same object, and an
 *  element may be a NULL handle. The objects must be allocated with \c new and are
 *  deleted by the handles when no handle points to them any more; they must never
 *  be deleted explicitly. Since a container is an object, it can itself be held by
 *  a handle and be an element of another container. The std::vector interface and
 *  the STL algorithms work on it directly.
 *
 *  \par Typed containers: the Bag types
 *  Every class declares, beside its \c Handle and \c Alloc types, a nested type
 *  \c Bag, a container of handles to that class:
 *  \code
 *  class MyClass : public SuperClass {
 *  public:
 *    typedef AllocatorT<MyClass, SuperClass::Alloc> Alloc;
 *    typedef PointerT<MyClass, SuperClass::Handle>  Handle;
 *    typedef ContainerT<MyClass, SuperClass::Bag>   Bag;
 *  };
 *  \endcode
 *  Beagle::ContainerT<T, BaseType> derives from the \c Bag of the base class, so
 *  the bags form a hierarchy parallel to the classes (`BitStr::BitString::Bag`
 *  derives from `Genotype::Bag`, which derives from `Member::Bag`, which derives
 *  from Container) and adds an operator[] that returns `T::Handle`. The storage is the same in every bag: the vector of
 *  Object::Handle of Beagle::Container. A ContainerT does not check, when an
 *  element is inserted through the std::vector interface, that it is a \p T; the
 *  check is made on access, in Debug builds only.
 *
 *  Several framework classes are bags: a Beagle::Individual is a bag of genotypes,
 *  a Beagle::Deme a bag of individuals, a Beagle::Vivarium a bag of demes.
 *
 *  \par Maps
 *  Beagle::Map maps strings to object handles; Beagle::ComponentMap, the base of
 *  Beagle::System, is a map of components.
 */


#ifndef Beagle_Core_Container_hpp
#define Beagle_Core_Container_hpp

#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/AssertException.hpp"


namespace Beagle
{

// Forward declarations.
template <class T, class BaseType>
class AllocatorT;
template <class T, class BaseType>
class ContainerT;
template <class T, class BaseType>
class PointerT;

/*!
 *  \class Container Beagle/Core/Container.hpp "Beagle/Core/Container.hpp"
 *  \brief A vector of object handles that is itself an object.
 *  \ingroup Core
 *  \ingroup DataStruct
 *
 *  See \ref DataStruct for the role of containers and of the \c Bag types derived
 *  from this class.
 *
 *  \par Comparison
 *  isEqual() and isLess() compare the pointed objects element by element, with
 *  their own isEqual() and isLess(), not the handles.
 *
 *  \par XML
 *  A container is written as a `Bag` element holding one element per handle, as
 *  written by the object's write(), or `<NullHandle/>` for a NULL handle:
 *  \verbatim
    <Bag>
      (what the first object writes)
      <NullHandle/>
      (what the third object writes)
    </Bag>
    \endverbatim
 *  read() does not create objects: the container must already hold as many
 *  objects as the element has children, and each one reads its own child. Classes
 *  whose elements must be allocated while reading (individuals, demes) override
 *  read() or use their own reading methods.
 */
class Container : public Object, public std::vector<Object::Handle>
{

public:

	//! Container's allocator type.
	typedef AllocatorT<Container, Object::Alloc> Alloc;
	//! Container's handle type.
	typedef PointerT<Container, Object::Handle> Handle;
	//! Container's bag type.
	typedef ContainerT<Container, Object::Bag> Bag;

	explicit Container(unsigned int inN = 0, Object::Handle inModel = NULL);
	//! Destroys the container; the objects are released through their handles.
	virtual ~Container()
	{ }

	virtual bool isEqual(const Object& inRightObj) const;
	virtual bool isLess(const Object& inRightObj) const;
	virtual void read(Beagle::XML::ConstIterator inIter);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief  Returns the handle at an index.
	 *  \param  inN Index of the element, from 0.
	 *  \return Constant reference to the handle; it may be NULL.
	 *  \throw  Beagle::AssertException In a Debug build, if \p inN >= size().
	 */
	inline const Object::Handle& operator[](unsigned int inN) const
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(size()) - 1);
		return std::vector<Pointer>::operator[](inN);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the handle at an index, which may be assigned.
	 *  \param  inN Index of the element, from 0.
	 *  \return Reference to the handle; it may be NULL.
	 *  \throw  Beagle::AssertException In a Debug build, if \p inN >= size().
	 */
	inline Object::Handle& operator[](unsigned int inN)
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(size()) - 1);
		return std::vector<Pointer>::operator[](inN);
		Beagle_StackTraceEndM();
	}
};

}

#endif // Beagle_Core_Container_hpp
