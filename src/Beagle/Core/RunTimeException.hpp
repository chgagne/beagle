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
 *  \file   Beagle/Core/RunTimeException.hpp
 *  \brief  Definition of class RunTimeException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::RunTimeException and the macro Beagle_RunTimeExceptionM that
 *  throws it with the file and line of the throw.
 */

#ifndef Beagle_Core_RunTimeException_hpp
#define Beagle_Core_RunTimeException_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Exception.hpp"
#include "Beagle/Core/TargetedException.hpp"

/*!
 *  \def   Beagle_RunTimeExceptionM
 *  \brief Constructs a Beagle::RunTimeException with a message and the current file and line.
 *  \param MESS Exception message (a `std::string` or a C string).
 *
 *  Use it as `throw Beagle_RunTimeExceptionM("...")`.
 *  \ingroup Except
 */
#define Beagle_RunTimeExceptionM(MESS) \
	Beagle::RunTimeException((MESS), __FILE__, __LINE__)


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
 *  \class RunTimeException Beagle/Core/RunTimeException.hpp "Beagle/Core/RunTimeException.hpp"
 *  \brief Exception for an error found while the program runs, in every build type.
 *  \ingroup Core
 *  \ingroup Except
 *
 *  The general-purpose exception of the framework, for a condition that the
 *  program checks in Release builds too and that no more specific exception
 *  covers: a file that cannot be opened, a component or register entry that is
 *  missing, a configuration that the code cannot run (for example
 *  `ec.rand.seed` with a wrong number of values), an evaluation that failed in
 *  another population of a Beagle::Coev::Exchange. Compare Beagle::AssertException (Debug-only checks of the code's own
 *  invariants), Beagle::ValidationException (a parameter value out of its range)
 *  and Beagle::IOException (malformed XML or values).
 *
 *  Throw it with Beagle_RunTimeExceptionM, which records the file and line; the
 *  message, file and line are written by explain() (see
 *  Beagle::TargetedException).
 */
class RunTimeException : public TargetedException
{

public:

	//! RunTimeException allocator type.
	typedef AllocatorT<RunTimeException, TargetedException::Alloc> Alloc;
	//! RunTimeException handle type.
	typedef PointerT<RunTimeException, TargetedException::Handle> Handle;
	//! RunTimeException bag type.
	typedef ContainerT<RunTimeException, TargetedException::Bag> Bag;

	explicit RunTimeException(std::string  inMessage = "",
	                          std::string  inFileName = "",
	                          unsigned int inLineNumber = 0);
	//! Destructor.
	virtual ~RunTimeException() throw()
	{ }

	virtual const char* getExceptionName() const throw();
};

}


#endif // Beagle_Core_RunTimeException_hpp
