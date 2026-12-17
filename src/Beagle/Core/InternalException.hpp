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
 *  \file   Beagle/Core/InternalException.hpp
 *  \brief  Definition of the class InternalException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::InternalException, the exception for errors inside the
 *  framework, and the macros Beagle_InternalExceptionM and
 *  Beagle_UndefinedMethodInternalExceptionM that build one with the current file
 *  and line.
 */

#ifndef Beagle_Core_InternalException_hpp
#define Beagle_Core_InternalException_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/TargetedException.hpp"


/*!
 *  \def   Beagle_UndefinedMethodInternalExceptionM
 *  \brief Builds a Beagle::InternalException for a method that a subclass should have overridden.
 *  \param METHOD Name of the method, as text.
 *  \param OBJECT Name of the class that declares the method and whose default
 *    implementation throws.
 *  \param NAME   Name of the object on which the method was called (usually its
 *    getName() or getType()), so that the message names the subclass at fault.
 *  \ingroup Except
 *
 *  The message reads "Method 'METHOD' of class 'OBJECT' is called but is not
 *  properly overdefined in subclass with name 'NAME'.", and the exception records
 *  the file and line where the macro is expanded. Default implementations that
 *  must not be reached throw it, for example Beagle::Object::write() and
 *  Beagle::Member::read(). The macro builds the exception; the caller throws it:
 *  \code
 *  throw Beagle_UndefinedMethodInternalExceptionM("read", "Member", getType());
 *  \endcode
 */
#define Beagle_UndefinedMethodInternalExceptionM(METHOD, OBJECT, NAME) \
	Beagle::InternalException( \
		std::string("Method '").append(METHOD).append("' of class '").append(OBJECT).append("' is called but is not properly overdefined in subclass with name '").append(NAME).append("'."), \
		__FILE__, __LINE__)


/*!
 *  \def   Beagle_InternalExceptionM
 *  \brief Builds a Beagle::InternalException with a message and the current file and line.
 *  \param MESS Exception message (a std::string or a C string).
 *  \ingroup Except
 *
 *  The caller throws the result: `throw Beagle_InternalExceptionM("Out of memory!");`.
 */
#define Beagle_InternalExceptionM(MESS) \
	Beagle::InternalException(MESS, __FILE__, __LINE__)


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
 *  \class InternalException Beagle/Core/InternalException.hpp "Beagle/Core/InternalException.hpp"
 *  \brief Exception for an error inside the framework, not caused by the user's input.
 *  \ingroup Core
 *  \ingroup Except
 *
 *  An InternalException signals a state that correct use of the library should
 *  not reach: an allocation that returned nothing (Beagle::AllocatorT), a default
 *  method that a subclass was expected to override (Beagle::Object::write(),
 *  Beagle::Member::read()), or an inconsistent internal state, such as a GP
 *  ephemeral constant with no value. Errors in configuration files, milestones or
 *  register values are reported with other exceptions (Beagle::IOException,
 *  Beagle::ValidationException, Beagle::RunTimeException).
 *
 *  Like every Beagle::TargetedException it records the source file and line where
 *  it was built; build it with Beagle_InternalExceptionM or
 *  Beagle_UndefinedMethodInternalExceptionM so that these are filled in.
 *
 *  \sa Beagle::TargetedException, Beagle::Exception
 */
class InternalException : public TargetedException
{

public:

	//! InternalException allocator type.
	typedef AllocatorT<InternalException, TargetedException::Alloc> Alloc;
	//! InternalException handle type.
	typedef PointerT<InternalException, TargetedException::Handle> Handle;
	//! InternalException bag type.
	typedef ContainerT<InternalException, TargetedException::Bag> Bag;

	explicit InternalException(std::string  inMessage = "",
	                           std::string  inFileName = "",
	                           unsigned int inLineNumber = 0);
	//! Destructor.
	virtual ~InternalException() throw()
	{ }

	virtual const char* getExceptionName() const throw();
};

}

#endif // Beagle_Core_InternalException_hpp
