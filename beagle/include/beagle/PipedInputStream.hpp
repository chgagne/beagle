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
 *  \file   beagle/PipedInputStream.hpp
 *  \brief  Definition of class PipedInputStream.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2003/04/16 20:17:58 $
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
#include "beagle/ContainerT.hpp"

namespace Beagle {

/*!
 *  \class PipedInputStream beagle/PipedInputStream.hpp "beagle/PipedInputStream.hpp"
 *  \brief Piped Beagle input stream that pop the XML content from a standard C++ input stream.
 *  \ingroup OOF
 *  \ingroup IO
 */
class PipedInputStream : public InputStream {

public:

  /*!
   *  \struct Entry beagle/PipedInputStream.hpp "beagle/PipedInputStream.hpp"
   *  \brief Internal structure describing an entry into a Beagle piped input stream.
   */
  struct Entry {
    std::map<std::string,std::string> mAttributes; //!< Attributes map of the current entry.
    std::string mTag;                              //!< Tag of the current stream entry.
  };

  //! PipedInputStream allocator type.
  typedef AllocatorT<PipedInputStream,InputStream::Alloc>
          Alloc;
  //! PipedInputStream handle type.
  typedef PointerT<PipedInputStream,InputStream::Handle>
          Handle;
  //! PipedInputStream bag type.
  typedef ContainerT<PipedInputStream,InputStream::Bag>
          Bag;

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

