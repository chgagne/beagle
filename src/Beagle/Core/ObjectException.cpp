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
 *  \file   Beagle/Core/ObjectException.cpp
 *  \brief  Implementation of class ObjectException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI

using namespace Beagle;


/*!
 *  \brief Constructs the exception and records the state of the object in error.
 *  \param inObject     Object in error; its state is copied by setObjectState().
 *  \param inMessage    Message explaining the error.
 *  \param inFileName   Source file where the error was detected.
 *  \param inLineNumber Line in \p inFileName.
 */
ObjectException::ObjectException(const Object& inObject,
                                 std::string   inMessage,
                                 std::string   inFileName,
                                 unsigned int  inLineNumber) :
	TargetedException(inMessage, inFileName, inLineNumber)
{
	Beagle_StackTraceBeginM();
	setObjectState(inObject);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the explanation of the exception into a stream.
 *  \param ioES Stream written into.
 *
 *  Writes what Beagle::TargetedException::explain() writes (file, line,
 *  message, stack trace in Debug builds), then the object's name, RTTI name,
 *  reference count and serialization, one per line.
 */
void ObjectException::explain(std::ostream& ioES) throw()
{
	TargetedException::explain(ioES);
	ioES << "Object name: " << mObjectName << std::endl;
	ioES << "Object RTTI name: " << mObjectTypeName << std::endl;
	ioES << "Object reference counter value: " << mObjectRefCounter << std::endl;
	ioES << "Serialized Object: " << std::endl
	     << mSerializedObject << std::endl
	     << std::flush;
}


/*!
 *  \brief Returns the name of the exception class.
 *  \return "Beagle::ObjectException".
 */
const char* ObjectException::getExceptionName() const throw()
{
	return "Beagle::ObjectException";
}


/*!
 *  \brief Records the name, RTTI type name, reference count and serialization of an object.
 *  \param inObject Object in error.
 *
 *  Exceptions thrown by \c typeid or by Object::serialize() are caught; the
 *  corresponding field is then "<Failed>".
 */
void ObjectException::setObjectState(const Object& inObject)
{
	Beagle_StackTraceBeginM();
	mObjectRefCounter = inObject.getRefCounter();
	mObjectName = inObject.getName();
#ifdef BEAGLE_HAVE_RTTI
	try {
		mObjectTypeName = typeid(inObject).name();
	} catch(...) {
		mObjectTypeName = "<Failed>";
	}
#else // BEAGLE_HAVE_RTTI
	mObjectTypeName = "<RTTI disabled>";
#endif // BEAGLE_HAVE_RTTI
	try {
		mSerializedObject = inObject.serialize();
	} catch(...) {
		mSerializedObject = "<Failed>";
	}
	Beagle_StackTraceEndM();
}
