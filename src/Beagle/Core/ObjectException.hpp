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
 *  \file   Beagle/Core/ObjectException.hpp
 *  \brief  Definition of class ObjectException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::ObjectException, an exception that records the state of the
 *  object in error, and the macro Beagle_ObjectExceptionM that throws one from a
 *  member function.
 */

#ifndef Beagle_Core_ObjectException_hpp
#define Beagle_Core_ObjectException_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/TargetedException.hpp"


/*!
 *  \def   Beagle_ObjectExceptionM
 *  \brief Constructs a Beagle::ObjectException about \c *this, with the current file and line.
 *  \param MESS Exception message (a std::string or a C string).
 *  \ingroup Except
 *
 *  Usable only inside a non-static member function of a Beagle::Object subclass,
 *  since it passes \c (*this) as the object in error: <tt>throw
 *  Beagle_ObjectExceptionM("message");</tt>
 */
#define Beagle_ObjectExceptionM(MESS) \
	Beagle::ObjectException((*this), MESS, __FILE__, __LINE__)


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
 *  \class ObjectException Beagle/Core/ObjectException.hpp "Beagle/Core/ObjectException.hpp"
 *  \brief Exception about an object in an erroneous state, carrying a snapshot of that object.
 *  \ingroup Core
 *  \ingroup Except
 *
 *  When it is constructed, the exception records the object's name
 *  (Object::getName()), its RTTI type name, its reference count and its XML
 *  serialization (Object::serialize()). The snapshot is taken at once, so the
 *  object may change or be destroyed afterwards. If serialize() throws (an
 *  object whose write() is not implemented, for instance), the serialization is
 *  "<Failed>"; a failure of \c typeid gives the type name "<Failed>" too.
 *
 *  explain() prints the file and line, the message and, in Debug builds, the
 *  stack trace (Beagle::TargetedException), followed by the four recorded
 *  values. Throw it with Beagle_ObjectExceptionM.
 *
 *  \sa Beagle::TargetedException, Beagle::Object
 */
class ObjectException : public TargetedException
{

public:

	//! ObjectException allocator type.
	typedef AllocatorT<ObjectException, TargetedException::Alloc>
		Alloc;
	//! ObjectException handle type.
	typedef PointerT<ObjectException, TargetedException::Handle>
		Handle;
	//! ObjectException bag type.
	typedef ContainerT<ObjectException, TargetedException::Bag>
		Bag;

	explicit ObjectException(const Object& inObject,
	                         std::string   inMessage = "",
	                         std::string   inFileName = "",
	                         unsigned int  inLineNumber = 0);
	//! Destructor.
	virtual ~ObjectException() throw()
	{ }

	virtual void        explain(std::ostream& ioES = std::cerr) throw();
	virtual const char* getExceptionName() const throw();
	void                setObjectState(const Object& inObject);

	/*!
	 *  \brief Returns the name of the object in error, as recorded at construction.
	 *  \return Value of Object::getName() at that time.
	 */
	inline const std::string& getObjectName() const throw()
	{
		return mObjectName;
	}

	/*!
	 *  \brief Returns the reference count of the object in error, as recorded at construction.
	 *  \return Value of Object::getRefCounter() at that time.
	 */
	inline unsigned int getObjectRefCounter() const throw()
	{
		return mObjectRefCounter;
	}

	/*!
	 *  \brief Returns the RTTI type name of the object in error.
	 *  \return \c typeid(object).name() (a mangled name with GCC and Clang),
	 *    "<Failed>" if \c typeid threw, or "<RTTI disabled>" when
	 *    \c BEAGLE_HAVE_RTTI is not defined (the generated config.hpp defines it).
	 */
	inline const std::string& getObjectTypeName() const throw()
	{
		return mObjectTypeName;
	}

	/*!
	 *  \brief Returns the XML serialization of the object in error, as recorded at construction.
	 *  \return Output of Object::serialize(), or "<Failed>" if it threw.
	 */
	inline const std::string& getSerializedObject() const throw()
	{
		return mSerializedObject;
	}

protected:
	//! Constructs an empty exception, for subclasses (none in the library); the strings are empty and the count is not set.
	ObjectException()
	{ }

private:

	std::string  mObjectName;        //!< Name of the object in error.
	std::string  mObjectTypeName;    //!< RTTI type name of the object in error.
	std::string  mSerializedObject;  //!< XML serialization of the object in error.
	unsigned int mObjectRefCounter;  //!< Reference count of the object in error.
};

}

#endif // Beagle_Core_ObjectException_hpp
