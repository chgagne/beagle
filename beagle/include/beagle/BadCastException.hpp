/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/BadCastException.hpp
 *  \brief  Definition of class BadCastException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2002/07/17 21:05:40 $
 */

#ifndef Beagle_BadCastException_hpp
#define Beagle_BadCastException_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/TargetedException.hpp"

#if Beagle_UseRTTI == 1
#include <typeinfo>
#endif //  Beagle_UseRTTI == 1


/*!
 *  \def   Beagle_BadCastExceptionM
 *  \brief Construct a Beagle::BadCastException.
 *  \param MESS Message explaining the bad cast problem.
 */
#define Beagle_BadCastExceptionM(MESS) \
  Beagle::BadCastException(MESS,__FILE__,__LINE__)


namespace Beagle {

// Forward declarations.
template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class ContainerT;

/*!
 *  \brief Beagle exception indicating that a bad cast (by a call to castObjectT) happen.
 */
class BadCastException : public TargetedException {

public:

  //! BadCastException allocator type.
  typedef AllocatorT<BadCastException,TargetedException::Alloc>
          Alloc;
  //! BadCastException handle type.
  typedef PointerT<BadCastException,TargetedException::Handle>
          Handle;
  //! BadCastException bag type.
  typedef ContainerT<BadCastException,TargetedException::Bag>
          Bag;

  explicit BadCastException(std::string  inMessage="",
                            std::string  inFileName="",
                            unsigned int inLineNumber=0);
  virtual ~BadCastException() throw() { }  //!< \brief Destructor.

  virtual const char* getExceptionName() const throw();

};

}

#endif // Beagle_BadCastException_hpp
