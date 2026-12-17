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
 *  \file   Beagle/Core/AbstractAllocT.hpp
 *  \brief  Definition of class template AbstractAllocT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::AbstractAllocT, the allocator type of abstract classes.
 */

#ifndef Beagle_Core_AbstractAllocT_hpp
#define Beagle_Core_AbstractAllocT_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/AllocatorT.hpp"


namespace Beagle
{

/*!
 *  \class AbstractAllocT Beagle/Core/AbstractAllocT.hpp "Beagle/Core/AbstractAllocT.hpp"
 *  \brief Allocator type of an abstract class: keeps the allocator hierarchy without
 *    implementing the allocation.
 *  \tparam T Abstract class the allocator stands for.
 *  \tparam BaseType Allocator type of the base class of \p T (\c Base::Alloc).
 *  \ingroup Core
 *  \ingroup Allocs
 *
 *  An abstract class cannot use Beagle::AllocatorT as its \c Alloc type, since
 *  `new T` does not compile. AbstractAllocT derives from the base class's allocator
 *  and declares allocate(), clone() and copy() pure virtual again, so that
 *  `T::Alloc` exists, cannot be instantiated, and is the base of the allocators of
 *  the classes derived from \p T. For example Beagle::Genotype declares
 *  `typedef AbstractAllocT<Genotype, Member::Alloc> Alloc;`, and the allocator of
 *  each concrete genotype derives from `Genotype::Alloc`. See \ref Allocs.
 */
template <class T, class BaseType>
class AbstractAllocT : public BaseType
{

public:

	//! AbstractAllocT allocator type.
	typedef AbstractAllocT<AbstractAllocT<T, BaseType>, typename BaseType::Alloc> Alloc;
	//! AbstractAllocT handle type.
	typedef PointerT<AbstractAllocT<T, BaseType>, typename BaseType::Handle> Handle;
	//! AbstractAllocT bag type.
	typedef ContainerT<AbstractAllocT<T, BaseType>, typename BaseType::Bag> Bag;

	//! Constructs the allocator.
	AbstractAllocT()
	{ }
	//! Destroys the allocator.
	virtual ~AbstractAllocT()
	{ }

	/*!
	 *  \brief  Allocates a new object of a concrete class derived from \p T.
	 *  \return Pointer to the new object; the caller owns it.
	 */
	virtual Object* allocate() const = 0;

	/*!
	 *  \brief  Allocates a new object, copy-constructed from an existing one.
	 *  \param  inOriginal Object copied.
	 *  \return Pointer to the new object; the caller owns it.
	 */
	virtual Object* clone(const Object& inOriginal) const = 0;

	/*!
	 *  \brief Assigns an existing object to another of the same type.
	 *  \param outCopy Object assigned to.
	 *  \param inOriginal Object assigned from.
	 */
	virtual void copy(Object& outCopy, const Object& inOriginal) const = 0;
};

}

#endif // Beagle_Core_AbstractAllocT_hpp
