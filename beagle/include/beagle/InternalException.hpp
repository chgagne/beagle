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
 *  \file    beagle/InternalException.hpp
 *  \brief   Definition of class InternalException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:47:59 $
 */

#ifndef Beagle_InternalException_hpp
#define Beagle_InternalException_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/TargetedException.hpp"


/*!
 *  \def   Beagle_UndefinedMethodInternalExceptionM
 *  \brief Construct a Beagle::InternalException using the message given.
 *  \param METHOD Name of the method undefined.
 *  \param OBJECT Name of the object where the method is declared but undefined.
 */
#define Beagle_UndefinedMethodInternalExceptionM(METHOD,OBJECT) \
  Beagle::InternalException( \
    std::string("Method \"") + \
    std::string(METHOD) + \
    std::string("\" of class \"") + \
    std::string(OBJECT) + \
    std::string("\" is called but is not properly overdefined in subclass."), \
    std::string(__FILE__),(__LINE__))


/*!
 *  \def   Beagle_InternalExceptionM
 *  \brief Construct a Beagle::InternalException using the message given.
 *  \param MESS Exception message.
 */
#define Beagle_InternalExceptionM(MESS) \
  Beagle::InternalException(std::string(MESS),std::string(__FILE__),(__LINE__))


namespace Beagle {

// Forward declarations.
template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class ContainerT;


/*!
 *  \brief Indication of an internal Beagle exception.
 */
class InternalException : public TargetedException {

public:

  // Nested standard Beagle Object types
  //! InternalException allocator type.
  typedef AllocatorT<InternalException,TargetedException::Alloc>
          Alloc;
  //! InternalException handle type.
  typedef PointerT<InternalException,TargetedException::Handle>
          Handle;
  //! InternalException bag type.
  typedef ContainerT<InternalException,TargetedException::Bag>
          Bag;

  explicit InternalException(std::string  inMessage=std::string(""),
                             std::string  inFileName=std::string(""),
                             unsigned int inLineNumber=0);
  virtual ~InternalException() throw() { }

  virtual const char* getExceptionName() const throw();

};

}

#endif // Beagle_InternalException_hpp
