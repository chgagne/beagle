/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/Pointer.hpp
 *  \brief  Definition of class Pointer.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:48 $
 */

#ifndef Beagle_Pointer_hpp
#define Beagle_Pointer_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AssertException.hpp"


namespace Beagle {

/*!
 *  \class Pointer beagle/Pointer.hpp "beagle/Pointer.hpp"
 *  \brief Basic class describing a smart pointer to an object.
 *  \ingroup OOF
 *  \ingroup ObjPt
 */
class Pointer {

public:

  /*!
   *  \brief Construct a NULL pointing smart pointer.
   */
  inline Pointer() :
    mObjectPointer(NULL)
  { }

  /*!
   *  \brief Construct a smart pointer that refer to the object pointed given.
   *  \param inObjPtr Pointer to the object to be referenced.
   */
  inline Pointer(const Object* inObjPtr) :
    mObjectPointer( (inObjPtr!=NULL) ? (const_cast<Object*>(inObjPtr)->refer()) : NULL )
  { }

  /*!
   *  \brief Copy construct a smart pointer.
   *  \param inPointer Smart pointer to copy.
   */
  inline Pointer(const Pointer& inPointer) :
    mObjectPointer( (inPointer.getPointer()!=NULL) ?
      (const_cast<Beagle::Object*>(inPointer.getPointer())->refer()) : NULL )
  { }

  /*!
   *  \brief Destruct a smart pointer by unrefering the pointed object.
   */
  inline ~Pointer()
  {
    if(mObjectPointer!=NULL) mObjectPointer->unrefer();
    mObjectPointer = NULL;
  }

  /*!
   *  \brief Affect the actual pointer to an object pointer.
   *  \param inObjPtr Pointer to the object to refer.
   *  \return Actual smart pointer.
   */
  inline Pointer& operator=(const Object* inObjPtr)
  {
    if(mObjectPointer==inObjPtr) return *this;
    if(mObjectPointer!=NULL) mObjectPointer->unrefer();
    if(inObjPtr) mObjectPointer = const_cast<Object*>(inObjPtr)->refer();
    else mObjectPointer = NULL;
    return *this;
  }

  /*!
   *  \brief Affect the actual pointer to another smart pointer.
   *  \param inPointer Smart pointer to copy.
   *  \return Actual smart pointer.
   */
  inline Pointer& operator=(const Pointer& inPointer)
  {
    if(this==&inPointer) return *this;
    if(mObjectPointer==inPointer.getPointer()) return *this;
    if(mObjectPointer) mObjectPointer->unrefer();
    if(inPointer.getPointer()!=NULL)
      mObjectPointer = const_cast<Object*>(inPointer.getPointer())->refer();
    else mObjectPointer = NULL;
    return *this;
  }

  /*!
   *  \brief Get reference the object pointed.
   *  \return Reference to the object pointed.
   *  \throw Beagle::AssertException If the pointer to the object is NULL.
   */
  inline Object& operator*()
  {
    Beagle_NonNullPointerAssertM(mObjectPointer);
    return *mObjectPointer;
  }

  /*!
   *  \brief Get constant reference the object pointed.
   *  \return Constant reference to the object pointed.
   *  \throw Beagle::AssertException If the pointer to the object is NULL.
   */
  inline const Object& operator*() const
  {
    Beagle_NonNullPointerAssertM(mObjectPointer);
    return *mObjectPointer;
  }

  /*!
   *  \brief  Get reference the object pointed.
   *  \return Pointer to the object pointed.
   *  \throw  Beagle::AssertException If the pointer to the object is NULL.
   */
  inline Object* operator->()
  {
    Beagle_NonNullPointerAssertM(mObjectPointer);
    return mObjectPointer;
  }

  /*!
   *  \brief  Get constant reference the object pointed.
   *  \return Constant pointer to the object pointed.
   *  \throw  Beagle::AssertException If the pointer to the object is NULL.
   */
  inline const Object* operator->() const
  {
    Beagle_NonNullPointerAssertM(mObjectPointer);
    return mObjectPointer;
  }

  /*!
   *  \brief  Test whether the pointer is NULL or not.
   *  \return True if the pointer is NULL, false if it is not.
   */
  inline bool operator!() const
  {
    return (!mObjectPointer);
  }

  /*!
   *  \brief Compare a smart pointer to an object pointer.
   *  \param inObjPtr Right hand side object pointer to compare.
   *  \return True if they both refer to the same object (or are both NULL), false if not.
   */
  inline bool operator==(const Object* inObjPtr) const
  {
    return (mObjectPointer == inObjPtr);
  }

  /*!
   *  \brief Compare two smart pointers.
   *  \param inPointer Right hand side smart pointer to compare.
   *  \return True if they both refer to the same object (or are both NULL), false if not.
   */
  inline bool operator==(const Pointer& inPointer) const
  {
    return (mObjectPointer == inPointer.getPointer());
  }

  /*!
   *  \brief Compare a smart pointer to an object pointer.
   *  \param inObjPtr Right hand side object pointer to compare.
   *  \return False if they both refer to the same object (or are both NULL), true if not.
   */
  inline bool operator!=(const Object* inObjPtr) const
  {
    return (mObjectPointer != inObjPtr);
  }

  /*!
   *  \brief Compare two smart pointers.
   *  \param inPointer Right hand side smart pointer to compare.
   *  \return False if they both refer to the same object (or are both NULL), true if not.
   */
  inline bool operator!=(const Pointer& inPointer) const
  {
    return (mObjectPointer != inPointer.getPointer());
  }

  /*!
   *  \brief Return pointer to the referenced object.
   *  \return C++ pointer to the object.
   */
  inline Object* getPointer()
  {
    return mObjectPointer;
  }

  /*!
   *  \brief Return constant pointer to the referenced object.
   *  \return Constant C++ pointer to the object.
   */
  inline const Object* getPointer() const
  {
    return mObjectPointer;
  }

private:
  Object* mObjectPointer;  //!< Pointer to the object refered.

};

}

#endif // Beagle_Pointer_hpp
