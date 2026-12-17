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
 *  \file   Beagle/Core/Exception.hpp
 *  \brief  Definition of class Exception.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Exception, the base of the Open BEAGLE exceptions, and the
 *  stack-trace macros Beagle_StackTraceBeginM() and Beagle_StackTraceEndM().
 */

/*!
 *  \defgroup Except Exceptions
 *  \ingroup Core
 *  \brief The exception classes of Open BEAGLE and the stack trace they carry.
 *
 *  Open BEAGLE reports errors with C++ exceptions. Every one of its exceptions
 *  derives from Beagle::Exception, which derives from both Beagle::Object and
 *  \c std::exception, so a program can catch them all with
 *  `catch(Beagle::Exception&)`, or with `catch(std::exception&)` together with
 *  the standard library's own exceptions. The classes are:
 *  | Class | Base | Meaning | Thrown by |
 *  |---|---|---|---|
 *  | Beagle::TargetedException | Exception | Base of the exceptions that carry the source file and line where they were thrown. | (abstract) |
 *  | Beagle::AssertException | TargetedException | A debug assertion failed. | `Beagle_AssertM`, `Beagle_NonNullPointerAssertM`, `Beagle_BoundCheckAssertM`, `Beagle_UpperBoundCheckAssertM`; Debug builds only |
 *  | Beagle::BadCastException | TargetedException | A cast of an object or handle to a wrong type. | `Beagle_BadCastExceptionM`; castObjectT() and castHandleT() in Debug builds only |
 *  | Beagle::InternalException | TargetedException | A situation that should not happen inside the library, such as a method that a subclass had to define. | `Beagle_InternalExceptionM`, `Beagle_UndefinedMethodInternalExceptionM` |
 *  | Beagle::IOException | TargetedException | A file or XML content that cannot be read. | `Beagle_IOExceptionMessageM`, `Beagle_IOExceptionNodeM` |
 *  | Beagle::ObjectException | TargetedException | An object in an erroneous state. | `Beagle_ObjectExceptionM` |
 *  | Beagle::RunTimeException | TargetedException | An error detected while running, for example a missing component or file. | `Beagle_RunTimeExceptionM` |
 *  | Beagle::ValidationException | Exception | A register parameter with an invalid value. | `Beagle_ValidateParameterM`, in every build |
 *  The macros fill in the file and line. The examples' main() functions catch
 *  Beagle::Exception and call Beagle::Exception::terminate(), which prints the
 *  exception and aborts.
 *
 *  \par Stack trace
 *  An exception also records the functions it went through on its way up, as
 *  in a Java stack trace. A function takes part when its body is enclosed in
 *  the two macros:
 *  \code
 *  void myFunction()
 *  {
 *    Beagle_StackTraceBeginM();
 *    std::cout << "This is my function." << std::endl;
 *    Beagle_StackTraceEndM();
 *  }
 *  \endcode
 *  Beagle_StackTraceBeginM() opens a \c try block and Beagle_StackTraceEndM()
 *  closes it with a handler that catches a Beagle::Exception, appends the
 *  function's signature, file and line to its stack trace, and rethrows it. The
 *  first entry of the trace is therefore the innermost function, the one closest
 *  to the \c throw. Beagle::Exception::explain() prints the message and then the
 *  trace. A function with its own all-inclusive \c try block puts the macros
 *  inside that block.
 *
 *  The trace exists only in Debug builds: in other configurations
 *  `BEAGLE_NDEBUG` is defined, the two macros expand to nothing and explain()
 *  prints only the message.
 */


#ifndef Beagle_Core_Exception_hpp
#define Beagle_Core_Exception_hpp

#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"


/*!
 *  \def   Beagle_StackTraceBeginM
 *  \brief Opens the section of a function body traced in exception stack traces.
 *  \ingroup Except
 *
 *  Expands to `try {` in Debug builds and to nothing when `BEAGLE_NDEBUG` is
 *  defined. Must be paired with Beagle_StackTraceEndM() in the same function.
 */
// clang-format off: the two macros open and close a try block across a function body.
#ifndef BEAGLE_NDEBUG
#define Beagle_StackTraceBeginM() \
	try {
#else // BEAGLE_NDEBUG
#define Beagle_StackTraceBeginM()
#endif // BEAGLE_NDEBUG


/*!
 *  \def   BEAGLE_RETHROW_M
 *  \brief Rethrows the current exception; used by Beagle_StackTraceEndM().
 *  \ingroup Except
 *
 *  With GCC, the rethrow is wrapped in pragmas that silence `-Wterminate`.
 */
// Destructors (implicitly noexcept) may contain a Beagle_StackTraceBeginM/EndM pair: the
// rethrow ends in std::terminate there, as it always did. GCC warns about it
// (-Wterminate); the warning is silenced for the rethrow statement only.
#if defined(__GNUC__) && !defined(__clang__)
#define BEAGLE_RETHROW_M \
	_Pragma("GCC diagnostic push") \
	_Pragma("GCC diagnostic ignored \"-Wterminate\"") \
	throw; \
	_Pragma("GCC diagnostic pop")
#else
#define BEAGLE_RETHROW_M throw;
#endif


/*!
 *  \def   Beagle_StackTraceEndM
 *  \brief Closes the section opened by Beagle_StackTraceBeginM(), adding the
 *    function to the stack trace of a Beagle::Exception that passes through.
 *  \ingroup Except
 *
 *  In Debug builds, expands to the end of the \c try block and a handler that
 *  calls Beagle::Exception::pushStackTrace() with `__PRETTY_FUNCTION__`, the
 *  file and the line, then rethrows. Exceptions that are not Beagle exceptions
 *  pass through unchanged. Expands to nothing when `BEAGLE_NDEBUG` is defined.
 */
#ifndef BEAGLE_NDEBUG
#define Beagle_StackTraceEndM() \
	} \
	catch(Beagle::Exception& inException) { \
		inException.pushStackTrace(__PRETTY_FUNCTION__, __FILE__, __LINE__); \
		BEAGLE_RETHROW_M \
	}
#else // BEAGLE_NDEBUG
#define Beagle_StackTraceEndM()
#endif // BEAGLE_NDEBUG
// clang-format on


namespace Beagle
{

// Forward declarations
template <class T, class BaseType>
class AbstractAllocT;
template <class T, class BaseType>
class PointerT;
template <class T, class BaseType>
class ContainerT;

/*!
 *  \class Exception Beagle/Core/Exception.hpp "Beagle/Core/Exception.hpp"
 *  \brief Abstract base of all Open BEAGLE exceptions: a message and a stack trace.
 *  \ingroup Core
 *  \ingroup Except
 *
 *  Holds the message given at construction (what() and getMessage() return it,
 *  setMessage() replaces it, for example to add context while the exception
 *  goes up) and the stack trace filled by Beagle_StackTraceEndM() (see the
 *  \ref Except group). Subclasses give their name with getExceptionName(); most
 *  derive from Beagle::TargetedException, which adds the source file and line.
 *
 *  \sa Beagle::TargetedException, Beagle::ValidationException
 */
class Exception : public Object, public std::exception
{

public:

	//! Exception allocator type.
	typedef AbstractAllocT<Exception, Object::Alloc>
		Alloc;
	//! Exception handle type.
	typedef PointerT<Exception, Object::Handle>
		Handle;
	//! Exception bag type.
	typedef ContainerT<Exception, Object::Bag>
		Bag;

	explicit Exception(std::string inMessage = "");
	//! Destructor.
	virtual ~Exception() throw()
	{ }

	virtual void        explain(std::ostream& ioES = std::cerr) throw();
	void                terminate(std::ostream& ioES = std::cerr) throw();
	virtual const char* what() const throw();

	/*!
	 *  \brief  Returns the name of the exception's class, printed by terminate().
	 *  \return Class name, for example `Beagle::IOException`.
	 */
	virtual const char* getExceptionName() const throw() = 0;

	/*!
	 *  \brief  Returns the message of the exception.
	 *  \return A copy of the message.
	 */
	inline std::string getMessage() const throw()
	{
		return mMessage;
	}

	/*!
	 *  \brief  Appends an entry to the exception's stack trace.
	 *  \param inName Signature of the function traced.
	 *  \param inFilename Source file of the function.
	 *  \param inLineNumber Line of the Beagle_StackTraceEndM() in that file.
	 *
	 *  Called by Beagle_StackTraceEndM() as the exception leaves each traced
	 *  function, innermost first.
	 */
	inline void pushStackTrace(const char* inName, const char* inFilename, unsigned int inLineNumber)
	{
		mStackTrace.push_back(StackTraceItem(inName, inFilename, inLineNumber));
	}

	/*!
	 *  \brief Replaces the message of the exception.
	 *  \param inMessage New message.
	 */
	inline void setMessage(std::string inMessage)
	{
		mMessage = inMessage;
	}

protected:

	/*!
	 *  \brief One entry of the stack trace: a function, its file and a line.
	 */
	struct StackTraceItem
	{
		std::string  mName;        //!< Name of the method/function traced.
		std::string  mFilename;    //!< Source filename where stack tracing is done.
		unsigned int mLineNumber;  //!< Line number in source where stack tracing is done.

		/*!
		 *  \brief Constructs a stack trace entry.
		 *  \param inName Signature of the function traced.
		 *  \param inFilename Source file of the function.
		 *  \param inLineNumber Line in that file.
		 */
		explicit StackTraceItem(const char*  inName = "",
		                        const char*  inFilename = "",
		                        unsigned int inLineNumber = 0) :
			mName(inName),
			mFilename(inFilename),
			mLineNumber(inLineNumber)
		{ }
	};

	std::vector<StackTraceItem> mStackTrace;  //!< Stack trace, innermost function first; empty unless built in Debug.
	std::string                 mMessage;     //!< Exception message describing the abnormal situation.
};

}

#endif // Beagle_Core_Exception_hpp
