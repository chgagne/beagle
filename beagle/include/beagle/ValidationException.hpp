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
 *  \file    beagle/ValidationException.hpp
 *  \brief   Definition of class ValidationException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:48:04 $
 */

#ifndef Beagle_ValidationException_hpp
#define Beagle_ValidationException_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Exception.hpp"


/*!
 *  \def   Beagle_ValidateParameterM
 *  \brief Assert that a parameter is valid, following a given condition.
 *  \param COND Condition to test.
 *  \param PARAM String containing the name of the parameter.
 *  \param MESS String explaining the condition.
 *  \throw ValidationException When the condition is false.
 */
#if Beagle_NoDebug != 1
#define Beagle_ValidateParameterM(COND,PARAM,MESS) \
  if( !(COND) ) throw Beagle::ValidationException( \
    std::string("The parameter ") + std::string(PARAM) + std::string(" is invalid (") + \
    std::string(MESS) + std::string(").") \
  )
#else  // Beagle_NoDebug != 1
#define Beagle_ValidateParameterM(COND,PARAM,MESS)
#endif // Beagle_NoDebug != 1


namespace Beagle {

// Forward declarations.
template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class ContainerT;

/*!
 *  \brief Beagle exception indicating that a parameter, or such, is invalid.
 */
class ValidationException : public Exception {

public:

  // Nested standard Beagle Object types
  //! ValidationException allocator type.
  typedef AllocatorT<ValidationException,Exception::Alloc>
          Alloc;
  //! ValidationException handle type.
  typedef PointerT<ValidationException,Exception::Handle>
          Handle;
  //! ValidationException bag type.
  typedef ContainerT<ValidationException,Exception::Bag>
          Bag;

  explicit ValidationException(std::string inMessage=std::string(""));
  virtual ~ValidationException() throw() { }

  virtual const char* getExceptionName() const throw();

};

}

#endif // Beagle_ValidationException_hpp

