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
 *  \file    PipedInputStream.hpp
 *  \brief   Definition of class PipedInputStream.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 10, 2001
 *
 *  $Id: PipedInputStream.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_PipedInputStream_hpp
#define Beagle_PipedInputStream_hpp

#include <iostream>
#include <list>
#include <map>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"

namespace Beagle {

/*!
 *  \brief Piped Beagle input stream that pop the XML content from a standard C++ input stream.
 */
class PipedInputStream : public InputStream {

public:

  /*!
   *  \brief Internal structure describing an entry into a Beagle piped input stream.
   */
  struct Entry {
    std::map<std::string,std::string> mAttributes; //!< Map of the attributes of the current entry.
    std::string mTag;    //!< Name of the tag of the current stream entry
  };

  // Nested standard Beagle Object types
  //! PipedInputStream allocator type.
  typedef AllocatorT<PipedInputStream,InputStream::Alloc>
          Alloc;
  //! PipedInputStream handle type.
  typedef PointerT<PipedInputStream,InputStream::Handle>
          Handle;
  //! PipedInputStream mixed bag type.
  typedef BagT<PipedInputStream,InputStream::MixedBag>
          MixedBag;
  //! PipedInputStream uniform bag type.
  typedef UniformBagT<PipedInputStream,InputStream::UnifBag>
          UnifBag;

  explicit PipedInputStream(std::istream& inIStream);
  virtual ~PipedInputStream();

  virtual void           close();
  virtual bool           extractAttribute(const std::string& inAttribute, std::string& outValue);
  virtual void           extractEndTag();
  virtual void           extractStartTag(const std::string& inStartTag);
  virtual bool           extractBool();
  virtual char           extractChar();
  virtual short          extractShort();
  virtual int            extractInt();
  virtual long           extractLong();
  virtual unsigned char  extractUChar();
  virtual unsigned short extractUShort();
  virtual unsigned int   extractUInt();
  virtual unsigned long  extractULong();
  virtual float          extractFloat();
  virtual double         extractDouble();
  virtual long double    extractLongDouble();
  virtual void           extractCharString(char* outCharString);
  virtual void           extractStdString(std::string& outString);
  virtual void           write(OutputStream& ioOS) const;

protected:
  std::istream&    mIStream;     //!< Reference to the C++ input stream to read data from.
  std::list<Entry> mEntryStack;  //!< Internal stack containing data extracted from the stream.
  bool             mEmptyEntry;  //!< Internal flag that tell there is nothing in the actual tags.
  bool             mClosed;      //!< Whether the PipedInputStream is close or not.

};

}

#endif // Beagle_PipedInputStream_hpp

