/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 */

/*!
 *  \file    ObjectException.cpp
 *  \brief   Implementation of class ObjectException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 26, 2001
 *
 *  $Id: ObjectException.cpp,v 1.5 2002/02/27 22:24:53 cgagne Exp cgagne $
 */

#include "beagle/ObjectException.hpp"

#if Beagle_UseRTTI == 1
#include <typeinfo>
#endif // Beagle_UseRTTI == 1

using namespace Beagle;


/*!
 *  \brief Construct the ObjectException using given values.
 *  \param inObject     Reference to the object related to the exception.
 *  \param inMessage    Message explaining the exception.
 *  \param inFileName   Name of the file where the error state had been detected.
 *  \param inLineNumber Line number in the filename.
 */
ObjectException::ObjectException(const Object& inObject,
                                 std::string  inMessage,
                                 std::string  inFileName,
                                 unsigned int inLineNumber) :
  TargetedException(inMessage,inFileName,inLineNumber)
{
  setObjectState(inObject);
}


/*!
 *  \brief Explain the exception throwed in the stream given.
 *  \param ioES Output C++ stream where the explanation about the exception is inserted.
 */
void ObjectException::explain(std::ostream& ioES) throw()
{
  TargetedException::explain(ioES);
  ioES << "Object RTTI name: " << mObjectTypeName << std::endl;
  ioES << "Object reference counter value: " << mObjectRefCounter << std::endl;
  ioES << "Serialized Object: " << std::endl << mSerializedObject << std::endl << std::flush;
}


/*!
 *  \brief  Get the name of the exception.
 *  \return Name of the exception.
 */
const char* ObjectException::getExceptionName() const throw()
{
  return "Beagle::ObjectException";
}


/*!
 *  \brief Set values of the ObjectException using given object reference.
 *  \param inObject Reference to object related to the exception.
 */
void ObjectException::setObjectState(const Object& inObject)
{
  mObjectRefCounter = inObject.getRefCounter();
#if Beagle_UseRTTI == 1
  try {
    mObjectTypeName = std::string(typeid(inObject).name());
  } catch(...) {
    mObjectTypeName = std::string("<Failed...>");
  }
#else // Beagle_UseRTTI == 1
  mObjectTypeName = std::string("<RTTI disable>");
#endif // Beagle_UseRTTI == 1
  try {
    mSerializedObject = inObject.serialize();
  } catch(...) {
    mSerializedObject = std::string("<Failed...>");
  }
}

