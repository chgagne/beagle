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
 *  \file    ValidationException.hpp
 *  \brief   Definition of class ValidationException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 02, 2001
 *
 *  $Id: ValidationException.hpp,v 1.7 2002/03/18 19:54:45 cgagne Exp cgagne $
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
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class UniformBagT;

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
  //! ValidationException mixed bag type.
  typedef BagT<ValidationException,Exception::MixedBag>
          MixedBag;
  //! ValidationException uniform bag type.
  typedef UniformBagT<ValidationException,Exception::UnifBag>
          UnifBag;

  explicit ValidationException(std::string inMessage=std::string(""));
  virtual ~ValidationException() throw() { }  //!< \brief Destructor.

  virtual const char* getExceptionName() const throw();

};

}

#endif // Beagle_ValidationException_hpp

