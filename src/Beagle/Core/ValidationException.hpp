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
 *  \file   Beagle/Core/ValidationException.hpp
 *  \brief  Definition of class ValidationException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::ValidationException, the exception for an invalid parameter
 *  value, and the macro Beagle_ValidateParameterM that checks a condition and
 *  throws one.
 */

#ifndef Beagle_Core_ValidationException_hpp
#define Beagle_Core_ValidationException_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Exception.hpp"


/*!
 *  \def   Beagle_ValidateParameterM
 *  \brief Throws a Beagle::ValidationException if a condition on a parameter is false.
 *  \param COND  Condition that a valid value satisfies.
 *  \param PARAM Name of the parameter, usually its register key (a std::string or
 *    a C string).
 *  \param MESS  Short text that says what is wrong, either the negated
 *    condition, such as `"<0"`, or a sentence.
 *  \throw Beagle::ValidationException When \p COND is false, with the message
 *    "The parameter PARAM is invalid (MESS)."
 *  \ingroup Except
 *
 *  The check is active in every build, Debug and Release (before Open BEAGLE
 *  4.0 it was compiled only without BEAGLE_NDEBUG): the conditions are
 *  configuration checks, made when an operator is initialized or applied.
 *  The macro is one statement (a `do { } while(false)` block), so it can be
 *  followed by a semicolon anywhere a statement can:
 *  \code
 *  Beagle_ValidateParameterM(mMutateProba->getWrappedValue() >= 0.0, mMutatePbName, "<0");
 *  \endcode
 */
#define Beagle_ValidateParameterM(COND, PARAM, MESS) \
	do { \
		if(!(COND)) throw Beagle::ValidationException( \
			std::string("The parameter ").append(PARAM).append(" is invalid (").append(MESS).append(").")); \
	} while(false)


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
 *  \class ValidationException Beagle/Core/ValidationException.hpp "Beagle/Core/ValidationException.hpp"
 *  \brief Exception for a parameter or configuration value that is not valid.
 *  \ingroup Core
 *  \ingroup Except
 *
 *  Thrown when a value given by the user, most often a register entry, is
 *  outside what the code accepts: a negative probability, a tournament of size 0,
 *  a migration map that does not match the number of demes, an elitism size
 *  larger than the deme. Most checks go through
 *  Beagle_ValidateParameterM; some operators build a longer message and throw the
 *  exception directly. Unlike Beagle::TargetedException, it does not record a
 *  source file and line: the message says which value is wrong.
 *
 *  \sa Beagle::Exception, Beagle::InternalException
 */
class ValidationException : public Exception
{

public:

	//! ValidationException allocator type.
	typedef AllocatorT<ValidationException, Exception::Alloc> Alloc;
	//! ValidationException handle type.
	typedef PointerT<ValidationException, Exception::Handle> Handle;
	//! ValidationException bag type.
	typedef ContainerT<ValidationException, Exception::Bag> Bag;

	explicit ValidationException(std::string inMessage = "");
	//! Destructor.
	virtual ~ValidationException() throw()
	{ }

	virtual const char* getExceptionName() const throw();
};

}

#endif // Beagle_Core_ValidationException_hpp
