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
 *  \file    ObjectException.hpp
 *  \brief   Definition of class ObjectException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 26, 2001
 *
 *  $Id: ObjectException.hpp,v 1.7 2002/03/18 19:54:45 cgagne Exp cgagne $
 */
#ifndef Beagle_ObjectException_hpp
#define Beagle_ObjectException_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/TargetedException.hpp"


/*!
 *  \def   Beagle_ObjectExceptionM
 *  \brief Construct a Beagle::ObjectException using the message given.
 *  \param MESS Exception message.
 */
#define Beagle_ObjectExceptionM(MESS) \
  Beagle::ObjectException((*this),std::string(MESS),std::string(__FILE__),(__LINE__))


namespace Beagle {

// Forward declarations.
template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class UniformBagT;

/*!
 *  \brief Beagle exception relative to a erroneous state of an Object.
 */
class ObjectException : public TargetedException {

public:

  // Nested standard Beagle Object types
  //! ObjectException allocator type.
  typedef AllocatorT<ObjectException,TargetedException::Alloc>
          Alloc;
  //! ObjectException handle type.
  typedef PointerT<ObjectException,TargetedException::Handle>
          Handle;
  //! ObjectException mixed bag type.
  typedef BagT<ObjectException,TargetedException::MixedBag>
          MixedBag;
  //! ObjectException uniform bag type.
  typedef UniformBagT<ObjectException,TargetedException::UnifBag>
          UnifBag;

  explicit ObjectException(const Object& inObject,
                           std::string  inMessage=std::string(""),
                           std::string  inFileName=std::string(""),
                           unsigned int inLineNumber=0);
  virtual ~ObjectException() throw() { }  //!< \brief Destructor.

  virtual void        explain(std::ostream& ioES=std::cerr) throw();
  virtual const char* getExceptionName() const throw();
          void        setObjectState(const Object& inObject);

  /*!
   *  \brief Getting the value of the reference counter of the object related to the exception.
   *  \return Reference counter value of the object related to the exception.
   */
  inline unsigned int getObjectRefCounter() const throw()
  {
    return mObjectRefCounter;
  }

  /*!
   *  \brief Getting the RTTI type name of the object related to the exception.
   *  \return RTTI type name of the object related to the exception.
   *  The RTTI name of the Object is determined only when the preprocessing flag Beagle_UseRTTI
   *  is defined.
   */
  inline const std::string& getObjectTypeName() const throw()
  {
    return mObjectTypeName;
  }

  /*!
   *  \brief Getting the serialization of the object related to the exception.
   *  \return String containing the serialization of the object related to the exception.
   */
  inline const std::string& getSerializedObject() const throw()
  {
    return mSerializedObject;
  }

protected:
  ObjectException() { }            //!< Prohibited!

private:
  std::string  mObjectTypeName;    //!< RTTI name of the erroneous Object.
  std::string  mSerializedObject;  //!< Serialize representation of the erroneous Object.
  unsigned int mObjectRefCounter;  //!< Value of the reference counter of the Object.

};

}

#endif // Beagle_ObjectException_hpp
