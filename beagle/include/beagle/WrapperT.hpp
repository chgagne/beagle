/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 *  \file    beagle/WrapperT.hpp
 *  \brief   Definition of class template WrapperT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.8 $
 *  $Date: 2002/06/12 16:48:04 $
 */

#ifndef Beagle_WrapperT_hpp
#define Beagle_WrapperT_hpp

#include <functional>
#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"
#include "beagle/IOException.hpp"
#include "beagle/StreamerT.hpp"

namespace Beagle {


/*!
 *  \brief Template of an Wrapper that adapt a type to the Beagle Object interface.
 *  \param T The type wrapped.
 *  \param StreamerType The type used to insert/extract the wrapped type into/from a XML stream.
 *  \param EqualCompType Equality functor, used in IsEqual method.
 *  \param LessCompType Ordering functor, used in IsLess method.
 */
template <class T,
          class StreamerType  = UndefinedStreamerT<T>,
          class EqualCompType = std::equal_to<T>,
          class LessCompType  = std::less<T> >
class WrapperT : public Object {

public:

  // Nested standard Beagle Object types
  //! WrapperT allocator type.
  typedef AllocatorT< WrapperT<T,StreamerType,EqualCompType,LessCompType>,Object::Alloc >
          Alloc;
  //! WrapperT handle type.
  typedef PointerT< WrapperT<T,StreamerType,EqualCompType,LessCompType>,Object::Handle >
          Handle;
  //! WrapperT bag type.
  typedef ContainerT< WrapperT<T,StreamerType,EqualCompType,LessCompType>,Object::Bag >
          Bag;

           WrapperT() { }
           WrapperT(const T& inWrappedValue);
  virtual ~WrapperT() { }

  /*!
   *  \brief Cast the actual wrapper type into the wrapped type.
   *  \return A reference to the wrapped value.
   */
  inline operator T() const
  {
    return mWrappedValue;
  }

  /*!
   *  \brief Get the wrapped type value.
   *  \return A reference to the wrapped value.
   */
  inline T& getWrappedValue()
  {
    return mWrappedValue;
  }

  /*!
   *  \brief Get the wrapped type value.
   *  \return A constant reference to the wrapped value.
   */
  inline const T& getWrappedValue() const
  {
    return mWrappedValue;
  }


  /*!
   *  \brief Set the wrapped type value.
   *  \param inNewValue Set the wrapped value.
   */
  inline void setWrappedValue(const T& inNewValue)
  {
    mWrappedValue = inNewValue;
  }

  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

private:
  T mWrappedValue;   //!< Wrapped type value.

};

}


/*!
 *  \brief Constructor a wrapper with the value given.
 *  \param inWrappedValue Value of the wrapped type instance.
 */
template <class T, class StreamerType, class EqualCompType, class LessCompType>
Beagle::WrapperT<T,StreamerType,EqualCompType,LessCompType>::WrapperT(const T& inWrappedValue) :
  mWrappedValue(inWrappedValue)
{ }


/*!
 *  \brief Compare the equality of two wrapper of a given type, using EqualCompType.
 *  \param inRightObj Object reference to the right object to compare.
 *  \return True if wrappers are equal, false if not.
 */
template <class T, class StreamerType, class EqualCompType, class LessCompType>
bool Beagle::WrapperT<T,StreamerType,EqualCompType,LessCompType>::isEqual(
  const Beagle::Object& inRightObj) const
{
  const WrapperT<T,StreamerType,EqualCompType,LessCompType>& lRightWrapper =
    castObjectT<const WrapperT<T,StreamerType,EqualCompType,LessCompType>&>(inRightObj);
  EqualCompType lComparator;
  return lComparator(mWrappedValue,lRightWrapper.mWrappedValue);
}


/*!
 *  \brief Get the strict weak order of two wrapper of a given type, using LessCompType.
 *  \param inRightObj Object reference to the right object from which we get the order.
 *  \return True if left (this) wrapper is less than the right one, false if not.
 */
template <class T, class StreamerType, class EqualCompType, class LessCompType>
bool Beagle::WrapperT<T,StreamerType,EqualCompType,LessCompType>::isLess(
  const Beagle::Object& inRightObj) const
{
  const WrapperT<T,StreamerType,EqualCompType,LessCompType>& lRightWrapper =
    castObjectT<const WrapperT<T,StreamerType,EqualCompType,LessCompType>&>(inRightObj);
  LessCompType lComparator;
  return lComparator(mWrappedValue,lRightWrapper.mWrappedValue);
}


/*!
 *  \brief Read a wrapper from a Beagle input stream, using the streamer type.
 *  \param ioIS Beagle XML stream from which the wrapper is read.
 *  \throw Beagle::IOException If a problem occured during the operation (usually bad format).
 */
template <class T, class StreamerType, class EqualCompType, class LessCompType>
void Beagle::WrapperT<T,StreamerType,EqualCompType,LessCompType>::read(
  Beagle::InputStream& ioIS)
{
  StreamerType lStreamer;
  lStreamer.extract(ioIS,mWrappedValue);
}


/*!
 *  \brief Write a wrapper into a Beagle output stream using streamer type.
 *  \param ioOS Beagle XML stream into which the wrapper is written.
 */
template <class T, class StreamerType, class EqualCompType, class LessCompType>
void Beagle::WrapperT<T,StreamerType,EqualCompType,LessCompType>::write(
  Beagle::OutputStream& ioOS) const
{
  StreamerType lStreamer;
  lStreamer.insert(ioOS,mWrappedValue);
}


#endif // Beagle_WrapperT_hpp



