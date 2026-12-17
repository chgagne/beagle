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
 *  \file   Beagle/Core/AssertException.hpp
 *  \brief  Definition of class AssertException and of the assertion macros.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::AssertException and the macros Beagle_AssertM,
 *  Beagle_NonNullPointerAssertM, Beagle_BoundCheckAssertM and
 *  Beagle_UpperBoundCheckAssertM, which check a condition in Debug builds only.
 */

#ifndef Beagle_Core_AssertException_hpp
#define Beagle_Core_AssertException_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/TargetedException.hpp"


/*!
 *  \def   Beagle_AssertM
 *  \brief Throws a Beagle::AssertException if a condition is false (Debug builds only).
 *  \param COND Condition checked.
 *  \throw Beagle::AssertException If \p COND is false; the message is "Assertion
 *    failed." with the file and line of the macro.
 *  \ingroup Except
 *
 *  When BEAGLE_NDEBUG is defined (every build type but Debug), the macro expands to
 *  nothing and \p COND is not evaluated: it must have no side effect. The macro
 *  expands to an \c if statement without braces: used as the body of an \c if
 *  that has an \c else, it must be put in braces, or the \c else binds to the
 *  macro's \c if.
 */
#ifndef BEAGLE_NDEBUG
#define Beagle_AssertM(COND) \
	if(!(COND)) throw Beagle::AssertException("Assertion failed.", __FILE__, __LINE__)
#else // BEAGLE_NDEBUG
#define Beagle_AssertM(COND)
#endif // BEAGLE_NDEBUG


/*!
 *  \def   Beagle_NonNullPointerAssertM
 *  \brief Throws a Beagle::AssertException if a pointer or handle is null (Debug builds only).
 *  \param PTR Pointer or handle checked.
 *  \throw Beagle::AssertException If \p PTR is null ("Pointer asserted is NULL.").
 *  \ingroup Except
 *
 *  Expands to nothing when BEAGLE_NDEBUG is defined, as Beagle_AssertM.
 */
#ifndef BEAGLE_NDEBUG
#define Beagle_NonNullPointerAssertM(PTR) \
	if(!(PTR)) throw Beagle::AssertException("Pointer asserted is NULL.", __FILE__, __LINE__)
#else  // BEAGLE_NDEBUG
#define Beagle_NonNullPointerAssertM(PTR)
#endif // BEAGLE_NDEBUG


/*!
 *  \def   Beagle_BoundCheckAssertM
 *  \brief Throws a Beagle::AssertException if a value is outside a closed interval
 *    (Debug builds only).
 *  \param INDEX Value checked; evaluated more than once.
 *  \param LOWBOUND Smallest accepted value (inclusive).
 *  \param UPBOUND Largest accepted value (inclusive).
 *  \throw Beagle::AssertException If \p INDEX < \p LOWBOUND or \p INDEX > \p UPBOUND;
 *    the message gives the value and the bound.
 *  \ingroup Except
 *
 *  Expands to nothing when BEAGLE_NDEBUG is defined. The comparisons use the
 *  arguments' own types: with an unsigned index, an upper bound computed as
 *  `size() - 1` wraps around for an empty container, so callers cast to a signed
 *  type (as Beagle::Container::operator[] does with Beagle_UpperBoundCheckAssertM).
 *  The macro expands to two \c if statements: used as the body of an \c if or a
 *  loop, it must be put in braces, or only the lower-bound check is guarded.
 */
#ifndef BEAGLE_NDEBUG
#define Beagle_BoundCheckAssertM(INDEX, LOWBOUND, UPBOUND) \
	if((INDEX) < (LOWBOUND)) { \
		std::ostringstream lOSS; \
		lOSS << "Out of bound assertion: Index (" << INDEX << ") is less than the lower bound accepted (" << LOWBOUND << ")."; \
		throw Beagle::AssertException( \
			lOSS.str(), \
			__FILE__, __LINE__); \
	} \
	if((INDEX) > (UPBOUND)) { \
		std::ostringstream lOSS; \
		lOSS << "Out of bound assertion: Index (" << INDEX << ") is more than the upper bound accepted (" << UPBOUND << ")."; \
		throw Beagle::AssertException( \
			lOSS.str(), \
			__FILE__, __LINE__); \
	}
#else  // BEAGLE_NDEBUG
#define Beagle_BoundCheckAssertM(INDEX, LOWBOUND, UPBOUND)
#endif // BEAGLE_NDEBUG


/*!
 *  \def   Beagle_UpperBoundCheckAssertM
 *  \brief Throws a Beagle::AssertException if a value is above a bound (Debug builds only).
 *  \param INDEX Value checked.
 *  \param UPBOUND Largest accepted value (inclusive).
 *  \throw Beagle::AssertException If \p INDEX > \p UPBOUND.
 *  \ingroup Except
 *
 *  Expands to nothing when BEAGLE_NDEBUG is defined. See Beagle_BoundCheckAssertM
 *  for the signed comparison of indices.
 */
#ifndef BEAGLE_NDEBUG
#define Beagle_UpperBoundCheckAssertM(INDEX, UPBOUND) \
	if((INDEX) > (UPBOUND)) { \
		std::ostringstream lOSS; \
		lOSS << "Out of bound assertion: Index (" << INDEX << ") is more than the upper bound accepted (" << UPBOUND << ")."; \
		throw Beagle::AssertException( \
			lOSS.str(), \
			__FILE__, __LINE__); \
	}
#else  // BEAGLE_NDEBUG
#define Beagle_UpperBoundCheckAssertM(INDEX, UPBOUND)
#endif // BEAGLE_NDEBUG


namespace Beagle
{

// Forward declarations.
template <class T, class BaseType>
class AllocatorT;
template <class T, class BaseType>
class PointerT;
template <class T, class BaseType>
class ContainerT;

/*!
 *  \class AssertException Beagle/Core/AssertException.hpp "Beagle/Core/AssertException.hpp"
 *  \brief Exception thrown by the assertion macros when a checked condition is false.
 *  \ingroup Core
 *  \ingroup Except
 *
 *  An AssertException reports a programming error detected by Beagle_AssertM,
 *  Beagle_NonNullPointerAssertM, Beagle_BoundCheckAssertM or
 *  Beagle_UpperBoundCheckAssertM: a null handle dereferenced, an index out of
 *  range, a broken invariant. Those checks exist only in Debug builds, where many
 *  crashes of a Release build become an AssertException with the file and line of
 *  the check and, through Beagle::Exception, the stack of Open BEAGLE calls. As a
 *  Beagle::TargetedException, it carries the file name and line number.
 */
class AssertException : public TargetedException
{

public:

	//! AssertException allocator type.
	typedef AllocatorT<AssertException, TargetedException::Alloc>
		Alloc;
	//! AssertException handle type.
	typedef PointerT<AssertException, TargetedException::Handle>
		Handle;
	//! AssertException bag type.
	typedef ContainerT<AssertException, TargetedException::Bag>
		Bag;

	explicit AssertException(std::string  inMessage = "",
	                         std::string  inFileName = "",
	                         unsigned int inLineNumber = 0);
	//! Destroys the exception.
	virtual ~AssertException() throw()
	{ }

	virtual const char* getExceptionName() const throw();
};

}

#endif // Beagle_Core_AssertException_hpp
