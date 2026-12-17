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
 *  \file   Beagle/Core/Allocator.hpp
 *  \brief  Definition of class Allocator.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Allocator, the base class of all allocators, and the \ref Allocs
 *  group.
 */

/*!
 *  \defgroup Allocs Allocators
 *  \ingroup Core
 *  \brief Object factories: each Open BEAGLE class has an allocator type that creates,
 *    clones and copies its objects.
 *
 *  An allocator creates objects of one type without its user knowing the type. It
 *  is the \e Factory \e Method pattern: code that holds an allocator handle of a
 *  base type gets, from allocate(), an object of whatever derived type the
 *  allocator was made for. This is how the framework builds individuals, genotypes,
 *  fitnesses, contexts and operators whose concrete type is chosen by the program
 *  or by the configuration file: the Beagle::Factory maps type names (such as
 *  `BitStr-BitString` or `Beagle::Context`) and concepts (such as `Genotype`) to
 *  allocator objects, and the code calls them.
 *
 *  \par The three methods
 *  Beagle::Allocator declares, and every allocator implements:
 *  - `Object* allocate() const`: a new object, made with the default constructor;
 *  - `Object* clone(const Object&) const`: a new object, made with the copy
 *    constructor from an existing one;
 *  - `void copy(Object& outCopy, const Object&) const`: assigns one existing object
 *    to another with the assignment operator.
 *
 *  The objects are created with \c new and are meant to be held by a smart pointer
 *  (\c Handle), which deletes them when the last handle goes away.
 *
 *  \par A parallel hierarchy
 *  Each class declares, beside its \c Handle and \c Bag types, a nested \c Alloc
 *  type, and the allocator types form a hierarchy parallel to the classes:
 *  \code
 *  class AnyClass : public SuperClass {
 *  public:
 *    typedef AllocatorT<AnyClass, SuperClass::Alloc> Alloc;   // or AbstractAllocT
 *    typedef PointerT<AnyClass, SuperClass::Handle>  Handle;
 *    typedef ContainerT<AnyClass, SuperClass::Bag>   Bag;
 *  };
 *  \endcode
 *  Beagle::AllocatorT<T, BaseType> derives from \c BaseType (the allocator of the
 *  base class) and implements the three methods for \c T. A class that cannot be
 *  instantiated uses Beagle::AbstractAllocT instead, which declares the three
 *  methods pure virtual again. For example, for a bit string genotype:
 *  \verbatim
    allocator type                                        is the Alloc of     allocate() returns
    Allocator                                             Object              a new Object
     +- AbstractAllocT<Member, Object::Alloc>             Member (abstract)   (pure virtual)
         +- AbstractAllocT<Genotype, Member::Alloc>       Genotype (abstract) (pure virtual)
             +- AllocatorT<BitString, Genotype::Alloc>    BitStr::BitString   a new BitString
    \endverbatim
 *  A `BitString::Alloc` is therefore a `Genotype::Alloc`: code that builds genotypes
 *  holds a `Genotype::Alloc::Handle` and does not know which representation it
 *  creates. Allocators are objects themselves, so each allocator type also has an
 *  \c Alloc, \c Handle and \c Bag type.
 *
 *  \par Type checks
 *  clone() and copy() take a Beagle::Object and convert it to the allocated type
 *  with Beagle::castObjectT. In a Debug build the conversion is checked and a wrong
 *  type throws Beagle::BadCastException; in other builds (BEAGLE_NDEBUG defined) it
 *  is a static_cast and is not checked.
 */


#ifndef Beagle_Core_Allocator_hpp
#define Beagle_Core_Allocator_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"


namespace Beagle
{

// Forward declarations.
template <class T, class BaseType>
class AbstractAllocT;
template <class T, class BaseType>
class PointerT;
template <class T, class BaseType>
class ContainerT;

/*!
 *  \class Allocator Beagle/Core/Allocator.hpp "Beagle/Core/Allocator.hpp"
 *  \brief Base class of all allocators; allocates plain Beagle::Object instances.
 *  \ingroup Core
 *  \ingroup Allocs
 *
 *  Allocator is the \c Alloc type of Beagle::Object and the root of the allocator
 *  hierarchy described in \ref Allocs. Its own methods create, clone and copy
 *  plain Beagle::Object instances; the allocators of other classes override them
 *  (Beagle::AllocatorT) or make them pure virtual again (Beagle::AbstractAllocT).
 *  The Beagle::Factory stores allocators as `Allocator::Handle`, and its users cast
 *  them to the allocator type they need with Beagle::castHandleT.
 */
class Allocator : public Object
{

public:

	//! Allocator allocator type.
	typedef AbstractAllocT<Allocator, Object::Alloc> Alloc;
	//! Allocator handle type.
	typedef PointerT<Allocator, Object::Handle> Handle;
	//! Allocator bag type.
	typedef ContainerT<Allocator, Object::Bag> Bag;

	//! Constructs an allocator.
	Allocator()
	{ }
	//! Destroys the allocator.
	virtual ~Allocator()
	{ }

	virtual Object* allocate() const;
	virtual Object* clone(const Object& inOriginal) const;
	virtual void    copy(Object& outCopy, const Object& inOriginal) const;
};

}

#endif // Beagle_Core_Allocator_hpp
