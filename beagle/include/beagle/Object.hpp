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
 *  \file    Object.hpp
 *  \brief   Definition of class Object and related functions/operators.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 20, 2001
 *
 *  $Id: Object.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Object_hpp
#define Beagle_Object_hpp

#include <iostream>
#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"


namespace Beagle {

// Forward declarations.
class Allocator;
class Pointer;
class Bag;
class UniformBag;
class InputStream;
class OutputStream;


/*!
 *  \brief Basic class defining common Beagle's object interface.
 */
class Object {

public:

  typedef Allocator  Alloc;    //!< Object allocator type.
  typedef Pointer    Handle;   //!< Object handle type.
  typedef Bag        MixedBag; //!< Object mixed bag type.
  typedef UniformBag UnifBag;  //!< Object uniform bag type.

           Object();
           Object(const Object& inOriginal);
  virtual ~Object();

  Object& operator=(const Object& inOriginal);

  virtual bool        isEqual(const Object& inRightObj) const;
  virtual bool        isLess(const Object& inRightObj) const;
  virtual void        read(InputStream& ioIS);
  virtual std::string serialize() const;
  virtual void        write(OutputStream& ioOS) const;

  /*!
   *  \brief  Gives the number of smart pointer that refer to the actual object.
   *  \return Value of the reference counter.
   */
  inline unsigned int getRefCounter() const
  {
    return mRefCounter;
  }

  /*!
   *  \brief  Increments the reference counter and returns a pointer to the actual object.
   *  \return Pointer to the actual object.
   */
  inline Object* refer()
  {
    mRefCounter++;
    return this;
  }

  /*!
   *  \brief  Decrement the reference counter and deletes the actual object it is equal to zero.
   */
  inline void unrefer()
  {
    if((--mRefCounter) == 0) delete this;
  }

private:
  unsigned int mRefCounter;  //!< Counter of the number of smart pointers to the actual object.

};

}


// Implemented in the source file.
std::istream& operator>>(std::istream& ioIS, Beagle::Object& outObject);
std::ostream& operator<<(std::ostream& ioOS, const Beagle::Object& inObject);


/*!
 *  \brief  Test whether an object is less than another.
 *  \param  inLeftObj  Left object compared.
 *  \param  inRightObj Right object compared.
 *  \return True if left object is less than the right one, false if not.
 *
 *  The operator is defined relatively to the function isLess of Beagle::Object.
 */
inline bool operator<(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
  return inLeftObj.isLess(inRightObj);
}


/*!
 *  \brief  Test whether an object is less than, or equal to another.
 *  \param  inLeftObj  Left object compared.
 *  \param  inRightObj Right object compared.
 *  \return True if left object is less than, or equal to the right one, false if not.
 *
 *  The operator is defined relatively to the functions isLess and isEqual of Beagle::Object.
 */
inline bool operator<=(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
  return ( inLeftObj.isLess(inRightObj) || inLeftObj.isEqual(inRightObj) );
}


/*!
 *  \brief  Test whether an object is more than another.
 *  \param  inLeftObj  Left object compared.
 *  \param  inRightObj Right object compared.
 *  \return True if left object is more than the right one, false if not.
 *
 *  The operator is defined relatively to the function isLess of Beagle::Object.
 */
inline bool operator>(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
  return inRightObj.isLess(inLeftObj);
}


/*!
 *  \brief  Test whether an object is more than, or equal to another.
 *  \param  inLeftObj  Left object compared.
 *  \param  inRightObj Right object compared.
 *  \return True if left object is more than, or equal to the right one, false if not.
 *
 *  The operator is defined relatively to the functions isLess and isEqual of Beagle::Object.
 */
inline bool operator>=(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
  return ( inRightObj.isLess(inLeftObj) || inLeftObj.isEqual(inRightObj) );
}


/*!
 *  \brief  Test whether an object is equal to another.
 *  \param  inLeftObj  Left object compared.
 *  \param  inRightObj Right object compared.
 *  \return True if left object is equal to the right one, false if not.
 *
 *  The operator is defined relatively to the function isEqual of Beagle::Object.
 */
inline bool operator==(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
  return inLeftObj.isEqual(inRightObj);
}


/*!
 *  \brief  Test whether an object is not equal to another.
 *  \param  inLeftObj  Left object compared.
 *  \param  inRightObj Right object compared.
 *  \return True if left object is not equal to the right one, false if it is.
 *
 *  The operator is defined relatively to the function isEqual of Beagle::Object.
 */
inline bool operator!=(const Beagle::Object& inLeftObj, const Beagle::Object& inRightObj)
{
  return ( inLeftObj.isEqual(inRightObj) == false);
}


#endif // Beagle_Object_hpp




