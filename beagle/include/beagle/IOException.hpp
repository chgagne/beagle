/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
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
 *  \file   beagle/IOException.hpp
 *  \brief  Definition of class IOException.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2003/04/16 20:17:57 $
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
 *  \ingroup OOF
 *  \ingroup Except
 */
#define Beagle_IOExceptionM(STREAM,MESS) \
  Beagle::IOException(STREAM,MESS,__FILE__,__LINE__)


namespace Beagle {

// Forward declarations
class InputStream;
class OutputStream;
template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class ContainerT;


/*!
 *  \class IOException beagle/IOException.hpp "beagle/IOException.hpp"
 *  \brief Beagle exception indicating that a parameter, or such, is invalid.
 *  \ingroup OOF
 *  \ingroup Except
 *  \ingroup IO
 */
class IOException : public ObjectException {

public:

  //! IOException allocator type.
  typedef AllocatorT<IOException,ObjectException::Alloc>
          Alloc;
  //! IOException handle type.
  typedef PointerT<IOException,ObjectException::Handle>
          Handle;
  //! IOException bag type.
  typedef ContainerT<IOException,ObjectException::Bag>
          Bag;

  explicit IOException(const InputStream& inInputStream,
                       std::string  inMessage="",
                       std::string  inFileName="",
                       unsigned int inLineNumber=0);
  explicit IOException(const OutputStream& inOutputStream,
                       std::string  inMessage="",
                       std::string  inFileName="",
                       unsigned int inLineNumber=0);
  virtual ~IOException() throw() { }

  virtual void        explain(std::ostream& ioES=std::cerr) throw();
  virtual const char* getExceptionName() const throw();

protected:
  IOException() { } //!< Prohibited constructor!

};

}

#endif // Beagle_IOException_hpp

