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
 *  \file    PipedInputStream.cpp
 *  \brief   Implementation of class PipedInputStream.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 10, 2001
 *
 *  $Id: PipedInputStream.cpp,v 1.5 2002/03/20 21:00:01 cgagne Exp cgagne $
 */

#include <string>
#include <sstream>
#include <algorithm>
#include "beagle/PipedInputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a piped input stream using the C++ input stream given.
 *  \param inIStream C++ input stream to read the information from.
 */
PipedInputStream::PipedInputStream(std::istream& inIStream) :
  mIStream(inIStream),
  mEmptyEntry(false),
  mClosed(false)
{ }


/*!
 *  \brief Close and destruct the actual PipedInputException.
 *  \throw Beagle::IOException if an error occured.
 */
PipedInputStream::~PipedInputStream()
{
  close();
}


/*!
 *  \brief Close the stream.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedInputStream::close()
{
  if(!mClosed) {
    if(!mEntryStack.empty()) throw Beagle_IOExceptionM(*this,"Entry Stack is not empty!");
    mClosed = true;
  }
}


/*!
 *  \brief  Extract a value XML attribute from actual scoped tag.
 *  \param  inAttribute Name of the XML attribute.
 *  \param  outValue Value of the attribute.
 *  \return Whether the attribute exist is present (true) or not (false) in the tag.
 *  \throw  Beagle::IOException if an error occured.
 */
bool PipedInputStream::extractAttribute(const std::string& inAttribute, std::string& outValue)
{
  if(inAttribute.empty()) throw Beagle_IOExceptionM(*this,"Null string attribute name!");
  std::map<std::string,std::string>::iterator lIterAttr =
    mEntryStack.back().mAttributes.find(inAttribute);
  if(lIterAttr == mEntryStack.back().mAttributes.end()) return false;
  outValue = lIterAttr->second;
  return true;
}


/*!
 *  \brief Extract the closing XML tag associated with the actual one.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedInputStream::extractEndTag()
{
  try {

    if(mEntryStack.empty()) throw Beagle_IOExceptionM(*this,"No entry to end on the stack!");
    if(mEmptyEntry) {
      mEmptyEntry = false;
      mEntryStack.pop_back();
      return;
    }
    char lBuf[2048];
    char lCTemp='\0';
    if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
    mIStream.getline(lBuf, 2047, '<');
    if(mIStream.gcount() >= 2047) throw Beagle_IOExceptionM(*this,"Out of buffer read (2048 max)!");
    if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
    mIStream.get(lCTemp);
    if(lCTemp!='/') throw Beagle_IOExceptionM(*this,"Bad ending tag format!");
    if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
    mIStream.getline(lBuf, 2047, '>');
    if(mIStream.gcount() >= 2047) throw Beagle_IOExceptionM(*this,"Out of buffer read (2048 max)!");
    if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
    if(std::string(lBuf) != mEntryStack.back().mTag)
      throw Beagle_IOExceptionM(*this,"The ending tag doesn't match the starting tag!");

    mEntryStack.pop_back();

  } catch(std::exception& inExcept) {
    throw Beagle_IOExceptionM(*this,std::string("A std exception occured: ")+
                                    std::string(inExcept.what()));
    return;
  }
}


/*!
 *  \brief Extract a designated opening XML tag from the stream.
 *  \param inStartTag Name on the designated tag.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedInputStream::extractStartTag(const std::string& inStartTag)
{
  try {

    // Reading the starting tag from the stream.
    char lBuf[2048];
    if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
    mIStream.getline(lBuf, 2047, '<');
    if(mIStream.gcount() >= 2047) throw Beagle_IOExceptionM(*this,"Out of buffer read (2048 max)!");
    if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
    mIStream.getline(lBuf, 2047, '>');
    if(mIStream.gcount() >= 2047) throw Beagle_IOExceptionM(*this,"Out of buffer read (2048 max)!");
    std::string lTagValue(lBuf);
    if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");

    // Extract the tag name and the position of the attribute.
    std::string lSearchPattern(" /");
    std::string::iterator lAttrPos = std::find_first_of(lTagValue.begin(), lTagValue.end(),
                                                        lSearchPattern.begin(), lSearchPattern.end());
    if((lAttrPos != lTagValue.end()) && (*lAttrPos == '/')) mEmptyEntry = true;
    if(lAttrPos == lTagValue.begin()) {
      throw Beagle_IOExceptionM(
        *this, "No space allowed between < and the tag name for a XML piped stream!"
      );
    }
    std::string lTagName;
    lTagName.insert(lTagName.end(), lTagValue.begin(), lAttrPos);

    // Putting values of the tag on the entry stack
    Entry lEntry;
    lEntry.mTag = lTagName;

    // Extracting the attributes.
    while((lAttrPos != lTagValue.end()) && (lAttrPos != (lTagValue.end()-1))) {
      std::string::iterator lAttrBegin = lAttrPos+1;
      lSearchPattern = std::string(" =/");
      lAttrPos = std::find_first_of(lAttrBegin, lTagValue.end(),
                                    lSearchPattern.begin(), lSearchPattern.end());
      if((lAttrPos != lTagValue.end()) && (*lAttrPos == '/')) mEmptyEntry = true;

      std::string lAttrName;
      lAttrName.insert(lAttrName.end(), lAttrBegin, lAttrPos);

      if( (lAttrPos != lTagValue.end()) && (*lAttrPos == '=') ) {
        if( (lTagValue.end() - lAttrPos) < 3)
          throw Beagle_IOExceptionM(*this,"Bad attribute format!");
        if(*(lAttrPos+1) != '\"')
          throw Beagle_IOExceptionM(*this,"Bad attribute format!");

        lAttrBegin = lAttrPos+2;
        lAttrPos   = std::find(lAttrBegin, lTagValue.end(), '\"');
        if(lAttrPos == lTagValue.end())
          throw Beagle_IOExceptionM(*this,"Bad attribute format!");

        std::string lAttrValue;
        lAttrValue.insert(lAttrValue.end(), lAttrBegin, lAttrPos);
        lEntry.mAttributes[lAttrName] = lAttrValue;
      }
      else lEntry.mAttributes[lAttrName];
    }
    if((lAttrPos != lTagValue.end()) && (*lAttrPos == '/')) mEmptyEntry = true;

    // Pushing the entry on the stack.
    mEntryStack.push_back(lEntry);

  } catch(std::exception& inExcept) {
    throw Beagle_IOExceptionM(*this,std::string("A std exception occured: ")+
                                    std::string(inExcept.what()));
    return;
  }
}


/*!
 *  \brief Extract a bool from the actual XML input stream.
 *  \return Bool extracted.
 *  \throw Beagle::IOException if an error occured.
 */
bool PipedInputStream::extractBool()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  bool lBool=false;
  mIStream >> lBool;
  return lBool;
}


/*!
 *  \brief  Extract a char from the actual XML input stream.
 *  \return Char extracted.
 *  \throw Beagle::IOException if an error occured.
 */
char PipedInputStream::extractChar()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  char lChar = '\0';
  if(mEmptyEntry == false) mIStream >> lChar;
  return lChar;
}


/*!
 *  \brief Extract a short from the actual XML input stream.
 *  \return Short extracted.
 *  \throw Beagle::IOException if an error occured.
 */
short PipedInputStream::extractShort()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  short lShort = 0;
  mIStream >> lShort;
  return lShort;
}


/*!
 *  \brief Extract an int from the actual XML input stream.
 *  \return Int extracted.
 *  \throw Beagle::IOException if an error occured.
 */
int PipedInputStream::extractInt()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  int lInt = 0;
  mIStream >> lInt;
  return lInt;
}


/*!
 *  \brief Extract a long from the actual XML input stream.
 *  \return Long extracted.
 *  \throw Beagle::IOException if an error occured.
 */
long PipedInputStream::extractLong()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  long lLong = 0;
  mIStream >> lLong;
  return lLong;
}


/*!
 *  \brief Extract an unsigned char from the actual XML input stream.
 *  \return Unsigned char extracted.
 *  \throw Beagle::IOException if an error occured.
 */
unsigned char PipedInputStream::extractUChar()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  unsigned char lUChar = 0;
  mIStream >> lUChar;
  return lUChar;
}


/*!
 *  \brief Extract an unsigned short from the actual XML input stream.
 *  \return  Unsigned short extracted.
 *  \throw Beagle::IOException if an error occured.
 */
unsigned short PipedInputStream::extractUShort()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  unsigned short lUShort = 0;
  mIStream >> lUShort;
  return lUShort;
}


/*!
 *  \brief Extract an unsigned int from the actual XML input stream.
 *  \return Unsigned int extracted.
 *  \throw Beagle::IOException if an error occured.
 */
unsigned int PipedInputStream::extractUInt()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  unsigned int lUInt = 0;
  mIStream >> lUInt;
  return lUInt;
}


/*!
 *  \brief Extract an unsigned long from the actual XML input stream.
 *  \return Unsigned long extracted.
 *  \throw Beagle::IOException if an error occured.
 */
unsigned long PipedInputStream::extractULong()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  unsigned long lULong = 0;
  mIStream >> lULong;
  return lULong;
}


/*!
 *  \brief Extract a float from the actual XML input stream.
 *  \return Float extracted.
 *  \throw Beagle::IOException if an error occured.
 */
float PipedInputStream::extractFloat()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  float lFloat = 0.0;
  mIStream >> lFloat;
  return lFloat;
}


/*!
 *  \brief Extract a double from the actual XML input stream.
 *  \return Double extracted.
 *  \throw Beagle::IOException if an error occured.
 */
double PipedInputStream::extractDouble()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  double lDouble = 0.0;
  mIStream >> lDouble;
  return lDouble;
}


/*!
 *  \brief Extract a long double from the actual XML input stream.
 *  \return Long double extracted.
 *  \throw Beagle::IOException if an error occured.
 */
long double PipedInputStream::extractLongDouble()
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  long double lLongDouble = 0.0;
  mIStream >> lLongDouble;
  return lLongDouble;
}


/*!
 *  \brief Extract a char string from the actual XML input stream.
 *  \param outCharString Char string extracted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedInputStream::extractCharString(char* outCharString)
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  if(mEmptyEntry) outCharString[0] = '\0';
  else mIStream >> outCharString;
}


/*!
 *  \brief Extract a std::string from the actual XML input stream.
 *  \param outString String extracted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedInputStream::extractStdString(std::string& outString)
{
  if(!mIStream) throw Beagle_IOExceptionM(*this,"The C++ stream is in a bad state!");
  if(mEmptyEntry) outString.resize(0);
  else mIStream >> outString;
}


/*!
 *  \brief Dump the internal state of the XML stream, usually when an error occured.
 *  \param ioOS Output stream where the state is dumped.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedInputStream::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("PipedInputStream"));
  ioOS.insertAttribute(std::string("closed"),((mClosed)?std::string("yes"):std::string("no")));
  ioOS.insertStartTag(std::string("EntryStack"));
  ioOS.insertAttribute(std::string("size"),int2str((int)mEntryStack.size()));
  ioOS << '\n';
  for(std::list<Entry>::const_iterator lIterStack = mEntryStack.begin();
      lIterStack != mEntryStack.end();
      ++lIterStack) {
    ioOS << lIterStack->mTag << std::string(" {");
    for(std::map<std::string,std::string>::const_iterator lIterAttr =
          lIterStack->mAttributes.begin();
        lIterAttr != lIterStack->mAttributes.end();
        ++lIterAttr) {
      if(lIterAttr != lIterStack->mAttributes.begin()) ioOS << std::string(",");
      ioOS << lIterAttr->first;
      if(!lIterAttr->second.empty()) ioOS << std::string("=") << lIterAttr->second;
    }
    ioOS << std::string("}") << '\n';
  }
  ioOS.insertEndTag();
  ioOS.insertEndTag();
}
