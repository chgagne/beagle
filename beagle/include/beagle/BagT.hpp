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
 *  \file    BagT.hpp
 *  \brief   Definition of class template BagT.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    November 22, 2001
 *
 *  $Id: BagT.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */


#ifndef Beagle_BagT_hpp
#define Beagle_BagT_hpp

#include <vector>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/object_cast.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/Bag.hpp"

namespace Beagle {

template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class UniformBagT;

/*!
 *  \brief Templated class defining a T-type bag, inheriting from BaseType bag class.
 */
template <class T, class BaseType>
class BagT : public BaseType {

public:

  // Nested standard Beagle Object types
  //! BagT allocator type.
  typedef AllocatorT<BagT<T,BaseType>,typename BaseType::Alloc>
          Alloc;
  //! BagT handle type.
  typedef PointerT<BagT<T,BaseType>,typename BaseType::Handle>
          Handle;
  //! BagT mixed bag type.
  typedef BagT<BagT<T,BaseType>,typename BaseType::MixedBag>
          MixedBag;
  //! BagT uniform bag type.
  typedef UniformBagT<BagT<T,BaseType>,typename BaseType::UnifBag>
          UnifBag;

  explicit BagT(unsigned int inN=0);
  explicit BagT(unsigned int inN, typename T::Handle inHdl);
  virtual ~BagT() { }  //!< \brief Destructor.

  /*!
   *  \brief Acces to an handle the Nth element of the Bag.
   *  \param inN Indice of the handle (T::Handle) to get.
   *  \return Pointer (T::Handle) at the indice N.
   */
  inline typename T::Handle& operator[](unsigned int inN)
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return object_cast<T>( std::vector<Pointer>::operator[](inN) );
  }

  /*!
   *  \brief Access to a constant handle to the Nth element of the BagT.
   *  \param inN Indice of the constant handle (T::Handle) to get.
   *  \return Constant handle (T::Handle) at the indice N.
   */
  inline const typename T::Handle& operator[](unsigned int inN) const
  {
    Beagle_BoundCheckAssertM(inN,0,size()-1);
    return object_cast<T>( std::vector<Pointer>::operator[](inN) );
  }

};

}


/*!
 *  \brief Construct a bag of the size given, with a given smart pointers.
 *  \param inN Initial size of the bag.
 */
template <class T, class BaseType>
Beagle::BagT<T,BaseType>::BagT(unsigned int inN) :
  BaseType(inN)
{ }


/*!
 *  \brief Construct a bag of the size given, with a given smart pointers.
 *  \param inN Initial size of the bag.
 *  \param inHdl T-type smart pointer to use to initialize the bag.
 */
template <class T, class BaseType>
Beagle::BagT<T,BaseType>::BagT(unsigned int inN, typename T::Handle inHdl) :
  BaseType(inN, inHdl)
{ }


#endif // Beagle_BagT_hpp

