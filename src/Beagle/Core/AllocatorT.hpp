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
 *  \file   Beagle/Core/AllocatorT.hpp
 *  \brief  Definition of class template AllocatorT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares and implements Beagle::AllocatorT, the allocator of a concrete class.
 */

#ifndef Beagle_Core_AllocatorT_hpp
#define Beagle_Core_AllocatorT_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/castObjectT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/InternalException.hpp"
#include "Beagle/Core/BadCastException.hpp"


namespace Beagle
{

// Forward declarations.
template <class T, class BaseType>
class AllocatorT;
template <class T, class BaseType>
class PointerT;

/*!
 *  \class AllocatorT Beagle/Core/AllocatorT.hpp "Beagle/Core/AllocatorT.hpp"
 *  \brief Allocator of a concrete class \p T: creates with the default constructor,
 *    clones with the copy constructor, copies with the assignment operator.
 *  \tparam T Class allocated; it must be default-constructible, copy-constructible
 *    and assignable.
 *  \tparam BaseType Allocator type of the base class of \p T (\c Base::Alloc); the
 *    new allocator derives from it.
 *  \ingroup Core
 *  \ingroup Allocs
 *
 *  Most classes declare `typedef AllocatorT<T, Base::Alloc> Alloc;`. Since the
 *  allocator derives from the base class's allocator, a handle to an allocator of a
 *  base class can hold it, and its methods then create \p T objects. See \ref Allocs.
 */
template <class T, class BaseType>
class AllocatorT : public BaseType
{

public:

	//! AllocatorT allocator type.
	typedef AllocatorT<AllocatorT<T, BaseType>, typename BaseType::Alloc> Alloc;
	//! AllocatorT handle type.
	typedef PointerT<AllocatorT<T, BaseType>, typename BaseType::Handle> Handle;
	//! AllocatorT bag type.
	typedef ContainerT<AllocatorT<T, BaseType>, typename BaseType::Bag> Bag;

	//! Constructs the allocator.
	AllocatorT()
	{ }
	//! Destroys the allocator.
	virtual ~AllocatorT()
	{ }

	virtual Object* allocate() const;
	virtual Object* clone(const Object& inOrigObj) const;
	virtual void    copy(Object& outCopy, const Object& inOriginal) const;
};

}


/*!
 *  \brief  Allocates a new \p T with its default constructor.
 *  \return Pointer to the new object; the caller owns it.
 */
template <class T, class BaseType>
Beagle::Object* Beagle::AllocatorT<T, BaseType>::allocate() const
{
	Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
	T* lT = new T;
	if(!lT) throw Beagle_InternalExceptionM("Out of memory!");
	return lT;
#else // BEAGLE_NDEBUG
	return new T;
#endif // BEAGLE_NDEBUG
	Beagle_StackTraceEndM();
}


/*!
 *  \brief  Allocates a new \p T, copy-constructed from an existing object.
 *  \param  inOrigObj Object copied; it must be a \p T or derive from it (only its
 *    \p T part is copied).
 *  \return Pointer to the new object; the caller owns it.
 *  \throw  Beagle::BadCastException In a Debug build, if \p inOrigObj is not a \p T.
 *    Other builds do not check the type.
 */
template <class T, class BaseType>
Beagle::Object* Beagle::AllocatorT<T, BaseType>::clone(const Beagle::Object& inOriginal) const
{
	Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
	const T& lOrigT = castObjectT<const T&>(inOriginal);
	T*       lCopy = new T(lOrigT);
	if(!lCopy) throw Beagle_InternalExceptionM("Out of memory!");
	return lCopy;
#else // BEAGLE_NDEBUG
	const T& lOrigT = castObjectT<const T&>(inOriginal);
	return new T(lOrigT);
#endif // BEAGLE_NDEBUG
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Assigns a \p T to another with the assignment operator of \p T.
 *  \param outCopy Object assigned to; must be a \p T.
 *  \param inOriginal Object assigned from; must be a \p T.
 *  \throw Beagle::BadCastException In a Debug build, if either object is not a \p T.
 *    Other builds do not check the types.
 */
template <class T, class BaseType>
void Beagle::AllocatorT<T, BaseType>::copy(Beagle::Object&       outCopy,
                                           const Beagle::Object& inOriginal) const
{
	Beagle_StackTraceBeginM();
	T&       lCopyT = castObjectT<T&>(outCopy);
	const T& lOriginalT = castObjectT<const T&>(inOriginal);
	lCopyT = lOriginalT;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_AllocatorT_hpp
