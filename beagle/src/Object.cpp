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
 *  \file    Object.cpp
 *  \brief   Source code of class Object.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 20, 2001
 *
 *  $Id: Object.cpp,v 1.4 2002/02/04 14:56:24 cgagne Exp cgagne $
 */

#include <sstream>

#include "beagle/Object.hpp"
#include "beagle/InternalException.hpp"
#include "beagle/PipedOutputStream.hpp"
#include "beagle/PipedInputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Default constructor of an Object.
 */
Object::Object() :
  mRefCounter(0)
{ }


/*!
 *  \brief Copy constructor of an Object.
 *  \param inOriginal Object to use to construct the new Object.
 */
Object::Object(const Object& inOriginal) :
  mRefCounter(0)
{ }


/*!
 *  \brief Destructor of an Object.
 *  \throw Beagle::ObjectException If the reference counter is not equal to zero.
 */
Object::~Object()
{
#if Beagle_NoDebug == 0
  if(mRefCounter != 0) throw
    Beagle_InternalExceptionM(
      std::string("Reference counter of actual object is non-zero (value: ") +
      int2str(mRefCounter) + std::string(")")
    );
#endif  // Beagle_NoDebug
}


/*!
 *  \brief Copy operator of Object.
 *  \param inOriginal Original object to copy.
 *  \return Actual object.
 */
Object& Object::operator=(const Object& inOriginal)
{
  return *this;
}


/*!
 *  \brief  Test if an object is equal to another.
 *  \param  inRightObj Object to be compare to.
 *  \return True if actual object is equal to right object, false if not.
 *  \throw  Beagle::ObjectException If the method is not overdefined is a subclass.
 */
bool Object::isEqual(const Object& inRightObj) const
{
  throw Beagle_UndefinedMethodInternalExceptionM("isEqual","Object");
  return false;
}


/*!
 *  \brief  Test if an object is less than another.
 *  \param  inRightObj Object to be compare to.
 *  \return True if actual object is less than right object, false if not.
 *  \throw  Beagle::ObjectException If the method is not overdefined is a subclass.
 */
bool Object::isLess(const Object& inRightObj) const
{
  throw Beagle_UndefinedMethodInternalExceptionM("isLess","Object");
  return false;
}


/*!
 *  \brief Extract an Object from a Beagle input stream.
 *  \param ioIS Input stream to read the object from.
 */
void Object::read(InputStream& ioIS) { }


/*!
 *  \brief Transform an Object into a linear string (using write method).
 *  \return String representing the Object.
 */
std::string Object::serialize() const
{
  std::ostringstream lStringOS;
  PipedOutputStream lPipedOS(lStringOS);
  write(lPipedOS);
  lPipedOS.close();
  return lStringOS.str();
}


/*!
 *  \brief Insert an Object into a Beagle output stream.
 *  \param ioOS Output stream to write the object into.
 */
void Object::write(OutputStream& ioOS) const { }


/*!
 *  \brief  Extract an Object from a standard C++ input stream.
 *  \param  ioIS      Standard C++ input stream to read the Object from.
 *  \param  outObject Object read from the stream.
 *  \return Reference to the C++ input stream.
 *  \throw  Beagle::IOException If the format is invalid.
 */
std::istream& operator>>(std::istream& ioIS, Beagle::Object& outObject)
{
  PipedInputStream lPipedIS(ioIS);
  outObject.read(lPipedIS);
  lPipedIS.close();
  return ioIS;
}


/*!
 *  \brief  Insert an Object into a standard C++ output stream.
 *  \param  ioOS      Standard C++ output stream to write the Object into.
 *  \param  inObject  Object written into the stream.
 *  \return Reference to the C++ output stream.
 */
std::ostream& operator<<(std::ostream& ioOS, const Beagle::Object& inObject)
{
  PipedOutputStream lPipedOS(ioOS);
  inObject.write(lPipedOS);
  lPipedOS.close();
  return ioOS;
}

