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
 *  \file    BadCastException.hpp
 *  \brief   Definition of class BadCastException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 02, 2001
 *
 *  $Id: BadCastException.hpp,v 1.7 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_BadCastException_hpp
#define Beagle_BadCastException_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/TargetedException.hpp"


/*!
 *  \def   Beagle_BadCastExceptionM
 *  \brief Construct a Beagle::BadCastException.
 *  \param MESS Message explaining the bad cast problem.
 */
#define Beagle_BadCastExceptionM(MESS) \
  Beagle::BadCastException(std::string(MESS),std::string(__FILE__),(__LINE__))


namespace Beagle {

template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class UniformBagT;

/*!
 *  \brief Beagle exception indicating that a bad cast (by a call to object_cast) happen.
 */
class BadCastException : public TargetedException {

public:

  // Nested standard Beagle Object types
  //! BadCastException allocator type.
  typedef AllocatorT<BadCastException,TargetedException::Alloc>
          Alloc;
  //! BadCastException handle type.
  typedef PointerT<BadCastException,TargetedException::Handle>
          Handle;
  //! BadCastException mixed bag type.
  typedef BagT<BadCastException,TargetedException::MixedBag>
          MixedBag;
  //! BadCastException uniform bag type.
  typedef UniformBagT<BadCastException,TargetedException::UnifBag>
          UnifBag;

  explicit BadCastException(std::string  inMessage=std::string(""),
                            std::string  inFileName=std::string(""),
                            unsigned int inLineNumber=0);
  virtual ~BadCastException() throw() { }  //!< \brief Destructor.

  virtual const char* getExceptionName() const throw();

};

}

#endif // Beagle_BadCastException_hpp
