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
 *  \file    AssertException.hpp
 *  \brief   Definition of class AssertException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 02, 2001
 *
 *  $Id: AssertException.hpp,v 1.8 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_AssertException_hpp
#define Beagle_AssertException_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/TargetedException.hpp"


/*!
 *  \def   Beagle_AssertM
 *  \brief Assert that the condition is true. If not, throw a Beagle::AssertException.
 *  \param COND Condition to test, to assert.
 *  \throw Beagle::AssertException The condition is false.
 */
#if Beagle_NoDebug != 1
#define Beagle_AssertM(COND) \
  if( !(COND) ) throw Beagle::AssertException(std::string("The following condition is false:") + \
                                              std::string("COND"),std::string(__FILE__),(__LINE__))
#else  // Beagle_NoDebug != 1
#define Beagle_AssertM(COND)
#endif // Beagle_NoDebug != 1


/*!
 *  \def   Beagle_NonNullPointerAssertM
 *  \brief Assert that the pointer is non null. If not, throw a Beagle::AssertException.
 *  \param PTR Pointer to test.
 *  \throw Beagle::AssertException If the pointer is NULL.
 */
#if Beagle_NoDebug != 1
#define Beagle_NonNullPointerAssertM(PTR) \
  if( !(PTR) ) throw Beagle::AssertException(std::string("Pointer asserted is NULL."), \
                                             std::string(__FILE__),(__LINE__))
#else  // Beagle_NoDebug != 1
#define Beagle_NonNullPointerAssertM(PTR)
#endif // Beagle_NoDebug != 1


/*!
 *  \def   Beagle_BoundCheckAssertM
 *  \brief Assert that the bound of a value.
 *  \param VALUE Value to test.
 *  \param MIN   Minimal value accepted.
 *  \param MAX   Maximal value accepted.
 *  \throw Beagle::AssertException If the value is out of bound.
 */
#if Beagle_NoDebug != 1
#define Beagle_BoundCheckAssertM(VALUE,MIN,MAX) \
  if( (VALUE) < (MIN) ) throw Beagle::AssertException( \
     std::string("Out-of-bound assertion: Value is less than the minimum accepted."), \
     std::string(__FILE__),(__LINE__)); \
  if( (VALUE) > (MAX) ) throw Beagle::AssertException( \
     std::string("Out-of-bound assertion: Value is more than the maximum accepted."), \
     std::string(__FILE__),(__LINE__))
#else  // Beagle_NoDebug != 1
#define Beagle_BoundCheckAssertM(VALUE,MIN,MAX)
#endif // Beagle_NoDebug != 1


namespace Beagle {

// Forward declarations.
template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class UniformBagT;

/*!
 *  \brief Beagle exception indicating an badly asserted condition.
 */
class AssertException : public TargetedException {

public:

  // Nested standard Beagle Object types
  //! AssertException allocator type.
  typedef AllocatorT<AssertException,TargetedException::Alloc>
          Alloc;
  //! AssertException handle type.
  typedef PointerT<AssertException,TargetedException::Handle>
          Handle;
  //! AssertException mixed bag type.
  typedef BagT<AssertException,TargetedException::MixedBag>
          MixedBag;
  //! AssertException uniform bag type.
  typedef UniformBagT<AssertException,TargetedException::UnifBag>
          UnifBag;

  explicit AssertException(std::string  inMessage=std::string(""),
                           std::string  inFileName=std::string(""),
                           unsigned int inLineNumber=0);
  virtual ~AssertException() throw() { } //!< \brief Destructor.

  virtual const char* getExceptionName() const throw();

};

}

#endif // Beagle_AssertException_hpp



