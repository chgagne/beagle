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
 *  \file    Operator.cpp
 *  \brief   Source code of class Operator.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 10, 2002
 *
 *  $Id: Operator.cpp,v 1.2 2002/02/27 19:23:34 cgagne Exp cgagne $
 */

#include <string>

#include "beagle/Operator.hpp"
#include "beagle/IOException.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new operator.
 *  \param inName Name of the operator.
 */
Operator::Operator(std::string inName) :
  mName(inName)
{ }


/*!
 *  \brief Read an operator from an input stream.
 *  \param ioIS Input stream from which the operator is read.
 *  \throw IOException If a reading error occurs.
 */
void Operator::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Operator"));
  std::string lReadName;
  bool lNamePresent = ioIS.extractAttribute(std::string("name"), lReadName);
  if(lNamePresent == false)
    throw Beagle_IOExceptionM(ioIS,"Attribute name of the operator not present!");
  if(lReadName != mName)
    throw Beagle_IOExceptionM(ioIS,
      std::string("Name of the operator read (\"") + lReadName +
      std::string("\") is different from the operator one (\"") + mName +
      std::string("\")."));
  ioIS.extractEndTag();
}


/*!
 *  \brief Write an operator into an output stream.
 *  \param ioOS Output stream in which the operator is written.
 *  \throw IOException If a writing error occurs.
 */
void Operator::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Operator"));
  ioOS.insertAttribute(std::string("name"), mName);
  ioOS.insertEndTag();
}

