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
 *  \file    beagle/PipedOutputStream.hpp
 *  \brief   Definition of class PipedOutputStream.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:48:01 $
 */

#ifndef Beagle_PipedOutputStream_hpp
#define Beagle_PipedOutputStream_hpp

#include <iostream>
#include <string>
#include <map>
#include <list>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/IOException.hpp"
#include "beagle/OutputStream.hpp"


namespace Beagle {

template <class T, class BaseType> class AllocatorT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class ContainerT;


/*!
 *  PipedOutputStream is and adapter class that implement the Beagle OutputStream interface by
 *  piping all the output into a standard C++ stream, in a valid XML format.
 *  The class concept is based upon the adapter design pattern.
 *
 *  \brief Implementation of Beagle output stream class that pipe the output into a C++ stream.
 */
class PipedOutputStream : public OutputStream {

public:

  /*!
   *  \brief Internal structure describing an entry into a Beagle piped output stream.
   */
  struct Entry {
    std::map<std::string,std::string> mAttributes; //!< Attributes map of the current entry.
    std::string mTag;                              //!< Tag of the current stream entry.
    std::string mValue;                            //!< Current entry's value between tags.
    bool mNested;                                  //!< If another entry is in between the tags.
  };

  // Nested standard Beagle Object types
  //! PipedOutputStream allocator type.
  typedef AllocatorT<PipedOutputStream,OutputStream::Alloc>
          Alloc;
  //! PipedOutputStream handle type.
  typedef PointerT<PipedOutputStream,OutputStream::Handle>
          Handle;
  //! PipedOutputStream bag type.
  typedef ContainerT<PipedOutputStream,OutputStream::Bag>
          Bag;

  explicit PipedOutputStream(std::ostream& inOStream);
  virtual ~PipedOutputStream();

  virtual void close();
  virtual void insertAttribute(const std::string& inAttribute,const std::string& inValue);
  virtual void insertEndTag();
  virtual void insertStartTag(const std::string& inStartTag);
  virtual void insertBool(bool inBool);
  virtual void insertChar(char inChar);
  virtual void insertShort(short inShort);
  virtual void insertInt(int inInt);
  virtual void insertLong(long inLong);
  virtual void insertUChar(unsigned char inUChar);
  virtual void insertUShort(unsigned short inUShort);
  virtual void insertUInt(unsigned int inUInt);
  virtual void insertULong(unsigned long inULong);
  virtual void insertFloat(float inFloat);
  virtual void insertDouble(double inDouble);
  virtual void insertLongDouble(long double inLongDouble);
  virtual void insertCharString(const char* inCharString);
  virtual void insertStdString(const std::string& inStdString);
  virtual void write(OutputStream& ioOS) const;

protected:
  std::ostream&    mOStream;    //!< Reference to the C++ output stream to write data into.
  std::list<Entry> mEntryStack; //!< Internal stack containing the data inserted in the stream.
  bool             mClosed;     //!< Whether the PipedOutputStream is close or not.

};

}


#endif // Beagle_PipedOutputStream_hpp
