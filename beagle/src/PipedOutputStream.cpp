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
 *  \file    PipedOutputStream.cpp
 *  \brief   Implementation of class PipedOutputStream.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    October 03, 2001
 *
 *  $Id: PipedOutputStream.cpp,v 1.5 2002/03/11 15:19:57 cgagne Exp cgagne $
 */

#include "beagle/PipedOutputStream.hpp"

#if Beagle_UseRTTI == 1
#include <typeinfo>
#endif // Beagle_UseRTTI == 1

using namespace Beagle;


/*!
 *  \brief Construct a PipedOutputException that pipe into the given C++ output stream.
 *  \param inOStream C++ output stream where the data are feeded.
 */
PipedOutputStream::PipedOutputStream(std::ostream& inOStream) :
  mOStream(inOStream),
  mClosed(false)
{
  mEntryStack.push_back(Entry());
}


/*!
 *  \brief Close and destruct the actual PipedOutputException.
 *  \throw Beagle::IOException if an error occured.
 */
PipedOutputStream::~PipedOutputStream()
{
  close();
}
	
/*!
 *  \brief Close the actual PipedOutputException.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::close()
{
  if(!mClosed) {
    if(mEntryStack.size() != 1) throw Beagle_IOExceptionM(*this,"Entry Stack is not empty!");
    mOStream << mEntryStack.back().mValue << std::endl << std::flush;
    mEntryStack.pop_back();
    mClosed = true;
  }
}


/*!
 *  \brief Insert an attribute into the current XML entry.
 *  \param inAttribute Name of the attribute.
 *  \param inValue Value of the attribute.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertAttribute(const std::string& inAttribute,
                                        const std::string& inValue)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  if(mEntryStack.size() <= 1)
    throw Beagle_IOExceptionM(*this,"There is no current entry on the stack!");
  mEntryStack.back().mAttributes[inAttribute] = inValue;
}

/*!
 *  \brief Insert closing markup to the actual XML entry.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertEndTag()
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  if(mEntryStack.size() <= 1)
    throw Beagle_IOExceptionM(*this,"There is no current tag entry to end!");

  std::string lEntryValue;
  if(mEntryStack.size() != 2) lEntryValue = std::string("\n");

  lEntryValue += std::string(mEntryStack.size()-2,'\t') +
                 std::string("<") + mEntryStack.back().mTag;

  for(std::map<std::string,std::string>::reverse_iterator lIterStack =
        mEntryStack.back().mAttributes.rbegin();
      lIterStack != mEntryStack.back().mAttributes.rend();
      ++lIterStack) {
    lEntryValue += std::string(" ") +
                   lIterStack->first +
                   std::string("=\"") +
                   lIterStack->second + std::string("\"");
  }

  if(mEntryStack.back().mValue.empty()) lEntryValue += std::string("/>");
  else {

    lEntryValue += std::string("> ") +
                   mEntryStack.back().mValue;
    if(mEntryStack.back().mNested) {
      lEntryValue += std::string("\n") +
                     std::string(mEntryStack.size()-2,'\t');
    }
    else lEntryValue += std::string(" ");
    lEntryValue += std::string("</") +
                   mEntryStack.back().mTag +
                   std::string(">");
  }
  mEntryStack.pop_back();
  mEntryStack.back().mValue += lEntryValue;
}


/*!
 *  \brief Insert an opening markup.
 *  \param inStartTag Name of the tag.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertStartTag(const std::string& inStartTag)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  if(inStartTag.empty()) throw Beagle_IOExceptionM(*this,"The markup tag is a NULL string!");
  if(mEntryStack.empty() == false) mEntryStack.back().mNested = true;
  mEntryStack.push_back(Entry());
  mEntryStack.back().mTag = inStartTag;
  mEntryStack.back().mNested = false;
}
	

/*!
 *  \brief Insert a bool in the PipedOutputStream.
 *  \param inBool Bool inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertBool(bool inBool)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += std::string((inBool)?"1":"0");
}


/*!
 *  \brief Insert a char in the PipedOutputStream.
 *  \param inChar Char inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertChar(char inChar)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += inChar;
}


/*!
 *  \brief Insert a short in the PipedOutputStream.
 *  \param inShort Short inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertShort(short inShort)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += int2str(inShort);
}


/*!
 *  \brief Insert a int in the PipedOutputStream.
 *  \param inInt Int inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertInt(int inInt)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += int2str(inInt);
}


/*!
 *  \brief Insert a long in the PipedOutputStream.
 *  \param inLong Long inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertLong(long inLong)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += int2str(inLong);
}


/*!
 *  \brief Insert an unsigned char in the PipedOutputStream.
 *  \param inUChar Unsigned char inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertUChar(unsigned char inUChar)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += uint2str(inUChar);
}


/*!
 *  \brief Insert an unsigned short in the PipedOutputStream.
 *  \param inUShort Unsigned short inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertUShort(unsigned short inUShort)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += uint2str(inUShort);
}


/*!
 *  \brief Insert an unsigned int in the PipedOutputStream.
 *  \param inUInt Unsigned int inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertUInt(unsigned int inUInt)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += uint2str(inUInt);
}


/*!
 *  \brief Insert an unsigned long in the PipedOutputStream.
 *  \param inULong Unsigned long inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertULong(unsigned long inULong)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += uint2str(inULong);
}


/*!
 *  \brief Insert a float in the PipedOutputStream.
 *  \param inFloat Float inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertFloat(float inFloat)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += dbl2str(inFloat);
}


/*!
 *  \brief Insert a double in the PipedOutputStream.
 *  \param inDouble Double inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertDouble(double inDouble)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += dbl2str(inDouble);
}


/*!
 *  \brief Insert a long double in the PipedOutputStream.
 *  \param inLongDouble Long double inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertLongDouble(long double inLongDouble)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += dbl2str(inLongDouble);
}


/*!
 *  \brief Insert a char string in the PipedOutputStream.
 *  \param inCharString Char string inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertCharString(const char* inCharString)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += std::string(inCharString);
}


/*!
 *  \brief Insert a std::string in the PipedOutputStream.
 *  \param inStdString std::string inserted.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::insertStdString(const std::string& inStdString)
{
  if(mClosed) throw Beagle_IOExceptionM(*this,"The PipedOutputStream is closed!");
  mEntryStack.back().mValue += inStdString;
}


/*!
 *  \brief Write the state of the actual XML output stream in another output stream.
 *  \param ioOS XML output stream where the state is written.
 *  \throw Beagle::IOException if an error occured.
 */
void PipedOutputStream::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("PipedOutputStream"));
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
    ioOS << std::string("} ") << lIterStack->mValue << '\n';
  }
  ioOS.insertEndTag();
  ioOS.insertEndTag();
}
