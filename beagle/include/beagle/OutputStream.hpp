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
 *  \file   beagle/OutputStream.hpp
 *  \brief  Definition of class OutputStream.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2003/04/17 20:00:30 $
 */

/*!
 *  \defgroup IO XML Input/Output
 *  \ingroup OOF
 *  \brief XML Input and Output Streamers, part of the Object Oriented Foundations.
 *
 *  Reading and writing files containing evolutionary data, such the population, the parameters, the 
 *  results of the evolution, is an important aspect of an EC framework. The C++ already provides an
 *  interesting streaming mechanism to read and write objects into a file, the memory or the standard
 *  input/output. Although, there is also a very interesting technology that is more and more used as 
 *  a file format, the eXtensible Markup Language (XML). Mixing these two concepts
 *  together lead us to an important mechanism of this framework: the Open BEAGLE input and output XML
 *  object streaming.
 *
 *  The XML format was first intended to be an improved generic replacement to HTML, 
 *  but it appears to be so generic, and so well accepted by the industry, that it's now a central
 *  technology for domains such data modeling (as in the modern word processor), lightweight 
 *  distributed computing (SOAP and XML-RPC), databases interactions and web integration in general.
 *  Although the XML is a human understandable format, it is also a flexible and powerful file format,
 *  ideal for a to be used in conjunction of a framework such Open BEAGLE. A XML document can also be
 *  interpreted to screen by most recent versions of web browser such \e Mozilla and \e Microsoft
 *  \e Internet \e Explorer.
 *
 *  The Open BEAGLE streaming architecture was designed to abstractly extract 
 *  and insert an object into an Open BEAGLE XML stream, which hide the interaction with the XML 
 *  parsing library. The Open BEAGLE streaming interfaces are a similar to a stripped down standard 
 *  C++ streaming library to which was add some functionalities to be coherent with the XML format. 
 *  The Open BEAGLE streaming objects interface is independent of the XML parsing library used. A 
 *  simple non-standard compliant implementation is provided to map the Open BEAGLE input and output
 *  streams that are interface for the standard C++ I/O streams in the classes
 *  Beagle::PipedInputStream and Beagle::PipedOutputStream. We will eventually develop Open BEAGLE 
 *  XML streams that will map Open BEAGLE streams to more standard XML parsing libraries.
 *
 *  For every Open BEAGLE objects that can streamed, the methods Beagle::Object::read and
 *  Beagle::Object::write must be over-defined consequently. In these methods, the Open BEAGLE object
 *  first specify the name of the tag, which surround the serialized entry of the object, and add some
 *  optional attributes if necessary. This is done by a call to the
 *  Beagle::OutputStream::insertStartTag and Beagle::OutputStream::insertAttribute methods, and the 
 *  Beagle::InputStream::extractStartTag and Beagle::InputStream::extractAttribute methods. The 
 *  interaction with the Open BEAGLE streams is similar to the C++ I/O stream, insertion and 
 *  extraction operators (\c operator>> and \c operator<<) are used to insert/extract the value of 
 *  the object into the streams. These operators are defined for all the basic C++ types. These 
 *  operators are also implemented to extract / insert an Open BEAGLE objects into an Open BEAGLE 
 *  stream, as a simple call to the Beagle::Object::read / Beagle::Object::write methods. Finally, 
 *  once the value of the object processed, it is necessary to insert/extract the close tag of the 
 *  object, with a call to the methods Beagle::OutputStream::insertEndTag or
 *  Beagle::InputStream::extractEndTag. 
 *
 *  To illustrate this, the following example presents the listing of the method Beagle::Object::read 
 *  and Beagle::Object::write of the hypothetical class \c DataValue.
 *  \code
 *  class DataValue : public Beagle::Object {
 *  private:
 *    std::string name;
 *    double value;
 *  public:
 *    virtual void read(Beagle::InputStream& is) {
 *      is.extractStartTag("Data");
 *      is.extractAttribute("name",name);
 *      is >> value;
 *      is.extractEndTag();
 *    }
 *    virtual void write(Beagle::OutputStream& os) const {
 *      os.insertStartTag("Data"); 
 *      os.insertAttribute("name",name);
 *      os << value;
 *      os.insertEndTag();
 *    }
 *  };
 *  \endcode
 *  The XML output produced of an instance of a \c DataValue object that have as name
 *  \c mydata and as value 1.5 would be the following.
 *  \verbatim <Data name="mydata"> 1.5 </Data> \endverbatim
 *  In conjunction of the XML file format used in Open BEAGLE, it is planed to develop an
 *  infrastructure to analyze the files containing the populations or evolution statistics, into a 
 *  standard web browser, using modern web technologies. This will eventually allows distant evolution
 *  managing using a simple web interface and utility scripts to do some sophisticated analysis of the
 *  evolutions.
 *
 */


#ifndef Beagle_OutputStream_hpp
#define Beagle_OutputStream_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/IOException.hpp"


namespace Beagle {

// Forward declaration.
template <class T, class BaseType> class AbstractAllocT;
template <class T, class BaseType> class PointerT;
template <class T, class BaseType> class ContainerT;

/*!
 *  \class OutputStream beagle/OutputStream.hpp "beagle/OutputStream.hpp"
 *  \brief Abstract interface of a Beagle output stream class.
 *  \ingroup OOF
 *  \ingroup IO
 */
class OutputStream : public Object {

public:

  //! OutputStream allocator type.
  typedef AbstractAllocT<OutputStream,Object::Alloc>
          Alloc;
  //! OutputStream handle type.
  typedef PointerT<OutputStream,Object::Handle>
          Handle;
  //! OutputStream bag type.
  typedef ContainerT<OutputStream,Object::Bag>
          Bag;

           OutputStream() { }
  virtual ~OutputStream() { }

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
   *  \brief Insert a Beagle Object into the actual output stream.
   *  \param inObject Beagle Object inserted.
   *  \return Actual output stream.
   *  \par Note:
   *    The inserted is implemented as a call to method Object::write.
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

