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
 *  \file    Exception.hpp
 *  \brief   Definition of class Exception.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 20, 2001
 *
 *  $Id: Exception.hpp,v 1.7 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Exception_hpp
#define Beagle_Exception_hpp

#include <exception>
#include <iostream>
#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"

namespace Beagle {

template <class T, class BaseType> class AbstractAllocT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class AbstractUnifBagT;


/*!
 *  \brief Basic Beagle exception class.
 */
class Exception : public Object, public std::exception {

public:

  // Nested standard Beagle Object types
  //! Exception allocator type.
  typedef AbstractAllocT<Exception,Object::Alloc>
          Alloc;
  //! Exception handle type.
  typedef PointerT<Exception,Object::Handle>
          Handle;
  //! Exception mixed bag type.
  typedef BagT<Exception,Object::MixedBag>
          MixedBag;
  //! Exception uniform bag type.
  typedef AbstractUnifBagT<Exception,Object::UnifBag>
          UnifBag;

  explicit Exception(std::string inMessage=std::string(""));
  virtual ~Exception() throw() { }  //!< \brief Destructor.

  /*!
   *  \brief  Getting the actual name of a Beagle exception.
   *  \return Exception name.
   */
  virtual const char* getExceptionName() const throw() =0;

  virtual void explain(std::ostream& ioES=std::cerr) throw();
          void terminate(std::ostream& ioES=std::cerr) throw();
  virtual const char* what() const throw();

  /*!
   *  \brief  Return error message of the actual exception.
   *  \return Error message.
   */
  inline std::string getMessage() const throw()
  {
    return mMessage;
  }

  /*!
   *  \brief Set error message of actual exception.
   *  \param inMessage Value of error message.
   */
  inline void setMessage(std::string inMessage)
  {
    mMessage = inMessage;
  }

protected:
  std::string mMessage;   //!< Exception message describing the abnormal situation.

};

}

#endif // Beagle_Exception_hpp
