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
 *  \file    IOException.hpp
 *  \brief   Definition of class IOException.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 03, 2001
 *
 *  $Id: IOException.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_IOException_hpp
#define Beagle_IOException_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/ObjectException.hpp"

/*!
 *  \def   Beagle_IOExceptionM
 *  \brief Construct a Beagle::IOException using the message given.
 *  \param STREAM  Beagle XML stream for which the exception occured.
 *  \param MESS    Exception message.
 */
#define Beagle_IOExceptionM(STREAM,MESS) \
  Beagle::IOException(STREAM,std::string(MESS),std::string(__FILE__),(__LINE__))


namespace Beagle {

// Forward declarations
class InputStream;
class OutputStream;
template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class UniformBagT;


/*!
 *  \brief Beagle exception indicating that a parameter, or such, is invalid.
 */
class IOException : public ObjectException {

public:

  // Nested standard Beagle Object types
  //! IOException allocator type.
  typedef AllocatorT<IOException,ObjectException::Alloc>
          Alloc;
  //! IOException handle type.
  typedef PointerT<IOException,ObjectException::Handle>
          Handle;
  //! IOException mixed bag type.
  typedef BagT<IOException,ObjectException::MixedBag>
          MixedBag;
  //! IOException uniform bag type.
  typedef UniformBagT<IOException,ObjectException::UnifBag>
          UnifBag;

  explicit IOException(const InputStream& inInputStream,
                       std::string  inMessage=std::string(""),
                       std::string  inFileName=std::string(""),
                       unsigned int inLineNumber=0);
  explicit IOException(const OutputStream& inOutputStream,
                       std::string  inMessage=std::string(""),
                       std::string  inFileName=std::string(""),
                       unsigned int inLineNumber=0);
  virtual ~IOException() throw() { }  //!< \brief Destructor.

  virtual void        explain(std::ostream& ioES=std::cerr) throw();
  virtual const char* getExceptionName() const throw();

protected:
  IOException() { } //!< Prohibited!

};

}

#endif // Beagle_IOException_hpp

