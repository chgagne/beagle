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
 *  \file   Beagle/Core/TargetedException.hpp
 *  \brief  Definition of class TargetedException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::TargetedException, the abstract base of the exceptions that
 *  record the source file and line where they were thrown.
 */

#ifndef Beagle_Core_TargetedException_hpp
#define Beagle_Core_TargetedException_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Exception.hpp"


namespace Beagle
{

// Forward declaration.
template <class T, class BaseType>
class AbstractAllocT;
template <class T, class BaseType>
class PointerT;
template <class T, class BaseType>
class ContainerT;

/*!
 *  \class TargetedException Beagle/Core/TargetedException.hpp "Beagle/Core/TargetedException.hpp"
 *  \brief Abstract exception that records the source file and line where it was thrown.
 *  \ingroup Core
 *  \ingroup Except
 *
 *  Adds a file name and a line number to Beagle::Exception. The subclasses
 *  (Beagle::AssertException, Beagle::BadCastException, Beagle::IOException,
 *  Beagle::InternalException, Beagle::ObjectException and
 *  Beagle::RunTimeException) are thrown through macros that pass `__FILE__` and
 *  `__LINE__`, such as Beagle_RunTimeExceptionM. explain() writes the location
 *  on a first line, `From file 'FILE', line LINE :` (FILE and LINE stand for the values), then the message in
 *  quotes and, in Debug builds, the stack trace (see Beagle::Exception). The
 *  file and line can be changed after construction with setFileName() and
 *  setLineNumber().
 */
class TargetedException : public Exception
{

public:

	//! TargetedException allocator type.
	typedef AbstractAllocT<TargetedException, Exception::Alloc> Alloc;
	//! TargetedException handle type.
	typedef PointerT<TargetedException, Exception::Handle> Handle;
	//! TargetedException bag type.
	typedef ContainerT<TargetedException, Exception::Bag> Bag;

	explicit TargetedException(std::string  inMessage = "",
	                           std::string  inFileName = "",
	                           unsigned int inLineNumber = 0);
	//! Destructor.
	virtual ~TargetedException() throw()
	{ }

	/*!
	 *  \brief Returns the name of the concrete exception class.
	 *  \return Class name with its namespace, such as "Beagle::RunTimeException".
	 */
	virtual const char* getExceptionName() const throw() = 0;

	virtual void explain(std::ostream& ioES = std::cerr) throw();

	/*!
	 *  \return Name of the source file where the exception was thrown, or an empty
	 *    string if none was given.
	 */
	inline const std::string& getFileName() const throw()
	{
		return mFileName;
	}

	/*!
	 *  \return Line in the source file where the exception was thrown, or 0 if none
	 *    was given.
	 */
	inline unsigned int getLineNumber() const throw()
	{
		return mLineNumber;
	}

	/*!
	 *  \brief Sets the source file reported by explain().
	 *  \param inFileName Name of the source file.
	 */
	inline void setFileName(const std::string& inFileName)
	{
		Beagle_StackTraceBeginM();
		mFileName = inFileName;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the source line reported by explain().
	 *  \param inLineNumber Line in the source file.
	 */
	inline void setLineNumber(unsigned int inLineNumber)
	{
		Beagle_StackTraceBeginM();
		mLineNumber = inLineNumber;
		Beagle_StackTraceEndM();
	}

private:

	std::string  mFileName;    //!< Source file where the exception was thrown.
	unsigned int mLineNumber;  //!< Line in the source file where the exception was thrown.
};

}


#endif // Beagle_Core_TargetedException_hpp
