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
 *  \file    InputStream.hpp
 *  \brief   Definition of class InputStream.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 03, 2001
 *
 *  $Id: InputStream.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_InputStream_hpp
#define Beagle_InputStream_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/IOException.hpp"


namespace Beagle {

template <class T, class BaseType> class AbstractAllocT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class BagT;
template <class T, class BaseType> class AbstractUnifBagT;


/*!
 *  \brief Abstract interface of a Beagle input stream class.
 */
class InputStream : public Object {

public:

  // Nested standard Beagle Object types
  //! InputStream allocator type.
  typedef AbstractAllocT<InputStream,Object::Alloc>
          Alloc;
  //! InputStream handle type.
  typedef PointerT<InputStream,Object::Handle>
          Handle;
  //! InputStream mixed bag type.
  typedef BagT<InputStream,Object::MixedBag>
          MixedBag;
  //! InputStream uniform bag type.
  typedef AbstractUnifBagT<InputStream,Object::UnifBag>
          UnifBag;

           InputStream() { }  //!< \brief Constructor.
  virtual ~InputStream() { }  //!< \brief Destructor.

  /*!
   *  \brief Extract a boolean from the actual input stream.
   *  \param outBool Boolean extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(bool& outBool)
  {
    outBool = extractBool();
    return *this;
  }

  /*!
   *  \brief Extract a char from the actual input stream.
   *  \param outChar Char extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(char& outChar)
  {
    outChar = extractChar();
    return *this;
  }

  /*!
   *  \brief Extract a short from the actual input stream.
   *  \param outShort Short extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(short& outShort)
  {
    outShort = extractShort();
    return *this;
  }

  /*!
   *  \brief  Extract a int from the actual input stream.
   *  \param outInt Int extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(int& outInt)
  {
    outInt = extractInt();
    return *this;
  }

  /*!
   *  \brief Extract a long from the actual input stream.
   *  \param outLong Long extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(long& outLong)
  {
    outLong = extractLong();
    return *this;
  }


  /*!
   *  \brief Extract an unsigned char from the actual input stream.
   *  \param outUChar Unsigned char extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(unsigned char& outUChar)
  {
    outUChar = extractUChar();
    return *this;
  }

  /*!
   *  \brief Extract an unsigned short from the actual input stream.
   *  \param outUShort Unsigned short extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(unsigned short& outUShort)
  {
    outUShort = extractUShort();
    return *this;
  }

  /*!
   *  \brief Extract an unsigned int from the actual input stream.
   *  \param outUInt Unsigned int extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(unsigned int& outUInt)
  {
    outUInt = extractUInt();
    return *this;
  }

  /*!
   *  \brief Extract an unsigned long from the actual input stream.
   *  \param outULong Unsigned long extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(unsigned long& outULong)
  {
    outULong = extractULong();
    return *this;
  }

  /*!
   *  \brief Extract a float from the actual input stream.
   *  \param outFloat  Float extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(float& outFloat)
  {
    outFloat = extractFloat();
    return *this;
  }

  /*!
   *  \brief Extract a double from the actual input stream.
   *  \param outDouble Double extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(double& outDouble)
  {
    outDouble = extractDouble();
    return *this;
  }

  /*!
   *  \brief Extract a long double from the actual input stream.
   *  \param outLongDouble Long Double extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(long double& outLongDouble)
  {
    outLongDouble = extractLongDouble();
    return *this;
  }

  /*!
   *  \brief Extract a string (char*) from the actual input stream.
   *  \param outCharString  Char string extracted.
   *  \return Actual input stream.
   *  The char string given must be of a big enough dimension to hold the char string extracted.
   *  If the string is not big enough, the extraction can modify the content over the end of string,
   *  which is very very bad. We advice you to use std::string instead.
   */
  inline InputStream& operator>>(char* outCharString)
  {
    extractCharString(outCharString);
    return *this;
  }

  /*!
   *  \brief Extract a std::string from the actual input stream.
   *  \param outStdString std::string extracted.
   *  \return Actual input stream.
   */
  inline InputStream& operator>>(std::string& outStdString)
  {
    extractStdString(outStdString);
    return *this;
  }

  /*!
   *  \brief Extract a Beagle Object from the actual input stream.
   *  \param outObject Beagle Object extracted.
   *  \return Actual input stream.
   *  The operator is defined as a call to method Object::read().
   */
  inline InputStream& operator>>(Object& outObject)
  {
    outObject.read(*this);
    return *this;
  }

  /*!
   *  \brief Close the stream.
   */
  virtual void close() =0;

  /*!
   *  \brief Extract a value XML attribute from actual scoped tag.
   *  \param inAttribute Name of the XML attribute.
   *  \param outValue Value of the attribute.
   *  \return Whether the attribute exist is present (true) or not (false) in the tag.
   */
  virtual bool extractAttribute(const std::string& inAttribute, std::string& outValue) =0;

  /*!
   *  \brief Extract the closing XML tag associated with the actual one.
   */
  virtual void extractEndTag() =0;

  /*!
   *  \brief Extract a designated opening XML tag from the stream.
   *  \param inStartTag Name on the designated tag.
   */
  virtual void extractStartTag(const std::string& inStartTag) =0;

  /*!
   *  \brief Extract a bool from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual bool extractBool() =0;

  /*!
   *  \brief Extract a char from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual char extractChar() =0;

  /*!
   *  \brief Extract a short from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual short extractShort() =0;

  /*!
   *  \brief Extract an int from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual int extractInt() =0;

  /*!
   *  \brief Extract a long from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual long extractLong() =0;

  /*!
   *  \brief Extract an unsigned char from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual unsigned char extractUChar() =0;

  /*!
   *  \brief Extract an unsigned short from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual unsigned short extractUShort() =0;

  /*!
   *  \brief Extract an unsigned int from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual unsigned int extractUInt() =0;

  /*!
   *  \brief Extract an unsigned long from the actual XML input stream.
   *  \return Bool extracted.	
   */
  virtual unsigned long extractULong() =0;

  /*!
   *  \brief Extract a float from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual float extractFloat() =0;

  /*!
   *  \brief Extract a double from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual double extractDouble() =0;

  /*!
   *  \brief Extract a long double from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual long double extractLongDouble() =0;

  /*!
   *  \brief Extract a char string from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual void extractCharString(char* outCharString) =0;

  /*!
   *  \brief Extract a std::string from the actual XML input stream.
   *  \return Bool extracted.
   */
  virtual void extractStdString(std::string& outString) =0;

  /*!
   *  \brief Dump the internal state of the XML stream, usually when an error occured.
   *  \param ioOS Output stream where the state is dumped.
   */
  virtual void write(OutputStream& ioOS) const =0;

};

}

#endif // Beagle_InputStream_hpp

