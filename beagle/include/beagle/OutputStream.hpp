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
 *  \file    OutputStream.hpp
 *  \brief   Definition of class OutputStream.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 03, 2001
 *
 *  $Id: OutputStream.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_OutputStream_hpp
#define Beagle_OutputStream_hpp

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
 *  \brief Abstract interface of a Beagle output stream class.
 */
class OutputStream : public Object {

public:

  // Nested standard Beagle Object types
  //! OutputStream allocator type.
  typedef AbstractAllocT<OutputStream,Object::Alloc>
          Alloc;
  //! OutputStream handle type.
  typedef PointerT<OutputStream,Object::Handle>
          Handle;
  //! OutputStream mixed bag type.
  typedef BagT<OutputStream,Object::MixedBag>
          MixedBag;
  //! OutputStream uniform bag type.
  typedef AbstractUnifBagT<OutputStream,Object::UnifBag>
          UnifBag;

           OutputStream() { }  //!< \brief Constructor.
  virtual ~OutputStream() { }  //!< \brief Destructor.

  /*!
   *  \brief Insert a bool into the actual output stream.
   *  \param inBool Bool inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(bool inBool)
  {
    insertBool(inBool);
    return *this;
  }

  /*!
   *  \brief Insert a char into the actual output stream.
   *  \param inChar Char inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(char inChar)
  {
    insertChar(inChar);
    return *this;
  }

  /*!
   *  \brief Insert a short into the actual output stream.
   *  \param inShort Short inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(short inShort)
  {
    insertShort(inShort);
    return *this;
  }

  /*!
   *  \brief Insert an int into the actual output stream.
   *  \param inInt Int inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(int inInt)
  {
    insertInt(inInt);
    return *this;
  }

  /*!
   *  \brief Insert a long into the actual output stream.
   *  \param inLong Long inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(long inLong)
  {
    insertLong(inLong);
    return *this;
  }

  /*!
   *  \brief Insert an unsigned char into the actual output stream.
   *  \param inUChar Unsigned char inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(unsigned char inUChar)
  {
    insertUChar(inUChar);
    return *this;
  }

  /*!
   *  \brief Insert an unsigned short into the actual output stream.
   *  \param inUShort Unsigned short inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(unsigned short inUShort)
  {
    insertUShort(inUShort);
    return *this;
  }

  /*!
   *  \brief Insert an unsigned int into the actual output stream.
   *  \param inUInt Unsigned int inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(unsigned int inUInt)
  {
    insertUInt(inUInt);
    return *this;
  }

  /*!
   *  \brief Insert an unsigned long into the actual output stream.
   *  \param inULong Unsigned long inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(unsigned long inULong)
  {
    insertULong(inULong);
    return *this;
  }

  /*!
   *  \brief Insert a float into the actual output stream.
   *  \param inFloat Float inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(float inFloat)
  {
    insertFloat(inFloat);
    return *this;
  }

  /*!
   *  \brief Insert a double into the actual output stream.
   *  \param inDouble Double inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(double inDouble)
  {
    insertDouble(inDouble);
    return *this;
  }

  /*!
   *  \brief Insert a long double into the actual output stream.
   *  \param inLongDouble LongDouble inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(long double inLongDouble)
  {
    insertLongDouble(inLongDouble);
    return *this;
  }

  /*!
   *  \brief Insert a NULL terminated char string into the actual output stream.
   *  \param inCharString Char string inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(const char* inCharString)
  {
    insertCharString(inCharString);
    return *this;
  }

  /*!
   *  \brief Insert a std::string into the actual output stream.
   *  \param inStdString std::string inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(const std::string& inStdString)
  {
    insertStdString(inStdString);
    return *this;
  }

  /*!
   *  The inserted is implemented as a call to method Object::write.
   *
   *  \brief Insert a Beagle Object into the actual output stream.
   *  \param inObject Beagle Object inserted.
   *  \return Actual output stream.
   */
  inline OutputStream& operator<<(const Object& inObject)
  {
    inObject.write(*this);
    return *this;
  }

  /*!
   *  \brief Close the stream.
   */
  virtual void close() =0;

  /*!
   *  \brief Insert a valued XML attribute into actual scoped tag.
   *  \param inAttribute Name of the XML attribute.
   *  \param inValue Value of the attribute.
   */
  virtual void insertAttribute(const std::string& inAttribute,const std::string& inValue) =0;

  /*!
   *  \brief Insert a closing XML tag associated with the actual one.
   */
  virtual void insertEndTag() =0;

  /*!
   *  \brief Insert a designated opening XML tag from the stream.
   *  \param inStartTag Name on the designated tag.
   */
  virtual void insertStartTag(const std::string& inStartTag) =0;

  /*!
   *  \brief Insert a boolean in the actual XML stream.
   *  \param inBool Value of the boolean inserted.
   */
  virtual void insertBool(bool inBool) =0;

  /*!
   *  \brief Insert a char in the actual XML stream.
   *  \param inChar Value of the char inserted.
   */
  virtual void insertChar(char inChar) =0;

  /*!
   *  \brief Insert a short in the actual XML stream.
   *  \param inShort Value of the short inserted.
   */
  virtual void insertShort(short inShort) =0;

  /*!
   *  \brief Insert an int in the actual XML stream.
   *  \param inInt Value of the int inserted.
   */
  virtual void insertInt(int inInt) =0;

  /*!
   *  \brief Insert a long in the actual XML stream.
   *  \param inLong Value of the long inserted.
   */
  virtual void insertLong(long inLong) =0;

  /*!
   *  \brief Insert an unsigned char in the actual XML stream.
   *  \param inUChar Value of the unsigned char inserted.
   */
  virtual void insertUChar(unsigned char inUChar) =0;

  /*!
   *  \brief Insert an unsigned short in the actual XML stream.
   *  \param inUShort Value of the unsigned short inserted.	
   */
  virtual void insertUShort(unsigned short inUShort) =0;

  /*!
   *  \brief Insert an unsigned int in the actual XML stream.
   *  \param inUInt Value of the unsigned int inserted.
   */
  virtual void insertUInt(unsigned int inUInt) =0;

  /*!
   *  \brief Insert an unsigned long in the actual XML stream.
   *  \param inULong Value of the unsigned long inserted.	
   */
  virtual void insertULong(unsigned long inULong) =0;

  /*!
   *  \brief Insert a float in the actual XML stream.
   *  \param inFloat Value of the float inserted.
   */
  virtual void insertFloat(float inFloat) =0;

  /*!
   *  \brief Insert a double in the actual XML stream.
   *  \param inDouble Value of the double inserted.
   */
  virtual void insertDouble(double inDouble) =0;

  /*!
   *  \brief Insert a long double in the actual XML stream.
   *  \param inLongDouble Value of the long double inserted.
   */
  virtual void insertLongDouble(long double inLongDouble) =0;

  /*!
   *  \brief Insert a char string in the actual XML stream.
   *  \param inCharString Value of the char string inserted.
   */
  virtual void insertCharString(const char* inCharString) =0;

  /*!
   *  \brief Insert a std::string in the actual XML stream.
   *  \param inStdString Value of the std::string inserted.	
   */
  virtual void insertStdString(const std::string& inStdString) =0;

  /*!
   *  \brief Dump the internal state of the XML stream, usually when an error occured.
   *  \param ioOS Output stream where the state is dumped.
   */
  virtual void write(OutputStream& ioOS) const =0;

};

}

#endif // Beagle_OutputStream_hpp

