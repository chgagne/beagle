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
 *  \file    InternalException.hpp
 *  \brief   Definition of class InternalException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 02, 2001
 *
 *  $Id: InternalException.hpp,v 1.7 2002/03/18 19:54:45 cgagne Exp cgagne $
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
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class UniformBagT;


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
  //! InternalException mixed bag type.
  typedef BagT<InternalException,TargetedException::MixedBag>
          MixedBag;
  //! InternalException uniform bag type.
  typedef UniformBagT<InternalException,TargetedException::UnifBag>
          UnifBag;

  explicit InternalException(std::string  inMessage=std::string(""),
                             std::string  inFileName=std::string(""),
                             unsigned int inLineNumber=0);
  virtual ~InternalException() throw() { } //!< \brief Destructor

  virtual const char* getExceptionName() const throw();

};

}

#endif // Beagle_InternalException_hpp
