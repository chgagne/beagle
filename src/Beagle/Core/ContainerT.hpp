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
 *  \file   Beagle/Core/ContainerT.hpp
 *  \brief  Definition of class template ContainerT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::ContainerT, the typed container used for the \c Bag type of
 *  every class.
 */

#ifndef Beagle_Core_ContainerT_hpp
#define Beagle_Core_ContainerT_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/RunTimeException.hpp"


namespace Beagle
{

/*!
 *  \class ContainerT Beagle/Core/ContainerT.hpp "Beagle/Core/ContainerT.hpp"
 *  \brief Container of handles to \p T: the \c Bag type of class \p T.
 *  \tparam T Class of the elements; must declare a \c Handle type.
 *  \tparam BaseType Bag type of the base class of \p T (\c Base::Bag), from which
 *    this container derives; ultimately Beagle::Container.
 *  \ingroup Core
 *  \ingroup DataStruct
 *
 *  ContainerT adds no storage to Beagle::Container: the elements are the
 *  Object::Handle of its std::vector. It adds element access that returns
 *  `T::Handle&` instead of `Object::Handle&` (operator[], at(), back()), by casting
 *  the stored handle with Beagle::castHandleT. In a Debug build the cast and the
 *  index are checked (Beagle::BadCastException, Beagle::AssertException); in other
 *  builds they are not. Elements added through the std::vector interface
 *  (push_back(), insert(), resize()) are not checked: storing a handle that does
 *  not point to a \p T is an error found only when the element is accessed in a
 *  Debug build. See \ref DataStruct.
 */
template <class T, class BaseType>
class ContainerT : public BaseType
{

public:

	//! ContainerT allocator type.
	typedef AllocatorT<ContainerT<T, BaseType>, typename BaseType::Alloc> Alloc;
	//! ContainerT handle type.
	typedef PointerT<ContainerT<T, BaseType>, typename BaseType::Handle> Handle;
	//! ContainerT bag type.
	typedef ContainerT<ContainerT<T, BaseType>, typename BaseType::Bag> Bag;

	explicit ContainerT(unsigned int inN = 0, typename T::Handle inModel = NULL);
	//! Destroys the container; the objects are released through their handles.
	virtual ~ContainerT()
	{ }

	/*!
	 *  \brief  Returns the handle at an index, as a handle to \p T.
	 *  \param  inN Index of the element, from 0.
	 *  \return Constant reference to the handle; it may be NULL.
	 *  \throw  Beagle::AssertException In a Debug build, if \p inN >= size().
	 *  \throw  Beagle::BadCastException In a Debug build, if the element is not a \p T.
	 */
	inline const typename T::Handle& operator[](unsigned int inN) const
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(BaseType::size()) - 1);
		return castHandleT<T>(std::vector<Pointer>::operator[](inN));
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the handle at an index, as a handle to \p T that may be assigned.
	 *  \param  inN Index of the element, from 0.
	 *  \return Reference to the handle; it may be NULL.
	 *  \throw  Beagle::AssertException In a Debug build, if \p inN >= size().
	 *  \throw  Beagle::BadCastException In a Debug build, if the element is not a \p T.
	 */
	inline typename T::Handle& operator[](unsigned int inN)
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(BaseType::size()) - 1);
		return castHandleT<T>(std::vector<Pointer>::operator[](inN));
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the handle at an index, as operator[] does.
	 *  \param  inN Index of the element, from 0.
	 *  \return Reference to the handle; it may be NULL.
	 *  \throw  Beagle::AssertException In a Debug build, if \p inN >= size(). Unlike
	 *    std::vector::at(), there is no check in other builds.
	 *  \throw  Beagle::BadCastException In a Debug build, if the element is not a \p T.
	 */
	inline typename T::Handle& at(unsigned int inN)
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(BaseType::size()) - 1);
		return castHandleT<T>(std::vector<Pointer>::operator[](inN));
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the handle at an index, as operator[] does.
	 *  \param  inN Index of the element, from 0.
	 *  \return Constant reference to the handle; it may be NULL.
	 *  \throw  Beagle::AssertException In a Debug build, if \p inN >= size(). Unlike
	 *    std::vector::at(), there is no check in other builds.
	 *  \throw  Beagle::BadCastException In a Debug build, if the element is not a \p T.
	 */
	inline const typename T::Handle& at(unsigned int inN) const
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(BaseType::size()) - 1);
		return castHandleT<T>(std::vector<Pointer>::operator[](inN));
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the handle of the last element, as a handle to \p T.
	 *  \return Reference to the last handle; it may be NULL.
	 *  \throw  Beagle::RunTimeException If the container is empty (in every build).
	 *  \throw  Beagle::BadCastException In a Debug build, if the element is not a \p T.
	 */
	inline typename T::Handle& back()
	{
		Beagle_StackTraceBeginM();
		if(BaseType::empty()) {
			std::ostringstream lOSS;
			lOSS << "Container named '" << BaseType::getName();
			lOSS << "' is empty; you've called the back() method but there is nothing to return.";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		return castHandleT<T>(std::vector<Pointer>::back());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the handle of the last element, as a handle to \p T.
	 *  \return Constant reference to the last handle; it may be NULL.
	 *  \throw  Beagle::RunTimeException If the container is empty (in every build).
	 *  \throw  Beagle::BadCastException In a Debug build, if the element is not a \p T.
	 */
	inline const typename T::Handle& back() const
	{
		Beagle_StackTraceBeginM();
		if(BaseType::empty()) {
			std::ostringstream lOSS;
			lOSS << "Container named '" << BaseType::getName();
			lOSS << "' is empty; you've called the back() method but there is nothing to return.";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		return castHandleT<T>(std::vector<Pointer>::back());
		Beagle_StackTraceEndM();
	}
};

}


/*!
 *  \brief Constructs a container of \p inN copies of a handle.
 *  \param inN Initial number of elements.
 *  \param inModel Handle copied into every element: all the elements point to the
 *    same object (NULL by default).
 */
template <class T, class BaseType>
Beagle::ContainerT<T, BaseType>::ContainerT(unsigned int inN, typename T::Handle inModel) :
	BaseType(inN, inModel)
{ }


#endif // Beagle_Core_ContainerT_hpp
